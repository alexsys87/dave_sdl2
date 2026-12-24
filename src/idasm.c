#include "dd2.h"
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif


void StartupKbd(void) { }
void ShutdownKbd(void) { }

int NoBiosKey(int parm) {
    if (!parm) {
        for (;;) {
            if ((NBKscan & 0x80) && (NBKascii & 0xff)) break;
            platform_update();
            platform_sleep_ms(1);
        }
        {
            int ax = (int)(((NBKscan & 0x7f) << 8) | (NBKascii & 0xff));
            NBKscan &= 0x7f;
            return ax;
        }
    } else {
        int al = (int)(NBKascii & 0xff);
        int ah = (int)(NBKscan & 0x7f);
        if (!al) return 0;
        return (ah << 8) | al;
    }
}

void WaitVBL(int number) {
    platform_wait_vbl(number);
}

static const uint8_t rndtable[256] = {
    0, 8, 109, 220, 222, 241, 149, 107, 75, 248, 254, 140, 16, 66, 74, 21,
    211, 47, 80, 242, 154, 27, 205, 128, 161, 89, 77, 36, 95, 110, 85, 48,
    212, 140, 211, 249, 22, 79, 200, 50, 28, 188, 52, 140, 202, 120, 68, 145,
    62, 70, 184, 190, 91, 197, 152, 224, 149, 104, 25, 178, 252, 182, 202, 182,
    141, 197, 4, 81, 181, 242, 145, 42, 39, 227, 156, 198, 225, 193, 219, 93,
    122, 175, 249, 0, 175, 143, 70, 239, 46, 246, 163, 53, 163, 109, 168, 135,
    2, 235, 25, 92, 20, 145, 138, 77, 69, 166, 78, 176, 173, 212, 166, 113,
    94, 161, 41, 50, 239, 49, 111, 164, 70, 60, 2, 37, 171, 75, 136, 156,
    11, 56, 42, 146, 138, 229, 73, 146, 77, 61, 98, 196, 135, 106, 63, 197,
    195, 86, 96, 203, 113, 101, 170, 247, 181, 113, 80, 250, 108, 7, 255, 237,
    129, 226, 79, 107, 112, 166, 103, 241, 24, 223, 239, 120, 198, 58, 60, 82,
    128, 3, 184, 66, 143, 224, 145, 224, 81, 206, 163, 45, 63, 90, 168, 114,
    59, 33, 159, 95, 28, 139, 123, 98, 125, 196, 15, 70, 194, 253, 54, 14,
    109, 226, 71, 17, 161, 93, 186, 87, 244, 138, 20, 52, 123, 251, 26, 36,
    17, 46, 52, 231, 232, 76, 31, 221, 84, 37, 216, 165, 212, 106, 197, 242,
    98, 43, 39, 175, 254, 145, 190, 84, 118, 222, 187, 136, 120, 163, 236, 249
};

static uint16_t rndindex = 0;
static uint16_t indexi = 0, indexj = 0, LastRnd = 0;
static uint16_t RndArray[17];
static const uint16_t baseRndArray[17] = {
    1, 1, 2, 3, 5, 8, 13, 21, 54, 75, 129, 204, 323, 527, 850, 1377, 2227
};

int Rnd(int maxval) {
    uint16_t maxv = (uint16_t)maxval;
    uint16_t mask = 0xffff;
    uint16_t ax = maxv;
    uint16_t bx, si, val, out;
    int cf = 0;

    for (;;) {
        cf = (ax & 0x8000) ? 1 : 0;
        ax = (uint16_t)(ax << 1);
        if (cf) break;
        mask >>= 1;
    }
    (void)cf; /* the carry is always 1 here and becomes the adc carry below */

    bx = indexi;
    si = indexj;
    val = (uint16_t)(RndArray[bx / 2 - 1] + RndArray[si / 2 - 1] + 1);
    RndArray[bx / 2 - 1] = val;
    out = (uint16_t)(val + LastRnd);
    LastRnd = out;
    bx = (uint16_t)(bx - 2);
    if (bx == 0) bx = 34;
    si = (uint16_t)(si - 2);
    if (si == 0) si = 34;
    indexi = bx;
    indexj = si;
    out &= mask;
    while (out > maxv) out >>= 1;
    return out;
}

void InitRnd(int randomize) {
    int i;
    for (i = 0; i < 17; i++) RndArray[i] = baseRndArray[i];
    LastRnd = 0;
    indexi = 34;
    indexj = 10;
    if (randomize) {
        time_t t = time(NULL);
        uint16_t dx = (uint16_t)(((t & 0xff) << 8) | ((t >> 8) & 0xff));
        uint16_t cx = (uint16_t)(((t >> 16) & 0xff) << 8 | ((t >> 24) & 0xff));
        RndArray[16] = dx;
        RndArray[4] = (uint16_t)(dx ^ cx);
    }
    (void)Rnd(0xffff);
}

void InitRndT(int randomize) {
    if (!randomize) {
        rndindex = 0;
    } else {
        time_t t = time(NULL);
        rndindex = (uint16_t)(t & 0xff);
    }
}

int RndT(void) {
    uint16_t bx = (uint16_t)((rndindex + 1) & 0xff);
    rndindex = bx;
    return rndtable[bx];
}
