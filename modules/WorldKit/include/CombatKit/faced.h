// Faced — a box for each way its owner faces, in the owner's pixels, relative to its top-left.
//
//     const CombatKit::Faced frame = retropp::IntRect{0, 0, 16, 16};   // the same box every way
//     const CombatKit::Faced sword = CombatKit::Faced::turned({0, 16, 16, 8}, {0, 0, 16, 16});
//     retropp::IntRect ahead = CombatKit::faced(sword, retropp::Dir::Left);   // {-8, 0, 8, 16}
//
// A body or a strike carries one, so a sword's reach turns with the hero. Every size is the caller's.
#pragma once

#include "retropp/geometry.h"
#include "retropp/input_actions.h"

namespace CombatKit {

namespace detail {

// `a / 2`, rounded toward negative infinity.
[[nodiscard]] constexpr int halfDown(int a) noexcept { return a >= 0 ? a / 2 : -((1 - a) / 2); }

}  // namespace detail

// Four boxes, one for each way the owner faces, each relative to the owner's top-left.
struct Faced {
    retropp::IntRect down{};
    retropp::IntRect up{};
    retropp::IntRect left{};
    retropp::IntRect right{};

    // Four empty boxes.
    constexpr Faced() noexcept = default;

    // `all` for every facing: a body that is the same box whichever way its owner faces.
    constexpr Faced(retropp::IntRect all) noexcept : down(all), up(all), left(all), right(all) {}

    // A box for each facing, in the order down, up, left, right.
    constexpr Faced(retropp::IntRect downBox, retropp::IntRect upBox, retropp::IntRect leftBox,
                    retropp::IntRect rightBox) noexcept
        : down(downBox), up(upBox), left(leftBox), right(rightBox) {}

    // `downBox` for facing down, and the other three that box turned about the center of `frame`: a half
    // turn for up, a quarter turn each way for left and right. A 16×8 box below a 16×16 frame turns into
    // a 16×8 box above it and an 8×16 box beside it on each side. A box off center keeps its side
    // relative to the owner: a box on the owner's right facing down is on its right facing every way.
    // Where a turn lands on a half pixel, the box moves up or left to the whole pixel.
    [[nodiscard]] static constexpr Faced turned(retropp::IntRect downBox, retropp::IntRect frame) noexcept {
        // Edges in half pixels, measured from the frame's center.
        const int centerX = 2 * frame.x + frame.width;
        const int centerY = 2 * frame.y + frame.height;
        const int x1 = 2 * downBox.x - centerX;
        const int x2 = 2 * (downBox.x + downBox.width) - centerX;
        const int y1 = 2 * downBox.y - centerY;
        const int y2 = 2 * (downBox.y + downBox.height) - centerY;
        const auto box = [&](int left, int right, int top, int bottom) {
            return retropp::IntRect{.x = detail::halfDown(left + centerX),
                                    .y = detail::halfDown(top + centerY),
                                    .width = (right - left) / 2,
                                    .height = (bottom - top) / 2};
        };
        return Faced{downBox, box(-x2, -x1, -y2, -y1), box(-y2, -y1, x1, x2), box(y1, y2, -x2, -x1)};
    }

    [[nodiscard]] constexpr bool operator==(const Faced&) const noexcept = default;
};

// The box of `boxes` for `facing`; Dir::None reads `down`.
[[nodiscard]] constexpr retropp::IntRect faced(const Faced& boxes, retropp::Dir facing) noexcept {
    switch (facing) {
        case retropp::Dir::Up: return boxes.up;
        case retropp::Dir::Left: return boxes.left;
        case retropp::Dir::Right: return boxes.right;
        case retropp::Dir::Down:
        case retropp::Dir::None:
        default: return boxes.down;
    }
}

}  // namespace CombatKit
