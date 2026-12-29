// The simulation: the game's whole state, what it is configured by, and the tick that advances it. The
// tick changes the state; everything on screen only reads it.
//
//     const zorlduh::Config config = zorlduh::gameConfig(assets, kView, kAreaDepths, kDialogBox, kMenuBoxes, cues);
//     zorlduh::GameState state = zorlduh::newGame(config);
//     state.screen = zorlduh::Screen::Title;
//     zorlduh::tick(state, zorlduh::readInput(in), config);   // once per tick
//     zorlduh::playCues(state.events, cues, audio);           // the tick's sounds (audio/cues.h)
//
// The world runs as a WorldKit::Scene: the hero, every readable thing, the guarded gate's cast in the
// field, and the lake's two enemies are actors in it, and every message is shown through a script's say.
// The hero and the enemies fight through the scene's CombatKit fighters (combat.h); the hero's hearts are
// shown in the HUD strip, and each enemy that dies leaves a heart the hero takes by walking onto it, which
// gives back one whole heart, up to kFullHearts. The scripts read and set the game's values through the
// state members bound to them (scripting.h). The scene's actors, fighters, and camera are reached through
// `state.scene`. What the tick says happened is its events (events.h), the sounds of the menus and the
// message box among them.
#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

#include "retropp/geometry.h"

#include "ActorKit/actor.h"
#include "ActorKit/config.h"
#include "CameraKit/camera.h"
#include "MenuKit/menu.h"
#include "MenuKit/menu_config.h"
#include "TextKit/font.h"
#include "TextKit/reveal.h"
#include "TopDownMovement/walker.h"
#include "WindowKit/animation.h"
#include "WindowKit/border.h"
#include "WindowKit/dialog.h"
#include "WorldKit/area.h"
#include "WorldKit/scene.h"

#include "assets/assets.h"
#include "audio/cues.h"
#include "game/areas.h"
#include "game/combat.h"
#include "game/controls.h"
#include "game/events.h"
#include "game/menus.h"
#include "game/player.h"
#include "game/scripting.h"
#include "game/signs.h"

