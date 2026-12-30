# prints sizes, joints and bones of the borrowed models
import sys, os, struct, numpy as np
sys.dont_write_bytecode = True
R = 'C:/Users/user/Desktop/Goochie/sweatshop/'
try:
    import OpenImageIO as o; print('OIIO', o.VERSION_STRING)
except Exception as e: print('no OIIO', e)
import bpy
b = open(R + 'gato/data/cat.bin', 'rb').read(); v, nj, nv, ni = struct.unpack_from('<4I', b, 4); print('CAT', nj, nv, ni)
for i in range(nj): q = struct.unpack_from('<24si3f', b, 20 + i * 40); print(i, q[0].split(b'\0')[0].decode(), q[1], ['%.3f' % x for x in q[2:]])
for g in ('tall-order', 'dwc-1'):
    d = R + g + '/obj/cache/'
    for f in sorted(os.listdir(d)):
        z = np.load(d + f)
        for k in z.files:
            if k.endswith('|P'): P = z[k]; print(g, k[:-2], len(P), P.min(0).round(3), P.max(0).round(3), sorted(set(z[k[:-1] + 'M'][:, 2].astype(int))))
        for k in z.files:
            if k[0] == '!': q = z[k]; print('   H %.3f stand %d' % (q[0], q[2]), 'wrists', q[15 + 4 * 12 + 9:15 + 4 * 12 + 12].round(3), q[15 + 7 * 12 + 9:15 + 7 * 12 + 12].round(3))
for n in ('abody_star', 'abody_limp', 'abody_start', 'abody_heap', 'abody_slam', 'body', 'boxbody', 'abody_push-lay_1'):
    z = np.load(R + 'divers/obj/clay/' + n + '.npz'); print(n, z.files, z['p'].min(0).round(2), z['p'].max(0).round(2), z['f'].shape)
