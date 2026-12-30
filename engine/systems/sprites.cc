// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/systems/sprites.cc
//
// Chooses the right picture, and the right place, for each sprite.

#include "systems/sprites.h"

// For std::max and the sort.
#include <algorithm>
#include <numbers>

namespace league {

// Scripts ask for "run" in every step while the player runs. If that started
// the animation again each time, it would never get past its first picture.
void playAnimation(Sprite& sprite, const std::string& name) {
    if (sprite.playing == name) return;

    // A new animation, which begins with its first picture.
    sprite.playing = name;
    sprite.time = 0;
}

// We only count the time here. currentFrame() turns it into a picture.
void animateSprites(World& world, float dt) {
    for (Entity& e : world.entities())

        // "e.sprite" is an optional. In an if, it counts as true when there is
        // one.
        if (e.sprite) e.sprite->time += dt;
}

// Returns the part of the image to draw right now.
//
// If there is no such animation, use the ordinary picture.
static Rect currentFrame(const Sprite& sprite) {
    const auto found = sprite.animations.find(sprite.playing);
    if (found == sprite.animations.end()) return sprite.source;

    // Example: after 0.5 seconds at 8 pictures a second, we are at number
    // 4. If there are only 4 pictures (numbers 0 to 3), "%" wraps that
    // back round to 0, and so the animation repeats for ever.
    //
    // static_cast<int> drops the fraction: 4.7 becomes 4.
    const Animation& a = found->second;
    Rect frame = a.firstFrame;

    // Step to the right by that many pictures.
    frame.x += frame.w * static_cast<float>(static_cast<int>(sprite.time * a.fps) % a.frames);

    // "frame" is a copy, so the animation itself has not been changed.
    return frame;
}

// Returns where to draw an entity, part of the way from its previous place to
// its current one. `alpha` runs from 0 (previous) to 1 (current).
//
// For example, a ball was at x = 1 in the last step, and is at x = 2 now. If
// the screen wants a picture half way between steps, we draw it at 1.5. Steps
// happen 60 times a second, but the screen may refresh at another rate. Drawing
// between the last two positions keeps movement smooth.
static Transform blend(const Entity& e, float alpha) {
    constexpr float pi = std::numbers::pi_v<float>;

    // Angles are awkward, because they go round in a circle. From 179 degrees
    // to -179 degrees is only a small turn of 2, although the numbers are 358
    // apart. std::remainder finds the small one.
    //
    // Take the short way round when the angle wraps from +pi to -pi.
    const float turn = std::remainder(e.transform.rotation - e.previous.rotation, 2 * pi);

    // The blended position, and then the blended angle.
    return {lerp(e.previous.position, e.transform.position, alpha),
            e.previous.rotation + turn * alpha};
}

// Entities are large, and they must stay in order of id. So we do not sort the
// entities themselves. We make a list of pointers to them, and sort that.
void drawSprites(World& world, Renderer& renderer, float alpha) {
    // Only entities with a picture go on the list.
    std::vector<const Entity*> visible;
    for (const Entity& e : world.entities())
        if (e.sprite) visible.push_back(&e);

    // Sort by layer, so that the background is drawn first, and the player
    // last, on top. The lambda tells the sort which number to compare.
    //
    // "Stable" keeps entities on the same layer in the order they were spawned.
    std::ranges::stable_sort(visible, {}, [](const Entity* e) { return e->sprite->layer; });

    // From here on, nothing is moved or added, so these pointers stay valid.
    for (const Entity* e : visible) {
        // Two short names, to keep the lines below readable.
        const Sprite& s = *e->sprite;
        const Transform t = blend(*e, alpha);

        // A floor that is ten tiles long is one entity, whose picture is drawn
        // ten times. This works out how far each copy is from the middle. For
        // three copies, that is -1, 0 and 1 times the width.
        for (int i = 0; i < s.repeatX; ++i) {
            const float offset = (static_cast<float>(i) - static_cast<float>(s.repeatX - 1) / 2) * s.size.x;

            // If the whole thing is turned, its copies must be turned with it.
            const Vec2 center = t.position + rotate({offset, 0}, t.rotation);

            // Draw the picture, or a plain coloured box if there is none.
            if (s.texture)
                renderer.drawTexture(*s.texture, currentFrame(s), center, s.size, t.rotation, s.flipX, s.tint);
            else
                renderer.fillBox(center, s.size, s.tint, t.rotation);
        }
    }
}

// What you see and what the physics uses are two different things. When
// something bumps into thin air, this shows you why. Press F1 in a game.
void drawBodies(World& world, Renderer& renderer, float alpha) {
    for (const Entity& e : world.entities()) {
        // No body means that there is nothing to show.
        if (!e.body) continue;

        // Yellow for sensors, and green for solid things.
        const Color color = e.body->sensor ? Color{255, 230, 80, 255} : Color{80, 255, 120, 255};

        // Use the same blended place as the sprite, so that the two line up.
        const Transform t = blend(e, alpha);
        const Vec2 half = e.body->size * 0.5f;

        // A small helper: takes a point measured from the middle of the body,
        // and turns it into a place in the world, allowing for the rotation.
        const auto at = [&](float x, float y) { return t.position + rotate({x, y}, t.rotation); };

        // Work out the four corners, going round in order.
        if (e.body->shape == BodyShape::Box) {
            // An ARRAY: a fixed list. We draw a line from each corner to the
            // next. After the last one, (i + 1) % 4 goes back to corner 0,
            // which closes the box.
            const Vec2 corners[] = {at(-half.x, -half.y), at(half.x, -half.y),
                                    at(half.x, half.y), at(-half.x, half.y)};
            for (int i = 0; i < 4; ++i) renderer.drawLine(corners[i], corners[(i + 1) % 4], color);
        } else {
            // A circle is a capsule with no straight part, so one piece of code
            // can draw both.
            const float middle =
                e.body->shape == BodyShape::Capsule ? std::max(0.0f, half.y - half.x) : 0.0f;

            // The top circle. If there is a straight part, then also the bottom
            // circle, and a line down each side.
            renderer.drawCircle(at(0, middle), half.x, color);
            if (middle > 0) {
                renderer.drawCircle(at(0, -middle), half.x, color);
                renderer.drawLine(at(-half.x, -middle), at(-half.x, middle), color);
                renderer.drawLine(at(half.x, -middle), at(half.x, middle), color);
            }
        }
    }
}

}  // namespace league
