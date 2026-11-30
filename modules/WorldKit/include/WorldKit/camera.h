// Where in the world the screen is: which layout and area, where the camera looks in it, and the
// scroll or fade to the next area when the thing it follows goes out through an opening — or, across a
// seamless join, the switch to the next area on the tick the thing crosses.
//
//     WorldKit::Camera camera{Keep::Layout, Keep::Court};
//     camera.place(world, heroBox);                                        // at the start
//
//     // each tick
//     if (!camera.transitioning()) {
//         // move the hero against camera.solids(world)
//     }
//     const WorldKit::Step step = camera.follow(world, heroBox);
//     heroAt.x += step.move.x;
//     heroAt.y += step.move.y;
//     if (step.entered) {
//         // the hero is now in area step.entered->area of layout step.entered->layout
//     }
//
// A game keeps one Camera in its state. Each tick it hands the camera the box of the thing the screen
// follows, and applies the move the camera hands back: {0, 0} while the thing walks on its own, the
// carry into the next area during a scroll, the jump to the entrance at the middle of a fade, and at the
// end of either — or at once, across a seamless join — the change into the next area's pixels. The
// camera holds a CameraKit::Camera and places it by the layout's camera law; a game reads where it looks
// through position(), scroll() and shown().
#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "retropp/draw_state.h"
#include "retropp/geometry.h"

#include "CameraKit/camera.h"

#include "WorldKit/area.h"
#include "WorldKit/solids.h"

