"""A model in one file (glTF 2.0, binary): written by player.py, read by game.py and check.py."""
import json
import struct

import numpy as np

from common import unit, write

NAMES = ['hips', 'chest', 'neck', 'head', 'shoulder.L', 'shoulder.R', 'upperarm.L', 'upperarm.R', 'forearm.L', 'forearm.R', 'wrist.L',
         'wrist.R', 'hand.L', 'hand.R', 'thigh.L', 'thigh.R', 'shin.L', 'shin.R', 'foot.L', 'foot.R']
UNDER = [-1, 0, 1, 2, 1, 1, 4, 5, 6, 7, 8, 9, 10, 11, 0, 0, 14, 15, 16, 17]
ROUGH = {'skin': .62, 'eyes': .2, 'hair': .95, 'jersey': .8, 'shorts': .8, 'socks': .95, 'shoes': .5}


def quat(m):
    w = np.sqrt(max(0, 1 + m[0, 0] + m[1, 1] + m[2, 2])) / 2
    x = np.sqrt(max(0, 1 + m[0, 0] - m[1, 1] - m[2, 2])) / 2
    y = np.sqrt(max(0, 1 - m[0, 0] + m[1, 1] - m[2, 2])) / 2
    z = np.sqrt(max(0, 1 - m[0, 0] - m[1, 1] + m[2, 2])) / 2
    q = np.array([np.copysign(x, m[2, 1] - m[1, 2]), np.copysign(y, m[0, 2] - m[2, 0]), np.copysign(z, m[1, 0] - m[0, 1]), w])
    return q / np.linalg.norm(q)


