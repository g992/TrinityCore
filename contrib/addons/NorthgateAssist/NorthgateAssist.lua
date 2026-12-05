-- Northgate Assist: control panel for NorthgateAssist companions (server module TrinityCore/src/server/scripts/Custom/NorthgateAssist)
--
-- Client -> server: TrinityCore addon command channel (prefix "TrinityCore", "i<echo4><.command>")
-- Server -> client: prefix "NGAssist"
--   L <code> <role> <display>        spec catalog (reply to .assist ui)
--   C <choice> <default> <disabled>  current companion choice
--   S <mode> <stay> <count>          squad header, followed by
--   M <idx> <code> <role> <hp> <alive> <mainTank> <respawnLeft> <respawnTotal> <name>
--   E                                end of state

local ADDON_NAME = ...
local PREFIX_STATE = "NGAssist"
local PREFIX_CMD = "TrinityCore"

local MODE_NAMES = { [0] = "Мир", [1] = "Подземелье", [2] = "Рейд", [3] = "Пассив" }
local ROLE_COLORS = {
    T = { 0.35, 0.55, 1.0 },
    H = { 0.30, 0.90, 0.40 },
    M = { 1.0, 0.45, 0.35 },
    R = { 1.0, 0.75, 0.30 },
}
local ROLE_LABELS = { T = "Танк", H = "Хил", M = "Мили", R = "РДД" }
local MAX_ROWS = 5

local state = {
    specs = {},          -- { code, role, display }
    choice = "auto",
    default = nil,
    disabled = false,
    mode = 0,
    stay = false,
    count = 0,
    members = {},
    pending = {},
}

local echoCounter = 0
local function SendCommand(cmd)
    -- The TrinityCore addon channel expects the command without the leading "."
    cmd = string.gsub(cmd, "^%.", "")
    echoCounter = (echoCounter + 1) % 10000
    local echo = string.format("%04d", echoCounter)
    C_ChatInfo.SendAddonMessage(PREFIX_CMD, "i" .. echo .. cmd, "WHISPER", UnitName("player"))
end

local function Print(msg)
    DEFAULT_CHAT_FRAME:AddMessage("|cff66ccff[Спутники]|r " .. msg)
end

local function SpecDisplay(code)
    for _, spec in ipairs(state.specs) do
        if spec.code == code then
            return spec.display
        end
    end
    return code
end

---------------------------------------------------------------------------
-- UI
---------------------------------------------------------------------------

local frame = CreateFrame("Frame", "NorthgateAssistFrame", UIParent, "BackdropTemplate")
frame:SetSize(270, 300)
frame:SetPoint("LEFT", UIParent, "LEFT", 40, 80)
frame:SetBackdrop({
    bgFile = "Interface\\Tooltips\\UI-Tooltip-Background",
    edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
    tile = true, tileSize = 16, edgeSize = 14,
    insets = { left = 3, right = 3, top = 3, bottom = 3 },
})
frame:SetBackdropColor(0.05, 0.05, 0.08, 0.92)
frame:SetBackdropBorderColor(0.4, 0.4, 0.5, 1)
frame:SetMovable(true)
frame:EnableMouse(true)
frame:RegisterForDrag("LeftButton")
frame:SetClampedToScreen(true)
frame:SetScript("OnDragStart", frame.StartMoving)
frame:SetScript("OnDragStop", function(self)
    self:StopMovingOrSizing()
    local point, _, relPoint, x, y = self:GetPoint()
    NorthgateAssistDB.pos = { point, relPoint, x, y }
end)
frame:Hide()

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
title:SetPoint("TOPLEFT", 10, -9)
title:SetText("Спутники")

local closeBtn = CreateFrame("Button", nil, frame, "UIPanelCloseButton")
closeBtn:SetPoint("TOPRIGHT", 2, 2)
closeBtn:SetScript("OnClick", function()
    frame:Hide()
    NorthgateAssistDB.shown = false
end)

local modeText = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
modeText:SetPoint("TOPLEFT", 10, -28)
modeText:SetJustifyH("LEFT")

local companionText = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
companionText:SetPoint("TOPLEFT", 10, -42)
companionText:SetWidth(250)
companionText:SetJustifyH("LEFT")

