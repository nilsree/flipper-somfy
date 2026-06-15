#include "../somfy_app_i.h"

static void somfy_scene_set_counter_callback(void* context) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, 0);
}

void somfy_scene_set_counter_on_enter(void* context) {
    SomfyApp* app = context;
    ByteInput* byte_input = app->byte_input;

    /* Pre-fill the editor with the current counter (big-endian). */
    app->edit_counter[0] = (app->current.counter >> 8) & 0xFF;
    app->edit_counter[1] = app->current.counter & 0xFF;

    byte_input_set_header_text(byte_input, "Set counter (16-bit, hex)");
    byte_input_set_result_callback(
        byte_input,
        somfy_scene_set_counter_callback,
        NULL,
        app,
        app->edit_counter,
        sizeof(app->edit_counter));
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewByteInput);
}

bool somfy_scene_set_counter_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        app->current.counter =
            (((uint32_t)app->edit_counter[0] << 8) | app->edit_counter[1]) & SOMFY_COUNTER_MASK;
        if(app->current_is_saved) {
            somfy_storage_save_counter(&app->current);
        }
        somfy_control_view_refresh(app->control_view);
        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, SomfySceneRemoteControl);
    }
    return consumed;
}

void somfy_scene_set_counter_on_exit(void* context) {
    UNUSED(context);
}
