-- Better Input Prompts: the satellite targeting minigame's button, as the icon of the key or button bound to it.
local fnHandleMinigameUpdate = _HandleMinigameUpdate

-- By frame count: the first frame's width and height, and how much of the texture it takes.
local tFirstFrame = {
  [2] = {128, 64, 1, 0.5},
  [3] = {116, 128, 116 / 512, 1}
}

if InputPrompts then
  function _HandleMinigameUpdate(oMinigame, fDeltaTime)
    fnHandleMinigameUpdate(oMinigame, fDeltaTime)
    if oMinigame.CustomData.nPreviousSectorId < 1 then
      return
    end
    -- The minigame takes Jump or Fire and pictures Jump's button, but on PC only Fire gets through to it.
    local sTexture, nFrames = InputPrompts.GetIcon(MrxGuiBase.Joystick.BUTTON_ALT2_1)
    if not sTexture then
      return
    end
    local oButton = oMinigame.CustomData.oButton
    local nWidth, nHeight, nU, nV = unpack(tFirstFrame[nFrames])
    if oMinigame.CustomData.sInputPrompt ~= sTexture then
      oMinigame.CustomData.sInputPrompt = sTexture
      Gui.LoadTexture(sTexture, "texture")
      oButton:SetTexture(sTexture)
      oButton:SetTextureCoordinates(0, 0, nU, nV)
    end
    -- As tall as the game's own icon, 32, and as wide as the drawing.
    local nX1, nY1, nX2, nY2 = oButton:GetLocation()
    local nMidX, nMidY, nHalf = (nX1 + nX2) / 2, (nY1 + nY2) / 2, 16 * nWidth / nHeight
    oButton:SetLocation(nMidX - nHalf, nMidY - 16, nMidX + nHalf, nMidY + 16)
  end
end
