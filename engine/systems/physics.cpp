// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/systems/physics.cpp
//
// The bridge between our entities and Box2D.
//
// Box2D is written in C, an older language than C++. You will notice its style:
// every name begins with b2, and it uses plain functions that take an id, such
// as b2Body_GetPosition(id), instead of classes.
//
// To make something in Box2D, you always do the same three things:
// - ask for a "definition", filled with sensible defaults
// - change the values you care about
// - pass it to a create function

#include "systems/physics.hpp"

#include <box2d/box2d.h>

#include <algorithm>

// For std::uintptr_t, a whole number that is large enough for an address.
#include <cstdint>

namespace eng {

// The category of everything that is not a sensor.
//
// Box2D sorts shapes into categories, one bit each. Rays look for solid shapes
// only: without this, a ray would stop at a coin.
constexpr std::uint64_t solidCategory = 1;
constexpr std::uint64_t sensorCategory = 2;

// Converts our vector into Box2D's own vector type.
static b2Vec2 toB2(Vec2 v) { return {v.x, v.y}; }

// Converts Box2D's vector back into ours. We write these conversions out, so
// that Box2D's types never leak into the rest of the engine.
static Vec2 fromB2(b2Vec2 v) { return {v.x, v.y}; }

// Packs an entity's id into a pointer, because Box2D lets us attach one pointer
// to each body. We store the id, and not a pointer to the entity, because
// entities move around in memory.
//
// A void* is a pointer to "something". Box2D stores it for us, and never looks
// at it. A pointer is really just a number (an address), so we may put our own
// number there instead. reinterpret_cast says "treat these bits as another
// type". It is powerful and easy to misuse, so we keep it in this one place.
static void* packId(EntityId id) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(id)); }

// Turns the pointer back into the id. It is the opposite of packId().
static EntityId unpackId(void* p) {
    return static_cast<EntityId>(reinterpret_cast<std::uintptr_t>(p));
}

// Returns the entity that a shape belongs to.
//
// In Box2D, a body is made of shapes, and collisions are between shapes. So to
// find our entity, we go from the shape, to its body, to the id stored there.
static EntityId entityOf(b2ShapeId shape) {
    return unpackId(b2Body_GetUserData(b2Shape_GetBody(shape)));
}

// The three things from the top of this file: define, adjust, create.
Physics::Physics(Vec2 gravity) {
    // Ask for the defaults, and then change only the gravity.
    b2WorldDef def = b2DefaultWorldDef();
    def.gravity = toB2(gravity);
    id = b2CreateWorld(&def);
}

// Destroying the world also destroys every body that is still in it.
Physics::~Physics() { b2DestroyWorld(id); }

// Converts our body type into Box2D's.
//
// This function has the same name as the one above, but takes another type. C++
// picks the right one by looking at what you pass. This is OVERLOADING.
static b2BodyType toB2(BodyType type) {
    // Our names on the left, and Box2D's on the right.
    switch (type) {
        case BodyType::Static: return b2_staticBody;
        case BodyType::Kinematic: return b2_kinematicBody;
        case BodyType::Dynamic: return b2_dynamicBody;
    }

    // We never get here, because every case is covered, but the compiler cannot
    // be sure of that.
    return b2_staticBody;
}

