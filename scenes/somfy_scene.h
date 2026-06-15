#pragma once

#include <gui/scene_manager.h>

/* Scene id enum, generated from somfy_scene_config.h. */
#define ADD_SCENE(prefix, name, id) SomfyScene##id,
typedef enum {
#include "somfy_scene_config.h"
    SomfySceneNum,
} SomfyScene;
#undef ADD_SCENE

extern const SceneManagerHandlers somfy_scene_handlers;

/* Per-scene handler prototypes, generated from somfy_scene_config.h. */
#define ADD_SCENE(prefix, name, id)                                            \
    void prefix##_scene_##name##_on_enter(void* context);                      \
    bool prefix##_scene_##name##_on_event(void* context, SceneManagerEvent event); \
    void prefix##_scene_##name##_on_exit(void* context);
#include "somfy_scene_config.h"
#undef ADD_SCENE
