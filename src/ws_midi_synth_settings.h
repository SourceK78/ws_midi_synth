/* One versioned record. Validate every field before changing live state. */
/* v5/v6 fit one 128-byte block. v1-v4 used 65 bytes. */
#define OLD_SIZE 65
#define CFG_SIZE 125
static unsigned char cfg[CFG_SIZE];
static int payload(void){return cfg[2]>=5 ? CFG_SIZE-2 : OLD_SIZE-2;}
static unsigned cfg_sum(void)
{
    unsigned s=0;
    int i;
    for(i=0;i<payload();i++) s=(s*31u+cfg[i])&65535u;
    return s;
}
static int settings(int load)
{
    int i,j,k=0,apply=0,*q,a,d,r,t;
    unsigned s;
    if(load){
        s=cfg_sum();
        if(cfg[payload()]!=(s&255) || cfg[payload()+1]!=(s>>8)) return 0;
        if(cfg[0]!='W'||cfg[1]!='S'||(cfg[2]<1 || cfg[2]>6)) return 0;
    } else {
        cfg[0]='W'; cfg[1]='S'; cfg[2]=6;
    }
#define ITEM(v,maxval) do { if(!load) cfg[k]=(unsigned char)(v);     else if(cfg[k]>(maxval)) return 0;     else if(apply) (v)=cfg[k]; ++k; } while(0)
#define PACK(v,mask,slot) do { \
    if(!load) cfg[k]=(unsigned char)((v)+8*pans[slot]); \
    else if(cfg[2]<3){ \
        if(cfg[k]>(mask)) return 0; \
        if(apply){ (v)=cfg[k]; pans[slot]=(slot)==3?0:10; } \
    } else { \
        if((cfg[k]&7)>(mask) || (cfg[k]>>3)>((slot)==3?10:20)) return 0; \
        if(apply){ (v)=cfg[k]&7; pans[slot]=cfg[k]>>3; } \
    } \
    ++k; \
} while(0)
    for(apply=0;apply<=load;apply++){
        k=3;
        ITEM(mode,LAYER);
        ITEM(part,3);
        if(load && cfg[4] && cfg[3]!=MULTI && cfg[3]!=LAYER) return 0;
        ITEM(enabled,1);
        /* v4 uses the retired SPK bits for independent CH4 noise switches. */
        if(!load) cfg[k]=guardIndex+4*multiNoise+8*layerNoise+16*gainIndex;
        else if(cfg[2]==1 && cfg[k]>3) return 0;
        else if(apply){
            guardIndex=cfg[k]&3;
            multiNoise=cfg[2]>=4 && (cfg[k]&4);
            layerNoise=cfg[2]>=4 && (cfg[k]&8);
            gainIndex=cfg[2]==1 ? 10 : cfg[k]>>4;
        }
        ++k;
        for(i=0;i<4;i++){
            /* v3 uses five spare high bits per field for pan. */
            if(cfg[2]>=5){
                ITEM(tone[i],(cfg[2]==5?15:WAVE_COUNT-1));
                ITEM(muted[i],1);
                ITEM(layerWave[i],(cfg[2]==5?15:WAVE_COUNT-1));
            } else {
                PACK(tone[i],3,i);
                PACK(muted[i],1,i+4);
                PACK(layerWave[i],3,i+8);
            }
            if(cfg[2]==6){
                if(!load) cfg[k]=layerMute[i]+2*layerEnv[i];
                else if(cfg[k]>3) return 0;
                else if(apply){ layerMute[i]=cfg[k]&1; layerEnv[i]=cfg[k]>>1; }
                ++k;
                ITEM(mix[i],100);
                continue;
            }
            ITEM(layerMute[i],1);
            ITEM(layerEnv[i],1);
            ITEM(mix[i],100);
            for(j=0;j<4;j++){
                ITEM(preset[i][j],j==SUS?100:19);
                ITEM(layerShape[i][j],j==SUS?100:19);
            }
        }
        if(cfg[2]>=5){
            for(i=0;i<12;i++) ITEM(pans[i],i==3?10:20);
            /* v6 packs A,D,R into 15 bits plus one sustain byte. */
            if(cfg[2]==6) for(i=0;i<WAVE_COUNT+4;i++){
                q=i<WAVE_COUNT?preset[i]:layerShape[i-WAVE_COUNT];
                if(!load){
                    t=q[ATT]+32*q[DEC]+1024*q[REL];
                    cfg[k]=t&255; cfg[k+1]=t>>8; cfg[k+2]=q[SUS];
                } else {
                    if(cfg[k+1]>127) return 0;
                    t=cfg[k]+256*cfg[k+1];
                    a=t&31; d=(t>>5)&31; r=t>>10;
                    if(a>19 || d>19 || r>19 || cfg[k+2]>100) return 0;
                    if(apply){q[ATT]=a;q[DEC]=d;q[REL]=r;q[SUS]=cfg[k+2];}
                }
                k+=3;
            }
            else for(i=4;i<16;i++)
                for(j=0;j<4;j++) ITEM(preset[i][j],j==SUS?100:19);
        }
    }
#undef ITEM
#undef PACK
    if(k!=payload()) return 0;
    if(!load){
        s=cfg_sum();
        cfg[k]=s&255; cfg[k+1]=s>>8;
    }
    return 1;
}
static unsigned char factory[sizeof cfg];
static void factory_settings(int restore)
{
    int i;
    if(!restore) settings(0);
    for(i=0;i<sizeof cfg;i++){
        if(restore) cfg[i]=factory[i];
        else factory[i]=cfg[i];
    }
    if(restore) settings(1);
}
#ifndef PANEL_TEST
#include <sys/fcntl.h>
#define CFG_FILE "/ram0/wsmidi"
static void load_settings(void)
{
    int fd=open(CFG_FILE,O_RDONLY,0);
    if(fd<0) return;
    if(read(fd,(char *)cfg,OLD_SIZE)==OLD_SIZE){
        if(cfg[2]<5 || read(fd,(char *)cfg+OLD_SIZE,CFG_SIZE-OLD_SIZE)==CFG_SIZE-OLD_SIZE)
            settings(1);
    }
    close(fd);
}
static int save_settings(void)
{
    int n,fd=open(CFG_FILE,O_WRONLY,0);
    if((unsigned)fd==E_FS_FILE_NOT_FOUND){
        if(creat(CFG_FILE,FMODE_R|FMODE_W,1)!=0) return 0;
        fd=open(CFG_FILE,O_WRONLY,0);
    }
    if(fd<0) return 0;
    settings(0);
    n=write(fd,(char *)cfg,sizeof cfg);
    return close(fd)==0 && n==sizeof cfg;
}
#endif
