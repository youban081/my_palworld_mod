-- Pure Lua. Only use server-owned snapshots with verified ownership and construction state.
local M = {}

local function usable_id(value)
    return type(value) == "string" and value ~= "" and value ~= "None"
end

function M.count(guild_id, target_base_id, bases, buildings)
    if not usable_id(guild_id) or not usable_id(target_base_id)
        or type(bases) ~= "table" or type(buildings) ~= "table" then return nil end

    local eligible = {}
    for _, base in ipairs(bases) do
        if base.guild_id == guild_id and base.active == true and usable_id(base.id) then
            eligible[base.id] = true
        end
    end
    if not eligible[target_base_id] then return nil end

    local seen, count = {}, {}
    for _, building in ipairs(buildings) do
        if building.guild_id == guild_id and eligible[building.base_id]
            and building.completed == true and building.exists == true
            and usable_id(building.id) and usable_id(building.kind) then
            local previous = seen[building.id]
            if previous and (previous.kind ~= building.kind or previous.base_id ~= building.base_id) then
                return nil -- inconsistent snapshot; do not grant progress
            end
            if not previous then
                seen[building.id] = building
                count[building.kind] = (count[building.kind] or 0) + 1
            end
        end
    end
    return count
end

-- Treat each mission independently and retain the native results for all
-- non-construction missions. Alternatives use the row names from one mission.
function M.check(guild_id, target_base_id, bases, buildings, missions)
    local counts = M.count(guild_id, target_base_id, bases, buildings)
    if not counts or type(missions) ~= "table" or #missions == 0 then return nil end
    local result = { all_complete = true, missions = {} }
    for i, mission in ipairs(missions) do
        local progress
        if mission.type == "build" then
            if math.type(mission.required) ~= "integer" or mission.required < 1
                or type(mission.kinds) ~= "table" or #mission.kinds == 0 then return nil end
            local counted, amount = {}, 0
            for _, kind in ipairs(mission.kinds) do
                if not usable_id(kind) then return nil end
                if not counted[kind] then
                    amount = amount + (counts[kind] or 0)
                    counted[kind] = true
                end
            end
            progress = { current = math.min(amount, mission.required), required = mission.required,
                complete = amount >= mission.required }
        else
            if type(mission.native_complete) ~= "boolean" then return nil end
            progress = { complete = mission.native_complete }
        end
        result.missions[i] = progress
        result.all_complete = result.all_complete and progress.complete
    end
    return result
end

return M

