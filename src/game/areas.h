// The game's layouts and areas: their names, and the world they make with their maps, art, layers and
// openings.
//
//     const WorldKit::World world = zorlduh::gameWorld(assets, kView, kAreaDepths, zorlduh::PlayerConfig(assets));
//     WorldKit::Camera camera{zorlduh::kStartLayout, zorlduh::kStartArea};
#pragma once

#include <cstdint>
#include <string_view>

#include "retropp/tilemap.h"

#include "CameraKit/camera.h"
#include "TopDownMovement/walker.h"
#include "WorldKit/area.h"

#include "assets/assets.h"

namespace zorlduh {

// Every layout, named. The values are the layouts' indices in the world, so an opening's destination
// is written as the layout's name. WorldKit::Layout, the module's type, is always written qualified.
enum Layout : std::uint8_t { Overworld, DungeonOne, SeamlessForest };

// Every overworld area, named. The values are the areas' indices in the overworld layout.
enum Area : std::uint8_t { Meadow, Lake, Field, Shrine, Cave };

// Every room of DungeonOne, named. The values are the rooms' indices in the dungeon layout.
enum Room : std::uint8_t { Entrance, Hall, WestWing, EastWing, Treasury };

// Every room of SeamlessForest, named. The values are the rooms' indices in the forest layout.
enum Woods : std::uint8_t { Edge, Glade, Thicket, Bower, Hollow, Brook, Clearing };

// The side of one map cell, in pixels.
inline constexpr int kCellSize = 8;

// The depths every area's layers and its actor slots are built at: the ground, what lies on it under
// the player's feet, the actors lying underfoot, the actors, and what hangs over them. Handed in by
// whoever owns the game's depth table, as the view is.
struct AreaDepths {
    std::int32_t ground = 0;
    std::int32_t underfoot = 0;
    std::int32_t underfootSlot = 0;
    std::int32_t actors = 0;
    std::int32_t overhead = 0;
};

// The names of the two actor slots every area has: kActorSlot, where the player and everything else that
// walks the world is drawn, sorted by their feet; and kUnderfootSlot, beneath it, for an actor walked
// over, such as the pressure plate.
inline constexpr std::string_view kActorSlot = "actors";
inline constexpr std::string_view kUnderfootSlot = "underfoot";

// The name of `area` in `layout`, in mixed case, as the HUD strip shows it: "Meadow", "West Wing",
// "Clearing". An index past the layout's last area, or a layout past the last, is an empty name.
[[nodiscard]] std::string_view areaName(Layout layout, int area) noexcept;

// The layout and area the game starts in.
inline constexpr Layout kStartLayout = Layout::Overworld;
inline constexpr Area kStartArea = Area::Meadow;

// The world: the overworld, one area per Area in that order; DungeonOne, one room per Room; and
// SeamlessForest, one room per Woods; each drawn through its own art, with the openings that join them.
// The meadow's east door scrolls into the lake, its south road scrolls into the field, and its cave
// mouth fades into the cave; the field's east door scrolls into the shrine, and its forest path south
// into the forest's edge; the lake's dungeon door fades into the dungeon's entrance, whose north door
// scrolls into the hall; the hall's west and east doors scroll into the wings, and its north wall is
// open along its whole length into the treasury, joined seamlessly. The forest's rooms are joined only
// seamlessly: the edge, the thicket, the hollow and the clearing to the glade's four walls, the bower
// to the thicket's east wall, and the brook to the hollow's east wall, two cells lower. Every opening
// has one leading back. Every area has a ground layer at `depths.ground`, the actor slot kUnderfootSlot
// at `depths.underfootSlot`, and the actor slot kActorSlot at `depths.actors`; the meadow has rock over
// its cave mouth and the forest's glade a band of canopy, both at `depths.overhead`, and the forest's edge
// a path at `depths.underfoot`.
//
// The world lists its actors: the hero, named kHeroName (actors.h), on the world at kPlayerStart in the
// start area and walked through `player`, so it goes anywhere; on each area every readable thing of
// signs() that stands in it, on its cell; and on the field the guarded gate's cast at its places
// (gate.h) — the guard, the pass chest, the coin chest, the plate, and the gate, each named. Validated
// before it is returned.
[[nodiscard]] WorldKit::World gameWorld(const Assets& assets, CameraKit::View view, const AreaDepths& depths,
                                        const TopDownMovement::WalkerConfig& player);

// How an overworld area's map values are drawn: each kind of cell from its terrain tile through the
// palette of its kind; doorways and stairs through the floor palette.
[[nodiscard]] retropp::TileCatalog OverworldArt(const Assets& assets);

// How the cave's map values are drawn: the same tiles, floor and stairs in stone gray and walls in the
// water's blue.
[[nodiscard]] retropp::TileCatalog CaveArt(const Assets& assets);

// How a dungeon room's map values are drawn: the same tiles, floor and doorways in stone gray, walls
// in the water's blue, and stairs in the floor's brown.
[[nodiscard]] retropp::TileCatalog DungeonArt(const Assets& assets);

// How the map of a layer over or under the player is drawn, from the overlay sheet: a canopy cell as
// leaves through the canopy palette, a path cell as trodden earth through the floor palette, a roof
// cell as rock through the wall palette, and every other cell as the slot that draws nothing.
[[nodiscard]] retropp::TileCatalog OverlayArt(const Assets& assets);

// How a forest room's map values are drawn, from the forest sheet: floor as grass and doorways as
// trodden grass through the grass palette, walls as trees through the leaf palette, water as a stream
// through the water palette. Stairs are the terrain sheet's, through the floor palette.
[[nodiscard]] retropp::TileCatalog ForestArt(const Assets& assets);

}  // namespace zorlduh
