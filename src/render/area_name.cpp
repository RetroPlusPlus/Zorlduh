#include "render/area_name.h"

#include <string_view>

#include "TextKit/text.h"

#include "game/areas.h"
#include "render/layout.h"

namespace zorlduh {

LayerKit::Sprites AreaName(const GameState& state, const Assets& assets) {
    const WorldKit::Camera& camera = state.scene.camera();
    const std::string_view name = areaName(static_cast<Layout>(camera.layout()), camera.area());
    return TextKit::Text("area-name", name, {.x = 0, .y = 4}, assets.font,
                         {.shown = state.nameReveal.shown(), .align = TextKit::Align::Right,
                          .width = kPlayAreaWidth - 8});
}

}  // namespace zorlduh
