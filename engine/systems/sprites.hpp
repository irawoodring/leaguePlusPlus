// sprites.hpp: draws and animates every entity that has a Sprite.
//
// This system has no memory of its own, so it does not
// need to be a class. A few plain functions are enough.
// Use the simplest thing that works!

#pragma once
#include "world/world.hpp"

namespace eng {

// Starts an animation by its name.
void playAnimation(Sprite& sprite, const std::string& name);  // no effect if already playing

// Moves every animation forward by dt seconds.
void animateSprites(World& world, float dt);

// Draws all the sprites, from the lowest layer to the highest.
//
// `alpha` says how far we are between the last step (0) and the next one (1).
void drawSprites(World& world, Renderer& renderer, float alpha);

// Outlines every physics body, so you can see what Box2D sees.
void drawBodies(World& world, Renderer& renderer, float alpha);

}  // namespace eng
