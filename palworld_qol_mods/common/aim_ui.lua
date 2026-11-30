local helpers = require("UEHelpers")
local M = {}
function M.valid(object)
    return object ~= nil and object:IsValid()
end

local function find(path)
    local value = StaticFindObject(path)
    if M.valid(value) then return value end
end

local function construct(path, outer)
    local class = assert(find(path), path)
    local value = StaticConstructObject(class, outer)
    assert(M.valid(value), path)
    return value
end

local function trace(pawn, camera, system)
    local math_lib = helpers.GetKismetMathLibrary()
    local start = camera:GetCameraLocation()
    local direction = math_lib:GetForwardVector(camera:GetCameraRotation())
    local finish = math_lib:Add_VectorVector(start, math_lib:Multiply_VectorInt(direction, 700))
    local hit, color = {}, {R = 0, G = 0, B = 0, A = 0}
    if not system:LineTraceSingle(pawn, start, finish, 0, false, {}, 0, hit, true, color, color, 0) then
        return nil
    end
    if UnrealVersion:IsBelow(5, 0) then return hit.Actor:Get() end
    if UnrealVersion:IsBelow(5, 4) then return hit.HitObjectHandle.Actor:Get() end
    return hit.HitObjectHandle.ReferenceObject:Get()
end

function M.start(label, model_class_path, interval, inspect, reset)
    local root, text, owner, shown, last_error
    local function hide()
        if shown and M.valid(root) then root:SetVisibility(1) end
        shown = nil
    end
    local function detach()
        if M.valid(root) then root:RemoveFromParent() end
        root, text, owner, shown = nil, nil, nil, nil
    end
    local function show(controller, message)
        local key = controller:GetAddress()
        if not M.valid(root) or owner ~= key then
            detach()
            root = construct("/Script/UMG.UserWidget", controller)
            local tree = construct("/Script/UMG.WidgetTree", root)
            local canvas = construct("/Script/UMG.CanvasPanel", tree)
            text = construct("/Script/UMG.TextBlock", tree)
            root.WidgetTree = tree
            tree.RootWidget = canvas
            local slot = canvas:AddChildToCanvas(text)
            slot:SetAnchors({Minimum = {X = 0.5, Y = 0.5}, Maximum = {X = 0.5, Y = 0.5}})
            slot:SetPosition({X = 44, Y = 36})
            slot:SetAutoSize(true)
            root:SetVisibility(1)
            root:AddToViewport(50)
            owner = key
        end
        if message ~= shown then
            text:SetText(FText(message))
            root:SetVisibility(4)
            shown = message
        end
    end
    local function update()
        local controller = helpers.GetPlayerController()
        if not M.valid(controller) or not controller:IsLocalController()
            or not M.valid(controller.Pawn) then
            detach()
            if reset then reset() end
            return
        end
        local pawn, camera = controller.Pawn, controller.PlayerCameraManager
        local system = helpers.GetKismetSystemLibrary()
        if system:IsStandalone(pawn) and M.valid(camera) then
            local actor = trace(pawn, camera, system)
            local map_actor_class = find("/Script/Pal.PalMapObject")
            if M.valid(actor) and map_actor_class and actor:IsA(map_actor_class) then
                local map_model = actor:GetModel()
                local expected_class = find(model_class_path)
                if M.valid(map_model) and expected_class then
                    local model = map_model.ConcreteModel
                    if M.valid(model) and model:IsA(expected_class) then
                        local message = inspect(model, map_model, controller)
                        if message then show(controller, message); return end
                    end
                end
            end
        end
        hide()
        if reset then reset() end
    end
    if type(LoopInGameThreadWithDelay) ~= "function" then
        print("[" .. label .. "] UE4SS game-thread timer is unavailable")
        return
    end
    local timer = LoopInGameThreadWithDelay(interval, function()
        local ok, failure = pcall(update)
        if not ok then
            pcall(hide)
            if reset then reset() end
            if not last_error then
                print("[" .. label .. "] " .. tostring(failure))
                last_error = true
            end
        end
    end)
    if ModRef then
        ModRef.OnUnload = function()
            CancelDelayedAction(timer)
            ExecuteInGameThread(function() pcall(detach) end)
        end
    end
    print("[" .. label .. "] ready")
end
return M

