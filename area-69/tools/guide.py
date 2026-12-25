# The spoiler guide for the dates: every card, every date, its one solution and the trick in it, as one web page.
#   1. files obj\autotest_dates and obj\guide, then build.bat   -> obj/guide.txt, the solver's own moves
#   2. blender -b -P tools/guide.py [-- check 6 11 ...]         -> dates_guide.html; with check it prints those solutions in short
# The tricks are written by hand in tools/tricks.txt: look at them again whenever the numbers of a date change.
import re, os, sys, struct, base64, html
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); rd = lambda *p: open(os.path.join(ROOT, *p), encoding='utf-8', errors='replace').read()
cards, src = rd('src', 'dates', 'cards.h'), rd('src', 'dates', 'puzzles.h'); ids = [i for i in re.findall(r'C_[A-Z]+', cards.split('enum {')[1].split('}')[0]) if i != 'C_COUNT']
CARD = re.findall(r'^  \{"([^"]+)", (TALK|ARG|JOKE), (\w+), "([^"]*)"', cards, re.M); assert len(CARD) == len(ids); NAME = {i: c[0] for i, c in zip(ids, CARD)}; KIND = {c[0]: c[1] for c in CARD}; NO = {c[0]: i for i, c in enumerate(CARD)}
numbered = lambda n: KIND[n] == 'TALK' or 'this card\'s number' in CARD[NO[n]][3] or 'this number' in CARD[NO[n]][3]
blob = open(os.path.join(ROOT, 'assets', 'dates.bin'), 'rb').read(); PIC = {}
for k in range(struct.unpack_from('<I', blob, 4)[0]): n, at, size = struct.unpack_from('<24sII', blob, 8 + 32 * k); PIC[n.rstrip(b'\0').decode()] = 'data:image/jpeg;base64,' + base64.b64encode(blob[at:at + size]).decode()
WHO = dict(re.findall(r'\{"([^"]+)", "(who_\w+)"\}', src)); put = lambda t: [(NAME[c], int(n), r) for c, n, r in re.findall(r'\{(C_\w+), (\d+), (\w+)\}', t)]
Z = [(m[0], m[1], m[2], int(m[3]), put(m[4]), put(m[5]), put(m[6]), re.findall(r'\{(G_\w+), (\w+), (\d+)\}', m[7])) for m in re.findall(r'\{"([^"]+)", "([^"]+)", "([^"]+)", (\d+), 1, \d,\s*\{(.*?)\},\s*\{(\{C_.*?\}|)\}, \{(.*?)\}, \{(\{G_.*?\})\}\}', src, re.S)]
T = dict(l.split('|', 1) for l in rd('tools', 'tricks.txt').split('\n') if l and l[0] != '#'); S = [b.split('\n') for b in re.split(r'^D\|', rd('obj', 'guide.txt'), flags=re.M)[1:]]; assert len(Z) == len(S) == len(T) == 180, (len(Z), len(S), len(T))
ROW = ('their deep talk', 'their small talk', 'your small talk', 'your deep talk'); e = html.escape; num = lambda n, s: f'{n} {s}' if numbered(n) else n
def place(j, n): return '' if n < 2 else ', the leftmost card' if j == 0 else ', the rightmost card' if j == n - 1 else f', card {j + 1} from the left'
def moves(b):                                          # [(round, what you do, card, [what happens])]
    out = []; rnd = 1; out.append([1, None, None, []]); say = True
    for l in b[1:]:
        f = l.split('|')
        if f[0] == 'M':
            card, s, row, pos, n = f[2], int(f[3]), int(f[4]), int(f[5]), int(f[6]); t = num(card, s)
            if row >= 0: t += ' in ' + ROW[row][5:] + ('' if not n else ', left end' if pos == 0 else ', right end' if pos == n else f', place {pos + 1} from the left')
            if f[7] == 'ROW': t += ' on ' + ROW[int(f[8])]
            elif f[7] == 'PILE': t += ', take ' + f[8]
            elif f[7] == 'CARD': R = int(f[10]); t += ' on ' + ('your ' if R > 1 else '') + num(f[8], int(f[9])) + (f' ({ROW[R]}{place(int(f[11]), int(f[12]))})')
            out[-1][1], out[-1][2] = t, card
        elif f[0] == 'E':
            r = re.match(r'Round (\d+)\.', f[1])
            if r: out.append([int(r[1]), None, None, []]); continue
            if not f[1].startswith(('You ', 'The countdown')): out[-1][3].append(f[1])
    return out
