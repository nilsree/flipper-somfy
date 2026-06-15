#include "somfy_storage.h"
#include "../protocol/somfy_protocol.h"

#include <storage/storage.h>
#include <flipper_format/flipper_format.h>
#include <furi_hal.h>

#define SOMFY_DIR        STORAGE_APP_DATA_PATH_PREFIX /* "/data" -> /ext/apps_data/somfy_rts */
#define SOMFY_FILE_TYPE  "Somfy RTS Remote"
#define SOMFY_FILE_VER   (1u)

void somfy_storage_make_basename(const char* name, char* out, size_t out_sz) {
    /* Filesystem-safe base name derived from the display name. */
    size_t j = 0;
    for(size_t i = 0; name[i] != '\0' && j + 1 < out_sz; i++) {
        char c = name[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '_' || c == '-';
        out[j++] = ok ? c : '_';
    }
    if(j == 0 && out_sz > 1) out[j++] = '_';
    out[j] = '\0';
}

static void somfy_storage_path_for(const char* base_name, char* out, size_t out_sz) {
    snprintf(out, out_sz, "%s/%s%s", SOMFY_DIR, base_name, SOMFY_FILE_EXT);
}

void somfy_storage_init(void) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    storage_common_mkdir(storage, SOMFY_DIR);
    furi_record_close(RECORD_STORAGE);
}

static bool somfy_storage_write_file(const char* path, const SomfyRemote* remote) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    bool ok = false;

    do {
        if(!flipper_format_file_open_always(ff, path)) break;
        if(!flipper_format_write_header_cstr(ff, SOMFY_FILE_TYPE, SOMFY_FILE_VER)) break;
        if(!flipper_format_write_string_cstr(ff, "Name", remote->name)) break;
        uint32_t serial = remote->serial & SOMFY_SERIAL_MASK;
        uint32_t counter = remote->counter & SOMFY_COUNTER_MASK;
        uint32_t freq = remote->frequency;
        uint32_t flip = remote->flip_updown ? 1u : 0u;
        if(!flipper_format_write_uint32(ff, "Serial", &serial, 1)) break;
        if(!flipper_format_write_uint32(ff, "Counter", &counter, 1)) break;
        if(!flipper_format_write_uint32(ff, "Frequency", &freq, 1)) break;
        if(!flipper_format_write_uint32(ff, "FlipUpDown", &flip, 1)) break;
        ok = true;
    } while(false);

    flipper_format_free(ff);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

bool somfy_storage_save(const SomfyRemote* remote) {
    char base[SOMFY_FILE_NAME_MAX];
    char path[128];
    somfy_storage_make_basename(remote->name, base, sizeof(base));
    somfy_storage_path_for(base, path, sizeof(path));
    return somfy_storage_write_file(path, remote);
}

bool somfy_storage_save_counter(const SomfyRemote* remote) {
    /* Filename is derived from the (unchanged) name, so a full rewrite is the
     * simplest correct way to persist the new counter. */
    return somfy_storage_save(remote);
}

