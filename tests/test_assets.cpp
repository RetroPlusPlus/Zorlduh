// The files under assets/: every one is baked into any binary that links the game's library; each
// sheet decodes to the size and carve the game loads it with and holds palette indices only; each
// palette image holds four colors; each area's maps are the same size, hold only world and collision
// ids, are ringed by wall except their doorways, and are solid exactly where the area is wall, water, a
// sign or a rock;
// each further layer's map is its area's size and holds overlay ids exactly where the layer draws. No
// renderer is needed.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <span>
#include <string>
#include <vector>

#include "retropp/asset_registry.h"
#include "retropp/atlas_manifest.h"
#include "retropp/geometry.h"
#include "retropp/image.h"
#include "retropp/palette.h"

#include "assets/assets.h"

namespace {

using retropp::AssetDimensions;
using retropp::ContentKind;
using retropp::ImageColorKind;
using retropp::LoadedImage;
using retropp::ReadOrder;
using zorlduh::CollisionCell;
using zorlduh::WorldCell;

LoadedImage decode(const std::string& relative) {
    return retropp::loadPng(std::string(ZORLDUH_ASSET_DIR) + "/" + relative);
}

std::size_t slotCount(const LoadedImage& sheet, AssetDimensions asset, ContentKind kind) {
    return retropp::sliceLayout({.width = sheet.width, .height = sheet.height}, asset, kind,
                                ReadOrder::LeftRightThenDown)
        .size();
}

// A sheet is palette indices 0-3 with no color of its own.
void expectIndicesOnly(const LoadedImage& sheet) {
    EXPECT_EQ(sheet.kind, ImageColorKind::Indexed);
    EXPECT_TRUE(sheet.palette.empty());
    ASSERT_FALSE(sheet.indices.empty());
    EXPECT_LE(*std::max_element(sheet.indices.begin(), sheet.indices.end()), 3);
}

std::uint16_t value(WorldCell cell) {
    return static_cast<std::uint16_t>(cell);
}

std::uint16_t value(CollisionCell cell) {
    return static_cast<std::uint16_t>(cell);
}

// Every area's maps, from the bytes baked into this binary, with the size each is drawn at.
struct AreaFiles {
    const char* name;
    retropp::IndexGrid tiles;
    retropp::IndexGrid collision;
    int width;
    int height;
};

std::vector<AreaFiles> areas() {
    std::vector<AreaFiles> all;
    all.push_back({"meadow", retropp::loadMapPng("assets/maps/overworld/meadow/tiles.png"),
                   retropp::loadMapPng("assets/maps/overworld/meadow/collision.png"), 20, 16});
    all.push_back({"lake", retropp::loadMapPng("assets/maps/overworld/lake/tiles.png"),
                   retropp::loadMapPng("assets/maps/overworld/lake/collision.png"), 40, 16});
    all.push_back({"field", retropp::loadMapPng("assets/maps/overworld/field/tiles.png"),
                   retropp::loadMapPng("assets/maps/overworld/field/collision.png"), 30, 16});
    all.push_back({"shrine", retropp::loadMapPng("assets/maps/overworld/shrine/tiles.png"),
                   retropp::loadMapPng("assets/maps/overworld/shrine/collision.png"), 12, 10});
    all.push_back({"cave", retropp::loadMapPng("assets/maps/overworld/cave/tiles.png"),
                   retropp::loadMapPng("assets/maps/overworld/cave/collision.png"), 12, 10});
    all.push_back({"entrance", retropp::loadMapPng("assets/maps/dungeon-one/entrance/tiles.png"),
                   retropp::loadMapPng("assets/maps/dungeon-one/entrance/collision.png"), 20, 16});
    all.push_back({"hall", retropp::loadMapPng("assets/maps/dungeon-one/hall/tiles.png"),
                   retropp::loadMapPng("assets/maps/dungeon-one/hall/collision.png"), 20, 16});
    all.push_back({"west-wing", retropp::loadMapPng("assets/maps/dungeon-one/west-wing/tiles.png"),
                   retropp::loadMapPng("assets/maps/dungeon-one/west-wing/collision.png"), 12, 10});
    all.push_back({"east-wing", retropp::loadMapPng("assets/maps/dungeon-one/east-wing/tiles.png"),
                   retropp::loadMapPng("assets/maps/dungeon-one/east-wing/collision.png"), 12, 10});
    all.push_back({"treasury", retropp::loadMapPng("assets/maps/dungeon-one/treasury/tiles.png"),
                   retropp::loadMapPng("assets/maps/dungeon-one/treasury/collision.png"), 30, 16});
    all.push_back({"edge", retropp::loadMapPng("assets/maps/seamless-forest/edge/tiles.png"),
                   retropp::loadMapPng("assets/maps/seamless-forest/edge/collision.png"), 20, 16});
    all.push_back({"glade", retropp::loadMapPng("assets/maps/seamless-forest/glade/tiles.png"),
                   retropp::loadMapPng("assets/maps/seamless-forest/glade/collision.png"), 30, 20});
    all.push_back({"thicket", retropp::loadMapPng("assets/maps/seamless-forest/thicket/tiles.png"),
                   retropp::loadMapPng("assets/maps/seamless-forest/thicket/collision.png"), 12, 10});
    all.push_back({"bower", retropp::loadMapPng("assets/maps/seamless-forest/bower/tiles.png"),
                   retropp::loadMapPng("assets/maps/seamless-forest/bower/collision.png"), 16, 10});
    all.push_back({"hollow", retropp::loadMapPng("assets/maps/seamless-forest/hollow/tiles.png"),
                   retropp::loadMapPng("assets/maps/seamless-forest/hollow/collision.png"), 20, 8});
    all.push_back({"brook", retropp::loadMapPng("assets/maps/seamless-forest/brook/tiles.png"),
                   retropp::loadMapPng("assets/maps/seamless-forest/brook/collision.png"), 20, 8});
    all.push_back({"clearing", retropp::loadMapPng("assets/maps/seamless-forest/clearing/tiles.png"),
                   retropp::loadMapPng("assets/maps/seamless-forest/clearing/collision.png"), 20, 16});
    return all;
}

// ── Baked into the binary ────────────────────────────────────────────────────────────────────

// loadAssets loads every file with the Embed policy, so each must be in the build's embedded set under
// its logical path, with the bytes of the file on disk.
TEST(Assets, EveryFileIsBakedIntoTheBinary) {
    const std::filesystem::path root(ZORLDUH_ASSET_DIR);
    int files = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
        if (!entry.is_regular_file() || entry.path().filename().string().starts_with(".")) {
            continue;
        }
        ++files;
        const std::string logical = "assets/" + entry.path().lexically_relative(root).generic_string();
        std::ifstream in(entry.path(), std::ios::binary);
        const std::vector<std::uint8_t> onDisk{std::istreambuf_iterator<char>(in), {}};
        const std::span<const std::uint8_t> baked = retropp::detail::findEmbeddedAsset(logical);
        EXPECT_TRUE(std::equal(baked.begin(), baked.end(), onDisk.begin(), onDisk.end())) << logical;
    }
    EXPECT_EQ(files, 100);
}

