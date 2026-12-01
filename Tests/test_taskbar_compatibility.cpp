#include <catch2/catch_test_macros.hpp>
#include "config_io.h"
#include "composition_api.h"
#include "transparency_config.h"
#include <windows.h>
#include <cJSON.h>

TEST_CASE("LiveWallpaper compatibility defaults off and preserves normal acrylic", "[transparency][compatibility]") {
    TE_TransparencySettings settings;
    TE_TransparencyConfigSetDefaults(&settings);

    REQUIRE_FALSE(settings.live_wallpaper_compatibility);
    REQUIRE(TE_ComputeAccentPolicy(&settings).AccentState == ACCENT_ENABLE_ACRYLICBLURBEHIND);

    settings.live_wallpaper_compatibility = true;
    settings.color_argb = 0x80406080u;
    settings.opacity = 0.5f;
    const ACCENT_POLICY compatible = TE_ComputeAccentPolicy(&settings);
    REQUIRE(compatible.AccentState == ACCENT_ENABLE_TRANSPARENTGRADIENT);
    REQUIRE(compatible.AccentFlags == 2);
    REQUIRE(compatible.GradientColor == 0x40806040u);

    settings.live_wallpaper_compatibility = false;
    REQUIRE(TE_ComputeAccentPolicy(&settings).AccentState == ACCENT_ENABLE_ACRYLICBLURBEHIND);
}

TEST_CASE("LiveWallpaper compatibility parses from root and plugin config", "[transparency][compatibility]") {
    TE_TransparencySettings settings;
    REQUIRE(TE_TransparencyConfigParse("{}", &settings));
    REQUIRE_FALSE(settings.live_wallpaper_compatibility);

    REQUIRE(TE_TransparencyConfigParse("{\"live_wallpaper_compatibility\":true}", &settings));
    REQUIRE(settings.live_wallpaper_compatibility);

    REQUIRE(TE_TransparencyConfigParse(
        "{\"plugins\":{\"taskbar_transparency\":{\"live_wallpaper_compatibility\":false}}}", &settings));
    REQUIRE_FALSE(settings.live_wallpaper_compatibility);
}

TEST_CASE("LiveWallpaper compatibility persists through ConfigIO", "[transparency][compatibility]") {
    wchar_t temp_dir[MAX_PATH]{};
    REQUIRE(GetTempPathW(ARRAYSIZE(temp_dir), temp_dir) != 0);
    wchar_t temp_path[MAX_PATH]{};
    REQUIRE(GetTempFileNameW(temp_dir, L"tecompat", 0, temp_path) != 0);
    struct TempFileCleanup {
        wchar_t* path;
        ~TempFileCleanup() { if (path) DeleteFileW(path); }
    } cleanup{ temp_path };

    cJSON* root = cJSON_CreateObject();
    REQUIRE(root != nullptr);
    REQUIRE(SUCCEEDED(ConfigIO_SetPluginValue(root, "taskbar_transparency",
        "live_wallpaper_compatibility", cJSON_CreateTrue())));
    REQUIRE(SUCCEEDED(ConfigIO_Save(temp_path, root)));
    cJSON_Delete(root);

    cJSON* loaded = ConfigIO_Load(temp_path);
    REQUIRE(loaded != nullptr);
    const cJSON* persisted = ConfigIO_GetPluginValue(loaded, "taskbar_transparency",
        "live_wallpaper_compatibility");
    REQUIRE(cJSON_IsTrue(persisted));
    char* serialized = cJSON_PrintUnformatted(loaded);
    REQUIRE(serialized != nullptr);
    TE_TransparencySettings settings;
    REQUIRE(TE_TransparencyConfigParse(serialized, &settings));
    REQUIRE(settings.live_wallpaper_compatibility);
    cJSON_free(serialized);
    cJSON_Delete(loaded);
}
