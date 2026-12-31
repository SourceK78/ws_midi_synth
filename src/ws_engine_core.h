/* Real-time MIDI engine for WonderWitch. C89, 16-bit int.
 * WTD design references: I_Play_KeyOn/KeyOff (tie), I_Play_Volume,
 * I_SP_Volume (mix first, cache final register). No WTD binary required.
 * Host provides hw_level(), hw_pitch() and hclock() (down counter).
 */
enum { LEGATO, MONO, POLY, MULTI, UNISON, LAYER };
enum { IDLE, RISE, FALL, HOLD, TAIL };
enum { ATT, DEC, SUS, REL };
static int times[] = {0,1,2,3,4,6,8,10,12,15,19,23,30,38,45,56,75,94,113,150};
static int guardMs[] = {0,3,6,12};
static int preset[WAVE_COUNT][4] = {
    {0,8,80,9}, {0,6,50,4}, {8,10,75,12}, {1,7,65,6},
    {0,6,45,4}, {1,5,90,6}, {4,9,85,9}, {1,7,80,6},
    {2,9,70,7}, {9,12,85,12}, {0,16,0,14}, {0,8,55,4},
    {1,14,15,13}, {10,13,80,13}, {0,10,10,8}, {0,5,40,3},
    {8,12,75,13},{2,8,80,7},{0,12,30,9},{0,11,5,6},
    {5,9,85,10},{1,6,70,5},{0,15,0,12},{9,14,70,14}
};
typedef struct {
    int key, velocity, gate, phase, age, start, amp, releaseTime;
    int pitch, current, goal, origin, frames;
    unsigned stamp, span;
} Voice;
static Voice voices[4];
#ifndef INITIAL_MODE
#define INITIAL_MODE LEGATO
#endif
static int mode=INITIAL_MODE, enabled, guardIndex=1, part, tone[4]={0,1,2,3}, muted[4];
/* Separate from MULTI: a patch per physical voice, one MIDI input.
   Muting only gates the output, so even a muted first voice tracks ties. */
static int layerWave[4]={0,1,2,3}, layerMute[4], layerEnv[4]={1,1,1,1};
#ifdef SOFT_SQUARE
/* Blend in a quieter sustained square instead of the percussive transient. */
#define PART2_MIX 15
#define PART2_SHAPE {6,0,100,5}
#else
#define PART2_MIX 35
#define PART2_SHAPE {0,6,0,3}
#endif
static int mix[4]={100,PART2_MIX,65,30};
static int layerShape[4][4]={
    {0,8,85,9}, PART2_SHAPE, {9,11,80,13}, {3,9,35,7}
};
/* Zero-based controls: 50..200% in tenths. */
static int gainIndex=10;
static int multiNoise,layerNoise;
static int noise_on(void)
{
    return mode==MULTI ? multiNoise : (mode==LAYER && layerNoise);
}
static int breath[4], bend[4], vibrato[4], lfo;
static int running, first=-1, stackSize, waiting, waitFrames;
static unsigned waitStamp;
static unsigned char held[128], velocity[128], order[4]={0,1,2,3};
static unsigned notes, offs, controls, overruns, ties, fallbacks;
static int port_of(int i) { return mode==MULTI ? i : 0; }
static int wave_of(int i) { return mode==LAYER ? layerWave[i] : tone[port_of(i)]; }
static int *shape_of(int i) { return mode==LAYER ? layerShape[i] : preset[tone[port_of(i)]]; }
static int env_on(int i) { return mode==LAYER ? layerEnv[i] : enabled; }
static int audible_count(void)
{
    if (mode==POLY || mode==MULTI || mode==LAYER) return 4;
    return mode==UNISON ? 2 : 1;
}

