-- Turn test: counts an encoder's steps, to check how many one turn has.
--
-- Turn any encoder exactly once around and read its label: 72 with fine
-- turns, 36 without. Press encoder 1 to switch between the two; every
-- switch starts the counts at 0 again. Copy it to /scripts in Disk mode.
--@assign id=1  abbr="1" name="Turn 1" l=0 h=127 manual=true g=1
--@assign id=2  abbr="2" name="Turn 2" l=0 h=127 manual=true g=2
--@assign id=3  abbr="3" name="Turn 3" l=0 h=127 manual=true g=3
--@assign id=4  abbr="4" name="Turn 4" l=0 h=127 manual=true g=4
--@assign id=17 abbr="Fine" name="Fine on/off" p=true g=1

local HAS_FINE = launcher ~= nil and launcher.has("fineturns")

local count = {0, 0, 0, 0}
local fine = HAS_FINE

local function restart()
  if HAS_FINE then launcher.fineTurns(fine) end
  page.setTitle(fine and "Fine: 72 a turn" or "Normal: 36 a turn")
  for i = 1, 4 do
    count[i] = 0
    slots.update(i, "0")
  end
end

function controller.onEncoderTurn(e)
  local c = count[e.id]
  if not c then return end
  count[e.id] = math.max(-999, math.min(999, c + e.increment))
  slots.update(e.id, tostring(count[e.id]))
end

function controller.onEncoderPress(e)
  if e.id == 17 and HAS_FINE then
    fine = not fine
    restart()
  end
end

function page.onInit()
  restart()
end
