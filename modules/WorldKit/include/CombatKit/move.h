// Moves — strikes, and the moves that carry them on a timeline of ticks.
//
//     using namespace std::chrono_literals;
//
//     const CombatKit::Move slash{
//         .name     = "slash",
//         .startup  = 2,        // ticks before the blade is out
//         .active   = 6,        // ticks the strike is on
//         .recovery = 4,        // ticks before the next move
//         .strikes  = {{.box = CombatKit::Faced::turned({0, 16, 16, 8}, {0, 0, 16, 16}), .hits = {Team::Enemy}}},
//         .holds    = true,
//     };
//
//     CombatKit::Timeline timeline(std::span(&slash, 1), timing);
//     timeline.start(0);                // tick 0 of the slash, in its startup
//     timeline.advance();               // tick 1
//
// A strike is a box that hits bodies of the teams it lists; a move is a strike's startup, active, and
// recovery ticks. Every duration is a count of ticks or a std::chrono time.
#pragma once

#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "retropp/timing.h"

#include "ScriptKit/expression.h"

#include "CombatKit/faced.h"

namespace CombatKit {

// A length of time in ticks: a whole count, `8`, or a time, `300ms`, turned into ticks by the timing of
// the EngineConfig it is resolved with, rounded to the nearest tick, as ScriptKit's `wait` turns one.
// A count below zero is 0.
class Ticks {
public:
    // No ticks.
    constexpr Ticks() noexcept = default;

    // `count` ticks.
    template <std::integral Count>
        requires(!std::same_as<Count, bool>)
    constexpr Ticks(Count count) noexcept
        : count_(count <= Count{0} ? 0
                 : static_cast<std::uint64_t>(count) > static_cast<std::uint64_t>(std::numeric_limits<int>::max())
                     ? std::numeric_limits<int>::max()
                     : static_cast<int>(count)) {}

    // `time`, any std::chrono duration that converts to nanoseconds exactly.
    template <class Rep, class Period>
        requires std::is_convertible_v<std::chrono::duration<Rep, Period>, std::chrono::nanoseconds>
    constexpr Ticks(std::chrono::duration<Rep, Period> time) noexcept : time_(time), timed_(true) {}

    // The number of ticks at `timing`.
    [[nodiscard]] constexpr int resolve(const retropp::TimingProfile& timing) const noexcept {
        if (!timed_) {
            return count_;
        }
        const std::uint64_t ticks = timing.ticksForDuration(time_);
        return ticks > static_cast<std::uint64_t>(std::numeric_limits<int>::max()) ? std::numeric_limits<int>::max()
                                                                                   : static_cast<int>(ticks);
    }

    [[nodiscard]] constexpr bool operator==(const Ticks&) const noexcept = default;

private:
    int count_ = 0;
    std::chrono::nanoseconds time_{};
    bool timed_ = false;
};

// One of the game's teams, written as its own enumerator: `Team::Hero`. A body belongs to one team, and
// a strike hits the bodies of the teams it lists.
struct Team {
    std::uint32_t kind = 0;   // the enumerator's value plus one; 0 for the default, Team{}

    constexpr Team() noexcept = default;

    template <class E>
        requires std::is_enum_v<E>
    constexpr Team(E team) noexcept : kind(static_cast<std::uint32_t>(team) + 1) {}

    [[nodiscard]] constexpr bool operator==(const Team&) const noexcept = default;
};

// The teams a strike hits: {Team::Enemy}, {Team::Hero, Team::Enemy}.
using Teams = std::vector<Team>;

// How far a strike pushes what it hits, away from the striker, and over how many ticks.
struct Knockback {
    int pixels = 0;
    Ticks ticks = 0;
};

// Ticks of a move, from tick `from` to the tick before `to`: {4, 8} is ticks 4, 5, 6, and 7.
struct Window {
    Ticks from = 0;
    Ticks to = 0;
};

// A box that hits bodies. `box` and `hits` say where it is and what it hits; `hitstop`, `knockback`, and
// `stun` are what a hit does, each off at its default; `on` says when it is out. In a move, it is out
// through its `during` ticks of the move, the move's active ticks by default; in a fighter's own
// `strikes`, a hazard, it is out on every tick.
struct Strike {
    // Where it is, for each way its owner faces, relative to the owner's top-left.
    Faced box{};

    // The teams whose bodies it hits. A strike hits bodies of other owners only.
    Teams hits;

    // A number handed to what it hits: the damage of a sword, the points of a target. CombatKit carries
    // it in each contact and writes it to the struck fighter's `payload` value.
    int payload = 0;

    // While it stays on a body, it hits that body again every `again` ticks; 0 hits once.
    Ticks again = 0;

    // Both the striker and the struck stop for this many ticks after a hit.
    Ticks hitstop = 0;

    // The struck is pushed away from the striker.
    Knockback knockback{};

    // The struck stands, its moves waiting, for this many ticks.
    Ticks stun = 0;

    // It is out while this holds: an expression over its owner's values, like ActorKit's `solid`.
    ScriptKit::Expr<bool> on = true;

