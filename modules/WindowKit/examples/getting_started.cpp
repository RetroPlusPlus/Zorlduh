// A complete program built on the WindowKit module: a window at the top with its own size and the
// message box's style written inside it, which the arrow keys or a pad's directions grow and shrink a
// pixel at a time, and a message box along the bottom that opens over 300 ms and types a three-page
// message out a character at a time. Space, Return or a pad's A button finishes whatever the message is
// doing: opens the box at once, shows the page at once, turns it, closes the box after the last page, or
// closes it at once; pressed again, it opens the message again. S or a pad's B button picks the next
// style the box opens and closes in: grow, clip, squash, fade, slide, pop.
//
// The message sounds as its box opens, as each glyph types, as a page is shown whole, as a page turns,
// and as the box begins to close; the window's third line names the last sound played.
//
// The border is assets/border.png, a sheet of nine box pieces and an arrow; the font is
// assets/font.png; their colors are the palette images in assets/palettes/; the tones are the WAV files
// in assets/sfx/. docs/getting-started.md walks through it part by part.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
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

#include "TextKit/font.h"
#include "TextKit/text.h"
#include "WindowKit/animate.h"
#include "WindowKit/border.h"
#include "WindowKit/dialog.h"
#include "WindowKit/dialog_box.h"
#include "WindowKit/window.h"

