#include "../unsafelok.h"

typedef enum {
    UnsafelokMenuRead,
    UnsafelokMenuGenerate,
    UnsafelokMenuWrite,
    UnsafelokMenuAbout,
} UnsafelokMenuIndex;

static void unsafelok_menu_callback(void* context, uint32_t index) {
    UnsafelokApp* app = context;
    switch(index) {
    case UnsafelokMenuRead:
        scene_manager_next_scene(app->scene_manager, UnsafelokSceneRead);
        break;
    case UnsafelokMenuGenerate:
        scene_manager_next_scene(app->scene_manager, UnsafelokSceneGenerate);
        break;
    case UnsafelokMenuWrite:
        scene_manager_next_scene(app->scene_manager, UnsafelokSceneWrite);
        break;
    case UnsafelokMenuAbout:
        // Show about popup
        popup_set_header(app->popup, "Unsaflok v1.0", 64, 10, AlignCenter, AlignTop);
        popup_set_text(app->popup, "Saflok Master Key Gen\nCVE-2024\n\nFor research only", 64, 30, AlignCenter, AlignTop);
        popup_set_callback(app->popup, NULL);
        view_dispatcher_switch_to_view(app->view_dispatcher, UnsafelokViewPopup);
        break;
    }
}

void unsafelok_scene_start_on_enter(void* context) {
    UnsafelokApp* app = context;
    submenu_reset(app->submenu);
    
    submenu_set_header(app->submenu, "Unsaflok");
    submenu_add_item(app->submenu, "Read Saflok Card", UnsafelokMenuRead, unsafelok_menu_callback, app);
    submenu_add_item(app->submenu, "Generate Master Key", UnsafelokMenuGenerate, unsafelok_menu_callback, app);
    submenu_add_item(app->submenu, "Write Master Card", UnsafelokMenuWrite, unsafelok_menu_callback, app);
    submenu_add_item(app->submenu, "About", UnsafelokMenuAbout, unsafelok_menu_callback, app);
    
    view_dispatcher_switch_to_view(app->view_dispatcher, UnsafelokViewSubmenu);
}

bool unsafelok_scene_start_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void unsafelok_scene_start_on_exit(void* context) {
    UNUSED(context);
}