-- Member rows
local rows = {}
for i = 1, MAX_ROWS do
    local row = CreateFrame("Frame", nil, frame)
    row:SetSize(250, 20)
    row:SetPoint("TOPLEFT", 10, -60 - (i - 1) * 23)

    -- Role square; while the companion is dead it shows a filling circle until respawn
    local square = CreateFrame("Frame", nil, row)
    square:SetSize(20, 20)
    square:SetPoint("LEFT")
    local squareTex = square:CreateTexture(nil, "ARTWORK")
    squareTex:SetAllPoints()
    squareTex:SetColorTexture(0.3, 0.3, 0.3, 1)
    local roleLetter = square:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
    roleLetter:SetPoint("CENTER")
    local cd = CreateFrame("Cooldown", nil, square, "CooldownFrameTemplate")
    cd:SetAllPoints()
    cd:SetDrawEdge(true)
    cd:SetReverse(true)
    cd:SetHideCountdownNumbers(true)

    local bar = CreateFrame("StatusBar", nil, row)
    bar:SetPoint("TOPLEFT", square, "TOPRIGHT", 3, 0)
    bar:SetPoint("BOTTOMRIGHT")
    bar:SetStatusBarTexture("Interface\\TargetingFrame\\UI-StatusBar")
    bar:SetMinMaxValues(0, 100)
    local bg = bar:CreateTexture(nil, "BACKGROUND")
    bg:SetAllPoints()
    bg:SetColorTexture(0.15, 0.15, 0.15, 0.8)

    local name = bar:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    name:SetPoint("LEFT", 4, 0)
    name:SetJustifyH("LEFT")

    local hp = bar:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    hp:SetPoint("RIGHT", -4, 0)

    row.bar, row.name, row.hp = bar, name, hp
    row.squareTex, row.roleLetter, row.cd = squareTex, roleLetter, cd
    row.cdKey = nil
    row:Hide()
    rows[i] = row
end

local moreText = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
moreText:SetPoint("TOPLEFT", 10, -60 - MAX_ROWS * 23)

-- Command buttons
local function MakeButton(label, width, onClick, tooltip)
    local b = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
    b:SetSize(width, 22)
    b:SetText(label)
    b:SetScript("OnClick", onClick)
    if tooltip then
        b:SetScript("OnEnter", function(self)
            GameTooltip:SetOwner(self, "ANCHOR_RIGHT")
            GameTooltip:SetText(tooltip, 1, 1, 1, 1, true)
            GameTooltip:Show()
        end)
        b:SetScript("OnLeave", GameTooltip_Hide)
    end
    return b
end

local btnAttack = MakeButton("Атака", 80, function() SendCommand(".assist attack") end, "Атаковать вашу текущую цель")
local btnFollow = MakeButton("За мной", 80, function() SendCommand(".assist follow") end, "Вернуть к себе и следовать")
local btnStay = MakeButton("Стоять", 80, function() SendCommand(".assist stay") end, "Удерживать позицию / снова следовать")
btnAttack:SetPoint("BOTTOMLEFT", 10, 64)
btnFollow:SetPoint("LEFT", btnAttack, "RIGHT", 5, 0)
btnStay:SetPoint("LEFT", btnFollow, "RIGHT", 5, 0)

local btnMode = MakeButton("Пассив", 80, function()
    if state.mode == 3 then
        SendCommand(".assist mode slave")
    else
        SendCommand(".assist mode passive")
    end
end, "Пассив: не атакуют, только следуют. Повторное нажатие возвращает обычный режим")
local btnParty = MakeButton("Группа", 80, function() SendCommand(".assist party") end, "Собрать группу 5 чел. под вашу роль (в подземелье)")
local btnDismiss = MakeButton("Отпустить", 80, function() SendCommand(".assist dismiss") end, "Отпустить спутников (вернуть: «Сменить» → Авто)")
btnMode:SetPoint("BOTTOMLEFT", 10, 38)
btnParty:SetPoint("LEFT", btnMode, "RIGHT", 5, 0)
btnDismiss:SetPoint("LEFT", btnParty, "RIGHT", 5, 0)

-- Companion picker
local picker = CreateFrame("Frame", "NorthgateAssistPicker", frame, "BackdropTemplate")
picker:SetPoint("TOPLEFT", frame, "TOPRIGHT", 4, 0)
picker:SetSize(286, 330)
picker:SetClampedToScreen(true)
picker:SetBackdrop(frame:GetBackdrop())
picker:SetBackdropColor(0.05, 0.05, 0.08, 0.95)
picker:SetBackdropBorderColor(0.4, 0.4, 0.5, 1)
picker:Hide()

