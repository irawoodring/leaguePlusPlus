// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/script_scene.cpp
//
// Passes calls from the engine on to the scripts.

#include "script/script_scene.hpp"

#include <algorithm>

// For services.input, which is used in update().
#include "services/input.hpp"

namespace eng {

// Only store the settings. The real work begins in start().
//
// std::move saves a copy, because "f" and "level" are not needed after this. It
// would work without it as well. See the constructor in assets.cpp.
ScriptScene::ScriptScene(std::filesystem::path f, std::string level)
    : folder(std::move(f)), firstLevel(std::move(level)) {}

// "world" and "physics" are inherited from Scene, so we can simply use them.
void ScriptScene::start(Services& services) {
    // Now that we have the Services, we can create the scripts.
    scripts = std::make_unique<Scripts>(services, world, physics, background, folder);

    // If this fails, the player sees the error message, and can press R to try
    // again after it has been fixed.
    scripts->loadLevel(firstLevel);
}

void ScriptScene::update(Services& services, float dt) {
    // Handled here, not in Lua, so it still works when the scripts are broken.
    if (services.input.pressed("restart")) scripts->restartLevel();

    // Let every script take its turn.
    scripts->update(dt);
}
void ScriptScene::onContact(Services&, const Contact& contact) { scripts->onContact(contact); }

// The inspector asks for this. Only the scripts know what they remember.
std::vector<std::string> ScriptScene::describe(EntityId id) { return scripts->describe(id); }

// This runs after the world has been drawn, so the text ends up on top.
//
// One line of text for each entry in the HUD. A std::map keeps its entries in
// alphabetical order, so the lines always appear in the same order.
void ScriptScene::drawOverlay(Renderer& renderer) {
    // Start 16 pixels from the top, and move down 32 for each line.
    float y = 16;
    for (const auto& [slot, text] : scripts->hud()) {
        // The same text twice: a dark copy, slightly to one side, and then the
        // white one on top. That makes it readable on any background.
        renderer.drawText({18, y + 2}, text, 3, {0, 0, 0, 160});  // shadow
        renderer.drawText({16, y}, text, 3);
        y += 32;
    }

    // Then the text that has a place of its own.
    for (const auto& [slot, item] : scripts->texts()) {
        // The place is the middle of the text. So go back by half of its size,
        // to find the corner where the drawing begins. A letter is as high as
        // it is wide.
        const Vec2 size{Renderer::textWidth(item.text, item.size), Renderer::textWidth("x", item.size)};
        const Vec2 room = renderer.screenSize() - size;

        // Keep all of it on the screen. So a script can write x = 0 for "as far
        // to the left as possible". std::max comes last, so that a text which
        // is too long shows at least its beginning.
        const Vec2 corner{
            std::max(0.0f, std::min(item.place.x * renderer.screenSize().x - size.x / 2, room.x)),
            std::max(0.0f, std::min(item.place.y * renderer.screenSize().y - size.y / 2, room.y))};
        const float shadow = std::max(1.0f, item.size / 2);
        renderer.drawText(corner + Vec2{shadow, shadow}, item.text, item.size, {0, 0, 0, 160});
        renderer.drawText(corner, item.text, item.size, item.color);
    }

    // Show script errors in the game, where they cannot be missed. The first
    // line says what went wrong and where. The log has the full trace.
    const std::string error = scripts->error().substr(0, scripts->error().find('\n'));

    // Everything is fine, so there is no panel to draw.
    if (error.empty()) return;

    // Long messages must be split into lines. Work out how many letters fit
    // across the screen, and show at most six lines of them.
    const Vec2 screen = renderer.screenSize();
    const std::size_t perLine = static_cast<std::size_t>((screen.x - 32) / Renderer::textWidth("x", 2));

    // At most this many letters, however long the message is.
    const std::string message = error.substr(0, perLine * 6);

    // Dividing whole numbers drops the remainder, so we add one for the last,
    // shorter line.
    const float lines = static_cast<float>(1 + message.size() / perLine);
    const float height = 32 + lines * 20;

    // A red panel along the bottom.
    renderer.fillScreenRect({0, screen.y - height, screen.x, height}, {130, 20, 30, 235});

    // Start a little way inside the panel.
    float lineY = screen.y - height + 16;

    // substr(start, length) cuts out one piece of the text. Each turn moves on
    // by one full line, and 20 pixels down.
    for (std::size_t i = 0; i < message.size(); i += perLine, lineY += 20) {
        renderer.drawText({16, lineY}, message.substr(i, perLine));
    }
}

}  // namespace eng