// ── Sheets ───────────────────────────────────────────────────────────────────────────────────

TEST(Assets, TerrainSheetIsOneTilePerWorldCell) {
    const LoadedImage sheet = decode("gfx/tiles/terrain.png");
    EXPECT_EQ(sheet.width, 56);
    EXPECT_EQ(sheet.height, 8);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 8, .height = 8}, ContentKind::Tileset),
              static_cast<std::size_t>(zorlduh::TerrainTile::Rock) + 1);
}

TEST(Assets, ForestSheetIsOneTilePerForestTile) {
    const LoadedImage sheet = decode("gfx/tiles/forest.png");
    EXPECT_EQ(sheet.width, 32);
    EXPECT_EQ(sheet.height, 8);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 8, .height = 8}, ContentKind::Tileset),
              static_cast<std::size_t>(zorlduh::ForestTile::Trodden) + 1);
}

// The overlay sheet's index 0 is its transparent index: the Nothing slot holds only index 0, the canopy
// has gaps of 0 the ground shows through, and the path and the roof have none.
TEST(Assets, OverlaySheetIsNothingThenCanopyPathAndRoof) {
    const LoadedImage sheet = decode("gfx/tiles/overlay.png");
    EXPECT_EQ(sheet.width, 32);
    EXPECT_EQ(sheet.height, 8);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 8, .height = 8}, ContentKind::Tileset),
              static_cast<std::size_t>(zorlduh::OverlayTile::Roof) + 1);
    const auto holes = [&](zorlduh::OverlayTile tile) {
        int count = 0;
        const int left = static_cast<int>(tile) * 8;
        for (int y = 0; y < 8; ++y) {
            for (int x = left; x < left + 8; ++x) {
                count += sheet.indices[static_cast<std::size_t>(y * sheet.width + x)] == 0 ? 1 : 0;
            }
        }
        return count;
    };
    EXPECT_EQ(holes(zorlduh::OverlayTile::Nothing), 64);
    EXPECT_GT(holes(zorlduh::OverlayTile::Canopy), 0);
    EXPECT_LT(holes(zorlduh::OverlayTile::Canopy), 16);
    EXPECT_EQ(holes(zorlduh::OverlayTile::Path), 0);
    EXPECT_EQ(holes(zorlduh::OverlayTile::Roof), 0);
}

TEST(Assets, PlayerSheetIsFourFacingsOfTwoWalkFrames) {
    const LoadedImage sheet = decode("gfx/sprites/player.png");
    EXPECT_EQ(sheet.width, 32);
    EXPECT_EQ(sheet.height, 64);
    expectIndicesOnly(sheet);
    const retropp::AtlasManifest manifest{
        .slots = retropp::sliceLayout({.width = sheet.width, .height = sheet.height},
                                      {.width = 16, .height = 16}, ContentKind::AnimationSeries,
                                      ReadOrder::LeftRightThenDown),
        .framesPerAnimation = 2,
        .kind = ContentKind::AnimationSeries,
    };
    EXPECT_EQ(manifest.animationCount(), static_cast<std::size_t>(zorlduh::PlayerWalk::Right) + 1);
}

