#!/usr/bin/env python3
"""Writes src/pics.rc, which puts everything in pics/ inside the exe. Run it after adding a picture."""
import os
here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
names = sorted(f[:-4] for f in os.listdir(os.path.join(here, "pics")) if f.endswith(".jpg"))
with open(os.path.join(here, "src", "pics.rc"), "w", newline="\n") as o:
    for n in names:
        o.write('P_%s RCDATA "../pics/%s.jpg"\n' % (n.replace("-", "_"), n))
