#include "../somfy_app_i.h"

#define LIST_PLACEHOLDER_INDEX (0xFFFFu)

static void somfy_scene_remote_list_submenu_callback(void* context, uint32_t index) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

/* Records the index->file/name map for one stored remote (no UI yet; items are
 * added later, in sorted order). */
static bool somfy_scene_remote_list_enum_cb(
    const char* file_base_name,
    const SomfyRemote* remote,
    void* context) {
    SomfyApp* app = context;
    if(app->list_count >= SOMFY_MAX_REMOTES) return false;

    uint32_t index = app->list_count;
    strncpy(app->list_files[index], file_base_name, SOMFY_FILE_NAME_MAX - 1);
    app->list_files[index][SOMFY_FILE_NAME_MAX - 1] = '\0';
    strncpy(app->list_names[index], remote->name, SOMFY_NAME_MAX_LEN);
    app->list_names[index][SOMFY_NAME_MAX_LEN] = '\0';
    app->list_count++;
    return true;
}

/* Case-insensitive name comparison for alphabetical ordering. */
static int somfy_name_cmp(const char* a, const char* b) {
    while(*a && *b) {
        char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if(ca != cb) return (int)(unsigned char)ca - (int)(unsigned char)cb;
        a++;
        b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

void somfy_scene_remote_list_on_enter(void* context) {
    SomfyApp* app = context;
    Submenu* submenu = app->submenu;

    submenu_reset(submenu);
    submenu_set_header(submenu, "My remotes");

    app->list_count = 0;
    somfy_storage_enum(somfy_scene_remote_list_enum_cb, app);

    /* Sort indices alphabetically by display name (insertion sort; the item's
     * carried index still points at the right list_files[] entry). */
    uint8_t order[SOMFY_MAX_REMOTES];
    for(uint32_t i = 0; i < app->list_count; i++) order[i] = (uint8_t)i;
    for(uint32_t i = 1; i < app->list_count; i++) {
        uint8_t key = order[i];
        int32_t j = (int32_t)i - 1;
        while(j >= 0 && somfy_name_cmp(app->list_names[order[j]], app->list_names[key]) > 0) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }
    for(uint32_t k = 0; k < app->list_count; k++) {
        uint8_t idx = order[k];
        submenu_add_item(
            submenu, app->list_names[idx], idx, somfy_scene_remote_list_submenu_callback, app);
    }

    if(app->list_count == 0) {
        submenu_add_item(
            submenu,
            "(none - Learn new)",
            LIST_PLACEHOLDER_INDEX,
            somfy_scene_remote_list_submenu_callback,
            app);
    }

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, SomfySceneRemoteList));
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewSubmenu);
}

bool somfy_scene_remote_list_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        if(event.event == LIST_PLACEHOLDER_INDEX) {
            scene_manager_next_scene(app->scene_manager, SomfySceneAddMenu);
            return true;
        }
        uint32_t index = event.event;
        if(index < app->list_count) {
            scene_manager_set_scene_state(app->scene_manager, SomfySceneRemoteList, index);
            if(somfy_storage_load(app->list_files[index], &app->current)) {
                strncpy(app->current_file, app->list_files[index], SOMFY_FILE_NAME_MAX - 1);
                app->current_file[SOMFY_FILE_NAME_MAX - 1] = '\0';
                app->current_is_saved = true;
                scene_manager_next_scene(app->scene_manager, SomfySceneRemoteControl);
            }
        }
    }
    return consumed;
}

void somfy_scene_remote_list_on_exit(void* context) {
    SomfyApp* app = context;
    submenu_reset(app->submenu);
}
