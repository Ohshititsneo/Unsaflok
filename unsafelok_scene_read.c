#include "../unsafelok.h"

#define NFC_TIMEOUT_MS 5000

typedef enum {
    UnsafelokReadStateIdle,
    UnsafelokReadStateDetecting,
    UnsafelokReadStateReading,
    UnsafelokReadStateSuccess,
    UnsafelokReadStateFail,
} UnsafelokReadState;

static NfcCommand unsafelok_read_poller_callback(NfcGenericEvent event, void* context) {
    UnsafelokApp* app = context;
    MfClassicPoller* poller = event.poller;
    MfClassicError error;
    
    if(event.type == NfcGenericEventTypePollerFailure) {
        return NfcCommandStop;
    }
    
    // Try to read with default keys first
    MfClassicKey key = {.data = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}};
    MfClassicAuthContext auth_ctx = {};
    
    // Authenticate to sector 0
    error = mf_classic_poller_auth(poller, 0, &key, MfClassicKeyTypeA, &auth_ctx);
    if(error != MfClassicErrorNone) {
        // Try Saflok specific keys
        uint8_t saflok_key[6] = {0x5A, 0x12, 0x34, 0x00, 0x00, 0x00};
        for(size_t i = 0; i < sizeof(saflok_key_prefixes)/sizeof(saflok_key_prefixes[0]); i++) {
            memcpy(saflok_key, saflok_key_prefixes[i], 3);
            memcpy(&key.data, saflok_key, 6);
            error = mf_classic_poller_auth(poller, 0, &key, MfClassicKeyTypeA, &auth_ctx);
            if(error == MfClassicErrorNone) break;
        }
    }
    
    if(error == MfClassicErrorNone) {
        // Read block 1 (contains property/room data in Saflok)
        MfClassicBlock block;
        error = mf_classic_poller_read_block(poller, 1, &block);
        if(error == MfClassicErrorNone) {
            // Parse Saflok data structure
            // Block 1: [Property Code High][Property Code Low][Room High][Room Low][...]
            app->property_code[0] = block.data[0];
            app->property_code[1] = block.data[1];
            app->room_number[0] = block.data[2];
            app->room_number[1] = block.data[3];
            app->has_valid_card = true;
            
            // Generate master key immediately
            unsafelok_generate_master_key(app->property_code, app->room_number, app->master_key);
            
            return NfcCommandStop;
        }
    }
    
    return NfcCommandContinue;
}

void unsafelok_scene_read_on_enter(void* context) {
    UnsafelokApp* app = context;
    
    popup_set_header(app->popup, "Reading Card", 64, 5, AlignCenter, AlignTop);
    popup_set_text(app->popup, "Approach Saflok card\nto back of Flipper...", 64, 30, AlignCenter, AlignTop);
    popup_set_icon(app->popup, 32, 20, &I_NFC_manual_60x50);
    view_dispatcher_switch_to_view(app->view_dispatcher, UnsafelokViewPopup);
    
    // Start NFC poller
    NfcPollerConfig config = {
        .type = NfcProtocolMfClassic,
        .callback = unsafelok_read_poller_callback,
        .context = app,
    };
    
    app->nfc_poller = nfc_poller_alloc(app->nfc, &config);
    nfc_poller_start(app->nfc_poller);
}

bool unsafelok_scene_read_on_event(void* context, SceneManagerEvent event) {
    UnsafelokApp* app = context;
    
    if(event.type == SceneManagerEventTypeBack) {
        nfc_poller_stop(app->nfc_poller);
        nfc_poller_free(app->nfc_poller);
        return scene_manager_previous_scene(app->scene_manager);
    }
    
    if(event.type == SceneManagerEventTypeCustom) {
        if(app->has_valid_card) {
            // Show success with extracted data
            widget_reset(app->widget);
            widget_add_string_element(app->widget, 64, 5, AlignCenter, AlignTop, FontPrimary, "Card Read!");
            widget_add_string_element(app->widget, 0, 20, AlignLeft, AlignTop, FontSecondary, 
                furi_string_alloc_printf("Property: %02X%02X", app->property_code[0], app->property_code[1]));
            widget_add_string_element(app->widget, 0, 32, AlignLeft, AlignTop, FontSecondary,
                furi_string_alloc_printf("Room: %02X%02X", app->room_number[0], app->room_number[1]));
            widget_add_string_element(app->widget, 0, 44, AlignLeft, AlignTop, FontSecondary, "Master Key Generated");
            view_dispatcher_switch_to_view(app->view_dispatcher, UnsafelokViewWidget);
        } else {
            popup_set_header(app->popup, "Read Failed", 64, 5, AlignCenter, AlignTop);
            popup_set_text(app->popup, "Could not read card.\nTry different key?", 64, 30, AlignCenter, AlignTop);
            view_dispatcher_switch_to_view(app->view_dispatcher, UnsafelokViewPopup);
        }
        return true;
    }
    return false;
}

void unsafelok_scene_read_on_exit(void* context) {
    UnsafelokApp* app = context;
    nfc_poller_stop(app->nfc_poller);
    nfc_poller_free(app->nfc_poller);
    popup_reset(app->popup);
}