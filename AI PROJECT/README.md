# AI PROJECT: things running on an old router

Apps for a Netgear WNR1000v2 running OpenWrt 14.07. It has 28 MB of memory and 384 KB of storage.
The scripts reach it with `ssh router`, so you need your own `router` entry in your SSH settings. No passwords or keys are stored here.

| Folder | What's in it |
|---|---|
| `00 - Ideas & Notes` | Mind maps of ideas |
| `01 - Ad Blocker` | Blocks ads for the whole Wi-Fi |
| `02 - Pong & App Store` | Two-phone Pong, two AIs that learn it, and the App Store page |
| `03 - Router Pet` | A tortoise that eats blocked ads and argues about it |
| `04 - Games & Streaming` | Doom running on the router, streamed to a phone |
| `05 - Evolution Lab` | Life Soup: tiny programs that copy themselves and evolve |
| `06 - Other Creations` | Other pages |
| `Archive` | Older versions |

## Files you need to make or download
- **Ad blocker list:** run `fetch_lists.py`, then `build_blocklist.py`.
- **Small pages for the router:** `03 - Router Pet/shrink.py` removes the comments from a page. Usage is at the top of the file.
- **Doom:** put [doomgeneric](https://github.com/ozkl/doomgeneric) in `source/doomgeneric-master`, Zig 0.14.1 in `tools`, and a Doom game file in `game-file/newdoom1.wad` (this used squashware 1.3). Create empty `build` and `to-router/doom` folders, then run `build.sh`.
- **Life Soup:** create an empty `build` folder, then run `build.sh`. It uses the same Zig from the Doom folder.
