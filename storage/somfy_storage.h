#pragma once

#include "../somfy.h"

/* Persistence for stored remotes.
 *
 * Each remote is one FlipperFormat file under APP_DATA_PATH:
 *   /ext/apps_data/somfy_rts/<safe-name>.somfy
 * containing Name / Serial / Counter / Frequency.
 *
 * The counter is the critical value: it MUST be saved immediately after every
 * successful transmission so the Flipper never falls behind the motor's
 * accepted rolling-code window.
 */

#define SOMFY_FILE_EXT     ".somfy"
#define SOMFY_MAX_REMOTES  (32u)

/* Make sure the app data directory exists. Call once at startup. */
void somfy_storage_init(void);

/* Save (create or overwrite) a remote. The on-disk filename is derived from
 * `remote->name`. Returns true on success. */
bool somfy_storage_save(const SomfyRemote* remote);

/* Save just the counter for an already-stored remote (fast path used right
 * after a successful send). Falls back to a full save. Returns true on success. */
bool somfy_storage_save_counter(const SomfyRemote* remote);

/* Load a remote by its stored file name (the base name without extension)
 * into `out`. Returns true on success. */
bool somfy_storage_load(const char* file_base_name, SomfyRemote* out);

/* Delete a stored remote by its base name. Returns true on success. */
bool somfy_storage_delete(const char* file_base_name);

/* Enumerate stored remotes. Calls `callback` once per remote with its base
 * name (no extension) and the loaded SomfyRemote. Stops early if the callback
 * returns false. Returns the number of remotes visited. */
typedef bool (*SomfyStorageEnumCallback)(
    const char* file_base_name,
    const SomfyRemote* remote,
    void* context);
uint32_t somfy_storage_enum(SomfyStorageEnumCallback callback, void* context);

/* Generate a random, unused 24-bit serial for a new virtual remote. */
uint32_t somfy_storage_random_serial(void);

/* Derive the on-disk base name (no extension, filesystem-safe) used to store a
 * remote with the given display name. Writes up to out_sz bytes. */
void somfy_storage_make_basename(const char* name, char* out, size_t out_sz);

/* Standard folder where the stock Sub-GHz app saves captures. */
#define SOMFY_SUBGHZ_DIR "/ext/subghz"

/* Import a Somfy Telis capture saved by the stock Sub-GHz "Read" feature.
 * Parses the .sub FlipperFormat file at `path`, verifies it is Somfy Telis,
 * and fills out->serial / out->counter / out->frequency (name is left blank).
 * Returns true on success. */
bool somfy_storage_import_sub(const char* path, SomfyRemote* out);
