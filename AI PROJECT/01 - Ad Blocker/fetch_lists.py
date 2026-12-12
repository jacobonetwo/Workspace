#!/usr/bin/env python3
"""Download the public ad-server list into sources/ (about 100 KB).
Source: Peter Lowe's Ad and tracking server list, https://pgl.yoyo.org/adservers/
Then run:  python build_blocklist.py ; .\\deploy.ps1
"""
import urllib.request
from pathlib import Path

URL = "https://pgl.yoyo.org/adservers/serverlist.php?hostformat=hosts&showintro=0&mimetype=plaintext"
dest = Path(__file__).parent / "sources" / "peterlowe.txt"
dest.parent.mkdir(exist_ok=True)
data = urllib.request.urlopen(URL, timeout=30).read()
dest.write_bytes(data)
print(f"saved {dest} ({len(data)//1024} KB)")
