// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/inspector.cc
//
// Finds the entity under the mouse, and turns it into lines of text.

#include "core/inspector.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

// For the lowest possible int.
#include <limits>
#include <numbers>

namespace league {

// Returns a number as text, with two digits after the point.
//
// std::to_string() always writes six digits, which are hard to read when they
// change in every step. std::snprintf comes from C. It fills an array of
// letters, and "%.2f" means "a number with two digits after the point".
static std::string number(float value) {
    char text[64];

    // sizeof is the size of the array. snprintf never writes more than that.
    std::snprintf(text, sizeof(text), "%.2f", static_cast<double>(value));
    return text;
}

// Returns a position or a speed as text, such as "2.50, 3.00".
static std::string pair(Vec2 v) { return number(v.x) + ", " + number(v.y); }

// Returns the size of the box in which you can click an entity.
static Vec2 clickSize(const Entity& e) {
    Vec2 size{1, 1};

    // Something without a picture or a body cannot be seen. It still gets a box
    // of one metre, so that you can find it if you know where it is.
    if (e.sprite) size = {e.sprite->size.x * static_cast<float>(e.sprite->repeatX), e.sprite->size.y};
    else if (e.body) size = e.body->size;

    // Be generous with very small things, such as bullets.
    return {std::max(size.x, 0.4f), std::max(size.y, 0.4f)};
}

void Inspector::select(World& world, Vec2 place) {
    selected_ = 0;

    // Look at everything, and keep the one with the highest layer. Things that
    // cannot be seen come last, behind every picture.
    int highest = std::numeric_limits<int>::min();
    for (const Entity& e : world.entities()) {
        // How far is the click from the middle of the entity? If the entity is
        // turned, turn the click back by the same angle. Then we can pretend
        // that the box is upright, which makes the test below easy.
        const Vec2 offset = rotate(place - e.transform.position, -e.transform.rotation);
        const Vec2 half = clickSize(e) * 0.5f;
        if (std::abs(offset.x) > half.x || std::abs(offset.y) > half.y) continue;

        // ">=" and not ">", because on the same layer, later entities are drawn
        // on top of earlier ones. See drawSprites().
        const int layer = e.sprite ? e.sprite->layer : std::numeric_limits<int>::min();
        if (layer >= highest) {
            highest = layer;
            selected_ = e.id;
        }
    }
}

// Every component adds its own lines. If you add a component to the engine,
// describe it here too.
std::vector<std::string> Inspector::describe(Scene& scene) const {
    if (selected_ == 0) return {"Click something to inspect it"};

    // It may have been destroyed since it was chosen, for example by F3.
    Entity* e = scene.world().find(selected_);
    if (!e) return {"Entity " + std::to_string(selected_) + " is gone"};

    // What every entity has. \" is how to write a quotation mark inside a text.
    std::vector<std::string> lines;
    lines.push_back("ENTITY " + std::to_string(e->id));
    lines.push_back("tag: \"" + e->tag + "\"");
    lines.push_back("position: " + pair(e->transform.position));

    // People find degrees easier than radians.
    lines.push_back("rotation: " + number(e->transform.rotation * 180 / std::numbers::pi_v<float>) + " degrees");

    if (e->body) {
        // A small table, in the same order as the enum. The number behind an
        // enum value tells us which word to take.
        const char* const types[] = {"static", "kinematic", "dynamic"};
        lines.push_back("BODY: " + std::string(types[static_cast<int>(e->body->type)]) +
                        (e->body->sensor ? ", sensor" : ""));
        lines.push_back("size: " + pair(e->body->size));

        // Only things that can move have a speed, or stand on something.
        if (e->body->type != BodyType::Static)
            lines.push_back("velocity: " + pair(scene.physics().velocity(*e)));
        if (e->body->type == BodyType::Dynamic) {
            const auto ground = scene.physics().ground(*e);
            const Entity* below = ground ? scene.world().find(*ground) : nullptr;
            lines.push_back(below ? "standing on: " + std::to_string(below->id) + " \"" + below->tag + "\""
                                  : "standing on: nothing");
        }
    }

    if (e->sprite) {
        lines.push_back("SPRITE: layer " + std::to_string(e->sprite->layer));
        if (!e->sprite->playing.empty()) lines.push_back("animation: " + e->sprite->playing);
    }

    // The scene may know more. For a game in Lua, it adds the script's values.
    for (const std::string& line : scene.describe(selected_)) lines.push_back(line);
    return lines;
}

void Inspector::draw(Scene& scene, Renderer& renderer) const {
    const Color yellow{255, 220, 90, 255};

    // The panel is on the right, unless the entity is there. Then it goes to
    // the left, so that you can see both.
    bool panelOnLeft = false;
    if (const Entity* e = scene.world().find(selected_)) {
        panelOnLeft = scene.world().camera().toScreen(e->transform.position).x > renderer.screen_size().x / 2;

        // A frame around the entity, from corner to corner. drawBodies() does
        // it in the same way.
        const Vec2 half = clickSize(*e) * 0.5f;
        const auto at = [&](float x, float y) {
            return e->transform.position + rotate({x, y}, e->transform.rotation);
        };
        const Vec2 corners[] = {at(-half.x, -half.y), at(half.x, -half.y),
                                at(half.x, half.y), at(-half.x, half.y)};
        for (int i = 0; i < 4; ++i) renderer.drawLine(corners[i], corners[(i + 1) % 4], yellow);
    }

    // Everything has to fit on the screen. So cut off long lines, and leave out
    // the last ones if there are too many.
    constexpr size_t longestLine = 38;
    constexpr float lineHeight = 20;

    // Below the message that says "PAUSED".
    constexpr float top = 40;
    std::vector<std::string> lines = describe(scene);
    const auto room = static_cast<size_t>((renderer.screen_size().y - top - 16) / lineHeight);
    if (lines.size() > room) {
        // At least one line, even in a tiny window.
        lines.resize(std::max<size_t>(room, 1));
        lines.back() = "... and more";
    }

    // The panel is as wide as its longest line.
    float width = 0;
    for (std::string& line : lines) {
        if (line.size() > longestLine) line = line.substr(0, longestLine - 3) + "...";
        width = std::max(width, Renderer::textWidth(line, 2) + 16);
    }

    // First the dark background, and then the text on top of it.
    const float left = panelOnLeft ? 0 : renderer.screen_size().x - width;
    const float height = static_cast<float>(lines.size()) * lineHeight + 12;
    renderer.fillScreenRect({left, top, width, height}, {0, 0, 0, 200});
    float y = top + 8;
    for (const std::string& line : lines) {
        renderer.drawText({left + 8, y}, line, 2);
        y += lineHeight;
    }
}

}  // namespace league
