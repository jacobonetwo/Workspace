# Ad Blocker (router DNS blocking)

Router: `ssh router` (192.168.2.1). The list lives in the router's RAM (`/tmp/dnsmasq.d/adblock.conf`), so a reboot clears it.

| File | What it does |
|---|---|
| `seed_mobile_ads.txt` | Hand-picked ad domains for free mobile games |
| `whitelist.txt` | Domains that must never be blocked |
| `fetch_lists.py` | Downloads the public list into `sources/` (optional) |
| `build_blocklist.py` | Builds `out/adblock.conf` (+ `.gz` for flash) |
| `deploy.ps1` | Sends it to the router and reloads dnsmasq. `-Remove` undoes it |

Update: `python build_blocklist.py` then `.\deploy.ps1`.
Something broke? Add its domain to `whitelist.txt`, rebuild, redeploy. Or run `.\deploy.ps1 -Remove`.

Router side (all stored in flash, see `router/`): `adblockd` counts blocks, `/cgi-bin/adblock` serves stats and pause/resume, `adblock.html` is the dashboard.
**Dashboard: http://192.168.2.1/adblock.html**  (anyone on the home network can open it and pause blocking).
Boot script `router-adblock.init` -> `/etc/init.d/adblock` unpacks `/etc/adblock.conf.gz` into RAM at startup.

Not done yet: stats history survives only until a reboot (RAM), LED blink, missed-ads checker, weekly list refresh. Updating the stored flash list means re-pushing `out/adblock.conf.gz` to `/etc/adblock.conf.gz`.
