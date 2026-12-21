// Fighters — the fighters among the live actors of an ActorKit::Actors set, and what each is doing: its
// move, its stop, its stun, its bodies' invincibility, and the last tick's contacts.
//
//     CombatKit::Fighters fighters(retropp::EngineConfig::active);
//
//     ActorKit::tick(actors, config, camera, input, state);
//     CombatKit::tick(fighters, actors, config, input, state);
//     const bool swinging = fighters.active(hero).has_value();   // draw the sword
//
// Every tick CombatKit::tick (tick.h) makes a row for each live actor that carries a Fighter part and
// drops the rows of actors that are gone. The game reads the rows to draw a sword, flicker a hero, or
// count hits.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "retropp/engine_config.h"
#include "retropp/geometry.h"
#include "retropp/timing.h"

#include "ScriptKit/value.h"

#include "WorldKit/area.h"

#include "ActorKit/actor.h"

#include "CombatKit/fighter.h"
#include "CombatKit/latches.h"
#include "CombatKit/move.h"

namespace CombatKit {

// How far through a length of ticks something is: `elapsed` of `length`.
struct Elapsed {
    int elapsed = 0;
    int length = 0;

    [[nodiscard]] constexpr bool operator==(const Elapsed&) const noexcept = default;
};

namespace detail {

// The ticks of one strike of a fighter, resolved. `from` and `to` are the ticks of its move it is out in;
// a hazard's are unused.
struct StrikeTicks {
    int again = 0;
    int hitstop = 0;
    int knockbackPixels = 0;
    int knockbackTicks = 0;
    int stun = 0;
    int from = 0;
    int to = 0;
};

// A push in progress: `pixels` along `unit`, over `ticks`, `elapsed` of them done.
struct Knocked {
    retropp::Vec2i unit{};
    int pixels = 0;
    int ticks = 0;
    int elapsed = 0;
};

// One fighter.
struct Row {
    ActorKit::Id id = ActorKit::kNoId;
    std::vector<std::string> moveNames;
    std::vector<std::uint32_t> firstStrike;       // per move: its first strike's index, after the hazards
    std::vector<StrikeTicks> strikes;             // the hazards, then each move's strikes
    std::vector<int> invincibleTicks;             // per body
    std::vector<ScriptKit::ValueId> gameReads;    // the game's values its bodies and strikes read
    bool readsValues = false;                     // a body or a strike reads any value
    Timeline timeline;

    std::vector<std::pair<ActorKit::Id, std::uint32_t>> struck;   // the bodies the move playing has hit
    std::optional<std::size_t> begun;             // Fighters::begin: the move to start on the next tick
    int hitstop = 0;
    int stun = 0;
    std::optional<Knocked> knocked;
    std::vector<std::optional<Elapsed>> invincible;   // per body
};

struct FightersAccess;

}  // namespace detail

class Fighters {
public:
    // The fighters of one Actors set, every Ticks resolved through `config.timing`.
    explicit Fighters(const retropp::EngineConfig& config) : timing_(config.timing) {}

    // Whether the actor `id` has a row: it is live, carries a Fighter part, and a tick has seen it.
    [[nodiscard]] bool has(ActorKit::Id id) const noexcept { return find(id) != nullptr; }

    // The move the actor is playing; empty between moves.
    [[nodiscard]] std::optional<Playing> active(ActorKit::Id id) const { return require(id).timeline.playing(); }