TEST(Assets, GuardSheetIsFourFacingsOfTwoWalkFrames) {
    const LoadedImage sheet = decode("gfx/sprites/guard.png");
    EXPECT_EQ(sheet.width, 32);
    EXPECT_EQ(sheet.height, 64);
    expectIndicesOnly(sheet);
    const retropp::AtlasManifest manifest{
        .slots = retropp::sliceLayout({.width = sheet.width, .height = sheet.height},
                                      {.width = 16, .height = 16}, ContentKind::AnimationSeries,
                                      ReadOrder::LeftRightThenDown),
        .framesPerAnimation = 2,
        .kind = ContentKind::AnimationSeries,
    };
    EXPECT_EQ(manifest.animationCount(), static_cast<std::size_t>(zorlduh::PlayerWalk::Right) + 1);
}

// The chest's two looks differ: the open one shows its lid raised.
TEST(Assets, ChestSheetIsShutThenOpen) {
    const LoadedImage sheet = decode("gfx/sprites/chest.png");
    EXPECT_EQ(sheet.width, 32);
    EXPECT_EQ(sheet.height, 16);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 16, .height = 16}, ContentKind::Tileset),
              static_cast<std::size_t>(zorlduh::ChestLook::Open) + 1);
    // The top of the lid: row 4 when shut, row 1 when open.
    EXPECT_EQ(sheet.indices[static_cast<std::size_t>(1 * sheet.width + 8)], 0);
    EXPECT_EQ(sheet.indices[static_cast<std::size_t>(1 * sheet.width + 16 + 8)], 1);
}

// The plate up stands on a shadow row its pressed look lacks.
TEST(Assets, PlateSheetIsUpThenPressed) {
    const LoadedImage sheet = decode("gfx/sprites/plate.png");
    EXPECT_EQ(sheet.width, 32);
    EXPECT_EQ(sheet.height, 16);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 16, .height = 16}, ContentKind::Tileset),
              static_cast<std::size_t>(zorlduh::PlateLook::Pressed) + 1);
    EXPECT_EQ(sheet.indices[static_cast<std::size_t>(2 * sheet.width + 8)], 1);
    EXPECT_EQ(sheet.indices[static_cast<std::size_t>(2 * sheet.width + 16 + 8)], 0);
}

// The gate is four 8-pixel cells wide and one tall. Shut, bars stand between its posts; open, everything
// between the posts is index 0.
TEST(Assets, GateSheetIsShutThenOpenEachFourCellsByOne) {
    const LoadedImage sheet = decode("gfx/sprites/gate.png");
    EXPECT_EQ(sheet.width, 64);
    EXPECT_EQ(sheet.height, 8);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 32, .height = 8}, ContentKind::Tileset),
              static_cast<std::size_t>(zorlduh::GateLook::Open) + 1);
    const auto at = [&](int x, int y) { return sheet.indices[static_cast<std::size_t>(y * sheet.width + x)]; };
    int shutBetween = 0;
    int openBetween = 0;
    for (int y = 0; y < 8; ++y) {
        for (int x = 2; x < 30; ++x) {
            shutBetween += at(x, y) != 0 ? 1 : 0;
            openBetween += at(32 + x, y) != 0 ? 1 : 0;
        }
        EXPECT_NE(at(0, y), 0) << y;
        EXPECT_NE(at(32, y), 0) << y;
    }
    EXPECT_GT(shutBetween, 0);
    EXPECT_EQ(openBetween, 0);
}

TEST(Assets, EnemySheetIsTwoFrames) {
    const LoadedImage sheet = decode("gfx/sprites/enemy.png");
    EXPECT_EQ(sheet.width, 32);
    EXPECT_EQ(sheet.height, 16);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 16, .height = 16}, ContentKind::SingleAnimation), 2u);
}

TEST(Assets, SwordSheetIsTheUprightBlade) {
    const LoadedImage sheet = decode("gfx/sprites/sword.png");
    EXPECT_EQ(sheet.width, 16);
    EXPECT_EQ(sheet.height, 16);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 16, .height = 16}, ContentKind::Tileset), 1u);
    const auto drawn = [&](int x, int y) { return sheet.indices[static_cast<std::size_t>(y * sheet.width + x)] != 0; };
    // The tip in the middle of the top row, the pommel in the middle of the bottom one.
    EXPECT_TRUE(drawn(7, 0));
    EXPECT_TRUE(drawn(8, 15));
    EXPECT_FALSE(drawn(0, 0));
    EXPECT_FALSE(drawn(15, 0));
}