def save(path, parts, tex, B, work):
    write(work + '/paint.png', tex)
    data, views, access = bytearray(), [], []

    def put(a, kind, what=None, ends=False):
        while len(data) % 4:
            data.append(0)
        views.append({'buffer': 0, 'byteOffset': len(data), 'byteLength': a.nbytes, **({'target': what} if what else {})})
        data.extend(a.tobytes())
        access.append({'bufferView': len(views) - 1, 'count': len(a), 'type': kind,
                       'componentType': {'f': 5126, 'u1': 5121, 'u2': 5123, 'u4': 5125}[a.dtype.str[1:] if a.dtype.kind != 'f' else 'f'],
                       **({'min': a.min(0).tolist(), 'max': a.max(0).tolist()} if ends else {})})
        return len(access) - 1
    meshes, mats, seen = [], [], []
    size = tex.shape[0]
    for name, m, t in parts:
        used, t2 = np.unique(t, return_inverse=True)
        t2 = t2.reshape(-1, 3)
        w = m['W'][used]
        j = np.argsort(-w, 1)[:, :4]
        w4 = np.take_along_axis(w, j, 1)
        w4[w4 < .004] = 0
        w4 = (w4 / w4.sum(1, keepdims=True)).astype('<f4')
        j = np.where(w4 > 0, j, 0).astype('u1')
        prim = {'attributes': {'POSITION': put(m['P'][used].astype('<f4'), 'VEC3', 34962, True),
                               'NORMAL': put(unit(m['N'][used]).astype('<f4'), 'VEC3', 34962),
                               'TEXCOORD_0': put(((m['dots'][used] + .5) / size).astype('<f4'), 'VEC2', 34962),
                               'JOINTS_0': put(j, 'VEC4', 34962), 'WEIGHTS_0': put(w4, 'VEC4', 34962)},
                'indices': put(t2.astype('<u2' if len(used) < 65535 else '<u4').ravel(), 'SCALAR', 34963)}
        if name not in seen:
            seen.append(name)
            mats.append({'name': name, 'doubleSided': name in ('jersey', 'shorts', 'socks', 'shoes'),
                         'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}, 'metallicFactor': 0, 'roughnessFactor': ROUGH[name]}})
            meshes.append({'name': name, 'primitives': []})
        i = seen.index(name)
        prim['material'] = i
        meshes[i]['primitives'].append(prim)
    world = []
    for o, m, l in B:
        a = np.eye(4)
        a[:3, :3], a[:3, 3] = m, o
        world.append(a)
    ibm = put(np.array([np.linalg.inv(a).T for a in world]).astype('<f4'), 'MAT4')
    nodes = []
    for i, a in enumerate(world):
        l = a if UNDER[i] < 0 else np.linalg.inv(world[UNDER[i]]) @ a
        kids = [k for k in range(20) if UNDER[k] == i]
        nodes.append({'name': NAMES[i], 'translation': l[:3, 3].tolist(), 'rotation': quat(l[:3, :3]).tolist(), **({'children': kids} if kids else {})})
    for i, m in enumerate(meshes):
        nodes.append({'name': m['name'], 'mesh': i, 'skin': 0})
    while len(data) % 4:
        data.append(0)
    png = open(work + '/paint.png', 'rb').read()
    views.append({'buffer': 0, 'byteOffset': len(data), 'byteLength': len(png)})
    data.extend(png)
    while len(data) % 4:
        data.append(0)
    g = {'asset': {'version': '2.0', 'generator': 'court/bodies/photo/player.py'}, 'scene': 0,
         'scenes': [{'nodes': [0] + list(range(20, 20 + len(meshes)))}], 'nodes': nodes, 'meshes': meshes, 'materials': mats,
         'skins': [{'joints': list(range(20)), 'skeleton': 0, 'inverseBindMatrices': ibm}],
         'textures': [{'source': 0, 'sampler': 0}], 'samplers': [{'magFilter': 9729, 'minFilter': 9987}],
         'images': [{'mimeType': 'image/png', 'bufferView': len(views) - 1}], 'accessors': access, 'bufferViews': views,
         'buffers': [{'byteLength': len(data)}]}
    js = json.dumps(g, separators=(',', ':')).encode()
    js += b' ' * (-len(js) % 4)
    with open(path, 'wb') as f:
        f.write(struct.pack('<III', 0x46546c67, 2, 28 + len(js) + len(data)))
        f.write(struct.pack('<II', len(js), 0x4e4f534a) + js)
        f.write(struct.pack('<II', len(data), 0x004e4942) + bytes(data))


def unpng(b):
    """an 8-bit picture without interlace"""
    import zlib
    at, z = 8, b''
    while at < len(b):
        n, t = struct.unpack('>I4s', b[at:at + 8])
        d = b[at + 8:at + 8 + n]
        if t == b'IHDR':
            w, h, _, c = struct.unpack('>IIBB', d[:10])
        elif t == b'IDAT':
            z += d
        at += 12 + n
    c = {2: 3, 6: 4}[c]
    raw = np.frombuffer(zlib.decompress(z), np.uint8).reshape(h, 1 + w * c)
    out = np.zeros((h, w, c), np.uint8)
    last = np.zeros((w, c), np.uint8)
    for y in range(h):
        k, r = raw[y, 0], raw[y, 1:].reshape(w, c)
        if k == 1:
            r = np.cumsum(r, 0, dtype=np.uint8)
        elif k == 2:
            r = r + last
        elif k:
            raise ValueError('a filter this file does not use')
        out[y] = last = r
    return out


def load(path):
    b = open(path, 'rb').read()
    magic, ver, n = struct.unpack('<III', b[:12])
    assert magic == 0x46546c67 and ver == 2 and n == len(b)
    l, _ = struct.unpack('<II', b[12:20])
    g = json.loads(b[20:20 + l])
    data = b[28 + l:]

    def get(i):
        a = g['accessors'][i]
        v = g['bufferViews'][a['bufferView']]
        t = {5126: '<f4', 5121: 'u1', 5123: '<u2', 5125: '<u4'}[a['componentType']]
        c = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
        return np.frombuffer(data, t, a['count'] * c, v['byteOffset']).reshape(-1, c)
    parts = []
    for m in g['meshes']:
        for p in m['primitives']:
            a = p['attributes']
            W = np.zeros((g['accessors'][a['POSITION']]['count'], 20))
            np.add.at(W, (np.arange(len(W))[:, None], get(a['JOINTS_0'])), get(a['WEIGHTS_0']))
            parts.append({'name': m['name'], 'P': get(a['POSITION']).astype(float), 'N': get(a['NORMAL']).astype(float),
                          'uv': get(a['TEXCOORD_0']).astype(float), 'W': W, 'tri': get(p['indices']).reshape(-1, 3).astype(int)})
    v = g['bufferViews'][g['images'][0]['bufferView']]
    skin = g['skins'][0]
    bind = np.linalg.inv(get(skin['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1))
    return {'parts': parts, 'paint': unpng(data[v['byteOffset']:v['byteOffset'] + v['byteLength']]), 'bind': bind, 'json': g}