local function SelectCompanion(code)
    SendCommand(".assist swap " .. code)
    picker:Hide()
    C_Timer.After(0.5, function() SendCommand(".assist ui") end)
end

local function ChoiceLabel(code, display)
    return code == state.choice and ("> " .. display .. " <") or display
end

local autoButton = CreateFrame("Button", nil, picker, "UIPanelButtonTemplate")
autoButton:SetPoint("TOPLEFT", 10, -9)
autoButton:SetSize(266, 22)
autoButton:SetScript("OnClick", function() SelectCompanion("auto") end)

local scroll = CreateFrame("ScrollFrame", nil, picker, "UIPanelScrollFrameTemplate")
scroll:SetPoint("TOPLEFT", autoButton, "BOTTOMLEFT", 0, -6)
scroll:SetPoint("BOTTOMRIGHT", -28, 10)
local pickerContent = CreateFrame("Frame", nil, scroll)
pickerContent:SetSize(248, 1)
scroll:SetScrollChild(pickerContent)

local pickerButtons, pickerHeadings = {}, {}

local function RebuildPicker(resetScroll)
    for _, button in ipairs(pickerButtons) do button:Hide() end
    for _, heading in ipairs(pickerHeadings) do heading:Hide() end
    autoButton:SetText(ChoiceLabel("auto", "Авто (по вашему спеку)"))

    local entries = {}
    for _, spec in ipairs(state.specs) do table.insert(entries, spec) end
    table.sort(entries, function(a, b)
        if a.classID ~= b.classID then return a.classID < b.classID end
        return a.display < b.display
    end)

    local offset, group, lastClass = 0, 0, nil
    for i, entry in ipairs(entries) do
        if entry.classID ~= lastClass then
            lastClass = entry.classID
            group = group + 1
            local heading = pickerHeadings[group]
            if not heading then
                heading = pickerContent:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
                pickerHeadings[group] = heading
            end
            local classInfo = entry.classID > 0 and C_CreatureInfo.GetClassInfo(entry.classID)
            heading:SetText(classInfo and classInfo.className or "Спутники")
            heading:ClearAllPoints()
            heading:SetPoint("TOPLEFT", 4, -offset - 4)
            heading:Show()
            offset = offset + 19
        end

        local button = pickerButtons[i]
        if not button then
            button = CreateFrame("Button", nil, pickerContent, "UIPanelButtonTemplate")
            button:SetSize(248, 20)
            pickerButtons[i] = button
            button:SetScript("OnClick", function(self) SelectCompanion(self.code) end)
        end
        button.code = entry.code
        button:SetText(ChoiceLabel(entry.code, entry.display))
        button:ClearAllPoints()
        button:SetPoint("TOPLEFT", 0, -offset)
        button:Show()
        offset = offset + 22
    end
    pickerContent:SetHeight(math.max(1, offset))
    if resetScroll then scroll:SetVerticalScroll(0) end
end

local btnSwap = MakeButton("Сменить спутника", 250, function()
    if picker:IsShown() then
        picker:Hide()
    else
        picker:Show()
        RebuildPicker(true)
    end
end, "Выбрать любой доступный класс/спек спутника для открытого мира")
btnSwap:SetPoint("BOTTOMLEFT", 10, 12)

