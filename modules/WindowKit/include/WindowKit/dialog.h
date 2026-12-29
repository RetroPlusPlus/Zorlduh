// Dialog — a message being read: its box opening and closing, its pages, the page up, and how much of it
// is typed out.
//
//     WindowKit::Dialog dialog;                                                  // in the game's state
//     dialog.animation.duration = std::chrono::milliseconds{150};               // how the box opens and closes
//     dialog.open(passage, {.width = room.width, .height = room.height}, font);  // when a message starts
//     dialog.advance(confirmPressed);                                            // once per tick
//
// `room` is inside(box, border) for the box the message is drawn in (dialog_box.h), so what the dialog
// pages and what the box draws agree. A Dialog is a value a game's simulation holds; it names no draw
// type and returns none.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "retropp/audio_library.h"
#include "retropp/geometry.h"

#include "TextKit/font.h"
#include "TextKit/reveal.h"
#include "TextKit/text.h"

#include "WindowKit/animation.h"

namespace WindowKit {

// The sounds a message asks for, one for each thing a tick can do; each optional.
struct DialogSounds {
    std::optional<retropp::AudioId> opened;   // the box began opening; reported on the advance after open()
    std::optional<retropp::AudioId> typed;    // a glyph was typed
    std::optional<retropp::AudioId> shown;    // confirm showed the page whole
    std::optional<retropp::AudioId> turned;   // confirm turned to the next page
    std::optional<retropp::AudioId> closing;  // the close began: the last page's confirm, or close()
};

// What one tick did. Each field is set on the tick it happens; `sound` is the one of the dialog's
// sounds for it.
struct DialogStep {
    bool opened = false, typed = false, shown = false, turned = false, closing = false;
    std::optional<retropp::AudioId> sound;
};

// A message being read: its box opening and closing, its text cut into pages that fit a text area,
// which page is up, and how much of it is typed out. The game advances it once per tick, and the dialog
// advances its own animation.
struct Dialog {
    std::uint32_t ticksPerGlyph = 2;     // as TextKit::Reveal's
    std::uint32_t arrowBlinkTicks = 16;  // the arrow shows this long, then hides this long; 0 keeps it on
    Animation animation;                 // how the box opens and closes; instant unless given a length
    DialogSounds sounds;                 // the sounds its advance reports; empty unless given

    // Starts `text`: wrapped to as many characters as `area` is wide in `font` and cut into pages of as
    // many lines as it is tall (at least one of each; an advance of 0 on an axis counts as 1 pixel),
    // the box opening and the first page typing once it is open. Opening while a message is showing
    // replaces its pages, and the box carries on from where it is: an open box stays open, a closing one
    // opens back out. When the box was closed or closing, the next advance reports `opened`. An empty
    // `text` opens nothing and leaves the dialog as it was.
    void open(std::string_view text, retropp::PixelSize area, const TextKit::Font& font) {
        if (text.empty()) {
            return;
        }
        const int stepX = std::max(1, font.advance.x);
        const int stepY = std::max(1, font.advance.y);
        const int columns = std::max(1, area.width / stepX);
        const std::size_t lines = static_cast<std::size_t>(std::max(1, area.height / stepY));

        const std::string wrapped = TextKit::wrap(text, columns);
        std::vector<std::string> all;
        std::size_t start = 0;
        while (true) {
            const std::size_t end = wrapped.find('\n', start);
            all.push_back(wrapped.substr(start, end == std::string::npos ? std::string::npos : end - start));
            if (end == std::string::npos) {
                break;
            }
            start = end + 1;
        }

        pages_.clear();
        for (std::size_t first = 0; first < all.size(); first += lines) {
            std::string page;
            for (std::size_t n = first; n < std::min(first + lines, all.size()); ++n) {
                if (n != first) {
                    page += '\n';
                }
                page += all[n];
            }
            pages_.push_back(std::move(page));
        }
        startPage(0);
        const bool begins = animation.phase() == Phase::Closed || animation.phase() == Phase::Closing;
        animation.open();
        if (begins) {
            openCalled_ = true;
            closeCalled_ = false;
        }
    }

    // Ends the message: the box closes, and nothing is showing once it has. With an instant animation
    // nothing is showing at once. When a message was showing in a box open or opening, the next advance
    // reports `closing`.
    void close() noexcept {
        const bool begins =
            showing() && (animation.phase() == Phase::Open || animation.phase() == Phase::Opening);
        closeBox();
        if (begins) {
            closeCalled_ = true;
            openCalled_ = false;
        }
    }

