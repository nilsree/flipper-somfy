#include "../somfy_app_i.h"

static void somfy_scene_input_name_callback(void* context) {
    SomfyApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, 0);
}

void somfy_scene_input_name_on_enter(void* context) {
    SomfyApp* app = context;
    TextInput* text_input = app->text_input;

    text_input_set_header_text(text_input, app->renaming ? "Rename remote" : "Remote name");
    /* name_buf is pre-filled by the caller (default for new, current for rename). */
    text_input_set_result_callback(
        text_input,
        somfy_scene_input_name_callback,
        app,
        app->name_buf,
        SOMFY_TEXT_INPUT_MAX,
        false);
    view_dispatcher_switch_to_view(app->view_dispatcher, SomfyViewTextInput);
}

bool somfy_scene_input_name_on_event(void* context, SceneManagerEvent event) {
    SomfyApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;

        if(app->renaming) {
            /* Rename: the file name is derived from the display name, so a name
             * change means a new file. Remove the old one, then save. */
            char old_file[SOMFY_FILE_NAME_MAX];
            strncpy(old_file, app->current_file, SOMFY_FILE_NAME_MAX - 1);
            old_file[SOMFY_FILE_NAME_MAX - 1] = '\0';

            strncpy(app->current.name, app->name_buf, SOMFY_NAME_MAX_LEN);
            app->current.name[SOMFY_NAME_MAX_LEN] = '\0';

            char new_file[SOMFY_FILE_NAME_MAX];
            somfy_storage_make_basename(app->current.name, new_file, sizeof(new_file));
            if(strcmp(old_file, new_file) != 0 && old_file[0] != '\0') {
                somfy_storage_delete(old_file);
            }
            somfy_storage_save(&app->current);
            strncpy(app->current_file, new_file, SOMFY_FILE_NAME_MAX - 1);
            app->current_file[SOMFY_FILE_NAME_MAX - 1] = '\0';
            app->current_is_saved = true;
            app->renaming = false;

            scene_manager_search_and_switch_to_previous_scene(
                app->scene_manager, SomfySceneRemoteControl);
        } else {
            /* New remote (virtual or spoof): commit, save, jump to control. */
            strncpy(app->current.name, app->name_buf, SOMFY_NAME_MAX_LEN);
            app->current.name[SOMFY_NAME_MAX_LEN] = '\0';
            if(app->current.name[0] == '\0') {
                snprintf(
                    app->current.name,
                    sizeof(app->current.name),
                    "Somfy %06lX",
                    app->current.serial);
            }
            somfy_storage_save(&app->current);
            somfy_storage_make_basename(
                app->current.name, app->current_file, sizeof(app->current_file));
            app->current_is_saved = true;

            /* Unwind the add flow back to the main menu, then open control. */
            scene_manager_search_and_switch_to_previous_scene(
                app->scene_manager, SomfySceneStart);
            scene_manager_next_scene(app->scene_manager, SomfySceneRemoteControl);
        }
    }
    return consumed;
}

void somfy_scene_input_name_on_exit(void* context) {
    SomfyApp* app = context;
    text_input_reset(app->text_input);
}
