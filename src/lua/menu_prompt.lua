-- Better Input Prompts: "Move Selection" in the boxes that ask the player to choose, with the controls that move it.
-- The game puts all four directions of [move] in every box; a list takes only up and down.
local function SetMoveTags(oBox, sTags)
  for _, oChild in pairs(oBox and oBox:GetChildren() or {}) do
    local sText = oChild.BasicData.text
    if "string" == type(sText) and string.find(sText, "[move] [PDA.Common.MoveSelection]", 1, true) then
      oChild:SetText(sTags .. string.sub(sText, 7))
    end
  end
  return oBox
end

if InputPrompts then
  -- A list, one choice above the other: mrxguidialogbox.
  local fnBuildDialogBox = _BuildDialogBox
  if fnBuildDialogBox then
    function _BuildDialogBox(...)
      return SetMoveTags(fnBuildDialogBox(...), "[l-stick up][l-stick down]")
    end
  end

  -- Accept, decline and wager side by side; up and down scroll the text: mrxguidialogbox.
  local fnBuildScrollingDialogBox = _BuildScrollingDialogBox
  if fnBuildScrollingDialogBox then
    function _BuildScrollingDialogBox(...)
      return SetMoveTags(fnBuildScrollingDialogBox(...), "[l-stick left][l-stick right]")
    end
  end

  -- An amount: up and down change a digit, left and right pick one: mrxguinumericbox.
  local fnBuildNumericBox = _BuildNumericBox
  if fnBuildNumericBox then
    function _BuildNumericBox(...)
      return SetMoveTags(fnBuildNumericBox(...), "[l-stick up][l-stick down][l-stick left][l-stick right]")
    end
  end
end
