// Zorlduh's entry point. It activates the game's engine configuration, creates the four engine
// objects and the audio system, registers the game's sounds, loads the game's art and maps, and runs the
// loop until the window is closed. The game opens on the title screen: the game's name and the title
// menu. In play, each tick runs the game's scene: the hero walks the world, the readable things answer
// Interact, and the hero and the lake's enemies fight. After each tick the sounds its events name play:
// the sword, a hit, a kill, a touch, the game over, a heart taken, every menu's moves and choices, and the
// message box opening, typing, and turning its pages. Each displayed frame is the scene's layers — the
// areas on screen with their actors among them, the hero's sword and its swish while it swings, and the
// hero flickering while it is out of reach — and its fade, placed under the HUD strip; in the strip the
// hero's hearts and the current area's name on the top row and the coins the hero carries beneath the
// hearts, over it the message box while a script shows a message, and over it all the pause menu while
// Start holds the world still.

#include <string_view>
#include <utility>

#include "retropp/audio_library.h"
#include "retropp/audio_system.h"
#include "retropp/clock.h"
#include "retropp/draw_state.h"
#include "retropp/engine_config.h"
#include "retropp/input.h"
#include "retropp/renderer.h"
#include "retropp/run_loop.h"
#include "retropp/sdl_platform.h"
#include "retropp/windowed_host.h"

#include "assets/assets.h"
#include "audio/cues.h"
#include "config/config.h"
#include "game/sim.h"
#include "input/input.h"
#include "LayerKit/sprite_layer.h"
#include "render/area_name.h"
#include "render/coin_count.h"
#include "render/combat.h"
#include "render/dialog.h"
#include "render/heart_meter.h"
#include "render/layers.h"
#include "render/layout.h"
#include "render/menus.h"

int main() {
    retropp::EngineConfig::setActive(zorlduh::engineConfig());

    retropp::SteadyClock clock;
    retropp::SdlPlatform platform;
    retropp::AudioSystem audio{retropp::AudioKind::Pcm};  // after the platform, which starts SDL's audio
    retropp::Renderer renderer{platform.device(), platform.sdlWindow()};
    retropp::RunLoop loop{clock};
    platform.actions(zorlduh::actionMap());

    const zorlduh::Cues cues = zorlduh::registerCues();
    const zorlduh::Assets assets = zorlduh::loadAssets(renderer);
    const zorlduh::Config config = zorlduh::gameConfig(assets, zorlduh::kView, zorlduh::kAreaDepths,
                                                       zorlduh::kDialogBox, zorlduh::kMenuBoxes, cues);
    zorlduh::GameState state = zorlduh::newGame(config);
    state.screen = zorlduh::Screen::Title;

    loop.simTick([&](const retropp::InputState& in) {
        zorlduh::tick(state, zorlduh::readInput(in), config);
        zorlduh::playCues(state.events, cues, audio);
    });

    // The actors' sprites with the swish, the sword, and the hero's flicker put in.
    const auto dress = [&](WorldKit::Place place, std::string_view slot, LayerKit::Sprites sprites) {
        return zorlduh::DressActors(state, assets, place, slot, std::move(sprites));
    };

    retropp::FrameDrawState frame;
    loop.renderLoop([&]() {
        if (state.screen == zorlduh::Screen::Title) {
            frame.layers = zorlduh::TitleScreen(state, config, assets, zorlduh::HudZ(config.world),
                                                zorlduh::MenuZ(config.world));
            frame.regions.clear();
            renderer.renderFrame(frame);
            return;
        }
        frame.layers = state.scene.layers(state, dress);
        frame.layers.push_back(LayerKit::SpriteLayer("hud", zorlduh::HudZ(config.world),
                                                     {zorlduh::AreaName(state, assets),
                                                      zorlduh::CoinCount(state, assets),
                                                      zorlduh::HeartMeter(state, assets)}));
        frame.layers.push_back(zorlduh::Dialog(state, assets, zorlduh::DialogZ(config.world)));
        for (retropp::DrawLayer& layer : zorlduh::PauseMenu(state, config, assets, zorlduh::MenuZ(config.world))) {
            frame.layers.push_back(std::move(layer));
        }
        frame.regions = state.scene.fade();
        renderer.renderFrame(frame);
    });

    retropp::WindowedHost{loop, platform}.run();
    return 0;
}
