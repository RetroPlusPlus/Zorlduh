#include "game/sim.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <utility>
#include <vector>

#include "retropp/geometry.h"

#include "WorldKit/solids.h"

#include "game/actors.h"

namespace zorlduh {

namespace {

// Applies the option `value` names: a TEXT speed or a WINDOWS style. False when it names neither.
bool applyOption(GameState& state, MenuKit::Value value) {
    switch (static_cast<MenuItem>(value.id)) {
        case MenuItem::TextSlow:
            state.messageTicksPerGlyph = 4;
            return true;
        case MenuItem::TextNormal:
            state.messageTicksPerGlyph = 2;
            return true;
        case MenuItem::TextFast:
            state.messageTicksPerGlyph = 1;
            return true;
        case MenuItem::StyleGrow:
            state.menuStyle = MessageStyle::Grow;
            return true;
        case MenuItem::StyleClip:
            state.menuStyle = MessageStyle::Clip;
            return true;
        case MenuItem::StyleSquash:
            state.menuStyle = MessageStyle::Squash;
            return true;
        case MenuItem::StyleFade:
            state.menuStyle = MessageStyle::Fade;
            return true;
        case MenuItem::StyleSlide:
            state.menuStyle = MessageStyle::Slide;
            return true;
        case MenuItem::StylePop:
            state.menuStyle = MessageStyle::Pop;
            return true;
        default:
            return false;
    }
}

// The hero's collision box with its top-left at `at`.
retropp::IntRect heroBoxAt(const Config& config, retropp::Vec2i at) noexcept {
    const retropp::IntRect feet = config.player.collision.bounds();
    return {.x = at.x + feet.x, .y = at.y + feet.y, .width = feet.width, .height = feet.height};
}

// Adds the sound a menu reported for the tick to the tick's events, when it reported one.
void cueMenu(GameState& state, const MenuKit::Step& step) {
    if (step.sound) {
        state.events.push_back(MenuCue{.sound = *step.sound});
    }
}

// Puts the hero in `warp`'s area at the open place nearest its middle: over the area's cells in order
// of distance from the middle cell (the sum of the two distances, ties by row then column), the first
// whose pixel position leaves the hero's collision box clear of the area's solids. The camera is placed
// on it, the hero appears there in the next frame, the area's name types from its start, and the entry
// is an AreaChanged event.
void warpTo(GameState& state, const Config& config, const Warp& warp) {
    WorldKit::Camera camera{warp.layout, warp.area};
    const WorldKit::Layout& layout = config.world.layouts[static_cast<std::size_t>(warp.layout)];
    const retropp::IndexGrid& map = *layout.areas[static_cast<std::size_t>(warp.area)].collision;
    const retropp::Vec2i middle{.x = map.width / 2, .y = map.height / 2};

    std::vector<retropp::Vec2i> cells;
    cells.reserve(static_cast<std::size_t>(map.width * map.height));
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            cells.push_back({.x = x, .y = y});
        }
    }
    const auto distance = [&](retropp::Vec2i cell) { return std::abs(cell.x - middle.x) + std::abs(cell.y - middle.y); };
    std::stable_sort(cells.begin(), cells.end(),
                     [&](retropp::Vec2i a, retropp::Vec2i b) { return distance(a) < distance(b); });

    const WorldKit::AreaSolids solids = camera.solids(config.world);
    retropp::Vec2i at{};
    for (const retropp::Vec2i cell : cells) {
        at = {.x = cell.x * layout.cellSize, .y = cell.y * layout.cellSize};
        if (!solids.solidBox(heroBoxAt(config, at))) {
            break;
        }
    }
    ActorKit::Actors& actors = state.scene.actors();
    actors.moveTo(state.hero, {.layout = warp.layout, .area = warp.area}, at);
    camera.place(config.world, actors.box(state.hero));
    state.scene.camera() = camera;
    actors.fresh(state.hero);
    state.events.push_back(AreaChanged{.layout = warp.layout, .area = warp.area});
    state.nameReveal = TextKit::Reveal{};
}

// The title screen's tick: the title menu opens when it is not showing and takes the menu input. The
// menu's sound for the tick is the tick's last event.
void titleTick(GameState& state, const Input& input, const Config& config) {
    if (!state.title.showing()) {
        state.title.open(config.title);
    }
    const MenuKit::Step step = state.title.advance(config.title, input.menu);
    if (step.chosen) {
        if (*step.chosen == MenuKit::Value{MenuItem::Start}) {
            state.title.close();
        } else if (applyOption(state, *step.chosen)) {
            state.title.back();
        }
    }
    if (step.closed) {
        state.screen = Screen::Playing;
    }
    cueMenu(state, step);
}

// The pause menu's tick, the world held still under it. False when the tick ended at the title screen.
// The menu's sound for the tick is the tick's last event; after TITLE it is added to the events of the
// state back at the title screen.
bool pauseTick(GameState& state, const Input& input, const Config& config) {
    if (input.start) {
        state.pause.close();
    }
    const MenuKit::Step step = state.pause.advance(config.pause, input.menu);
    if (step.chosen) {
        const MenuKit::Value chosen = *step.chosen;
        if (chosen == MenuKit::Value{MenuItem::Resume}) {
            state.pause.close();
        } else if (chosen == MenuKit::Value{MenuItem::Title}) {
            returnToTitle(state, config);
            cueMenu(state, step);
            return false;
        } else if (const std::optional<std::size_t> warp = warpOf(chosen)) {
            warpTo(state, config, warps()[*warp]);
            state.pause.close();
        } else if (applyOption(state, chosen)) {
            state.pause.back();
        }
    }
    cueMenu(state, step);
    return true;
}

}  // namespace

