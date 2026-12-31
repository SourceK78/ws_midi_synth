/* Native 224 x 144 WonderSwan LCD. Tile rows contain alternating bitplanes.
   Each 8x8 cell owns its pattern; the first 8 patterns are left untouched. */
#define INK 0
#define DARK 1
#define PALE 2
#define PAPER 3
#define FULL_UI 4095U
#define HEADER 1U
#define PLOT 2U
#define FADER(n) (4U << (n))
#define OSC 64U
#define MIXER 128U
#define GUARD 256U
#define FOOT 512U
#define BADGE 1024U
#define ENV 2048U
static unsigned char panel[18][448];
static unsigned redraw,dirty[18];
static int browsing,originalWave,originalNoise;
static int statsPage,resetHold;
static unsigned char letters[][5]={
 {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30},
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67},
 {99,19,8,100,99},{8,8,8,8,8},{8,8,62,8,8},{64,32,16,8,4},
 {0,8,20,34,0},{0,34,20,8,0},{0,0,0,0,0}
};

static char *envName[]={"ATTACK","DECAY","SUSTAIN","RELEASE"};
static char *modeName[]={"LEGATO","MONO","POLY","MULTI","UNISON","LAYER"};
static char *shortName[]={"A","D","S","R"};
static char *partName[]={"1","2","3","4"};