    // In a move, the ticks of the move it is out in: a sweep's strikes one after another, {0, 2}, {2, 4},
    // {4, 8}. A window ending at tick 0, as the default does, is the move's active ticks. A hazard is out
    // on every tick whatever its window.
    Window during{};
};

// The three parts of a move.
enum class Phase : std::uint8_t { Startup, Active, Recovery };

// An attack, a block, a throw: startup ticks, active ticks in which its strikes are out, and recovery
// ticks, in that order. Tick 0 is the tick it starts. Each time it plays, it hits each body once, with
// whichever of its strikes meets the body first; a strike with `again` hits a body it stays on again.
struct Move {
    std::string name;
    Ticks startup = 0;
    Ticks active = 0;
    Ticks recovery = 0;

    // Out through their `during` ticks, the active ticks by default.
    std::vector<Strike> strikes;

    // The owner stands through the whole move, its walk held.
    bool holds = false;

    // The ticks in which another move may start over this one: a jab whose last ticks start a hook. The
    // default is empty.
    Window cancel{};
};

// What a timeline is playing: which move, which tick of it, and which phase that tick is in.
struct Playing {
    std::size_t move = 0;   // the move's index in the list the timeline was built from
    int tick = 0;           // 0 on the tick it started
    Phase phase = Phase::Startup;

    [[nodiscard]] constexpr bool operator==(const Playing&) const noexcept = default;
};

// One owner's moves, one at a time. A plain value, built from the moves and the timing their ticks
// resolve with; it keeps the lengths and copies whole.
class Timeline {
public:
    // An empty timeline.
    Timeline() = default;

    // A timeline over `moves`, each length resolved through `timing`. Throws std::out_of_range naming the
    // move for a cancel window that ends past the move's last tick.
    Timeline(std::span<const Move> moves, const retropp::TimingProfile& timing) {
        lengths_.reserve(moves.size());
        for (const Move& move : moves) {
            const Lengths lengths{.startup = move.startup.resolve(timing),
                                  .active = move.active.resolve(timing),
                                  .recovery = move.recovery.resolve(timing),
                                  .cancelFrom = move.cancel.from.resolve(timing),
                                  .cancelTo = move.cancel.to.resolve(timing)};
            if (lengths.cancelTo > lengths.total()) {
                throw std::out_of_range("CombatKit::Timeline: move '" + move.name + "' has a cancel window ending at tick " +
                                        std::to_string(lengths.cancelTo) + ", past its " +
                                        std::to_string(lengths.total()) + " ticks");
            }
            lengths_.push_back(lengths);
        }
    }

    // Starts the move at `index` on tick 0, in place of any move playing, when the timeline is between
    // moves or the playing one is in its cancel window. Returns whether it started; a move of 0 ticks is
    // refused.
    // Throws std::out_of_range for an index past the moves.
    bool start(std::size_t index) {
        if (index >= lengths_.size()) {
            throw std::out_of_range("CombatKit::Timeline::start: move " + std::to_string(index) + " of " +
                                    std::to_string(lengths_.size()));
        }
        if ((playing_ && !cancelable()) || lengths_[index].total() == 0) {
            return false;
        }
        playing_ = Playing{.move = index, .tick = 0, .phase = phaseAt(index, 0)};
        return true;
    }

    // One tick: the playing move moves to its next tick, and ends after its last.
    void advance() noexcept {
        if (!playing_) {
            return;
        }
        const int next = playing_->tick + 1;
        if (next >= lengths_[playing_->move].total()) {
            playing_.reset();
            return;
        }
        playing_->tick = next;
        playing_->phase = phaseAt(playing_->move, next);
    }

    // The move playing; empty between moves.
    [[nodiscard]] std::optional<Playing> playing() const noexcept { return playing_; }

    // Whether a move is playing and this tick is in its cancel window.
    [[nodiscard]] bool cancelable() const noexcept {
        if (!playing_) {
            return false;
        }
        const Lengths& lengths = lengths_[playing_->move];
        return playing_->tick >= lengths.cancelFrom && playing_->tick < lengths.cancelTo;
    }

    // Ends the move playing at once.
    void clear() noexcept { playing_.reset(); }

    // The tick on which the move at `index` enters its active phase: its startup. Throws std::out_of_range
    // for an index past the moves.
    [[nodiscard]] int activeFrom(std::size_t index) const { return lengths_.at(index).startup; }

    // The number of ticks of the move at `index`. Throws std::out_of_range for an index past the moves.
    [[nodiscard]] int length(std::size_t index) const { return lengths_.at(index).total(); }

private:
    struct Lengths {
        int startup = 0;
        int active = 0;
        int recovery = 0;
        int cancelFrom = 0;
        int cancelTo = 0;

        [[nodiscard]] constexpr int total() const noexcept { return startup + active + recovery; }
    };

    [[nodiscard]] Phase phaseAt(std::size_t index, int tick) const noexcept {
        const Lengths& lengths = lengths_[index];
        if (tick < lengths.startup) {
            return Phase::Startup;
        }
        return tick < lengths.startup + lengths.active ? Phase::Active : Phase::Recovery;
    }

    std::vector<Lengths> lengths_;
    std::optional<Playing> playing_;
};

}  // namespace CombatKit
