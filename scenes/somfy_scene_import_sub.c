#include "../somfy_app_i.h"

typedef enum {
    ImportEventOk,
    ImportEventCancel,
    ImportEventError,
} ImportEvent;

/* Derive a default display name from a .sub path: basename without directory
 * or extension, e.g. "/ext/subghz/Group1-Up.sub" -> "Group1-Up". */
static void somfy_import_default_name(const char* path, char* out, size_t out_sz) {
    const char* slash = strrchr(path, '/');
    const char* base = slash ? slash + 1 : path;
    size_t i = 0;
    for(; base[i] != '\0' && i + 1 < out_sz; i++) {
        if(base[i] == '.') break; /* stop at the extension dot */
        out[i] = base[i];
    }
    out[i] = '\0';
    if(out[0] == '\0' && out_sz > 1) {
        out[0] = '?';
        out[1] = '\0';
    }
}

void somfy_scene_import_sub_on_enter(void* context) {
    SomfyApp* app = context;

    FuriString* path = furi_string_alloc_set(SOMFY_SUBGHZ_DIR);
    DialogsFileBrowserOptions options;
    dialog_file_browser_set_basic_options(&options, ".sub", NULL);
    options.base_path = SOMFY_SUBGHZ_DIR;

    ImportEvent result;
    if(dialog_file_browser_show(app->dialogs, path, path, &options)) {
        const char* selected = furi_string_get_cstr(path);
        if(somfy_storage_import_sub(selected, &app->current)) {
            somfy_import_default_name(selected, app->name_buf, sizeof(app->name_buf));
            result = ImportEventOk;
        } else {
            result = ImportEventError;
        }
    } else {
        result = ImportEventCancel;
    }
    furi_string_free(path);

    view_dispatcher_send_custom_event(app->view_dispatcher, result);
}

bool somfy_scene_import_sub_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        switch(event.event) {
        case ImportEventOk:
            app->renaming = false;
            app->current_is_saved = false;
            app->current_file[0] = '\0';
            scene_manager_next_scene(app->scene_manager, SomfySceneInputName);
            break;
        case ImportEventError: {
            Popup* popup = app->popup;
            popup_reset(popup);
            popup_set_header(popup, "Not Somfy Telis", 64, 8, AlignCenter, AlignTop);
            popup_set_text(
                popup,
                "Pick a .sub saved from\na Somfy Telis read.",
                64,
                30,
                AlignCenter,
                AlignTop);
            view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewPopup);
            break;
        }
        case ImportEventCancel:
        default:
            scene_manager_previous_scene(app->scene_manager);
            break;
        }
    }
    return consumed;
}

void somfy_scene_import_sub_on_exit(void* context) {
    SomfyApp* app = context;
    popup_reset(app->popup);
}