    // Starts the actor's move named `move` on the next tick, as its input would, and returns true, when it
    // is between moves or the one it plays is in its cancel window, and it is free of stun and hitstop;
    // returns false otherwise. A script starts a move through a command whose handler calls it. Throws
    // std::out_of_range naming the actor and the move for a move its fighter lacks.
    bool begin(ActorKit::Id id, std::string_view move) {
        detail::Row& row = require(id);
        const auto named = std::find(row.moveNames.begin(), row.moveNames.end(), move);
        if (named == row.moveNames.end()) {
            throw std::out_of_range("CombatKit::Fighters::begin: actor " + std::to_string(id) + " has no move '" +
                                    std::string(move) + "'");
        }
        const auto index = static_cast<std::size_t>(named - row.moveNames.begin());
        if (row.stun > 0 || row.hitstop > 0 || row.timeline.length(index) == 0 ||
            (row.timeline.playing() && !row.timeline.cancelable())) {
            return false;
        }
        row.begun = index;
        return true;
    }

    // Ends the actor's move at once, and a move begun for the next tick.
    void cancel(ActorKit::Id id) {
        detail::Row& row = require(id);
        row.timeline.clear();
        row.begun.reset();
    }

    // Whether the actor is in hitstop: a hit stops it, and it holds as it is until the stop runs out.
    [[nodiscard]] bool stopped(ActorKit::Id id) const { return require(id).hitstop > 0; }

    // Whether the actor is stunned: it stands, and every move waits until the stun runs out.
    [[nodiscard]] bool stunned(ActorKit::Id id) const { return require(id).stun > 0; }

    // How far the actor's body at `body` is through its invincibility; empty while it is in play. Elapsed
    // is 0 on the tick of the hit and counts up to the length over the ticks the body is out of play.
    // Throws std::out_of_range for a body past the fighter's bodies.
    [[nodiscard]] std::optional<Elapsed> invincible(ActorKit::Id id, std::size_t body = 0) const {
        const detail::Row& row = require(id);
        if (body >= row.invincible.size()) {
            throw std::out_of_range("CombatKit::Fighters::invincible: actor " + std::to_string(id) + " has " +
                                    std::to_string(row.invincible.size()) + " bodies, and body " +
                                    std::to_string(body) + " is past them");
        }
        return row.invincible[body];
    }

    // The last tick's contacts, by striker in spawn order, with the actors' ids as owners. Valid until the
    // next tick.
    [[nodiscard]] std::span<const Contact> contacts() const noexcept { return contacts_; }

    // Every member that takes an id but has throws std::out_of_range, "CombatKit::Fighters: actor N has
    // no fighter", for an actor whose row is missing: has(id) is false.

private:
    friend struct detail::FightersAccess;

    [[nodiscard]] const detail::Row* find(ActorKit::Id id) const noexcept {
        for (const detail::Row& row : rows_) {
            if (row.id == id) {
                return &row;
            }
        }
        return nullptr;
    }

    [[nodiscard]] detail::Row& require(ActorKit::Id id) {
        return const_cast<detail::Row&>(std::as_const(*this).require(id));
    }

    [[nodiscard]] const detail::Row& require(ActorKit::Id id) const {
        const detail::Row* row = find(id);
        if (row == nullptr) {
            throw std::out_of_range("CombatKit::Fighters: actor " + std::to_string(id) + " has no fighter");
        }
        return *row;
    }

    retropp::TimingProfile timing_;
    std::vector<detail::Row> rows_;                                // in spawn order
    std::vector<std::pair<WorldKit::Place, Latches>> latches_;     // one per area fought in
    std::vector<Contact> contacts_;
};

namespace detail {

// What the tick reaches inside a Fighters value.
struct FightersAccess {
    [[nodiscard]] static std::vector<Row>& rows(Fighters& fighters) noexcept { return fighters.rows_; }
    [[nodiscard]] static const retropp::TimingProfile& timing(const Fighters& fighters) noexcept {
        return fighters.timing_;
    }
    [[nodiscard]] static std::vector<std::pair<WorldKit::Place, Latches>>& latches(Fighters& fighters) noexcept {
        return fighters.latches_;
    }
    [[nodiscard]] static std::vector<Contact>& contacts(Fighters& fighters) noexcept { return fighters.contacts_; }
};

}  // namespace detail

}  // namespace CombatKit