namespace WorldKit {

// What one tick of following asks of the thing followed: how far to move it, and, on the tick the
// camera's area changes, the place it enters.
struct Step {
    retropp::Vec2i move{};
    std::optional<Place> entered{};
};

// An area on screen: which area, the scroll that places a layer of its pixels, its place in the list of
// areas on screen (the current area's is 0) and how many areas that list holds. Camera::shown fills in
// all five; a Shown written by hand with the last two left at their defaults is an area alone on screen.
struct Shown {
    int layout = 0;
    int area = 0;
    retropp::LayerScroll scroll{};
    int position = 0;
    int count = 1;
};

namespace detail {

// The depth a layer declared at depth `z` is drawn at in the area `shown`: `z × count + position`. With
// one area on screen it is `z`. With more, every lower declared depth is drawn under every higher one
// across all the areas on screen, and two areas' layers at one declared depth take the order of the
// list, the current area's first, so every layer of a frame has a depth of its own. Worked out in 64 bits; for
// a world validate accepts, the result is in range.
[[nodiscard]] inline std::int32_t spread(const Shown& shown, std::int32_t z) noexcept {
    return static_cast<std::int32_t>(std::int64_t{z} * shown.count + shown.position);
}

// ── Where a box goes through an opening: the camera's for the box it follows, and through() for any
// other box. One implementation of each rule, so the two always agree.

[[nodiscard]] inline retropp::Vec2i center(retropp::IntRect box) noexcept {
    return retropp::Vec2i{.x = box.x + box.width / 2, .y = box.y + box.height / 2};
}

// The spot opening of area `area` of `here` whose cells hold `point`, if any.
[[nodiscard]] inline std::optional<int> spotHolding(const Layout& here, int area, retropp::Vec2i point) noexcept {
    const Area& inside = here.areas[static_cast<std::size_t>(area)];
    for (std::size_t i = 0; i < inside.openings.size(); ++i) {
        if (isSpot(inside.openings[i]) && contains(spotPixels(here, inside.openings[i]), point)) {
            return static_cast<int>(i);
        }
    }
    return std::nullopt;
}

// Whether `point` is past the wall `opening` of area `area` of `here` is in, within its span.
[[nodiscard]] inline bool outThrough(const Layout& here, int area, const Opening& opening, retropp::Vec2i point) noexcept {
    const retropp::IntRect rect = bounds(here, area);
    const bool past = (opening.side == Side::East && point.x >= rect.width) ||
                      (opening.side == Side::West && point.x < 0) ||
                      (opening.side == Side::South && point.y >= rect.height) ||
                      (opening.side == Side::North && point.y < 0);
    const int along = runsAcross(opening.side) ? point.x : point.y;
    return past && holds(opening.span, cellOf(along, here.cellSize));
}

// Where a box the size of `box` lands coming in through opening `entrance` of area `area` of `there`:
// centered on a spot, or one cell in from a wall's gap, centered along it.
[[nodiscard]] inline retropp::IntRect arrival(const Layout& there, int area, int entrance, retropp::IntRect box) noexcept {
    const Area& next = there.areas[static_cast<std::size_t>(area)];
    const Opening& into = next.openings[static_cast<std::size_t>(entrance)];
    const int cell = there.cellSize;
    if (isSpot(into)) {
        const retropp::IntRect spot = spotPixels(there, into);
        return retropp::IntRect{.x = spot.x + (spot.width - box.width) / 2,
                                .y = spot.y + (spot.height - box.height) / 2,
                                .width = box.width,
                                .height = box.height};
    }
    const retropp::IntRect rect = bounds(there, area);
    const int along = (into.span.first + into.span.last + 1) * cell / 2;
    retropp::IntRect at{.x = 0, .y = 0, .width = box.width, .height = box.height};
    switch (into.side) {
        case Side::West: at.x = cell; at.y = along - box.height / 2; break;
        case Side::East: at.x = rect.width - cell - box.width; at.y = along - box.height / 2; break;
        case Side::North: at.y = cell; at.x = along - box.width / 2; break;
        case Side::South: at.y = rect.height - cell - box.height; at.x = along - box.width / 2; break;
        case Side::None:
        default: break;
    }
    return at;
}

// The opening of the area at `from` that a box other than the one the camera follows has gone through in
// one tick, or nullptr while it is still inside: `box` is where the box is now and `was` where it was on
// the tick before, both in that area's pixels. It is the first opening that leads somewhere, in the order
// the area lists them, that the box has gone through: for a wall's gap, its center has come past the wall
// within the span (it was on this side of it on the tick before); for a spot, its center has come into
// the spot from outside it. For a validated world.
[[nodiscard]] inline const Opening* goneThrough(const World& world, Place from, retropp::IntRect was,
                                                retropp::IntRect box) {
    const Layout& here = world.layouts[static_cast<std::size_t>(from.layout)];
    const Area& area = here.areas[static_cast<std::size_t>(from.area)];
    const retropp::Vec2i now = center(box);
    const retropp::Vec2i before = center(was);
    const std::optional<int> nowInside = spotHolding(here, from.area, now);
    const std::optional<int> wasInside = spotHolding(here, from.area, before);
    for (std::size_t i = 0; i < area.openings.size(); ++i) {
        const Opening& opening = area.openings[i];
        if (opening.leadsTo.area == kNoArea) {
            continue;
        }
        const bool gone = isEdge(opening)
                              ? outThrough(here, from.area, opening, now) && !outThrough(here, from.area, opening, before)
                              : nowInside == static_cast<int>(i) && wasInside != nowInside;
        if (gone) {
            return &opening;
        }
    }
    return nullptr;
}

// Where a box at `box` that has gone through `opening`, an opening of the area at `from` that leads
// somewhere, goes:
//
//   Seamless   move: into the next area's pixels                                       entered: next place
//   Scroll     move: the leaving layout's `carry` outward, then into the next area's pixels    "
//   Fade       move: onto the entrance, as arrival() places a box                              "
//
// The scroll's move is where the camera leaves a box it follows when its scroll ends; the seam's and
// the fade's are the moves the camera hands such a box. With `carried` false, the scroll's move is the
// change into the next area's pixels alone, as across a seam, so the box comes in through the doorway
// from where it crossed. For a validated world.
[[nodiscard]] inline Step landing(const World& world, Place from, const Opening& opening, retropp::IntRect box,
                                  bool carried = true) {
    const Layout& here = world.layouts[static_cast<std::size_t>(from.layout)];
    const Link next = link(world, from.layout, from.area, opening);
    switch (opening.transition) {
        case Transition::Seamless:
            return Step{.move = {.x = -next.origin.x, .y = -next.origin.y}, .entered = next.to};
        case Transition::Scroll: {
            const retropp::Vec2i out = outward(opening.side);
            const int carry = carried ? here.carry : 0;
            return Step{.move = {.x = out.x * carry - next.origin.x, .y = out.y * carry - next.origin.y},
                        .entered = next.to};
        }
        case Transition::Fade:
        default: {
            const Layout& there = world.layouts[static_cast<std::size_t>(next.to.layout)];
            const retropp::IntRect at = arrival(there, next.to.area, next.entrance, box);
            return Step{.move = {.x = at.x - box.x, .y = at.y - box.y}, .entered = next.to};
        }
    }
}

// Where a box other than the one the camera follows goes through an opening of the area at `from`, in one
// tick: landing() for the opening goneThrough() finds, and an empty Step while the box is still inside its
// area. For a validated world.
[[nodiscard]] inline Step through(const World& world, Place from, retropp::IntRect was, retropp::IntRect box,
                                  bool carried = true) {
    const Opening* opening = goneThrough(world, from, was, box);
    return opening == nullptr ? Step{} : landing(world, from, *opening, box, carried);
}

}  // namespace detail

class Camera;

namespace detail {

// Whether a fade is running on `camera`.
[[nodiscard]] inline bool fading(const Camera& camera) noexcept;

}  // namespace detail

// The depth the actor slot named `slot` is drawn at in the area `shown`, an entry of Camera::shown: its
// declared depth while the area is alone on screen, and among the areas on screen otherwise. A game
// building a layer for an area's actors calls it with the Shown it is drawing. Throws
// std::out_of_range, naming the layout, the area, and the slot, when `slot` is missing from the area's slots.
template <std::same_as<Shown> AreaOnScreen>
[[nodiscard]] std::int32_t ActorZ(const World& world, const AreaOnScreen& shown, std::string_view slot) {
    return detail::spread(shown, ActorZ(world, Place{.layout = shown.layout, .area = shown.area}, slot));
}

// The depth the layer named `name` is drawn at in the area `shown`, an entry of Camera::shown: its
// declared depth while the area is alone on screen, and among the areas on screen otherwise. A game
// building its own layer at a reserved layer calls it with the Shown it is drawing. Throws
// std::out_of_range, naming the layout, the area, and the layer, when `name` is missing from the area's layers.
template <std::same_as<Shown> AreaOnScreen>
[[nodiscard]] std::int32_t LayerZ(const World& world, const AreaOnScreen& shown, std::string_view name) {
    return detail::spread(shown, LayerZ(world, Place{.layout = shown.layout, .area = shown.area}, name));
}

class Camera {
public:
    // A camera in area `area` of layout `layout`, looking at its top-left.
    Camera(int layout, int area) noexcept : layout_(layout), area_(area) {}