// The upright blade turned 45° clockwise about its center, in the 24×24 frame the turn needs: every pixel
// of the blade kept, the tip at the top right, the pommel at the bottom left.
TEST(Assets, SwordDiagonalSheetIsTheUprightBladeTurnedClockwise) {
    const LoadedImage sheet = decode("gfx/sprites/sword-diagonal.png");
    EXPECT_EQ(sheet.width, 24);
    EXPECT_EQ(sheet.height, 24);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 24, .height = 24}, ContentKind::Tileset), 1u);
    const auto at = [&](int x, int y) { return sheet.indices[static_cast<std::size_t>(y * sheet.width + x)]; };
    int counts[4] = {};
    for (int y = 0; y < 24; ++y) {
        for (int x = 0; x < 24; ++x) {
            ++counts[at(x, y)];
            if (at(x, y) != 0) {
                EXPECT_TRUE(x >= 5 && x <= 17 && y >= 6 && y <= 18) << x << "," << y;
            }
        }
    }
    EXPECT_EQ(counts[1] + counts[2] + counts[3], 64);
    EXPECT_EQ(counts[1], 38);
    EXPECT_EQ(counts[2], 18);
    EXPECT_EQ(counts[3], 8);
    // The tip, and the edge beneath it as on the upright blade's second row.
    EXPECT_NE(at(15, 6), 0);
    EXPECT_NE(at(16, 6), 0);
    EXPECT_NE(at(17, 6), 0);
    EXPECT_EQ(at(14, 7), 1);
    EXPECT_EQ(at(15, 7), 3);
    EXPECT_EQ(at(16, 7), 3);
    EXPECT_EQ(at(17, 7), 1);
    // The pommel.
    EXPECT_NE(at(7, 18), 0);
}

// The swish's three frames, each a band of a quarter circle round the hero's center for a hero facing
// down. For a pixel (px, py) of a frame, k1 = 2·px − 39 and k2 = 2·py − 7 are twice its center's offset
// from the hero's center and q = k1² + k2² four times its squared radius: frames 0 and 1 lie from radius
// 14.5 to 19.5, frame 0 only as far round as the diagonal, and frame 2 from 16 to 18.5.
TEST(Assets, SwishSheetIsThreeArcsRoundTheHero) {
    const LoadedImage sheet = decode("gfx/sprites/swish.png");
    EXPECT_EQ(sheet.width, 72);
    EXPECT_EQ(sheet.height, 24);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 24, .height = 24}, ContentKind::Tileset), 3u);

    struct Expected {
        int drawn, ofOne, ofTwo, ofThree;
        int left, right, top, bottom;
        int qFrom, qTo;
    };
    constexpr Expected kFrames[3] = {
        {.drawn = 69, .ofOne = 0, .ofTwo = 55, .ofThree = 14,
         .left = 1, .right = 9, .top = 4, .bottom = 17, .qFrom = 841, .qTo = 1521},
        {.drawn = 134, .ofOne = 0, .ofTwo = 118, .ofThree = 16,
         .left = 1, .right = 19, .top = 4, .bottom = 22, .qFrom = 841, .qTo = 1521},
        {.drawn = 62, .ofOne = 62, .ofTwo = 0, .ofThree = 0,
         .left = 2, .right = 19, .top = 4, .bottom = 21, .qFrom = 1024, .qTo = 1369},
    };
    for (int n = 0; n < 3; ++n) {
        const Expected& expected = kFrames[n];
        int counts[4] = {};
        int left = 24, right = -1, top = 24, bottom = -1;
        for (int py = 0; py < 24; ++py) {
            for (int px = 0; px < 24; ++px) {
                const int index = sheet.indices[static_cast<std::size_t>(py * sheet.width + 24 * n + px)];
                ++counts[index];
                if (index == 0) {
                    continue;
                }
                left = std::min(left, px);
                right = std::max(right, px);
                top = std::min(top, py);
                bottom = std::max(bottom, py);
                const int k1 = 2 * px - 39;
                const int k2 = 2 * py - 7;
                const int q = k1 * k1 + k2 * k2;
                EXPECT_LT(k1, 0) << n << ": " << px << "," << py;
                EXPECT_GT(k2, 0) << n << ": " << px << "," << py;
                EXPECT_GE(q, expected.qFrom) << n << ": " << px << "," << py;
                EXPECT_LT(q, expected.qTo) << n << ": " << px << "," << py;
                if (n == 0) {
                    EXPECT_LE(k2, -k1) << px << "," << py;
                }
            }
        }
        EXPECT_EQ(counts[1] + counts[2] + counts[3], expected.drawn) << n;
        EXPECT_EQ(counts[1], expected.ofOne) << n;
        EXPECT_EQ(counts[2], expected.ofTwo) << n;
        EXPECT_EQ(counts[3], expected.ofThree) << n;
        EXPECT_EQ(left, expected.left) << n;
        EXPECT_EQ(right, expected.right) << n;
        EXPECT_EQ(top, expected.top) << n;
        EXPECT_EQ(bottom, expected.bottom) << n;
    }
}

TEST(Assets, HeartsSheetIsFullHalfAndEmpty) {
    const LoadedImage sheet = decode("gfx/hud/hearts.png");
    EXPECT_EQ(sheet.width, 24);
    EXPECT_EQ(sheet.height, 8);
    expectIndicesOnly(sheet);
    EXPECT_EQ(slotCount(sheet, {.width = 8, .height = 8}, ContentKind::SpriteSeries),
              static_cast<std::size_t>(zorlduh::Heart::Empty) + 1);
}

