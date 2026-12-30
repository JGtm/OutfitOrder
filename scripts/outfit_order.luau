--!nonstrict
-- Loadout Order: draws the game's own picture of the right stick being pressed, at the end of the command shown by
-- plugins\outfit_order.asi. VISE reads the picture from the game. Without this script the plugin draws a plain one.

local HEIGHT = 0.0254 -- of a round button, in heights of the screen (as in the pause menu)
local ICON = "btn_r3"

local icon: any = nil -- { u1, v1, u2, v2, width / height, height against a round button }
local shown = { on = false, x = 0, y = 0, at = -1 }
local wait, beat = 0, 0

local function number_of(p: any, name: string): number
    if type(p) == "table" then return tonumber(p[name]) or 0 end
    return tonumber(string.match(tostring(p), '"' .. name .. '"%s*:%s*([%d%.%-]+)')) or 0
end

vise.events.on("outfit_order:command", function(p)
    shown.on = number_of(p, "on") == 1
    shown.x, shown.y, shown.at = number_of(p, "x") / 1000, number_of(p, "y") / 1000, vise.time.clock()
end)

local function look()
    local g = vise.gameui
    if type(g) ~= "table" or type(g.game_atlas) ~= "function" or type(vise.ui.draw_game_atlas) ~= "function" then return end
    local ok, a = pcall(g.game_atlas)
    if not ok or type(a) ~= "table" or type(a.icons) ~= "table" then return end
    local r, round = a.icons[ICON], a.icons.btn_a
    if r == nil or round == nil then return end
    icon = { r[1] / a.width, r[2] / a.height, (r[1] + r[3]) / a.width, (r[2] + r[4]) / a.height, r[3] / r[4], r[4] / round[4] }
    vise.log(string.format("outfit_order: the game's picture of the stick is ready (%d x %d)", r[3], r[4]))
end

vise.on_tick(function(dt: number)
    wait -= dt
    if icon == nil and wait <= 0 then
        wait = 1
        look()
    end
    beat -= dt
    if icon ~= nil and beat <= 0 then
        beat = 1
        vise.events.emit("outfit_order:button", { ratio = icon[5] * icon[6] })
    end
end)

vise.ui.on_hud(function()
    if icon == nil or not shown.on or vise.time.clock() - shown.at > 0.5 then return end
    local w, h = vise.ui.viewport_size()
    local ih = h * HEIGHT * icon[6]
    local iw = ih * icon[5]
    vise.ui.draw_game_atlas(math.floor(w * shown.x - iw + 0.5), math.floor(h * shown.y - ih / 2 + 0.5), iw, ih,
        icon[1], icon[2], icon[3], icon[4], 1, 1, 1, 1)
end)
