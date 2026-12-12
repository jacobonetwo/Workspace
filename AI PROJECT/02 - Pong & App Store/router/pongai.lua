#!/usr/bin/lua
--[[
  AI PONG TRAINER - runs on the router, forever, in the background.

  This is the same game and the same learning as pong-ai.html, rewritten in Lua
  (the router has no browser, but it does have Lua). Two AIs play each other and
  learn with Q-learning. Nothing is drawn: the router only trains.

  Every minute it writes into /tmp/pongai/ (RAM, so it doesn't wear out the flash):
    brain.txt  = both AIs' memories   -> the watch page downloads this and plays with it
    stats.json = progress numbers     -> shown on the watch page
  Once a day it saves the brain to flash (/etc/pongai-brain.gz) so a power cut
  only loses up to a day of training.

  BEING NICE TO THE INTERNET:
    - it's started with "nice -n 19" = lowest priority, everything else goes first
    - it works for WORK seconds, then sleeps 1 second, so it can never use more
      than about 25% of the CPU, even if nothing else is running
]]

-- =====================================================================
-- SETTINGS (same as pong-ai.html, except losing costs 50 here instead of 1)
-- =====================================================================
local W, H = 100, 150
local PW, PH, R = 20, 3, 2.2
local P1Y, P2Y = 142, 8
local SPEED, TOP_SPEED, CLIMB = 60, 400, 0.08
-- REWARDS: hit the ball = +1, lose the point = -50, win the point = +100
local HIT_REWARD, MISS_PENALTY, SCORE_REWARD = 1, 50, 100
local DT, THINK = 1/60, 2
local ALPHA, GAMMA = 0.1, 0.97
local eps = 1
local HALF_LIFE = 86400        -- EXPLORING HALVES every this many seconds of training (86400 = 1 day):
                               --   day 0: 100% random, day 1: 50%, day 2: 25%, day 3: 12%, day 4: 6%, day 5: 3%, then 2%.
                               --   So they play really badly for the first few days, then sharpen up.

local WORK = 0.33              -- CPU seconds of training before each 1-second sleep: 0.33/(0.33+1) = 25%
local DIR = "/tmp/pongai"      -- RAM folder the web page reads from
local FLASH = "/etc/pongai-brain.gz"
local FLASH_MAX = 34000        -- never write more than this many bytes to flash (a full brain is about 25K)

-- Lua runs faster when common functions are "local" (it doesn't have to look them up every time)
local abs, floor, ceil, min, max, random = math.abs, math.floor, math.ceil, math.min, math.max, math.random
math.randomseed(os.time())

-- =====================================================================
-- GAME (one variable per thing instead of the g={...} table: faster in Lua)
-- =====================================================================
local bx, by, vx, vy, p1, p2, wait, ps = 50, 75, 0, 0, 50, 50, 0, SPEED

local function clamp(v, a, b) if v < a then return a elseif v > b then return b else return v end end

local function serve() bx, by, vx, vy, wait, ps = 50, 75, 0, 0, 0.5, SPEED end
local function launch()
  vy = (random() < .5 and 1 or -1) * 55
  vx = (random() * 2 - 1) * 25
end

-- Stats counters, reset every 1,000 points
local hits, hardHits, rallySum, batch = 0, 0, 0, 0     -- batch = points counted since the last reset
local average = nil                                    -- average hits before a miss, nudged a little after every point

-- Where will the ball cross height y? (mirror trick for wall bounces - see pong-ai.html)
-- Lua's % is always positive, so no fix is needed for negative numbers like in JavaScript.
local function landX(y)
  local t = (y - by) / vy
  local x = bx + vx * t
  local lo, w = R, W - 2 * R
  x = (x - lo) % (2 * w)
  if x > w then x = 2 * w - x end
  return lo + x
end

-- Stats only: did this hit need more than 30% of the other paddle's reach? = HARD SHOT
local function checkShot(oppX, oppY)
  hits = hits + 1
  local t = (oppY - by) / vy
  local gap = abs(landX(oppY) - oppX) - (PW / 2 + R)
  if gap / (ps * t) > 0.3 then hardHits = hardHits + 1 end
end

-- Does paddle p (at height y, facing dir) hit the ball? Same maths as pong-ai.html.
local function paddle(p, y, dir)
  if vy * dir <= 0 then return false end
  local face = y - dir * PH / 2
  local touching
  if dir == 1 then touching = by + R >= face and by - R <= y + PH / 2
  else touching = by - R <= face and by + R >= y - PH / 2 end
  if not touching or abs(bx - p) > PW / 2 + R then return false end
  by = face - dir * R
  local oldSpeed = abs(vy)
  local newSpeed = oldSpeed + (TOP_SPEED - oldSpeed) * CLIMB
  vy = -dir * newSpeed
  ps = SPEED * newSpeed / 55
  vx = vx * newSpeed / oldSpeed
  vx = vx + (bx - p) / (PW / 2) * 25
  vx = clamp(vx, -0.65 * newSpeed, 0.65 * newSpeed)
  return true
end

-- =====================================================================
-- THE AI
-- =====================================================================
local function makeAI(y, dir) return { y = y, dir = dir, Q = {}, prevS = nil, prevA = 1, r = 0 } end
local bot, topAI = makeAI(P1Y, 1), makeAI(P2Y, -1)

-- LOOK: the same 6 senses as pong-ai.html. In JavaScript the situation is a label like "-2,1,1,0,0,1".
-- Here we turn the same 6 values into ONE whole number (0 to 2915), which is much faster for the router.
-- It's like an odometer: each sense is one "digit", and each digit has its own number of positions.
local function state(ai, p)
  local dx = clamp(floor((bx - p) / 6 + 0.5), -4, 4)          -- floor(x+0.5) = round, same as Math.round
  local dist = clamp(floor(abs(ai.y - by) / 25), 0, 5)
  local coming = (vy * ai.dir > 0) and 1 or 0
  local side = vx < -5 and -1 or (vx > 5 and 1 or 0)
  local wall = bx < 20 and -1 or (bx > W - 20 and 1 or 0)
  local opp = (ai == bot) and p2 or p1
  local oppZone = opp < W / 3 and -1 or (opp > W * 2 / 3 and 1 or 0)
  return ((((dx + 4) * 6 + dist) * 2 + coming) * 3 + side + 1) * 3 * 3 + (wall + 1) * 3 + oppZone + 1
end

-- Scores for a situation (Lua lists start at 1: [1]=left, [2]=stay, [3]=right)
local function q(ai, s)
  local sc = ai.Q[s]
  if not sc then sc = { 0, 0, 0 }; ai.Q[s] = sc end
  return sc
end

-- CHOOSE: random with chance eps, otherwise the best score (ties = stay). Returns 0, 1 or 2 like the JS.
local function choose(ai, s)
  if random() < eps then return random(0, 2) end
  local sc = q(ai, s)
  if sc[1] > sc[2] and sc[1] > sc[3] then return 0 elseif sc[3] > sc[2] then return 2 else return 1 end
end

-- LEARN: the Q-learning rule, exactly as in pong-ai.html
local function learn(ai, s)
  if ai.prevS == nil then return end
  local old = q(ai, ai.prevS)
  local future = 0
  if s ~= nil then local sc = q(ai, s); future = GAMMA * max(sc[1], sc[2], sc[3]) end
  local a = ai.prevA + 1
  old[a] = old[a] + ALPHA * (ai.r + future - old[a])
  ai.r = 0
end

local function think(ai, p)
  local s = state(ai, p)
  learn(ai, s)
  ai.prevS = s
  ai.prevA = choose(ai, s)
  return ai.prevA
end

-- =====================================================================
-- ONE STEP (1/60 s of game time)
-- =====================================================================
local points, rally, longest, steps, a1, a2 = 0, 0, 0, 0, 1, 1
local blueWins, orangeWins = 0, 0   -- points won by the bottom (blue) and top (orange) AI, all-time
local runTime = 0                   -- total seconds the trainer has been running, all-time (survives reboots)
local history = {}           -- one entry per 1,000 points: {points, avg rally, hard %, situations}
local LOG_EVERY = 1000

local function countSituations()
  local n = 0
  for _ in pairs(bot.Q) do n = n + 1 end
  for _ in pairs(topAI.Q) do n = n + 1 end
  return n
end

local function endPoint(loser)
  loser.r = loser.r - MISS_PENALTY
  local winner = (loser == bot) and topAI or bot
  if winner == bot then blueWins = blueWins + 1 else orangeWins = orangeWins + 1 end
  winner.r = winner.r + SCORE_REWARD
  learn(bot, nil); learn(topAI, nil)
  bot.prevS, topAI.prevS = nil, nil
  rallySum = rallySum + rally; batch = batch + 1
  average = average and average + (rally - average) / 1000 or rally      -- roughly the last 1,000 points
  if rally > longest then longest = rally end
  rally = 0
  points = points + 1
  if points % LOG_EVERY == 0 then
    history[#history + 1] = { points, floor(rallySum / batch * 10 + 0.5) / 10,
                              hits > 0 and floor(hardHits / hits * 100 + 0.5) or 0, countSituations() }
    -- keep the history short: past 200 entries, drop every other old one (so it covers all time, less detail)
    if #history > 200 then
      local thin = {}
      for i = 1, #history do if i % 2 == 0 or i == #history then thin[#thin + 1] = history[i] end end
      history = thin
    end
    rallySum, hits, hardHits, batch = 0, 0, 0, 0
  end
  serve()
end

local function step()
  if steps % THINK == 0 then a1 = think(bot, p1); a2 = think(topAI, p2) end
  steps = steps + 1
  p1 = clamp(p1 + (a1 - 1) * ps * DT, PW / 2, W - PW / 2)
  p2 = clamp(p2 + (a2 - 1) * ps * DT, PW / 2, W - PW / 2)
  if wait > 0 then
    wait = wait - DT
    if wait <= 0 then launch() end
    return
  end
  local n = min(500, max(1, ceil(max(abs(vx), abs(vy)) * DT / 2)))
  for _ = 1, n do
    bx = bx + vx * DT / n; by = by + vy * DT / n
    if bx < R then bx = R; vx = -vx end
    if bx > W - R then bx = W - R; vx = -vx end
    if paddle(p1, P1Y, 1) then bot.r = bot.r + HIT_REWARD; rally = rally + 1; checkShot(p2, P2Y) end
    if paddle(p2, P2Y, -1) then topAI.r = topAI.r + HIT_REWARD; rally = rally + 1; checkShot(p1, P1Y) end
    if by > H + R then endPoint(bot); return elseif by < -R then endPoint(topAI); return end
  end
end

-- =====================================================================
-- SAVING AND LOADING
-- brain.txt format (plain text, one line per remembered situation):
--   P <points> <eps> <longest> <blue wins> <orange wins> <seconds trained>   <- first line: how far training has got
--   H <points> <rally> <hard> <sit>   <- progress history
--   B <situation> <left> <stay> <right>   <- bottom AI's memory
--   T <situation> <left> <stay> <right>   <- top AI's memory
-- =====================================================================
local fmt = string.format

local function brainText()
  local line = "%s %d %.4g %.4g %.4g"
  local out = { fmt("P %d %.5g %d %d %d %d", points, eps, longest, blueWins, orangeWins, floor(runTime)) }
  for _, h in ipairs(history) do out[#out + 1] = fmt("H %d %.1f %d %d", h[1], h[2], h[3], h[4]) end
  for _, pair in ipairs({ { "B", bot }, { "T", topAI } }) do
    for s, sc in pairs(pair[2].Q) do out[#out + 1] = fmt(line, pair[1], s, sc[1], sc[2], sc[3]) end
  end
  return table.concat(out, "\n") .. "\n"
end

-- The router's permanent storage is tiny, so the saved copy is packed smaller (18 KB instead of 32 KB):
--   * scores are rounded to 1 decimal place and stored as whole numbers (45.18 -> 452)
--   * we store how far each number is from the one before it, because small numbers squash better:
--     situations 100, 102, 103 become 100 2 1. "Stay" and "right" are stored as their difference from "left"
--   * all the lefts go together, then all the stays... gzip likes it when similar things are side by side
-- Each AI gets 4 long lines: b0 = situations, b1 = left, b2 = stay, b3 = right (t0 to t3 for the top AI).
local function packBrain()
  local out = { fmt("P %d %.5g %d %d %d %d", points, eps, longest, blueWins, orangeWins, floor(runTime)) }
  for _, h in ipairs(history) do out[#out + 1] = fmt("H %d %.1f %d %d", h[1], h[2], h[3], h[4]) end
  local function whole(x) return floor(x * 10 + 0.5) end
  for _, pair in ipairs({ { "b", bot }, { "t", topAI } }) do
    local Q, order, col, before = pair[2].Q, {}, { {}, {}, {}, {} }, 0
    for s in pairs(Q) do order[#order + 1] = s end
    table.sort(order)
    for i, s in ipairs(order) do
      local left = whole(Q[s][1])
      col[1][i], before = s - before, s
      col[2][i], col[3][i], col[4][i] = left, whole(Q[s][2]) - left, whole(Q[s][3]) - left
    end
    for c = 1, 4 do out[#out + 1] = pair[1] .. (c - 1) .. " " .. table.concat(col[c], " ") end
  end
  return table.concat(out, "\n") .. "\n"
end

local function unpackLine(ai, col, numbers, order)        -- the opposite of packBrain, one long line at a time
  local i, s = 0, 0
  for n in numbers:gmatch("%S+") do
    i = i + 1; n = tonumber(n)
    if col == "0" then s = s + n; order[i] = s; ai.Q[s] = { 0, 0, 0 }
    else
      local sc = ai.Q[order[i]]
      if col == "1" then sc[1] = n / 10 else sc[tonumber(col)] = sc[1] + n / 10 end
    end
  end
end

local function loadBrain(text)
  local order = {}
  for line in text:gmatch("[^\n]+") do
   local packed, col, numbers = line:match("^([bt])([0-3]) (.*)")
   if packed then unpackLine(packed == "b" and bot or topAI, col, numbers, order)
   else
    local kind, rest = line:sub(1, 1), line:sub(3)
    local a, b, c, d, e, f = rest:match("(%S+) (%S+) ?(%S*) ?(%S*) ?(%S*) ?(%S*)")
    if kind == "P" then points, eps, longest = tonumber(a), tonumber(b), tonumber(c) or 0
      blueWins, orangeWins = tonumber(d) or 0, tonumber(e) or 0
      runTime = tonumber(f) or 0
    elseif kind == "H" then history[#history + 1] = { tonumber(a), tonumber(b), tonumber(c), tonumber(d) }
    elseif kind == "B" or kind == "T" then
      local ai = (kind == "B") and bot or topAI
      ai.Q[tonumber(a)] = { tonumber(b), tonumber(c), tonumber(d) }
    end
   end
  end
end

-- Write a file safely: write to a temporary name, then rename. Renaming is instant, so the
-- web page never downloads a half-written file.
local function writeFile(path, text)
  local f = io.open(path .. ".new", "w"); f:write(text); f:close()
  os.rename(path .. ".new", path)
end

local function readFile(path)
  local f = io.open(path, "r"); if not f then return nil end
  local t = f:read("*a"); f:close(); return t
end

local function uptime() return tonumber((readFile("/proc/uptime") or "0"):match("^(%S+)")) end

local startPoints, startTime = 0, uptime()
-- (runTime is declared further up, next to points, because loadBrain needs it)
local status = "training"

local function writeStats()
  local last = history[#history] or { 0, 0, 0, 0 }
  local elapsed = uptime() - startTime
  writeFile(DIR .. "/stats.json", fmt(
    '{"points":%d,"rally":%.2f,"hard":%d,"situations":%d,"longest":%d,"exploring":%d,"pointsPerHour":%d,"runSeconds":%d,"status":"%s","time":%d}',
    points, average or 0, last[3], countSituations(), longest, floor(eps * 100 + 0.5),
    elapsed > 0 and floor((points - startPoints) / elapsed * 3600) or 0, floor(runTime), status, os.time()))
end

-- Save to flash: squash the rounded brain, check the size, copy it over the old save, then check it arrived whole.
local function saveToFlash()
  local TEMP = "/tmp/pongai-save.gz"
  local p = io.popen("gzip -c > " .. TEMP, "w"); p:write(packBrain()); p:close()
  local f = io.open(TEMP, "r"); if not f then return end
  local size = f:seek("end"); f:close()
  if size > 0 and size < FLASH_MAX then
    -- Delete the old save first: there isn't room on the flash for two copies at once.
    -- (A power cut in that split second would lose the save, but it only happens once a day.)
    os.execute("rm -f " .. FLASH .. "; cp " .. TEMP .. " " .. FLASH .. " 2>/dev/null; sync")
    if readFile(FLASH) == readFile(TEMP) then
      status = "training (saved to flash: " .. floor(size / 1024) .. " KB)"
    else
      os.remove(FLASH)                         -- half a brain is no use
      status = "training (NOT saved to flash: the router's storage is full)"
    end
  else
    status = "training (NOT saved to flash: brain is " .. floor(size / 1024) .. " KB, too big)"
  end
  os.remove(TEMP)
end

-- =====================================================================
-- SPEED TEST: "pongai bench" trains a fresh pair at FULL speed for 20 CPU seconds and reports.
-- (Doesn't touch the real brain.)
-- =====================================================================
if arg and arg[1] == "bench" then
  serve()
  local t0 = os.clock()
  while os.clock() - t0 < 20 do for _ = 1, 200 do step() end end
  print(fmt("%d points, %d steps in 20 CPU seconds = %.1f points/s, %d game seconds per second",
    points, steps, points / 20, floor(steps * DT / 20)))
  print(fmt("at 25%% CPU: about %d points per day", floor(points / 20 * 0.25 * 86400)))
  os.exit()
end

-- =====================================================================
-- START UP: carry on from where we left off, if we can
-- =====================================================================
os.execute("mkdir -p " .. DIR)
local saved = readFile(DIR .. "/brain.txt")                       -- 1. still in RAM? (trainer was restarted)
if not saved then
  local p = io.popen("zcat " .. FLASH .. " 2>/dev/null")          -- 2. saved on flash? (router was rebooted)
  saved = p:read("*a"); p:close()
end
if saved and #saved > 0 then loadBrain(saved) end
startPoints = points
if #history > 0 then average = history[#history][2] end            -- start from the last known average
serve()
writeFile(DIR .. "/brain.txt", brainText())
writeStats()

-- =====================================================================
-- MAIN LOOP: work a little, sleep a little, forever
-- =====================================================================
local lastWrite, lastFlash, lastTick = uptime(), uptime(), uptime()
while true do
  -- os.clock = CPU time this program has used. CAREFUL: it's kept in a small number that overflows
  -- (jumps back to a low/negative value) after about 2,147 CPU seconds, so "used" can suddenly be negative.
  -- We stop working if that happens, or if 3 real seconds go by, so it can never get stuck in here.
  local t0, wall0 = os.clock(), uptime()
  repeat
    for _ = 1, 200 do step() end
    local used = os.clock() - t0
  until used >= WORK or used < 0 or uptime() - wall0 >= 3
  local now = uptime()
  runTime = runTime + (now - lastTick); lastTick = now   -- add the time since last loop (work + sleep)
  eps = max(0.02, 0.5 ^ (runTime / HALF_LIFE))           -- exploring depends on how long they've trained
  if now - lastWrite >= 60 then              -- every minute: update the files the web page reads
    writeFile(DIR .. "/brain.txt", brainText())
    writeStats()
    lastWrite = now
  end
  if now - lastFlash >= 86400 or readFile(DIR .. "/save-now") then   -- every 24 hours (or when asked): save to flash
    writeFile(DIR .. "/brain.txt", brainText())
    saveToFlash(); writeStats()
    os.remove(DIR .. "/save-now")
    lastFlash = now
  end
  os.execute("sleep 1")                      -- rest, so the router stays fast
end
