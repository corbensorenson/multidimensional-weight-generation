/* Expand the fixed SQ13 shift-34 export to CUBN. C11, no engine or model library. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { WIDTH=64, LIST_BYTES=112*WIDTH*2, TAIL=192*2+4, SIZE=16+LIST_BYTES+TAIL };

static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

/* CRC-32/ISO-HDLC over the first 12 bytes and the body. */
static int valid(const uint8_t *p) {
    if (memcmp(p,"SQ13",4) || p[4]!=WIDTH || p[5]!=4 || p[6]!=12 ||
        p[7]!=34 || u32(p+8)!=SIZE) return 0;
    uint32_t crc=UINT32_MAX;
    for (int i=0; i<SIZE; i++) {
        if (i>=12 && i<16) continue;
        crc ^= p[i];
        for (int j=0; j<8; j++)
            crc = (crc>>1) ^ ((crc&1) ? UINT32_C(0xedb88320) : 0);
    }
    return (crc ^ UINT32_MAX)==u32(p+12);
}

static int64_t factor(const uint8_t *p, int row, int h) {
    const uint8_t *v=p+16+2*(WIDTH*row+h);
    int32_t x=v[0]+256*(int32_t)v[1];
    return x>=32768 ? x-65536 : x;
}

/* |sum| <= 4 * 32768^3 = 2^47. Round the magnitude once, then restore sign. */
static int32_t nearest(int64_t sum) {
    const uint64_t half=UINT64_C(1)<<33;
    uint64_t a=(uint64_t)(sum<0 ? -sum : sum);
    int32_t q=(int32_t)(a>>34);
    uint64_t rem=a & (2*half-1);
    if (rem>half || (rem==half && (q&1))) ++q;
    return sum<0 ? -q : q;
}

static int expand(const uint8_t *p, FILE *out) {
    const uint8_t header[8]={'C','U','B','N',WIDTH,0,0,0};
    if (fwrite(header,1,sizeof header,out)!=sizeof header) return 0;
    for (int piece=0; piece<12; piece++)
    for (int rank=0; rank<8; rank++)
    for (int file=0; file<8; file++) {
        uint8_t row[WIDTH*2];
        for (int h=0; h<WIDTH; h++) {
            int64_t sum=0;
            for (int k=0; k<4; k++)
                sum += factor(p,12*k+piece,h) * factor(p,48+8*k+rank,h)
                     * factor(p,80+8*k+file,h);
            uint16_t w=(uint16_t)nearest(sum);
            row[2*h]=(uint8_t)w;
            row[2*h+1]=(uint8_t)(w>>8);
        }
        if (fwrite(row,1,sizeof row,out)!=sizeof row) return 0;
    }
    return fwrite(p+16+LIST_BYTES,1,TAIL,out)==TAIL;
}

int main(int argc, char **argv) {
    if (argc!=3) { fputs("usage: expand INPUT NEW_OUTPUT\n",stderr); return 2; }
    FILE *in=fopen(argv[1],"rb");
    if (!in) { perror("input"); return 3; }
    uint8_t packet[SIZE];
    int ok=fread(packet,1,SIZE,in)==SIZE && fgetc(in)==EOF && !ferror(in);
    if (fclose(in) || !ok || !valid(packet)) {
        fputs("invalid SQ13 packet\n",stderr); return 4;
    }
    FILE *out=fopen(argv[2],"wbx");
    if (!out) { perror("new output"); return 5; }
    ok=expand(packet,out);
    if (fclose(out) || !ok) { fputs("incomplete output\n",stderr); return 6; }
    return 0;
}
