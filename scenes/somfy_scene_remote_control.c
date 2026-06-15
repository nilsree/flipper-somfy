#include "../somfy_app_i.h"

void somfy_scene_remote_control_on_enter(void* context) {
    SomfyApp* app = context;
    somfy_control_view_refresh(app->control_view);
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewControl);
}

bool somfy_scene_remote_control_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        switch(event.event) {
        case SomfyCustomEventSendUp:
            somfy_app_send_command(app, SomfyCommandUp);
            somfy_control_view_refresh(app->control_view);
            break;
        case SomfyCustomEventSendMy:
            somfy_app_send_command(app, SomfyCommandMy);
            somfy_control_view_refresh(app->control_view);
            break;
        case SomfyCustomEventSendDown:
            somfy_app_send_command(app, SomfyCommandDown);
            somfy_control_view_refresh(app->control_view);
            break;
        case SomfyCustomEventControlOptions:
            scene_manager_next_scene(app->scene_manager, SomfySceneRemoteOptions);
            break;
        default:
            consumed = false;
            break;
        }
    }
    return consumed;
}

void somfy_scene_remote_control_on_exit(void* context) {
    UNUSED(context);
}
