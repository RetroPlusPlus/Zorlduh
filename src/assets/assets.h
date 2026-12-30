// The game's art and maps: every sheet uploaded as an atlas, every palette uploaded from its palette
// image, and each area's tile and collision maps and the maps of its further layers, loaded once at
// startup and handed to whatever draws or reads them.
//
//     const zorlduh::Assets assets = zorlduh::loadAssets(renderer);
//
//     const TopDownMovement::WalkerConfig player{.walk = assets.playerWalk, ...};
//
// Every file under assets/ is written by tools/placeholder_art.py, and every one is baked into the
// executable, so the game ships as one file.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "retropp/atlas_manifest.h"
#include "retropp/image.h"
#include "retropp/palette.h"

#include "TextKit/font.h"
#include "TopDownMovement/walker.h"
#include "WindowKit/border.h"

namespace retropp {
class Renderer;
}

namespace zorlduh {

// The value of a cell in an area's tile map, assets/maps/<layout>/<area>/tiles.png. The values are
// spread across the 8-bit grayscale range so the map reads by eye: stairs are near black, floor is
// white.
enum class WorldCell : std::uint16_t {
    Stairs = 32,    // a way down or up: a spot opening
    Wall = 64,
    Rock = 96,      // a rock: solid, read from beside it
    Water = 128,
    Sign = 160,     // a sign: solid, read from beside it
    Doorway = 192,  // floor in a wall where an opening is
    Floor = 255,
};

// The value of a cell in an area's collision map, assets/maps/<layout>/<area>/collision.png: solid is
// black, open is white. Wall, water, signs and rocks are solid.
enum class CollisionCell : std::uint16_t {
    Solid = 0,
    Open = 255,
};

// The value of a cell in a map drawn over or under the player, assets/maps/<layout>/<area>/<layer>.png:
// None, where the layer draws nothing, is black, so a viewer shows only what the layer draws.
enum class OverlayCell : std::uint16_t {
    None = 0,
    Path = 96,    // a trodden path, under the player's feet
    Roof = 160,   // rock overhead
    Canopy = 255, // leaves overhead
};

// The slots of the terrain sheet: one 8×8 tile per WorldCell.
enum class TerrainTile : std::size_t {
    Floor = 0,
    Wall = 1,
    Water = 2,
    Doorway = 3,
    Stairs = 4,
    Sign = 5,
    Rock = 6,
};

// The slots of the forest sheet: one 8×8 tile each for the forest's ground, its walls, its water and
// its doorways.
enum class ForestTile : std::size_t {
    Grass = 0,
    Tree = 1,
    Stream = 2,
    Trodden = 3,
};

// The slots of the overlay sheet: one 8×8 tile per OverlayCell. Index 0 is the sheet's transparent
// index, so Nothing draws nothing and the gaps in the canopy show what is below.
enum class OverlayTile : std::size_t {
    Nothing = 0,
    Canopy = 1,
    Path = 2,
    Roof = 3,
};

// The animations of the player sheet and the guard sheet: one row of two walk frames per facing. A
// standing character shows frame 0 of its facing.
enum class PlayerWalk : std::size_t {
    Down = 0,
    Up = 1,
    Left = 2,
    Right = 3,
};

// The slots of the chest sheet: one 16×16 slot each.
enum class ChestLook : std::size_t {
    Shut = 0,
    Open = 1,
};

// The slots of the pressure plate's sheet: one 16×16 slot each.
enum class PlateLook : std::size_t {
    Up = 0,
    Pressed = 1,
};

// The slots of the gate's sheet: one 32×8 slot each, four cells across one.
enum class GateLook : std::size_t {
    Shut = 0,  // bars between the posts: the gate is solid
    Open = 1,  // the posts alone
};

// Which sheet a pose of the sword draws from: `Assets::sword`, the blade pointing up in a 16×16 frame, or
// `Assets::swordDiagonal`, the same blade turned 45° clockwise in a 24×24 frame. Quarter turns of the two
// give every way the sword points.
enum class SwordLook : std::size_t {
    Up = 0,        // pointing up, centered across its frame
    Diagonal = 1,  // pointing up and right
};

// The slots of the hearts sheet.
enum class Heart : std::size_t {
    Full = 0,
    Half = 1,
    Empty = 2,
};

// The characters of the glyph sheet, assets/gfx/hud/glyphs.png, in slot order: tools/placeholder_art.py
// draws the sheet in this order. Uppercase only; the font draws a lowercase letter with its uppercase
// glyph.
inline constexpr std::string_view kGlyphOrder = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'-:";

// Each palette is four colors, dark at entry 0 to light at entry 3, in the order of the gray levels a
// sheet shows in an image viewer. A sprite palette's entry 0 is its sheet's transparent index and is
// never drawn.
struct Palettes {
    retropp::PaletteId floor{};  // Floor and Doorway tiles
    retropp::PaletteId wall{};
    retropp::PaletteId water{};
    retropp::PaletteId grass{};   // the forest's ground and doorways
    retropp::PaletteId leaf{};    // the forest's trees
    retropp::PaletteId canopy{};  // leaves overhead; entry 0 is never drawn
    retropp::PaletteId player{};
    retropp::PaletteId enemy{};
    retropp::PaletteId sword{};
    retropp::PaletteId swish{};  // the swish: white at three opacities over a transparent entry 0
    retropp::PaletteId guard{};
    retropp::PaletteId chest{};
    retropp::PaletteId plate{};
    retropp::PaletteId gate{};
    retropp::PaletteId hearts{};
    retropp::PaletteId text{};    // the glyphs: white; entry 0 is never drawn
    retropp::PaletteId shadow{};  // the glyphs' shadow: black; entry 0 is never drawn
    retropp::PaletteId textDim{};       // a disabled menu item's glyphs: gray; entry 0 is never drawn
    retropp::PaletteId textSelected{};  // the menu item under the cursor's glyphs: gold; entry 0 is never drawn
    retropp::PaletteId woodBorder{};   // the wood border: outline and panel, wood, grain; entry 0 is never drawn
    retropp::PaletteId stoneBorder{};  // the stone border: outline and panel, stone, highlight; entry 0 is never drawn
    retropp::PaletteId plainBorder{};  // the menus' border: panel, line, arrow; entry 0 is never drawn
};

// The borders a window is drawn in, each its sheet through its palette.
struct Borders {
    WindowKit::Border wood;   // a sign's message
    WindowKit::Border stone;  // a rock's message
    WindowKit::Border plain;  // the menus'
};

// One area's maps: the same size, one WorldCell value per cell in `tiles` and one CollisionCell value
// per cell in `collision`.
struct AreaMaps {
    retropp::IndexGrid tiles;
    retropp::IndexGrid collision;
};

// The overworld's areas' maps, from assets/maps/overworld/<area>/.
struct OverworldMaps {
    AreaMaps meadow;                    // 20×16 cells: the start
    retropp::IndexGrid meadowOverhang;  // the meadow's size, OverlayCell values: rock over the cave mouth
    AreaMaps lake;                      // 40×16, with a pond and the dungeon door
    AreaMaps field;                     // 30×16
    AreaMaps shrine;                    // 12×10
    AreaMaps cave;                      // 12×10
};

// DungeonOne's rooms' maps, from assets/maps/dungeon-one/<room>/.
struct DungeonOneMaps {
    AreaMaps entrance;  // 20×16: the door back to the lake
    AreaMaps hall;      // 20×16: doors to the wings, open along its north wall to the treasury
    AreaMaps westWing;  // 12×10
    AreaMaps eastWing;  // 12×10
    AreaMaps treasury;  // 30×16: open along its south wall to the hall
};

// SeamlessForest's rooms' maps, from assets/maps/seamless-forest/<room>/.
struct SeamlessForestMaps {
    AreaMaps edge;                   // 20×16: the path up to the field, open along its east wall to the glade
    retropp::IndexGrid edgePath;     // the edge's size, OverlayCell values: a path from the north door to the glade
    AreaMaps glade;                  // 30×20: open in every wall
    retropp::IndexGrid gladeCanopy;  // the glade's size, OverlayCell values: a band of leaves across it
    AreaMaps thicket;                // 12×10: open along its south and east walls
    AreaMaps bower;                  // 16×10: open along its west wall
    AreaMaps hollow;                 // 20×8: open along both side walls
    AreaMaps brook;                  // 20×8: open along its west wall
    AreaMaps clearing;               // 20×16: open along its north wall
};

// Every area's maps, by layout.
struct AreaMapSet {
    OverworldMaps overworld;
    DungeonOneMaps dungeonOne;
    SeamlessForestMaps seamlessForest;
};

struct Assets {
    retropp::AtlasManifest terrain;  // Tileset of 8×8 tiles, slots in TerrainTile order
    retropp::AtlasManifest forest;   // Tileset of 8×8 tiles, slots in ForestTile order
    retropp::AtlasManifest overlay;  // Tileset of 8×8 tiles, slots in OverlayTile order
    retropp::AtlasManifest player;   // AnimationSeries of 16×16 frames, animations in PlayerWalk order
    TopDownMovement::DirectionalAnimations playerWalk;  // each facing's row of the player sheet, two
                                                        // frames of 8 ticks each, through the player palette
    retropp::AtlasManifest enemy;    // SingleAnimation: two 16×16 frames
    TopDownMovement::DirectionalAnimations enemyWalk;  // the enemy sheet's two frames of 8 ticks each,
                                                       // through the enemy palette, on every facing
    retropp::AtlasManifest sword;    // Tileset of one 16×16 slot: the blade pointing up
    retropp::AtlasManifest swordDiagonal;  // Tileset of one 24×24 slot: the upright blade turned 45°
    retropp::AtlasManifest swish;    // Tileset of three 24×24 slots: the swish's frames in the order they show
    retropp::AtlasManifest guard;    // AnimationSeries of 16×16 frames, animations in PlayerWalk order
    TopDownMovement::DirectionalAnimations guardWalk;  // each facing's row of the guard sheet, two
                                                       // frames of 8 ticks each, through the guard palette
    retropp::AtlasManifest chest;    // Tileset of 16×16 slots in ChestLook order
    retropp::AtlasManifest plate;    // Tileset of 16×16 slots in PlateLook order
    retropp::AtlasManifest gate;     // Tileset of 32×8 slots in GateLook order
    retropp::AtlasManifest hearts;   // SpriteSeries of 8×8 cells, slots in Heart order
    retropp::AtlasManifest glyphs;   // Tileset of 8×8 cells, one slot per character of kGlyphOrder
    retropp::AtlasManifest woodBorder;   // Tileset of 8×8 cells: the nine pieces in WindowKit::Piece
                                         // order, then the arrow
    retropp::AtlasManifest stoneBorder;  // the same, in stone
    retropp::AtlasManifest plainBorder;  // the same, a plain line: the menus'
    Palettes palettes;
    AreaMapSet areas;
    TextKit::Font font;              // the glyph sheet as kGlyphOrder, through the text palette with
                                     // the shadow palette beneath
    TextKit::Font dimFont;           // `font` through the dim text palette: a disabled menu item's
    TextKit::Font selectedFont;      // `font` through the selected text palette: the item under the cursor
    Borders borders;                 // each border sheet through its palette
};

// Uploads every sheet and palette to `renderer` and decodes every area's maps. Index 0 is transparent
// on the overlay, player, enemy, both sword, swish, guard, chest, plate, gate, hearts, glyph, and border
// sheets; the terrain and forest sheets have no transparent index. Throws std::runtime_error when a file
// cannot be decoded or uploaded.
[[nodiscard]] Assets loadAssets(retropp::Renderer& renderer);

}  // namespace zorlduh
