#include "somfy_scene.h"

/* Generate the handler tables from the scene config. */

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
void (*const somfy_scene_on_enter_handlers[])(void*) = {
#include "somfy_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
bool (*const somfy_scene_on_event_handlers[])(void*, SceneManagerEvent) = {
#include "somfy_scene_config.h"
};
#undef ADD_SCENE

#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
void (*const somfy_scene_on_exit_handlers[])(void*) = {
#include "somfy_scene_config.h"
};
#undef ADD_SCENE

const SceneManagerHandlers somfy_scene_handlers = {
    .on_enter_handlers = somfy_scene_on_enter_handlers,
    .on_event_handlers = somfy_scene_on_event_handlers,
    .on_exit_handlers = somfy_scene_on_exit_handlers,
    .scene_num = SomfySceneNum,
};
