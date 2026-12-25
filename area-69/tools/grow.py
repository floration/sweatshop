# Puts what src/dates/grow.h found (obj/grow*.txt) into src/dates/puzzles.h:  blender -b -P tools/grow.py
# Of the finds for a date it takes one that suits its place (an easy one shouldn't be nasty) and whose cards aren't everywhere already.
import re, os, glob, collections
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); F = os.path.join(ROOT, 'src', 'dates', 'puzzles.h')
C = re.findall(r'C_[A-Z]+', open(os.path.join(ROOT, 'src', 'dates', 'cards.h')).read().split('enum {')[1].split('}')[0]); R = ('DEEP_T', 'SMALL_T', 'SMALL_Y', 'DEEP_Y')
src = open(F, encoding='utf-8').read(); at = src.index('PUZZLES = {\n') + len('PUZZLES = {\n'); end = src.index('\n};', at); E = [m for m in re.split(r'(?m)^(?=  \{")', src[at:end + 1]) if m.strip()]; assert len(E) == 180, len(E)
hits = collections.defaultdict(list); seen = set()
for f in sorted(glob.glob(os.path.join(ROOT, 'obj', 'grow*.txt'))):
    for l in open(f):
        if l.startswith('GROW ') and l.split()[1].isdigit(): seen.add(int(l.split()[1]))
        if not l.startswith('HIT|'): continue
        q = l.rstrip('\n').split('|'); cs = lambda s: [tuple(map(int, w.split(':'))) for w in s.split()]; hits[int(q[1])].append(dict(D=float(q[2]), N=float(q[3]), r=q[4].split(), t=cs(q[5]), h=cs(q[6]), p=cs(q[7]), k=int(q[8]), sc=float(q[9]), way=q[10]))
old = lambda i: collections.Counter(re.findall(r'C_[A-Z]+', E[i].split('\n', 1)[1])); use = collections.Counter(); picked = {}
for i in sorted(hits, key=lambda i: len(hits[i])):
    def cost(h):
        new = collections.Counter(C[c[0]] for c in h['t'] + h['h'] + h['p']) - old(i); want = (3, 4.2, 3.2)[i % 3]
        return abs(h['N'] - want) * (1 if h['N'] > want else 1.6) + sum(use[c] for c in new) * .12 - h['sc'] * .15
    h = picked[i] = min(hits[i], key=cost)
    for c in collections.Counter(C[c[0]] for c in h['t'] + h['h'] + h['p']) - old(i): use[c] += 1
for i, h in picked.items():
    head = re.match(r'  \{"(?:[^"]*)", "(?:[^"]*)", "(?:[^"]*)", ', E[i]).group(0); goals = E[i][E[i].rindex('{{G_'):].rstrip().rstrip(',')
    if h['k']: goals = re.sub(r'\{G_TOTAL, 0, \d+\}', '{G_TOTAL, 0, %d}' % h['k'], goals)
    w = lambda L, foe: '{' + ', '.join('{%s, %d, %s}' % (C[c], v, R[z] if foe else '0') for c, v, z in L) + '}'
    E[i] = head + ', '.join(h['r']) + ',\n    ' + w(h['t'], 1) + ',\n    ' + w(h['h'], 0) + ', ' + w(h['p'], 0) + ', ' + goals + ',\n'
open(F, 'w', encoding='utf-8', newline='\n').write(src[:at] + ''.join(E) + src[end + 1:])
for t, n in ((0, 'hard'), (1, 'medium'), (2, 'easy')):
    v = [h for i, h in picked.items() if i % 3 == t]
    if v: print(n, len(v), 'hardness %.2f' % (sum(h['D'] for h in v) / len(v)), 'thinker %.2f' % (sum(h['N'] for h in v) / len(v)), 'highest', max(h['N'] for h in v))
print('NEW CARDS', use.most_common()); print('NOTHING FOUND FOR', sorted(seen - set(hits)))
