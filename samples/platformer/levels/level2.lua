-- L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
-- File: samples/platformer/levels/level2.lua
--
-- A harder level.
--
-- The rules for drawing a level are explained in level1.lua.
--
-- IDEAS BEHIND THIS LEVEL
-- Good levels teach. Level 1 shows you each danger alone, in a safe place. This
-- one combines them:
-- - There are two slimes, and a platform above them. You can fight your way
--   through below, or go over the top and collect the coins.
-- - The wide gap has a moving platform. You can wait for it, or risk a long
--   jump.
-- - After the stairs, you can see the spikes before you have to jump. A danger
--   that nobody could have seen coming is not hard, but only annoying.
--
-- TRY IT
-- Add a hidden reward somewhere that is difficult to reach.
--
-- Each character is one tile, one metre across. Spaces are empty.

return {
    -- Where the flag leads to.
    next = "level3",

    -- The same symbols as in level 1. Each level has its own legend, so that
    -- you can choose different ones.
    legend = {
        ["#"] = "grass",
        ["="] = "dirt",
        ["P"] = "player",
        ["c"] = "coin",
        ["s"] = "slime",
        ["B"] = "crate",
        ["^"] = "spikes",
        ["m"] = "platform",
        ["F"] = "flag",
    },

    -- The map, with the sky at the top.
    rows = {
        "                                                                ",
        "                                                                ",
        "                                                                ",
        "                                                                ",
        "                                                                ",
        "                                                                ",
        "                                                                ",
        "             c      cccc                                        ",
        "                   ######        c          c                   ",
        "=                                                              =",
        "=       c                                  ###          B      =",
        "= P    ###            s    s     m      ######     ^^   B s  F =",
        "############   ################     ############################",
        "============   ================     ============================",
    },
}