    // The layout the camera is in. It changes when the area does.
    [[nodiscard]] int layout() const noexcept { return layout_; }

    // The area the camera is in. During a scroll it is still the area being left; it changes on the
    // scroll's last tick. During a fade it changes at the middle, when the screen is dark. Through a
    // seamless join it changes on the tick the followed box's center crosses the wall.
    [[nodiscard]] int area() const noexcept { return area_; }

    // Whether a scroll or a fade is running. A game holds its own movement still while one runs. A
    // seamless join is a switch on one tick, and this stays false through it.
    [[nodiscard]] bool transitioning() const noexcept {
        return !std::holds_alternative<std::monostate>(transition_);
    }

    // What is solid in the current area.
    [[nodiscard]] AreaSolids solids(const World& world) const noexcept {
        return AreaSolids{.world = &world, .layout = layout_, .area = area_};
    }

    // Looks at `box` at once, by the layout's camera law: for placing the thing followed at the start or
    // after a jump. A transition in progress is dropped.
    void place(const World& world, retropp::IntRect box) {
        transition_ = std::monostate{};
        camera_.place(lawPlace(world, detail::center(box)));
        focus_ = detail::center(box);
        inside_ = detail::spotHolding(world.layouts[static_cast<std::size_t>(layout_)], area_, detail::center(box));
    }