// Nothing to do if there is no Body part, or if it was created before.
void Physics::ensureBody(Entity& entity) {
    if (!entity.body || entity.body->handle.exists()) return;

    // The star takes the Body out of the optional. We use a reference to avoid
    // copying, and so that the lines below are shorter.
    const Body& body = *entity.body;

    // First the body: where it is, and how it moves.
    b2BodyDef def = b2DefaultBodyDef();
    def.type = toB2(body.type);

    // Where it begins.
    def.position = b2ToPos(toB2(entity.transform.position));
    def.rotation = b2MakeRot(entity.transform.rotation);

    // How it begins to move. "Linear" means along a line, not turning.
    def.linearVelocity = toB2(body.velocity);
    def.gravityScale = body.gravityScale;

    // In 2D, things can only turn like the hands of a clock. Locking that turn
    // keeps a character upright.
    def.motionLocks.angularZ = body.fixedRotation;

    // Remember whose body this is.
    def.userData = packId(entity.id);

    // Everything is set, so create it. "&def" passes the address of our
    // definition, which is how C passes large things without copying them.
    const b2BodyId bodyId = b2CreateBody(id, &def);

    // Then the shape: what it is made of. A body without one touches nothing.
    b2ShapeDef shape = b2DefaultShapeDef();

    // Box2D works out the weight from the density and the size.
    shape.density = body.density;
    shape.material.friction = body.friction;
    shape.material.restitution = body.bounce;

    // A sensor notices what overlaps it, but nothing bumps into it. Coins,
    // spikes and finishing lines are good examples.
    shape.isSensor = body.sensor;
    shape.filter.categoryBits = body.sensor ? sensorCategory : solidCategory;
    shape.enableSensorEvents = true;  // Box2D needs this on both shapes

    // Tell us when it touches something.
    shape.enableContactEvents = true;

    // Box2D wants half sizes and radii. The "f" in 0.5f makes it a float.
    const Vec2 half = body.size * 0.5f;

    // One of three shapes. Half a width and half a height describe a box.
    if (body.shape == BodyShape::Box) {
        const b2Polygon box = b2MakeBox(half.x, half.y);
        b2CreatePolygonShape(bodyId, &shape, &box);
    } else if (body.shape == BodyShape::Circle || half.y <= half.x) {
        // The circle's middle is at (0, 0) within the body. This is also used
        // for a capsule that is not tall enough to have a straight part.
        const b2Circle circle{{0, 0}, half.x};
        b2CreateCircleShape(bodyId, &shape, &circle);
    } else {
        // An upright capsule: rounded ends slide over the joins between tiles.
        const float middle = half.y - half.x;

        // A capsule is described by the middles of its two round ends, and a
        // radius.
        const b2Capsule capsule{{0, -middle}, {0, middle}, half.x};
        b2CreateCapsuleShape(bodyId, &shape, &capsule);
    }

    // From now on, the entity owns the body. When the entity goes, so does it.
    entity.body->handle = BodyHandle(bodyId);
}

// Entities that have been spawned since the last step get their bodies now.
void Physics::step(World& world, float dt) {
    for (Entity& e : world.entities())
        if (e.alive) ensureBody(e);

    // Box2D splits each step into smaller ones. In 1/60 of a second a fast
    // object can move quite far, and smaller steps catch more of what happens
    // on the way.
    constexpr int subSteps = 4;  // more is more accurate, but slower

    // This one line does all of the physics. Everything else in this file only
    // prepares for it, or passes on what came out of it.
    b2World_Step(id, dt, subSteps);

    // Now copy the results back, so that everything is drawn in its new place.
    //
    // Box2D lists only the bodies that moved, so resting crates cost nothing.
    const b2BodyEvents events = b2World_GetBodyEvents(id);
    for (int i = 0; i < events.moveCount; ++i) {
        // One body that has moved. The reference saves copying it.
        const b2BodyMoveEvent& move = events.moveEvents[i];

        // An entity may have been destroyed in the meantime, so check first.
        if (Entity* e = world.find(unpackId(move.userData))) {
            // The place, and the angle, as they are now.
            e->transform.position = fromB2(b2ToVec2(move.transform.p));
            e->transform.rotation = b2Rot_GetAngle(move.transform.q);
        }
    }
    collectContacts();
}

// clear() empties the vector, but keeps its memory for next time.
//
// Box2D's event lists last only until the next step, and refer to shapes that a
// game may destroy. Copying them into our own list first avoids both problems.
void Physics::collectContacts() {
    found.clear();

    // First, solid things that bumped into each other. Box2D gives us the start
    // of a list and its length, which is how lists are passed around in C.
    const b2ContactEvents touches = b2World_GetContactEvents(id);
    for (int i = 0; i < touches.beginCount; ++i) {
        // "Begin touch" is the moment when two things first meet.
        const b2ContactBeginTouchEvent& e = touches.beginEvents[i];
        if (!b2Shape_IsValid(e.shapeIdA) || !b2Shape_IsValid(e.shapeIdB)) continue;

        // Ask for the direction of the bump, if the contact still exists. A
        // MANIFOLD is Box2D's name for the details of how two shapes touch.
        Vec2 normal;
        if (b2Contact_IsValid(e.contactId))
            normal = fromB2(b2Contact_GetData(e.contactId).manifold.normal);

        // { ... } builds a Contact, with the values in the order of its
        // members.
        found.push_back({entityOf(e.shapeIdA), entityOf(e.shapeIdB), normal, false});
    }

    // Then sensors. The "visitor" is whatever moved into one. There is no bump,
    // so the normal stays (0, 0).
    const b2SensorEvents sensors = b2World_GetSensorEvents(id);
    for (int i = 0; i < sensors.beginCount; ++i) {
        const b2SensorBeginTouchEvent& e = sensors.beginEvents[i];
        if (!b2Shape_IsValid(e.sensorShapeId) || !b2Shape_IsValid(e.visitorShapeId)) continue;
        found.push_back({entityOf(e.sensorShapeId), entityOf(e.visitorShapeId), {}, true});
    }
}

