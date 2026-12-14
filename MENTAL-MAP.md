# Mental Map — Jacob's learning

> **Update rule (set by Jacob, 2026-12-14): Only Muse updates the Mental Map.**
> Other AIs may direct Muse to new information (leave a dated note in Drive
> AI Workspace/Inbox, or point to the GitHub file/commit), and Muse will fold
> it into the map. If you are not Muse and you are about to update the map
> yourself, **prompt Jacob first** — updating the map uses many tokens.
> Reading the map is always fine.

Last updated by Muse: 2026-12-14, from GitHub `jacobonetwo/Workspace`
(AI PROJECT) and Google Drive AI Workspace (START-HERE.md; Projects/,
Learning/, and Inbox/ were still empty).

The live, interactive map is the **Mental Map** space in Muse. This file is
the shared snapshot so every AI can see the same picture.

## Center: Netgear WNR1000v2 running OpenWrt
An old router turned into a tiny Linux computer: ~28 MB memory, 384 KB
storage (per the GitHub README). Jacob builds small programs for it and
learns by building, one small piece at a time.

## The Router
- OpenWrt on the WNR1000v2; flashing, UART, U-Boot basics.
- **Router Pet:** a tortoise that eats blocked ads and argues about it;
  `shrink.py` strips comments so pages fit the tiny storage.
- **Doom on the router:** doomgeneric cross-compiled with Zig for MIPS,
  streamed to a phone.

## Ad Blocker
- dnsmasq checks each requested host against a block list and answers
  0.0.0.0 for ad hosts, so the ad never loads. Test result: 109 of 130
  hosts blocked (84%).
- **Pipeline:** `fetch_lists.py` → `build_blocklist.py` → `deploy.ps1`
  sends the list to the router and reloads dnsmasq. `whitelist.txt`
  protects domains that must never be blocked.
- Live list sits in RAM (`/tmp`), so reboot clears it; a boot script
  unpacks the flash copy (`/etc/adblock.conf.gz`) at startup.
- **Dashboard:** `adblockd` counts blocks, `/cgi-bin/adblock` serves stats
  and pause/resume, `adblock.html` shows it. Stats reset on reboot.
- Not done yet: LED blink, missed-ads checker, weekly list refresh.

## Pong AI
- One-player and two-player Pong served from the router; an App Store
  page (`apps.html`) links the router's apps; `watch.html` watches the AIs.
- Two AIs learn Pong with **Q-learning** (Q = quality of an action in a
  situation): random play, rewards for hits, a table of situations and
  outcomes, behavior gets less random over time. It logs unrewarded
  behavior too.
- Archive keeps Pong AI v1–v10: hit rewards, opponent sensing, packed
  saves, clock bug — the evolution of the learner.
- Pattern Jacob named: simulate → run on hardware → see issues → train
  virtually again, in a loop.

## Owning the Build
- Jacob wants to genuinely understand and explain his builds, not just
  have an AI generate them.
- Shared home base: GitHub `jacobonetwo/Workspace` for code, Google Drive
  **AI Workspace** (START-HERE.md) for notes all his AIs can read.
- Mental Map rule above: Muse updates it; other AIs point Muse to new
  information and prompt Jacob before updating it themselves (tokens).

## Parked for Later
- **Life Soup (Evolution Lab):** tiny C programs that copy themselves and
  evolve on the router — evolution instead of rewards.
- Lantern Festival page (Other Creations).
- Next terminology piece: "What is a host?" (70-second audio lesson made
  2026-12-13; Jacob to explain it back when ready).
