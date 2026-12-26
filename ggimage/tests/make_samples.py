# Writes images in many variants with the reference libraries inside Blender (OpenImageIO: libjpeg-turbo, libwebp, libtiff, libpng)
# and next to each the pixels those libraries read back. build.bat runs it once for the self test: blender -b -P tests/make_samples.py -- obj/ref
import os
import struct
import sys
import numpy as np
import OpenImageIO as oiio

out = sys.argv[sys.argv.index("--") + 1]
os.makedirs(out, exist_ok=True)
rng = np.random.default_rng(3)


def picture(w, h):
    y, x = np.mgrid[0:h, 0:w].astype(np.float64)
    s = max(w, h, 8)
    r = 0.5 + 0.5 * np.sin((x * x + y * y) / s * 0.35)
    g = x / max(1, w - 1) * 0.7 + 0.3 * (((x // 7).astype(int) ^ (y // 5).astype(int)) & 1)
    b = 0.5 + 0.4 * np.cos(x / 9.0) * np.sin(y / 13.0)
    p = np.stack([r, g, b], -1)
    noisy = (x > w * 0.6) & (y > h * 0.5)
    p[noisy] = rng.random((int(noisy.sum()), 3))
    p[(x < w * 0.25) & (y > h * 0.7)] = (0.9, 0.2, 0.1)
    return p


def alpha(w, h):
    y, x = np.mgrid[0:h, 0:w].astype(np.float64)
    a = np.clip(1.4 - np.hypot(x / max(1, w) - 0.5, y / max(1, h) - 0.5) * 2.6, 0, 1)
    a[(x < w * 0.1)] = 0
    return a


failed = []


def reference(name):
    path = os.path.join(out, name)
    config = oiio.ImageSpec()
    config["oiio:UnassociatedAlpha"] = 1
    config["oiio:RawColor"] = 1
    f = oiio.ImageInput.open(path, config)
    if not f:
        failed.append(name + " read: " + oiio.geterror())
        return
    s = f.spec()
    px = f.read_image(0, 0, 0, s.nchannels, "uint8")
    f.close()
    if px is None:
        failed.append(name + " pixels")
        return
    px = np.asarray(px).reshape(s.height, s.width, s.nchannels)
    full = np.full((s.height, s.width, 4), 255, np.uint8)
    if s.nchannels <= 2:
        full[..., :3] = px[..., :1]
        if s.nchannels == 2:
            full[..., 3] = px[..., 1]
    else:
        full[..., :s.nchannels] = px[..., :4]
    with open(path + ".raw", "wb") as o:
        o.write(struct.pack("<ii", s.width, s.height))
        o.write(full.tobytes())


def write(name, px, kind="uint8", check=True, **attributes):
    h, w, n = px.shape
    spec = oiio.ImageSpec(w, h, n, kind)
    if n in (2, 4) and "cmyk" not in name:
        spec.alpha_channel = n - 1
        spec["oiio:UnassociatedAlpha"] = 1
    for k, v in attributes.items():
        k = k.replace("__", ":")
        if k == "tile":
            spec.tile_width = spec.tile_height = v
        elif k == "planar":
            spec.attribute("planarconfig", "separate")
        else:
            spec.attribute(k, v)
    f = oiio.ImageOutput.create(name)
    if not f or not f.open(os.path.join(out, name), spec):
        failed.append(name + " write: " + (f.geterror() if f else oiio.geterror()))
        return
    if kind == "uint8":
        px = np.round(px * 255).astype(np.uint8)
    elif kind == "uint16":
        px = np.round(px * 65535).astype(np.uint16)
    ok = f.write_image(np.ascontiguousarray(px))
    if not f.close() or not ok:
        failed.append(name + " write: " + f.geterror())
        return
    if check:
        reference(name)


sizes = [(1, 1), (2, 3), (17, 13), (64, 64), (333, 251), (1021, 767)]
for w, h in sizes:
    p = picture(w, h)
    pa = np.dstack([p, alpha(w, h)])
    g = p[..., :1]
    ga = np.dstack([g, alpha(w, h)])
    z = f"{w}x{h}"
    for q in (2, 30, 75, 100):
        write(f"lossy{q}_{z}.webp", p, compression=f"webp:{q}")
        write(f"lossyalpha{q}_{z}.webp", pa, compression=f"webp:{q}")
    for q in (0, 60, 100):
        write(f"lossless{q}_{z}.webp", p, compression=f"lossless:{q}")
        write(f"losslessalpha{q}_{z}.webp", pa, compression=f"lossless:{q}")
    few = np.round(p * 2) / 2
    write(f"losslessfew_{z}.webp", few, compression="lossless:100")
    write(f"losslesstwo_{z}.webp", np.repeat(np.round(g), 3, -1), compression="lossless:100")
    for sub in ("4:4:4", "4:2:2", "4:2:0", "4:2:1"):
        for q in (10, 90):
            for prog in (0, 1):
                write(f"s{sub.replace(':', '')}_q{q}_{'prog' if prog else 'base'}_{z}.jpg", p, compression=f"jpeg:{q}", jpeg__subsampling=sub, jpeg__progressive=prog)
    write(f"gray_{z}.jpg", g, compression="jpeg:85")
    for n, d in (("g", g), ("ga", ga), ("rgb", p), ("rgba", pa)):
        for kind in ("uint8", "uint16"):
            write(f"{n}_{kind}_{z}.png", d, kind)
    for comp in ("none", "lzw", "zip", "packbits"):
        for n, d in (("g", g), ("rgb", p), ("rgba", pa)):
            write(f"{n}_{comp}_{z}.tif", d, compression=comp)
        write(f"rgb16_{comp}_{z}.tif", p, "uint16", compression=comp)
        write(f"tiled_{comp}_{z}.tif", pa, compression=comp, tile=64)
        write(f"planar_{comp}_{z}.tif", p, compression=comp, planar=1)
    write(f"jpeg_{z}.tif", p, compression="jpeg")
    write(f"jpegtiled_{z}.tif", p, compression="jpeg", tile=64)
    for rle in ("none", "rle"):
        for n, d in (("g", g), ("rgb", p), ("rgba", pa)):
            if n != "rgba" or w > 1:    # a TGA with alpha 0 everywhere is shown as if it had none
                write(f"{n}_{rle}_{z}.tga", d, compression=rle)
    for n, d in (("g", g), ("rgb", p)):
        write(f"{n}_{z}.bmp", d)
        write(f"{n}_{z}.{'pgm' if n == 'g' else 'ppm'}", d)
    if w <= 256:
        write(f"rgba_{z}.ico", pa)

big = picture(4000, 3000)
write("big_4000x3000.jpg", big, compression="jpeg:90", jpeg__subsampling="4:2:0")
write("bigprog_4000x3000.jpg", big, compression="jpeg:90", jpeg__subsampling="4:2:0", jpeg__progressive=1)
write("big_4000x3000.png", big)
write("big_4000x3000.webp", big, compression="webp:80")
write("biglossless_4000x3000.webp", big, compression="lossless:50")
write("big_4000x3000.tif", big, compression="lzw")
held = picture(40, 24)
for o in range(1, 9):
    write(f"orient{o}_40x24.jpg", held, check=False, compression="jpeg:95", Orientation=o)
    write(f"orient{o}_40x24.tif", held, check=False, compression="none", Orientation=o)

with open(os.path.join(out, "done.txt"), "w") as o:
    o.write("\n".join(failed))
print("samples:", len(os.listdir(out)), "files,", len(failed), "variants could not be written")