TEST(Assets, TheGlyphOrderIsFortyThreeCharactersNoneTwice) {
    const std::string_view order = zorlduh::kGlyphOrder;
    EXPECT_EQ(order.size(), 43u);
    for (std::size_t i = 0; i < order.size(); ++i) {
        EXPECT_EQ(order.find(order[i]), i) << order[i];
    }
}

// The glyph sheet is 16 cells to a row and padded to a whole row; carved to kGlyphOrder's length it is
// one slot per character. Each glyph is drawn in index 3, no two alike, and each cell's right column
// and bottom row are index 0 so the shadow has room.
TEST(Assets, GlyphSheetIsOneDistinctGlyphPerCharacterWithRoomForItsShadow) {
    const LoadedImage sheet = decode("gfx/hud/glyphs.png");
    EXPECT_EQ(sheet.width, 128);
    EXPECT_EQ(sheet.height, 24);
    expectIndicesOnly(sheet);
    const std::vector<retropp::AssetSlot> slots =
        retropp::sliceLayout({.width = sheet.width, .height = sheet.height}, {.width = 8, .height = 8},
                             ContentKind::Tileset, ReadOrder::LeftRightThenDown,
                             static_cast<int>(zorlduh::kGlyphOrder.size()));
    ASSERT_EQ(slots.size(), zorlduh::kGlyphOrder.size());

    std::vector<std::vector<std::uint8_t>> cells;
    for (std::size_t n = 0; n < slots.size(); ++n) {
        const int left = static_cast<int>(n % 16) * 8;
        const int top = static_cast<int>(n / 16) * 8;
        std::vector<std::uint8_t> cell;
        for (int y = 0; y < 8; ++y) {
            for (int x = 0; x < 8; ++x) {
                const auto index = static_cast<std::uint8_t>(
                    sheet.indices[static_cast<std::size_t>((top + y) * sheet.width + left + x)]);
                cell.push_back(index);
                if (x == 7 || y == 7) {
                    EXPECT_EQ(index, 0) << zorlduh::kGlyphOrder[n] << " " << x << "," << y;
                }
            }
        }
        EXPECT_NE(std::find(cell.begin(), cell.end(), 3), cell.end()) << zorlduh::kGlyphOrder[n];
        EXPECT_EQ(std::find(cells.begin(), cells.end(), cell), cells.end()) << zorlduh::kGlyphOrder[n];
        cells.push_back(cell);
    }
}

// The menus' border: ten 8×8 slots three to a row, the nine pieces of a box and the arrow. Its line is
// index 2, one pixel in from the box's edge, around a panel of index 1, with no transparent pixel in a
// piece; the arrow is drawn in index 3.
TEST(Assets, PlainBorderSheetIsALineAroundAFlatPanelAndTheArrow) {
    const LoadedImage sheet = decode("gfx/hud/plain-border.png");
    EXPECT_EQ(sheet.width, 24);
    EXPECT_EQ(sheet.height, 32);
    expectIndicesOnly(sheet);
    const std::vector<retropp::AssetSlot> slots =
        retropp::sliceLayout({.width = sheet.width, .height = sheet.height}, {.width = 8, .height = 8},
                             ContentKind::Tileset, ReadOrder::LeftRightThenDown,
                             static_cast<int>(WindowKit::kArrowSlot) + 1);
    ASSERT_EQ(slots.size(), WindowKit::kArrowSlot + 1);
    const auto at = [&](int x, int y) { return sheet.indices[static_cast<std::size_t>(y * sheet.width + x)]; };
    // The whole box the nine pieces make, 24×24: the line one pixel in from each edge.
    for (int y = 0; y < 24; ++y) {
        for (int x = 0; x < 24; ++x) {
            const bool edge = x == 0 || x == 23 || y == 0 || y == 23;
            const bool line = !edge && (x == 1 || x == 22 || y == 1 || y == 22);
            EXPECT_EQ(at(x, y), line ? 2 : 1) << x << "," << y;
        }
    }
    int arrow = 0;
    for (int y = 24; y < 32; ++y) {
        for (int x = 0; x < 8; ++x) {
            EXPECT_TRUE(at(x, y) == 0 || at(x, y) == 3) << x << "," << y;
            arrow += at(x, y) == 3 ? 1 : 0;
        }
    }
    EXPECT_GT(arrow, 0);
}

TEST(Assets, SpriteSheetsAreTransparentAtTheirCorners) {
    for (const char* path : {"gfx/sprites/player.png", "gfx/sprites/enemy.png", "gfx/sprites/sword.png",
                             "gfx/sprites/sword-diagonal.png", "gfx/sprites/swish.png", "gfx/sprites/guard.png",
                             "gfx/sprites/chest.png", "gfx/sprites/plate.png", "gfx/hud/hearts.png"}) {
        const LoadedImage sheet = decode(path);
        EXPECT_EQ(sheet.indices.front(), 0) << path;
        EXPECT_EQ(sheet.indices.back(), 0) << path;
    }
}

// ── Palettes ─────────────────────────────────────────────────────────────────────────────────