bool somfy_storage_load(const char* file_base_name, SomfyRemote* out) {
    char path[128];
    somfy_storage_path_for(file_base_name, path, sizeof(path));

    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    FuriString* tmp = furi_string_alloc();
    FuriString* name = furi_string_alloc();
    bool ok = false;

    do {
        if(!flipper_format_file_open_existing(ff, path)) break;
        uint32_t version = 0;
        if(!flipper_format_read_header(ff, tmp, &version)) break;
        if(furi_string_cmp_str(tmp, SOMFY_FILE_TYPE) != 0) break;

        if(!flipper_format_read_string(ff, "Name", name)) break;
        uint32_t serial = 0, counter = 0, freq = SOMFY_FREQUENCY_DEFAULT;
        if(!flipper_format_read_uint32(ff, "Serial", &serial, 1)) break;
        if(!flipper_format_read_uint32(ff, "Counter", &counter, 1)) break;
        if(!flipper_format_read_uint32(ff, "Frequency", &freq, 1)) {
            freq = SOMFY_FREQUENCY_DEFAULT;
        }
        uint32_t flip = 0;
        flipper_format_rewind(ff);
        flipper_format_read_uint32(ff, "FlipUpDown", &flip, 1); /* default 0 if missing */

        strncpy(out->name, furi_string_get_cstr(name), SOMFY_NAME_MAX_LEN);
        out->name[SOMFY_NAME_MAX_LEN] = '\0';
        out->serial = serial & SOMFY_SERIAL_MASK;
        out->counter = counter & SOMFY_COUNTER_MASK;
        out->frequency = freq;
        out->flip_updown = (flip != 0);
        ok = true;
    } while(false);

    furi_string_free(name);
    furi_string_free(tmp);
    flipper_format_free(ff);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

bool somfy_storage_delete(const char* file_base_name) {
    char path[128];
    somfy_storage_path_for(file_base_name, path, sizeof(path));
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FS_Error err = storage_common_remove(storage, path);
    furi_record_close(RECORD_STORAGE);
    return err == FSE_OK || err == FSE_NOT_EXIST;
}

uint32_t somfy_storage_enum(SomfyStorageEnumCallback callback, void* context) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* dir = storage_file_alloc(storage);
    uint32_t count = 0;

    char name[SOMFY_FILE_NAME_MAX + 16];
    FileInfo info;

    if(storage_dir_open(dir, SOMFY_DIR)) {
        while(storage_dir_read(dir, &info, name, sizeof(name))) {
            if(file_info_is_dir(&info)) continue;

            size_t len = strlen(name);
            size_t ext_len = strlen(SOMFY_FILE_EXT);
            if(len <= ext_len) continue;
            if(strcmp(name + len - ext_len, SOMFY_FILE_EXT) != 0) continue;

            /* Strip the extension to get the base name. */
            char base[SOMFY_FILE_NAME_MAX];
            size_t base_len = len - ext_len;
            if(base_len >= sizeof(base)) base_len = sizeof(base) - 1;
            memcpy(base, name, base_len);
            base[base_len] = '\0';

            SomfyRemote remote;
            if(somfy_storage_load(base, &remote)) {
                count++;
                if(!callback(base, &remote, context)) break;
            }
        }
    }

    storage_dir_close(dir);
    storage_file_free(dir);
    furi_record_close(RECORD_STORAGE);
    return count;
}

bool somfy_storage_import_sub(const char* path, SomfyRemote* out) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    FuriString* tmp = furi_string_alloc();
    bool ok = false;

    do {
        if(!flipper_format_file_open_existing(ff, path)) break;

        uint32_t version = 0;
        if(!flipper_format_read_header(ff, tmp, &version)) break;
        /* Expect a "Flipper SubGhz Key File"; tolerate any header and rely on
         * the Protocol field + checksum to validate. */

        if(!flipper_format_read_string(ff, "Protocol", tmp)) break;
        if(furi_string_cmp_str(tmp, "Somfy Telis") != 0) break;

        uint32_t freq = SOMFY_FREQUENCY_DEFAULT;
        flipper_format_rewind(ff);
        flipper_format_read_uint32(ff, "Frequency", &freq, 1);

        uint8_t key[8] = {0};
        flipper_format_rewind(ff);
        if(!flipper_format_read_hex(ff, "Key", key, sizeof(key))) break;

        uint32_t serial = 0;
        uint16_t counter = 0;
        if(!somfy_protocol_decode_key(key, &serial, &counter)) break;

        out->name[0] = '\0';
        out->serial = serial & SOMFY_SERIAL_MASK;
        /* The captured counter is the value used for THAT transmission, which
         * the motor has already accepted. Store +1 so our first command is
         * ahead of the motor's window and gets accepted. */
        out->counter = (counter + 1) & SOMFY_COUNTER_MASK;
        out->frequency = freq ? freq : SOMFY_FREQUENCY_DEFAULT;
        out->flip_updown = false;
        ok = true;
    } while(false);

    furi_string_free(tmp);
    flipper_format_free(ff);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

uint32_t somfy_storage_random_serial(void) {
    uint32_t serial = furi_hal_random_get() & SOMFY_SERIAL_MASK;
    if(serial == 0) serial = 0x100000; /* avoid all-zero */
    return serial;
}
