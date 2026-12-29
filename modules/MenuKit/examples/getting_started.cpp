// A complete program built on the MenuKit module: a line across the top saying what the last tick
// reported, a line beneath it naming the last sound played, and a menu that cancel does not close —
// PLAY, which closes the menu; LOAD, which cannot be chosen; COLORS, opening six colors three across;
// NUMBERS, opening ONE to TWELVE four at a time in pages; and LETTERS, opening ALPHA to HOTEL three at a
// time, scrolling and stopping at either end. Each window opens and closes over 200 ms, and a direction
// held moves the cursor again after 400 ms, then every 100 ms. With the menu closed, confirm opens it
// again.
//
// Every menu sounds the first menu's tones: one for each direction, one for a direction that leaves the
// cursor where it was, and one each for a choice, a refusal, a menu opening, a cancel, and the last
// window closing. LOAD has its own tone for the cursor arriving on it, and PLAY its own for being chosen.
//
// The arrow keys, WASD or a pad's directions move the cursor; Z, Space, Return or a pad's A button
// confirms; X, Backspace or a pad's B button cancels. The border is assets/border.png, a sheet of nine box
// pieces and an arrow; the font is assets/font.png; their colors are the palette images in
// assets/palettes/; the tones are the WAV files in assets/sfx/. docs/getting-started.md walks through it
// part by part.

#include <chrono>
#include <cstdint>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "retropp/asset_policy.h"
#include "retropp/audio_library.h"
#include "retropp/audio_system.h"
#include "retropp/clock.h"
#include "retropp/draw_state.h"
#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/input.h"
#include "retropp/input_actions.h"
#include "retropp/palette.h"
#include "retropp/renderer.h"
#include "retropp/run_loop.h"
#include "retropp/sdl_platform.h"
#include "retropp/timing.h"
#include "retropp/windowed_host.h"

#include "LayerKit/sprite_layer.h"
#include "MenuKit/input.h"
#include "MenuKit/menu.h"
#include "MenuKit/menu_config.h"
#include "MenuKit/menu_windows.h"
#include "TextKit/font.h"
#include "TextKit/text.h"
#include "WindowKit/animation.h"
#include "WindowKit/border.h"

namespace {

enum class Action : std::uint8_t { Up, Down, Left, Right, Confirm, Cancel };

// The characters of assets/font.png, one per cell, in the sheet's read order. The sheet's last row is
// padded with blank cells, which are not loaded.
constexpr std::string_view kGlyphs = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'-:";

// The bytes of a file under this example's assets/ directory.
std::vector<std::uint8_t> readAsset(const std::string& name) {
    std::ifstream in(std::string(MENUKIT_EXAMPLE_ASSETS) + "/" + name, std::ios::binary);
    if (!in) {
        throw std::runtime_error("cannot open assets/" + name);
    }
    return {std::istreambuf_iterator<char>(in), {}};
}

// A palette image from this example's assets/ directory, uploaded.
retropp::PaletteId loadPalette(retropp::Renderer& renderer, const std::string& name) {
    const std::vector<retropp::Rgba16> colors =
        retropp::slicePaletteImage(retropp::loadPngFromMemory(readAsset(name)));
    return renderer.uploadPalette(std::span<const retropp::Rgba16>(colors));
}

// A registered sound, with the name the program shows when it plays.
struct Tone {
    retropp::AudioId id;
    std::string_view name;
};

// The name of the tone `id` is, from `tones`.
std::string_view nameOf(std::span<const Tone> tones, retropp::AudioId id) {
    for (const Tone& tone : tones) {
        if (tone.id == id) {
            return tone.name;
        }
    }
    return {};
}

}  // namespace

