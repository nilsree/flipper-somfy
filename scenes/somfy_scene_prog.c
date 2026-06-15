#include "../somfy_app_i.h"

#define PROG_EVENT_SHORT (1u)
#define PROG_EVENT_HOLD  (2u)

static void somfy_scene_prog_button_callback(
    GuiButtonType result,
    InputType type,
    void* context) {
    SomfyApp* app = context;
    if(type != InputTypeShort) return;
    if(result == GuiButtonTypeLeft) {
        view_dispatcher_send_custom_event(app->view_dispatcher, PROG_EVENT_SHORT);
    } else if(result == GuiButtonTypeRight) {
        view_dispatcher_send_custom_event(app->view_dispatcher, PROG_EVENT_HOLD);
    }
}

/* `status` is NULL before the first send, otherwise the result line. */
static void somfy_scene_prog_build(SomfyApp* app, const char* status) {
    Widget* widget = app->widget;
    widget_reset(widget);

    widget_add_string_element(widget, 64, 0, AlignCenter, AlignTop, FontPrimary, "Send PROG");

    if(status) {
        widget_add_string_multiline_element(
            widget, 64, 14, AlignCenter, AlignTop, FontSecondary, status);
    } else {
        widget_add_text_scroll_element(
            widget,
            0,
            13,
            128,
            36,
            "Hold ~3s: put the motor in\n"
            "prog mode (use a remote it\n"
            "already knows).\n"
            "Short: register/remove this\n"
            "remote once the motor is in\n"
            "prog mode. PROG toggles -\n"
            "adds if new, removes if known.");
    }

    widget_add_button_element(
        widget, GuiButtonTypeLeft, "Short", somfy_scene_prog_button_callback, app);
    widget_add_button_element(
        widget, GuiButtonTypeRight, "Hold 3s", somfy_scene_prog_button_callback, app);
}

void somfy_scene_prog_on_enter(void* context) {
    SomfyApp* app = context;
    somfy_scene_prog_build(app, NULL);
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewWidget);
}

bool somfy_scene_prog_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        char status[96];
        if(event.event == PROG_EVENT_SHORT) {
            consumed = true;
            somfy_app_send_command_repeats(app, SomfyCommandProg, SOMFY_REPEAT_PROG);
            snprintf(
                status,
                sizeof(status),
                "Short PROG sent.\nCnt=%lu. Watch for a jog.",
                app->current.counter);
            somfy_scene_prog_build(app, status);
        } else if(event.event == PROG_EVENT_HOLD) {
            consumed = true;
            somfy_app_send_command_repeats(app, SomfyCommandProg, SOMFY_REPEAT_PROG_HOLD);
            snprintf(
                status,
                sizeof(status),
                "Held PROG ~3s.\nCnt=%lu. Watch for a jog.",
                app->current.counter);
            somfy_scene_prog_build(app, status);
        }
    }
    return consumed;
}

void somfy_scene_prog_on_exit(void* context) {
    SomfyApp* app = context;
    widget_reset(app->widget);
}
