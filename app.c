#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <gui/modules/widget.h>

#define TAG "UnsaflokDemo"
#define MAX_LOG_ENTRIES 50

typedef enum {
    UnsaflokMainMenu,
    UnsaflokDetectView,
    UnsaflokInfoView,
    UnsaflokLogView,
    UnsaflokSimulationView
} UnsaflokView;

typedef enum {
    UnsaflokSubmenuDetect,
    UnsaflokSubmenuInfo,
    UnsaflokSubmenuLog,
    UnsaflokSubmenuSimulate
} UnsaflokSubmenuIndex;

typedef struct {
    bool is_saflok;
} DetectionResult;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    Submenu* submenu;
    Widget* info_widget;
    Widget* detect_widget;
    Widget* log_widget;
    Widget* sim_widget;

    DetectionResult detections[MAX_LOG_ENTRIES];
    uint8_t detection_count;
    bool scanning;
} UnsaflokApp;

/* ---------- Forward Declarations ---------- */

static void unsaflok_menu_callback(void* context, uint32_t index);
static void unsaflok_detect_start(UnsaflokApp* app);
static void unsaflok_show_simulation(UnsaflokApp* app);
static void unsaflok_back_callback(void* context, uint32_t index);
static void unsaflok_app_show_about(UnsaflokApp* app);
static void unsaflok_app_show_log(UnsaflokApp* app);

/* ---------- App Allocation ---------- */

static UnsaflokApp* unsaflok_app_alloc() {
    UnsaflokApp* app = malloc(sizeof(UnsaflokApp));
    memset(app, 0, sizeof(UnsaflokApp));

    app->gui = furi_record_open(RECORD_GUI);
    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_attach_to_gui(
        app->view_dispatcher,
        app->gui,
        ViewDispatcherTypeFullscreen);

    app->submenu = submenu_alloc();
    submenu_add_item(app->submenu, "Detect Saflok", UnsaflokSubmenuDetect, unsaflok_menu_callback, app);
    submenu_add_item(app->submenu, "About", UnsaflokSubmenuInfo, unsaflok_menu_callback, app);
    submenu_add_item(app->submenu, "Detection Log", UnsaflokSubmenuLog, unsaflok_menu_callback, app);
    submenu_add_item(app->submenu, "Simulation (Demo)", UnsaflokSubmenuSimulate, unsaflok_menu_callback, app);

    view_dispatcher_add_view(app->view_dispatcher, UnsaflokMainMenu, submenu_get_view(app->submenu));

    app->info_widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsaflokInfoView, widget_get_view(app->info_widget));

    app->detect_widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsaflokDetectView, widget_get_view(app->detect_widget));

    app->log_widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsaflokLogView, widget_get_view(app->log_widget));

    app->sim_widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, UnsaflokSimulationView, widget_get_view(app->sim_widget));

    view_dispatcher_switch_to_view(app->view_dispatcher, UnsaflokMainMenu);

    return app;
}

/* ---------- Menu ---------- */

static void unsaflok_menu_callback(void* context, uint32_t index) {
    UnsaflokApp* app = context;

    switch(index) {
    case UnsaflokSubmenuDetect:
        view_dispatcher_switch_to_view(app->view_dispatcher, UnsaflokDetectView);
        unsaflok_detect_start(app);
        break;

    case UnsaflokSubmenuInfo:
        unsaflok_app_show_about(app);
        view_dispatcher_switch_to_view(app->view_dispatcher, UnsaflokInfoView);
        break;

    case UnsaflokSubmenuLog:
        unsaflok_app_show_log(app);
        view_dispatcher_switch_to_view(app->view_dispatcher, UnsaflokLogView);
        break;

    case UnsaflokSubmenuSimulate:
        unsaflok_show_simulation(app);
        view_dispatcher_switch_to_view(app->view_dispatcher, UnsaflokSimulationView);
        break;
    }
}

/* ---------- Detection (Simulated) ---------- */