static void pixel(int x,int y,int color)
{
    unsigned char *p;
    unsigned mask;
#ifdef PANEL_TEST
    assert(x>=0 && x<224 && y>=0 && y<144);
#endif
    p=panel[y>>3]+((x&248)<<1)+((y&7)<<1);
    mask=128>>(x&7);
    if(color&1) p[0]|=mask; else p[0]&=~mask;
    if(color&2) p[1]|=mask; else p[1]&=~mask;
}
static void rect(int x,int y,int w,int h,int color)
{
    unsigned char *p;
    int end=x+w, i, stop=y+h;
    unsigned mask;
#ifdef PANEL_TEST
    assert(x>=0 && y>=0 && end<=224 && stop<=144 && w>=0 && h>=0);
#endif
    if(!w || !h) return;
    for(;y<stop;y++) {
        p=panel[y>>3]+((x&248)<<1)+((y&7)<<1);
        for(i=x&248;i<end;i+=8,p+=16) {
            if(i>=x && i+8<=end) {
                p[0]=(color&1)?255:0;
                p[1]=(color&2)?255:0;
                continue;
            }
            mask=255;
            if(i<x) mask>>=x-i;
            if(i+8>end) mask&=255<<(i+8-end);
            if(color&1) p[0]|=mask; else p[0]&=~mask;
            if(color&2) p[1]|=mask; else p[1]&=~mask;
        }
        if((y&3)==3) pump();
    }
}
static void line(int x,int y,int x1,int y1,int c)
{
    int dx=x1-x,dy=y1-y,sx=1,sy=1,e,k;
    if(dx<0){dx=-dx;sx=-1;}
    if(dy<0){dy=-dy;sy=-1;}
    e=dx-dy;
    for(;;){
        pixel(x,y,c);
        if(x==x1 && y==y1) break;
        k=e*2;
        if(k> -dy){e-=dy;x+=sx;}
        if(k<dx){e+=dx;y+=sy;}
    }
}
static int glyph(char ch)
{
    if(ch>='0' && ch<='9') return ch-'0';
    if(ch>='A' && ch<='Z') return ch-'A'+10;
    if(ch=='%') return 36;
    if(ch=='-') return 37;
    if(ch=='+') return 38;
    if(ch=='/') return 39;
    if(ch=='<') return 40;
    if(ch=='>') return 41;
    return 42;
}
static void label(int x,int y,char *s,int c)
{
    int i,j,b;
    unsigned char *p;
    while(*s) {
        p=letters[glyph(*s++)];
        for(i=0;i<5;i++){
            b=p[i];
            for(j=0;b;j++,b>>=1) if(b&1) pixel(x+i,y+j,c);
        }
        x+=6;
        pump();
    }
}
static int width(char *s)
{
    int n=0;
    while(*s++) n+=6;
    return n;
}
static void center(int x,int y,char *s,int c)
{
    label(x-width(s)/2+1,y,s,c);
}
static char *digits(unsigned value)
{
    static char buf[6];
    int i=5;
    do {
        buf[--i]='0'+value%10;
        value/=10;
    } while(value);
    return buf+i;
}
static void unit(int x,int y,int value,int percent,int color)
{
    char *s=digits(value);
    int u=percent ? 6 : 10;
    x-=(width(s)+u)/2;
    label(x,y,s,color);
    x+=width(s);
    if(percent) label(x,y,"%",color);
    else {
        /* Small 'ms' suffix. */
        rect(x,y+3,5,1,color);
        rect(x,y+3,1,4,color);rect(x+2,y+3,1,4,color);rect(x+4,y+3,1,4,color);
        rect(x+6,y+2,3,1,color);pixel(x+6,y+3,color);
        rect(x+6,y+4,3,1,color);pixel(x+8,y+5,color);rect(x+6,y+6,3,1,color);
    }
}
static void mark(int y,int rows)
{
    int i;
    for(i=y;i<y+rows;i++) dirty[i]=1;
}
static void tabs(void)
{
    int i,x,on,off,c;
    rect(0,16,224,16,INK);
    for(i=0;i<4;i++){
        x=i*56;
        on=(part==i);
        off=mode==LAYER ? layerMute[i] : muted[i];
        c=on ? INK : PAPER;
        if(i && mode!=MULTI && mode!=LAYER) c=PALE;
        rect(x+1,19,54,on?13:12,on?PALE:DARK);
        rect(x+3,18,50,1,on?PALE:DARK);
        if(on && field==1) {
            rect(x+4,16,48,2,PAPER);
            rect(x+3,20,48,10,PAPER);
        }
        if((mode==LAYER || mode==MULTI) && off) {
            line(x+6,22,x+10,26,c);line(x+10,22,x+6,26,c);
        } else if(on || mode==LAYER || mode==MULTI) rect(x+6,23,5,4,c);
        label(x+15,21,"PART",c);
        label(x+43,21,partName[i],c);
    }
    mark(2,2);
}
static void plot(void)
{
    int x,y,i,a[5],b[5],span,c,seg;
    int *p=shape_of(part);
    rect(0,32,152,3,PALE);
    rect(0,35,4,26,PALE);
    rect(148,35,4,26,PALE);
    rect(0,61,152,3,PALE);
    rect(4,35,144,26,INK);
    rect(5,36,142,1,DARK);rect(5,59,142,1,DARK);
    rect(5,37,1,22,DARK);rect(146,37,1,22,DARK);
    for(x=10;x<145;x+=8){
        for(y=39;y<59;y+=6) pixel(x,y,DARK);
        pump();
    }
    /* Time is schematic: nonzero stages follow the fader scale.
       A zero-time transition has zero width. Hold has a fixed weight. */
    a[1]=p[0] ? p[0]+3 : 0;
    a[2]=p[1] ? p[1]+3 : 0;
    a[3]=p[3] ? p[3]+3 : 0;
    span=20+a[1]+a[2]+a[3];
    a[0]=9;a[4]=142;
    a[2]=9+133*(a[1]+a[2])/span;
    a[1]=9+133*a[1]/span;
    a[3]=142-133*a[3]/span;
    b[0]=b[4]=57;b[1]=39;b[2]=b[3]=57-(18*p[2]+50)/100;
    for(i=1;i<=3;i++)
        for(y=38;y<59;y+=3) pixel(a[i],y,DARK);
    for(i=0;i<4;i++) {
        seg=field==i+2;
        c=seg || field<2 || field>5 ? PAPER : PALE;
        line(a[i],b[i],a[i+1],b[i+1],c);
        if(seg) {
            if(a[i]==a[i+1]) line(a[i]+1,b[i],a[i+1]+1,b[i+1],c);
            else line(a[i],b[i]+1,a[i+1],b[i+1]+1,c);
        }
        pump();
    }
    for(i=0;i<5;i++) {
        rect(a[i]-1,b[i]-1,3,3,PAPER);
        pixel(a[i],b[i],INK);
    }
    mark(4,4);
}
static void fader(int i)
{
    int x=4+36*i,mid=x+17,sel=field==2+i,v=shape_of(part)[i];
    int h=i==2 ? (v*28+50)/100 : (v*28+9)/19;
    int y=96-h,j;
    rect(x,64,36,64,PALE);
    if(sel) rect(x+1,64,34,61,PAPER);
    if(i) rect(x,66,1,56,DARK);
    for(j=0;j<=8;j++){
        rect(mid-11,68+3*j+(j/2),j%2?3:6,1,DARK);
        rect(mid+(j%2?9:6),68+3*j+(j/2),j%2?3:6,1,DARK);
    }
    rect(mid-1,67,3,31,INK);
    rect(mid+2,67,1,31,PAPER);
    rect(mid-8,y-4,17,10,INK);
    rect(mid-7,y-3,15,2,sel?PALE:PAPER);
    rect(mid-7,y+2,15,2,DARK);
    rect(mid-6,y,13,1,PAPER);
    if(sel) {
        rect(x+1,103,34,11,INK);
        label(x+3,105,"<",PAPER);label(x+28,105,">",PAPER);
    }
    center(mid,105,shortName[i],sel?PAPER:INK);
    unit(mid,116,i==2?v:(times[v]*40+1)/3,i==2,INK);
    mark(8,8);
}
static void badge(void)
{
    int selected=field==0;
    rect(0,0,224,16,INK);
    /* Small equalizer mark and global controls above all part tabs. */
    rect(5,6,2,4,PALE);rect(9,3,2,10,PAPER);
    rect(13,5,2,6,PAPER);rect(17,2,2,12,PALE);
    rect(21,6,2,4,PALE);
    label(29,4,"WS MIDI SYNTH",PAPER);
    label(124,4,"MODE",PALE);
    rect(154,2,68,11,selected?PAPER:DARK);
    center(188,4,modeName[mode],selected?INK:PAPER);
    if(selected){label(157,4,"<",INK);label(213,4,">",INK);}
    mark(0,2);
}
static void osc(void)
{
    int w=wave_of(part),x,y,i,last=0;
    static unsigned char noiseIcon[16]={0x38,0x6e,0x2a,0x9f,0xd4,0x06,0xcb,0x71,
        0xe5,0x3a,0xf6,0x82,0x4b,0x1d,0x97,0x8e};
    int noisy=part==3 && noise_on();
    unsigned char *p=noisy?noiseIcon:waves[w];
    rect(152,32,72,32,INK);
    for(i=0;i<32;i++){
        x=157+2*i;
        y=48-((p[i/2]>>((i&1)*4))&15);
        if(i) line(x-2,last,x,y,PALE);
        last=y;
    }
    if(field==WAVE_FIELD){
        rect(154,51,68,11,PAPER);
        label(155,53,"<",INK);label(215,53,">",INK);
        center(188,53,noisy?"NOISE":oscName[w],INK);
    } else center(188,53,noisy?"NOISE":oscName[w],PAPER);
    mark(4,4);
}
static void env(void)
{
    int on=env_on(part);
    rect(152,64,72,16,INK);
    label(157,68,"ADSR",PALE);
    rect(186,66,33,11,on?PAPER:DARK);
    center(202,68,on?"ON":"OFF",on?INK:PAPER);
    mark(8,2);
}
static void mixer(void)
{
    /* Index marks on a 270-degree rotary control. */
    static signed char dx[]={-8,-10,-11,-11,-10,-8,-6,-3,0,3,6,8,10,11,11,10,8};
    static signed char dy[]={8,5,2,-1,-4,-7,-9,-11,-11,-11,-9,-7,-4,-1,2,5,8};
    static int half[]={8,8,8,7,7,6,5,4,2};
    int i,r=mode==LAYER?mix[part]:100,n=(r*16+50)/100;
    int c=(field>=7 && field<=9)?INK:PAPER;
    if(field==8){
        r=pans[pan_slot(part)];
        n=mode==UNISON?(r*16+5)/10:(r*16+10)/20;
    }
    if(field==9){r=50+10*gainIndex;n=(gainIndex*16+7)/15;}
    rect(152,80,72,32,INK);
    rect(154,80,68,31,(field>=7 && field<=9)?PAPER:DARK);
    for(i=0;i<=16;i++) pixel(171+dx[i],96+dy[i],i<=n?c:PALE);
    for(i=-8;i<=8;i++) {
        int k=half[i<0?-i:i];
        rect(171-k,96+i,2*k+1,1,INK);
    }
    line(171,96,171+dx[n]*7/10,96+dy[n]*7/10,PAPER);
    rect(170,95,3,3,PAPER);
    if(field==8){
        if(mode==UNISON){
            center(202,86,"WIDTH",c);
            unit(202,98,r*10,1,c);
        } else {
            center(202,86,"PAN",c);
            if(r==10) center(202,98,"C",c);
            else {
                i=r<10?10-r:r-10;
                label(i==10?191:194,98,r<10?"L":"R",c);
                label(i==10?197:200,98,digits(i*10),c);
            }
        }
    } else {
        center(202,86,field==9?"GAIN":"MIX",c);
        unit(202,98,r,1,c);
    }
    mark(10,4);
}
static void guard_box(void)
{
    int c=field==6?INK:PAPER;
    rect(152,112,72,16,INK);
    if(field==6) rect(154,114,68,12,PAPER);
    label(157,117,"GUARD",c);
    unit(205,117,guardMs[guardIndex],0,c);
    mark(14,2);
}
static void keycap(int x,char *key,char *name)
{
    rect(x,130,11,11,PALE);
    label(x+3,132,key,INK);
    label(x+14,132,name,PAPER);
}
static void footer(void)
{
    int tabsOn=mode==LAYER || mode==MULTI;
    char *s;
    rect(0,128,224,16,INK);
    if(field==0) s="MODE";
    else if(field==1) s="PART";
    else if(field==WAVE_FIELD) s="WAVE";
    else if(field==6) s="GUARD";
    else if(field==7) s="MIX";
    else if(field==8) s=mode==UNISON?"WIDTH":"PAN";
    else if(field==9) s="GAIN";
    else s=envName[field-2];
    keycap(3,"X",s);
    keycap(66,"Y","WAVE");
    keycap(116,"A",field==WAVE_FIELD?"BANK":field==1 && tabsOn ? "MUTE" : "ADSR");
    keycap(168,"B","STATS");
    mark(16,2);
}
static void stats(void)
{
    static char *tags[]={"NOTE ON","NOTE OFF","BREATH","TIES","VEL START","OVERRUN"};
    unsigned values[6];
    int i,y;
    values[0]=notes;values[1]=offs;values[2]=controls;
    values[3]=ties;values[4]=fallbacks;values[5]=overruns;
    rect(0,0,224,144,INK);
    label(8,5,"MIDI MONITOR",PAPER);
    label(155,5,"9600 BPS",PALE);
    for(i=0;i<6;i++){
        y=19+i*17;
        rect(6,y,212,16,i==5 && overruns?PAPER:PALE);
        label(14,y+5,tags[i],INK);
        label(171,y+5,digits(values[i]),INK);
    }
    keycap(3,"B","BACK");keycap(52,"A","WAVE RX");label(116,132,"HOLD Y1+Y4  RESET",PAPER);
    if(statsPage==2){
        rect(0,16,224,128,INK);
        rect(8,32,208,69,PALE);
        rect(10,34,204,65,DARK);
        center(112,44,"RESET ALL SETTINGS",PAPER);
        center(112,64,"ALL MODES AND PARTS",PALE);
        center(112,80,"START SAVES ON EXIT",PALE);
        keycap(24,"A","RESET");keycap(130,"B","CANCEL");
    }
    mark(0,18);
}
static void bank_screen(void)
{
    int w=wave_of(part),i,y,v,last=0,b=w/8;
    unsigned char *p=waves[w];
    static char *groups[]={"00-07","08-15","16-23"};
    rect(0,0,224,144,INK);
    label(6,5,"WAVE BANK",PAPER);
    center(115,5,modeName[mode],PALE);
    label(173,5,"PART",PALE);label(205,5,partName[part],PAPER);
    for(i=0;i<3;i++){
        rect(2+74*i,17,72,14,b==i?PAPER:DARK);
        center(38+74*i,21,groups[i],b==i?INK:PAPER);
    }
    for(i=0;i<8;i++){
        y=34+i*12;
        v=i+8*b;
        rect(2,y,86,11,v==w?PAPER:DARK);
        label(6,y+2,digits(v),v==w?INK:PALE);
        label(26,y+2,oscName[v],v==w?INK:PAPER);
    }
    rect(92,34,130,95,DARK);
    center(157,40,oscName[w],PAPER);
    rect(94,53,126,55,INK);
    for(i=0;i<32;i++){
        y=103-3*((p[i/2]>>((i&1)*4))&15);
        if(!(i%8)) line(95+i*4,55,95+i*4,105,DARK);
        if(i) line(91+i*4,last,95+i*4,y,PAPER);
        last=y;
    }
    center(157,115,"32 SAMPLES / 4 BIT",PALE);
    keycap(3,"X","TONE");keycap(59,"Y","BANK");
    keycap(116,"A","SET");keycap(168,"B","CANCEL");
    mark(0,18);
}
static void wb_screen(void)
{
    static char *status[]={"","WAITING","RECEIVING","SAVED","DATA ERROR","SAVE ERROR"};
    rect(0,0,224,144,INK);
    label(6,5,"WAVE TRANSFER",PAPER);
    label(164,5,"9600 BPS",PALE);
    rect(4,19,216,14,PALE);
    center(112,23,"EXTFRIEND / WAVES 04-23",INK);
    center(112,49,status[wbMode],PAPER);
    if(wbMode==WB_DONE){
        center(112,71,"20 WAVES VERIFIED",PALE);
        center(112,91,"B TO PLAY",PAPER);
    } else if(wbMode==WB_IO) center(112,77,"CHECK RAM0 FREE SPACE",PAPER);
    else if(wbMode==WB_BAD) center(112,77,"CHECK LINK AND RETRY",PAPER);
    else center(112,77,wbMode==WB_WAIT?"SEND FROM WAVE EDITOR":"KEEP CONNECTED",PALE);
    keycap(4,"B","BACK");
    if(wbMode>=WB_DONE) keycap(120,"A","RETRY");
    mark(0,18);
}
static void paint(void)
{
    int i;
    if(!redraw) return;
    if(wbMode) wb_screen();
    else if(browsing) bank_screen();
    else if(statsPage) stats();
    else {
        if(redraw==FULL_UI) {
            rect(0,64,4,64,PALE);
            rect(148,64,4,64,PALE);
        }
        if(redraw&HEADER) tabs();
        if(redraw&PLOT) plot();
        for(i=0;i<4;i++) if(redraw&FADER(i)) fader(i);
        if(redraw&BADGE) badge();
        if(redraw&OSC) osc();
        if(redraw&ENV) env();
        if(redraw&MIXER) mixer();
        if(redraw&GUARD) guard_box();
        if(redraw&FOOT) footer();
    }
    redraw=0;
}

