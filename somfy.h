#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <furi.h>

/* Shared data model for the Somfy RTS app.
 *
 * A Somfy RTS transmitter is identified by a 24-bit serial (address) and keeps
 * a 16-bit rolling counter. All buttons on one physical remote share the SAME
 * serial and the SAME counter; the counter increments by one on every button
 * press regardless of which command was sent. We model one stored "remote" as
 * exactly that: one serial + one counter, and increment+persist on every send.
 */

#define SOMFY_APP_NAME            "Somfy RTS Remote"
#define SOMFY_TAG                 "SomfyRTS"

#define SOMFY_FREQUENCY_DEFAULT   (433420000UL) /* 433.42 MHz */

#define SOMFY_NAME_MAX_LEN        (24u)
#define SOMFY_FILE_NAME_MAX       (64u)
#define SOMFY_SERIAL_MASK         (0x00FFFFFFUL) /* 24-bit address */
#define SOMFY_COUNTER_MASK        (0x0000FFFFUL) /* 16-bit rolling code */

/* Somfy RTS 4-bit command codes (high nibble of frame byte 1). */
typedef enum {
    SomfyCommandMy = 0x1, /* Stop / "my" favourite position */
    SomfyCommandUp = 0x2,
    SomfyCommandDown = 0x4,
    SomfyCommandProg = 0x8, /* Programming button (pair a new remote) */
} SomfyCommand;

/* A single stored remote. */
typedef struct {
    char name[SOMFY_NAME_MAX_LEN + 1];
    uint32_t serial; /* 24-bit, masked with SOMFY_SERIAL_MASK */
    uint32_t counter; /* 16-bit rolling counter */
    uint32_t frequency; /* Hz, normally SOMFY_FREQUENCY_DEFAULT */
    bool flip_updown; /* if set, the Up/Down keys send the opposite command
                         (for motors installed with inverted direction) */
} SomfyRemote;

/* How a remote identity was created. Transmission is identical for both;
 * this only records intent and drives the "add" flow. */
typedef enum {
    SomfyRemoteKindVirtual, /* fresh random serial, counter starts at 1 */
    SomfyRemoteKindSpoof, /* cloned serial + counter of an existing remote */
} SomfyRemoteKind;

static inline const char* somfy_command_name(SomfyCommand cmd) {
    switch(cmd) {
    case SomfyCommandUp:
        return "Up";
    case SomfyCommandDown:
        return "Down";
    case SomfyCommandMy:
        return "My/Stop";
    case SomfyCommandProg:
        return "Prog";
    default:
        return "?";
    }
}
