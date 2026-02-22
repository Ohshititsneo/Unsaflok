#include "../unsafelok.h"

static void byte_input_callback(void* context) {
    UnsafelokApp* app = context;
    // Property code entered, now generate
    unsafelok_generate_master_key(app->property_code, app->room_number, app->master_key);
    scene_manager_next_scene(app->scene_manager, UnsafelokSceneWrite);
}

void unsafelok_scene_generate_on_enter(void* context) {
    UnsafelokApp* app = context;
    
    if(app->has_valid_card) {
        // Already have data from read, skip to write
        scene_manager_next_scene(app->scene_manager, UnsafelokSceneWrite);
        return;
    }
    
    // Manual entry mode
    byte_input_set_header_text(app->byte_input, "Enter Property Code (2 bytes)");
    byte_input_set_result_callback(app->byte_input, byte_input_callback, NULL, app, app->property_code, 2);
    view_dispatcher_switch_to_view(app->view_dispatcher, UnsafelokViewByteInput);
}

bool unsafelok_scene_generate_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void unsafelok_scene_generate_on_exit(void* context) {
    UnsafelokApp* app = context;
    byte_input_set_result_callback(app->byte_input, NULL, NULL, NULL, NULL, 0);
}