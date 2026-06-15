#include "../somfy_app_i.h"

typedef enum {
    AddIndexVirtual,
    AddIndexSpoofSub,
    AddIndexSpoofManual,
} AddIndex;

static void somfy_scene_add_menu_submenu_callback(void* context, uint32_t index) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void somfy_scene_add_menu_on_enter(void* context) {
    SomfyApp* app = context;
    Submenu* submenu = app->submenu;

    submenu_reset(submenu);
    submenu_set_header(submenu, "Learn new remote");
    submenu_add_item(
        submenu,
        "Virtual (new ID)",
        AddIndexVirtual,
        somfy_scene_add_menu_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Spoof from .sub file",
        AddIndexSpoofSub,
        somfy_scene_add_menu_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Spoof (manual entry)",
        AddIndexSpoofManual,
        somfy_scene_add_menu_submenu_callback,
        app);

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, SomfySceneAddMenu));
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewSubmenu);
}

bool somfy_scene_add_menu_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, SomfySceneAddMenu, event.event);
        consumed = true;

        /* Reset the working remote for a fresh identity. */
        app->renaming = false;
        app->current_is_saved = false;
        app->current_file[0] = '\0';
        app->current.frequency = SOMFY_FREQUENCY_DEFAULT;
        app->current.flip_updown = false;

        switch(event.event) {
        case AddIndexVirtual:
            app->add_kind = SomfyRemoteKindVirtual;
            /* Brand new identity: random serial, counter starts at 1. */
            app->current.serial = somfy_storage_random_serial();
            app->current.counter = 1;
            snprintf(app->name_buf, sizeof(app->name_buf), "Virtual %04lX", app->current.serial & 0xFFFF);
            scene_manager_next_scene(app->scene_manager, SomfySceneInputName);
            break;
        case AddIndexSpoofSub:
            app->add_kind = SomfyRemoteKindSpoof;
            /* Pick a Somfy Telis capture saved by the stock Sub-GHz Read. */
            scene_manager_next_scene(app->scene_manager, SomfySceneImportSub);
            break;
        case AddIndexSpoofManual:
            app->add_kind = SomfyRemoteKindSpoof;
            /* Operator enters the cloned serial + counter next. */
            memset(app->edit_serial, 0, sizeof(app->edit_serial));
            memset(app->edit_counter, 0, sizeof(app->edit_counter));
            app->name_buf[0] = '\0';
            scene_manager_next_scene(app->scene_manager, SomfySceneInputSerial);
            break;
        default:
            consumed = false;
            break;
        }
    }
    return consumed;
}

void somfy_scene_add_menu_on_exit(void* context) {
    SomfyApp* app = context;
    submenu_reset(app->submenu);
}
