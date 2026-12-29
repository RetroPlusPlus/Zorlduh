// The WindowKit module's message sounds: what Dialog::advance reports for each tick — the box opening,
// each glyph typed and the silent spaces and line breaks, a page shown whole, a page turned, the close
// begun by the last page or by close() —, the one sound for a tick that does two things, and which of
// open() and close() is reported when both are called between two advances. The font is built over a
// made-up manifest and the ids are made-up numbers, read back from each step.

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string_view>

#include "retropp/atlas_manifest.h"
#include "retropp/audio_library.h"
#include "retropp/geometry.h"
#include "retropp/palette.h"

#include "TextKit/font.h"
#include "WindowKit/animation.h"
#include "WindowKit/dialog.h"

namespace {

using retropp::AudioId;
using WindowKit::Dialog;
using WindowKit::DialogSounds;
using WindowKit::DialogStep;

constexpr AudioId id(std::uint32_t n) { return static_cast<AudioId>(n); }

constexpr AudioId kOpened = id(1);
constexpr AudioId kTyped = id(2);
constexpr AudioId kShown = id(3);
constexpr AudioId kTurned = id(4);
constexpr AudioId kClosing = id(5);

constexpr DialogSounds kSounds{.opened = kOpened, .typed = kTyped, .shown = kShown, .turned = kTurned,
                               .closing = kClosing};

// "AB CD EF GH" in a room six characters wide: one line "AB CD", the next "EF GH".
constexpr std::string_view kPassage = "AB CD EF GH";
constexpr retropp::PixelSize kOneLine{.width = 48, .height = 8};   // two pages of one line
constexpr retropp::PixelSize kTwoLines{.width = 48, .height = 16};  // one page of two lines

// A font of 8-pixel steps over a 128×24 sheet of 8×8 cells, uppercase, digits, and punctuation.
TextKit::Font font() {
    return TextKit::Font{
        .sheet = retropp::AtlasManifest{
            .atlasId = retropp::AtlasId{5},
            .slots = retropp::sliceLayout({.width = 128, .height = 24}, {.width = 8, .height = 8},
                                          retropp::ContentKind::Tileset, retropp::ReadOrder::LeftRightThenDown, 43),
            .kind = retropp::ContentKind::Tileset,
        },
        .glyphs = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'-:",
        .palette = retropp::PaletteId{6},
    };
}

WindowKit::Animation ticks(std::uint32_t count) {
    WindowKit::Animation animation;
    animation.ticks = count;
    return animation;
}

// A dialog with every sound, `ticksPerGlyph` as given, and an instant box unless given an animation.
Dialog withSounds(std::uint32_t perGlyph = 2, WindowKit::Animation animation = {}) {
    Dialog dialog;
    dialog.ticksPerGlyph = perGlyph;
    dialog.animation = animation;
    dialog.sounds = kSounds;
    return dialog;
}

// Advances until the page up is whole.
void typeOut(Dialog& dialog) {
    while (!dialog.pageDone()) {
        dialog.advance(false);
    }
}

bool nothing(const DialogStep& step) {
    return !step.opened && !step.typed && !step.shown && !step.turned && !step.closing && !step.sound;
}

TEST(DialogSounds, OpenedOnTheAdvanceAfterOpenAndNoneFromAnOpenOnAnOpenBox) {
    Dialog dialog = withSounds();
    dialog.open(kPassage, kOneLine, font());
    DialogStep step = dialog.advance(false);
    EXPECT_TRUE(step.opened);
    EXPECT_EQ(step.sound, kOpened);
    EXPECT_FALSE(dialog.advance(false).opened);  // once

    dialog.open(kPassage, kOneLine, font());  // the box is open already
    step = dialog.advance(false);
    EXPECT_FALSE(step.opened);
    EXPECT_NE(step.sound, kOpened);
}

TEST(DialogSounds, TypedForEachGlyphAndNoneForASpaceALineBreakTheOpeningOrAWholePage) {
    Dialog dialog = withSounds(2, ticks(3));
    dialog.open(kPassage, kTwoLines, font());
    ASSERT_EQ(dialog.text(), "AB CD\nEF GH");
    for (int n = 0; n < 3; ++n) {  // the box opening, and its first tick open
        EXPECT_FALSE(dialog.advance(false).typed) << "tick " << n;
    }
    int typed = 0;
    std::string_view silent;
    while (!dialog.pageDone()) {
        const std::size_t before = dialog.shown();
        const DialogStep step = dialog.advance(false);
        if (step.typed) {
            ++typed;
            EXPECT_EQ(step.sound, kTyped);
        } else if (dialog.shown() == before + 1) {
            silent = dialog.text().substr(before, 1);
            EXPECT_TRUE(silent == " " || silent == "\n") << "at " << before;
            EXPECT_EQ(step.sound, std::nullopt);
        }
    }
    EXPECT_EQ(typed, 8);  // ABCDEFGH; the two spaces and the line break type in silence
    for (int n = 0; n < 10; ++n) {
        EXPECT_FALSE(dialog.advance(false).typed) << "tick " << n << " after the page is whole";
    }
}

TEST(DialogSounds, ShownOnAConfirmMidPage) {
    Dialog dialog = withSounds();
    dialog.open(kPassage, kOneLine, font());
    dialog.advance(false);
    dialog.advance(false);  // "A"
    const DialogStep step = dialog.advance(true);
    EXPECT_TRUE(step.shown);
    EXPECT_EQ(step.sound, kShown);
    EXPECT_TRUE(dialog.pageDone());
}

TEST(DialogSounds, TurnedOnAConfirmOnAWholePage) {
    Dialog dialog = withSounds();
    dialog.open(kPassage, kOneLine, font());
    typeOut(dialog);
    const DialogStep step = dialog.advance(true);
    EXPECT_TRUE(step.turned);
    EXPECT_EQ(step.sound, kTurned);
    EXPECT_EQ(dialog.page(), 1u);
}

TEST(DialogSounds, ClosingFromTheLastPagesConfirmAndFromClose) {
    // The last page's confirm, instant and animated.
    for (const std::uint32_t length : {0u, 4u}) {
        Dialog dialog = withSounds(2, ticks(length));
        dialog.open(kPassage, kTwoLines, font());
        typeOut(dialog);
        const DialogStep step = dialog.advance(true);
        EXPECT_TRUE(step.closing) << "length " << length;
        EXPECT_EQ(step.sound, kClosing) << "length " << length;
        EXPECT_EQ(dialog.showing(), length != 0);
        EXPECT_FALSE(dialog.advance(false).closing) << "length " << length;  // once
    }

    // close(), instant: the box is closed at once, and the next advance still reports it.
    Dialog instant = withSounds();
    instant.open(kPassage, kOneLine, font());
    instant.advance(false);
    instant.close();
    EXPECT_FALSE(instant.showing());
    DialogStep step = instant.advance(false);
    EXPECT_TRUE(step.closing);
    EXPECT_EQ(step.sound, kClosing);
    EXPECT_TRUE(nothing(instant.advance(false)));

    // close(), animated.
    Dialog animated = withSounds(2, ticks(4));
    animated.open(kPassage, kOneLine, font());
    for (int n = 0; n < 6; ++n) {
        animated.advance(false);
    }
    animated.close();
    step = animated.advance(false);
    EXPECT_TRUE(step.closing);
    EXPECT_EQ(step.sound, kClosing);
    EXPECT_TRUE(animated.showing());
    EXPECT_FALSE(animated.advance(false).closing);
}

TEST(DialogSounds, ADialogWithNoSoundsReportsNoneAndTheFlagsAsEver) {
    Dialog dialog;
    dialog.open(kPassage, kOneLine, font());
    DialogStep step = dialog.advance(false);
    EXPECT_TRUE(step.opened);
    EXPECT_EQ(step.sound, std::nullopt);
    step = dialog.advance(false);
    EXPECT_TRUE(step.typed);
    EXPECT_EQ(step.sound, std::nullopt);
    step = dialog.advance(true);
    EXPECT_TRUE(step.shown);
    EXPECT_EQ(step.sound, std::nullopt);
    step = dialog.advance(true);
    EXPECT_TRUE(step.turned);
    EXPECT_EQ(step.sound, std::nullopt);
    typeOut(dialog);
    step = dialog.advance(true);
    EXPECT_TRUE(step.closing);
    EXPECT_EQ(step.sound, std::nullopt);
}

TEST(DialogSounds, ATickThatDoesTwoThingsReportsOneSound) {
    // A confirm on a tick that types a glyph.
    Dialog dialog = withSounds(1);
    dialog.open(kPassage, kOneLine, font());
    dialog.advance(false);  // "A"
    DialogStep step = dialog.advance(true);  // "B", then shown whole
    EXPECT_TRUE(step.typed);
    EXPECT_TRUE(step.shown);
    EXPECT_EQ(step.sound, kShown);

    dialog = withSounds(1);
    dialog.sounds.shown.reset();
    dialog.open(kPassage, kOneLine, font());
    dialog.advance(false);
    step = dialog.advance(true);
    EXPECT_TRUE(step.typed);
    EXPECT_TRUE(step.shown);
    EXPECT_EQ(step.sound, kTyped);

    // An instant box typing a glyph a tick: opened and typed on the first advance.
    dialog = withSounds(1);
    dialog.open(kPassage, kOneLine, font());
    step = dialog.advance(false);
    EXPECT_TRUE(step.opened);
    EXPECT_TRUE(step.typed);
    EXPECT_EQ(step.sound, kOpened);
}

TEST(DialogSounds, TheLaterOfOpenAndCloseIsReportedAndAConfirmThatFinishesAMoveSetsNothing) {
    Dialog dialog = withSounds();
    dialog.open(kPassage, kOneLine, font());
    dialog.close();
    DialogStep step = dialog.advance(false);
    EXPECT_FALSE(step.opened);
    EXPECT_TRUE(step.closing);
    EXPECT_EQ(step.sound, kClosing);

    dialog.open(kPassage, kOneLine, font());
    dialog.advance(false);
    dialog.close();
    dialog.open(kPassage, kOneLine, font());
    step = dialog.advance(false);
    EXPECT_TRUE(step.opened);
    EXPECT_FALSE(step.closing);
    EXPECT_EQ(step.sound, kOpened);

    // A confirm that finishes an opening, then one that finishes a closing.
    Dialog slow = withSounds(2, ticks(4));
    slow.open(kPassage, kOneLine, font());
    EXPECT_TRUE(slow.advance(false).opened);
    EXPECT_TRUE(nothing(slow.advance(true)));
    EXPECT_EQ(slow.animation.phase(), WindowKit::Phase::Open);
    slow.close();
    EXPECT_TRUE(slow.advance(false).closing);
    EXPECT_TRUE(nothing(slow.advance(true)));
    EXPECT_FALSE(slow.showing());
}

}  // namespace
