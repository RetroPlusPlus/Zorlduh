// tick — one call a tick, after ActorKit's, that runs every fighter: its moves, its stop, stun,
// knockback, and invincibility, where its bodies and strikes are, which of them meet, and what each
// meeting does.
//
//     loop.simTick([&](const retropp::InputState& in) {
//         const Input input = readInput(in);
//         ActorKit::tick(state.actors, config.actors, state.camera, input, state);
//         CombatKit::tick(state.fighters, state.actors, config.actors, input, state);
//     });
//
// The fighters, the actors, the config, the input, and the state are the ones ActorKit's tick was handed.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

#include "retropp/geometry.h"
#include "retropp/input_actions.h"

#include "ScriptKit/expression.h"
#include "ScriptKit/value.h"

#include "WorldKit/area.h"

#include "ActorKit/actor.h"
#include "ActorKit/actors.h"
#include "ActorKit/config.h"
#include "ActorKit/values.h"

#include "CombatKit/faced.h"
#include "CombatKit/fighter.h"
#include "CombatKit/fighters.h"
#include "CombatKit/latches.h"
#include "CombatKit/move.h"
#include "CombatKit/triggers.h"

namespace CombatKit {

namespace detail {

// Every value `on` reads that is outside the actor's own and ActorKit's six, added to `ids` once.
inline void addGameReads(std::vector<ScriptKit::ValueId>& ids, bool& readsAny, const ScriptKit::Expr<bool>& on,
                         const ActorKit::detail::Live& live) {
    for (const ScriptKit::ValueId id : ScriptKit::valuesOf(on)) {
        readsAny = true;
        if (ActorKit::detail::provided(id) || live.own.has(id) || std::find(ids.begin(), ids.end(), id) != ids.end()) {
            continue;
        }
        ids.push_back(id);
    }
}

// The row of a fighter seen for the first time. Throws std::out_of_range naming the actor for a start of
// a move the fighter lacks, a payload value outside the actor's own, and a cancel window or a strike's
// window past its move.
inline Row rowFor(ActorKit::Id id, const Fighter& fighter, const ActorKit::detail::Live& live,
                  const retropp::TimingProfile& timing) {
    const std::string actor = "CombatKit: actor " + std::to_string(id);
    Row row{.id = id};
    try {
        row.timeline = Timeline(fighter.moves, timing);
    } catch (const std::out_of_range& error) {
        throw std::out_of_range(actor + ": " + error.what());
    }
    for (const Move& move : fighter.moves) {
        row.moveNames.push_back(move.name);
    }
    for (const Start& start : fighter.starts) {
        if (std::find(row.moveNames.begin(), row.moveNames.end(), start.move()) == row.moveNames.end()) {
            throw std::out_of_range(actor + " starts the move '" + start.move() + "', which its fighter lacks");
        }
    }
    if (fighter.payload && !live.own.has(fighter.payload->id())) {
        throw std::out_of_range(actor + " writes its payload to the value with id " +
                                std::to_string(fighter.payload->id()) + ", which is outside its ownValues");
    }
    const auto addStrike = [&](const Strike& strike) {
        row.strikes.push_back(StrikeTicks{.again = strike.again.resolve(timing),
                                          .hitstop = strike.hitstop.resolve(timing),
                                          .knockbackPixels = strike.knockback.pixels,
                                          .knockbackTicks = strike.knockback.ticks.resolve(timing),
                                          .stun = strike.stun.resolve(timing)});
        addGameReads(row.gameReads, row.readsValues, strike.on, live);
    };
    for (const Strike& strike : fighter.strikes) {
        addStrike(strike);
    }
    for (std::size_t m = 0; m < fighter.moves.size(); ++m) {
        const Move& move = fighter.moves[m];
        row.firstStrike.push_back(static_cast<std::uint32_t>(row.strikes.size()));
        const int activeFrom = row.timeline.activeFrom(m);
        const int activeTo = activeFrom + move.active.resolve(timing);
        const int length = row.timeline.length(m);
        for (const Strike& strike : move.strikes) {
            addStrike(strike);
            const int to = strike.during.to.resolve(timing);
            if (to > length) {
                throw std::out_of_range(actor + ": move '" + move.name + "' has a strike out until tick " +
                                        std::to_string(to) + ", past its " + std::to_string(length) + " ticks");
            }
            row.strikes.back().from = to == 0 ? activeFrom : strike.during.from.resolve(timing);
            row.strikes.back().to = to == 0 ? activeTo : to;
        }
    }
    for (const Body& body : fighter.bodies) {
        row.invincibleTicks.push_back(body.invincible.resolve(timing));
        addGameReads(row.gameReads, row.readsValues, body.on, live);
    }
    row.invincible.assign(fighter.bodies.size(), std::nullopt);
    return row;
}

// Fills `values` with what a fighter's bodies and strikes read: the game's values through `bindings`,
// the actor's own, and ActorKit's six, worked out against `player`, the player or null.
template <class State>
void gatherValues(ScriptKit::Values& values, const Row& row, const ActorKit::detail::Live& live,
                  const ActorKit::detail::Live* player, const ActorKit::AnyBindings& bindings, const State& state) {
    const auto unbound = [&](ScriptKit::ValueId id) {
        return std::out_of_range("CombatKit: actor " + std::to_string(live.id) +
                                 "'s fighter reads the value with id " + std::to_string(id) +
                                 ", which is neither its own, ActorKit's, nor bound");
    };
    values.clear();
    if (!row.gameReads.empty()) {
        if (!bindings) {
            throw unbound(row.gameReads.front());
        }
        try {
            bindings.gather(values, state, row.gameReads);
        } catch (const std::out_of_range&) {
            ScriptKit::Values one;
            for (const ScriptKit::ValueId id : row.gameReads) {
                try {
                    bindings.gather(one, state, std::span<const ScriptKit::ValueId>(&id, 1));
                } catch (const std::out_of_range&) {
                    throw unbound(id);
                }
            }
            throw;
        }
    }
    for (const ActorKit::OwnValue& value : live.actor->ownValues) {
        values.setRaw(value.id(), live.own.raw(value.id()));
    }
    const bool here = player != nullptr && player->place == live.place;
    values.set(ActorKit::Touched, live.touched);
    values.set(ActorKit::X, live.position.x);
    values.set(ActorKit::Y, live.position.y);
    values.set(ActorKit::PlayerHere, here);
    values.set(ActorKit::PlayerX, here ? player->position.x : live.position.x);
    values.set(ActorKit::PlayerY, here ? player->position.y : live.position.y);
}

// `box`, relative to an owner at `at`, in the owner's area's pixels.
[[nodiscard]] constexpr retropp::IntRect placed(retropp::IntRect box, retropp::Vec2i at) noexcept {
    return {.x = box.x + at.x, .y = box.y + at.y, .width = box.width, .height = box.height};
}

// One pixel along `way`.
[[nodiscard]] constexpr retropp::Vec2i unitAlong(retropp::Dir way) noexcept {
    switch (way) {
        case retropp::Dir::Left: return {.x = -1, .y = 0};
        case retropp::Dir::Right: return {.x = 1, .y = 0};
        case retropp::Dir::Up: return {.x = 0, .y = -1};
        case retropp::Dir::Down: return {.x = 0, .y = 1};
        case retropp::Dir::None:
        default: return {};
    }
}

// What an area's strikes and bodies are this tick.
struct AreaPlacement {
    WorldKit::Place place;
    std::vector<PlacedStrike> strikes;
    std::vector<PlacedBody> bodies;
};

}  // namespace detail

// One tick of every fighter, after ActorKit's tick over the same `actors` with the same `config`,
// `input`, and `state`. The fighters are the live actors that carry a Fighter part (ActorKit::AnyPart),
// in spawn order; an actor spawned during ActorKit's tick fights from the next. A fighter is held while
// its actor is frozen or it is stopped, and free otherwise. A held fighter's move, stun, knockback, and
// bodies' invincibility hold as they are, and its presses go unread. In this order:
//
//   1. Stops. Each fighter's hitstop counts down a tick; a fighter that had one is held this tick.
//   2. Moves. Each free fighter: its move advances a tick, ending after its last; its stun counts down
//      a tick; then, once the stun has run out, the move begun for it (Fighters::begin) starts, or else
//      the first of its `starts` whose member of `input` is true and whose move may start. A move may
//      start between moves or while the playing one is in its cancel window. A strike of the move whose
//      window begins this tick has its earlier meetings ended, so each time the move plays it meets each
//      body anew.
//   3. Invincibility. Each body out of play counts a tick, coming back into play after its length.
//   4. Placing. Each fighter's bodies in play whose `on` holds, its hazards whose `on` holds, and the
//      strikes of its move whose window holds this tick and whose `on` holds, at the actor's position plus
//      the box for the way it faces, in its area's pixels. Held fighters are placed too, so their meetings
//      carry on.
//   5. Contact. The strikes and bodies of each area are read through that area's Latches; a strike meets
//      a body of a team it hits whose owner is another actor. A move hits each body once each time it
//      plays: a contact of one of its strikes whose `again` is 0 with a body the move has hit already is
//      passed over.
//   6. Reactions, for each contact in turn: hitstop on both, the longer of what each has and the
//      strike's; the strike's knockback and stun on the struck, in place of any it has; the struck body
//      out of play for its `invincible`; the strike's payload written to the struck fighter's `payload`
//      value; Hurt raised on the struck from the striker's side, and Hit on the striker from the struck's.
//   7. Pushes, for the next walk of each fighter out of hitstop: a knockback's next step, else a
//      stand in place (a push of {0, 0}) while it is stunned or its move `holds`. A frozen actor's push
//      waits for its first walk awake, and it is handed the next one after that walk.
//
// A press starts a move on the tick it is read; a move whose startup is 0 strikes that tick; a contact is
// found on the tick the boxes meet. A stop holds both actors from the next tick; a knockback moves the
// struck from the next tick's walk; a body's invincibility holds from the next tick's contact; a script on
// Hurt or Hit starts in the next tick's triggers step.
//
// Throws std::out_of_range naming the actor for a start of a move its fighter lacks, a payload value
// outside its ownValues, a cancel window or a strike's window past its move, or a value its bodies and
// strikes read that is
// neither its own, ActorKit's, nor bound; std::logic_error for a start driven by a member of another type
// than Input, or for a push on an actor whose mover's type lacks a push (ActorKit::Actors::push).
template <class State, class Input>
void tick(Fighters& fighters, ActorKit::Actors& actors, const ActorKit::Config& config, const Input& input,
          State& state) {
    using ActorKit::detail::ActorsAccess;
    using ActorKit::detail::Live;
    using detail::FightersAccess;
    using detail::Row;

    std::vector<Row>& rows = FightersAccess::rows(fighters);
    const retropp::TimingProfile& timing = FightersAccess::timing(fighters);
    std::vector<Contact>& contacts = FightersAccess::contacts(fighters);
    contacts.clear();

    // The rows: one per live fighter that took part in ActorKit's tick, in spawn order.
    {
        std::vector<Row> now;
        now.reserve(rows.size());
        for (const ActorKit::Id id : actors.ids()) {
            const Live* live = ActorsAccess::find(actors, id);
            const Fighter* fighter = actors.part<Fighter>(id);
            if (live == nullptr || live->newlySpawned || fighter == nullptr) {
                continue;
            }
            const auto kept = std::find_if(rows.begin(), rows.end(), [id](const Row& row) { return row.id == id; });
            now.push_back(kept != rows.end() ? std::move(*kept) : detail::rowFor(id, *fighter, *live, timing));
        }
        rows = std::move(now);
    }

    // 1. Stops.
    std::vector<char> held(rows.size(), 0);
    for (std::size_t r = 0; r < rows.size(); ++r) {
        Row& row = rows[r];
        held[r] = actors.frozen(row.id) || row.hitstop > 0 ? 1 : 0;
        if (row.hitstop > 0) {
            --row.hitstop;
        }
    }

    std::vector<std::pair<WorldKit::Place, Latches>>& latches = FightersAccess::latches(fighters);
    const auto endMeetings = [&](ActorKit::Id owner, std::uint32_t strike) {
        for (auto& [place, area] : latches) {
            area.reset(owner, strike);
        }
    };

    // 2. Moves.
    for (std::size_t r = 0; r < rows.size(); ++r) {
        Row& row = rows[r];
        if (held[r] != 0) {
            continue;
        }
        const Fighter& fighter = *actors.part<Fighter>(row.id);
        row.timeline.advance();
        if (row.stun > 0) {
            --row.stun;
        }
        const std::optional<std::size_t> begun = std::exchange(row.begun, std::nullopt);
        bool started = false;
        for (const Start& start : fighter.starts) {
            if (start.pressed(&input, typeid(Input)) && row.stun == 0 && !begun && !started) {
                const auto named = std::find(row.moveNames.begin(), row.moveNames.end(), start.move());
                started = row.timeline.start(static_cast<std::size_t>(named - row.moveNames.begin()));
            }
        }
        if (begun && row.stun == 0) {
            row.timeline.clear();
            started = row.timeline.start(*begun);
        }
        if (started) {
            row.struck.clear();
        }
        const std::optional<Playing> playing = row.timeline.playing();
        if (playing) {
            const std::uint32_t first = row.firstStrike[playing->move];
            const auto count = static_cast<std::uint32_t>(fighter.moves[playing->move].strikes.size());
            for (std::uint32_t strike = first; strike < first + count; ++strike) {
                if (row.strikes[strike].from == playing->tick) {
                    endMeetings(row.id, strike);
                }
            }
        }
    }

    // 3. Invincibility.
    for (std::size_t r = 0; r < rows.size(); ++r) {
        if (held[r] != 0) {
            continue;
        }
        for (std::optional<Elapsed>& body : rows[r].invincible) {
            if (body && body->elapsed >= body->length) {
                body.reset();
            } else if (body) {
                ++body->elapsed;
            }
        }
    }

    // 4. Placing.
    Live* player = ActorsAccess::find(actors, actors.player());
    if (player != nullptr && player->newlySpawned) {
        player = nullptr;
    }
    ScriptKit::Values values;
    std::vector<detail::AreaPlacement> areas;
    for (const auto& [place, area] : latches) {
        areas.push_back(detail::AreaPlacement{.place = place});
    }
    for (const Row& row : rows) {
        const Live& live = *ActorsAccess::find(actors, row.id);
        const Fighter& fighter = *actors.part<Fighter>(row.id);
        if (row.readsValues) {
            detail::gatherValues(values, row, live, player, config.bindings, state);
        }
        const auto holds = [&](const ScriptKit::Expr<bool>& on) {
            return row.readsValues ? ScriptKit::evaluate(on, values) : ScriptKit::evaluate(on, ScriptKit::Values{});
        };
        auto area = std::find_if(areas.begin(), areas.end(),
                                 [&](const detail::AreaPlacement& placement) { return placement.place == live.place; });
        if (area == areas.end()) {
            areas.push_back(detail::AreaPlacement{.place = live.place});
            area = areas.end() - 1;
        }
        const retropp::Dir facing = actors.facing(row.id);
        const retropp::Vec2i at = live.position;
        const retropp::IntRect origin = actors.box(row.id);
        for (std::size_t b = 0; b < fighter.bodies.size(); ++b) {
            const Body& body = fighter.bodies[b];
            if (!row.invincible[b] && holds(body.on)) {
                area->bodies.push_back(PlacedBody{.owner = row.id, .index = static_cast<std::uint32_t>(b),
                                                  .box = detail::placed(faced(body.box, facing), at), .team = body.team});
            }
        }
        const auto place = [&](const Strike& strike, std::uint32_t index) {
            if (holds(strike.on)) {
                area->strikes.push_back(PlacedStrike{.owner = row.id, .index = index,
                                                     .box = detail::placed(faced(strike.box, facing), at),
                                                     .hits = strike.hits, .payload = strike.payload,
                                                     .again = row.strikes[index].again, .origin = origin});
            }
        };
        for (std::size_t s = 0; s < fighter.strikes.size(); ++s) {
            place(fighter.strikes[s], static_cast<std::uint32_t>(s));
        }
        if (const std::optional<Playing> playing = row.timeline.playing()) {
            const std::vector<Strike>& strikes = fighter.moves[playing->move].strikes;
            for (std::size_t s = 0; s < strikes.size(); ++s) {
                const std::uint32_t index = row.firstStrike[playing->move] + static_cast<std::uint32_t>(s);
                if (playing->tick >= row.strikes[index].from && playing->tick < row.strikes[index].to) {
                    place(strikes[s], index);
                }
            }
        }
    }

    // 5. Contact, area by area; then every contact by striker in spawn order.
    for (const detail::AreaPlacement& placement : areas) {
        auto area = std::find_if(latches.begin(), latches.end(),
                                 [&](const auto& entry) { return entry.first == placement.place; });
        if (area == latches.end()) {
            latches.emplace_back(placement.place, Latches{});
            area = latches.end() - 1;
        }
        for (const Contact& contact : area->second.read(placement.strikes, placement.bodies)) {
            contacts.push_back(contact);
        }
    }
    const auto rowOf = [&](ActorKit::Id id) -> std::size_t {
        for (std::size_t r = 0; r < rows.size(); ++r) {
            if (rows[r].id == id) {
                return r;
            }
        }
        return rows.size();
    };
    std::stable_sort(contacts.begin(), contacts.end(),
                     [&](const Contact& a, const Contact& b) { return rowOf(a.striker) < rowOf(b.striker); });

    // A move hits each body once while it plays: a strike of it whose `again` is 0 passes over a body
    // another of its strikes has hit.
    std::erase_if(contacts, [&](const Contact& contact) {
        Row& striker = rows[rowOf(contact.striker)];
        const std::optional<Playing> playing = striker.timeline.playing();
        if (!playing || striker.strikes[contact.strike].again > 0) {
            return false;
        }
        const std::uint32_t first = striker.firstStrike[playing->move];
        const auto count = static_cast<std::uint32_t>(actors.part<Fighter>(striker.id)->moves[playing->move].strikes.size());
        if (contact.strike < first || contact.strike >= first + count) {
            return false;
        }
        const std::pair<ActorKit::Id, std::uint32_t> body{contact.struck, contact.body};
        if (std::find(striker.struck.begin(), striker.struck.end(), body) != striker.struck.end()) {
            return true;
        }
        striker.struck.push_back(body);
        return false;
    });

    // 6. Reactions.
    for (const Contact& contact : contacts) {
        Row& striker = rows[rowOf(contact.striker)];
        Row& struck = rows[rowOf(contact.struck)];
        const detail::StrikeTicks& strike = striker.strikes[contact.strike];
        striker.hitstop = std::max(striker.hitstop, strike.hitstop);
        struck.hitstop = std::max(struck.hitstop, strike.hitstop);
        if (strike.knockbackPixels > 0 && contact.from != retropp::Dir::None) {
            struck.knocked = detail::Knocked{.unit = detail::unitAlong(detail::opposite(contact.from)),
                                             .pixels = strike.knockbackPixels,
                                             .ticks = std::max(strike.knockbackTicks, 1)};
        }
        if (strike.stun > 0) {
            struck.stun = strike.stun;
        }
        if (struck.invincibleTicks[contact.body] > 0) {
            struck.invincible[contact.body] = Elapsed{.elapsed = 0, .length = struck.invincibleTicks[contact.body]};
        }
        if (const Fighter& hit = *actors.part<Fighter>(struck.id); hit.payload) {
            actors.set(struck.id, *hit.payload, contact.payload);
        }
        actors.raise(struck.id, Hurt, detail::sideToward(contact.from));
        actors.raise(striker.id, Hit, detail::sideToward(detail::opposite(contact.from)));
    }

    // 7. Pushes for the next walk.
    for (Row& row : rows) {
        const Live& live = *ActorsAccess::find(actors, row.id);
        if (row.hitstop > 0 || (live.frozen && live.pushed)) {
            continue;
        }
        if (row.knocked) {
            detail::Knocked& knocked = *row.knocked;
            const int before = knocked.pixels * knocked.elapsed / knocked.ticks;
            ++knocked.elapsed;
            const int step = knocked.pixels * knocked.elapsed / knocked.ticks - before;
            actors.push(row.id, {.x = knocked.unit.x * step, .y = knocked.unit.y * step});
            if (knocked.elapsed >= knocked.ticks) {
                row.knocked.reset();
            }
            continue;
        }
        const std::optional<Playing> playing = row.timeline.playing();
        if (row.stun > 0 || (playing && actors.part<Fighter>(row.id)->moves[playing->move].holds)) {
            actors.push(row.id, {});
        }
    }
}

}  // namespace CombatKit
