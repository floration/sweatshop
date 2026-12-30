# one-off edits
import os
d = os.path.dirname(os.path.abspath(__file__))
def sub(f, *r):
    p = os.path.join(d, f); s = open(p, encoding='utf-8').read()
    for a, b in r:
        assert s.count(a) == 1, (f, s.count(a), a[:70]); s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', newline='\n').write(s)
sub('text.js', ("yell(.34, .235, '428", "yell(.34, .262, '428"), ("{ size: 42 })]", "{ size: 40 })]"))
sub('page.html', ("T('IN THE SKY', 985, 612, 160,", "T('IN THE SKY', 975, 612, 152,"))
