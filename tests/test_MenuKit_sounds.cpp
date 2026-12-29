// The MenuKit module's sounds: the sound a menu reports for each thing a tick does — each direction, a
// direction that leaves the cursor in place, a choice, a refusal, an opening, a cancel, and the last
// window closing —, an item's own sounds in place of the menu's, a sub-menu reading an empty field
// from the menus beneath it, one sound for a tick that does two things, and the ticks that sound
// nothing. The ids are made-up numbers, read back from each step.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>

#include "retropp/audio_library.h"

#include "MenuKit/input.h"
#include "MenuKit/menu.h"
#include "MenuKit/menu_config.h"
#include "WindowKit/animation.h"

namespace {

using MenuKit::Directions;
using MenuKit::Item;
using MenuKit::Menu;
using MenuKit::MenuConfig;
using MenuKit::MenuInput;
using MenuKit::MenuSounds;
using MenuKit::Step;
using MenuKit::Value;
using retropp::AudioId;

enum class Choice : std::uint32_t { Play, Red, Green, One, Two };

constexpr AudioId id(std::uint32_t n) { return static_cast<AudioId>(n); }

// One id for each of the menu's ten sounds, 1 to 10.
constexpr AudioId kUp = id(1);
constexpr AudioId kDownId = id(2);
constexpr AudioId kLeftId = id(3);
constexpr AudioId kRightId = id(4);
constexpr AudioId kStopped = id(5);
constexpr AudioId kChosen = id(6);
constexpr AudioId kRefused = id(7);
constexpr AudioId kOpened = id(8);
constexpr AudioId kCancelled = id(9);
constexpr AudioId kClosed = id(10);

MenuSounds allSounds() {
    return MenuSounds{.up = kUp, .down = kDownId, .left = kLeftId, .right = kRightId, .stopped = kStopped,
                      .chosen = kChosen, .refused = kRefused, .opened = kOpened, .cancelled = kCancelled,
                      .closed = kClosed};
}

// A one-column menu of `count` items valued 0 to count − 1, its other fields as `base` has them.
MenuConfig list(std::size_t count, MenuConfig base = {}) {
    for (std::size_t n = 0; n < count; ++n) {
        base.items.push_back(Item{.label = "ITEM", .value = n});
    }
    return base;
}

// PLAY; COLORS, opening RED and GREEN on one row and MORE beneath; MORE opening ONE and TWO, TWO
// disabled. Every window instant.
MenuConfig tree() {
    return MenuConfig{
        .items = {
            {.label = "PLAY", .value = Choice::Play},
            {.label = "COLORS",
             .opens = MenuConfig{
                 .columns = 2,
                 .items = {
                     {.label = "RED", .value = Choice::Red},
                     {.label = "GREEN", .value = Choice::Green},
                     {.label = "MORE",
                      .opens = MenuConfig{
                          .items = {{.label = "ONE", .value = Choice::One},
                                    {.label = "TWO", .value = Choice::Two, .enabled = false}},
                      }},
                 },
             }},
        },
    };
}

WindowKit::Animation ticks(std::uint32_t count) {
    WindowKit::Animation animation;
    animation.ticks = count;
    return animation;
}

MenuInput press(Directions directions) { return MenuInput{.held = directions, .pressed = directions}; }
MenuInput hold(Directions directions) { return MenuInput{.held = directions}; }
constexpr MenuInput kNothing{};
constexpr MenuInput kConfirm{.confirm = true};
constexpr MenuInput kCancel{.cancel = true};
constexpr Directions kUpKey{.up = true};
constexpr Directions kDown{.down = true};
constexpr Directions kLeft{.left = true};
constexpr Directions kRight{.right = true};

// A menu open on `config` with its first advance, which reports the opening, already run.
Menu settled(const MenuConfig& config) {
    Menu menu;
    menu.open(config);
    menu.advance(config, kNothing);
    return menu;
}

// ── The sounds ──────────────────────────────────────────────────────────────────────────────────

TEST(MenuSounds, EachDirectionReportsItsOwnSound) {
    MenuConfig config = list(4, {.columns = 2, .sounds = allSounds()});
    Menu menu = settled(config);
    EXPECT_EQ(menu.advance(config, press(kRight)).sound, kRightId);
    EXPECT_EQ(menu.advance(config, press(kDown)).sound, kDownId);
    EXPECT_EQ(menu.advance(config, press(kLeft)).sound, kLeftId);
    EXPECT_EQ(menu.advance(config, press(kUpKey)).sound, kUp);
}

TEST(MenuSounds, AnItemsLandedSoundReplacesTheDirections) {
    MenuConfig config = list(3, {.sounds = allSounds()});
    config.items[1].sounds.landed = id(20);
    Menu menu = settled(config);
    EXPECT_EQ(menu.advance(config, press(kDown)).sound, id(20));  // onto item 1
    EXPECT_EQ(menu.advance(config, press(kDown)).sound, kDownId);  // onto item 2
    EXPECT_EQ(menu.advance(config, press(kUpKey)).sound, id(20));
    EXPECT_EQ(menu.advance(config, press(kUpKey)).sound, kUp);
}

TEST(MenuSounds, ADirectionAtAnEdgeReportsStoppedAndATickWithNoInputNothing) {
    MenuConfig config = list(3, {.wraps = false, .sounds = allSounds()});
    Menu menu = settled(config);
    const Step step = menu.advance(config, press(kUpKey));
    EXPECT_TRUE(step.stopped);
    EXPECT_FALSE(step.moved);
    EXPECT_EQ(step.sound, kStopped);
    const Step idle = menu.advance(config, kNothing);
    EXPECT_FALSE(idle.stopped);
    EXPECT_EQ(idle.sound, std::nullopt);
}

TEST(MenuSounds, ChosenIsTheMenusUnlessTheItemNamesItsOwn) {
    MenuConfig config = list(2, {.sounds = allSounds()});
    config.items[1].sounds.chosen = id(21);
    Menu menu = settled(config);
    Step step = menu.advance(config, kConfirm);
    EXPECT_EQ(step.chosen, Value{0});
    EXPECT_EQ(step.sound, kChosen);
    menu.advance(config, press(kDown));
    step = menu.advance(config, kConfirm);
    EXPECT_EQ(step.chosen, Value{1});
    EXPECT_EQ(step.sound, id(21));
}

TEST(MenuSounds, RefusedIsTheMenusUnlessTheItemNamesItsOwn) {
    MenuConfig config = list(2, {.sounds = allSounds()});
    config.items[0].enabled = false;
    config.items[1].enabled = false;
    config.items[1].sounds.refused = id(22);
    Menu menu = settled(config);
    Step step = menu.advance(config, kConfirm);
    EXPECT_TRUE(step.refused);
    EXPECT_EQ(step.sound, kRefused);
    menu.advance(config, press(kDown));
    step = menu.advance(config, kConfirm);
    EXPECT_TRUE(step.refused);
    EXPECT_EQ(step.sound, id(22));
}

TEST(MenuSounds, OpenedOnTheAdvanceAfterOpenAndOnAConfirmThatOpensAMenuTheItemsChosenWinning) {
    MenuConfig config = tree();
    config.sounds = allSounds();
    MenuConfig& colors = *config.items[1].opens;
    colors.sounds.opened = id(30);
    Item& more = colors.items[2];
    more.sounds.chosen = id(31);
    more.opens->sounds.opened = id(32);

    Menu menu;
    menu.open(config);
    Step step = menu.advance(config, kNothing);
    EXPECT_FALSE(step.opened);  // the first menu's opening is reported through `sound` alone
    EXPECT_EQ(step.sound, kOpened);
    EXPECT_EQ(menu.advance(config, kNothing).sound, std::nullopt);  // once

    menu.advance(config, press(kDown));  // COLORS
    step = menu.advance(config, kConfirm);
    EXPECT_TRUE(step.opened);
    EXPECT_EQ(step.sound, id(30));  // the opened menu's own

    menu.advance(config, press(kDown));  // MORE
    step = menu.advance(config, kConfirm);
    EXPECT_TRUE(step.opened);
    EXPECT_EQ(step.sound, id(31));  // MORE's chosen, in place of the opened menu's opened
}

TEST(MenuSounds, CancelledIsTheSoundOfTheMenuCancelBeganClosing) {
    MenuConfig config = tree();
    config.sounds = allSounds();
    config.items[1].opens->sounds.cancelled = id(40);
    Menu menu = settled(config);
    menu.advance(config, press(kDown));
    menu.advance(config, kConfirm);  // COLORS
    const Step step = menu.advance(config, kCancel);
    EXPECT_TRUE(step.cancelled);
    EXPECT_FALSE(step.closed);
    EXPECT_EQ(step.sound, id(40));
    EXPECT_EQ(menu.levels().size(), 1u);
}

TEST(MenuSounds, ClosedIsTheFirstMenusOnTheTickTheLastWindowIsGone) {
    MenuConfig config = tree();
    config.sounds = allSounds();
    config.animation = ticks(2);
    config.items[1].opens->sounds.closed = id(50);
    Menu menu;
    menu.open(config);
    menu.advance(config, kNothing);  // opening, 1 of 2
    menu.advance(config, kNothing);  // open
    menu.advance(config, press(kDown));
    menu.advance(config, kConfirm);  // COLORS, instant
    menu.close();
    Step step = menu.advance(config, kNothing);  // the first window closing, 1 of 2
    EXPECT_FALSE(step.closed);
    EXPECT_EQ(step.sound, std::nullopt);
    step = menu.advance(config, kNothing);
    EXPECT_TRUE(step.closed);
    EXPECT_EQ(step.sound, kClosed);  // the first menu's, in place of COLORS' own
    EXPECT_FALSE(menu.showing());
}

TEST(MenuSounds, ASubMenuReadsAnEmptyFieldFromBeneathAndKeepsItsOwn) {
    MenuConfig config = tree();
    config.sounds = allSounds();
    MenuConfig& colors = *config.items[1].opens;
    colors.sounds.down = id(60);
    Menu menu = settled(config);
    menu.advance(config, press(kDown));
    menu.advance(config, kConfirm);                                 // COLORS
    EXPECT_EQ(menu.advance(config, press(kDown)).sound, id(60));     // COLORS' own, RED to MORE
    EXPECT_EQ(menu.advance(config, press(kRight)).sound, kStopped);  // the first menu's, MORE alone on its row
    menu.advance(config, kConfirm);                                 // MORE, its own sounds empty
    EXPECT_EQ(menu.advance(config, press(kDown)).sound, id(60));     // from COLORS, beneath it
    EXPECT_EQ(menu.advance(config, press(kUpKey)).sound, kUp);      // from the first menu
}

TEST(MenuSounds, AConfigWithNoSoundsReportsNoneAndTheStepAsEver) {
    const MenuConfig config = tree();
    Menu menu;
    menu.open(config);
    Step step = menu.advance(config, kNothing);
    EXPECT_EQ(step.sound, std::nullopt);

    step = menu.advance(config, press(kDown));
    EXPECT_TRUE(step.moved);
    EXPECT_EQ(step.sound, std::nullopt);
    step = menu.advance(config, kConfirm);
    EXPECT_TRUE(step.opened);
    EXPECT_EQ(step.sound, std::nullopt);
    step = menu.advance(config, kConfirm);
    EXPECT_EQ(step.chosen, Value{Choice::Red});
    EXPECT_EQ(step.sound, std::nullopt);
    step = menu.advance(config, press(kUpKey));  // RED is in the top row and the grid wraps: to MORE
    EXPECT_TRUE(step.moved);
    EXPECT_EQ(step.sound, std::nullopt);
    step = menu.advance(config, kCancel);
    EXPECT_TRUE(step.cancelled);
    EXPECT_EQ(step.sound, std::nullopt);
    step = menu.advance(config, kCancel);
    EXPECT_TRUE(step.cancelled);
    EXPECT_TRUE(step.closed);
    EXPECT_EQ(step.sound, std::nullopt);
}

TEST(MenuSounds, StoppedIsReportedOnceForEachHold) {
    MenuConfig config = list(3, {.wraps = false, .repeat = {.delayTicks = 2, .everyTicks = 1}, .sounds = allSounds()});
    Menu menu = settled(config);

    // A press at an edge, then the repeats of the same hold.
    EXPECT_TRUE(menu.advance(config, press(kUpKey)).stopped);
    for (int n = 0; n < 5; ++n) {
        const Step step = menu.advance(config, hold(kUpKey));
        EXPECT_FALSE(step.stopped) << "repeat " << n;
        EXPECT_EQ(step.sound, std::nullopt) << "repeat " << n;
    }

    // A hold that repeats into the edge: moves, moves, then stopped once.
    EXPECT_EQ(menu.advance(config, press(kDown)).sound, kDownId);  // to 1
    EXPECT_EQ(menu.advance(config, hold(kDown)).sound, std::nullopt);  // the delay
    Step step = menu.advance(config, hold(kDown));
    EXPECT_TRUE(step.moved);  // to 2
    step = menu.advance(config, hold(kDown));
    EXPECT_TRUE(step.stopped);
    EXPECT_EQ(step.sound, kStopped);
    for (int n = 0; n < 5; ++n) {
        EXPECT_FALSE(menu.advance(config, hold(kDown)).stopped) << "repeat " << n;
    }

    // A second press reports it again.
    step = menu.advance(config, press(kDown));
    EXPECT_TRUE(step.stopped);
    EXPECT_EQ(step.sound, kStopped);

    // Left in a menu of one column.
    step = menu.advance(config, press(kLeft));
    EXPECT_TRUE(step.stopped);
    EXPECT_EQ(step.sound, kStopped);
}

TEST(MenuSounds, ATickThatDoesTwoThingsReportsOneSound) {
    MenuConfig config = list(2, {.sounds = allSounds()});
    Menu menu = settled(config);
    Step step = menu.advance(config, kCancel);  // instant: closing and closed on one tick
    EXPECT_TRUE(step.cancelled);
    EXPECT_TRUE(step.closed);
    EXPECT_EQ(step.sound, kCancelled);

    config.sounds.cancelled.reset();
    menu = settled(config);
    step = menu.advance(config, kCancel);
    EXPECT_TRUE(step.cancelled);
    EXPECT_TRUE(step.closed);
    EXPECT_EQ(step.sound, kClosed);

    menu = Menu{};
    menu.open(config);
    step = menu.advance(config, press(kDown));  // the first advance after open(), a direction pressed
    EXPECT_TRUE(step.moved);
    EXPECT_EQ(step.sound, kDownId);

    menu = Menu{};
    menu.open(config);
    EXPECT_EQ(menu.advance(config, kNothing).sound, kOpened);
}

TEST(MenuSounds, TheSilentTicks) {
    // A cancel on a first menu whose closesOnCancel is false.
    MenuConfig stays = list(2, {.closesOnCancel = false, .sounds = allSounds()});
    Menu menu = settled(stays);
    Step step = menu.advance(stays, kCancel);
    EXPECT_FALSE(step.cancelled);
    EXPECT_EQ(step.sound, std::nullopt);

    // A confirm on an enabled item of a label alone, its own chosen set.
    MenuConfig blank{.sounds = allSounds(), .items = {{.label = "BLANK", .sounds = {.chosen = id(70)}}}};
    menu = settled(blank);
    step = menu.advance(blank, kConfirm);
    EXPECT_FALSE(step.chosen);
    EXPECT_EQ(step.sound, std::nullopt);

    // A confirm that finishes an opening.
    MenuConfig slow = list(2, {.sounds = allSounds()});
    slow.animation = ticks(4);
    menu = Menu{};
    menu.open(slow);
    EXPECT_EQ(menu.advance(slow, kNothing).sound, kOpened);  // opening, 1 of 4
    step = menu.advance(slow, kConfirm);                     // opens it at once
    EXPECT_EQ(menu.levels()[0].animation.phase(), WindowKit::Phase::Open);
    EXPECT_FALSE(step.chosen);
    EXPECT_EQ(step.sound, std::nullopt);

    // The advance after back() takes a sub-menu off.
    MenuConfig config = tree();
    config.sounds = allSounds();
    menu = settled(config);
    menu.advance(config, press(kDown));
    menu.advance(config, kConfirm);  // COLORS
    menu.back();
    step = menu.advance(config, kNothing);
    EXPECT_EQ(menu.levels().size(), 1u);
    EXPECT_FALSE(step.cancelled);
    EXPECT_FALSE(step.closed);
    EXPECT_EQ(step.sound, std::nullopt);
}

}  // namespace
