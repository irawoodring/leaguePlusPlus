-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/scripts/player.lua
--
-- Everything that the player can do.
--
-- HOW A SCRIPT WORKS
-- The file makes a table, puts functions into it, and returns it. The engine
-- calls these functions at the right moment:
-- - start:       once, when the player appears
-- - update:      60 times a second
-- - on_contact:  when the player touches something
--
-- WHAT IS "self"? It is this particular player. Values that are kept in self,
-- such as self.start_x, are remembered from one step to the next. The colon in
-- "function Player:update" is what gives the function its self.
--
-- THINGS TO TRY
-- - Set speed to 15, and save.
-- - Set jump_speed to 20, and see how high you go.
-- - Add a second jump in mid-air.
--
-- Change these numbers while the game is running, then save the file.

local Player = {
    -- How fast we run, in metres per second.
    speed = 7,

    -- How fast we leave the ground. Gravity then slows us down again.
    jump_speed = 11.5,

    -- How quickly we speed up and stop. A small number feels like ice.
    acceleration = 60,
    coyote_time = 0.08,  -- how long after leaving a ledge you may still jump
}

-- Remembers where the player begins.
--
-- Lua functions can return two values. Here they are x and y. We keep them, so
-- that we can come back to this place after dying.
function Player:start()
    self.start_x, self.start_y = world.position(self.id)

    -- How many seconds ago we were last on the ground.
    self.since_ground = 0

    -- "game" is kept when the level changes. "a or b" gives a, unless a is nil.
    -- So this means "keep the number we have, or begin with 0".
    game.coins = game.coins or 0
    game.deaths = game.deaths or 0
    self:show_score()

    -- The second number is the volume. This runs again in every level, but
    -- music that is already playing simply carries on.
    audio.play_music("music.wav", 0.3)

    -- 1 means "go all the way there at once". See move_camera() below.
    self:move_camera(1)
end

-- Moves the player, according to the controls.
--
-- dt is the length of this step in seconds, which is always 1/60.
function Player:update(dt)
    self.just_died = false

    -- What are we standing on? This is nil when we are in the air.
    local ground = physics.ground(self.id)

    -- "a and b or c" is how Lua writes "if a then b, else c". On the ground
    -- this is zero, and in the air it counts up.
    self.since_ground = ground and 0 or self.since_ground + dt

    -- Aim for a speed relative to the ground, so moving platforms carry us.
    local ground_speed = ground and physics.velocity(ground) or 0

    -- -1 is left, 1 is right, and 0 is neither.
    local direction = input.axis("horizontal")

    -- The speed that we would like to have.
    local target = direction * self.speed + ground_speed

    -- This function returns two values, but we only ask for the first.
    local vx = physics.velocity(self.id)

    -- Move towards that speed, but not all at once. min and max together keep
    -- the change between two limits, one for each direction.
    local change = math.max(-self.acceleration * dt, math.min(self.acceleration * dt, target - vx))
    physics.set_velocity_x(self.id, vx + change)

    -- COYOTE TIME is named after the cartoon coyote, who runs off a cliff and
    -- only falls when he looks down. For a tiny moment after leaving a ledge,
    -- you may still jump. Players never notice it, but without it a game feels
    -- unfair.
    if input.pressed("jump") and self.since_ground < self.coyote_time then
        -- A jump is only a sudden upward speed. Gravity does the rest.
        physics.set_velocity_y(self.id, self.jump_speed)
        self.since_ground = self.coyote_time  -- no second jump in the air
        audio.play("jump.wav", 0.5)
    end

    -- "~=" means "is not equal to". Face the way that we are walking. If we
    -- stand still, keep looking the same way as before.
    if direction ~= 0 then world.flip(self.id, direction < 0) end

    -- Choose the animation that fits what we are doing.
    if not ground then
        world.animate(self.id, "jump")
    elseif direction ~= 0 then
        world.animate(self.id, "run")
    else
        world.animate(self.id, "idle")
    end

    -- The underscore is the usual name for a value that we do not need.
    -- Anything far below the level has fallen into a gap.
    local _, y = world.position(self.id)
    if y < -3 then self:die() end

    -- Glide after the player, instead of being fixed to them. It looks
    -- smoother.
    self:move_camera(math.min(1, 8 * dt))
end

-- Reacts to whatever the player has just touched.
--
-- nx, ny points from the other thing towards us. ny near 1 means we are on top.
function Player:on_contact(other, nx, ny)
    -- Touching two spikes in the same step must count as one death.
    if self.just_died then return end

    -- Find out what we have touched, and react to it.
    local tag = world.tag(other)
    if tag == "coin" then
        -- A coin: take it away, count it, and play a sound.
        world.destroy(other)
        game.coins = game.coins + 1
        audio.play("coin.wav", 0.5)
        self:show_score()
    elseif tag == "slime" then
        -- A slime: did we land on top, or walk into its side?
        if ny > 0.5 then
            world.destroy(other)

            -- Bounce off it, with a smaller jump.
            physics.set_velocity_y(self.id, self.jump_speed * 0.7)
            audio.play("stomp.wav", 0.6)
        else
            self:die()
        end
    elseif tag == "spikes" then
        self:die()

    -- The finish. The last level has no "next", so nothing happens there.
    elseif tag == "flag" and level.next then
        audio.play("win.wav", 0.5)
        game.load_level(level.next)
    end
end

-- Puts the player back at the start, standing still, and adds one to the
-- deaths.
function Player:die()
    self.just_died = true
    game.deaths = game.deaths + 1
    audio.play("hurt.wav", 0.6)
    physics.teleport(self.id, self.start_x, self.start_y)
    physics.set_velocity(self.id, 0, 0)
    self:show_score()
end

-- Shows the coins and deaths on the screen.
--
-- ".." joins pieces of text together. In Lua, it works with numbers as well.
function Player:show_score()
    hud.set("coins", "Coins " .. game.coins)
    hud.set("deaths", "Deaths " .. game.deaths)

    -- Some levels have a message for the player.
    if level.message then hud.set("message", level.message) end
end

-- Moves the camera towards the player. An amount of 1 jumps straight there, and
-- smaller values glide.
--
-- For example, with amount = 0.1, the camera covers a tenth of the distance in
-- every step. It moves fast when it is far away, and slows down as it arrives.
function Player:move_camera(amount)
    local x, y = world.position(self.id)
    -- Half of the 20 x 11.25 metre view, so we never show past the level's
    -- edge.
    x = math.max(10, math.min(level.width - 10, x))

    -- Level 1 is hardly taller than the screen, so there the camera hardly
    -- moves.
    y = math.max(5.625, math.min(math.max(5.625, level.height - 5.625), y))

    -- Where the camera is now, plus a part of the way to where it should be.
    local cx, cy = camera.position()
    camera.move(cx + (x - cx) * amount, cy + (y - cy) * amount)
end

-- Hand the table to the engine. If you forget this line, nothing works!
return Player
