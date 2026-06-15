/* Host-side verification of the Somfy frame encoder against synthetic vectors.
 * Build & run:  cc -Wall -o /tmp/test_frame protocol/test_frame.c && /tmp/test_frame
 *
 * The build_frame body below MUST stay identical to somfy_protocol_build_frame
 * in somfy_protocol.c. It is duplicated here only so the logic can run on the
 * host without the Flipper SDK. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { My = 0x1, Up = 0x2, Down = 0x4, Prog = 0x8 };

static void build_frame(
    uint8_t frame[7],
    uint32_t serial,
    uint16_t counter,
    uint8_t command,
    uint8_t seed) {
    frame[0] = 0xA0 | (seed & 0x0F);
    frame[1] = command << 4;
    frame[2] = (counter >> 8) & 0xFF;
    frame[3] = counter & 0xFF;
    frame[4] = (serial >> 16) & 0xFF;
    frame[5] = (serial >> 8) & 0xFF;
    frame[6] = serial & 0xFF;

    uint8_t checksum = 0;
    for(uint8_t i = 0; i < 7; i++) checksum = checksum ^ frame[i] ^ (frame[i] >> 4);
    checksum &= 0x0F;
    frame[1] |= checksum;

    for(uint8_t i = 1; i < 7; i++) frame[i] = frame[i] ^ frame[i - 1];
}

/* Mirror of somfy_protocol_deobfuscate / checksum / decode_key. */
static void deobfuscate(uint8_t f[7]) {
    for(int i = 6; i > 0; i--) f[i] = f[i] ^ f[i - 1];
}
static int checksum_ok(const uint8_t f[7]) {
    uint8_t t[7];
    memcpy(t, f, 7);
    uint8_t exp = t[1] & 0x0F;
    t[1] &= 0xF0;
    uint8_t c = 0;
    for(int i = 0; i < 7; i++) c = c ^ t[i] ^ (t[i] >> 4);
    return (c & 0x0F) == exp;
}
static int decode_key(const uint8_t key[8], uint32_t* serial, uint16_t* counter) {
    uint8_t f[7];
    memcpy(f, &key[1], 7);
    uint8_t d[7];
    memcpy(d, f, 7);
    deobfuscate(d);
    const uint8_t* p = NULL;
    if(checksum_ok(d))
        p = d;
    else if(checksum_ok(f))
        p = f;
    else
        return 0;
    *counter = ((uint16_t)p[2] << 8) | p[3];
    *serial = ((uint32_t)p[4] << 16) | ((uint32_t)p[5] << 8) | p[6];
    return 1;
}

struct vec {
    const char* desc;
    uint32_t serial;
    uint16_t counter;
    uint8_t command;
    uint8_t seed;
    uint8_t expected[7]; /* over-the-air bytes (the "Key" Flipper shows) */
};

int main(void) {
    struct vec vecs[] = {
        {"G1 Up   Sn0ABCDE Cnt0001", 0x0ABCDE, 0x0001, Up, 0xA,
         {0xAA, 0x87, 0x87, 0x86, 0x8C, 0x30, 0xEE}},
        {"G2 Down Sn0ABCDF Cnt0002", 0x0ABCDF, 0x0002, Down, 0xB,
         {0xAB, 0xE3, 0xE3, 0xE1, 0xEB, 0x57, 0x88}},
        {"G3 Up   Sn0BCDEF Cnt0003", 0x0BCDEF, 0x0003, Up, 0xC,
         {0xAC, 0x80, 0x80, 0x83, 0x88, 0x45, 0xAA}},
        {"G4 Up   Sn0CDEF0 Cnt0004", 0x0CDEF0, 0x0004, Up, 0xD,
         {0xAD, 0x8C, 0x8C, 0x88, 0x84, 0x5A, 0xAA}},
        {"G3 Prog Sn0BCDEF Cnt0005", 0x0BCDEF, 0x0005, Prog, 0xE,
         {0xAE, 0x2C, 0x2C, 0x29, 0x22, 0xEF, 0x00}},
    };

    int fails = 0;
    for(unsigned v = 0; v < sizeof(vecs) / sizeof(vecs[0]); v++) {
        uint8_t f[7];
        build_frame(f, vecs[v].serial, vecs[v].counter, vecs[v].command, vecs[v].seed);
        int ok = memcmp(f, vecs[v].expected, 7) == 0;
        printf("[%s] %s  got ", ok ? "PASS" : "FAIL", vecs[v].desc);
        for(int i = 0; i < 7; i++) printf("%02X", f[i]);
        if(!ok) {
            printf("  expected ");
            for(int i = 0; i < 7; i++) printf("%02X", vecs[v].expected[i]);
            fails++;
        }
        printf("\n");
    }
    /* Decode test: a .sub "Key" is 0x00 + the 7 OTA bytes; decode_key must
     * recover the original serial + counter (the .sub-import path). */
    for(unsigned v = 0; v < sizeof(vecs) / sizeof(vecs[0]); v++) {
        uint8_t key[8] = {0};
        memcpy(&key[1], vecs[v].expected, 7);
        uint32_t serial = 0;
        uint16_t counter = 0;
        int ok = decode_key(key, &serial, &counter) && serial == vecs[v].serial &&
                 counter == vecs[v].counter;
        printf(
            "[%s] decode %s -> Sn=0x%06X Cnt=0x%04X\n",
            ok ? "PASS" : "FAIL",
            vecs[v].desc,
            serial,
            counter);
        if(!ok) fails++;
    }

    printf(fails ? "\n%d FAILED\n" : "\nALL PASS\n", fails);
    return fails ? 1 : 0;
}
