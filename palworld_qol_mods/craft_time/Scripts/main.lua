local ui = require("aim_ui")
local eta = require("estimate")
local helpers = require("UEHelpers")
local state = eta.new()
local function inspect(model, _, player)
    local count = model:GetRemainCreateNum()
    if type(count) ~= "number" or count < 1 then return nil end
    local module = model:GetWorkeeModule()
    if not ui.valid(module) then return nil end
    local work = module:GetWorkProgress()
    if not ui.valid(work) then return nil end

    local read_ok, rate = pcall(function() return work:GetProgressRate() end)
    if not read_ok or not eta.valid_progress(rate) then
        local current, required = work.CurrentWorkAmount, work.RequiredWorkAmount
        if type(current) ~= "number" or type(required) ~= "number" or required <= 0 then
            return "Crafting\nProgress unavailable"
        end
        rate = current / required
    end
    if not eta.valid_progress(rate) then return "Crafting\nProgress unavailable" end

    local recipe = model:GetCurrentRecipeId():ToString()
    local key = table.concat({model:GetAddress(), work:GetAddress(), recipe, count}, ":")
    local gameplay = helpers.GetGameplayStatics()
    local now = gameplay:GetRealTimeSeconds(player)
    local seconds = state:sample(key, rate, now)
    local label = seconds and ("Est. current item: " .. eta.format(seconds)) or "Measuring / waiting for work"
    return string.format("Crafting  %d%%\n%s\nRemaining items: %d", math.floor(rate * 100), label, count)
end

ui.start("craft_time", "/Script/Pal.PalMapObjectConvertItemModel", 250, inspect,
    function() state:reset() end)

