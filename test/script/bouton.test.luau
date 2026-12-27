-- vise-mod-test.exe scripts --tests test/script --lib <VISE>/scripts/lib : the script alone, with a made-up atlas.
local T = require("vise_test")

T.test("no picture of the game yet: says nothing, draws nothing, no error", function()
    local got = 0
    vise.events.on("outfit_order:button", function() got += 1 end)
    vise.events.emit("outfit_order:command", { on = 1, x = 982, y = 971 })
    T.wait(2500)
    vise.events.emit("outfit_order:command", { on = 0, x = 982, y = 971 })
    T.wait(500)
    T.equal(got, 0)
end)