    // One tick of following `box`, the box of the thing the screen follows, in the current area's
    // pixels. Returns the move to apply to that thing.
    //
    //   Following   On each axis along which the area, reaching straight across its seams, is at least
    //               as big as the view, the camera moves with the box's own step toward where the
    //               layout's law puts it, and stops there; while the box stands still or steps away
    //               from that place, the camera stays where it is. In an area alone that is the law
    //               exactly; after a seam or a scroll the camera comes to the law's place as the box
    //               walks that way. Along an axis where the area is smaller than the view, the camera
    //               holds still until the next transition. A camera yet to be placed goes straight to the
    //               law's place on its first call.
    //   Going out   The box's center out through a wall's gap within its span, or into a spot from
    //               outside it, starts the transition of that opening, the first in the area's list that
    //               leads somewhere.
    //   Scroll      The camera slides along the exit's axis over the layout's `scrollTicks` — and across
    //               it as well with `scrollAligns` — until the next area's wall is at the edge of the
    //               view, and the move carries the box the layout's `carry` pixels in. On the last tick
    //               the move also takes the box into the next area's pixels, the area changes, and
    //               following goes on from where the camera is.
    //   Fade        The screen darkens over the layout's `fadeTicks`; then the move puts the box on the
    //               entrance (one cell inside a wall's gap, or centered on a spot), the next area becomes
    //               current, and the screen lightens over the next layout's `fadeTicks`.
    //   Seamless    The next area becomes current on the same tick: the move is the change into its
    //               pixels, and the camera makes the same change, so the screen stays still.
    [[nodiscard]] Step follow(const World& world, retropp::IntRect box) {
        if (auto* scroll = std::get_if<Scrolling>(&transition_)) {
            return scrolling(world, *scroll, box);
        }
        if (auto* fade = std::get_if<Fading>(&transition_)) {
            return fading(world, *fade, box);
        }

        const Layout& here = world.layouts[static_cast<std::size_t>(layout_)];
        const retropp::Vec2i focus = detail::center(box);
        const retropp::IntRect bounds = lawBounds(world);
        const retropp::Vec2i want = here.camera(bounds, here.view.size, focus);
        if (!focus_) {
            camera_.place(want);
        } else {
            // On an axis where the area is smaller than the view, the camera holds still until a
            // transition.
            retropp::Vec2i at = camera_.position();
            if (bounds.width >= here.view.size.width) {
                at.x = pushed(at.x, want.x, focus.x - focus_->x);
            }
            if (bounds.height >= here.view.size.height) {
                at.y = pushed(at.y, want.y, focus.y - focus_->y);
            }
            camera_.place(at);
        }
        focus_ = focus;

        const Area& area = here.areas[static_cast<std::size_t>(area_)];
        const std::optional<int> nowInside = detail::spotHolding(here, area_, focus);
        for (std::size_t i = 0; i < area.openings.size(); ++i) {
            const Opening& opening = area.openings[i];
            if (opening.leadsTo.area == kNoArea) {
                continue;
            }
            const bool through = detail::isEdge(opening)
                                     ? detail::outThrough(here, area_, opening, focus)
                                     : nowInside == static_cast<int>(i) && inside_ != nowInside;
            if (through) {
                return start(world, opening, box);
            }
        }
        inside_ = nowInside;
        return Step{};
    }

    // The camera's position in the current area's pixels (in the area being left, during a scroll).
    [[nodiscard]] retropp::Vec2i position() const noexcept { return camera_.position(); }