TEST(Assets, TerrainPalettesAreFourOpaqueColors) {
    for (const char* path : {"palettes/tiles/floor.png", "palettes/tiles/wall.png", "palettes/tiles/water.png",
                             "palettes/tiles/grass.png", "palettes/tiles/leaf.png"}) {
        const std::vector<retropp::Rgba16> entries = retropp::slicePaletteImage(decode(path));
        ASSERT_EQ(entries.size(), 4u) << path;
        for (const retropp::Rgba16& entry : entries) {
            EXPECT_EQ(entry.a, 65535) << path;
        }
    }
}

// The palettes drawn through a sheet whose index 0 is transparent: the sprites, the HUD, the text and
// its shadow, and the canopy.
TEST(Assets, PalettesOfSheetsWithAHoleLeaveEntryZeroUndrawn) {
    for (const char* path : {"palettes/sprites/player.png", "palettes/sprites/enemy.png",
                             "palettes/sprites/sword.png", "palettes/sprites/guard.png",
                             "palettes/sprites/chest.png", "palettes/sprites/plate.png",
                             "palettes/sprites/gate.png", "palettes/hud/hearts.png", "palettes/hud/text.png",
                             "palettes/hud/shadow.png", "palettes/tiles/canopy.png",
                             "palettes/hud/wood-border.png", "palettes/hud/stone-border.png",
                             "palettes/hud/plain-border.png", "palettes/hud/text-dim.png",
                             "palettes/hud/text-selected.png"}) {
        const std::vector<retropp::Rgba16> entries = retropp::slicePaletteImage(decode(path));
        ASSERT_EQ(entries.size(), 4u) << path;
        EXPECT_EQ(entries[0].a, 0) << path;
        for (std::size_t i = 1; i < entries.size(); ++i) {
            EXPECT_EQ(entries[i].a, 65535) << path;
        }
    }
}

// The swish is white through every entry, and its entries blend: faint, half, and nearly solid.
TEST(Assets, SwishPaletteIsWhiteAtThreeOpacities) {
    const std::vector<retropp::Rgba16> entries = retropp::slicePaletteImage(decode("palettes/sprites/swish.png"));
    ASSERT_EQ(entries.size(), 4u);
    EXPECT_EQ(entries[0].a, 0);
    EXPECT_EQ(entries[1], (retropp::Rgba16{65535, 65535, 65535, 18504}));
    EXPECT_EQ(entries[2], (retropp::Rgba16{65535, 65535, 65535, 32896}));
    EXPECT_EQ(entries[3], (retropp::Rgba16{65535, 65535, 65535, 59624}));
}

// The glyphs are drawn in index 3: white through the text palette, black through the shadow's.
TEST(Assets, TheTextPaletteDrawsGlyphsWhiteAndTheShadowPaletteBlack) {
    const std::vector<retropp::Rgba16> text = retropp::slicePaletteImage(decode("palettes/hud/text.png"));
    ASSERT_EQ(text.size(), 4u);
    EXPECT_EQ(text[3], (retropp::Rgba16{65535, 65535, 65535, 65535}));
    const std::vector<retropp::Rgba16> shadow = retropp::slicePaletteImage(decode("palettes/hud/shadow.png"));
    ASSERT_EQ(shadow.size(), 4u);
    for (std::size_t i = 1; i < shadow.size(); ++i) {
        EXPECT_EQ(shadow[i], (retropp::Rgba16{0, 0, 0, 65535})) << i;
    }
}

// ── Maps ─────────────────────────────────────────────────────────────────────────────────────

TEST(Assets, EachAreasMapsAreItsSizeAndHoldOnlyWorldCells) {
    const std::vector<std::uint16_t> ids = {value(WorldCell::Stairs), value(WorldCell::Wall),
                                            value(WorldCell::Rock),   value(WorldCell::Water),
                                            value(WorldCell::Sign),   value(WorldCell::Doorway),
                                            value(WorldCell::Floor)};
    for (const AreaFiles& area : areas()) {
        EXPECT_EQ(area.tiles.width, area.width) << area.name;
        EXPECT_EQ(area.tiles.height, area.height) << area.name;
        EXPECT_EQ(area.collision.width, area.width) << area.name;
        EXPECT_EQ(area.collision.height, area.height) << area.name;
        for (const std::uint16_t cell : area.tiles.values) {
            EXPECT_NE(std::find(ids.begin(), ids.end(), cell), ids.end()) << area.name << " " << cell;
        }
    }
}

TEST(Assets, EachAreaIsRingedByWallExceptItsDoorways) {
    for (const AreaFiles& area : areas()) {
        for (int y = 0; y < area.height; ++y) {
            for (int x = 0; x < area.width; ++x) {
                const bool border = x == 0 || x == area.width - 1 || y == 0 || y == area.height - 1;
                const std::uint16_t cell = area.tiles.at(x, y);
                if (border) {
                    EXPECT_TRUE(cell == value(WorldCell::Wall) || cell == value(WorldCell::Doorway))
                        << area.name << " " << x << "," << y;
                } else {
                    EXPECT_NE(cell, value(WorldCell::Doorway)) << area.name << " " << x << "," << y;
                }
            }
        }
    }
}

