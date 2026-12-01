#include <catch2/catch_test_macros.hpp>
#include "taskbar_resize.h"
#include <sdk/te_plugin.h>
#include <sdk/te_events.h>
#include <cJSON.h>
#include <commctrl.h>
#include <cmath>

extern "C" const PluginInterface* GetPluginInterface(void);

TEST_CASE("Taskbar Resize - DPI Scaling", "[plugin][taskbar_resize][dpi]") {
    SECTION("Standard 96 DPI (100%)") {
        REQUIRE(TE_ScaleDPI(48, 96) == 48);
        REQUIRE(TE_ScaleDPI(36, 96) == 36);
        REQUIRE(TE_ScaleDPI(32, 96) == 32);
        REQUIRE(TE_ScaleDPI(30, 96) == 30);
        REQUIRE(TE_ScaleDPI(24, 96) == 24);
    }

    SECTION("120 DPI (125% Scale)") {
        REQUIRE(TE_ScaleDPI(48, 120) == 60);
        REQUIRE(TE_ScaleDPI(36, 120) == 45);
        REQUIRE(TE_ScaleDPI(32, 120) == 40);
        REQUIRE(TE_ScaleDPI(24, 120) == 30);
    }

    SECTION("144 DPI (150% Scale)") {
        REQUIRE(TE_ScaleDPI(48, 144) == 72);
        REQUIRE(TE_ScaleDPI(36, 144) == 54);
        REQUIRE(TE_ScaleDPI(32, 144) == 48);
        REQUIRE(TE_ScaleDPI(24, 144) == 36);
    }

    SECTION("192 DPI (200% Scale)") {
        REQUIRE(TE_ScaleDPI(48, 192) == 96);
        REQUIRE(TE_ScaleDPI(36, 192) == 72);
        REQUIRE(TE_ScaleDPI(32, 192) == 64);
        REQUIRE(TE_ScaleDPI(24, 192) == 48);
    }

    SECTION("Zero DPI Handling") {
        REQUIRE(TE_ScaleDPI(48, 0) == 0);
        REQUIRE(TE_ScaleDPI(32, 0) == 0);
    }
}

TEST_CASE("Taskbar Resize - Vertical Centering Offset Symmetry", "[plugin][taskbar_resize][centering]") {
    const uint32_t dpis[] = { 96, 120, 144, 192 };

    SECTION("Default 48px Taskbar Has Zero Offset") {
        for (uint32_t dpi : dpis) {
            int offset = TE_CalculateCenteringOffset(48, 48, 0, 0, dpi);
            REQUIRE(offset == 0);
        }
    }

    SECTION("32px Sweet Spot Centering Symmetry") {
        for (uint32_t dpi : dpis) {
            int bar_h = TE_ScaleDPI(32, dpi);
            int icon_h = TE_ScaleDPI(24, dpi);
            int def_top_pad = TE_ScaleDPI(12, dpi);

            int offset = TE_CalculateCenteringOffset(32, 48, 0, 0, dpi);
            int actual_top_pad = def_top_pad + offset;
            int actual_bot_pad = bar_h - (actual_top_pad + icon_h);

            // Verify symmetric centering: top padding == bottom padding
            REQUIRE(std::abs(actual_top_pad - actual_bot_pad) <= 1);
            REQUIRE(actual_top_pad > 0);
            REQUIRE(actual_bot_pad > 0);
        }
    }

    SECTION("36px Relaxed Compact Centering Symmetry") {
        for (uint32_t dpi : dpis) {
            int bar_h = TE_ScaleDPI(36, dpi);
            int icon_h = TE_ScaleDPI(24, dpi);
            int def_top_pad = TE_ScaleDPI(12, dpi);

            int offset = TE_CalculateCenteringOffset(36, 48, 0, 0, dpi);
            int actual_top_pad = def_top_pad + offset;
            int actual_bot_pad = bar_h - (actual_top_pad + icon_h);

            REQUIRE(std::abs(actual_top_pad - actual_bot_pad) <= 1);
            REQUIRE(actual_top_pad > 0);
            REQUIRE(actual_bot_pad > 0);
        }
    }

    SECTION("30px Compact Centering Symmetry") {
        for (uint32_t dpi : dpis) {
            int bar_h = TE_ScaleDPI(30, dpi);
            int icon_h = TE_ScaleDPI(24, dpi);
            int def_top_pad = TE_ScaleDPI(12, dpi);

            int offset = TE_CalculateCenteringOffset(30, 48, 0, 0, dpi);
            int actual_top_pad = def_top_pad + offset;
            int actual_bot_pad = bar_h - (actual_top_pad + icon_h);

            REQUIRE(std::abs(actual_top_pad - actual_bot_pad) <= 1);
            REQUIRE(actual_top_pad >= 0);
            REQUIRE(actual_bot_pad >= 0);
        }
    }

    SECTION("24px Ultra-Thin Centering (Edge to Edge)") {
        for (uint32_t dpi : dpis) {
            int bar_h = TE_ScaleDPI(24, dpi);
            int icon_h = TE_ScaleDPI(24, dpi);
            int def_top_pad = TE_ScaleDPI(12, dpi);

            int offset = TE_CalculateCenteringOffset(24, 48, 0, 0, dpi);
            int actual_top_pad = def_top_pad + offset;
            int actual_bot_pad = bar_h - (actual_top_pad + icon_h);

            REQUIRE(std::abs(actual_top_pad - actual_bot_pad) <= 1);
            REQUIRE(actual_top_pad >= 0);
            REQUIRE(actual_bot_pad >= 0);
        }
    }

    SECTION("Custom Padding Adjustments") {
        int base_offset = TE_CalculateCenteringOffset(32, 48, 0, 0, 96);
        int nudge_down = TE_CalculateCenteringOffset(32, 48, 4, 0, 96);
        int nudge_up = TE_CalculateCenteringOffset(32, 48, 0, 4, 96);

        REQUIRE(nudge_down == base_offset + 2);
        REQUIRE(nudge_up == base_offset - 2);
    }
}

