#include "../somfy_app_i.h"

/* Auto-pair wizard.
 *
 * Idea: the currently-selected remote is a SPOOF of a remote the motor already
 * trusts. We can therefore:
 *   1. Send PROG as that trusted remote -> the motor enters programming mode
 *      (the awning jogs). No physical button press on a real remote needed.
 *   2. Immediately send PROG as a fresh VIRTUAL remote -> the motor enrols it.
 * The new virtual remote then has its own serial + counter and no longer
 * competes with the physical wall remote.
 *
 * Timing matters: programming mode only stays open a few seconds, so the
 * enrol step fires on a single button tap (no text entry in between). */

typedef enum {
    AutoPairStateIntro = 0,
    AutoPairStateConfirm,
    AutoPairStateDone,
} AutoPairState;

#define AP_EVT_CENTER (1u)
#define AP_EVT_LEFT   (2u)
#define AP_EVT_RIGHT  (3u)

static void somfy_scene_auto_pair_button_cb(GuiButtonType result, InputType type, void* context) {
    SomfyApp* app = context;
    if(type != InputTypeShort) return;
    switch(result) {
    case GuiButtonTypeCenter:
        view_dispatcher_send_custom_event(app->view_dispatcher, AP_EVT_CENTER);
        break;
    case GuiButtonTypeLeft:
        view_dispatcher_send_custom_event(app->view_dispatcher, AP_EVT_LEFT);
        break;
    case GuiButtonTypeRight:
        view_dispatcher_send_custom_event(app->view_dispatcher, AP_EVT_RIGHT);
        break;
    default:
        break;
    }
}

static void somfy_scene_auto_pair_build(SomfyApp* app, AutoPairState state) {
    Widget* widget = app->widget;
    widget_reset(widget);
    char buf[192];

    switch(state) {
    case AutoPairStateIntro:
        widget_add_string_element(
            widget, 64, 0, AlignCenter, AlignTop, FontPrimary, "Auto-pair");
        snprintf(
            buf,
            sizeof(buf),
            "Uses '%s' (must already\n"
            "control this awning) to open\n"
            "prog mode, then enrols a new\n"
            "virtual remote into the motor.\n"
            "Stand where the awning is\n"
            "visible, then press Start.",
            app->current.name);
        widget_add_text_scroll_element(widget, 0, 13, 128, 37, buf);
        widget_add_button_element(
            widget, GuiButtonTypeCenter, "Start", somfy_scene_auto_pair_button_cb, app);
        break;

    case AutoPairStateConfirm:
        widget_add_string_element(
            widget, 64, 0, AlignCenter, AlignTop, FontPrimary, "Did it jog?");
        widget_add_text_scroll_element(
            widget,
            0,
            13,
            128,
            37,
            "Sent PROG as the trusted\n"
            "remote. If the awning JOGGED,\n"
            "it's in prog mode -> press\n"
            "Enrol now (do it quickly).\n"
            "If nothing happened, press\n"
            "Retry (counter may be behind;\n"
            "use Set counter if it keeps\n"
            "failing).");
        widget_add_button_element(
            widget, GuiButtonTypeLeft, "Retry", somfy_scene_auto_pair_button_cb, app);
        widget_add_button_element(
            widget, GuiButtonTypeRight, "Enrol", somfy_scene_auto_pair_button_cb, app);
        break;

    case AutoPairStateDone:
        widget_add_string_element(widget, 64, 0, AlignCenter, AlignTop, FontPrimary, "Enrolled");
        snprintf(
            buf,
            sizeof(buf),
            "Added '%s'\n"
            "(Sn 0x%06lX) and sent the\n"
            "enrol PROG. The awning should\n"
            "have jogged again. Open it and\n"
            "test Up/Down. Rename later via\n"
            "Options.",
            app->current.name,
            app->current.serial);
        widget_add_text_scroll_element(widget, 0, 13, 128, 37, buf);
        widget_add_button_element(
            widget, GuiButtonTypeCenter, "Open remote", somfy_scene_auto_pair_button_cb, app);
        break;
    }
}

void somfy_scene_auto_pair_on_enter(void* context) {
    SomfyApp* app = context;
    scene_manager_set_scene_state(app->scene_manager, SomfySceneAutoPair, AutoPairStateIntro);
    somfy_scene_auto_pair_build(app, AutoPairStateIntro);
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewWidget);
}

bool somfy_scene_auto_pair_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type != SceneManagerEventTypeCustom) return false;
    AutoPairState state = scene_manager_get_scene_state(app->scene_manager, SomfySceneAutoPair);
    consumed = true;

    switch(state) {
    case AutoPairStateIntro:
        if(event.event == AP_EVT_CENTER) {
            /* Open prog mode as the trusted (spoofed) remote: long ~3 s hold. */
            somfy_app_send_command_repeats(app, SomfyCommandProg, SOMFY_REPEAT_PROG_HOLD);
            scene_manager_set_scene_state(
                app->scene_manager, SomfySceneAutoPair, AutoPairStateConfirm);
            somfy_scene_auto_pair_build(app, AutoPairStateConfirm);
        }
        break;

    case AutoPairStateConfirm:
        if(event.event == AP_EVT_LEFT) {
            /* Retry opening prog mode (long hold; counter advances each attempt). */
            somfy_app_send_command_repeats(app, SomfyCommandProg, SOMFY_REPEAT_PROG_HOLD);
            somfy_scene_auto_pair_build(app, AutoPairStateConfirm);
        } else if(event.event == AP_EVT_RIGHT) {
            /* Enrol a fresh virtual remote while the motor is in prog mode. */
            SomfyRemote nv;
            memset(&nv, 0, sizeof(nv));
            nv.serial = somfy_storage_random_serial();
            nv.counter = 1;
            nv.frequency = app->current.frequency ? app->current.frequency :
                                                    SOMFY_FREQUENCY_DEFAULT;
            snprintf(nv.name, sizeof(nv.name), "Virtual %04lX", nv.serial & 0xFFFF);

            somfy_storage_save(&nv);
            app->current = nv;
            app->current_is_saved = true;
            somfy_storage_make_basename(
                app->current.name, app->current_file, sizeof(app->current_file));

            /* This PROG, as the brand-new remote, registers it with the motor. */
            somfy_app_send_command(app, SomfyCommandProg);
            somfy_control_view_refresh(app->control_view);

            scene_manager_set_scene_state(
                app->scene_manager, SomfySceneAutoPair, AutoPairStateDone);
            somfy_scene_auto_pair_build(app, AutoPairStateDone);
        }
        break;

    case AutoPairStateDone:
        if(event.event == AP_EVT_CENTER) {
            /* app->current is now the new virtual remote. */
            scene_manager_search_and_switch_to_previous_scene(
                app->scene_manager, SomfySceneRemoteControl);
        }
        break;
    }
    return consumed;
}

void somfy_scene_auto_pair_on_exit(void* context) {
    SomfyApp* app = context;
    widget_reset(app->widget);
}
