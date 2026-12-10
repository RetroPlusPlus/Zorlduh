// The things in the world that can be read, and where they stand: a sign, a rock with words cut into it.
// Each stands on one cell of an area, which its map marks solid. The world lists an actor on each one's
// cell (actors.h), read by pressing Interact while facing it.
#pragma once

#include <span>
#include <string_view>

#include "retropp/geometry.h"

#include "game/areas.h"

namespace zorlduh {

// What a readable thing is made of: the border its message is drawn in.
enum class Material { Wood, Stone };

// How a readable thing's message box opens and closes: grown from its middle, revealed through a
// rectangle growing from its middle, squashed to a line across its middle, faded, slid up from below
// the screen, or standing as it is.
enum class MessageStyle { Grow, Clip, Squash, Fade, Slide, Pop };

// A readable thing: where it stands, what it is made of, how its message box opens and closes, and what
// it says.
struct Sign {
    Layout layout;
    int area;              // an Area in the overworld, a Room in DungeonOne, a Woods in SeamlessForest
    retropp::Vec2i cell;   // the cell it stands on, in the area's cells
    Material material;
    MessageStyle style = MessageStyle::Grow;
    std::string_view text;
};

// Every readable thing in the world.
[[nodiscard]] std::span<const Sign> signs() noexcept;

}  // namespace zorlduh
