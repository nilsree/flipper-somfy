#include "../somfy_app_i.h"

typedef enum {
    StartIndexRemotes,
    StartIndexLearn,
    StartIndexAbout,
} StartIndex;

static void somfy_scene_start_submenu_callback(void* context, uint32_t index) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void somfy_scene_start_on_enter(void* context) {
    SomfyApp* app = context;
    Submenu* submenu = app->submenu;

    submenu_reset(submenu);
    submenu_set_header(submenu, SOMFY_APP_NAME);
    submenu_add_item(
        submenu, "My remotes", StartIndexRemotes, somfy_scene_start_submenu_callback, app);
    submenu_add_item(
        submenu, "Learn new remote", StartIndexLearn, somfy_scene_start_submenu_callback, app);
    submenu_add_item(submenu, "About", StartIndexAbout, somfy_scene_start_submenu_callback, app);

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, SomfySceneStart));
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewSubmenu);
}

bool somfy_scene_start_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, SomfySceneStart, event.event);
        consumed = true;
        switch(event.event) {
        case StartIndexRemotes:
            scene_manager_next_scene(app->scene_manager, SomfySceneRemoteList);
            break;
        case StartIndexLearn:
            scene_manager_next_scene(app->scene_manager, SomfySceneAddMenu);
            break;
        case StartIndexAbout:
            scene_manager_next_scene(app->scene_manager, SomfySceneAbout);
            break;
        default:
            consumed = false;
            break;
        }
    }
    return consumed;
}

void somfy_scene_start_on_exit(void* context) {
    SomfyApp* app = context;
    submenu_reset(app->submenu);
}