TEST_CASE("Taskbar Resize - Desktop WorkArea Across DPIs", "[plugin][taskbar_resize][workarea]") {
    RECT monitor_1080p = { 0, 0, 1920, 1080 };
    RECT monitor_1440p = { 0, 0, 2560, 1440 };
    RECT monitor_4k    = { 0, 0, 3840, 2160 };

    SECTION("1080p at 96 DPI (100%) - 32px Height") {
        RECT wa;
        REQUIRE(TE_CalculateWorkArea(&monitor_1080p, 32, 96, &wa) == TRUE);
        REQUIRE(wa.left == 0);
        REQUIRE(wa.top == 0);
        REQUIRE(wa.right == 1920);
        REQUIRE(wa.bottom == 1080 - 32); // 1048
    }

    SECTION("1080p at 120 DPI (125%) - 32px Height") {
        RECT wa;
        REQUIRE(TE_CalculateWorkArea(&monitor_1080p, 32, 120, &wa) == TRUE);
        REQUIRE(wa.left == 0);
        REQUIRE(wa.top == 0);
        REQUIRE(wa.right == 1920);
        REQUIRE(wa.bottom == 1080 - 40); // 1040
    }

    SECTION("1440p at 144 DPI (150%) - 32px Height") {
        RECT wa;
        REQUIRE(TE_CalculateWorkArea(&monitor_1440p, 32, 144, &wa) == TRUE);
        REQUIRE(wa.left == 0);
        REQUIRE(wa.top == 0);
        REQUIRE(wa.right == 2560);
        REQUIRE(wa.bottom == 1440 - 48); // 1392
    }

    SECTION("4K at 192 DPI (200%) - 32px Height") {
        RECT wa;
        REQUIRE(TE_CalculateWorkArea(&monitor_4k, 32, 192, &wa) == TRUE);
        REQUIRE(wa.left == 0);
        REQUIRE(wa.top == 0);
        REQUIRE(wa.right == 3840);
        REQUIRE(wa.bottom == 2160 - 64); // 2096
    }

    SECTION("Invalid Arguments Handling") {
        RECT wa;
        REQUIRE(TE_CalculateWorkArea(nullptr, 32, 96, &wa) == FALSE);
        REQUIRE(TE_CalculateWorkArea(&monitor_1080p, 32, 96, nullptr) == FALSE);
    }
}

