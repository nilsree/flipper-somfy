#include "../somfy_app_i.h"

/* Values double as display positions so selection restore is unambiguous. */
typedef enum {
    OptionIndexAutoPair = 0,
    OptionIndexProg,
    OptionIndexSetCounter,
    OptionIndexFlip,
    OptionIndexRename,
    OptionIndexDelete,
} OptionIndex;

static void somfy_scene_remote_options_submenu_callback(void* context, uint32_t index) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void somfy_scene_remote_options_build(SomfyApp* app) {
    Submenu* submenu = app->submenu;
    submenu_reset(submenu);
    submenu_set_header(submenu, app->current.name);

    submenu_add_item(
        submenu,
        "Auto-pair new remote",
        OptionIndexAutoPair,
        somfy_scene_remote_options_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Send PROG (manual)",
        OptionIndexProg,
        somfy_scene_remote_options_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Set counter",
        OptionIndexSetCounter,
        somfy_scene_remote_options_submenu_callback,
        app);

    char flip_label[28];
    snprintf(
        flip_label,
        sizeof(flip_label),
        "Flip Up/Down: %s",
        app->current.flip_updown ? "Yes" : "No");
    submenu_add_item(
        submenu, flip_label, OptionIndexFlip, somfy_scene_remote_options_submenu_callback, app);

    submenu_add_item(
        submenu, "Rename", OptionIndexRename, somfy_scene_remote_options_submenu_callback, app);
    submenu_add_item(
        submenu, "Delete", OptionIndexDelete, somfy_scene_remote_options_submenu_callback, app);
}

void somfy_scene_remote_options_on_enter(void* context) {
    SomfyApp* app = context;
    somfy_scene_remote_options_build(app);
    submenu_set_selected_item(
        app->submenu, scene_manager_get_scene_state(app->scene_manager, SomfySceneRemoteOptions));
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewSubmenu);
}

bool somfy_scene_remote_options_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, SomfySceneRemoteOptions, event.event);
        consumed = true;
        switch(event.event) {
        case OptionIndexAutoPair:
            scene_manager_next_scene(app->scene_manager, SomfySceneAutoPair);
            break;
        case OptionIndexProg:
            scene_manager_next_scene(app->scene_manager, SomfySceneProg);
            break;
        case OptionIndexSetCounter:
            scene_manager_next_scene(app->scene_manager, SomfySceneSetCounter);
            break;
        case OptionIndexFlip:
            /* Toggle in place, persist, and refresh the label. */
            app->current.flip_updown = !app->current.flip_updown;
            if(app->current_is_saved) {
                somfy_storage_save(&app->current);
            }
            somfy_scene_remote_options_build(app);
            submenu_set_selected_item(app->submenu, OptionIndexFlip);
            break;
        case OptionIndexRename:
            app->renaming = true;
            strncpy(app->name_buf, app->current.name, SOMFY_TEXT_INPUT_MAX - 1);
            app->name_buf[SOMFY_TEXT_INPUT_MAX - 1] = '\0';
            scene_manager_next_scene(app->scene_manager, SomfySceneInputName);
            break;
        case OptionIndexDelete:
            scene_manager_next_scene(app->scene_manager, SomfySceneConfirmDelete);
            break;
        default:
            consumed = false;
            break;
        }
    }
    return consumed;
}

void somfy_scene_remote_options_on_exit(void* context) {
    SomfyApp* app = context;
    submenu_reset(app->submenu);
}
