#include "../somfy_app_i.h"

static void somfy_scene_input_serial_callback(void* context) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, 0);
}

void somfy_scene_input_serial_on_enter(void* context) {
    SomfyApp* app = context;
    ByteInput* byte_input = app->byte_input;

    byte_input_set_header_text(byte_input, "Serial (24-bit, hex)");
    byte_input_set_result_callback(
        byte_input,
        somfy_scene_input_serial_callback,
        NULL,
        app,
        app->edit_serial,
        sizeof(app->edit_serial));
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewByteInput);
}

bool somfy_scene_input_serial_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        scene_manager_next_scene(app->scene_manager, SomfySceneInputCounter);
    }
    return consumed;
}

void somfy_scene_input_serial_on_exit(void* context) {
    UNUSED(context);
}
