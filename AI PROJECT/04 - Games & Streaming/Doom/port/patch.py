# Our small changes to Doom's code. Safe to run twice.
import sys, os
src = sys.argv[1]
def change(name, old, new):
    p = os.path.join(src, name); s = open(p, newline='', encoding='latin-1').read()
    if new in s: return
    assert s.count(old) == 1, (name, s.count(old), old)
    open(p, 'w', newline='', encoding='latin-1').write(s.replace(old, new))
# 1. Let us choose Doom's memory in KB (it only allowed whole MB)
change('i_system.c', '    zonemem = AutoAllocMemory(size, default_ram, min_ram);',
 '    p = M_CheckParmWithArgs("-kb", 1);   /* ROUTER: memory size in KB */\n'
 '    if (p > 0) { *size = atoi(myargv[p+1]) * 1024; zonemem = malloc(*size); if (!zonemem) I_Error("Not enough memory"); }\n'
 '    else zonemem = AutoAllocMemory (size, default_ram, min_ram);')
# 2. A typo in the original that only shows up on big-endian chips like the router's
change('i_video.c', 'swapeLE16', 'swapLE16')
# 3. Doom often woke up just as the next moment was ready, missed it, and drew the old one again.
#    Checking first means it no longer draws everything twice.
change('d_loop.c', '\tif (I_GetTime() / ticdup - entertic > 0)\n',
 '\tif (lowtic >= gametic/ticdup + counts) break;   /* ROUTER: the next moment is ready, play it */\n\n'
 '\tif (I_GetTime() / ticdup - entertic > 0)\n')
