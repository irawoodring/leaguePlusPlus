-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/scripts/platform.lua
--
-- A platform that you can ride on.
--
-- Slides from side to side around the place where it was put.

-- Metres per second, and how many metres it goes to each side.
local Platform = { speed = 2, distance = 1.5 }

function Platform:start()
    -- Remember the middle. world.position gives x and y, but we only keep x.
    self.center = world.position(self.id)
    self.direction = 1
end

function Platform:update(dt)
    -- If it has gone too far to one side, send it to the other.
    local x = world.position(self.id)
    if x > self.center + self.distance then self.direction = -1 end
    if x < self.center - self.distance then self.direction = 1 end

    -- We set its speed, not its position. The physics then knows that it is
    -- moving, and can carry the things that stand on it.
    physics.set_velocity(self.id, self.direction * self.speed, 0)
end

return Platform
