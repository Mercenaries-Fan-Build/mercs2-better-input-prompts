-- Better Input Prompts: draw a prompt with the icon of the key or button the player has bound to it.
local fnShowButton = ShowButton
local fnHideButton = HideButton
local fnShowFail = ShowFail
local fnSetDisplayVisible = SetDisplayVisible
local fnHandleInitialization = _HandleInitialization

-- The prompt each display has up, by the display's CustomData.
local tPrompts = {}
-- Textures asked for since the widget was made; nil before that.
local tLoaded

-- By frame count: frame width, frame height, texture width, height.
local tSprites = {
  [2] = {128, 64, 128, 128},
  [3] = {116, 128, 512, 128}
}

-- The prompts that ask for two controls at once.
local tPairs = {
  [Joystick.BUTTON_L_STICK_LR] = {Joystick.BUTTON_L_STICK_L, Joystick.BUTTON_L_STICK_R},
  [Joystick.BUTTON_USE_MELEE] = {Joystick.BUTTON_PAD2_U, Joystick.BUTTON_PAD2_R},
  [Joystick.BUTTON_USE_RELOAD] = {Joystick.BUTTON_PAD2_U, Joystick.BUTTON_PAD2_L}
}

local function Load(sTexture)
  if sTexture and not tLoaded[sTexture] then
    tLoaded[sTexture] = true
    Gui.LoadTexture(sTexture, "texture")
  end
end

local function LoadIcons()
  for nButton = Joystick.BUTTON_PAD2_U, Joystick.BUTTON_L_STICK_D do
    Load((InputPrompts.GetIcon(nButton)))
  end
  for nGlyph = 0, 27 do
    for nIcon = 1, 4 do
      Load(InputPrompts.GetTextIcon(nGlyph, nIcon))
    end
  end
  InputPrompts.ShowTextIcons()
end

-- nOffset: how far right of the middle, in icon widths.
local function DrawIconOn(oButton, tPrompt, nButton, nSize, nOffset)
  local sTexture, nFrames = InputPrompts.GetIcon(nButton)
  if not sTexture then
    return
  end
  local nWidth, nHeight, nTextureWidth, nTextureHeight = unpack(tSprites[nFrames])
  local nX1, nY1, nX2 = tPrompt.oDisplay:GetLocation()
  local nScale = tPrompt.nScale * nSize
  local nMidX = (nX1 + nX2) / 2 + nOffset * 128 * nScale
  local nTop = (128 * tPrompt.nScale - nHeight * nScale) / 2
  oButton:SetTexture(sTexture)
  oButton:SetTextureSize(nTextureWidth, nTextureHeight)
  oButton:SetLocation(nMidX - nWidth / 2 * nScale, nY1 + nTop, nMidX + nWidth / 2 * nScale, nY1 + nTop + nHeight * nScale)
  oButton:SetFrameSize(nWidth, nHeight)
  oButton:SetFrame(0)
  if 0 < tPrompt.nRepeatTime then
    oButton:PlayAnimation(0, nFrames - 1, tPrompt.nRepeatTime, true)
  else
    oButton:SetFrame(nFrames - 1)
    oButton:HaltAnimation()
  end
end

local function DrawIcon(tPrompt)
  local tCustom = tPrompt.oDisplay.CustomData
  local tPair = tPairs[tPrompt.nButton]
  if tPair then
    DrawIconOn(tCustom.oButton, tPrompt, tPair[1], 0.5, -0.4)
    DrawIconOn(tCustom.oQteSecond, tPrompt, tPair[2], 0.5, 0.4)
  else
    DrawIconOn(tCustom.oButton, tPrompt, tPrompt.nButton, 1, 0)
  end
  tCustom.oQteSecond:SetVisible(nil ~= tPair)
end

local function Forget(uGuid)
  local oDisplay = "userdata" == type(uGuid) and MrxGui.GetWidgetByNameAndOwner("Action Hijack", uGuid)
  if oDisplay then
    tPrompts[oDisplay.CustomData] = nil
    oDisplay.CustomData.oQteSecond:HaltAnimation()
    oDisplay.CustomData.oQteSecond:SetVisible(false)
  end
end

if InputPrompts then
  function ShowButton(uGuid, nButton, nTime, nRepeatTime, nXPosition, nYPosition, nTranslucency, bShowSparks, nElapsedTime, bFillTimer, bClockwise, bIsRecovery, bShowTimer, nScale)
    fnShowButton(uGuid, nButton, nTime, nRepeatTime, nXPosition, nYPosition, nTranslucency, bShowSparks, nElapsedTime, bFillTimer, bClockwise, bIsRecovery, bShowTimer, nScale)
    local oDisplay = "userdata" == type(uGuid) and MrxGui.GetWidgetByNameAndOwner("Action Hijack", uGuid)
    if not oDisplay or not tPairs[nButton] and not (nButton >= Joystick.BUTTON_PAD2_U and nButton <= Joystick.BUTTON_L_STICK_D) then
      return
    end
    local tPrompt = {
      oDisplay = oDisplay,
      nButton = nButton,
      nRepeatTime = nRepeatTime or -1,
      nScale = "number" == type(nScale) and nScale or 1
    }
    tPrompts[oDisplay.CustomData] = tPrompt
    DrawIcon(tPrompt)
  end

  function HideButton(uGuid)
    Forget(uGuid)
    fnHideButton(uGuid)
  end

  function ShowFail(uGuid, nDuration)
    Forget(uGuid)
    fnShowFail(uGuid, nDuration)
  end

  function SetDisplayVisible(uGuid, bVisible)
    Forget(uGuid)
    fnSetDisplayVisible(uGuid, bVisible)
  end

  function _HandleInitialization(oWidget)
    fnHandleInitialization(oWidget)
    local oSecond = MrxGui.SpriteWidget:new()
    oSecond:SetLocation(oWidget.CustomData.oButton:GetLocation())
    oSecond:SetVisible(false)
    oSecond:SetOwner(oWidget:GetOwner())
    oSecond:SetAnchoring("center", "center")
    MrxGui.AddWidget(oSecond)
    oWidget:AddChild(oSecond)
    oWidget.CustomData.oQteSecond = oSecond
    tLoaded = {}
    LoadIcons()
  end

  InputPrompts.OnChange(function()
    if not tLoaded then
      return
    end
    LoadIcons()
    for _, tPrompt in pairs(tPrompts) do
      DrawIcon(tPrompt)
    end
  end)
else
  Debug.Printf("ERROR: Better Input Prompts: its plugin is not running, see scripts/better_input_prompts.log. Prompts keep the game's icons.")
end