/* LEGATO, MONO, POLY, UNISON width, MULTI 1..4, LAYER 1..4 */
static int pans[12]={10,10,10,5, 10,10,6,14, 10,3,17,10};
static int pan_slot(int i)
{
    if(mode==MULTI) return 4+i;
    if(mode==LAYER) return 8+i;
    return mode==UNISON ? 3 : mode;
}
static int stereo_level(int value,int pan)
{
    int l=value/2,r=value-l;
    if(!pan) return l*16+r;
    /* Attenuate the far side, preserving the odd step on the near side. */
    l=(l*(10-(pan<0?-pan:pan))+5)/10;
    return pan<0 ? r*16+l : l*16+r;
}
/* Build once per pan change, rather than dividing for every ramp step. */
static unsigned char panTable[4][31];
static void build_pan(int i)
{
    int v,p=pans[pan_slot(i)];
    p=mode==UNISON ? (i?p:-p) : p-10;
    for(v=0;v<=30;v++){
        panTable[i][v]=(unsigned char)stereo_level(v,p);
        if((v&7)==7) poll_rx();
    }
}
static void apply_pan(int i)
{
    hw_level(i,panTable[i][voices[i].current]);
}
static void write_sum(int i, int value)
{
    if (voices[i].current != value) {
        voices[i].current = value;
        apply_pan(i);
    }
}
static void target(int i, int value, int trigger)
{
    Voice *v=&voices[i];
    if (mode==LAYER && layerMute[i]) value=0;
    if (value==v->goal && !trigger) return;
    if (trigger || !value || !v->goal) {
        v->origin=v->current;
        v->frames=0;
        v->span=(value==v->current) ? 0 : guardMs[guardIndex]*12;
        if (v->span) v->stamp=hclock();
    }
    v->goal=value;
    if (!v->span) write_sum(i,value);
}
static void cut(int i)
{
    Voice *v=&voices[i];
    v->gate=v->span=v->goal=v->amp=0;
    v->key=v->pitch=-1;
    v->phase=IDLE;
    write_sum(i,0);
}
static void panic_all(void)
{
    int i;
    for (i=0;i<4;i++) {
        cut(i);
        breath[i]=-1;
        bend[i]=vibrato[i]=0;
        order[i]=i;
    }
    waiting=stackSize=running=0;
    first=-1;
}

/* Bend in 1/64 semitone units. Interpolate periods between note entries.
 * Maximum adjacent difference * 63 fits a signed 16-bit word. */
static void tune(int i)
{
    Voice *v=&voices[i];
    int p=port_of(i), b, k, f, pitch, tri;
    if (v->key<0) return;
    /* All layered oscillators have the same pitch. */
    if (mode==LAYER && i && voices[0].key==v->key && voices[0].pitch>=0) {
        if (v->pitch!=voices[0].pitch) {
            v->pitch=voices[0].pitch;
            hw_pitch(i,v->pitch);
        }
        return;
    }
    b=bend[p];
    if (vibrato[p]) {
        tri=lfo<4 ? lfo : (lfo<12 ? 8-lfo : lfo-16);
        b+=tri*vibrato[p]/16;
    }
    if (mode==UNISON) b+=i ? 5 : -5;
    k=v->key;
    while (b<0) { b+=64; --k; }
    k+=b/64;
    f=b%64;
    if (k<0) pitch=pitches[0];
    else if (k>=127) pitch=pitches[127];
    else pitch=pitches[k]+((pitches[k+1]-pitches[k])*f+32)/64;
    if (pitch!=v->pitch) {
        v->pitch=pitch;
        hw_pitch(i,pitch);
    }
}

/* Mix live breath/velocity and envelope before rounding to the output.
 * amp is 0..12700. Dividing by 423 approximates 12700/30. */
static int strength_of(int i)
{
    int b=breath[port_of(i)];
    if (b<0) b=voices[i].velocity;
    return b;
}
/* Convert the guarded hardware level back to pre-gain units on retrigger.
 * Preserve the envelope above clipping so a release never applies gain twice. */
