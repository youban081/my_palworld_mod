local ui = require("aim_ui")
local inventory = require("inventory")

local function guid(value)
    if not value then return nil end
    local a, b, c, d = value.A, value.B, value.C, value.D
    if type(a) ~= "number" or type(b) ~= "number" or type(c) ~= "number" or type(d) ~= "number" then return nil end
    if a == 0 and b == 0 and c == 0 and d == 0 then return nil end
    return table.concat({a, b, c, d}, ":")
end

local function inspect(model, map_model, controller)
    local owner = guid(map_model:GetBuildPlayerUId_BP())
    if not owner or owner ~= guid(controller:GetPlayerUId()) then return nil end
    local module = model:GetItemContainerModule()
    if not ui.valid(module) then return "Chest\nInventory unavailable" end
    local container = module:GetContainer()
    if not ui.valid(container) then return "Chest\nInventory unavailable" end
    local slots = container:Num()
    if math.type(slots) ~= "integer" or slots <= 0 then return "Chest\nInventory unavailable" end
    return inventory.format(slots, function(index)
        local slot = container:Get(index)
        if not ui.valid(slot) or slot:IsEmpty() then return nil end
        return slot:GetItemId().StaticId:ToString(), slot:GetStackCount()
    end)
end

ui.start("chest_preview", "/Script/Pal.PalMapObjectItemChestModel", 300, inspect)