namespace {
struct TestSubscription {
    uint32_t event_type = 0;
    void (*callback)(uint32_t, const void*, void*) = nullptr;
    void* user_data = nullptr;
};

static TestSubscription g_test_subs[8]{};
static int g_test_sub_count = 0;

static HRESULT TestSubscribe(uint32_t event_type, void (*callback)(uint32_t, const void*, void*), void* user_data) {
    if (g_test_sub_count < 8) {
        g_test_subs[g_test_sub_count++] = { event_type, callback, user_data };
    }
    return TE_S_OK;
}

static HRESULT TestUnsubscribe(uint32_t event_type, void (*callback)(uint32_t, const void*, void*)) {
    for (int i = 0; i < g_test_sub_count; ++i) {
        if (g_test_subs[i].event_type == event_type && g_test_subs[i].callback == callback) {
            g_test_subs[i] = g_test_subs[--g_test_sub_count];
            return TE_S_OK;
        }
    }
    return TE_S_OK;
}

static void FireTestEvent(uint32_t event_type, const void* data) {
    for (int i = 0; i < g_test_sub_count; ++i) {
        if (g_test_subs[i].event_type == event_type && g_test_subs[i].callback) {
            g_test_subs[i].callback(event_type, data, g_test_subs[i].user_data);
        }
    }
}
} // namespace