static int envelope_start(Voice *v)
{
    int a;
    if(v->current==v->goal) return v->amp;
    a=(int)((long)v->current*4230/(5+gainIndex));
    return a>12700 ? 12700 : a;
}
static void render(int i, int trigger)
{
    Voice *v=&voices[i];
    int *p=shape_of(i);
    int t, level, factor, strength=strength_of(i);
    if (v->phase==IDLE) return;
    poll_rx();
    if (mode==LAYER) strength=(strength*mix[i]+50)/100;
    if (v->phase==TAIL) {
        t=v->releaseTime;
        if (v->age>=t) {
            v->phase=IDLE;
            v->amp=0;
        } else v->amp=(int)((long)v->start*(t-v->age)/t);
    } else if (!env_on(i)) {
        v->phase=HOLD;
        v->amp=strength*100;
    } else {
        if (v->phase==RISE) {
            t=times[p[ATT]];
            if (v->age>=t) {
                v->age=0;
                v->phase=FALL;
            } else {
                v->amp=v->start+(int)((long)(strength*100-v->start)*v->age/t);
            }
        }
        if (v->phase==FALL) {
            t=times[p[DEC]];
            if (v->age>=t) v->phase=HOLD;
            else {
                factor=100*t-(100-p[SUS])*v->age;
                v->amp=(int)((long)strength*factor/t);
            }
        }
        if (v->phase==HOLD) v->amp=strength*p[SUS];
    }
    level=(int)(((long)v->amp*(5+gainIndex)+2115)/4230);
    if(level>30) level=30;
    if (!level && v->amp) level=1;
    target(i,level,trigger);
    poll_rx();
}
static void attack(int i)
{
    Voice *v=&voices[i];
    v->phase=RISE;
    v->age=0;
    v->start=envelope_start(v);
    render(i,1);
}
static void release_voice(int i)
{
    Voice *v=&voices[i];
    if (v->phase==TAIL || v->phase==IDLE) return;
    v->start=envelope_start(v);
    v->age=0;
    v->releaseTime=(env_on(i) && v->start) ? times[shape_of(i)[REL]] : 0;
    v->phase=TAIL;
    render(i,0);
}
static void drop(int i)
{
    voices[i].gate=0;
    release_voice(i);
}
static void start_note(int i,int key,int vel,int tie)
{
    Voice *v=&voices[i];
    v->key=key;
    v->velocity=vel;
    v->gate=1;
    tune(i);
    if (!strength_of(i)) {
        release_voice(i);
        return;
    }
    if (tie && v->phase!=IDLE && v->phase!=TAIL) {
        if (!i) ++ties;
        render(i,0);
    } else attack(i);
}

/* Last-note priority for mono, including return to a still held key. */
static int remove_key(int key)
{
    int j=0;
    while (j<stackSize && held[j]!=key) ++j;
    if (j==stackSize) return 0;
    --stackSize;
    for (;j<stackSize;j++) held[j]=held[j+1];
    return 1;
}
static int allocate_voice(int key)
{
    int i,j,k=-1;
    for (i=0;i<4;i++) if (voices[i].key==key && voices[i].gate) k=i;
    for (j=0;j<4 && k<0;j++) if (voices[order[j]].phase==IDLE && !voices[order[j]].gate) k=order[j];
    for (j=0;j<4 && k<0;j++) if (!voices[order[j]].gate) k=order[j];
    if (k<0) k=order[0];
    for (j=0;order[j]!=k;j++) {}
    for (;j<3;j++) order[j]=order[j+1];
    order[3]=k;
    return k;
}
static void lead_on(int key,int vel,int tie)
{
    int i;
    start_note(0,key,vel,tie);
    if (mode==LAYER)
        for (i=1;i<4;i++) start_note(i,key,vel,tie);
    else if (mode==UNISON) start_note(1,key,vel,0);
}
static void lead_off(void)
{
    int i;
    for (i=0;i<audible_count();i++) drop(i);
}
static void key_on(int ch,int key,int vel)
{
    int tie;
    if (mode==MULTI) { start_note(ch,key,vel,0); return; }
    if (mode==POLY) { start_note(allocate_voice(key),key,vel,0); return; }
    /* In LAYER a new positive-velocity Note On opens a new breath gate.
       A zero from the last tongue must not block the first note. */
    if (mode==LAYER && breath[0]==0) {
        breath[0]=-1;
        ++fallbacks;
    }
    tie=((mode==LEGATO || mode==LAYER) && voices[0].gate && voices[0].key!=key);
    waiting=0;
    remove_key(key);
    held[stackSize++]=key;
    velocity[key]=vel;
    lead_on(key,vel,tie);
}
static void key_off(int ch,int key)
{
    int i;
    if (mode==MULTI) {
        if (voices[ch].key==key) drop(ch);
        return;
    }
    if (mode==POLY) {
        for (i=0;i<4;i++) if (voices[i].key==key) drop(i);
        return;
    }
    if (!remove_key(key) || voices[0].key!=key) return;
    if (stackSize) {
        i=held[stackSize-1];
        lead_on(i,velocity[i],mode==LEGATO || mode==LAYER);
    } else if ((mode==LEGATO || mode==LAYER) && breath[0]>0 && voices[0].phase!=TAIL) {
        /* ExtFriend may deliver Off before On. Allow 8 ms with live breath. */
        waiting=1;
        waitFrames=0;
        waitStamp=hclock();
    } else {
        lead_off();
    }
}

