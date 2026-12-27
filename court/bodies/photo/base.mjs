// MakeHuman's body as plain numbers for player.py: node base.mjs <MakeHuman checkout> <out.json>
import fs from 'fs';

import {body, bone, faces, SK, WT} from '../makehuman.mjs';

const VERTICES = 19158;
const raw = body('african', 'male', .70);
const joints = {};
for (const b of Object.keys(SK.bones))
    joints[b] = [bone(raw, b), bone(raw, b, 'tail')].map(p => [-p[0], p[1], p[2]]);
const tri = [];
for (const [g, f] of faces)
    if (g == 'body' || /^helper-[lr]-eye$/.test(g)) {
        const eye = g == 'body' ? 0 : 1;
        tri.push([f[0], f[1], f[2], eye]);
        if (f.length > 3)
            tri.push([f[0], f[2], f[3], eye]);
    }
fs.writeFileSync(process.argv[3], JSON.stringify({
    points: raw.slice(0, VERTICES).map(p => [-p[0], p[1], p[2]].map(v => +v.toFixed(5))),
    joints,
    tri,
    weights: WT
}));
