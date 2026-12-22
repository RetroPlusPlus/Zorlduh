// Latches — which strikes meet which bodies, tick by tick, each meeting reported once.
//
//     CombatKit::Latches latches;
//     const std::vector<CombatKit::PlacedStrike> strikes{
//         {.owner = 1, .index = 0, .box = {24, 0, 8, 16}, .hits = {Team::Enemy}, .payload = 1}};
//     const std::vector<CombatKit::PlacedBody> bodies{
//         {.owner = 2, .index = 0, .box = {28, 0, 16, 16}, .team = Team::Enemy}};
//     for (const CombatKit::Contact& contact : latches.read(strikes, bodies)) {
//         // contact.striker 1 hit contact.struck 2, from the left
//     }
//
// Each tick the game places every strike and body that is out, in one space of pixels, and reads the
// contacts. A strike and a body that stay overlapping make one contact, on the tick they first meet. The
// game decides what a contact does.
#pragma once

#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

#include "retropp/geometry.h"
#include "retropp/input_actions.h"

#include "CombatKit/move.h"

namespace CombatKit {

// A body placed for one tick: whose it is, which of its owner's bodies, where it is, and its team.
struct PlacedBody {
    std::uint32_t owner = 0;
    std::uint32_t index = 0;
    retropp::IntRect box{};
    Team team{};
};

// A strike placed for one tick: whose it is, which of its owner's strikes, where it is, the teams it
// hits, its payload, and every how many ticks it hits a body it stays on, 0 for once. `origin` is the box
// a contact's direction is measured from — the striker's own box, so a hit drives the struck away from
// the striker; left empty, it is the strike's box.
struct PlacedStrike {
    std::uint32_t owner = 0;
    std::uint32_t index = 0;
    retropp::IntRect box{};
    Teams hits;
    int payload = 0;
    int again = 0;
    retropp::IntRect origin{};
};

// One strike meeting one body. `from` is the way from the struck body toward the striker: Dir::Left for
// a striker on the left. It is worked out from the centers of the body's box and the strike's `origin`,
// along the axis on which they lie farther apart, horizontal when the two distances are equal, and
// Dir::None when the centers are one point.
struct Contact {
    std::uint32_t striker = 0;
    std::uint32_t struck = 0;
    std::uint32_t strike = 0;   // the strike's index
    std::uint32_t body = 0;     // the body's index
    retropp::Dir from = retropp::Dir::None;
    int payload = 0;

    [[nodiscard]] constexpr bool operator==(const Contact&) const noexcept = default;
};

// The contacts of strikes and bodies, kept across ticks. A strike and a body make a contact on the first
// tick they overlap, and again every `again` ticks while they stay overlapping. They meet anew after a
// tick on which either is absent from the read or the two lie apart. A strike meets a body when the
// boxes share a pixel, the body's team is among the strike's `hits`, and the two have different owners.
// A plain value: copies whole.
class Latches {
public:
    // One tick: every strike against every body, in the order given, strikes first. Returns this tick's
    // contacts, valid until the next read.
    std::span<const Contact> read(std::span<const PlacedStrike> strikes, std::span<const PlacedBody> bodies) {
        contacts_.clear();
        for (Episode& episode : episodes_) {
            episode.seen = false;
        }
        for (const PlacedStrike& strike : strikes) {
            for (const PlacedBody& body : bodies) {
                if (strike.owner == body.owner || !overlap(strike.box, body.box) ||
                    std::find(strike.hits.begin(), strike.hits.end(), body.team) == strike.hits.end()) {
                    continue;
                }
                Episode* episode = find(strike.owner, strike.index, body.owner, body.index);
                bool hit = false;
                if (episode == nullptr) {
                    episodes_.push_back(Episode{.striker = strike.owner, .strike = strike.index,
                                                .struck = body.owner, .body = body.index});
                    episode = &episodes_.back();
                    hit = true;
                } else if (!episode->seen) {
                    ++episode->ticks;
                    hit = strike.again > 0 && episode->ticks % strike.again == 0;
                }
                episode->seen = true;
                if (hit) {
                    const retropp::IntRect origin = empty(strike.origin) ? strike.box : strike.origin;
                    contacts_.push_back(Contact{.striker = strike.owner, .struck = body.owner, .strike = strike.index,
                                                .body = body.index, .from = way(body.box, origin),
                                                .payload = strike.payload});
                }
            }
        }
        std::erase_if(episodes_, [](const Episode& episode) { return !episode.seen; });
        return contacts_;
    }

    // Ends every meeting of the strike `strike` of `owner`, so it hits each body again on the next read
    // that finds them overlapping: the start of a move's active ticks.
    void reset(std::uint32_t owner, std::uint32_t strike) {
        std::erase_if(episodes_,
                      [&](const Episode& episode) { return episode.striker == owner && episode.strike == strike; });
    }

    // Ends every meeting.
    void clear() noexcept {
        episodes_.clear();
        contacts_.clear();
    }

private:
    struct Episode {
        std::uint32_t striker = 0;
        std::uint32_t strike = 0;
        std::uint32_t struck = 0;
        std::uint32_t body = 0;
        int ticks = 0;   // ticks since the first contact
        bool seen = true;
    };

    [[nodiscard]] static bool empty(retropp::IntRect box) noexcept { return box.width <= 0 || box.height <= 0; }

    [[nodiscard]] static bool overlap(retropp::IntRect a, retropp::IntRect b) noexcept {
        return !empty(a) && !empty(b) && a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height &&
               b.y < a.y + a.height;
    }

    // The way from the center of `from` toward the center of `to`.
    [[nodiscard]] static retropp::Dir way(retropp::IntRect from, retropp::IntRect to) noexcept {
        const int dx = (2 * to.x + to.width) - (2 * from.x + from.width);
        const int dy = (2 * to.y + to.height) - (2 * from.y + from.height);
        if (dx == 0 && dy == 0) {
            return retropp::Dir::None;
        }
        if ((dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy)) {
            return dx < 0 ? retropp::Dir::Left : retropp::Dir::Right;
        }
        return dy < 0 ? retropp::Dir::Up : retropp::Dir::Down;
    }

    [[nodiscard]] Episode* find(std::uint32_t striker, std::uint32_t strike, std::uint32_t struck,
                                std::uint32_t body) noexcept {
        for (Episode& episode : episodes_) {
            if (episode.striker == striker && episode.strike == strike && episode.struck == struck &&
                episode.body == body) {
                return &episode;
            }
        }
        return nullptr;
    }

    std::vector<Episode> episodes_;
    std::vector<Contact> contacts_;
};

}  // namespace CombatKit
