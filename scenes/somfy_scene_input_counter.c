#include "../somfy_app_i.h"

static void somfy_scene_input_counter_callback(void* context) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, 0);
}

void somfy_scene_input_counter_on_enter(void* context) {
    SomfyApp* app = context;
    ByteInput* byte_input = app->byte_input;

    byte_input_set_header_text(byte_input, "Counter (16-bit, hex)");
    byte_input_set_result_callback(
        byte_input,
        somfy_scene_input_counter_callback,
        NULL,
        app,
        app->edit_counter,
        sizeof(app->edit_counter));
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewByteInput);
}

bool somfy_scene_input_counter_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        /* Commit the entered serial + counter into the working remote. */
        somfy_app_apply_edit_buffers(app);
        scene_manager_next_scene(app->scene_manager, SomfySceneInputName);
    }
    return consumed;
}

void somfy_scene_input_counter_on_exit(void* context) {
    UNUSED(context);
}