TEST(Assets, TheMeadowHasItsDoorsRoadAndCaveMouthAndTheLakeItsPondAndDungeonDoor) {
    const std::vector<AreaFiles> all = areas();
    const retropp::IndexGrid& meadow = all[0].tiles;
    for (int y = 6; y <= 9; ++y) {
        EXPECT_EQ(meadow.at(19, y), value(WorldCell::Doorway));   // the east door
        EXPECT_EQ(all[1].tiles.at(0, y), value(WorldCell::Doorway));   // the lake's west door
    }
    EXPECT_EQ(meadow.at(19, 5), value(WorldCell::Wall));
    EXPECT_EQ(meadow.at(19, 10), value(WorldCell::Wall));
    for (int x = 8; x <= 11; ++x) {
        EXPECT_EQ(meadow.at(x, 15), value(WorldCell::Doorway));   // the south road
        EXPECT_EQ(all[2].tiles.at(x, 0), value(WorldCell::Doorway));   // the field's north road
    }
    EXPECT_EQ(meadow.at(12, 4), value(WorldCell::Stairs));   // the cave mouth
    EXPECT_EQ(meadow.at(13, 4), value(WorldCell::Stairs));
    EXPECT_EQ(meadow.at(5, 5), value(WorldCell::Floor));
    EXPECT_EQ(meadow.at(6, 4), value(WorldCell::Sign));         // the sign
    EXPECT_EQ(all[1].tiles.at(28, 2), value(WorldCell::Rock));  // the rock by the dungeon door
    EXPECT_EQ(all[1].tiles.at(20, 7), value(WorldCell::Water));   // the pond
    EXPECT_EQ(all[1].tiles.at(30, 2), value(WorldCell::Stairs));  // the dungeon door
    EXPECT_EQ(all[1].tiles.at(31, 2), value(WorldCell::Stairs));
    EXPECT_EQ(all[1].tiles.at(29, 2), value(WorldCell::Floor));
    EXPECT_EQ(all[4].tiles.at(5, 4), value(WorldCell::Stairs));   // the cave's way back up
}

TEST(Assets, TheDungeonsRoomsHaveTheirDoorsAndOpenWalls) {
    const std::vector<AreaFiles> all = areas();
    const retropp::IndexGrid& entrance = all[5].tiles;
    const retropp::IndexGrid& hall = all[6].tiles;
    const retropp::IndexGrid& treasury = all[9].tiles;
    EXPECT_EQ(entrance.at(9, 13), value(WorldCell::Stairs));    // the door back up to the lake
    EXPECT_EQ(entrance.at(10, 13), value(WorldCell::Stairs));
    for (int x = 8; x <= 11; ++x) {
        EXPECT_EQ(entrance.at(x, 0), value(WorldCell::Doorway));   // the entrance's north door
        EXPECT_EQ(hall.at(x, 15), value(WorldCell::Doorway));      // the hall's south door
    }
    for (int y = 6; y <= 9; ++y) {
        EXPECT_EQ(hall.at(0, y), value(WorldCell::Doorway));       // the hall's west door
        EXPECT_EQ(hall.at(19, y), value(WorldCell::Doorway));      // and east door
    }
    for (int y = 3; y <= 6; ++y) {
        EXPECT_EQ(all[7].tiles.at(11, y), value(WorldCell::Doorway));   // the west wing's east door
        EXPECT_EQ(all[8].tiles.at(0, y), value(WorldCell::Doorway));    // the east wing's west door
    }
    for (int x = 1; x <= 18; ++x) {
        EXPECT_EQ(hall.at(x, 0), value(WorldCell::Doorway));           // the hall's open north wall
        EXPECT_EQ(treasury.at(x + 5, 15), value(WorldCell::Doorway));  // the treasury's open south wall, centered
    }
    EXPECT_EQ(hall.at(0, 0), value(WorldCell::Wall));
    EXPECT_EQ(hall.at(19, 0), value(WorldCell::Wall));
    EXPECT_EQ(treasury.at(5, 15), value(WorldCell::Wall));
    EXPECT_EQ(treasury.at(24, 15), value(WorldCell::Wall));
}

