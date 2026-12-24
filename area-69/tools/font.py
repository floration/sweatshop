# The display font, zlib packed so the exe stays small (400 KB of little squares becomes a few): blender -b -P tools/font.py
import os, zlib
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
d = open(os.path.join(R, 'uploads', 'Samsung_CRT_TV_extremely_close_to_3x.ttf'), 'rb').read(); z = zlib.compress(d, 9)
open(os.path.join(R, 'assets', 'crt.ttf.z'), 'wb').write(z); print('FONT OK', len(d), len(z))