namespace {

enum class Action : std::uint8_t { Wider, Narrower, Taller, Shorter, Next, Style };

// The characters of assets/font.png, one per cell, in the sheet's read order. The sheet's last row is
// padded with blank cells, which are not loaded.
constexpr std::string_view kGlyphs = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'-:";

// Three pages in the message box's room: 18 characters by 4 lines.
constexpr std::string_view kMessage =
    "A message box wraps its text to the room inside its border and pages it. "
    "Each page types out, and an arrow blinks while more follows. "
    "Press again to turn the page, or to close it after the last.";

// Where the two windows sit on the screen, and how tall the screen is.
constexpr retropp::IntRect kMessageBox{.x = 0, .y = 96, .width = 160, .height = 48};
constexpr retropp::Vec2i kResizableAt{.x = 8, .y = 8};
constexpr int kScreenHeight = 144;

// The styles S cycles through, with the name each is written as.
struct NamedStyle {
    std::string_view name;
    WindowKit::Style style;
};
const std::array<NamedStyle, 6> kStyles{{
    {"GROW", WindowKit::Style::grow()},
    {"CLIP", WindowKit::Style::clip()},
    {"SQUASH", WindowKit::Style::squash()},
    {"FADE", WindowKit::Style::fade()},
    {"SLIDE", WindowKit::Style::slide({.x = kMessageBox.x, .y = kScreenHeight})},  // up from below the screen
    {"POP", WindowKit::Style::pop()},
}};

// The bytes of a file under this example's assets/ directory.
std::vector<std::uint8_t> readAsset(const std::string& name) {
    std::ifstream in(std::string(WINDOWKIT_EXAMPLE_ASSETS) + "/" + name, std::ios::binary);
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
        .identity = {.organization = "Retro++", .application = "WindowKit Getting Started"},
        .window = {.title = "WindowKit — getting started"},
        .timing = retropp::TimingProfile{.tickPeriodNs = retropp::TickPeriodNs::Hz60},
        .enhancements = {.windowScale = 4},
        .assetRoot = WINDOWKIT_EXAMPLE_ASSETS,  // where the tones' paths are read from
    });

    retropp::SteadyClock clock;
    retropp::SdlPlatform platform;
    retropp::AudioSystem audio{retropp::AudioKind::Pcm};  // after the platform, which starts SDL's audio
    retropp::Renderer renderer{platform.device(), platform.sdlWindow()};
    retropp::RunLoop loop{clock};
    platform.actions(retropp::ActionMap{
        {Action::Wider, {SDL_SCANCODE_RIGHT, retropp::PadButton::DpadRight}},
        {Action::Narrower, {SDL_SCANCODE_LEFT, retropp::PadButton::DpadLeft}},
        {Action::Taller, {SDL_SCANCODE_DOWN, retropp::PadButton::DpadDown}},
        {Action::Shorter, {SDL_SCANCODE_UP, retropp::PadButton::DpadUp}},
        {Action::Next, {SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN, retropp::PadButton::FaceLabelA}},
        {Action::Style, {SDL_SCANCODE_S, retropp::PadButton::FaceLabelB}},
    });

    // The border sheet: its cells are its pieces in the order of WindowKit::Piece, then the arrow.
    // Index 0 is transparent, so what is under a rounded corner shows.
    const WindowKit::Border border{
        .sheet = renderer.loadAtlasFromMemory(readAsset("border.png"), retropp::AssetDimensions{.width = 8, .height = 8},
                                              retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                              /*count=*/static_cast<int>(WindowKit::kArrowSlot + 1),
                                              retropp::TransparentIndices::of({0})),
        .palette = loadPalette(renderer, "palettes/window.png"),
    };
    const TextKit::Font font{
        .sheet = renderer.loadAtlasFromMemory(readAsset("font.png"), retropp::AssetDimensions{.width = 8, .height = 8},
                                              retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown,
                                              /*count=*/static_cast<int>(kGlyphs.size()),
                                              retropp::TransparentIndices::of({0})),
        .glyphs = kGlyphs,
        .palette = loadPalette(renderer, "palettes/text.png"),
    };

    // The room the message has: the message box with the border's thickness taken off each side.
    const retropp::IntRect messageRoom = WindowKit::inside(kMessageBox, border);

    // The tones, one registration to a statement, read from assets/sfx/ when each first plays.
    retropp::AudioLibrary& library = retropp::AudioLibrary::instance();
    const Tone opened{library.registerAudio("sfx/opened.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "OPENED"};
    const Tone typed{library.registerAudio("sfx/typed.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "TYPED"};
    const Tone shown{library.registerAudio("sfx/shown.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "SHOWN"};
    const Tone turned{library.registerAudio("sfx/turned.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "TURNED"};
    const Tone closing{library.registerAudio("sfx/closing.wav", retropp::AudioType::Sfx, retropp::AssetPolicy::LoadFromPath), "CLOSING"};
    const std::vector<Tone> tones{opened, typed, shown, turned, closing};

    // The program's state: the resizable window's size, the message being read, the style its box is
    // drawn in, and the last sound played. The dialog is made after setActive, so its animation
    // resolves 300 ms at the program's 60 Hz: 18 ticks.
    retropp::PixelSize size{.width = 93, .height = 41};
    WindowKit::Dialog dialog;
    dialog.animation.duration = std::chrono::milliseconds{300};
    dialog.sounds = {.opened = opened.id, .typed = typed.id, .shown = shown.id, .turned = turned.id,
                     .closing = closing.id};
    dialog.open(kMessage, {.width = messageRoom.width, .height = messageRoom.height}, font);
    std::size_t style = 0;
    std::string_view sound;
    loop.simTick([&](const retropp::InputState& input) {
        if (input.justPressed(Action::Style)) {
            style = (style + 1) % kStyles.size();
        }
        if (input.justPressed(Action::Wider)) {
            size.width = std::min(size.width + 1, 160 - 2 * kResizableAt.x);
        }
        if (input.justPressed(Action::Narrower)) {
            size.width = std::max(size.width - 1, 0);
        }
        if (input.justPressed(Action::Taller)) {
            size.height = std::min(size.height + 1, kMessageBox.y - 2 * kResizableAt.y);
        }
        if (input.justPressed(Action::Shorter)) {
            size.height = std::max(size.height - 1, 0);
        }
        const bool next = input.justPressed(Action::Next);
        if (!dialog.showing()) {
            if (next) {
                dialog.open(kMessage, {.width = messageRoom.width, .height = messageRoom.height}, font);
            }
            return;
        }
        const WindowKit::DialogStep step = dialog.advance(next);
        if (step.sound) {
            audio.play(*step.sound);
            sound = nameOf(tones, *step.sound);
        }
    });

    retropp::FrameDrawState frame;
    loop.renderLoop([&] {
        const retropp::IntRect box{.x = kResizableAt.x, .y = kResizableAt.y, .width = size.width, .height = size.height};
        const retropp::IntRect room = WindowKit::inside(box, border);
        const std::string label = std::to_string(size.width) + " X " + std::to_string(size.height) + "\n" +
                                  std::string(kStyles[style].name) + "\n" + std::string(sound);
        frame.layers = {
            WindowKit::Window("resizable", 0, box, border,
                              {TextKit::Text("resizable:label", label, {.x = room.x, .y = room.y}, font)}),
            WindowKit::DialogBox("message", 1, kMessageBox, border, font, dialog, kStyles[style].style),
        };
        renderer.renderFrame(frame);
    });

    retropp::WindowedHost{loop, platform}.run();
    return 0;
}
