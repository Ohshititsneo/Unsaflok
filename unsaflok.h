#pragma once

#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/scene_manager.h>
#include <gui/modules/submenu.h>
#include <gui/modules/popup.h>
#include <gui/modules/loading.h>
#include <gui/modules/text_input.h>
#include <gui/modules/byte_input.h>
#include <gui/modules/widget.h>
#include <nfc/nfc_device.h>
#include <nfc/nfc_poller.h>
#include <nfc/nfc_listener.h>
#include <nfc/protocols/mf_classic/mf_classic.h>
#include <storage/storage.h>
#include <dialogs/dialogs.h>

#define TAG "Unsaflok"

typedef enum {
    UnsafelokSceneStart,
    UnsafelokSceneRead,
    UnsafelokSceneGenerate,
    UnsafelokSceneWrite,
    UnsafelokSceneCount,
} UnsafelokScene;

typedef enum {
    UnsafelokViewSubmenu,
    UnsafelokViewPopup,
    UnsafelokViewLoading,
    UnsafelokViewTextInput,
    UnsafelokViewByteInput,
    UnsafelokViewWidget,
} UnsafelokView;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    
    Submenu* submenu;
    Popup* popup;
    Loading* loading;
    TextInput* text_input;
    ByteInput* byte_input;
    Widget* widget;
    
    Nfc* nfc;
    NfcDevice* nfc_device;
    MfClassicData* mf_classic_data;
    
    // Saflok specific
    uint8_t property_code[2];
    uint8_t room_number[2];
    uint8_t master_key[6];
    bool has_valid_card;
    
    char text_buffer[32];
} UnsafelokApp;

void unsafelok_scene_start_on_enter(void* context);
bool unsafelok_scene_start_on_event(void* context, SceneManagerEvent event);
void unsafelok_scene_start_on_exit(void* context);

void unsafelok_scene_read_on_enter(void* context);
bool unsafelok_scene_read_on_event(void* context, SceneManagerEvent event);
void unsafelok_scene_read_on_exit(void* context);

void unsafelok_scene_generate_on_enter(void* context);
bool unsafelok_scene_generate_on_event(void* context, SceneManagerEvent event);
void unsafelok_scene_generate_on_exit(void* context);

void unsafelok_scene_write_on_enter(void* context);
bool unsafelok_scene_write_on_event(void* context, SceneManagerEvent event);
void unsafelok_scene_write_on_exit(void* context);