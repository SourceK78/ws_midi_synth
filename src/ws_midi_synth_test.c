#define PANEL_TEST
#include "ws_midi_synth.c"
#include <string.h>
static unsigned char scratch[18][448];
static void press(int key)
{
    int i;
    for(i=0;i<18;i++) dirty[i]=0;
    keys(key,key);
    keys(0,0);
    paint();
    for(i=0;i<18;i++){
        if(!dirty[i]) assert(!memcmp(panel[i],scratch[i],448));
    }
    memcpy(scratch,panel,sizeof panel);
    redraw=FULL_UI;
    paint();
    assert(!memcmp(panel,scratch,sizeof panel));
}
static void save_img(char *file)
{
    FILE *f=fopen(file,"wb");
    assert(f);
    fwrite(panel,1,sizeof panel,f);fclose(f);
}
static void begin_rx(void)
{
    int i;
    unsigned char q[]={240,125,87,50,247};
    wb_enter();
    for(i=0;i<5;i++) wb_rx(q[i]);
    assert(wbReply==WB_READY);
}
static void transfer_test(void)
{
    int i,n;
    unsigned char buf[980],fixed[4][16],bank[WB_SIZE];
    FILE *f;
    assert(wb_crc((unsigned char *)"123456789",9)==0x29b1);
    wb_load();
    assert(wbSlot==-1);
    for(i=0;i<4;i++) memcpy(fixed[i],waves[i],16);
    memcpy(bank,wbRecord,WB_SIZE);
    press(KEY_B);press(KEY_A);
    assert(wbMode==WB_WAIT);save_img("waiting.raw");
    begin_rx();wb_rx('1');
    for(i=0;i<230;i++) keys(0,0);
    assert(wbMode==WB_BAD && wbSlot==-1);
    press(KEY_A);assert(wbMode==WB_WAIT);
    press(KEY_B);assert(!wbMode && !statsPage);
    f=fopen("transfer.frame","rb");
    if(!f) return;
    n=fread(buf,1,sizeof buf,f);fclose(f);
    assert(n==967);
    begin_rx();
    for(i=0;i<n;i++) wb_rx(i==82?buf[i]^1:buf[i]);
    assert(wbMode==WB_BAD && wbSlot==-1);
    begin_rx();for(i=0;i<n;i++) wb_rx(buf[i]);
    assert(wbMode==WB_DONE && wbSlot==0 && wbGeneration==1);
    assert(!strcmp(oscName[4],"FIRST") && !strcmp(oscName[23],"LAST"));
    assert(waves[4][0]==16 && waves[23][0]==239);
    for(i=0;i<4;i++) assert(!memcmp(fixed[i],waves[i],16));
    memcpy(wbRecord,bank,WB_SIZE);wb_apply();wb_load();
    assert(!strcmp(oscName[4],"FIRST") && wbSlot==0);
    wbFail=1;begin_rx();for(i=0;i<n;i++) wb_rx(buf[i]);
    assert(wbMode==WB_IO && wbSlot==0);
    wbFail=2;begin_rx();for(i=0;i<n;i++) wb_rx(buf[i]);
    assert(wbMode==WB_IO && wbSlot==0);
    wbFail=0;begin_rx();for(i=0;i<n;i++) wb_rx(buf[i]);
    assert(wbMode==WB_DONE && wbSlot==1 && wbGeneration==2);
    memcpy(wbRecord,bank,WB_SIZE);wb_apply();wb_load();
    assert(wbSlot==1);
    wbDisk[1][22]^=1;
    memcpy(wbRecord,bank,WB_SIZE);wb_apply();wb_load();
    assert(wbSlot==0 && !strcmp(oscName[23],"LAST"));
    puts("Bank transfer and recovery passed");
}
int main(void)
{
    int m,f,j;
    factory_settings(0);
    configure();redraw=FULL_UI;paint();
    memcpy(scratch,panel,sizeof panel);
    save_img("ws_midi_synth_start.raw");
    press(KEY_X3); assert(field==WAVE_FIELD);
    for(j=0;j<WAVE_COUNT;j++){
        assert(wave_of(0)==j && strlen(oscName[j])<=8);
        for(m=0;m<j;m++) assert(memcmp(waves[m],waves[j],16));
        if(j==7) save_img("reed.raw");
        press(KEY_X2);
    }
    assert(wave_of(0)==0);
    press(KEY_A);press(KEY_Y3);press(KEY_X3);
    assert(browsing && wave_of(0)==17);save_img("bank.raw");
    press(KEY_B);assert(!browsing && wave_of(0)==0);
    press(KEY_A);press(KEY_X1);press(KEY_A);assert(wave_of(0)==23);
    press(KEY_Y1);press(KEY_X1);
    assert(field==1 && wave_of(0)==0);
    press(KEY_X4);assert(part==3);
    press(KEY_Y4);assert(layerNoise && !multiNoise && testChannel==0x8f && testNoise==0x18);
    assert(settings(0));layerNoise=0;assert(settings(1) && layerNoise);
    press(KEY_Y4);assert(!noise_on() && testChannel==15 && !testNoise);
    press(KEY_X2);
    press(KEY_X1);press(KEY_X4);press(KEY_X4);press(KEY_X3);press(KEY_X4);
    assert(mode==MULTI && part==3);
    press(KEY_Y4);assert(multiNoise && !layerNoise && testChannel==0x8f);
    save_img("noise.raw");
    press(KEY_X3);press(KEY_A);press(KEY_Y3);press(KEY_B);
    assert(multiNoise && testChannel==0x8f);press(KEY_X1);
    press(KEY_X1);press(KEY_X4);
    assert(mode==POLY && testChannel==15 && !testNoise);
    press(KEY_X2);assert(testChannel==0x8f);
    press(KEY_X3);press(KEY_X4);press(KEY_Y1);
    assert(!multiNoise && !testNoise && tone[3]==0);
    press(KEY_Y4);assert(!multiNoise && tone[3]==3);
    press(KEY_X1);press(KEY_X2);press(KEY_X2);press(KEY_X3);
    assert(mode==LAYER && part==0);
    press(KEY_X2);press(KEY_X2);
    assert(part==2 && mode==LAYER);
    press(KEY_X3);press(KEY_X3);press(KEY_X3);press(KEY_X3);
    assert(field==4);
    save_img("ws_midi_synth_edit.raw");
    press(KEY_B);save_img("ws_midi_synth_stats.raw");press(KEY_B);
    press(KEY_X1);press(KEY_X1);press(KEY_X1);press(KEY_X1);
    press(KEY_A);assert(layerMute[2]);press(KEY_A);
    press(KEY_X1);assert(!field);
    save_img("ws_midi_synth_mode.raw");
    for(m=0;m<6;m++){
        for(f=0;f<11;f++){
            press(KEY_X3);
            if(!field)break;
            if(field==1){
                for(j=0;j<4;j++){press(KEY_X2);press(KEY_A);press(KEY_A);}
            } else {
                for(j=0;j<22;j++)press(KEY_X4);
                for(j=0;j<22;j++)press(KEY_X2);
                press(KEY_A);press(KEY_A);
            }
            for(j=0;j<4;j++)press(KEY_Y1<<j);
        }
        assert(!field);
        press(KEY_X2);
    }
    assert(mode==LAYER && field==0);
    press(KEY_X3);
    assert(field==1 && !part);
    press(KEY_X2);
    assert(part==1);
    press(KEY_X3);assert(field==WAVE_FIELD);press(KEY_X3);
    press(KEY_X4);
    assert(field==2);
    midi(176);midi(2);midi(112);
    midi(144);midi(65);midi(95);
    press(KEY_X1);press(KEY_X1);
    press(KEY_X2);
    for(j=0;j<4;j++) assert(voices[j].gate && voices[j].key==65);
    press(KEY_B);
    for(j=0;j<4;j++) assert(!voices[j].gate);
    press(KEY_B);
    tone[0]=23;layerWave[2]=22;preset[15][2]=95;preset[23][3]=19;
    assert(settings(0));tone[0]=layerWave[2]=preset[15][2]=0;
    assert(settings(1) && tone[0]==23 && layerWave[2]==22 && preset[23][3]==19 && preset[15][2]==95);
    cfg[7]=24;cfg[123]=cfg_sum()&255;cfg[124]=cfg_sum()>>8;
    assert(!settings(1) && tone[0]==23);
    factory_settings(1);
    mode=MULTI; part=3; guardIndex=3; enabled=1;
    layerMute[1]=muted[2]=1; mix[3]=45;
    preset[0][0]=19; layerShape[3][3]=17;
    for(j=0;j<12;j++) pans[j]=j==3?10:20-j;
    gainIndex=15;
    assert(settings(0));
    for(j=0;j<12;j++) pans[j]=0;
    assert(settings(1));
    for(j=0;j<12;j++) assert(pans[j]==(j==3?10:20-j));
    memset(cfg+7,0,116);
    cfg[2]=5;cfg[7]=15;cfg[7+14+3]=1;cfg[7+28+1]=1;
    cfg[7+42+5]=45;cfg[13]=19;cfg[62]=17;cfg[121]=95;
    cfg[123]=cfg_sum()&255;cfg[124]=cfg_sum()>>8;
    assert(settings(1) && tone[0]==15 && preset[15][2]==95);
    cfg[7]=0;
    for(j=0;j<4;j++){
        cfg[7+j*14]&=7;cfg[8+j*14]&=7;cfg[9+j*14]&=7;
    }
    cfg[2]=4;
    cfg[6]|=12;
    cfg[63]=cfg_sum()&255;cfg[64]=cfg_sum()>>8;
    assert(settings(1) && multiNoise && layerNoise);
    cfg[2]=2;
    cfg[6]|=12; /* Simulate previous SPK 4. */
    cfg[63]=cfg_sum()&255; cfg[64]=cfg_sum()>>8;
    gainIndex=1;
    mode=LEGATO; part=guardIndex=enabled=0;
    layerMute[1]=muted[2]=mix[3]=0;
    preset[0][0]=layerShape[3][3]=0;
    assert(settings(1));
    assert(gainIndex==15 && guardIndex==3 && !multiNoise && !layerNoise);
    assert(pans[3]==0 && pans[9]==10 && pans[11]==10);
    cfg[2]=1; cfg[6]=3;
    cfg[63]=cfg_sum()&255; cfg[64]=cfg_sum()>>8;
    assert(settings(1) && gainIndex==10);
    assert(mode==MULTI && part==3 && guardIndex==3 && enabled);
    assert(layerMute[1] && muted[2] && mix[3]==45);
    assert(preset[0][0]==19 && layerShape[3][3]==17);
    mode=LAYER;
    cfg[62]=255;
    assert(!settings(1) && mode==LAYER);
    cfg[63]=cfg_sum()&255; cfg[64]=cfg_sum()>>8;
    assert(!settings(1) && mode==LAYER);
    mode=MONO; enabled=0; guardIndex=0;
    configure();
    key_on(0,60,64);
    assert(voices[0].current==23);
    field=9;edit(-1);assert(voices[0].current==21);
    for(j=0;j<=15;j++){
        gainIndex=j;
        for(m=0;m<=127;m++){
            voices[0].velocity=m;
            render(0,0);
            assert(voices[0].current>=0 && voices[0].current<=30);
            if(j==5) assert(voices[0].current==(m*100+211)/423 || (m==1 || m==2));
        }
    }
    assert(voices[0].current==30);
    enabled=1; preset[tone[0]][REL]=10; release_voice(0);
    assert(voices[0].current==30);
    for(j=0;j<19;j++) tick();
    assert(!voices[0].current);
    for(j=0;j<=30;j++){
        assert(stereo_level(j,0)==(j/2)*16+(j+1)/2);
        assert(stereo_level(j,-10)==((j+1)/2)*16);
        assert(stereo_level(j,10)==(j+1)/2);
    }
    mode=LEGATO;
    for(j=0;j<=20;j++){
        pans[0]=j;
        build_pan(0);
        for(m=0;m<=30;m++) assert(panTable[0][m]==stereo_level(m,j-10));
    }
    mode=UNISON; field=8; pans[3]=9;
    write_sum(0,30);write_sum(1,30);edit(1);
    assert(output[0]==240 && output[1]==15);
    mode=MULTI;part=1;gainIndex=1;
    keys(KEY_B,KEY_B);
    for(j=0;j<149;j++) keys(KEY_Y1|KEY_Y4,0);
    assert(statsPage==1);
    keys(KEY_Y1,0);
    for(j=0;j<150;j++) keys(KEY_Y1|KEY_Y4,0);
    assert(statsPage==2);
    paint();save_img("reset.raw");
    keys(KEY_B,KEY_B);
    assert(statsPage==1 && mode==MULTI && gainIndex==1);
    keys(0,0);
    for(j=0;j<150;j++) keys(KEY_Y1|KEY_Y4,0);
    keys(KEY_A,KEY_A);
    assert(!statsPage && field==1 && mode==LAYER && part==0);
    assert(gainIndex==10 && pans[3]==5 && pans[9]==3 && pans[10]==17);
    assert(!muted[2] && !layerMute[1] && mix[3]==30);
    field=8;part=1;paint();save_img("pan.raw");
    transfer_test();
    puts("All panel states and settings passed");
    return 0;
}

