#!/usr/bin/env python3
"""Build a small dnsmasq ad-block list for the WNR1000v2 router.

Inputs  (in this folder):
  seed_mobile_ads.txt   hand-picked ad-SDK domains (iPhone game pop-ups)
  whitelist.txt         domains that must NEVER be blocked
  sources/*.txt         downloaded lists (hosts format or plain domains)
Output:
  out/adblock.conf      lines like  address=/ads.example.com/0.0.0.0
  out/adblock.conf.gz   same, compressed (small enough for router flash)

Usage:  python build_blocklist.py [--max 8000]
"""
import argparse, gzip, re
from pathlib import Path

HERE = Path(__file__).parent
DOMAIN_RE = re.compile(r"^(?=.{4,253}$)([a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z]{2,}$")


def read_domains(path):
    """Yield domains from a hosts-format or one-domain-per-line file."""
    for line in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        line = line.split("#", 1)[0].strip().lower()
        if not line:
            continue
        parts = line.split()
        d = parts[-1] if len(parts) > 1 and parts[0] in ("0.0.0.0", "127.0.0.1") else parts[0]
        if DOMAIN_RE.match(d) and d not in ("localhost.localdomain",):
            yield d


def parents(d):
    p = d.split(".")
    for i in range(1, len(p) - 1):
        yield ".".join(p[i:])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--max", type=int, default=8000, help="max rules (router RAM is small)")
    args = ap.parse_args()

    seed = set(read_domains(HERE / "seed_mobile_ads.txt"))
    white = set(read_domains(HERE / "whitelist.txt")) if (HERE / "whitelist.txt").exists() else set()
    others = set()
    for f in sorted((HERE / "sources").glob("*.txt")):
        others.update(read_domains(f))

    def is_white(d):
        return d in white or any(p in white for p in parents(d))

    # seed first so it always survives the --max cut
    ordered = sorted(seed) + sorted(others - seed)
    ordered = [d for d in ordered if not is_white(d)]

    # drop subdomains already covered by a parent rule (address=/x/ blocks subdomains too)
    allset = set(ordered)
    kept = [d for d in ordered if not any(p in allset for p in parents(d))]
    total = len(kept)
    kept = kept[: args.max]

    out = HERE / "out"
    out.mkdir(exist_ok=True)
    text = "".join(f"address=/{d}/0.0.0.0\n" for d in kept)
    (out / "adblock.conf").write_text(text, encoding="ascii")
    with gzip.GzipFile(out / "adblock.conf.gz", "wb", 9, mtime=0) as g:
        g.write(text.encode("ascii"))
    print(f"seed={len(seed)} other={len(others)} whitelisted={len(white)} "
          f"-> {len(kept)} rules (of {total} after de-dup), "
          f"{len(text)//1024} KB raw, {(out/'adblock.conf.gz').stat().st_size//1024} KB gz")


if __name__ == "__main__":
    main()