    // The scroll for a layer of things placed in the current area's pixels.
    [[nodiscard]] retropp::LayerScroll scroll(const World& world) const noexcept {
        return camera_.scroll(world.layouts[static_cast<std::size_t>(layout_)].view);
    }

    // The areas on screen with the scroll each one's layer takes: the current area; every area reached
    // through seams — the areas joined to it, then the areas joined to those, as many seams out as the
    // layout's `seamDepth` allows — whose attached rectangle is in view, each once; and during a scroll
    // the next area, lined up with the opening being gone through. An area out of view is still passed
    // through, so an area beyond it that is in view is found. Each area is placed by the first chain of
    // seams that reaches it, the shortest. Each entry carries its place in this list and the list's
    // length, which set the depths its layers are drawn at (detail::spread).
    [[nodiscard]] std::vector<Shown> shown(const World& world) const {
        const Layout& here = world.layouts[static_cast<std::size_t>(layout_)];
        const retropp::LayerScroll mine = scroll(world);
        std::vector<Shown> result{Shown{.layout = layout_, .area = area_, .scroll = mine}};
        const auto add = [&](Place to, retropp::Vec2i origin) {
            for (const Shown& already : result) {
                if (already.layout == to.layout && already.area == to.area) {
                    return;
                }
            }
            result.push_back(Shown{.layout = to.layout,
                                   .area = to.area,
                                   .scroll = {.x = mine.x - origin.x, .y = mine.y - origin.y}});
        };
        const retropp::IntRect view{.x = camera_.position().x,
                                    .y = camera_.position().y,
                                    .width = here.view.size.width,
                                    .height = here.view.size.height};

        // Every area reached so far, with its top-left in the current area's pixels and how many seams
        // away it is, in the order reached: nearer areas first.
        struct Reached {
            Place place{};
            retropp::Vec2i origin{};
            std::uint32_t seams = 0;
        };
        std::vector<Reached> reached{Reached{.place = {.layout = layout_, .area = area_}}};
        for (std::size_t i = 0; i < reached.size(); ++i) {
            const Reached from = reached[i];
            if (here.seamDepth != 0 && from.seams >= here.seamDepth) {
                continue;
            }
            detail::eachSeamless(world, from.place.layout, from.place.area,
                                 [&](const Opening&, const detail::Link& link) {
                for (const Reached& already : reached) {
                    if (already.place == link.to) {
                        return;
                    }
                }
                const retropp::Vec2i origin{.x = from.origin.x + link.origin.x, .y = from.origin.y + link.origin.y};
                reached.push_back(Reached{.place = link.to, .origin = origin, .seams = from.seams + 1});
                if (detail::overlap(view, attached(world, link.to, origin))) {
                    add(link.to, origin);
                }
            });
        }
        if (const auto* scroll = std::get_if<Scrolling>(&transition_)) {
            add(scroll->to, scroll->origin);
        }
        for (std::size_t i = 0; i < result.size(); ++i) {
            result[i].position = static_cast<int>(i);
            result[i].count = static_cast<int>(result.size());
        }
        return result;
    }

    // How dark the screen is during a fade, 0 to 1, toward the layout's `fadeColor`; 0 at every other
    // time.
    [[nodiscard]] float fade(const World& world) const noexcept {
        const auto* fade = std::get_if<Fading>(&transition_);
        if (fade == nullptr) {
            return 0.0f;
        }
        const std::uint32_t half = world.layouts[static_cast<std::size_t>(layout_)].fadeTicks;
        if (half == 0) {
            return 0.0f;
        }
        const std::uint32_t from = fade->switched ? half - std::min(fade->elapsed, half) : std::min(fade->elapsed, half);
        return static_cast<float>(from) / static_cast<float>(half);
    }

private:
    // A scroll in progress: to which place, out through which wall, where that area's top-left sits in
    // this area's pixels, and how far along it is.
    struct Scrolling {
        Place to{};
        Side side = Side::None;
        retropp::Vec2i origin{};
        std::uint32_t elapsed = 0;
        int carried = 0;
    };