// The next few functions all start the same way: leave if there is no body, and
// create it if it is new. So a script can spawn something and set its speed
// straight away, before the physics has ever seen it.
Vec2 Physics::velocity(Entity& entity) {
    if (!entity.body) return {};
    ensureBody(entity);

    // Ask Box2D, because it is the one that knows.
    return fromB2(b2Body_GetLinearVelocity(entity.body->handle.get()));
}

// The most common way for a game to move something.
void Physics::setVelocity(Entity& entity, Vec2 velocity) {
    if (!entity.body) return;
    ensureBody(entity);

    // Friction and gravity still act on it from the next step onwards.
    b2Body_SetLinearVelocity(entity.body->handle.get(), toB2(velocity));
}

// "true" wakes the body up, if it was asleep.
void Physics::impulse(Entity& entity, Vec2 impulse) {
    if (!entity.body) return;
    ensureBody(entity);
    b2Body_ApplyLinearImpulseToCenter(entity.body->handle.get(), toB2(impulse), true);
}

// We change our own Transform as well, because Box2D only reports the new place
// after its next step.
void Physics::teleport(Entity& entity, Vec2 position) {
    // First our own copy...
    entity.transform.position = position;
    entity.previous = entity.transform;  // do not draw it sliding there
    if (!entity.body) return;
    ensureBody(entity);

    // ...and then the real one. It keeps the angle that it had.
    const b2BodyId body = entity.body->handle.get();
    b2Body_SetTransform(body, b2ToPos(toB2(position)), b2Body_GetRotation(body));
    // Box2D stops simulating bodies that have come to rest. Wake this one, or
    // it would hang in the air at its new position.
    b2Body_SetAwake(body, true);
}

// Go through everything that touches this entity, and look for something that
// is underneath it.
std::optional<EntityId> Physics::ground(Entity& entity) {
    if (!entity.body) return std::nullopt;
    ensureBody(entity);

    // The Box2D id is needed for all the questions below.
    const b2BodyId body = entity.body->handle.get();

    // Box2D fills in a list that we provide. So first we ask how long it might
    // be, make a vector of that size, and pass its address (data()) to Box2D.
    std::vector<b2ContactData> contacts(static_cast<std::size_t>(b2Body_GetContactCapacity(body)));
    const int count = b2Body_GetContactData(body, contacts.data(), static_cast<int>(contacts.size()));

    // "count" is how many contacts there really are, which may be fewer than
    // the space we made for them.
    for (int i = 0; i < count; ++i) {
        const b2ContactData& c = contacts[static_cast<std::size_t>(i)];

        // Box2D calls the two shapes A and B, in no particular order. Work out
        // which one we are.
        const bool weAreA = entityOf(c.shapeIdA) == entity.id;
        // Make the normal point from the other body towards us.
        const float up = weAreA ? -c.manifold.normal.y : c.manifold.normal.y;

        // A flat floor gives up = 1, a wall gives 0, and a ceiling gives -1.
        // With 0.7, gentle slopes count as ground, but steep ones do not.
        if (c.manifold.pointCount > 0 && up > 0.7f)  // slopes up to 45 degrees

            // Found it. Return the other one, not ourselves.
            return entityOf(weAreA ? c.shapeIdB : c.shapeIdA);
    }

    // We looked at everything, and found nothing underneath: we are in the air.
    return std::nullopt;
}

// The MASK says which categories the ray can hit.
std::optional<RayHit> Physics::raycast(Vec2 from, Vec2 ray) const {
    // A QUERY is a question that we ask the physics world.
    b2QueryFilter filter = b2DefaultQueryFilter();
    filter.maskBits = solidCategory;
    const b2RayResult hit = b2World_CastRayClosest(id, b2ToPos(toB2(from)), toB2(ray), filter);

    // The light shone into empty space.
    if (!hit.hit) return std::nullopt;

    // Pack the answer into our own type.
    return RayHit{entityOf(hit.shapeId), fromB2(b2ToVec2(hit.point)), fromB2(hit.normal)};
}

}  // namespace eng
