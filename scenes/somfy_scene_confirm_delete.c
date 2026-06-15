#include "../somfy_app_i.h"

#define DELETE_EVENT_CANCEL  (1u)
#define DELETE_EVENT_CONFIRM (2u)

static void somfy_scene_confirm_delete_button_callback(
    GuiButtonType result,
    InputType type,
    void* context) {
    SomfyApp* app = context;
    if(type != InputTypeShort) return;
    if(result == GuiButtonTypeLeft) {
        view_dispatcher_send_custom_event(app->view_dispatcher, DELETE_EVENT_CANCEL);
    } else if(result == GuiButtonTypeRight) {
        view_dispatcher_send_custom_event(app->view_dispatcher, DELETE_EVENT_CONFIRM);
    }
}

void somfy_scene_confirm_delete_on_enter(void* context) {
    SomfyApp* app = context;
    Widget* widget = app->widget;

    widget_reset(widget);
    widget_add_string_element(widget, 64, 4, AlignCenter, AlignTop, FontPrimary, "Delete remote?");
    widget_add_string_multiline_element(
        widget, 64, 22, AlignCenter, AlignTop, FontSecondary, app->current.name);
    widget_add_button_element(
        widget, GuiButtonTypeLeft, "Cancel", somfy_scene_confirm_delete_button_callback, app);
    widget_add_button_element(
        widget, GuiButtonTypeRight, "Delete", somfy_scene_confirm_delete_button_callback, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewWidget);
}

bool somfy_scene_confirm_delete_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        if(event.event == DELETE_EVENT_CONFIRM) {
            if(app->current_file[0] != '\0') {
                somfy_storage_delete(app->current_file);
            }
            app->current_is_saved = false;
            /* The deleted remote is gone; return to the (rebuilt) list. */
            scene_manager_search_and_switch_to_previous_scene(
                app->scene_manager, SomfySceneRemoteList);
        } else { /* cancel */
            scene_manager_previous_scene(app->scene_manager);
        }
    }
    return consumed;
}

void somfy_scene_confirm_delete_on_exit(void* context) {
    SomfyApp* app = context;
    widget_reset(app->widget);
}
