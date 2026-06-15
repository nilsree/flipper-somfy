#pragma once

#include "somfy.h"
#include "protocol/somfy_protocol.h"
#include "storage/somfy_storage.h"
#include "scenes/somfy_scene.h"

#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/scene_manager.h>
#include <gui/modules/submenu.h>
#include <gui/modules/text_input.h>
#include <gui/modules/byte_input.h>
#include <gui/modules/widget.h>
#include <gui/modules/popup.h>
#include <gui/view.h>
#include <notification/notification.h>
#include <notification/notification_messages.h>
#include <dialogs/dialogs.h>

#define SOMFY_TEXT_INPUT_MAX (SOMFY_NAME_MAX_LEN + 1)

/* Views owned by the view dispatcher. */
typedef enum {
    SomfyViewSubmenu,
    SomfyViewTextInput,
    SomfyViewByteInput,
    SomfyViewWidget,
    SomfyViewPopup,
    SomfyViewControl, /* custom Up/My/Down control surface */
} SomfyView;

/* Custom events emitted by the control view and consumed by scenes. */
typedef enum {
    SomfyCustomEventSendUp = 100,
    SomfyCustomEventSendMy,
    SomfyCustomEventSendDown,
    SomfyCustomEventSendProg,
    SomfyCustomEventControlOptions,
} SomfyCustomEvent;

typedef struct SomfyControlView SomfyControlView;

struct SomfyApp {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    NotificationApp* notifications;
    DialogsApp* dialogs;

    /* GUI modules */
    Submenu* submenu;
    TextInput* text_input;
    ByteInput* byte_input;
    Widget* widget;
    Popup* popup;
    SomfyControlView* control_view;

    /* The remote currently being controlled or edited. */
    SomfyRemote current;
    char current_file[SOMFY_FILE_NAME_MAX]; /* base name, no extension */
    bool current_is_saved;

    /* Scratch buffers for the add / edit flows. */
    SomfyRemoteKind add_kind;
    uint8_t edit_serial[3]; /* big-endian: [0]=MSB .. [2]=LSB of 24-bit serial */
    uint8_t edit_counter[2]; /* big-endian: [0]=MSB, [1]=LSB of 16-bit counter */
    char name_buf[SOMFY_TEXT_INPUT_MAX];
    bool renaming; /* TextInput is for renaming an existing remote */

    /* Remote list: maps submenu index -> stored file base name + display name. */
    char list_files[SOMFY_MAX_REMOTES][SOMFY_FILE_NAME_MAX];
    char list_names[SOMFY_MAX_REMOTES][SOMFY_NAME_MAX_LEN + 1];
    uint32_t list_count;
};

typedef struct SomfyApp SomfyApp;

/* ---- Custom control view (defined in scenes/somfy_control_view.c) ---- */

SomfyControlView* somfy_control_view_alloc(SomfyApp* app);
void somfy_control_view_free(SomfyControlView* cv);
View* somfy_control_view_get_view(SomfyControlView* cv);
/* Refresh the on-screen counter/name from app->current. */
void somfy_control_view_refresh(SomfyControlView* cv);

/* ---- Shared helpers (somfy_app.c) ---- */

/* Send `command` for app->current, then (for Up/My/Down) increment + persist
 * the counter. Shows brief LED/vibro feedback. Returns true on success. */
bool somfy_app_send_command(SomfyApp* app, SomfyCommand command);

/* As somfy_app_send_command, but with an explicit number of repeated frames
 * (e.g. SOMFY_REPEAT_PROG_HOLD to emulate a ~3 s PROG button hold). */
bool somfy_app_send_command_repeats(SomfyApp* app, SomfyCommand command, uint8_t repeats);

/* Build current.serial/counter from the edit_serial/edit_counter byte buffers. */
void somfy_app_apply_edit_buffers(SomfyApp* app);
