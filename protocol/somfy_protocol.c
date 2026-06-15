#include "somfy_protocol.h"

#include <furi_hal.h>
#include <lib/subghz/devices/devices.h>

/* ---- Somfy RTS timing constants (microseconds) ---- */
#define SOMFY_SYMBOL       (604u) /* Manchester half-symbol */
#define SOMFY_WAKEUP_HIGH  (9415u)
#define SOMFY_WAKEUP_LOW   (89565u)
#define SOMFY_HW_SYNC      (2416u) /* = 4 * SOMFY_SYMBOL, used high and low */
#define SOMFY_SW_SYNC_HIGH (4550u)
#define SOMFY_SW_SYNC_LOW  (SOMFY_SYMBOL)
#define SOMFY_INTERFRAME   (30415u) /* low gap between frames */

#define SOMFY_HW_SYNC_FIRST  (2u) /* hardware-sync pulses in the first frame */
#define SOMFY_HW_SYNC_REPEAT (7u) /* hardware-sync pulses in repeated frames */
#define SOMFY_FRAME_BITS     (56u)

/* ---- Frame construction ---- */

void somfy_protocol_build_frame(
    uint8_t frame[7],
    uint32_t serial,
    uint16_t counter,
    SomfyCommand command,
    uint8_t seed) {
    /* Byte 0: "encryption key" — high nibble fixed 0xA, low nibble rolling. */
    frame[0] = 0xA0 | (seed & 0x0F);
    /* Byte 1: command in high nibble, checksum (computed below) in low nibble. */
    frame[1] = ((uint8_t)command) << 4;
    /* Bytes 2-3: rolling code, big-endian. */
    frame[2] = (counter >> 8) & 0xFF;
    frame[3] = counter & 0xFF;
    /* Bytes 4-6: 24-bit address, big-endian (MSB first). E.g. OTA frame
     * 0xAA8787868C30EE deobfuscates to serial bytes 0A BC DE, which Flipper
     * displays as Sn 0x0ABCDE. */
    frame[4] = (serial >> 16) & 0xFF;
    frame[5] = (serial >> 8) & 0xFF;
    frame[6] = serial & 0xFF;

    /* Checksum: XOR of all nibbles of all bytes, masked to 4 bits. */
    uint8_t checksum = 0;
    for(uint8_t i = 0; i < 7; i++) {
        checksum = checksum ^ frame[i] ^ (frame[i] >> 4);
    }
    checksum &= 0x0F;
    frame[1] |= checksum;

    /* Obfuscation: chained XOR forward over the frame. */
    for(uint8_t i = 1; i < 7; i++) {
        frame[i] = frame[i] ^ frame[i - 1];
    }
}

void somfy_protocol_deobfuscate(uint8_t frame[7]) {
    /* Reverse of the encode loop: descending order. */
    for(int8_t i = 6; i > 0; i--) {
        frame[i] = frame[i] ^ frame[i - 1];
    }
}

bool somfy_protocol_frame_checksum_valid(const uint8_t frame[7]) {
    uint8_t tmp[7];
    memcpy(tmp, frame, 7);
    uint8_t expected = tmp[1] & 0x0F; /* stored checksum nibble */
    tmp[1] &= 0xF0; /* zero it before recomputing */
    uint8_t checksum = 0;
    for(uint8_t i = 0; i < 7; i++) {
        checksum = checksum ^ tmp[i] ^ (tmp[i] >> 4);
    }
    return (checksum & 0x0F) == expected;
}

bool somfy_protocol_decode_key(const uint8_t key[8], uint32_t* serial, uint16_t* counter) {
    /* The 56-bit value is right-aligned in 8 bytes: key[0] is a 0x00 pad,
     * key[1..7] are the over-the-air frame bytes. */
    uint8_t frame[7];
    memcpy(frame, &key[1], 7);

    /* Normal case: stored obfuscated -> de-obfuscate, then verify. */
    uint8_t deob[7];
    memcpy(deob, frame, 7);
    somfy_protocol_deobfuscate(deob);

    const uint8_t* plain = NULL;
    if(somfy_protocol_frame_checksum_valid(deob)) {
        plain = deob;
    } else if(somfy_protocol_frame_checksum_valid(frame)) {
        /* Fallback: some sources store the already-deobfuscated frame. */
        plain = frame;
    } else {
        return false;
    }

    *counter = (uint16_t)(((uint16_t)plain[2] << 8) | plain[3]);
    *serial = (((uint32_t)plain[4] << 16) | ((uint32_t)plain[5] << 8) | plain[6]) &
              SOMFY_SERIAL_MASK;
    return true;
}

/* ---- Raw OOK upload builder ---- */

typedef struct {
    LevelDuration* data;
    size_t size;
    size_t capacity;
} SomfyUpload;

/* Append a half-symbol, merging consecutive same-level runs so the async TX
 * sees a strictly alternating high/low sequence. */
static void somfy_upload_push(SomfyUpload* u, bool level, uint32_t duration) {
    if(u->size > 0) {
        LevelDuration* last = &u->data[u->size - 1];
        if(level_duration_get_level(*last) == level) {
            *last = level_duration_make(level, level_duration_get_duration(*last) + duration);
            return;
        }
    }
    if(u->size < u->capacity) {
        u->data[u->size++] = level_duration_make(level, duration);
    }
}

