local root = assert(arg[1])
local function load(mod, name)
    return assert(loadfile(root .. "/" .. mod .. "/Scripts/" .. name .. ".lua"))()
end
local eta = load("craft_time", "estimate")
local state = eta.new()
assert(state:sample("a", 0, 10) == nil)
assert(state:sample("a", 0.1, 10.25) == nil)
assert(math.abs(state:sample("a", 0.2, 10.5) - 2) < 0.000001)
assert(state:sample("a", 0.2, 11.75) == nil)
assert(state:sample("b", 0.3, 12) == nil)
assert(state:sample("b", 0, 12.25) == nil)
assert(state:sample("b", 0/0, 12.5) == nil)
assert(eta.format(61) == "1 min 01 s")

local inventory = load("chest_preview", "inventory")
local names = {{"Wood", 2}, {"Stone", 4}, {"Wood", 6}, {"None", 1}}
assert(inventory.format(#names, function(i) return table.unpack(names[i + 1]) end)
    == "Chest contents\nStone x4\nWood x8")
assert(inventory.format(8, function() end) == "Chest contents\nEmpty")
assert(inventory.format(300, function(i)
    assert(i < 256)
    return tostring(i), 1
end):match("%+ 246 more types\nPartial inventory$"))

-- Load both complete entry points and verify registration against a minimal UE4SS surface.
local timers = {}
local player, target, standalone, rendered, visibility, now
local function object(fields)
    fields = fields or {}
    fields.IsValid = function() return true end
    return fields
end
local system = object({
    IsStandalone = function() return standalone end,
    LineTraceSingle = function(_, _, _, _, _, _, _, _, hit)
        hit.HitObjectHandle = {Actor = {Get = function() return target end}}
        return target ~= nil
    end
})
package.preload.UEHelpers = function()
    return {
        GetPlayerController = function() return player end,
        GetKismetSystemLibrary = function() return system end,
        GetGameplayStatics = function() return {GetRealTimeSeconds = function() return now end} end,
        GetKismetMathLibrary = function()
            return {GetForwardVector = function() end, Multiply_VectorInt = function() end,
                Add_VectorVector = function() end}
        end
    }
end
UnrealVersion = {IsBelow = function(_, major, minor) return major == 5 and minor == 4 end}
function StaticFindObject(path) return object({path = path}) end
function FText(value) return value end
function StaticConstructObject()
    return object({
        RemoveFromParent = function() end, AddToViewport = function() end,
        SetVisibility = function(_, state) visibility = state end,
        SetText = function(_, message) rendered = message end,
        AddChildToCanvas = function()
            return {SetAnchors = function() end, SetPosition = function() end, SetAutoSize = function() end}
        end
    })
end
function LoopInGameThreadWithDelay(ms, callback)
    timers[ms] = callback
    return ms
end
for _, mod in ipairs({"craft_time", "chest_preview"}) do
    local original = package.path
    package.path = root .. "/" .. mod .. "/Scripts/?.lua;" .. original
    package.loaded.aim_ui = nil
    load(mod, "main")
    package.path = original
end
assert(type(timers[250]) == "function" and type(timers[300]) == "function")
timers[250]()
timers[300]()
standalone = true
local uid = {A = 1, B = 0, C = 0, D = 0}
player = object({Pawn = object(), IsLocalController = function() return true end,
    GetAddress = function() return 1 end, GetPlayerUId = function() return uid end,
    PlayerCameraManager = object({GetCameraLocation = function() end, GetCameraRotation = function() end})})
local owner = uid
local chest_model = object({IsA = function() return true end,
    GetItemContainerModule = function()
        return object({GetContainer = function()
            return object({Num = function() return 1 end, Get = function()
                return object({IsEmpty = function() return false end,
                    GetItemId = function() return {StaticId = {ToString = function() return 'Wood' end}} end,
                    GetStackCount = function() return 5 end})
            end})
        end})
    end})
target = object({IsA = function() return true end, GetModel = function()
    return object({ConcreteModel = chest_model, GetBuildPlayerUId_BP = function() return owner end})
end})
timers[300]()
assert(rendered == "Chest contents\nWood x5" and visibility == 4)
owner = {A = 2, B = 0, C = 0, D = 0}
timers[300]()
assert(visibility == 1)
owner, standalone = uid, false
timers[300]()
assert(visibility == 1)
standalone = true
local rate = 0
local work = object({GetProgressRate = function() return rate end, GetAddress = function() return 2 end})
local craft_model = object({IsA = function() return true end, GetAddress = function() return 3 end,
    GetRemainCreateNum = function() return 4 end,
    GetCurrentRecipeId = function() return {ToString = function() return "TestRecipe" end} end,
    GetWorkeeModule = function() return object({GetWorkProgress = function() return work end}) end})
target = object({IsA = function() return true end, GetModel = function()
    return object({ConcreteModel = craft_model})
end})
now = 10; timers[250]()
assert(rendered:match("Measuring / waiting for work"))
now, rate = 10.25, 0.125; timers[250]()
now, rate = 10.5, 0.25; timers[250]()
assert(rendered == "Crafting  25%\nEst. current item: 2 s\nRemaining items: 4")
target = nil; timers[250]()
assert(visibility == 1)
print("Lua ETA, inventory and both entry points passed mocked checks")