local function Refresh()
    modeText:SetText(string.format("Режим: |cffffffff%s|r%s", MODE_NAMES[state.mode] or "?", state.stay and "  |cffffcc00(стоят)|r" or ""))

    local choiceText = state.choice == "auto" and ("авто: " .. SpecDisplay(state.default or "?")) or SpecDisplay(state.choice)
    if state.disabled then
        choiceText = choiceText .. " |cffff6666(отпущен)|r"
    end
    companionText:SetText("Спутник: |cffffffff" .. choiceText .. "|r")

    btnMode:SetText(state.mode == 3 and "Актив" or "Пассив")

    for i = 1, MAX_ROWS do
        local row, m = rows[i], state.members[i]
        if m then
            local color = ROLE_COLORS[m.role] or { 0.7, 0.7, 0.7 }
            row.squareTex:SetColorTexture(color[1] * 0.6, color[2] * 0.6, color[3] * 0.6, 1)
            row.roleLetter:SetText(string.sub(ROLE_LABELS[m.role] or "?", 1, 2))
            if m.alive then
                row.bar:SetStatusBarColor(color[1], color[2], color[3])
                row.bar:SetValue(m.hp)
                row.hp:SetText(m.hp .. "%")
                row.cd:Clear()
                row.cdKey = nil
            else
                row.bar:SetStatusBarColor(0.3, 0.3, 0.3)
                row.bar:SetValue(0)
                if m.respawnLeft > 0 then
                    row.hp:SetText(string.format("|cffffcc00возрождение %d:%02d|r", math.floor(m.respawnLeft / 60), m.respawnLeft % 60))
                    -- Restart the swipe only when a new death timer begins (keeps the animation smooth)
                    local start = GetTime() - (m.respawnTotal - m.respawnLeft)
                    if not row.cdKey or math.abs(row.cdKey - start) > 2 then
                        row.cd:SetCooldown(start, m.respawnTotal)
                        row.cdKey = start
                    end
                else
                    row.hp:SetText("|cffff4444мёртв|r")
                end
            end
            row.name:SetText(string.format("%s%s", m.name, m.mainTank and " |cffffcc00(ОТ)|r" or ""))
            row:Show()
        else
            row:Hide()
        end
    end

    if state.count > MAX_ROWS then
        moreText:SetText(string.format("…и ещё %d (рейд)", state.count - MAX_ROWS))
    elseif state.count == 0 then
        moreText:SetText("Нет активных спутников")
    else
        moreText:SetText("")
    end
end

---------------------------------------------------------------------------
-- Messages
---------------------------------------------------------------------------

local function Split(msg)
    local out = {}
    for field in string.gmatch(msg .. "\t", "([^\t]*)\t") do
        table.insert(out, field)
    end
    return out
end

local function OnStateMessage(msg)
    local f = Split(msg)
    local kind = f[1]
    if kind == "LB" then
        state.pendingSpecs = {}
    elseif kind == "L" and f[2] and f[4] then
        local specs = state.pendingSpecs or state.specs
        local entry = { code = f[2], role = f[3], display = f[4], classID = tonumber(f[5]) or 0 }
        local index = #specs + 1
        for i, spec in ipairs(specs) do
            if spec.code == entry.code then
                index = i
                break
            end
        end
        specs[index] = entry
        if not state.pendingSpecs and picker:IsShown() then RebuildPicker(false) end
    elseif kind == "LE" and state.pendingSpecs then
        state.specs = state.pendingSpecs
        state.pendingSpecs = nil
        if picker:IsShown() then RebuildPicker(true) end
    elseif kind == "C" then
        state.choice, state.default, state.disabled = f[2], f[3], f[4] == "1"
        if picker:IsShown() then RebuildPicker(false) end
        if frame:IsShown() then Refresh() end
    elseif kind == "S" then
        state.mode, state.stay, state.count = tonumber(f[2]) or 0, f[3] == "1", tonumber(f[4]) or 0
        state.pending = {}
    elseif kind == "M" then
        table.insert(state.pending, {
            code = f[3], role = f[4], hp = tonumber(f[5]) or 0, alive = f[6] == "1", mainTank = f[7] == "1",
            respawnLeft = tonumber(f[8]) or 0, respawnTotal = tonumber(f[9]) or 90, name = f[10] or "?",
        })
    elseif kind == "E" then
        state.members = state.pending
        state.pending = {}
        if frame:IsShown() then Refresh() end
    end
end

local function OnCommandReply(msg)
    -- m<echo><text>: system message produced by a command we issued
    if string.sub(msg, 1, 1) == "m" then
        local text = string.sub(msg, 6)
        if text ~= "" then
            Print(text)
        end
    end
end

local events = CreateFrame("Frame")
events:RegisterEvent("ADDON_LOADED")
events:RegisterEvent("PLAYER_ENTERING_WORLD")
events:RegisterEvent("CHAT_MSG_ADDON")
events:SetScript("OnEvent", function(_, event, ...)
    if event == "ADDON_LOADED" then
        local name = ...
        if name ~= ADDON_NAME then return end
        NorthgateAssistDB = NorthgateAssistDB or { shown = true }
        if NorthgateAssistDB.pos then
            local p = NorthgateAssistDB.pos
            frame:ClearAllPoints()
            frame:SetPoint(p[1], UIParent, p[2], p[3], p[4])
        end
        C_ChatInfo.RegisterAddonMessagePrefix(PREFIX_STATE)
        C_ChatInfo.RegisterAddonMessagePrefix(PREFIX_CMD)
        if NorthgateAssist_UpdateMinimapButton then NorthgateAssist_UpdateMinimapButton() end
    elseif event == "PLAYER_ENTERING_WORLD" then
        state.pendingSpecs = nil
        C_Timer.After(2, function() SendCommand(".assist ui") end)
        if NorthgateAssistDB.shown ~= false then
            frame:Show()
            Refresh()
        end
    elseif event == "CHAT_MSG_ADDON" then
        local prefix, msg, _, sender = ...
        if prefix == PREFIX_STATE then
            OnStateMessage(msg)
        elseif prefix == PREFIX_CMD then
            OnCommandReply(msg)
        end
    end
end)

