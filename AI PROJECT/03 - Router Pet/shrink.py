# Makes the small copies of the web pages that go on the router.
# It only removes comments, blank lines and indentation, so the pages work exactly the same.
# Always edit the readable file, then run:  python shrink.py index.html router/index.html
import re, sys

def js(code):
    out, i, last = [], 0, ''                       # last = the last real character, to tell "divide" from "start of a pattern"
    while i < len(code):
        c = code[i]
        if c in '\'"`' or (c == '/' and code[i+1] not in '/*' and (last == '' or last in '(,=:[!&|?{};+')):
            j, square = i + 1, False               # copy a whole string or pattern untouched
            while code[j] != c or square:
                if code[j] == '\\': j += 1
                elif c == '/' and code[j] in '[]': square = code[j] == '['
                j += 1
            out.append(code[i:j+1]); i = j + 1; last = c; continue
        if code.startswith('//', i): i = code.find('\n', i) if '\n' in code[i:] else len(code); continue
        if code.startswith('/*', i): i = code.index('*/', i) + 2; continue
        out.append(c); i += 1
        if not c.isspace(): last = c
    return tidy(''.join(out))

def tidy(t): return '\n'.join(l.strip() for l in t.split('\n') if l.strip())

t = open(sys.argv[1], encoding='utf-8').read()
if sys.argv[1].endswith('.js'): t = js(t)
else:
    t = re.sub(r'<!--.*?-->', '', t, flags=re.S)
    t = '\x00'.join(js(p) if k % 2 else tidy(p) for k, p in enumerate(re.split(r'(?<=<script>)(.*?)(?=</script>)', t, flags=re.S))).replace('\x00', '\n')
open(sys.argv[2], 'w', encoding='utf-8', newline='').write(t + '\n')
