#pragma once

#include "../somfy.h"

/* Somfy RTS frame builder + Sub-GHz transmitter.
 *
 * Builds the 56-bit (7-byte) Somfy RTS frame (checksum + chained-XOR
 * obfuscation), expands it to a raw OOK level/duration sequence (hardware sync,
 * software sync, Manchester-encoded payload) and transmits it on the internal
 * CC1101 using the subghz_devices async-TX API.
 */

/* Build the obfuscated 7-byte over-the-air frame.
 * `seed` is the rolling "encryption key" nibble source (caller may pass the
 * counter or any varying value; only the low nibble is used).
 * Output `frame[7]` is ready for Manchester encoding. */
void somfy_protocol_build_frame(
    uint8_t frame[7],
    uint32_t serial,
    uint16_t counter,
    SomfyCommand command,
    uint8_t seed);

/* Transmit `command` for `remote` on its frequency. Blocks until the full
 * burst (sync + N repeated frames) has been sent. Does NOT modify the counter;
 * the caller is responsible for incrementing + persisting afterwards.
 * `repeats` is the number of repeated data frames (>=1). For a normal button
 * press use SOMFY_REPEAT_NORMAL; for Prog use SOMFY_REPEAT_PROG.
 * Returns true on success. */
bool somfy_protocol_send(const SomfyRemote* remote, SomfyCommand command, uint8_t repeats);

#define SOMFY_REPEAT_NORMAL (4u)
/* Short PROG: enrol a remote into a motor that is ALREADY in programming mode. */
#define SOMFY_REPEAT_PROG (12u)
/* Long PROG (~3 s of frames): emulate physically HOLDING the PROG button to make
 * the motor ENTER programming mode. A short burst is not enough for this step. */
#define SOMFY_REPEAT_PROG_HOLD (24u)

/* Reverse the chained-XOR obfuscation of a 7-byte frame in place. */
void somfy_protocol_deobfuscate(uint8_t frame[7]);

/* Validate the 4-bit checksum of a de-obfuscated (plaintext) frame. */
bool somfy_protocol_frame_checksum_valid(const uint8_t frame[7]);

/* Decode an 8-byte Sub-GHz "Key" field (as stored in a Somfy Telis .sub: a
 * leading 0x00 pad byte followed by the 7 over-the-air frame bytes) into a
 * serial + counter. Handles a key that is stored obfuscated (normal) or, as a
 * fallback, already de-obfuscated, by checking the checksum. Returns true if a
 * valid Somfy frame was recovered. */
bool somfy_protocol_decode_key(const uint8_t key[8], uint32_t* serial, uint16_t* counter);
