local M = {}
function M.valid_progress(value)
    return type(value) == "number" and value >= 0 and value <= 1
end
function M.format(seconds)
    if seconds > 86400 then return "> 24 h" end
    local s = math.ceil(seconds)
    if s < 60 then return ("%d s"):format(s) end
    if s < 3600 then return ("%d min %02d s"):format(s // 60, s % 60) end
    return ("%d h %02d min"):format(s // 3600, (s // 60) % 60)
end

local State = {}
State.__index = State
function State:reset()
    self.key, self.rate, self.at, self.speed, self.samples = nil, nil, nil, nil, 0
end
function State:sample(key, rate, now)
    if not M.valid_progress(rate) or type(now) ~= "number" or now ~= now or math.abs(now) == math.huge then
        self:reset()
        return nil
    end
    if self.key ~= key or rate < self.rate or now < self.at or now - self.at > 1.5 then
        self:reset()
        self.key, self.rate, self.at = key, rate, now
        return nil
    end
    local elapsed, delta = now - self.at, rate - self.rate
    if elapsed >= 0.1 and delta > 0.00001 then
        local speed = delta / elapsed
        self.speed = self.speed and (self.speed * 0.65 + speed * 0.35) or speed
        self.rate, self.at, self.samples = rate, now, self.samples + 1
    end
    if self.samples < 2 or now - self.at > 1 or rate >= 1 then return nil end
    return (1 - rate) / self.speed
end
function M.new()
    return setmetatable({samples = 0}, State)
end
return M

