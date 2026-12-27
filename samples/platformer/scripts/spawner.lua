-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/scripts/spawner.lua
--
-- An invisible thing that creates other things.
--
-- Drops crates and balls: a small demonstration of Box2D.

-- Seconds between two drops, and how many to drop in all.
local Spawner = { interval = 0.4, limit = 40 }

function Spawner:start()
    -- How long until the next drop, and how many there have been.
    self.wait = 0
    self.dropped = 0
end

function Spawner:update(dt)
    -- A simple timer: take away the time that has passed, until none is left.
    self.wait = self.wait - dt
    if self.wait > 0 or self.dropped >= self.limit then return end
    self.wait = self.interval
    self.dropped = self.dropped + 1

    -- math.random() gives a number between 0 and 1. It is below 0.6 about 60
    -- times out of 100, so we get more crates than balls.
    local x, y = world.position(self.id)
    local kind = math.random() < 0.6 and "crate" or "ball"

    -- math.random(-30, 30) / 10 is between -3 and 3 metres to either side.
    world.spawn(kind, x + math.random(-30, 30) / 10, y)
end

return Spawner