---------------------------------------------------------------------------
-- Minimap button (drag it around the minimap edge, left click toggles the panel)
---------------------------------------------------------------------------

local minimapButton = CreateFrame("Button", "NorthgateAssistMinimapButton", Minimap)
minimapButton:SetSize(31, 31)
minimapButton:SetFrameStrata("MEDIUM")
minimapButton:SetFrameLevel(8)
minimapButton:RegisterForClicks("LeftButtonUp", "RightButtonUp")
minimapButton:RegisterForDrag("LeftButton")
minimapButton:SetHighlightTexture("Interface\\Minimap\\UI-Minimap-ZoomButton-Highlight")

local mmIcon = minimapButton:CreateTexture(nil, "BACKGROUND")
mmIcon:SetSize(20, 20)
mmIcon:SetPoint("TOPLEFT", 7, -5)
mmIcon:SetTexture("Interface\\Icons\\Achievement_GuildPerk_EverybodysFriend")

local mmBorder = minimapButton:CreateTexture(nil, "OVERLAY")
mmBorder:SetSize(53, 53)
mmBorder:SetPoint("TOPLEFT")
mmBorder:SetTexture("Interface\\Minimap\\MiniMap-TrackingBorder")

local function UpdateMinimapButtonPosition()
    local angle = math.rad(NorthgateAssistDB and NorthgateAssistDB.minimapAngle or 215)
    local radius = (Minimap:GetWidth() / 2) + 5
    minimapButton:ClearAllPoints()
    minimapButton:SetPoint("CENTER", Minimap, "CENTER", math.cos(angle) * radius, math.sin(angle) * radius)
end

NorthgateAssist_UpdateMinimapButton = UpdateMinimapButtonPosition

minimapButton:SetScript("OnDragStart", function(self)
    self:SetScript("OnUpdate", function()
        local mx, my = Minimap:GetCenter()
        local scale = Minimap:GetEffectiveScale()
        local cx, cy = GetCursorPosition()
        cx, cy = cx / scale, cy / scale
        NorthgateAssistDB.minimapAngle = math.deg(math.atan2(cy - my, cx - mx))
        UpdateMinimapButtonPosition()
    end)
end)
minimapButton:SetScript("OnDragStop", function(self)
    self:SetScript("OnUpdate", nil)
end)
minimapButton:SetScript("OnClick", function(_, button)
    if button == "RightButton" then
        SendCommand(".assist follow")
        return
    end
    SlashCmdList["NORTHGATEASSIST"]("")
end)
minimapButton:SetScript("OnEnter", function(self)
    GameTooltip:SetOwner(self, "ANCHOR_LEFT")
    GameTooltip:SetText("Спутники Northgate", 1, 1, 1)
    GameTooltip:AddLine("ЛКМ: открыть/закрыть панель", 0.8, 0.8, 0.8)
    GameTooltip:AddLine("ПКМ: позвать спутников к себе", 0.8, 0.8, 0.8)
    GameTooltip:AddLine("Перетащите, чтобы сдвинуть кнопку", 0.6, 0.6, 0.6)
    GameTooltip:Show()
end)
minimapButton:SetScript("OnLeave", GameTooltip_Hide)

SLASH_NORTHGATEASSIST1 = "/nga"
SLASH_NORTHGATEASSIST2 = "/спутники"
SlashCmdList["NORTHGATEASSIST"] = function(arg)
    arg = strtrim(arg or "")
    if arg ~= "" then
        SendCommand(".assist " .. arg)
        return
    end
    if frame:IsShown() then
        frame:Hide()
        NorthgateAssistDB.shown = false
    else
        frame:Show()
        NorthgateAssistDB.shown = true
        SendCommand(".assist ui")
        Refresh()
    end
end
