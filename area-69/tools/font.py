# The fonts, zlib packed so the exes stay small: blender -b -P tools/font.py
# assets/crt.ttf.z is the TV font of the app. assets/fonts.bin is what the font picker of the dates has to offer (F1, src/dates/dev.h):
# the number of fonts, then name (32), offset, packed size for each, then the packed files. To add one, put its zip in uploads and a line in PICK.
import os, struct, zipfile, zlib
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); U = os.path.join(R, 'uploads')
d = open(os.path.join(U, 'Samsung_CRT_TV_extremely_close_to_3x.ttf'), 'rb').read(); z = zlib.compress(d, 9)
open(os.path.join(R, 'assets', 'crt.ttf.z'), 'wb').write(z); print('FONT OK', len(d), len(z))
PICK = [('Bigdex', 'bigdex', 'Bigdex.ttf'), ('Suplexmentary Comic', 'suplexmentary_comic_nc', 'Suplexmentary Comic NC.ttf'), ('Canted FX', 'canted_fx', 'CantedFX Regular.otf'), ('Canted FX Bold', 'canted_fx', 'CantedFX Bold.otf'),
        ('Jreeng', 'jreeng', 'Jreeng.ttf'), ('Loosey Sans', 'loosey_sans', 'Loosey Sans.otf'), ('Chekharda', 'chekharda', 'Chekharda-BoldItalic.ttf'), ('Virus Killer', 'virus_killer', 'Virus Killer.ttf'),
        ('Ambambo', 'ambambo', 'Ambambo Regular.ttf'), ('Ambambo Bold', 'ambambo', 'Ambambo Bold.ttf'), ('Ambambo Italic', 'ambambo', 'Ambambo Italic.ttf'),
        ('Scream It Loud', 'vtc_scream_it_loud', 'VTC ScreamItLoud Regular.ttf'), ('Scream Outline', 'vtc_scream_it_loud', 'VTC ScreamItLoud Outline Regular.ttf'), ('Scream Outline Italic', 'vtc_scream_it_loud', 'VTC ScreamItLoud Outline Italic.ttf'),
        ('Scream Sliced', 'vtc_scream_it_loud', 'VTC ScreamItLoudSliced Regular.ttf'), ('Scream Sliced Italic', 'vtc_scream_it_loud', 'VTC ScreamItLoudSliced Italic.ttf')]
at = 4 + 40 * len(PICK); head = struct.pack('<I', len(PICK)); body = b''
for n, a, f in PICK: q = zlib.compress(zipfile.ZipFile(os.path.join(U, a + '.zip')).read(f), 9); head += struct.pack('<32sII', n.encode(), at + len(body), len(q)); body += q
open(os.path.join(R, 'assets', 'fonts.bin'), 'wb').write(head + body); print('PICKER OK', len(PICK), len(head + body))