TEST_CASE("Taskbar Resize - Subclass Safety, Unrelated Config Isolation, and Cleanup", "[plugin][taskbar_resize][regression]") {
    const HINSTANCE hInst = GetModuleHandleW(nullptr);
    const wchar_t* parentClass = L"TE_TestTaskbarParentClass";
    const wchar_t* bridgeClass = L"Windows.UI.Composition.DesktopWindowContentBridge";

    WNDCLASSW wcParent{};
    wcParent.lpfnWndProc = DefWindowProcW;
    wcParent.hInstance = hInst;
    wcParent.lpszClassName = parentClass;
    RegisterClassW(&wcParent);

    WNDCLASSW wcBridge{};
    wcBridge.lpfnWndProc = DefWindowProcW;
    wcBridge.hInstance = hInst;
    wcBridge.lpszClassName = bridgeClass;
    RegisterClassW(&wcBridge);

    HWND parent = CreateWindowExW(0, parentClass, L"", WS_POPUP, 0, 0, 800, 48, nullptr, nullptr, hInst, nullptr);
    REQUIRE(parent != nullptr);

    HWND bridge = CreateWindowExW(0, bridgeClass, L"", WS_CHILD, 0, 0, 800, 48, parent, nullptr, hInst, nullptr);
    REQUIRE(bridge != nullptr);

    g_test_sub_count = 0;
    cJSON* cfg = cJSON_CreateObject();
    cJSON_AddNumberToObject(cfg, "height", 48);
    cJSON_AddNumberToObject(cfg, "padding_top", 4);
    cJSON_AddNumberToObject(cfg, "padding_bottom", 0);
    cJSON_AddNumberToObject(cfg, "icon_spacing", 4);

    PluginContext ctx{};
    ctx.struct_size = sizeof(PluginContext);
    ctx.api_version = TE_API_VERSION;
    ctx.taskbar_hwnd = parent;
    ctx.monitor = MonitorFromWindow(parent, MONITOR_DEFAULTTOPRIMARY);
    ctx.dpi = 96;
    ctx.config = cfg;
    ctx.subscribe = TestSubscribe;
    ctx.unsubscribe = TestUnsubscribe;

    const PluginInterface* iface = GetPluginInterface();
    REQUIRE(iface != nullptr);
    REQUIRE(SUCCEEDED(iface->Initialize(&ctx)));
    REQUIRE(SUCCEEDED(iface->Enable()));

    RECT enabledParentRect{};
    REQUIRE(GetWindowRect(parent, &enabledParentRect));
    const int expectedParentW = enabledParentRect.right - enabledParentRect.left;
    REQUIRE(expectedParentW > 0);

    // Regression 1: Pure Z-order SetWindowPos with SWP_NOMOVE | SWP_NOSIZE must NOT zero bridge width
    SetWindowPos(bridge, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    RECT bridgeRect{};
    REQUIRE(GetWindowRect(bridge, &bridgeRect));
    REQUIRE((bridgeRect.right - bridgeRect.left) == expectedParentW);

    // Regression 2: Parent Z-order SetWindowPos with SWP_NOMOVE | SWP_NOSIZE must NOT trigger re-entrant loops
    SetWindowPos(parent, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    RECT parentRect{};
    REQUIRE(GetWindowRect(parent, &parentRect));
    REQUIRE((parentRect.right - parentRect.left) == expectedParentW);

    // Regression 3: Unrelated plugin config changes (e.g. widgets disabled) must NOT disable taskbar_resize
    cJSON* unrelatedCfg = cJSON_CreateObject();
    cJSON_AddBoolToObject(unrelatedCfg, "enabled", 0);
    TE_ConfigChangedData unrelatedEvent{};
    unrelatedEvent.plugin_name = "widgets";
    unrelatedEvent.new_config = unrelatedCfg;
    FireTestEvent(TE_EVENT_CONFIG_CHANGED, &unrelatedEvent);
    cJSON_Delete(unrelatedCfg);

    REQUIRE(g_test_sub_count == 2);
    SetWindowPos(bridge, nullptr, 0, 0, 750, 40, SWP_NOZORDER | SWP_NOACTIVATE);
    REQUIRE(GetWindowRect(bridge, &bridgeRect));
    POINT bridgeTopLeft{ bridgeRect.left, bridgeRect.top };
    ScreenToClient(parent, &bridgeTopLeft);
    REQUIRE(bridgeTopLeft.y == 2);
    REQUIRE((bridgeRect.right - bridgeRect.left) == 750);
    REQUIRE((bridgeRect.bottom - bridgeRect.top) == 48);

    // Regression 4: Disable cleanly removes ALL subclasses and subscriptions
    REQUIRE(SUCCEEDED(iface->Disable()));
    REQUIRE(g_test_sub_count == 0);

    // Verify BridgeSubclassProc is no longer active after Disable
    SetWindowPos(bridge, nullptr, 0, 10, 750, 40, SWP_NOZORDER | SWP_NOACTIVATE);
    REQUIRE(GetWindowRect(bridge, &bridgeRect));
    bridgeTopLeft = { bridgeRect.left, bridgeRect.top };
    ScreenToClient(parent, &bridgeTopLeft);
    REQUIRE(bridgeTopLeft.y == 10);
    REQUIRE((bridgeRect.bottom - bridgeRect.top) == 40);

    // Verify ResizeSubclassProc is no longer active after Disable
    SetWindowPos(parent, nullptr, 0, 0, 750, 40, SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
    REQUIRE(GetWindowRect(parent, &parentRect));
    REQUIRE((parentRect.bottom - parentRect.top) == 40);

    // Regression 5: Shutdown while still enabled cleans up subclasses and subscriptions safely
    REQUIRE(SUCCEEDED(iface->Enable()));
    REQUIRE(g_test_sub_count == 2);
    REQUIRE(SUCCEEDED(iface->Shutdown()));
    REQUIRE(g_test_sub_count == 0);

    SetWindowPos(bridge, nullptr, 0, 12, 700, 36, SWP_NOZORDER | SWP_NOACTIVATE);
    REQUIRE(GetWindowRect(bridge, &bridgeRect));
    bridgeTopLeft = { bridgeRect.left, bridgeRect.top };
    ScreenToClient(parent, &bridgeTopLeft);
    REQUIRE(bridgeTopLeft.y == 12);
    REQUIRE((bridgeRect.bottom - bridgeRect.top) == 36);

    cJSON_Delete(cfg);
    DestroyWindow(bridge);
    DestroyWindow(parent);
    UnregisterClassW(bridgeClass, hInst);
    UnregisterClassW(parentClass, hInst);
}