/* Encode one obfuscated frame (sync + Manchester payload + inter-frame gap). */
static void somfy_upload_add_frame(SomfyUpload* u, const uint8_t frame[7], bool first_frame) {
    /* Hardware sync. */
    uint8_t hw = first_frame ? SOMFY_HW_SYNC_FIRST : SOMFY_HW_SYNC_REPEAT;
    for(uint8_t k = 0; k < hw; k++) {
        somfy_upload_push(u, true, SOMFY_HW_SYNC);
        somfy_upload_push(u, false, SOMFY_HW_SYNC);
    }
    /* Software sync. */
    somfy_upload_push(u, true, SOMFY_SW_SYNC_HIGH);
    somfy_upload_push(u, false, SOMFY_SW_SYNC_LOW);

    /* Data: 56 bits, MSB first, Manchester (1 = low->high, 0 = high->low). */
    for(int8_t bit = SOMFY_FRAME_BITS - 1; bit >= 0; bit--) {
        uint8_t byte = frame[(SOMFY_FRAME_BITS - 1 - bit) / 8];
        uint8_t b = (byte >> (bit % 8)) & 1;
        if(b) {
            somfy_upload_push(u, false, SOMFY_SYMBOL);
            somfy_upload_push(u, true, SOMFY_SYMBOL);
        } else {
            somfy_upload_push(u, true, SOMFY_SYMBOL);
            somfy_upload_push(u, false, SOMFY_SYMBOL);
        }
    }
    /* Inter-frame gap. */
    somfy_upload_push(u, false, SOMFY_INTERFRAME);
}

static SomfyUpload* somfy_upload_build(const uint8_t frame[7], uint8_t repeats) {
    if(repeats < 1) repeats = 1;
    /* Worst case (no merging): wakeup 2 + per-frame (2*7 hw + 2 sw + 112 data + 1 gap). */
    size_t cap = 2 + (size_t)repeats * (2 * SOMFY_HW_SYNC_REPEAT + 2 + 2 * SOMFY_FRAME_BITS + 1) + 4;

    SomfyUpload* u = malloc(sizeof(SomfyUpload));
    u->data = malloc(sizeof(LevelDuration) * cap);
    u->size = 0;
    u->capacity = cap;

    /* Wake-up pulse (once). */
    somfy_upload_push(u, true, SOMFY_WAKEUP_HIGH);
    somfy_upload_push(u, false, SOMFY_WAKEUP_LOW);

    for(uint8_t r = 0; r < repeats; r++) {
        somfy_upload_add_frame(u, frame, r == 0);
    }
    return u;
}

static void somfy_upload_free(SomfyUpload* u) {
    free(u->data);
    free(u);
}

/* ---- Async TX ---- */

typedef struct {
    const LevelDuration* data;
    size_t size;
    size_t index;
} SomfyTxContext;

static LevelDuration somfy_tx_yield(void* context) {
    SomfyTxContext* ctx = context;
    if(ctx->index < ctx->size) {
        return ctx->data[ctx->index++];
    }
    return level_duration_reset();
}

bool somfy_protocol_send(const SomfyRemote* remote, SomfyCommand command, uint8_t repeats) {
    furi_assert(remote);

    uint32_t frequency = remote->frequency ? remote->frequency : SOMFY_FREQUENCY_DEFAULT;

    uint8_t frame[7];
    uint8_t seed = (uint8_t)furi_hal_random_get();
    somfy_protocol_build_frame(
        frame,
        remote->serial & SOMFY_SERIAL_MASK,
        (uint16_t)(remote->counter & SOMFY_COUNTER_MASK),
        command,
        seed);

    SomfyUpload* upload = somfy_upload_build(frame, repeats);

    bool ok = false;
    furi_hal_power_suppress_charge_enter();

    subghz_devices_init();
    const SubGhzDevice* device = subghz_devices_get_by_name("cc1101_int");
    if(device && subghz_devices_is_frequency_valid(device, frequency)) {
        subghz_devices_begin(device);
        subghz_devices_reset(device);
        subghz_devices_idle(device);
        subghz_devices_load_preset(device, FuriHalSubGhzPresetOok650Async, NULL);
        subghz_devices_set_frequency(device, frequency);

        if(subghz_devices_set_tx(device)) {
            SomfyTxContext ctx = {
                .data = upload->data,
                .size = upload->size,
                .index = 0,
            };
            if(subghz_devices_start_async_tx(device, somfy_tx_yield, &ctx)) {
                while(!subghz_devices_is_async_complete_tx(device)) {
                    furi_delay_ms(5);
                }
                subghz_devices_stop_async_tx(device);
                ok = true;
            }
            subghz_devices_idle(device);
        }
        subghz_devices_sleep(device);
        subghz_devices_end(device);
    }
    subghz_devices_deinit();

    furi_hal_power_suppress_charge_exit();
    somfy_upload_free(upload);
    return ok;
}
