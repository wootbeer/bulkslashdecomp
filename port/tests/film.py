"""Compares our Cinepak with ffmpeg's: film.py THE_BUILT_film.c FILM..."""
import subprocess, sys
import numpy as np

W, H = 288, 208
worst = 0
for path in sys.argv[2:]:
    ours = subprocess.Popen([sys.argv[1], path], stdout=subprocess.PIPE)
    theirs = subprocess.Popen(['ffmpeg', '-loglevel', 'error', '-threads', '1', '-i', path, '-fps_mode', 'passthrough',
                               '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], stdout=subprocess.PIPE)
    n = differ = 0
    while True:
        a, b = ours.stdout.read(W * H * 3), theirs.stdout.read(W * H * 3)
        if not a or not b:
            break
        a, b = np.frombuffer(a, 'u1').astype(int), np.frombuffer(b, 'u1').astype(int) & 0xF8
        differ += int((np.abs(a - b) > 8).any())
        worst = max(worst, int(np.abs(a - b).max()))
        n += 1
    print(path.split('/')[-1], n, 'pictures,', differ, 'differ by more than one step of 32; lengths', len(a), len(b), 'ours rc', ours.wait())
print('worst', worst)