static void unsaflok_detect_start(UnsaflokApp* app) {
    if(app->scanning) return;
    app->scanning = true;

    widget_reset(app->detect_widget);
    widget_add_string_element(app->detect_widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "NFC Detection");
    widget_add_string_element(app->detect_widget, 64, 35, AlignCenter, AlignCenter, FontSecondary, "Scanning...");
    view_dispatcher_draw(app->view_dispatcher);

    furi_delay_ms(1500);

    widget_reset(app->detect_widget);
    widget_add_string_element(app->detect_widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "Detection Complete");
    widget_add_string_element(app->detect_widget, 64, 35, AlignCenter, AlignCenter, FontSecondary, "MIFARE Classic 1K");
    widget_add_string_element(app->detect_widget, 64, 45, AlignCenter, AlignCenter, FontSecondary, "Potential Saflok: YES");
    widget_add_button_element(app->detect_widget, GuiButtonTypeLeft, "Back", unsaflok_back_callback, app);

    if(app->detection_count < MAX_LOG_ENTRIES) {
        app->detections[app->detection_count].is_saflok = true;
        app->detection_count++;
    }

    app->scanning = false;
}

/* ---------- About ---------- */

static void unsaflok_app_show_about(UnsaflokApp* app) {
    widget_reset(app->info_widget);

    widget_add_string_element(app->info_widget, 64, 10, AlignCenter, AlignCenter, FontPrimary, "Unsaflok Demo");
    widget_add_string_multiline_element(
        app->info_widget,
        5,
        25,
        AlignLeft,
        AlignTop,
        FontSecondary,
        "Educational demonstration tool.\n\n"
        "Detects possible MIFARE Classic\n"
        "usage patterns in legacy systems.\n\n"
        "No exploit functionality included.\n\n"
        "For research & awareness only.");

    widget_add_button_element(app->info_widget, GuiButtonTypeLeft, "Back", unsaflok_back_callback, app);
}

/* ---------- Log ---------- */

static void unsaflok_app_show_log(UnsaflokApp* app) {
    widget_reset(app->log_widget);

    widget_add_string_element(app->log_widget, 64, 10, AlignCenter, AlignCenter, FontPrimary, "Detection Log");

    if(app->detection_count == 0) {
        widget_add_string_element(app->log_widget, 64, 35, AlignCenter, AlignCenter, FontSecondary, "No detections yet");
    } else {
        char line[32];
        for(uint8_t i = 0; i < app->detection_count && i < 5; i++) {
            snprintf(line, sizeof(line), "%d: Saflok DETECTED", i + 1);
            widget_add_string_element(app->log_widget, 5, 20 + (i * 10), AlignLeft, AlignTop, FontSecondary, line);
        }
    }

    widget_add_button_element(app->log_widget, GuiButtonTypeLeft, "Back", unsaflok_back_callback, app);
}

/* ---------- Simulation ---------- */

static void unsaflok_show_simulation(UnsaflokApp* app) {
    widget_reset(app->sim_widget);

    widget_add_string_element(app->sim_widget, 64, 10, AlignCenter, AlignCenter, FontPrimary, "Attack Simulation");

    widget_add_string_multiline_element(
        app->sim_widget,
        5,
        25,
        AlignLeft,
        AlignTop,
        FontSecondary,
        "Demonstrates theoretical flow:\n"
        "1. Read keycard\n"
        "2. Derive key\n"
        "3. Create forged cards\n\n"
        "Exploit NOT implemented.");

    widget_add_button_element(app->sim_widget, GuiButtonTypeLeft, "Back", unsaflok_back_callback, app);
}

/* ---------- Back ---------- */

static void unsaflok_back_callback(void* context, uint32_t index) {
    UNUSED(index);
    UnsaflokApp* app = context;
    view_dispatcher_switch_to_view(app->view_dispatcher, UnsaflokMainMenu);
}

/* ---------- Main ---------- */

int32_t unsaflok_app_main(void* p) {
    UNUSED(p);

    UnsaflokApp* app = unsaflok_app_alloc();
    view_dispatcher_run(app->view_dispatcher);

    submenu_free(app->submenu);
    widget_free(app->info_widget);
    widget_free(app->detect_widget);
    widget_free(app->log_widget);
    widget_free(app->sim_widget);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_GUI);

    free(app);
    return 0;
}