    // A fade in progress: to which place and which of its openings; how far along the half that is
    // running is, and whether the switch has been made.
    struct Fading {
        Place to{};
        int entrance = 0;
        std::uint32_t elapsed = 0;
        bool switched = false;
    };

    // The rectangle area `to` occupies in the current area's pixels, its top-left at `origin`.
    [[nodiscard]] static retropp::IntRect attached(const World& world, Place to, retropp::Vec2i origin) noexcept {
        const retropp::IntRect there = detail::bounds(world.layouts[static_cast<std::size_t>(to.layout)], to.area);
        return retropp::IntRect{.x = origin.x, .y = origin.y, .width = there.width, .height = there.height};
    }

    // The rectangle the law may show: the current area, extended along the axis of each seamless
    // opening's wall by the area attached there, so the camera follows straight across the seam.
    [[nodiscard]] retropp::IntRect lawBounds(const World& world) const noexcept {
        const retropp::IntRect mine = detail::bounds(world.layouts[static_cast<std::size_t>(layout_)], area_);
        int left = mine.x;
        int top = mine.y;
        int right = mine.x + mine.width;
        int bottom = mine.y + mine.height;
        detail::eachSeamless(world, layout_, area_, [&](const Opening& opening, const detail::Link& link) {
            const retropp::IntRect next = attached(world, link.to, link.origin);
            if (detail::runsAcross(opening.side)) {
                top = std::min(top, next.y);
                bottom = std::max(bottom, next.y + next.height);
            } else {
                left = std::min(left, next.x);
                right = std::max(right, next.x + next.width);
            }
        });
        return retropp::IntRect{.x = left, .y = top, .width = right - left, .height = bottom - top};
    }

    // Where the law puts the camera for `focus` in the current area.
    [[nodiscard]] retropp::Vec2i lawPlace(const World& world, retropp::Vec2i focus) const {
        const Layout& here = world.layouts[static_cast<std::size_t>(layout_)];
        return here.camera(lawBounds(world), here.view.size, focus);
    }

    // One axis of following: where the camera goes from `at` when the box has moved `step` and the
    // law wants it at `want`: with the step, toward `want` and stopping there, or staying at `at`.
    [[nodiscard]] static int pushed(int at, int want, int step) noexcept {
        const int gap = want - at;
        if (step == 0 || gap == 0 || (gap > 0) != (step > 0)) {
            return at;
        }
        return at + (step > 0 ? std::min(gap, step) : std::max(gap, step));
    }

    // Goes out through `exit`: starts its scroll or fade, or makes the seamless switch at once.
    [[nodiscard]] Step start(const World& world, const Opening& exit, retropp::IntRect box) {
        const detail::Link link = detail::link(world, layout_, area_, exit);
        if (exit.transition == Transition::Fade) {
            transition_ = Fading{.to = link.to, .entrance = link.entrance};
            inside_ = detail::spotHolding(world.layouts[static_cast<std::size_t>(layout_)], area_, detail::center(box));
            return Step{};
        }
        if (exit.transition == Transition::Seamless) {
            rebase(link.to, link.origin);
            focus_ = retropp::Vec2i{.x = detail::center(box).x - link.origin.x, .y = detail::center(box).y - link.origin.y};
            return Step{.move = {.x = -link.origin.x, .y = -link.origin.y}, .entered = link.to};
        }

        // The camera slides along the exit's axis until the next area's wall is at the edge of the
        // view; across that axis it holds its place, or with the layout's `scrollAligns` moves into the
        // next area when that area is at least as big as the view there.
        const Layout& here = world.layouts[static_cast<std::size_t>(layout_)];
        const retropp::IntRect next = attached(world, link.to, link.origin);
        const retropp::PixelSize view = here.view.size;
        retropp::Vec2i to = camera_.position();
        if (detail::runsAcross(exit.side)) {
            to.y = exit.side == Side::South ? next.y : next.y + next.height - view.height;
            if (here.scrollAligns && next.width >= view.width) {
                to.x = std::clamp(to.x, next.x, next.x + next.width - view.width);
            }
        } else {
            to.x = exit.side == Side::East ? next.x : next.x + next.width - view.width;
            if (here.scrollAligns && next.height >= view.height) {
                to.y = std::clamp(to.y, next.y, next.y + next.height - view.height);
            }
        }
        camera_.pan(to, here.scrollTicks);
        transition_ = Scrolling{.to = link.to, .side = exit.side, .origin = link.origin};
        inside_ = detail::spotHolding(here, area_, detail::center(box));
        return Step{};
    }