Config gameConfig(const Assets& assets, CameraKit::View view, const AreaDepths& depths, retropp::IntRect messageBox,
                  const MenuBoxes& menuBoxes, const Cues& cues) {
    WindowKit::Animation messageAnimation;
    messageAnimation.duration = kMessageAnimationTime;
    WindowKit::Animation menuAnimation;
    menuAnimation.duration = kMenuAnimationTime;
    TopDownMovement::WalkerConfig player = PlayerConfig(assets);
    WorldKit::World world = gameWorld(assets, view, depths, player);
    return Config{
        .player = std::move(player),
        .world = std::move(world),
        .actors = {.interactAction = Action::Interact, .bindings = &gameBindings(), .handlers = &gameHandlers()},
        .font = assets.font,
        .borders = assets.borders,
        .messageBox = messageBox,
        .messageAnimation = messageAnimation,
        .messageSounds = cues.message,
        .title = titleMenu(menuBoxes, menuAnimation, cues.menu, cues.continueItem, cues.startItem),
        .pause = pauseMenu(menuBoxes, menuAnimation, cues.menu, cues.titleItem),
    };
}

const WindowKit::Border& borderOf(const Borders& borders, Material material) noexcept {
    return material == Material::Stone ? borders.stone : borders.wood;
}

GameState newGame(const Config& config) {
    WorldKit::Camera camera{kStartLayout, kStartArea};
    camera.place(config.world, heroBoxAt(config, kPlayerStart));
    GameState state{.scene = WorldKit::Scene{config.world, std::move(camera), config.actors}};
    state.hero = state.scene.actor(kHeroName).id();
    state.scene.follow(state.hero);
    return state;
}

void restart(GameState& state, const Config& config) {
    GameState next = newGame(config);
    next.messageTicksPerGlyph = state.messageTicksPerGlyph;
    next.menuStyle = state.menuStyle;
    state = std::move(next);
}

void returnToTitle(GameState& state, const Config& config) {
    restart(state, config);
    state.screen = Screen::Title;
}

void tick(GameState& state, const Input& input, const Config& config) {
    state.events.clear();

    if (state.screen == Screen::Title) {
        titleTick(state, input, config);
        return;
    }

    if (state.screen == Screen::GameOver) {
        if (--state.gameOverTicks <= 0) {
            restart(state, config);
        }
        return;
    }

    if (state.pause.showing()) {
        if (pauseTick(state, input, config)) {
            state.nameReveal.advance();
        }
        return;
    }

    // A message holds the whole world still: the scene skips its tick.
    if (state.dialog.showing()) {
        const WindowKit::DialogStep step = state.dialog.advance(input.interact);
        if (step.sound) {
            state.events.push_back(MessageCue{.sound = *step.sound});
        }
        state.nameReveal.advance();
        return;
    }

    const WorldKit::Step step = state.scene.tick(input, state);
    if (step.entered) {
        state.events.push_back(AreaChanged{.layout = static_cast<Layout>(step.entered->layout), .area = step.entered->area});
        state.nameReveal = TextKit::Reveal{};
    }

    const CombatKit::Fighters& fighters = state.scene.fighters();
    if (fighters.has(state.hero)) {
        const std::optional<CombatKit::Playing> move = fighters.active(state.hero);
        if (move && move->tick == 0) {
            state.events.push_back(SwordSwung{});
        }
    }
    for (const CombatKit::Contact& contact : fighters.contacts()) {
        if (contact.striker == state.hero) {
            state.events.push_back(EnemyHit{.enemy = contact.struck});
        }
        if (contact.struck == state.hero) {
            state.events.push_back(PlayerHurt{});
        }
    }

    if (state.hearts <= 0) {
        state.events.push_back(PlayerDied{});
        state.screen = Screen::GameOver;
        state.gameOverTicks = kGameOverTicks;
        return;
    }

    // The first message waiting opens. The tick that opens it leaves it as it opened, so the first press
    // it reads comes after it opens, and the box's opening sounds on the next tick.
    if (!state.dialog.showing() && !state.messages.empty()) {
        const Message message = state.messages.front();
        state.messages.erase(state.messages.begin());
        const retropp::IntRect room = WindowKit::inside(config.messageBox, borderOf(config.borders, message.material));
        state.reading = message.material;
        state.readingStyle = message.style;
        state.dialog.animation = config.messageAnimation;
        state.dialog.sounds = config.messageSounds;
        state.dialog.ticksPerGlyph = state.messageTicksPerGlyph;
        state.dialog.open(message.text, {.width = room.width, .height = room.height}, config.font);
    }

    // The tick that opens the pause menu leaves it as it opened, so the first press it reads comes after
    // the one that opened it, and the menu's opening sounds on the next tick.
    if (input.start && !state.scene.camera().transitioning() && !state.dialog.showing()) {
        state.pause.open(config.pause);
    }

    state.nameReveal.advance();
}

}  // namespace zorlduh
