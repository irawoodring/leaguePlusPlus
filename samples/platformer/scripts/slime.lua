-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/scripts/slime.lua
--
-- A simple enemy.
--
-- Walks back and forth. Turns round at walls and at the edges of platforms.

-- Every slime shares this speed, in metres per second.
local Slime = { speed = 2 }

function Slime:start()
    -- But each slime has a direction of its own: -1 is left, and 1 is right.
    self.direction = -1
end

function Slime:update(dt)
    -- Only look for a ledge when standing on something. While it falls, there
    -- is never any floor nearby.
    if physics.ground(self.id) then
        local x, y = world.position(self.id)
        -- Look straight down, just ahead of us. No floor there means a ledge.
        if not physics.raycast(x + self.direction * 0.6, y, 0, -1) then
            -- A minus sign turns -1 into 1, and 1 into -1.
            self.direction = -self.direction
        end
    end

    -- Set only the sideways speed, so that it can still fall.
    physics.set_velocity_x(self.id, self.direction * self.speed)

    -- The picture faces left, so mirror it when the slime walks to the right.
    world.flip(self.id, self.direction > 0)
end

function Slime:on_contact(other, nx, ny)
    -- nx is large when we hit something from the side, and small when we land
    -- on top of it. math.abs drops the minus sign.
    --
    -- The normal points away from what we hit, so walk that way.
    if math.abs(nx) > 0.5 then self.direction = nx > 0 and 1 or -1 end
end

return Slime
