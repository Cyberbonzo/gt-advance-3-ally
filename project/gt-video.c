/* Road projection and metric HUD for GT Advance 3 (A2GE). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
enum { W=1920, H=1080, NATIVE_H=160, WIDE=288 };
static uint32_t rgb[32768];
static int gx[W];
static int initialized;
unsigned gt_render_frame(const uint8_t *v,const uint8_t *oam,const uint8_t *palette,const uint8_t *io,
    const uint16_t *backdrop,uint32_t mode,uint32_t *out,const uint16_t *wide,
    const int32_t rows[160][6],const uint16_t palettes[160][256]) {
    (void)oam;(void)io;(void)backdrop;(void)palette;
    if((mode&7)!=1) return 0;
    if(!initialized){
        for(int c=0;c<32768;c++){int r=c&31,g=c>>5&31,b=c>>10&31;
            rgb[c]=0xff000000u|((b*255/31)<<16)|((g*255/31)<<8)|(r*255/31);}
        for(int x=0;x<W;x++)gx[x]=(int)floor(144.0+(x+.5-W*.5)*160.0/H);
        initialized=1;
    }
    static unsigned frame;
    int detailed=0;
    for(int y=0;y<H;y++){
        const double py=(y+.5)*160.0/H;
        const int sy=(int)py;
        const uint16_t *coarse=wide+WIDE*sy;
        uint32_t *dst=out+y*W;
        if(!(rows[sy][5]&0x400)){
            for(int x=0;x<W;x++) dst[x]=rgb[coarse[gx[x]]&32767];
            continue;
        }
        const int cnt=rows[sy][4],size=128<<((cnt>>14)&3),mask=size-1;
        const unsigned map=((cnt>>8)&31)*2048,tiles=((cnt>>2)&3)*0x4000;
        int j=(int)floor(py-.5),k=j+1;
        double f=py-.5-j;
        if(j<0||k>=160||rows[j][4]!=cnt||rows[k][4]!=cnt||!(rows[j][5]&rows[k][5]&0x400)){j=k=sy;f=0;}
        double col0=.5*160.0/H+(240.0-W*160.0/H)*.5-.5;
        int32_t advance[2];uint32_t origin[2];
        for(int axis=0;axis<2;axis++){
            int delta=rows[k][axis]-rows[j][axis];
            if(cnt&0x2000){int period=size*256;delta=((delta+period/2)&(period-1))-period/2;}
            double slope=rows[j][axis+2]+f*(rows[k][axis+2]-rows[j][axis+2]);
            double first=rows[j][axis]+f*delta+col0*slope;
            origin[axis]=(uint32_t)(int64_t)llround(first*256);
            advance[axis]=(int32_t)lrint(slope*(160.0/H)*256);
        }
        uint32_t u=origin[0],t=origin[1]; const uint16_t *pal=palettes[sy];
        for(int x=0;x<W;x++,u+=advance[0],t+=advance[1]){
            uint16_t c=coarse[gx[x]];
            if(c&0x8000){
                unsigned tx=(u>>16)&mask,ty=(t>>16)&mask;
                if((cnt&0x2000)||((u>>16)<(unsigned)size&&(t>>16)<(unsigned)size)){
                    unsigned entry=map+(ty>>3)*(size>>3)+(tx>>3);
                    unsigned index=tiles+64*v[entry&65535]+8*(ty&7)+(tx&7);
                    unsigned ink=index<65536?v[index]:0;
                    if(ink)c=pal[ink];
                }
            }
            dst[x]=rgb[c&32767];
        }
        detailed++;
    }
    ++frame;
    if(frame%180==1 && getenv("GT_ADVANCE_VIDEO_LOG"))
        fprintf(stderr,"GT frame %u: road rows %d/1080\n",frame,detailed);
    return frame?frame:1;
}
