local M = {}
function M.format(slots, read_slot)
    local counts, names = {}, {}
    local limit = math.min(256, slots)
    for index = 0, limit - 1 do
        local name, amount = read_slot(index)
        if type(name) == "string" and name ~= "" and name ~= "None"
            and math.type(amount) == "integer" and amount > 0 then
            if counts[name] == nil then
                counts[name] = 0
                names[#names + 1] = name
            end
            counts[name] = counts[name] + amount
        end
    end
    local lines = {"Chest contents"}
    table.sort(names)
    for i = 1, math.min(10, #names) do
        local name = names[i]
        lines[#lines + 1] = string.format("%s x%d", name, counts[name])
    end
    if #names == 0 and slots <= limit then lines[#lines + 1] = "Empty" end
    if #names > 10 then lines[#lines + 1] = string.format("+ %d more types", #names - 10) end
    if slots > limit then lines[#lines + 1] = "Partial inventory" end
    return table.concat(lines, "\n")
end
return M

