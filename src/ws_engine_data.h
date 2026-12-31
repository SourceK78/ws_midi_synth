/* 2048 - ceil(96000 / Hz), clamped at the lowest hardware pitch. */
static int pitches[] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 88,
    198, 302, 400, 492, 580, 662, 740, 813,
    883, 948, 1010, 1068, 1123, 1175, 1224, 1270,
    1314, 1355, 1394, 1430, 1465, 1498, 1529, 1558,
    1585, 1611, 1636, 1659, 1681, 1701, 1721, 1739,
    1756, 1773, 1788, 1803, 1816, 1829, 1842, 1853,
    1864, 1874, 1884, 1893, 1902, 1910, 1918, 1925,
    1932, 1938, 1945, 1950, 1956, 1961, 1966, 1970,
    1975, 1979, 1983, 1986, 1990, 1993, 1996, 1999,
    2002, 2004, 2007, 2009, 2011, 2013, 2015, 2017,
    2019, 2020, 2022, 2023, 2025, 2026, 2027, 2028,
    2029, 2030, 2031, 2032, 2033, 2034, 2035, 2035,
    2036, 2037, 2037, 2038, 2038, 2039, 2039, 2040
};
static unsigned char sin_wv[] = {
        0xa8, 0xcb, 0xed, 0xff, 0xff, 0xde, 0xbc, 0x8a,
        0x57, 0x34, 0x12, 0x00, 0x00, 0x21, 0x43, 0x75
    };
    
static unsigned char square_wv[] = {
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    
static unsigned char triangle_wv[] = {
        0x98, 0xba, 0xdc, 0xfe, 0xef, 0xcd, 0xab, 0x89,
        0x67, 0x45, 0x23, 0x01, 0x10, 0x32, 0x54, 0x76
    };
    
static unsigned char saw_wv[] = {
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77
    };

    
/* 32 samples per cycle, low nibble first. Harmonic blends, mean 7.5. */
#include "user_bank.h"
static unsigned char *waves[] = {
    sin_wv, square_wv, triangle_wv, saw_wv,
    userWave[0], userWave[1], userWave[2], userWave[3],
    userWave[4], userWave[5], userWave[6], userWave[7],
    userWave[8], userWave[9], userWave[10], userWave[11],
    userWave[12], userWave[13], userWave[14], userWave[15],
    userWave[16], userWave[17], userWave[18], userWave[19]
};
static char *oscName[] = {"SINE","SQUARE","TRI","SAW",USER_NAMES};
#define WAVE_COUNT 24
