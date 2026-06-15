#include "somfy_app_i.h"

static bool somfy_app_custom_event_callback(void* context, uint32_t event) {
    furi_assert(context);
    SomfyApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool somfy_app_back_event_callback(void* context) {
    furi_assert(context);
    SomfyApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

void somfy_app_apply_edit_buffers(SomfyApp* app) {
    furi_assert(app);
    app->current.serial =
        (((uint32_t)app->edit_serial[0] << 16) | ((uint32_t)app->edit_serial[1] << 8) |
         ((uint32_t)app->edit_serial[2])) &
        SOMFY_SERIAL_MASK;
    app->current.counter =
        (((uint32_t)app->edit_counter[0] << 8) | ((uint32_t)app->edit_counter[1])) &
        SOMFY_COUNTER_MASK;
}

bool somfy_app_send_command(SomfyApp* app, SomfyCommand command) {
    uint8_t repeats = (command == SomfyCommandProg) ? SOMFY_REPEAT_PROG : SOMFY_REPEAT_NORMAL;
    return somfy_app_send_command_repeats(app, command, repeats);
}

bool somfy_app_send_command_repeats(SomfyApp* app, SomfyCommand command, uint8_t repeats) {
    furi_assert(app);

    /* Save-ahead: transmit with the current counter, but advance + persist the
     * stored counter BEFORE keying the radio. A Somfy motor accepts a forward
     * jump in the rolling code but rejects a repeat/rewind, so if we crash
     * mid-TX the on-disk value is ahead of (never behind) what the motor saw.
     * Worst case is a harmless gap in the sequence. */
    /* For motors installed with inverted direction, swap Up<->Down so the
     * physical Up key actually raises the awning. My/Prog are unaffected. */
    SomfyCommand tx_command = command;
    if(app->current.flip_updown) {
        if(command == SomfyCommandUp) {
            tx_command = SomfyCommandDown;
        } else if(command == SomfyCommandDown) {
            tx_command = SomfyCommandUp;
        }
    }

    SomfyRemote tx = app->current;
    tx.counter = app->current.counter & SOMFY_COUNTER_MASK;

    app->current.counter = (app->current.counter + 1) & SOMFY_COUNTER_MASK;
    if(app->current_is_saved) {
        somfy_storage_save_counter(&app->current);
    }

    bool ok = somfy_protocol_send(&tx, tx_command, repeats);
    if(ok) {
        notification_message(app->notifications, &sequence_blink_green_100);
        notification_message(app->notifications, &sequence_single_vibro);
    } else {
        notification_message(app->notifications, &sequence_blink_red_100);
    }
    return ok;
}

static SomfyApp* somfy_app_alloc(void) {
    SomfyApp* app = malloc(sizeof(SomfyApp));

    app->gui = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);
    app->dialogs = furi_record_open(RECORD_DIALOGS);

    app->view_dispatcher = view_dispatcher_alloc();
    app->scene_manager = scene_manager_alloc(&somfy_scene_handlers, app);

    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(
        app->view_dispatcher, somfy_app_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, somfy_app_back_event_callback);
    view_dispatcher_attach_to_gui(
        app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    app->submenu = submenu_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, SomfyViewSubmenu, submenu_get_view(app->submenu));

    app->text_input = text_input_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, SomfyViewTextInput, text_input_get_view(app->text_input));

    app->byte_input = byte_input_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, SomfyViewByteInput, byte_input_get_view(app->byte_input));

    app->widget = widget_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, SomfyViewWidget, widget_get_view(app->widget));

    app->popup = popup_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, SomfyViewPopup, popup_get_view(app->popup));

    app->control_view = somfy_control_view_alloc(app);
    view_dispatcher_add_view(
        app->view_dispatcher, SomfyViewControl, somfy_control_view_get_view(app->control_view));

    app->current.frequency = SOMFY_FREQUENCY_DEFAULT;

    somfy_storage_init();

    return app;
}

static void somfy_app_free(SomfyApp* app) {
    furi_assert(app);

    view_dispatcher_remove_view(app->view_dispatcher, SomfyViewSubmenu);
    view_dispatcher_remove_view(app->view_dispatcher, SomfyViewTextInput);
    view_dispatcher_remove_view(app->view_dispatcher, SomfyViewByteInput);
    view_dispatcher_remove_view(app->view_dispatcher, SomfyViewWidget);
    view_dispatcher_remove_view(app->view_dispatcher, SomfyViewPopup);
    view_dispatcher_remove_view(app->view_dispatcher, SomfyViewControl);

    submenu_free(app->submenu);
    text_input_free(app->text_input);
    byte_input_free(app->byte_input);
    widget_free(app->widget);
    popup_free(app->popup);
    somfy_control_view_free(app->control_view);

    scene_manager_free(app->scene_manager);
    view_dispatcher_free(app->view_dispatcher);

    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);

    free(app);
}

int32_t somfy_rts_app(void* p) {
    UNUSED(p);
    SomfyApp* app = somfy_app_alloc();

    scene_manager_next_scene(app->scene_manager, SomfySceneStart);
    view_dispatcher_run(app->view_dispatcher);

    somfy_app_free(app);
    return 0;
}
