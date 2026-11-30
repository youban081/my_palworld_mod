-- Optional discovery tool. NOT enabled or installed by the optimizer.
-- Run once on the game thread from an existing UE4SS Lua mod after world load.
-- This collects names only; no Actor ticks, inventory or simulation are changed.
-- Full object enumeration is expensive: never put this in a recurring callback.
local function capture_optimizer_candidates()
    local classes = {
        "PalBaseCamp", "PalBaseCampManager", "PalPlayerController",
        "PalMapObject", "PalFastTravelPoint"
    }
    for _, class_name in ipairs(classes) do
        -- Candidate names are search inputs, NOT verified Palworld API names.
        local ok, objects = pcall(FindAllOf, class_name)
        if ok and objects then
            print("[palworld_optimizer discovery] candidate " .. class_name .. ": " .. #objects)
            for i, object in ipairs(objects) do
                if i > 10 then break end
                if object:IsValid() then
                    print("[palworld_optimizer discovery] " .. object:GetFullName())
                end
            end
        end
    end
end
ExecuteInGameThread(capture_optimizer_candidates)
