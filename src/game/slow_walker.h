// SlowWalker — a TopDownMovement::Walker that walks half a pixel a tick: it takes its step on the first
// tick of a heading and on every other tick after, and keeps its place between steps. Its walk animation
// advances on the ticks it steps, so the animation slows with it. An actor moves by one through ActorKit:
//
//     .mover = ActorKit::movedBy<zorlduh::SlowWalker>(EnemyConfig(assets), Heading),
//
// An empty heading stands it at once on frame 0, and the next heading steps on its first tick.
#pragma once

#include "retropp/geometry.h"
#include "retropp/input_actions.h"

#include "TopDownMovement/collision.h"
#include "TopDownMovement/directions.h"
#include "TopDownMovement/walker.h"

namespace zorlduh {

class SlowWalker : public TopDownMovement::Walker {
public:
    explicit SlowWalker(retropp::Vec2i& position, retropp::Dir facing = retropp::Dir::Down) noexcept
        : Walker(position, facing) {}

    // One tick toward `heading`: a step as Walker::walk takes it on the first tick of a heading and every
    // other tick after; on the ticks between, the walker keeps its place, its facing, and its animation
    // frame.
    template <TopDownMovement::SolidQuery Q>
    void walk(const TopDownMovement::WalkerConfig& config, TopDownMovement::Directions heading, const Q& solids) {
        if (heading == TopDownMovement::Directions{}) {
            resting_ = false;
            Walker::walk(config, heading, solids);
            return;
        }
        if (resting_) {
            resting_ = false;
            return;
        }
        Walker::walk(config, heading, solids);
        resting_ = true;
    }

private:
    bool resting_ = false;  // the next tick of the heading keeps its place
};

}  // namespace zorlduh
