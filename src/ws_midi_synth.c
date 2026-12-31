/* WS MIDI SYNTH: 504 independent planar tiles.
 * Sound output: speaker at level 1 and headphone enabled.
 * CH4: select noise mode and restart its counter with pattern 1. */
#define WS_OUTPUT 0x0f
#define WS_CH4_NOISE 0x80
#define WS_NOISE_START 0x18
#define SOFT_SQUARE
#define INITIAL_MODE LAYER
#ifdef PANEL_TEST
#include <assert.h>
#include <stdio.h>
#define KEY_X1 16
#define KEY_X2 32
#define KEY_X3 64
#define KEY_X4 128
#define KEY_Y1 256
#define KEY_Y2 (KEY_Y1<<1)
#define KEY_Y3 (KEY_Y1<<2)
#define KEY_Y4 2048
#define KEY_A 4
#define KEY_B 8
#define sound_set_wave(a,b) ((void)0)
static int testChannel,testNoise;
#define sound_set_channel(v) (testChannel=(v))
#define sound_set_noise(v) (testNoise=(v))
#define sound_set_output(v) ((void)0)
static unsigned hclock(void){return 30000;}
static int output[4];
static void hw_level(int i,int val){output[i]=val;}
static void hw_pitch(int i,int val){}
#else
#include <sys/bios.h>
static unsigned hclock(void){return timer_get_count(TIMER_HBLANK);}
static void hw_level(int i,int val){sound_set_volume(i,val);}
static void hw_pitch(int i,int val){sound_set_pitch(i,val);}
#endif
#include "ws_engine_data.h"
/* Collect serial bytes between voices without re-entering the MIDI parser. */
#ifndef PANEL_TEST
static int connected;
static unsigned last;
static unsigned char rx[32];
static unsigned head,tail;
static int rxFault;
static void poll_rx(void)
{
    int c;
    if(!connected || rxFault || ((head+1)&31)==tail) return;
    c=comm_receive_with_timeout(0);
    if((unsigned)c==ERR_SIO_OVERRUN) rxFault=1;
    else if((unsigned)c<256){

        rx[head]=(unsigned char)c;head=(head+1)&31;
    }
}
#else
#define poll_rx() ((void)0)
#endif
#include "ws_engine_core.h"
#include "ws_midi_synth_settings.h"
#include "ws_wave_transfer.h"
static int field=1,repeat;
#ifdef PANEL_TEST
static void pump(void){}