// The field's forest path, and each forest room's open walls: whole edges where the hollow and the brook
// meet, a span short of the corners everywhere else.
TEST(Assets, TheForestsRoomsAreOpenAlongTheirSeamsAndTheFieldHasItsForestPath) {
    const std::vector<AreaFiles> all = areas();
    const retropp::IndexGrid& field = all[2].tiles;
    for (int x = 13; x <= 16; ++x) {
        EXPECT_EQ(field.at(x, 15), value(WorldCell::Doorway));   // the forest path
    }
    EXPECT_EQ(field.at(12, 15), value(WorldCell::Wall));
    EXPECT_EQ(field.at(17, 15), value(WorldCell::Wall));

    const retropp::IndexGrid& edge = all[10].tiles;
    const retropp::IndexGrid& glade = all[11].tiles;
    const retropp::IndexGrid& thicket = all[12].tiles;
    const retropp::IndexGrid& bower = all[13].tiles;
    const retropp::IndexGrid& hollow = all[14].tiles;
    const retropp::IndexGrid& brook = all[15].tiles;
    const retropp::IndexGrid& clearing = all[16].tiles;
    const auto open = [](const retropp::IndexGrid& map, int x, int y) { return map.at(x, y) == value(WorldCell::Doorway); };
    for (int x = 8; x <= 11; ++x) {
        EXPECT_TRUE(open(edge, x, 0)) << x;   // the path back up to the field
    }
    for (int y = 1; y <= 14; ++y) {
        EXPECT_TRUE(open(edge, 19, y)) << y;
    }
    for (int y = 3; y <= 16; ++y) {
        EXPECT_TRUE(open(glade, 0, y)) << y;
    }
    for (int x = 12; x <= 21; ++x) {
        EXPECT_TRUE(open(glade, x, 0)) << x;
    }
    for (int y = 8; y <= 15; ++y) {
        EXPECT_TRUE(open(glade, 29, y)) << y;
    }
    for (int x = 5; x <= 22; ++x) {
        EXPECT_TRUE(open(glade, x, 19)) << x;
    }
    for (int x = 1; x <= 10; ++x) {
        EXPECT_TRUE(open(thicket, x, 9)) << x;
    }
    for (int y = 1; y <= 8; ++y) {
        EXPECT_TRUE(open(thicket, 11, y)) << y;
        EXPECT_TRUE(open(bower, 0, y)) << y;
    }
    for (int y = 0; y <= 7; ++y) {
        EXPECT_TRUE(open(hollow, 0, y)) << y;   // whole edges, corners included
        EXPECT_TRUE(open(hollow, 19, y)) << y;
        EXPECT_TRUE(open(brook, 0, y)) << y;
    }
    for (int x = 1; x <= 18; ++x) {
        EXPECT_TRUE(open(clearing, x, 0)) << x;
    }
    EXPECT_EQ(edge.at(19, 0), value(WorldCell::Wall));
    EXPECT_EQ(edge.at(19, 15), value(WorldCell::Wall));
    EXPECT_EQ(glade.at(0, 0), value(WorldCell::Wall));
    EXPECT_EQ(glade.at(29, 19), value(WorldCell::Wall));
    EXPECT_EQ(thicket.at(11, 9), value(WorldCell::Wall));
    EXPECT_EQ(thicket.at(0, 9), value(WorldCell::Wall));
    EXPECT_EQ(bower.at(0, 9), value(WorldCell::Wall));
    EXPECT_EQ(clearing.at(0, 0), value(WorldCell::Wall));
    EXPECT_EQ(clearing.at(19, 0), value(WorldCell::Wall));
    EXPECT_EQ(brook.at(19, 0), value(WorldCell::Wall));
}

// Each further layer is drawn over a whole area, so its map is the area's size: the named OverlayCell in
// exactly the cells the layer covers, None everywhere else.
TEST(Assets, EachLayerMapIsItsAreasSizeAndDrawsExactlyItsCells) {
    using zorlduh::OverlayCell;
    struct LayerFile {
        const char* path;
        retropp::IndexGrid map;
        int width;
        int height;
        OverlayCell cell;
        bool (*covers)(int x, int y);
    };
    const std::vector<LayerFile> layers{
        {"overhang", retropp::loadMapPng("assets/maps/overworld/meadow/overhang.png"), 20, 16, OverlayCell::Roof,
         [](int x, int y) { return x >= 12 && x <= 13 && y >= 3 && y <= 4; }},
        {"path", retropp::loadMapPng("assets/maps/seamless-forest/edge/path.png"), 20, 16, OverlayCell::Path,
         [](int x, int y) { return (x >= 9 && x <= 10 && y >= 1 && y <= 7) || (x >= 9 && x <= 18 && y >= 7 && y <= 8); }},
        {"canopy", retropp::loadMapPng("assets/maps/seamless-forest/glade/canopy.png"), 30, 20, OverlayCell::Canopy,
         [](int x, int y) { return x >= 4 && x <= 25 && y >= 6 && y <= 9; }},
    };
    for (const LayerFile& layer : layers) {
        const retropp::IndexGrid& map = layer.map;
        ASSERT_EQ(map.width, layer.width) << layer.path;
        ASSERT_EQ(map.height, layer.height) << layer.path;
        for (int y = 0; y < map.height; ++y) {
            for (int x = 0; x < map.width; ++x) {
                const OverlayCell expected = layer.covers(x, y) ? layer.cell : OverlayCell::None;
                EXPECT_EQ(map.at(x, y), static_cast<std::uint16_t>(expected)) << layer.path << " " << x << "," << y;
            }
        }
    }
}

TEST(Assets, CollisionIsSolidExactlyWhereTheAreaIsWallWaterSignOrRock) {
    for (const AreaFiles& area : areas()) {
        for (int y = 0; y < area.height; ++y) {
            for (int x = 0; x < area.width; ++x) {
                const std::uint16_t cell = area.tiles.at(x, y);
                const bool solid = cell == value(WorldCell::Wall) || cell == value(WorldCell::Water) ||
                                   cell == value(WorldCell::Sign) || cell == value(WorldCell::Rock);
                EXPECT_EQ(area.collision.at(x, y), value(solid ? CollisionCell::Solid : CollisionCell::Open))
                    << area.name << " " << x << "," << y;
            }
        }
    }
}

}  // namespace
