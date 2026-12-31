/* Dedicated transfer screen. MIDI and the bank parser never run together.
   Disk: WB2, generation (LE16), 20 * (8 name + 16 packed), CRC16. */
#define WB_SIZE 487
#define WB_DATA 5
#define WB_WAIT 1
#define WB_READY 2
#define WB_DONE 3
#define WB_BAD 4
#define WB_IO 5
static unsigned char wbFrame[483],wbRecord[WB_SIZE],wbCheck[WB_SIZE];
static char wbNames[20][9],wbFile[]="/ram0/wb0000a";
static int wbMode,wbPos,wbHalf,wbIdle,wbHello,wbSlot=-1;
static unsigned wbGeneration;
static unsigned wb_crc(unsigned char *p,int n)
{
    unsigned v=65535U;
    int j;
    while(n--){
        v^=(unsigned)*p++<<8;
        for(j=0;j<8;j++) v=((v<<1)^((v&32768U)?4129U:0U))&65535U;
    }
    return v;
}
static void wb_put(unsigned char *p,unsigned n)
{
    p[0]=n&255; p[1]=n>>8;
}
static unsigned wb_get(unsigned char *p)
{
    return p[0]+256U*p[1];
}
static void wb_copy(unsigned char *to,unsigned char *from,int n)
{
    while(n--) *to++=*from++;
}
static int wb_valid(unsigned char *p)
{
    int i,j,k,pad,diff;
    for(i=0;i<20;i++,p+=24){
        pad=diff=0;
        if(!p[0]) return 0;
        for(j=0;j<8;j++){
            k=p[j];
            if(!k) pad=1;
            else if(pad || !((k>='A' && k<='Z') || (k>='0' && k<='9'))) return 0;
        }
        for(j=0;j<16;j++) if(p[8+j]!=(p[8]&15)*17) diff=1;
        if(!diff) return 0;
    }
    return 1;
}
static void wb_pack(void)
{
    int i,j;
    unsigned char *p=wbRecord+WB_DATA;
    for(i=0;i<20;i++,p+=24){
        for(j=0;j<8 && oscName[i+4][j];j++) p[j]=oscName[i+4][j];
        while(j<8) p[j++]=0;
        wb_copy(p+8,waves[i+4],16);
    }
}
static void wb_apply(void)
{
    int i,j;
    unsigned char *p=wbRecord+WB_DATA;
    for(i=0;i<20;i++,p+=24){
        for(j=0;j<8;j++) wbNames[i][j]=p[j];
        wbNames[i][8]=0;
        oscName[i+4]=wbNames[i];
        wb_copy(waves[i+4],p+8,16);
    }
}
#ifdef PANEL_TEST
static unsigned char wbDisk[2][WB_SIZE];
static int wbFail,wbReply;
static int wb_io(int slot,int save,unsigned char *p)
{
    if(save){
        wb_copy(wbDisk[slot],p,wbFail?100:WB_SIZE);
        return wbFail!=1;
    }
    wb_copy(p,wbDisk[slot],WB_SIZE);
    return 1;
}
#else
static int wb_io(int slot,int save,unsigned char *p)
{
    int fd,n;
    wbFile[12]='a'+slot;
    fd=open(wbFile,save?O_WRONLY:O_RDONLY,0);
    if(save && (unsigned)fd==E_FS_FILE_NOT_FOUND){
        if(creat(wbFile,FMODE_R|FMODE_W,4)!=0) return 0;
        fd=open(wbFile,O_WRONLY,0);
    }
    if(fd<0) return 0;
    if(save) n=write(fd,(char *)p,WB_SIZE);
    else n=read(fd,(char *)p,WB_SIZE);
    return close(fd)==0 && n==WB_SIZE;
}
#endif
static void wb_load(void)
{
    unsigned id,gen,delta;
    int i;
    static char hex[]="0123456789abcdef";
    wb_pack();
    id=wb_crc(wbRecord+WB_DATA,480);
    for(i=0;i<4;i++){wbFile[8+i]=hex[id&15]; id>>=4;}
    wbSlot=-1;wbGeneration=0;
    for(i=0;i<2;i++){
        if(!wb_io(i,0,wbCheck) || wbCheck[0]!='W' || wbCheck[1]!='B' || wbCheck[2]!=2 ||
           wb_get(wbCheck+485)!=wb_crc(wbCheck,485) || !wb_valid(wbCheck+WB_DATA)) continue;
        gen=wb_get(wbCheck+3);
        delta=(gen-wbGeneration)&65535U;
        if(wbSlot<0 || (delta && delta<32768U)){
            wbSlot=i;wbGeneration=gen;
            wb_copy(wbRecord,wbCheck,WB_SIZE);
        }
    }
    if(wbSlot>=0) wb_apply();
}
static int wb_save(void)
{
    int i,slot=wbSlot==0?1:0;
    unsigned gen=(wbGeneration+1U)&65535U;
    wb_pack();
    wb_copy(wbRecord+WB_DATA,wbFrame+1,480);
    if(!wb_valid(wbRecord+WB_DATA)) return WB_BAD;
    wbRecord[0]='W';wbRecord[1]='B';wbRecord[2]=2;
    wb_put(wbRecord+3,gen);
    wb_put(wbRecord+485,wb_crc(wbRecord,485));
    if(!wb_io(slot,1,wbRecord) || !wb_io(slot,0,wbCheck)) return WB_IO;
    for(i=0;i<WB_SIZE;i++) if(wbCheck[i]!=wbRecord[i]) return WB_IO;
    wbSlot=slot;wbGeneration=gen;
    wb_apply();
    return WB_DONE;
}
static void wb_answer(int state)
{
    wbMode=state;
#ifdef PANEL_TEST
    wbReply=state;
#else
    {
        char *msg=state==WB_READY?"WS2!":state==WB_DONE?"OK2!":state==WB_IO?"IO2!":"ER2!";
        int i;
        for(i=0;i<4;i++) comm_send_char(msg[i]);
    }
#endif
}
static void wb_enter(void)
{
    wbMode=WB_WAIT;
    wbHello=wbPos=wbIdle=0;wbHalf=-1;
    running=0;first=-1;
}
static void wb_rx(int c)
{
    static unsigned char hello[]={240,125,87,50,247};
    int n;
    if(wbMode==WB_WAIT){
        if(c==hello[wbHello]) wbHello++;
        else wbHello=c==240;
        if(wbHello==5) wb_answer(WB_READY);
        return;
    }
    if(wbMode!=WB_READY) return;
    wbIdle=0;
    if(c==10){
        n=1+wbFrame[0]*24;
        if(wbHalf!=-1 || wbFrame[0]!=20 || wbPos!=n+2 ||
           wb_crc(wbFrame,n)!=wb_get(wbFrame+n)){wb_answer(WB_BAD);return;}

        wb_answer(wb_save());
        return;
    }
    if(c>='0' && c<='9') c-='0';
    else if(c>='A' && c<='F') c=c-'A'+10;
    else {wb_answer(WB_BAD);return;}
    if(wbHalf<0) wbHalf=c;
    else if(wbPos>=483) wb_answer(WB_BAD);
    else {wbFrame[wbPos++]=wbHalf*16+c;wbHalf=-1;}
}