static void controller(int ch,int cc,int value)
{
    int i,n=audible_count();
    if (cc==2) {
        ++controls;
        if (mode==LAYER && value==breath[ch]) return;
        breath[ch]=value;
        if (!value && waiting) { waiting=0; lead_off(); }
    } else if (cc==1) vibrato[ch]=value;
    else if (cc==120 || cc==123) {
        if (mode!=MULTI) waiting=stackSize=0;
        breath[ch]=-1;
    } else return;
    for (i=0;i<n;i++) {
        if (port_of(i)!=ch) continue;
        if (cc==120) cut(i);
        else if (cc==123) drop(i);
        else if (cc==1) tune(i);
        else if (voices[i].gate) {
            if (!value) release_voice(i);
            else if (voices[i].phase==TAIL || voices[i].phase==IDLE) attack(i);
            else render(i,0);
        }
    }
}
static void midi(int c)
{
    int ch,cmd,d,i;
    if (c>=0xf8) return;
    if (c&128) {
        cmd=c&240;
        running=(cmd==0x80 || cmd==0x90 || cmd==0xb0 || cmd==0xe0) ? c : 0;
        first=-1;
        return;
    }
    if (!running) return;
    if (first<0) { first=c; return; }
    d=first;
    first=-1;
    ch=running&15;
    cmd=running&240;
    if (ch>=(mode==MULTI ? 4 : 1) || (mode==MULTI && muted[ch])) return;
    if (cmd==0xb0) controller(ch,d,c);
    else if (cmd==0xe0) {
        d=(c*128+d-8192)/64;
        if (bend[ch]==d) return;
        bend[ch]=d;
        for (i=0;i<audible_count();i++) if (port_of(i)==ch) tune(i);
    } else if (cmd==0x90 && c) {
        ++notes;
        key_on(ch,d,c);
    } else {
        ++offs;
        key_off(ch,d);
    }
}

static void tick(void)
{
    int i;
    Voice *v;
    lfo=(lfo+1)&15;
    for (i=0;i<audible_count();i++) {
        v=&voices[i];
        if (v->phase==RISE || v->phase==FALL || v->phase==TAIL) {
            ++v->age;
            render(i,0);
        }
        if (v->phase!=IDLE && vibrato[port_of(i)]) tune(i);
    }
}
static int busy(void)
{
    return waiting || voices[0].span || voices[1].span || voices[2].span || voices[3].span;
}
static void service_ramps(int frame)
{
    unsigned now,elapsed;
    int i,t,duration;
    Voice *v;
    if (!busy()) return;
    now=hclock();
    if (waiting && ((unsigned short)(waitStamp-now)>=96 || (frame && ++waitFrames>=2))) {
        waiting=0;
        lead_off();
        now=hclock();
    }
    for (i=0;i<audible_count();i++) {
        v=&voices[i];
        if (!v->span) continue;
        if(i==2) poll_rx();
        elapsed=(unsigned short)(v->stamp-now);
        if (elapsed>=v->span || (frame && ++v->frames>=2)) {
            v->span=0;
            write_sum(i,v->goal);
        } else {
            t=elapsed;
            duration=v->span;
            write_sum(i,(v->origin*(duration-t)+v->goal*t+duration/2)/duration);
        }
    }
}




