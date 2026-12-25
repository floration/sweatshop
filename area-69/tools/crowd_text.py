# The third batch's profiles and conversations: tools/crowd_a.txt, _b, _c, _d (the aliens) -> src/crowd.h.   blender -b -P tools/crowd_text.py
#   @id|NAME|kind|age|away|seeks|voice pitch|three interests|home love hate|taste: warmth weird flirt menace jokes
#   the profile text, then eight blocks (four chats, four moments of a date):  ? line   + good / reaction   = okay / reaction   - bad / reaction
#   L at the place they love  H hate  O other  g good  m so-so  b bad  s going steady  G the Gala  D doom
import os, re
T = os.path.dirname(os.path.abspath(__file__)); out = ['// Made by tools/crowd_text.py from tools/crowd_a.txt, crowd_b.txt, crowd_c.txt and crowd_d.txt, change it there.']; n = 0; bad = 0
q = lambda s: '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
for f in 'abcd':
    text = open(os.path.join(T, f'crowd_{f}.txt'), encoding='utf-8').read()
    for ch in sorted(set(text)):
        if ch != '\n' and not 32 <= ord(ch) < 127: print('LETTER', f, repr(ch)); bad += 1
    for b in text.split('\n@' if text[0] != '@' else '@'):
        if not b.strip(): continue
        L = [l for l in b.strip().split('\n') if l]; h = L[0].split('|'); assert len(h) == 10, h; talks, tags = [], {}
        for l in L[2:]:
            k, s = l[0], l[2:]; assert l[1] == ' ', l
            if k == '?': talks.append([s])
            elif k in '+=-': a, r = s.split(' / ', 1); talks[-1].append((a, r, {'+': 'G', '=': 'O', '-': 'B'}[k]))
            else: tags[k] = s
        assert len(talks) == 8 and all(len(t) == 4 and ''.join(x[2] for x in t[1:]) == 'GOB' for t in talks), (h[0], [len(t) for t in talks]); assert set(tags) == set('LHOgmbsGD'), h[0]
        home, love, hate = h[8].split(); assert love != hate
        talk = lambda t: '{' + q(t[0]) + ',\n    {' + ', '.join('{%s, %s, %s}' % (q(a), g, q(r)) for a, r, g in t[1:]) + '}}'
        out.append('{%s, %s,\n %s, P_%s, P_%s, P_%s, {%s}, %sf,\n {%s},\n {%s},\n %s},' % (', '.join(map(q, h[:6])), q(L[1]), ' | '.join('BIT(%s)' % x for x in h[7].split()), home, love, hate, ', '.join(h[9].split()), h[6] if '.' in h[6] else h[6] + '.0', ',\n  '.join(map(talk, talks[:4])), ',\n  '.join(map(talk, talks[4:])), ',\n '.join(q(tags[k]) for k in 'LHOgmbsGD'))); n += 1
open(os.path.join(T, '..', 'src', 'crowd.h'), 'w', newline='\n').write('\n'.join(out) + '\n'); print('CROWD', n, 'bad letters', bad)
