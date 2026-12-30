// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/script_scene.cc
//
// Passes calls from the engine on to the scripts.

#include "engine/script/script_scene.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "engine/math/vec2.h"
#include "engine/script/scripts.h"
#include "engine/services/input.h"
#include "engine/services/renderer.h"
#include "engine/services/services.h"
#include "engine/systems/physics.h"
#include "engine/world/entity.h"

namespace league {

// Only store the settings. The real work begins in start().
//
// std::move saves a copy, because "f" and "level" are not needed after this. It
// would work without it as well. See the constructor in assets.cc.
ScriptScene::ScriptScene(std::string f, std::string level)
    : folder_(std::move(f)), first_level_(std::move(level)) {}

// "*this" is the scene that we are in. The scripts work on its world.
void ScriptScene::Start(Services& services) {
  // Now that we have the Services, we can create the scripts.
  scripts_ = std::make_unique<Scripts>(services, *this, folder_);

  // If this fails, the player sees the error message, and can press R to try
  // again after it has been fixed.
  scripts_->LoadLevel(first_level_);
}

void ScriptScene::Update(Services& services, float dt) {
  // Handled here, not in Lua, so it still works when the scripts are broken.
  if (services.input.Pressed("restart")) {
    scripts_->RestartLevel();
  }

  // Let every script take its turn.
  scripts_->Update(dt);
}
void ScriptScene::OnContact(Services&, const Contact& contact) {
  scripts_->OnContact(contact);
}

// The inspector asks for this. Only the scripts know what they remember.
std::vector<std::string> ScriptScene::Describe(EntityId id) {
  return scripts_->Describe(id);
}

// This runs after the world has been drawn, so the text ends up on top.
//
// One line of text for each entry in the HUD. A std::map keeps its entries in
// alphabetical order, so the lines always appear in the same order.
void ScriptScene::DrawOverlay(Renderer& renderer) {
  // Start 16 pixels from the top, and move down 32 for each line.
  float y = 16;
  for (const auto& [slot, text] : scripts_->hud()) {
    // The same text twice: a dark copy, slightly to one side, and then the
    // white one on top. That makes it readable on any background.
    renderer.DrawText({18, y + 2}, text, 3, {0, 0, 0, 160});  // shadow
    renderer.DrawText({16, y}, text, 3);
    y += 32;
  }

  // Then the text that has a place of its own.
  for (const auto& [slot, item] : scripts_->texts()) {
    // The place is the middle of the text. So go back by half of its size,
    // to find the corner where the drawing begins. A letter is as high as
    // it is wide.
    const Vec2 size{Renderer::TextWidth(item.text, item.size),
                    Renderer::TextWidth("x", item.size)};
    const Vec2 room = renderer.screen_size() - size;

    // Keep all of it on the screen. So a script can write x = 0 for "as far
    // to the left as possible". std::max comes last, so that a text which
    // is too long shows at least its beginning.
    const Vec2 corner{
        std::max(0.0f,
                 std::min(item.place.x * renderer.screen_size().x - size.x / 2,
                          room.x)),
        std::max(0.0f,
                 std::min(item.place.y * renderer.screen_size().y - size.y / 2,
                          room.y))};
    const float shadow = std::max(1.0f, item.size / 2);
    renderer.DrawText(corner + Vec2{shadow, shadow}, item.text, item.size,
                      {0, 0, 0, 160});
    renderer.DrawText(corner, item.text, item.size, item.color);
  }

  // Show script errors in the game, where they cannot be missed. The first
  // line says what went wrong and where. The log has the full trace.
  const std::string error =
      scripts_->error().substr(0, scripts_->error().find('\n'));

  // Everything is fine, so there is no panel to draw.
  if (error.empty()) {
    return;
  }

  // Long messages must be split into lines. Work out how many letters fit
  // across the screen, and show at most six lines of them.
  const Vec2 screen = renderer.screen_size();
  const size_t per_line =
      static_cast<size_t>((screen.x - 32) / Renderer::TextWidth("x", 2));

  // At most this many letters, however long the message is.
  const std::string message = error.substr(0, per_line * 6);

  // Dividing whole numbers drops the remainder, so we add one for the last,
  // shorter line.
  const float lines = static_cast<float>(1 + message.size() / per_line);
  const float height = 32 + lines * 20;

  // A red panel along the bottom.
  renderer.FillScreenRect({0, screen.y - height, screen.x, height},
                          {130, 20, 30, 235});

  // Start a little way inside the panel.
  float line_y = screen.y - height + 16;

  // substr(start, length) cuts out one piece of the text. Each turn moves on
  // by one full line, and 20 pixels down.
  for (size_t i = 0; i < message.size(); i += per_line, line_y += 20) {
    renderer.DrawText({16, line_y}, message.substr(i, per_line));
  }
}

}  // namespace league
