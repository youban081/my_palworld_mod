-- UE4SS runtime diagnostics. The native upgrade decision is not modified.
local tag = "[shared_base_upgrade] "
local hooks, observed, candidates = {}, {}, {}

local function log(message)
    print(tag .. message)
end
local function valid(obj)
    return obj ~= nil and obj:IsValid()
end
local function reflected_properties(object)
    local fields = {}
    object:ForEachProperty(function(property)
        fields[#fields + 1] = property:GetFullName()
    end)
    table.sort(fields)
    return table.concat(fields, "; ")
end

local function describe(name, extra)
    local object = StaticFindObject("/Script/Pal." .. name)
    if not valid(object) then log(name .. " unavailable"); return end
    log(name .. " fields: " .. reflected_properties(object))
    if not extra then return end
    object:ForEachFunction(function(fn)
        local short = fn:GetFName():ToString()
        if extra(short) then
            log(name .. ":" .. short .. " params: " .. reflected_properties(fn))
        end
        local lower = short:lower()
        if (name == "PalBaseCampTaskChecker" and lower:find("check", 1, true)) or
            ((name == "PalNetworkBaseCampComponent" or name == "PalBaseCampModel") and
            (lower:find("levelup", 1, true) or lower:find("upgrade", 1, true) or
                lower:find("updatelevel", 1, true))) then
            if not lower:find("delegate", 1, true) and #candidates < 12 then
                candidates[#candidates + 1] = "/Script/Pal." .. name .. ":" .. short
            end
        end
    end)
end

local function interesting(name)
    name = name:lower()
    return name:find("task", 1, true) or name:find("level", 1, true)
        or name:find("basecamp", 1, true) or name:find("build", 1, true)
        or name:find("model", 1, true)
end

local function monitor(path)
    if not valid(StaticFindObject(path)) then log(path .. " unavailable"); return end
    local ok, before, after = pcall(RegisterHook, path, function()
        -- Only store the call name, never request arguments, IDs or player data.
        if not observed[path] then
            observed[path] = true
            log("observed " .. path)
        end
    end)
    if ok then hooks[#hooks + 1] = {path, before, after}
    else log("could not observe " .. path .. ": " .. tostring(before)) end
end

local function probe()
    for _, name in ipairs({"PalBaseCampTaskChecker", "PalUIBaseCampTaskBase",
        "PalBaseCampModel", "PalBaseCampManager", "PalNetworkBaseCampComponent",
        "PalMapObjectManager", "PalMapObjectModel", "PalBaseCampMapObjectCollection"}) do
        local ok, err = pcall(describe, name, interesting)
        if not ok then log("could not read " .. name .. ": " .. tostring(err)) end
    end
    for _, name in ipairs({"PalBaseCampTaskCheckedData", "PalBaseCampTaskDataSet_TableRow",
        "PalBaseCampTaskData_BuildObject"}) do
        local ok, err = pcall(describe, name)
        if not ok then log("could not read " .. name .. ": " .. tostring(err)) end
    end
    monitor("/Script/Pal.PalUIBaseCampTaskBase:CheckTask")
    monitor("/Script/Pal.PalUIBaseCampTaskBase:TryBaseCampLevelUp")
    for _, path in ipairs(candidates) do monitor(path) end
    log("diagnostics ready; native upgrade logic unchanged")
end

if ModRef then
    ModRef.OnUnload = function()
        for _, hook in ipairs(hooks) do pcall(UnregisterHook, table.unpack(hook)) end
    end
end
ExecuteInGameThread(probe)

