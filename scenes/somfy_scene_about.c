#include "../somfy_app_i.h"

void somfy_scene_about_on_enter(void* context) {
    SomfyApp* app = context;
    Widget* widget = app->widget;

    widget_reset(widget);
    widget_add_string_element(
        widget, 64, 2, AlignCenter, AlignTop, FontPrimary, SOMFY_APP_NAME);
    widget_add_text_scroll_element(
        widget,
        0,
        14,
        128,
        50,
        "Somfy RTS remote emulator.\n"
        "433.42 MHz, rolling code.\n\n"
        "Each remote keeps ONE serial\n"
        "and ONE counter. Up/My/Down\n"
        "all advance the same counter,\n"
        "saved after every send so the\n"
        "motor stays in sync.\n\n"
        "Virtual: new identity to pair\n"
        "via PROG. Spoof: clone an\n"
        "existing remote's serial+cnt.\n\n"
        "Use only on equipment you own.");

    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewWidget);
}

bool somfy_scene_about_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void somfy_scene_about_on_exit(void* context) {
    SomfyApp* app = context;
    widget_reset(app->widget);
}