namespace zorlduh {

// What is on screen: the title screen; the world in play, held still under a menu or a message; or the
// world held still for a moment after the hero's last heart is gone.
enum class Screen : std::uint8_t { Title, Playing, GameOver };

// How long a message's box takes to open, and to close.
inline constexpr std::chrono::milliseconds kMessageAnimationTime{300};

// How long a menu's window takes to open, and to close; and how long a direction is held in a menu
// before the cursor moves again, then how long between each move after.
inline constexpr std::chrono::milliseconds kMenuAnimationTime{200};
inline constexpr std::chrono::milliseconds kMenuRepeatDelay{400};
inline constexpr std::chrono::milliseconds kMenuRepeatEvery{100};

// What the game is: the hero's walker config, the world and its actors, what the actors' scripts read
// and ask for, what a message is read in, and the menus. Built once from the loaded assets; a state's
// scene runs the world held here, so the config outlives every state made from it.
struct Config {
    TopDownMovement::WalkerConfig player;
    WorldKit::World world;
    ActorKit::Config actors;                   // Interact, the game's values, and its commands; the scene
                                               // sets the world
    TextKit::Font font;                        // a message's text
    Borders borders;                           // the border of each material, and the menus'
    retropp::IntRect messageBox;               // where a message's box is, on screen
    WindowKit::Animation messageAnimation;     // how a message's box opens and closes; a message starts with a copy
    WindowKit::DialogSounds messageSounds;     // the sounds a message's box reports; a message starts with a copy
    MenuKit::MenuConfig title;                 // the title screen's menu (menus.h)
    MenuKit::MenuConfig pause;                 // the menu Start opens in play (menus.h)
};

// The game's config over `assets`, with the world shown in `view`, its areas' layers and actor slots
// at `depths`, a message read in `messageBox`, and the menus' windows in `menuBoxes`, each opening and
// closing over kMenuAnimationTime. The menus and the message box report the sounds in `cues`; with the
// default Cues they are silent. The hero's walk animations are timed by retropp::EngineConfig::active,
// so the game's engine config is activated first.
[[nodiscard]] Config gameConfig(const Assets& assets, CameraKit::View view, const AreaDepths& depths,
                                retropp::IntRect messageBox, const MenuBoxes& menuBoxes, const Cues& cues = {});

// The border a message from a thing of `material` is drawn in.
[[nodiscard]] const WindowKit::Border& borderOf(const Borders& borders, Material material) noexcept;

// The game's state. A state is made by newGame, and copies whole: a copy runs on by itself.
struct GameState {
    WorldKit::Scene scene;       // the world running: its actors, and the camera — which area, where the
                                 // screen looks, any scroll or fade running
    ActorKit::Id hero = ActorKit::kNoId;  // the hero's id among the scene's actors; the camera follows it
    std::vector<Message> messages;        // the messages scripts asked for, waiting to be shown, in order
    bool hasPass = false;        // HasPass: the hero carries the pass
    int coins = 0;               // Coins: the coins the hero carries, shown in the HUD strip
    bool guardAside = false;     // GuardAside: the guard has stepped aside, and the gate stands open
    bool alarmRaised = false;    // AlarmRaised: the pressure plate's alarm is up
    bool passChestOpen = false;  // PassChestOpen
    bool coinChestOpen = false;  // CoinChestOpen
    int hearts = kFullHearts;    // Hearts: the hero's hearts, in halves
    int gameOverTicks = 0;       // on Screen::GameOver, the ticks left before a new game starts
    TextKit::Reveal nameReveal;  // how much of the current area's name has been typed into the HUD strip
    WindowKit::Dialog dialog;    // the message being read, if any
    Material reading = Material::Wood;  // what the thing being read is made of: the border its message is in
    MessageStyle readingStyle = MessageStyle::Grow;  // how the message being read opens and closes
    std::vector<GameEvent> events;                   // what the tick says happened, in order (events.h)
    Screen screen = Screen::Playing;  // newGame's state is in play; the game's entry point starts at the title
    MenuKit::Menu title;              // the title screen's menu, over Config::title
    MenuKit::Menu pause;              // the pause menu, over Config::pause
    std::uint32_t messageTicksPerGlyph = 2;          // how fast a message types: TEXT's SLOW 4, NORMAL 2, FAST 1
    MessageStyle menuStyle = MessageStyle::Grow;     // how the menus' windows open and close: WINDOWS'
};

// A new game over `config`: the scene of its world, with every actor the world lists spawned and the camera
// in the start area, placed on the hero's collision box at kPlayerStart and following the hero; in play.
[[nodiscard]] GameState newGame(const Config& config);

// A new game in play: the world as newGame makes it, with the hero in the start area, its hearts full,
// every enemy back at its start, the chests and the gate shut, and the coins and every other value of the
// game at its start; the message box closed; the area's name to type from its start; both menus closed; the
// events empty. How fast messages type and how the menus open are kept.
void restart(GameState& state, const Config& config);

// Back to the title screen with a new game, as restart makes it.
void returnToTitle(GameState& state, const Config& config);

// One tick. The tick's events are cleared first.
//
// On the title screen the title menu opens if it is not showing and takes the tick's menu input: START
// closes it, and play begins on the tick it has closed; an option is applied and the menu steps back to
// OPTIONS. Nothing else moves. The sound the menu reports for the tick is a MenuCue.
//
// While the pause menu shows, the world holds still under it: Start closes it, as RESUME does; TITLE
// returns to the title screen; an area chosen from WARP puts the hero there and closes the menu; an
// option is applied and the menu steps back to OPTIONS. The sound the menu reports for the tick is a
// MenuCue, the tick's last event: after a warp's AreaChanged, and after TITLE the one event of the state
// back at the title screen.
//
// While a message is showing, the world holds still: Interact finishes whatever the message is doing
// (opens the box at once, shows the page, turns it, closes it after the last, closes the box at once).
// The sound the message box reports for the tick is a MessageCue.
//
// On the game-over screen the world holds still for kGameOverTicks, and then a new game starts in play, as
// restart makes it. Start and Interact are passed over there.
//
// Otherwise, in this order:
//   1. The scene ticks: the hero walks by the pad, Interact acts on the actor the hero faces and starts
//      its Interact scripts, Attack swings the sword, every awake script steps, the fighters' strikes meet
//      bodies, and the camera follows the hero, carrying it through any opening. Entering an area is an
//      AreaChanged event and starts its name typing out again.
//   2. The fight's events: SwordSwung on the swing's first tick, EnemyHit for each enemy the sword meets,
//      and PlayerHurt for each touch that meets the hero; an enemy's death script adds EnemyDied, and a
//      heart's script PickupTaken as the hero takes it, during the scene's tick.
//   3. With the hero's hearts at 0: PlayerDied, and the game-over screen; the tick ends there.
//   4. With the message box closed, the first message the scripts asked for opens, in the border of its
//      material, its own style, the speed TEXT set, and the config's message sounds; the tick that opens
//      it leaves it as it opened, and the box's opening is a MessageCue on the next tick.
//   5. Start, outside a scroll or a fade and with the message box closed, opens the pause menu; its
//      opening is a MenuCue on the next tick.
// The name's reveal advances every tick but on the title and game-over screens.
void tick(GameState& state, const Input& input, const Config& config);

}  // namespace zorlduh