int main() {
    retropp::EngineConfig::setActive(retropp::EngineConfig{
        .identity = {.organization = "Retro++", .application = "MenuKit Getting Started"},
        .window = {.title = "MenuKit — getting started"},
        .timing = retropp::TimingProfile{.tickPeriodNs = retropp::TickPeriodNs::Hz60},
        .enhancements = {.windowScale = 4},
        .assetRoot = MENUKIT_EXAMPLE_ASSETS,  // where the tones' paths are read from
    });

    retropp::SteadyClock clock;
    retropp::SdlPlatform platform;
    retropp::AudioSystem audio{retropp::AudioKind::Pcm};  // after the platform, which starts SDL's audio
    retropp::Renderer renderer{platform.device(), platform.sdlWindow()};
    retropp::RunLoop loop{clock};
    retropp::ActionMap actions{
        {Action::Confirm, {SDL_SCANCODE_Z, SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN, retropp::PadButton::FaceLabelA}},
        {Action::Cancel, {SDL_SCANCODE_X, SDL_SCANCODE_BACKSPACE, retropp::PadButton::FaceLabelB}},
    };
    actions.add(retropp::presets::directional(Action::Up, Action::Down, Action::Left, Action::Right));
    platform.actions(actions);

    // The border sheet: its cells are its pieces in the order of WindowKit::Piece, then the arrow — the
    // cursor and the arrows that say more rows lie above or below. Index 0 is transparent.
    const WindowKit::Border border{
        .sheet = renderer.loadAtlasFromMemory(readAsset("border.png"), retropp::AssetDimensions{.width = 8, .height = 8},
                                              retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                              /*count=*/static_cast<int>(WindowKit::kArrowSlot + 1),
                                              retropp::TransparentIndices::of({0})),
        .palette = loadPalette(renderer, "palettes/window.png"),
    };
    // One glyph sheet, three palettes: a label, the label under the cursor, and one that cannot be chosen.
    const TextKit::Font font{
        .sheet = renderer.loadAtlasFromMemory(readAsset("font.png"), retropp::AssetDimensions{.width = 8, .height = 8},
                                              retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                              /*count=*/static_cast<int>(kGlyphs.size()),
                                              retropp::TransparentIndices::of({0})),
        .glyphs = kGlyphs,
        .palette = loadPalette(renderer, "palettes/text.png"),
    };
    TextKit::Font selected = font;
    selected.palette = loadPalette(renderer, "palettes/text_selected.png");
    TextKit::Font dim = font;
    dim.palette = loadPalette(renderer, "palettes/text_dim.png");
    const MenuKit::Look look{.border = border, .font = font, .selected = selected, .disabled = dim};

    // Every label that can be chosen, in the order the items were made: an item's value is its place
    // here, so the status line can name what was chosen.
    std::vector<std::string> labels;

    // A menu in `box` holding one item per name, opening and closing over 200 ms and repeating a held
    // direction after 400 ms, then every 100 ms. Built after setActive, so 200 ms resolves at the
    // program's 60 Hz: 12 ticks.
    const auto menu = [&](retropp::IntRect box, std::initializer_list<std::string_view> names) {
        MenuKit::MenuConfig config{
            .box = box,
            .repeat = {.delay = std::chrono::milliseconds{400}, .every = std::chrono::milliseconds{100}},
        };
        config.animation.duration = std::chrono::milliseconds{200};
        for (const std::string_view name : names) {
            config.items.push_back(MenuKit::Item{.label = std::string(name), .value = labels.size()});
            labels.emplace_back(name);
        }
        return config;
    };

    // The menus, declared once.
    MenuKit::MenuConfig colors = menu({.x = 0, .y = 64, .width = 160, .height = 32},
                                      {"RED", "GREEN", "BLUE", "GOLD", "PINK", "GRAY"});
    colors.columns = 3;
    MenuKit::MenuConfig numbers = menu({.x = 40, .y = 48, .width = 80, .height = 48},
                                       {"ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE",
                                        "TEN", "ELEVEN", "TWELVE"});
    numbers.rows = 4;
    MenuKit::MenuConfig letters = menu({.x = 56, .y = 56, .width = 88, .height = 40},
                                       {"ALPHA", "BRAVO", "CHARLIE", "DELTA", "ECHO", "FOXTROT", "GOLF", "HOTEL"});
    letters.rows = 3;
    letters.overflow = MenuKit::Overflow::Scroll;
    letters.wraps = false;

    MenuKit::MenuConfig root = menu({.x = 8, .y = 24, .width = 80, .height = 56}, {"PLAY", "LOAD"});
    root.closesOnCancel = false;
    root.items[1].enabled = false;
    root.items.push_back(MenuKit::Item{.label = "COLORS", .opens = std::move(colors)});
    root.items.push_back(MenuKit::Item{.label = "NUMBERS", .opens = std::move(numbers)});
    root.items.push_back(MenuKit::Item{.label = "LETTERS", .opens = std::move(letters)});

    // The tones, one registration to a statement, read from assets/sfx/ when each first plays.
    retropp::AudioLibrary& library = retropp::AudioLibrary::instance();
    const Tone up{library.registerAudio("sfx/up.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "UP"};
    const Tone down{library.registerAudio("sfx/down.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "DOWN"};
    const Tone left{library.registerAudio("sfx/left.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "LEFT"};
    const Tone right{library.registerAudio("sfx/right.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "RIGHT"};
    const Tone stopped{library.registerAudio("sfx/stopped.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "STOPPED"};
    const Tone chosen{library.registerAudio("sfx/chosen.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "CHOSEN"};
    const Tone refused{library.registerAudio("sfx/refused.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "REFUSED"};
    const Tone opened{library.registerAudio("sfx/opened.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "OPENED"};
    const Tone cancelled{library.registerAudio("sfx/cancelled.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "CANCELLED"};
    const Tone closed{library.registerAudio("sfx/closed.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "CLOSED"};
    const Tone loadLanded{library.registerAudio("sfx/load-landed.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "LOAD-LANDED"};
    const Tone playChosen{library.registerAudio("sfx/play-chosen.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "PLAY-CHOSEN"};
    const std::vector<Tone> tones{up, down, left, right, stopped, chosen, refused, opened, cancelled, closed,
                                  loadLanded, playChosen};

    // The first menu's sounds are every menu's; LOAD and PLAY each have one of their own.
    root.sounds = {.up = up.id, .down = down.id, .left = left.id, .right = right.id, .stopped = stopped.id,
                   .chosen = chosen.id, .refused = refused.id, .opened = opened.id, .cancelled = cancelled.id,
                   .closed = closed.id};
    root.items[0].sounds.chosen = playChosen.id;
    root.items[1].sounds.landed = loadLanded.id;

    // The program's state: the open menus, what the last tick reported, and the last sound played.
    MenuKit::Menu open;
    open.open(root);
    std::string status;
    std::string_view sound;
    loop.simTick([&](const retropp::InputState& input) {
        const MenuKit::MenuInput menuInput = MenuKit::readMenuInput(
            input, {.up = Action::Up, .down = Action::Down, .left = Action::Left, .right = Action::Right,
                    .confirm = Action::Confirm, .cancel = Action::Cancel});
        if (!open.showing()) {
            if (menuInput.confirm) {
                open.open(root);
            }
            return;
        }
        const MenuKit::Step step = open.advance(root, menuInput);
        if (step.sound) {
            audio.play(*step.sound);
            sound = nameOf(tones, *step.sound);
        }
        if (step.chosen) {
            status = "CHOSE " + labels[step.chosen->id];
        } else if (step.refused) {
            status = "REFUSED";
        } else if (step.cancelled) {
            status = "CANCELLED";
        } else if (step.stopped) {
            status = "STOPPED";
        } else if (step.opened) {
            status = "OPENED";
        } else if (step.closed) {
            status = "CLOSED";
        }
        if (step.chosen && step.chosen == root.items[0].value) {
            open.close();  // PLAY
        }
    });

    retropp::FrameDrawState frame;
    loop.renderLoop([&] {
        frame.layers = {LayerKit::SpriteLayer("status", 0,
                                              {TextKit::Text("status", status, {.x = 8, .y = 8}, font),
                                               TextKit::Text("sound", sound, {.x = 8, .y = 16}, font)})};
        for (retropp::DrawLayer& layer : MenuKit::MenuWindows("menu", 1, root, open, look)) {
            frame.layers.push_back(std::move(layer));
        }
        renderer.renderFrame(frame);
    });

    retropp::WindowedHost{loop, platform}.run();
    return 0;
}