    // Makes `to` current, with the camera in its pixels: the same point on screen, `origin` away.
    // Following starts afresh on the next tick; a caller that knows where the box is sets `focus_` after.
    void rebase(Place to, retropp::Vec2i origin) noexcept {
        camera_.place({.x = camera_.position().x - origin.x, .y = camera_.position().y - origin.y});
        layout_ = to.layout;
        area_ = to.area;
        inside_ = std::nullopt;
        focus_ = std::nullopt;
        transition_ = std::monostate{};
    }

    [[nodiscard]] Step scrolling(const World& world, Scrolling& scroll, retropp::IntRect box) {
        const Layout& here = world.layouts[static_cast<std::size_t>(layout_)];
        ++scroll.elapsed;
        camera_.advance();
        const std::uint32_t ticks = here.scrollTicks == 0 ? 1 : here.scrollTicks;
        const int carriedNow = static_cast<int>(static_cast<std::int64_t>(here.carry) * scroll.elapsed / ticks);
        const retropp::Vec2i out = detail::outward(scroll.side);
        Step step{.move = {.x = out.x * (carriedNow - scroll.carried), .y = out.y * (carriedNow - scroll.carried)}};
        scroll.carried = carriedNow;
        if (scroll.elapsed >= ticks) {
            step.move.x -= scroll.origin.x;
            step.move.y -= scroll.origin.y;
            step.entered = scroll.to;
            rebase(scroll.to, scroll.origin);
            // Following goes on from here: the box is where this move puts it.
            focus_ = retropp::Vec2i{.x = detail::center(box).x + step.move.x, .y = detail::center(box).y + step.move.y};
        }
        return step;
    }

    [[nodiscard]] Step fading(const World& world, Fading& fade, retropp::IntRect box) {
        ++fade.elapsed;
        Step step{};
        if (!fade.switched && fade.elapsed >= world.layouts[static_cast<std::size_t>(layout_)].fadeTicks) {
            fade.switched = true;
            fade.elapsed = 0;
            const Layout& there = world.layouts[static_cast<std::size_t>(fade.to.layout)];
            const retropp::IntRect target = detail::arrival(there, fade.to.area, fade.entrance, box);
            step.move = {.x = target.x - box.x, .y = target.y - box.y};
            step.entered = fade.to;
            layout_ = fade.to.layout;
            area_ = fade.to.area;
            camera_.place(lawPlace(world, detail::center(target)));
            focus_ = detail::center(target);
            inside_ = detail::spotHolding(there, area_, detail::center(target));
        }
        if (fade.switched && fade.elapsed >= world.layouts[static_cast<std::size_t>(layout_)].fadeTicks) {
            transition_ = std::monostate{};
        }
        return step;
    }

    int layout_ = 0;
    int area_ = 0;
    CameraKit::Camera camera_;
    std::variant<std::monostate, Scrolling, Fading> transition_{};
    std::optional<int> inside_;             // the spot opening the followed box's center is in
    std::optional<retropp::Vec2i> focus_;   // the followed box's center last tick, in the current area's pixels

    friend bool detail::fading(const Camera& camera) noexcept;
};

[[nodiscard]] inline bool detail::fading(const Camera& camera) noexcept {
    return std::holds_alternative<Camera::Fading>(camera.transition_);
}

}  // namespace WorldKit
