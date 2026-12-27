import fs from 'fs';
const D=process.argv[2]+'/makehuman/data/';   // a checkout of MakeHuman
const base=[],faces=[]; let g='';
for(const l of fs.readFileSync(D+'3dobjs/base.obj','utf8').split('\n')){
 if(l.startsWith('v ')) base.push(l.slice(2).trim().split(/\s+/).map(Number));
 else if(l.startsWith('g ')) g=l.slice(2).trim();
 else if(l.startsWith('f ')) faces.push([g,l.slice(2).trim().split(/\s+/).map(x=>parseInt(x)-1)]);
}
export {faces};
const target=f=>fs.readFileSync(D+'targets/macrodetails/'+f+'.target','utf8').split('\n').filter(l=>/^\d/.test(l)).map(l=>l.trim().split(/\s+/).map(Number));
export const SK=JSON.parse(fs.readFileSync(D+'rigs/default.mhskel'));
export const WT=JSON.parse(fs.readFileSync(D+'rigs/default_weights.mhw')).weights;
// a ready body: race, sex, how much muscle (0.5 average, 1 most)
export function body(race,sex,muscle,ideal=1){
 const v=base.map(p=>p.slice()), add=(f,w)=>{ if(w>0) for(const [i,x,y,z] of target(f)){v[i][0]+=x*w;v[i][1]+=y*w;v[i][2]+=z*w;} };
 add(`${race}-${sex}-young`,1); const m=(muscle-0.5)*2;
 for(const [n,w] of [['averagemuscle',1-m],['maxmuscle',m]]){ add(`universal-${sex}-young-${n}-averageweight`,w); add(`proportions/${sex}-young-${n}-averageweight-idealproportions`,w*ideal); }
 return v.map(p=>p.map(x=>x/10)); }
export const joint=(v,n)=>{ const a=SK.joints[n]; const s=[0,0,0]; for(const i of a) for(let c=0;c<3;c++) s[c]+=v[i][c]/a.length; return s; };
export const bone=(v,b,e='head')=>joint(v,SK.bones[b][e]);
