# Cuts everything from a router program that isn't needed to run it (debugging notes and the index of them)
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
ph, = struct.unpack('>I', d[28:32]); size, n = struct.unpack('>HH', d[42:46]); end = 0
for i in range(n):
    kind, off, _, _, filesz = struct.unpack('>5I', d[ph + i*size: ph + i*size + 20])
    if kind == 1: end = max(end, off + filesz)
d[32:36] = bytes(4); d[46:52] = bytes(6)
open(sys.argv[1], 'wb').write(d[:end])