M = [moves(b) for b in S]
if 'check' in sys.argv:
    for a in sys.argv[sys.argv.index('check') + 1:]: i = int(a) - 1; print(f'{a} {Z[i][1]}: ' + ' / '.join(f'{r} {t or "pass"}' for r, t, _, _ in M[i])); print('    ', T[a])
assert not [i for i, b in enumerate(S) if 'X' in b]
def left(i):                                           # cards of the hand and the pile that are never played
    a = [c[0] for c in Z[i][5] + Z[i][6]]
    for _, _, c, _ in M[i]:
        if c: a.remove(c)
    return a
L = [left(i) for i in range(180)]; twice = [i for i in range(0, 180, 3) if any(t and t.startswith('Punchline') and 'on your The Long Game' in t for _, t, _, _ in M[i])]; double = [i for i in range(0, 180, 3) if any(t and t.startswith('Inside Joke') and 'on your The Long Game' in t for _, t, _, _ in M[i])]
use = {c[0]: sum(any(x[0] == c[0] for x in z[4] + z[5] + z[6]) for z in Z) for c in CARD}
print('LONG GAME: thrown with Punchline in', len(twice), 'of 60 hard dates, doubled in', len(double), ', both in', len(set(twice) & set(double)), '| of the last 42 beings', len([i for i in set(twice) & set(double) if i >= 54])); print('USE', sorted(use.items(), key=lambda x: x[1])); print('DECOYS', sum(bool(l) for l in L), 'PASS', [i + 1 for i in range(180) if any(t is None for _, t, _, _ in M[i])])
css = '''@font-face{font-family:B;src:url(data:font/otf;base64,%s)}*{box-sizing:border-box}body{margin:0;background:#17120f;color:#e6dccb;font:15px/1.5 Verdana,Arial,sans-serif}main{max-width:1180px;margin:0 auto;padding:24px 18px 80px}h1,h2,h3{font-family:B,Verdana;font-weight:400;margin:0;color:#f1e6cf}h1{font-size:40px}h2{font-size:28px;margin:56px 0 6px}h3{font-size:21px}p{margin:6px 0}
.cards{display:grid;grid-template-columns:repeat(auto-fill,minmax(168px,1fr));gap:18px;margin-top:16px}.card img{width:100%%;display:block;border-radius:6px}.card b{display:block;margin-top:7px;color:#f1e6cf}.card span{font-size:13px}.dim{color:#a89a86;font-size:13px}
nav{display:grid;grid-template-columns:repeat(auto-fill,minmax(76px,1fr));gap:8px;margin-top:14px}nav a{color:#c9bba4;font-size:10px;text-align:center;text-decoration:none;overflow-wrap:anywhere}nav a:hover{color:#fff}nav img{width:100%%;border-radius:8px;display:block}
.who{display:flex;gap:16px;align-items:center;margin:60px 0 8px;scroll-margin-top:12px}.who img{width:84px;border-radius:10px}.who h2{margin:0}.date{background:#221b17;border-radius:10px;padding:16px 20px;margin:12px 0}.date em{color:#b7a993}.set{font-size:13px;margin:10px 0;display:grid;grid-template-columns:120px 1fr;gap:2px 10px}.set i{color:#a89a86;font-style:normal}
.trick{background:#3a2a1f;border-radius:8px;padding:10px 14px;margin:12px 0}summary{cursor:pointer;color:#d9b77a}ol{list-style:none;padding:0;margin:8px 0 0}li{margin:7px 0;padding-left:74px;position:relative}li>u{position:absolute;left:0;text-decoration:none;color:#a89a86}li small{display:block;color:#a89a86;font-size:12.5px}''' % base64.b64encode(open(os.path.join(ROOT, 'assets', '256_bytes.otf'), 'rb').read()).decode()
KN = {'TALK': 'Talking point', 'ARG': 'Argument', 'JOKE': 'Joke'}; h = [f'<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>AREA 69 dates: the spoiler guide</title><style>{css}</style><main><h1>AREA 69 dates</h1><p>All {len(CARD)} cards and all 180 dates, with the trick and the one order of cards that wins. Full of spoilers.</p>']
h.append('<p class="dim">You play one card per round, and you may pass. Talking points stay on the table, arguments and jokes are used up. Where a card goes or whom it hits is one way that works; the order of the cards is the only one that does.</p>')
def deck(t, sub, cs): h.append(f'<h2>{t}</h2><p class="dim">{sub}</p><div class="cards">' + ''.join(f'<div class="card"><img src="{PIC["c%02d" % NO[c[0]]]}" alt=""><b>{e(c[0])}</b><span class="dim">{"" if c[2] == "NONE" else c[2].capitalize() + ", "}in {use[c[0]]} {"date" if use[c[0]] == 1 else "dates"}</span><br><span>{e(c[3]) or "Does nothing. It is just in the way."}</span></div>' for c in cs) + '</div>')
yours = {x[0] for z in Z for x in z[5] + z[6]} | {x[0] for z in Z for x in z[4] if x[2].endswith('_Y')}; both = {x[0] for z in Z for x in z[4] if x[2].endswith('_T')}
for k, t, s in (('TALK', 'Your talking points', 'They go in one of your rows and stay until their number is 0.'), ('ARG', 'Arguments', 'One use, one target.'), ('JOKE', 'Jokes', 'One use, and usually the clever part.')): deck(t, s, [c for c in CARD if c[1] == k and c[0] in yours])
deck('What they put on the table', 'Some of these are cards you get to play as well.', [c for c in CARD if c[0] in both])
rest = [c for c in CARD if c[0] not in yours | both]; print('NOWHERE', [c[0] for c in rest])
if rest: deck('In no date yet', 'Finished, but no date uses them.', rest)
slug = lambda w: re.sub(r'\W+', '-', w.lower()); order = list(dict.fromkeys(z[0] for z in Z)); h.append('<h2>The dates</h2><p class="dim">Three each: hard, medium, easy. The more they like you, the easier it gets.</p><nav>' + ''.join(f'<a href="#{slug(w)}"><img src="{PIC[WHO[w]]}" alt="">{e(w)}</a>' for w in order) + '</nav>')
def row(cs, r=None): return ', '.join(e(num(n, s)) for n, s, q in cs if r is None or q == r)
for i, (w, t, brief, rounds, tab, hand, pile, goals) in enumerate(Z):
    if i % 3 == 0: h.append(f'<div class="who" id="{slug(w)}"><img src="{PIC[WHO[w]]}" alt=""><h2>{e(w)}</h2></div>')
    g = ' and '.join({'G_CLEAR': 'clear their side', 'G_KEEP': 'keep ' + NAME.get(c, '') + ' alive', 'G_TOTAL': f'your cards add up to {k} or more'}[a] for a, c, k in goals)
    sets = [('Goal', e(g[0].upper() + g[1:]) + f', {rounds} rounds')] + [(ROW[q][0].upper() + ROW[q][1:], row(tab, r)) for q, r in enumerate(('DEEP_T', 'SMALL_T', 'SMALL_Y', 'DEEP_Y')) if row(tab, r)] + [('Your hand', row(hand))] + ([('Draw pile', row(pile))] if pile else []) + ([('Never played', e(', '.join(L[i])))] if L[i] else [])
    h.append(f'<section class="date"><h3>{e(t)}</h3><span class="dim">{("Hard", "Medium", "Easy")[i % 3]}, number {i + 1}</span><p><em>{e(brief)}</em></p><div class="set">' + ''.join(f'<i>{a}</i><span>{b}</span>' for a, b in sets) + f'</div><div class="trick">{e(T[str(i + 1)])}</div><details><summary>Solution, move by move</summary><ol>' + ''.join(f'<li><u>Round {r}</u>{e(t_) if t_ else "Pass, just ring the bell"}<small>{e(" ".join(x))}</small></li>' for r, t_, _, x in M[i]) + '</ol></details></section>')
out = os.path.join(ROOT, 'dates_guide.html'); open(out, 'w', encoding='utf-8', newline='\n').write(''.join(h) + '</main></html>'); print('GUIDE', os.path.getsize(out))