#else
static void advance_audio(void)
{
    unsigned now=(unsigned)sys_get_tick_count();
    while(now!=last){
        ++last;
        tick();
        service_ramps(1);
    }
}
static void receive(int timeout)
{
    int c,n;
    for(n=0;n<12;n++){
        if(rxFault){
            head=tail=0; rxFault=0; ++overruns; panic_all(); if(wbMode==WB_READY) wb_answer(WB_BAD);
            break;
        }
        if(tail!=head){
            c=rx[tail];tail=(tail+1)&31;
        } else {
            c=comm_receive_with_timeout(timeout);
            if((unsigned)c>=256){
                if((unsigned)c==ERR_SIO_OVERRUN){++overruns;panic_all();if(wbMode==WB_READY) wb_answer(WB_BAD);}
                break;
            }
        }
        if(wbMode) wb_rx(c); else midi(c);
        if(busy()) service_ramps(0);
        timeout=0;
    }
}
static void pump(void)
{
    if(!connected) return;
    receive(0);
    advance_audio();
    service_ramps(0);
}
#endif
static void set_channels(void)
{
    int flags=(1<<audible_count())-1;
    if(noise_on()){
        sound_set_noise(WS_NOISE_START);
        flags|=WS_CH4_NOISE;
    } else sound_set_noise(0);
    sound_set_channel(flags);
}
static void configure(void)
{
    int i,n=audible_count();
    panic_all();
    sound_set_channel(0);
    sound_set_output(WS_OUTPUT);
    for(i=0;i<n;i++){build_pan(i);sound_set_wave(i,waves[wave_of(i)]);}
    set_channels();
}
#define WAVE_FIELD 10
#include "ws_midi_synth_draw.h"
static void select_wave(int i,int shortcut)
{
    int j;
    if(part==3 && (mode==MULTI || mode==LAYER)){
        int nextNoise=shortcut && i==3 && wave_of(3)==3 && !noise_on();
        if(mode==LAYER) layerNoise=nextNoise;
        else multiNoise=nextNoise;
        set_channels();
    }
    if(mode==LAYER) layerWave[part]=i;
    else tone[part]=i;
    for(j=0;j<audible_count();j++) if((mode==LAYER ? j : port_of(j))==part){
        sound_set_wave(j,waves[i]);
        if(voices[j].gate) render(j,0);
    }
    redraw|=OSC;
    if(mode!=LAYER) redraw=FULL_UI;
}
static unsigned focus(int f)
{
    if(!f) return BADGE;
    if(f==1) return HEADER;
    if(f==WAVE_FIELD) return OSC;
    if(f==6) return GUARD;
    if(f>=7) return MIXER;
    return PLOT | FADER(f-2);
}
static void edit(int delta)
{
    int next,limit=sizeof(times)/sizeof(times[0])-1;
    int *p;
    if(field==0){
        mode=(mode+6+delta)%6;
        part=0;
        configure();
        redraw=FULL_UI;
    } else if(field==WAVE_FIELD){
        select_wave((wave_of(part)+WAVE_COUNT+delta)%WAVE_COUNT,0);
    } else if(field==1){
        if(mode!=MULTI && mode!=LAYER) return;
        part=(part+4+delta)%4;
        redraw=FULL_UI;
    } else {
        if(field==8){p=&pans[pan_slot(part)];limit=mode==UNISON?10:20;}
        else if(field==9){p=&gainIndex;limit=15;}
        else if(field==7){p=&mix[part];limit=100;delta*=5;}
        else if(field==6){p=&guardIndex;limit=3;}
        else {
            p=&shape_of(part)[field-2];
            if(field==4){limit=100;delta*=5;}
        }
        next=*p+delta;
        if(next>=0 && next<=limit){
            *p=next;
            redraw|=focus(field);
            if(field==8){
                for(next=0;next<audible_count();next++){
                    if(pan_slot(next)!=pan_slot(part)) continue;
                    build_pan(next);
                    apply_pan(next);
                }
            } else if(field==9){
                for(next=0;next<audible_count();next++) render(next,0);
            }
            else if(mode==LAYER && (field==4 || field==7)) render(part,0);
            else if(field==4 && enabled)
                for(next=0;next<audible_count();next++)
                    if(voices[next].phase==HOLD) render(next,0);
        }
    }
}
static void keys(int down,int pressed)
{
    int i,j;
    if(wbMode){
        static int shown;
        if(wbMode==WB_READY && ++wbIdle>225) wb_answer(WB_BAD);
        if(pressed&KEY_B){
            wbMode=0;statsPage=0;configure();redraw=FULL_UI;
        } else if((pressed&KEY_A) && wbMode>=WB_DONE) wb_enter();
        if(shown!=wbMode){shown=wbMode;redraw=FULL_UI;}
        return;
    }
    if(browsing){
        i=wave_of(part);
        if(pressed&(KEY_A|KEY_B)){
            if(pressed&KEY_B){
                select_wave(originalWave,0);
                if(originalNoise) select_wave(3,1);
            }
            browsing=0;
        } else if(pressed&KEY_X1) select_wave((i+23)%24,0);
        else if(pressed&KEY_X3) select_wave((i+1)%24,0);
        else if(pressed&(KEY_X4|KEY_X2)) select_wave((i+((pressed&KEY_X2)?8:16))%24,0);
        else if(pressed&KEY_Y1) select_wave(i%8,0);
        else if(pressed&KEY_Y2) select_wave(i%8+8,0);
        else if(pressed&KEY_Y3) select_wave(i%8+16,0);
        else return;
        redraw=FULL_UI;
        return;
    }
    if(!statsPage && field==WAVE_FIELD && (pressed&KEY_A)){
        originalWave=wave_of(part);
        originalNoise=part==3 && noise_on();
        if(originalNoise) select_wave(3,0);
        browsing=1;repeat=0;redraw=FULL_UI;
        return;
    }
    if(statsPage==2){
        if(pressed&KEY_B){statsPage=1;resetHold=-1;redraw=FULL_UI;}
        else if(pressed&KEY_A){
            factory_settings(1);
            configure();
            statsPage=repeat=resetHold=0;
            field=1; redraw=FULL_UI;
        }
        return;
    }
    if(pressed&KEY_B){
        resetHold=repeat=0;
        if(!statsPage) panic_all();
        statsPage=!statsPage;
        redraw=FULL_UI;
        return;
    }
    if(statsPage){
        if(pressed&KEY_A){
            panic_all();resetHold=0;wb_enter();redraw=FULL_UI;
            return;
        }
        if((down&(KEY_Y1|KEY_Y4))!=(KEY_Y1|KEY_Y4)) resetHold=0;
        else if(resetHold>=0 && ++resetHold>=150){
            statsPage=2;redraw=FULL_UI;
        }
        return;
    }
    if(pressed&KEY_A){
        if(mode==LAYER && field==1){
            layerMute[part]=!layerMute[part];
            if(layerMute[part]) target(part,0,1);
            else render(part,1);
        } else if(mode==LAYER){
            layerEnv[part]=!layerEnv[part];
            if(voices[part].gate && strength_of(part)>0) attack(part);
            else if(!layerEnv[part]){
                voices[part].phase=IDLE;
                target(part,0,1);
            }
        } else if(field==1 && mode==MULTI){
            controller(part,120,0);
            muted[part]=!muted[part];
        } else {
            enabled=!enabled;
            for(i=0;i<audible_count();i++){
                if(voices[i].gate && strength_of(i)>0) attack(i);
                else if(!enabled) cut(i);
            }
        }
        redraw|=HEADER|ENV;
    }
    for(i=0;i<4;i++) if(pressed&(KEY_Y1<<i)) select_wave(i,1);
    if(pressed&(KEY_X1|KEY_X3)){
        redraw|=focus(field)|FOOT;
        /* Traverse MODE, PART, WAVE, ADSR, GUARD, MIX, PAN, GAIN. */
        j=11;
        do {
            int pos=field==WAVE_FIELD ? 2 : (field>1 ? field+1 : field);
            pos=(pos+((pressed&KEY_X1)?j-1:1))%j;
            field=pos==2 ? WAVE_FIELD : (pos>2 ? pos-1 : pos);
        } while((field==1 && mode!=LAYER && mode!=MULTI) || (field==7 && mode!=LAYER));
        redraw|=focus(field);
    }
    if(!(down&(KEY_X2|KEY_X4))) repeat=0;
    else if(pressed&(KEY_X2|KEY_X4)){
        repeat=25;
        edit((down&KEY_X2)?1:-1);
    } else if(field>=2 && --repeat<=0){
        repeat=5;
        edit((down&KEY_X2)?1:-1);
    }
}
#ifndef PANEL_TEST
static void present(void)
{
    int r;
    if(!redraw) return;
    paint();
    for(r=0;r<18;r++) if(dirty[r]){
        font_set_colordata(8+28*r,28,panel[r]);
        dirty[r]=0;
        pump();
    }
}
static void panel_init(void)
{
    static unsigned map[28];
    int x,y;
    display_control(0);
    screen_set_scroll(SCREEN1,0,0);
    palette_set_color(0,0x0257);
    for(y=0;y<18;y++){
        for(x=0;x<28;x++) map[x]=8+28*y+x;
        screen_set_char(SCREEN1,0,y,28,1,map);
    }
    redraw=FULL_UI;
    present();
    display_control(DCM_SCR1);
}
int main(void)
{
    int down,previous=0;
    unsigned now,cancel,old_speed,pal;
    factory_settings(0);
    load_settings();
    wb_load();
    sound_init();
    configure();
    pal=palette_get_color(0);
    panel_init();
    old_speed=comm_get_baudrate();
    comm_set_baudrate(COMM_SPEED_9600);
    comm_open();
    cancel=comm_get_cancel_key();
    comm_set_cancel_key(0);
    timer_enable(TIMER_HBLANK,TIMER_AUTOPRESET,0xffff);
    connected=1;
    last=(unsigned)sys_get_tick_count();
    for(;;){
        receive(busy()?0:1);
        now=(unsigned)sys_get_tick_count();
        if(now!=last){
            down=key_press_check();
            if((down&KEY_START) && statsPage!=2 && !browsing && !wbMode) break;
            advance_audio();
            keys(down,down & ~previous);
            previous=down;
            present();
        } else service_ramps(0);
    }
    sound_set_channel(0);
    sound_set_noise(0);
    timer_disable(TIMER_HBLANK);
    comm_set_cancel_key(cancel);
    comm_close();
    comm_set_baudrate(old_speed);
    display_control(0);
    palette_set_color(0,pal);
    if(!save_settings()){
        text_screen_init();
        text_put_string(0,0,"SAVE FAILED: /ram0");
        text_put_string(0,2,"PRESS A TO EXIT");
        while(!(key_press_check()&KEY_A)) {}
    }
    return 0;
}
#endif

