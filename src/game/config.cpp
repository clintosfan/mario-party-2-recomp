// The settings: RecompFrontend's General, Controls, Graphics, Sound and Mods tabs, with its default bindings. Its own
// Graphics options carry what a recomp needs: Resolution and MS Anti-Aliasing (high resolution), Framerate
// (interpolation to the display's rate) and Aspect Ratio and HUD Placement (widescreen). The General tab ends with the
// board's options, Board Movement and Map Scrolling, which lib/mario-party-engine's src/board_options.cpp words and
// us.toml hooks, and the game's own Title Screen Background.
//
// The title screen is one of the game's 2D background pictures (func_80050E00 loads one by its number) with the logo
// and the copyright line painted in: picture 0x3E. Its opening, a stage whose curtain rises on a picture the view then
// zooms into, and the wait for the logo after it, shows another, 0x3F, the scene without them, painted a little
// differently from 0x3E. The logo's entrance swaps in 0x3E with two patches over it, a picture of the logo's area without the
// logo, which it uncovers pixel by pixel, and a sprite of the copyright line's without it, which it fades out. The
// logo's patch is drawn at the window's resolution, as the picture under it is, and cut down to the logo and its cloud
// (patches/title.c), with either setting, so the scenery round the logo stays 0x3E's own as it appears. A demo that
// returns to the title loads 0x3E and the patches alone. Seamless makes the swap where the zoom has ended, so the wait
// for the logo shows what follows it, where Original's swap changes the scene faintly all over.

#include <filesystem>
#include <string>
#include <vector>

#include "recompui/config.h"
#include "util/file.h"
#include "../../lib/mario-party-engine/src/board_options.h"
#include "marioparty2.h"

namespace {
    enum class TitleBackground {
        Original,
        Seamless,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> title_background_options = {
        {TitleBackground::Original, "Original", "Original"},
        {TitleBackground::Seamless, "Seamless", "Seamless"},
    };
    const std::string title_background_option = "title_background";
    // Whether this title made the patches at its opening, so its logo's entrance doesn't make them again.
    int title_patches_early = 0;
}

// What us.toml's hooks ask, on the game's thread: 1 when Title Screen Background is Seamless.
extern "C" int mp_title_seamless(void) {
    auto value = recompui::config::get_general_config().get_option_value(title_background_option);
    return static_cast<TitleBackground>(std::get<uint32_t>(value)) == TitleBackground::Seamless;
}

extern "C" void mp_title_patches_early(int made) {
    title_patches_early = made;
}

// 1 while the patches made at the opening stand: never once the option is Original.
extern "C" int mp_title_patches_made_early(void) {
    return title_patches_early && mp_title_seamless();
}

void marioparty2::init_config() {
    std::filesystem::path app_dir = recompui::file::get_app_folder_path();
    if (!app_dir.empty()) {
        std::filesystem::create_directories(app_dir);
    }

    recompui::config::GeneralTabOptions general_options{};
    general_options.has_rumble_strength = true;
    general_options.has_gyro_sensitivity = true;
    general_options.has_mouse_sensitivity = true;
    recomp::config::Config& general = recompui::config::create_general_tab(general_options);
    mp_board_options::add(general);
    general.add_enum_option(
        title_background_option,
        "Title Screen Background",
        "The picture behind the title screen while it waits for its logo."
        "<br/>"
        "<b>Seamless:</b> the picture the title shows once its logo is up, as soon as the opening's zoom ends, so "
        "the scene doesn't change when the logo appears. "
        "<b>Original:</b> as on the console, another painting of the scene, a little different from that one, "
        "until the logo appears.",
        title_background_options,
        TitleBackground::Original
    );
    recompui::config::create_controls_tab();
    recompui::config::create_graphics_tab();
    recompui::config::create_sound_tab();
    recompui::config::create_mods_tab();
    recompui::config::finalize();
}
