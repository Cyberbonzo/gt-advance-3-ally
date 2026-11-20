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
/* Reproject each 64x64 half of an opponent from the original texture. */
static uint16_t read16(const uint8_t *p) {
    return (uint16_t)(p[0] | ((unsigned)p[1] << 8));
}

static void draw_rivals(uint32_t *out, const uint32_t *surface, const uint8_t *oam,
                        const uint8_t *tiles, const uint8_t *palette, const uint8_t *ids) {
    const double scale = H / 160.0, left = W * .5 - 120.0 * scale;
    for (int i = 127; i >= 0; --i) {
        if (!ids[i]) continue;
        const uint8_t *obj = oam + i * 8;
        unsigned y = obj[0], attr1 = read16(obj+2), attr2 = read16(obj+4);
        const uint8_t *matrix = oam + 32*((attr1 >> 9) & 31);
        double pa = (int16_t)read16(matrix+6) / 256.0;
        double pd = (int16_t)read16(matrix+30) / 256.0;
        int pos_x = attr1 & 511, pos_y = y >= 160 ? (int)y-256 : (int)y;
        if (pos_x >= 264) pos_x -= 512;
        double cx = pos_x + 32.0, cy = pos_y + 32.0;
        double rx = fmin(32., 32.5/fabs(pa)), ry = fmin(32., 32.5/pd);
        int x0 = (int)fmax(0., floor(left + scale*(cx-rx)));
        int x1 = (int)fmin(W, ceil(left + scale*(cx+rx)));
        int y0 = (int)fmax(0., floor(scale*(cy-ry)));
        int y1 = (int)fmin(H, ceil(scale*(cy+ry)));
        if (x0 >= x1 || y0 >= y1) continue;
        const uint8_t *base = tiles + 32*(attr2 & 1023);
        uint32_t colors[16] = {0};
        for (unsigned j=1; j<16; j++) {
            colors[j] = rgb[read16(palette + 2*(16*(attr2>>12)+j)) & 32767];
        }
        // A transparent guard texel allows filtering the silhouette without a dark fringe.
        uint32_t image[66][66] = {{0}};
        for (int ty=0; ty<64; ty++) {
            for (int tx=0; tx<64; tx++) {
                int tile = (ty/8)*8 + tx/8;
                unsigned pair = base[tile*32 + 4*(ty%8) + (tx%8)/2];
                image[ty+1][tx+1] = colors[(pair >> (4*(tx%2))) & 15];
            }
        }
        int columns[W], fractions[W];
        for (int x=x0; x<x1; x++) {
            double u = ((x+.5-left)/scale-cx)*pa + 32.5;
            int col = (int)floor(u);
            columns[x] = col < 0 || col >= 65 ? -1 : col;
            fractions[x] = (int)((u-col)*256);
        }
        for (int yout=y0; yout<y1; yout++) {
            double v = ((yout+.5)/scale-cy)*pd + 32.5;
            int row = (int)floor(v);
            if (row<0 || row>=65) continue;
            int fy = (int)((v-row)*256);
            const uint32_t *layer = surface + WIDE*((2*yout+1)*160/(2*H));
            uint32_t *dst = out + W*yout;
            for (int x=x0; x<x1; x++) {
                int col=columns[x];
                if (col < 0 || (int)(layer[gx[x]] >> 16) <= i) continue;
                int fx=fractions[x];
                int weights[4]={(256-fx)*(256-fy), fx*(256-fy), (256-fx)*fy, fx*fy};
                uint32_t texels[4]={image[row][col],image[row][col+1],image[row+1][col],image[row+1][col+1]};
                int alpha=0, red=0, green=0, blue=0;
                for (int s=0; s<4; s++) {
                    uint32_t t=texels[s];
                    if (!t) continue;
                    int w=weights[s];
                    alpha+=w; red+=w*(t&255); green+=w*((t>>8)&255); blue+=w*((t>>16)&255);
                }
                if (!alpha) continue;
                uint32_t back=dst[x]; int remain=65536-alpha;
                red=(red+remain*(back&255)+32768)>>16;
                green=(green+remain*((back>>8)&255)+32768)>>16;
                blue=(blue+remain*((back>>16)&255)+32768)>>16;
                dst[x]=0xff000000u | (uint32_t)(red | green<<8 | blue<<16);
            }
        }
    }
}


unsigned gt_render_frame_v2(const uint8_t *v,const uint8_t *oam,const uint8_t *palette,const uint8_t *io,
    const uint16_t *backdrop,uint32_t mode,uint32_t *out,const uint16_t *wide,
    const int32_t rows[160][6],const uint16_t palettes[160][256], const uint32_t *surface,
    const uint8_t *rival_oam, const uint8_t *tiles_obj, const uint8_t *palette_obj, const uint8_t *ids) {
    (void)oam;(void)io;(void)backdrop;(void)palette;
    if((mode&7)!=1) return 0;
    if(!initialized){
        for(int c=0;c<32768;c++){int r=c&31,g=c>>5&31,b=c>>10&31;
            rgb[c]=0xff000000u|((b*255/31)<<16)|((g*255/31)<<8)|(r*255/31);}
        for(int x=0;x<W;x++)gx[x]=(int)floor(144.0+(x+.5-W*.5)*160.0/H);
        initialized=1;
    }
    static unsigned frame;
    uint16_t base[WIDE*NATIVE_H];
    int have_rivals=0;
    for(int i=0;i<128;i++) have_rivals |= ids[i];
    if(have_rivals) {
        for(int p=0;p<WIDE*NATIVE_H;p++) base[p]=(surface[p]>>16) ? (uint16_t)surface[p] : wide[p];
        wide=base;
    }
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
    if(have_rivals) draw_rivals(out,surface,rival_oam,tiles_obj,palette_obj,ids);
    ++frame;
    if(frame%180==1 && getenv("GT_ADVANCE_VIDEO_LOG"))
        fprintf(stderr,"GT frame %u: road rows %d/1080\n",frame,detailed);
    return frame?frame:1;
}