    // One tick, and confirm finishes whatever is in progress. The box's animation moves on. While the
    // box opens, `confirm` opens it at once; nothing types until it is open. While it is open the page
    // types on, and with `confirm` a page still typing is shown whole, a whole page gives way to the
    // next, typed from its start, and the last page starts the close. While the box closes, `confirm`
    // closes it at once; nothing is showing from the tick it is closed. The tick an opening ends on, the
    // page types its first tick.
    //
    // Returns what the tick did, with the one sound for it: the first that `sounds` names of what
    // confirm did (`shown`, `turned`, or `closing`), what open() or close() began since the last advance
    // (`opened` or `closing`), and `typed`. A confirm that finishes an opening or a closing leaves
    // every field false. While the box is closed, the step holds only a call's `opened` or `closing`.
    DialogStep advance(bool confirm) {
        DialogStep step;
        const bool opened = openCalled_;
        const bool closing = closeCalled_;
        openCalled_ = false;
        closeCalled_ = false;
        step.opened = opened;
        step.closing = closing;
        if (showing()) {
            advanceShowing(confirm, step);
        }
        step.sound = soundOf(step, opened, closing);
        return step;
    }

    // Whether a message is showing: from the opening's first tick to the closing's last.
    [[nodiscard]] bool showing() const noexcept { return !pages_.empty(); }
    [[nodiscard]] std::size_t page() const noexcept { return page_; }  // the page up, from 0
    [[nodiscard]] std::size_t pageCount() const noexcept { return pages_.size(); }

    // The page up, its lines joined by '\n'; empty when nothing is showing.
    [[nodiscard]] std::string_view text() const noexcept {
        return showing() ? std::string_view{pages_[page_]} : std::string_view{};
    }

    // How much of the page is typed out, as TextKit::Reveal::shown: std::string_view::npos once the page
    // has been shown whole by a confirm.
    [[nodiscard]] std::size_t shown() const noexcept { return reveal_.shown(); }

    [[nodiscard]] bool pageDone() const noexcept { return showing() && reveal_.done(pages_[page_].size()); }
    [[nodiscard]] bool lastPage() const noexcept { return showing() && page_ + 1 == pages_.size(); }

    // Whether the arrow shows: the page is done, another follows, and the blink is in its on phase —
    // on from the tick the page is done for arrowBlinkTicks ticks, then off as long, and so on.
    [[nodiscard]] bool arrowOn() const noexcept {
        if (!pageDone() || lastPage()) {
            return false;
        }
        return arrowBlinkTicks == 0 || (doneTicks_ / arrowBlinkTicks) % 2 == 0;
    }

private:
    // advance's tick for a message showing: the animation, the typing, and what confirm does, into `step`.
    void advanceShowing(bool confirm, DialogStep& step) {
        animation.advance();
        if (animation.phase() == Phase::Opening) {
            if (confirm) {
                animation.skip();
            }
            return;
        }
        if (animation.phase() != Phase::Open) {
            if (confirm) {
                animation.skip();
            }
            if (animation.phase() == Phase::Closed) {
                clear();
            }
            return;
        }
        const bool wasDone = pageDone();
        const std::string_view page = pages_[page_];
        const std::size_t before = std::min(reveal_.shown(), page.size());
        reveal_.advance();
        const std::size_t after = std::min(reveal_.shown(), page.size());
        step.typed = after == before + 1 && page[before] != ' ' && page[before] != '\n';
        if (wasDone) {
            ++doneTicks_;
        }
        if (!confirm) {
            return;
        }
        if (!pageDone()) {
            reveal_.skip();
            step.shown = true;
        } else if (lastPage()) {
            closeBox();
            step.closing = true;
        } else {
            startPage(page_ + 1);
            step.turned = true;
        }
    }

    // The one sound for `step`, by the order advance states. `opened` and `closing` say what the calls
    // since the last advance began; a `closing` in `step` beyond the call's is confirm's.
    [[nodiscard]] std::optional<retropp::AudioId> soundOf(const DialogStep& step, bool opened,
                                                          bool closing) const {
        const bool byConfirm = step.closing && !closing;
        for (const auto& [happened, sound] : {
                 std::pair{step.shown, sounds.shown},
                 std::pair{step.turned, sounds.turned},
                 std::pair{byConfirm, sounds.closing},
                 std::pair{opened, sounds.opened},
                 std::pair{closing, sounds.closing},
                 std::pair{step.typed, sounds.typed},
             }) {
            if (happened && sound) {
                return sound;
            }
        }
        return std::nullopt;
    }

    void closeBox() noexcept {
        animation.close();
        if (animation.phase() == Phase::Closed) {
            clear();
        }
    }

    void clear() noexcept {
        pages_.clear();
        startPage(0);
    }

    void startPage(std::size_t page) noexcept {
        page_ = page;
        reveal_ = TextKit::Reveal{};
        reveal_.ticksPerGlyph = ticksPerGlyph;
        doneTicks_ = 0;
    }

    std::vector<std::string> pages_;
    std::size_t page_ = 0;
    TextKit::Reveal reveal_;
    std::uint64_t doneTicks_ = 0;
    bool openCalled_ = false;   // open() began an opening since the last advance
    bool closeCalled_ = false;  // close() began a closing since the last advance
};

}  // namespace WindowKit
