// node make.mjs <MakeHuman checkout>: MakeHuman's ready bodies -> ui/qml/bodies.png, grids of tubes the game can draw:
// rows of rings, parts parted by rings of no size. See README.md
import fs from 'fs'; import zlib from 'zlib';
import {body,bone,faces,WT} from './makehuman.mjs';
const OUT=new URL('../../ui/qml/bodies.png',import.meta.url).pathname; const N=81;                 // points a ring, the last over the first
const V={add:(a,b,k=1)=>[a[0]+b[0]*k,a[1]+b[1]*k,a[2]+b[2]*k],sub:(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]],dot:(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],
 cross:(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],len:a=>Math.hypot(...a),unit:a=>{const l=Math.hypot(...a)||1;return a.map(x=>x/l)},mix:(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t)};
const cl=(x,a=0,b=1)=>Math.min(b,Math.max(a,x)), ss=(a,b,x)=>{const t=cl((x-a)/(b-a));return t*t*(3-2*t)}, mix=(a,b,t)=>a+(b-a)*t;
// ---- bones: a place, three directions (the second along the bone), how much it is stretched. The same in folk.vert
const frame=(o,y,h)=>{ y=V.unit(y); const x=V.unit(V.cross(y,h)); return {o,X:x,Y:y,Z:V.cross(x,y)}; };
const half=(a,b,k=.5)=>{ const y=V.unit(V.mix(a.Y,b.Y,k)); let x=V.mix(a.X,b.X,k); x=V.unit(V.add(x,y,-V.dot(x,y))); return {o:b.o,X:x,Y:y,Z:V.cross(x,y)}; };
export const PALM=[-0.75,-0.665,-0.01];                 // which way a right hand looks in the bodies own stance (measured)
export function bones(j,rest){ const B=[],L=[];
 const spine=V.sub(j.che,j.pel), sq=(x,y)=>{y=V.unit(y);x=V.unit(V.add(x,y,-V.dot(x,y)));return{X:x,Y:y,Z:V.cross(x,y)}};
 B[0]={o:j.pel,...sq(V.sub(j.hR,j.hL),spine)}; L[0]=V.len(spine);
 B[1]={o:j.che,...sq(V.sub(j.sR,j.sL),spine)}; L[1]=1;
 B[3]={o:j.hea,X:[1,0,0],Y:[0,1,0],Z:[0,0,1]}; L[3]=1;
 B[2]={o:j.che,...sq(V.add(B[1].X,B[3].X),V.sub(j.hea,j.che))}; L[2]=V.len(V.sub(j.hea,j.che));
 for(const [i,s,S,E,A,D,H,K,F] of [[0,-1,j.sL,j.eL,j.aL,j.dL,j.hL,j.kL,j.fL],[1,1,j.sR,j.eR,j.aR,j.dR,j.hR,j.kR,j.fR]]){
  const h=V.unit(V.sub(E,V.mix(S,A,.5)));
  B[6+i]=frame(S,V.sub(E,S),h); L[6+i]=V.len(V.sub(E,S)); B[4+i]={...B[6+i]}; L[4+i]=1;   // (half way: only when it moves)
  B[8+i]=frame(E,V.sub(A,E),h); L[8+i]=V.len(V.sub(A,E));
  const P=[PALM[0]*s,PALM[1],PALM[2]]; B[12+i]=frame(A,D,P); L[12+i]=1; B[10+i]={...B[8+i]}; L[10+i]=L[8+i];
  const k=V.unit(V.sub(K,V.mix(H,F,.5))); B[14+i]=frame(H,V.sub(K,H),k); L[14+i]=V.len(V.sub(K,H)); B[16+i]=frame(K,V.sub(F,K),k); L[16+i]=V.len(V.sub(F,K));
  B[18+i]={o:F,X:[1,0,0],Y:[0,1,0],Z:[0,0,1]}; L[18+i]=1; }
 return {B,L}; }
const carry=(p,a,la,b,lb)=>{ const q=V.sub(p,a.o),l=[V.dot(q,a.X),V.dot(q,a.Y)*lb/la,V.dot(q,a.Z)]; return V.add(V.add(V.add(b.o,b.X,l[0]),b.Y,l[1]),b.Z,l[2]); };
// ---- how the game's skeleton stands in the bodies' stance: the lengths are Joints.js's
export function stance(W){ const sw=.212-.034*W,j={pel:[0,.98,0],che:[0,1.41,0],hea:[0,1.715,.03]};
 for(const [n,s] of [['L',-1],['R',1]]){ const u=V.unit([.66*s,-.745,-.012]), w=V.unit([.505*s,-.475,.705]), t=V.unit([.075*s,-.997,.080]), c=V.unit([.110*s,-.993,-.03]);
  const S0=j['s'+n]=[sw*s,1.48,0],E=j['e'+n]=V.add(S0,u,.30),A=j['a'+n]=V.add(E,w,.30); j['d'+n]=V.unit([.30*s,-.62,.72]);
  const H=j['h'+n]=[.10*s,.98,0],K=j['k'+n]=V.add(H,t,.465); j['f'+n]=V.add(K,c,.43); } return j; }
// ---- MakeHuman's bones -> ours
const OURS=n=>{ const s=n.endsWith('.L')?0:1,b=n.replace(/\.[LR]$/,'');
 if(/^(root|spine05|pelvis)$/.test(b)) return [[0,1]]; if(b=='spine04') return [[0,.65],[1,.35]]; if(b=='spine03') return [[0,.3],[1,.7]];
 if(/^(spine0[12]|breast|clavicle)$/.test(b)) return [[1,1]]; if(b=='neck01') return [[1,.45],[2,.55]]; if(/^neck/.test(b)) return [[2,1]];
 if(b=='shoulder01') return [[4+s,1]]; if(b=='upperarm01') return [[4+s,.4],[6+s,.6]]; if(b=='upperarm02') return [[6+s,1]]; if(b=='lowerarm01') return [[8+s,1]]; if(b=='lowerarm02') return [[10+s,1]];
 if(/^(wrist|finger|metacarpal)/.test(b)) return [[12+s,1]]; if(/^upperleg/.test(b)) return [[14+s,1]]; if(/^lowerleg/.test(b)) return [[16+s,1]]; if(/^(foot|toe)/.test(b)) return [[18+s,1]]; return [[3,1]]; };
const nv=19158, VW=Array.from({length:nv},()=>new Float64Array(20)), FING=Array.from({length:nv},()=>new Float64Array(11));
for(const [b,l] of Object.entries(WT)) for(const [i,w] of l){ for(const [o,k] of OURS(b)) VW[i][o]+=w*k; const m=b.match(/^finger(\d)-(\d)\.([LR])/); if(m) FING[i][(m[3]=='L'?0:5)+ +m[1]]+=w; }
for(const w of VW){ let s=0; for(const x of w) s+=x; if(s>0) for(let i=0;i<20;i++) w[i]/=s; else w[3]=1; }
const tri=[]; for(const [g,f] of faces) if(g=='body'||/^helper-[lr]-eye$/.test(g)){ if(g!='body') for(const i of f){VW[i].fill(0);VW[i][3]=1;} tri.push([f[0],f[1],f[2],g]); if(f.length>3) tri.push([f[0],f[2],f[3],g]); }

function person(id,race,sex,muscle,look){
 const W=sex=='female'?1:0, raw=body(race,sex,muscle), J=(b,e)=>{const p=bone(raw,b,e);return [-p[0],p[1],p[2]]}, hip=J('upperleg01.R'), ank=J('foot.R');
 const k=(.98-.085)/(hip[1]-ank[1]), S=p=>[p[0]*k,(p[1]-hip[1])*k+.98,(p[2]-hip[2])*k], R=stance(W);
 // its own skeleton, and from there onto the game's
 const M={pel:[0,.98,0],hea:null}; const at=(b,e)=>S(J(b,e)); M.che=V.add([0,0,0],[0,(at('upperarm01.R')[1])-.07,at('upperarm01.R')[2]]);
 for(const n of 'LR'){ M['s'+n]=at('upperarm01.'+n);M['e'+n]=at('lowerarm01.'+n);M['a'+n]=at('wrist.'+n);M['d'+n]=V.unit(V.sub(at('finger3-1.'+n),M['a'+n]));M['h'+n]=at('upperleg01.'+n);M['k'+n]=at('lowerleg01.'+n);M['f'+n]=at('foot.'+n); R['d'+n]=M['d'+n]; }
 const eye=at('eye.R'); M.hea=[0,eye[1]-.004,eye[2]-.095]; R.hea=[0,1.715,.03];
 { // the palm: across the finger roots, along the hand
  const a=V.sub(at('finger2-1.R'),at('finger5-1.R')),p=V.unit(V.cross(a,M.dR)); const q=V.dot(V.sub(at('finger3-3.R','tail'),at('finger3-1.R')),p)>0?p:p.map(x=>-x); if(process.env.SAY) console.log(id,'scale',k.toFixed(3),'palm',q.map(x=>x.toFixed(2)).join(),'hand',M.dR.map(x=>x.toFixed(2)).join(),'eye',eye.map(x=>x.toFixed(3)).join()); }
 const A=bones(M),B=bones(R);
 const P=raw.map((p,i)=>{ const q=S([-p[0],p[1],p[2]]); let o=[0,0,0]; for(let b=0;b<20;b++) if(VW[i][b]>0) o=V.add(o,carry(q,A.B[b],A.L[b],B.B[b],B.L[b]),VW[i][b]); const hs=[1.05,1.07,1.03,1.03][look]-1,nk=[.20,.30,.06,.08][look]; o=V.mix(R.hea,o,1+hs*VW[i][3]); const n=VW[i][2]+VW[i][1]*ss(1.46,1.54,o[1])*.5; o[0]*=1+nk*n; o[2]=R.hea[2]-.035+(o[2]-R.hea[2]+.035)*(1+nk*.8*n); return o; });
 const jt=(b,e)=>{ const q=at(b,e),h=b.endsWith('.L')?12:13; return carry(q,A.B[h],1,B.B[h],1); };
 const NRM=Array.from({length:nv},()=>[0,0,0]); { const c=P.reduce((s,p)=>s,0); for(const t of tri){ const n=V.cross(V.sub(P[t[1]],P[t[0]]),V.sub(P[t[2]],P[t[0]])); for(let i=0;i<3;i++) NRM[t[i]]=V.add(NRM[t[i]],n); } }
 // from o along d: the outermost skin within `far`, of the triangles in `set`
 const cast=(o,d,set,far,first)=>{ let best=null; for(const t of set){ const a=P[t[0]],e=V.sub(P[t[1]],a),f=V.sub(P[t[2]],a),h=V.cross(d,f),D=V.dot(e,h); if(Math.abs(D)<1e-12) continue; const s=V.sub(o,a),u=V.dot(s,h)/D; if(u<-1e-4||u>1.0001) continue; const q=V.cross(s,e),v=V.dot(d,q)/D; if(v<-1e-4||u+v>1.0001) continue; const r=V.dot(f,q)/D; if(r<.001||r>far) continue; if(!best||(first?r<best.r:r>best.r)) best={r,t,u,v}; } 
  if(best){ const {t,u,v}=best,w=[1-u-v,u,v]; best.n=[0,0,0]; best.w=new Float64Array(20); t.slice(0,3).forEach((i,c)=>{ best.n=V.add(best.n,NRM[i],w[c]/ (V.len(NRM[i])||1)); for(let b=0;b<20;b++) best.w[b]+=VW[i][b]*w[c]; }); best.n=V.unit(best.n); if(V.dot(best.n,d)<0&&!first) best.n=best.n.map(x=>-x); } return best; };
 const sel=f=>tri.filter(t=>f(t)); const wt=(t,bs)=>{let s=0;for(let i=0;i<3;i++)for(const b of bs)s+=VW[t[i]][b];return s/3};
 const rows=[]; // each: N x {p,n,w,uv}, mat
 const point=(p,w,mat)=>rows.push(Array.from({length:N},()=>({p,n:[0,1,0],w,uv:[.5,.5],mat})));
 const one=b=>{const w=new Float64Array(20);w[b]=1;return w}, two=(a,b,k)=>{const w=new Float64Array(20);w[a]+=1-k;w[b]+=k;return w};
 // rings: normals from the shape itself
 const tube=(rings,mat,o={})=>{ const flat=o.flat, first=rings[0],last=rings.at(-1),mid=r=>r.slice(0,N-1).reduce((s,q)=>V.add(s,q.p,1/(N-1)),[0,0,0]);
  if(!o.keep) for(let y=0;y<rings.length;y++) for(let x=0;x<N;x++){ const a=rings[Math.max(0,y-1)][x].p,b=rings[Math.min(rings.length-1,y+1)][x].p,c=rings[y][(x+N-2)%(N-1)].p,d=rings[y][(x+1)%(N-1)].p; let n=V.unit(V.cross(V.sub(d,c),V.sub(b,a))); const m=o.axis?o.axis(y):mid(rings[y]); if(V.dot(n,V.sub(rings[y][x].p,m))<0) n=n.map(q=>-q); rings[y][x].n=n; const z=rings[y][x].z_; if(z) rings[y][x].n=V.unit(V.mix(n,[0,.25,z],y<1||y>rings.length-2?.95:.55)); }
  const e=o.ends||[mid(first),mid(last)]; point(e[0],first[0].w,mat); rows.push(first.map(q=>({...q,p:e[0],mat}))); for(const r of rings) rows.push(r.map(q=>({...q,mat:q.mat??mat}))); point(e[1],last[0].w,mat); };
 // cloth goes straight over a hollow: the ring's radii, of the tightest line around it
 const taut=(g,k=.9)=>{ const n=g.length,at=i=>{const t=i/n*2*Math.PI;return[-Math.sin(t)*g[i].r,-Math.cos(t)*g[i].r]},q=g.map((_,i)=>at(i)),out=g.map(h=>h.r);
  for(let i=0;i<n;i++){ const t=i/n*2*Math.PI,d=[-Math.sin(t),-Math.cos(t)]; for(let a=1;a<n/3;a++) for(let b=1;b<n/3;b++){ const A=q[(i-a+n)%n],B=q[(i+b)%n],e=[B[0]-A[0],B[1]-A[1]],D=d[0]*e[1]-d[1]*e[0]; if(Math.abs(D)<1e-9) continue; const r=(A[0]*e[1]-A[1]*e[0])/D; if(r>out[i]&&r<g[i].r*1.6) out[i]=r; } }
  return g.map((h,i)=>({...h,r:mix(h.r,out[i],k)})); };
 const ringfill=r=>{ // where there was no skin: between the neighbours
  const ok=r.map(q=>q!=null); if(!ok.some(x=>x)) return null; return r.map((q,i)=>{ if(q) return q; let a=1,b=1; while(!r[(i-a+(N-1)*4)%(N-1)]) a++; while(!r[(i+b)%(N-1)]) b++; const A=r[(i-a+(N-1)*4)%(N-1)],B=r[(i+b)%(N-1)],k=a/(a+b); return {r:mix(A.r,B.r,k),n:V.unit(V.mix(A.n,B.n,k)),w:A.w.map((x,c)=>mix(x,B.w[c],k))}; }); };
 // ---- the head: from its middle outwards
 { const c=[0,R.hea[1],R.hea[2]-.008], whole=sel(t=>wt(t,[2,3])>.6), rings=[], n=104;
  const rim=[...new Set(whole.filter(t=>t[3]=='body').flatMap(t=>t.slice(0,3)))].filter(i=>P[i][0]>0&&Math.abs(P[i][1]-R.hea[1])<.06).reduce((a,b)=>P[a][0]>P[b][0]?a:b), earY=P[rim][1]-.010, earZ=P[rim][2]+.004;
  const isEar=t=>t.slice(0,3).every(i=>Math.abs(P[i][1]-earY)<.043&&Math.abs(P[i][2]-earZ)<.030&&Math.abs(P[i][0])>.069*k*1.03), set=whole.filter(t=>!isEar(t));
  // where eyes, nose, mouth, chin and crown are on this one, and on its picture (dots down)
  const mid=set.filter(t=>t[3]=='body').flatMap(t=>t.slice(0,3)).filter(i=>Math.abs(P[i][0])<.004&&P[i][2]>c[2]+.03), top=Math.max(...P.filter((p,i)=>i<13380).map(p=>p[1])), ey=R.hea[1]+.004;
  const nose=mid.filter(i=>P[i][1]<ey-.01&&P[i][1]>ey-.07).reduce((a,b)=>P[a][2]>P[b][2]?a:b), chinz=mid.filter(i=>P[i][1]<P[nose][1]-.055&&P[i][1]>P[nose][1]-.11&&P[i][2]>P[nose][2]-.05); const chin=chinz.reduce((a,b)=>P[a][1]<P[b][1]?a:b);
  const lo=S(J('oris02','tail')),hi=S(J('oris06','tail')),mouth=(lo[1]+hi[1])/2-M.hea[1]+R.hea[1];
  if(process.env.SAY) console.log(' top',(top-ey).toFixed(3),'nose',(P[nose][1]-ey).toFixed(3),'mouth',(mouth-ey).toFixed(3),'chin',(P[chin][1]-ey).toFixed(3));
  const pic=[[30,131,170,197,247],[30,131,173,201,249],[24,131,170,194,238],[24,131,169,196,244]][look], own=[top,ey,P[nose][1],mouth,P[chin][1]];
  const down=y=>{ if(y>own[1]) return mix(pic[1],pic[0],(y-own[1])/(own[0]-own[1])); for(let i=1;i<4;i++) if(y>own[i+1]) return mix(pic[i],pic[i+1],(own[i]-y)/(own[i]-own[i+1])); return pic[4]+(own[4]-y)*800; };
  const hk=k*[1.05,1.07,1.03,1.03][look],ex=.0305*hk, ew=33, wide=.073*hk, pw=[63,65,63,64][look], over=x=>{ const a=Math.abs(x); return Math.sign(x)*(a<ex?a/ex*ew:ew+(a-ex)/(wide-ex)*(pw-ew)); };
  const turn=(x,v)=>{ const u=x/(N-1),t=2*Math.PI*u+.5*Math.sin(2*Math.PI*u),a=(mix(88,-74,v)+13*Math.sin(v*2*Math.PI)*-.55)*Math.PI/180; return [-Math.sin(t)*Math.cos(a),Math.sin(a),-Math.cos(t)*Math.cos(a)]; };
  const grid=[]; for(let y=0;y<n;y++){ const v=y/(n-1), f=ringfill(Array.from({length:N-1},(_,x)=>cast(c,turn(x,v),set,.24))); if(f) grid.push({v,f}); }
  // (the face itself keeps every detail; jaw, neck, ears' place and the back of the head are evened)
  const soft=(x,v,q)=>{ const d=turn(x,v),px=Math.abs(d[0]*q.r),pz=c[2]+d[2]*q.r-R.hea[2],py=c[1]+d[1]*q.r; return Math.max(ss(.052,.066,px)*ss(.075,.045,pz),ss(P[chin][1]+.006,P[chin][1]-.006,py),ss(.03,.0,pz)); };
  const keep=grid.map(({v,f})=>f.map((q,x)=>soft(x,v,q)));
  for(let g=0;g<9;g++){ const R0=grid.map(q=>q.f.map(h=>h.r)); for(let y=1;y<grid.length-1;y++) for(let x=0;x<N-1;x++){ const l=(x+N-2)%(N-1),m=(x+1)%(N-1); grid[y].f[x].r=mix(R0[y][x],(R0[y-1][x]+R0[y+1][x]+R0[y][l]+R0[y][m]+.5*(R0[y-1][l]+R0[y-1][m]+R0[y+1][l]+R0[y+1][m]))/6,.8*keep[y][x]); } }
  for(const {v,f} of grid){ const ring=f.map((h,x)=>{ const p=V.add(c,turn(x,v),h.r); return {p,n:h.n,w:h.w,uv:[over(p[0])/256+.5,down(p[1])/288]}; }); ring.push(ring[0]); rings.push(ring); }
  for(const q of rings) for(const p of q.slice(0,N-1)) if(p.p[1]<1.600) p.p=V.add(p.p,V.sub([0,p.p[1],R.hea[2]-.02],p.p),.3*ss(1.600,1.555,p.p[1]));
  for(let y=1;y<rings.length-1;y++) for(let x=0;x<N-1;x++){ const s=keep[y][x]; if(s<=0) continue; let m=V.unit(V.cross(V.sub(rings[y][(x+1)%(N-1)].p,rings[y][(x+N-2)%(N-1)].p),V.sub(rings[y+1][x].p,rings[y-1][x].p))); if(V.dot(m,V.sub(rings[y][x].p,c))<0) m=m.map(q=>-q); rings[y][x].n=V.unit(V.mix(rings[y][x].n,m,s)); }
  for(let g=0;g<3;g++) for(let y=2;y<rings.length-2;y++) for(let x=1;x<N-1;x++){ const q=rings[y][x]; if(Math.abs(q.p[1]-mouth)>.017||Math.abs(q.p[0])>.036||q.p[2]<R.hea[2]+.03) continue; const a=[rings[y-1][x],rings[y+1][x],rings[y][x+1],rings[y][x-1]]; q.p=V.mix(q.p,a.reduce((s,b)=>V.add(s,b.p,.25),[0,0,0]),.4); q.n=V.unit(V.mix(q.n,a.reduce((s,b)=>V.add(s,b.n,.25),[0,0,0]),.7)); }
  tube(rings,1,{keep:1,ends:[[0,R.hea[1]+.05,R.hea[2]],[0,R.hea[1]-.05,R.hea[2]-.01]]});
  // ---- the ears, looked at from outside
  for(const s of [-1,1]){ const out=[],M_=9; for(let y=0;y<M_;y++){ const q=[.12,.28,.44,.58,.70,.80,.89,.96,1.03][y],r=[]; for(let x=0;x<N-1;x++){ const t=x/(N-1)*2*Math.PI, yy=earY+Math.cos(t)*.036*q, zz=earZ+(Math.sin(t)*.0215-Math.cos(t)*.006)*q; let h=cast([s*.16,yy,zz],[-s,0,0],whole,.115,1); const p=h?[s*(.16-h.r),yy,zz]:[s*.066,yy,zz]; let nn=h?h.n:[s,0,0]; if(nn[0]*s<0) nn=nn.map(v=>-v); r.push({p,n:nn,w:one(3),uv:[.5,.97]}); } r.push(r[0]); out.push(r); }
   const e=out.at(-1); for(const p of e.slice(0,N-1)) p.p=[s*(Math.abs(p.p[0])-.012),p.p[1],p.p[2]];
   tube(out,1,{keep:1,ends:[V.mix(out[0][0].p,out[0][40].p,.5),[s*.055,earY,earZ]]}); }
  person.top=top; person.rings=rings; }
 // ---- the trunk: skin above the collar, shirt under it
 const mid=y=>[0,y,y<1.41?mix(.0,.0,0):mix(0,R.hea[2]-.02,cl((y-1.41)/.22))]; const TS=sel(t=>wt(t,[6,7,8,9,10,11,12,13])<.25&&wt(t,[14,15])<.75&&t[3]=='body'&&wt(t,[3])<.8), TS2=sel(t=>wt(t,[8,9,10,11,12,13])<.3&&t[3]=='body'&&wt(t,[3])<.8), sw=R.sR[0];
 const collar=(x,y,z)=>y-mix(1.545+Math.max(0,Math.abs(x)-.080)*1.6,1.448+Math.abs(x)*1.02+Math.max(0,Math.abs(x)-.085)*.6,ss(-.03,.06,z));
 { const ys=[]; for(let y=.985;y<1.39;y+=.0165) ys.push(y); for(let y=1.392;y<1.47;y+=.0052) ys.push(y); for(let y=1.47;y<1.562;y+=.0024) ys.push(y); for(let y=1.564;y<1.60;y+=.0055) ys.push(y);
  const raw2=ys.map(y=>{ const r=[]; for(let x=0;x<N-1;x++){ const t=x/(N-1)*2*Math.PI,d=[-Math.sin(t),0,-Math.cos(t)],o=mid(y); const lim=(sw-.030)/Math.max(.02,Math.abs(d[0])); let h=cast(o,d,y>1.43?TS2:TS,.30); if(!h&&y>1.33&&y<1.497) h={r:lim,n:d,w:two(1,d[0]<0?4:5,.4)}; if(h){ const e=lim-.012; if(h.r>e){ h={...h,r:e+.012*(1-Math.exp(-(h.r-e)/.012))}; } } r.push(h); } return ringfill(r); });
  const at0=y=>{let i=0;while(i<ys.length-1&&ys[i]<y)i++;return raw2[i]}, chest=taut(at0(1.33));
  const tight=ys.map((y,yi)=>y<1.50?taut(raw2[yi]):raw2[yi].map(h=>({...h}))), cut=ys.filter(y=>y<1.49).length;
  for(let x=0;x<N-1;x++){ const r=tight.slice(0,cut).map(f=>f[x].r),o=r.slice(); for(let a=0;a<cut;a++) for(let b=a+2;b<cut;b++) for(let i=a+1;i<b;i++) o[i]=Math.max(o[i],mix(r[a],r[b],(ys[i]-ys[a])/(ys[b]-ys[a]))); o.forEach((v,i)=>{tight[i][x].r=mix(r[i],v,.92)}); }
  const rings=ys.map((y,yi)=>{ const f0=raw2[yi],f=tight[yi],hem=y-1.02; const ring=f.map((h,x)=>{ const t=x/(N-1)*2*Math.PI,d=[-Math.sin(t),0,-Math.cos(t)],o=mid(y); let p=V.add(o,d,h.r); const c0=-collar(p[0],p[1],p[2]),c=ss(-.004,.034,c0); 
     let nb=0; for(let i=-3;i<=3;i++) nb=Math.max(nb,f[(x+i+N-1)%(N-1)].r-Math.abs(i)*.0012); let cloth=nb+.010;
     if(y<1.33){ const hang=chest[x].r*mix(W?.86:.88,W?.95:.98,d[0]*d[0])+.008; cloth=Math.max(cloth,mix(cloth,hang,ss(1.33,1.24,y))); cloth+=.013*ss(1.13,1.05,y); }
     const r=mix(f0[x].r-Math.max(0,y-1.584)*.5,cloth,c); p=V.add(o,d,r); return {p,w:h.w,uv:[-c0,0]}; }); ring.push(ring[0]); return ring; });
  // even cloth
  for(let g=0;g<6;g++) for(let y=1;y<rings.length-1;y++) for(let x=0;x<N-1;x++){ const q=rings[y][x]; if(-collar(...q.p)>0) { const s=[rings[y-1][x],rings[y+1][x],rings[y][(x+1)%(N-1)],rings[y][(x+N-2)%(N-1)]]; q.p=V.mix(q.p,s.reduce((a,b)=>V.add(a,b.p,.25),[0,0,0]),.5*ss(0,.03,-collar(...q.p))); } }
  for(const r of rings){ r[N-1]=r[0]; for(const q of r) if(q.p[1]<1.45){ const w=new Float64Array(20),u=ss(1.02,1.36,q.p[1]); w[0]=1-u;w[1]=u; const s=ss(1.36,1.45,q.p[1]); q.w=w.map((a,i)=>mix(a,q.w[i],s)); } }
  for(const r of rings) for(const q of r.slice(0,N-1)) if(-collar(...q.p)>0){ const w=Float64Array.from(q.w); for(const [b,k] of [[4,.12],[5,.12],[6,0],[7,0],[2,.3],[3,0]]){ w[1]+=w[b]*(1-k); w[b]*=k; } q.w=w; }
  tube(rings,2,{axis:y=>mid(ys[y])}); person.shirt=raw2; person.ys=ys; }
 // ---- arms
 const across=(c,ax,set,far,b)=>(t)=>cast(c,V.add(V.add([0,0,0],ax[0],Math.cos(t)),ax[1],Math.sin(t)),set,far);
 for(const [i,n,s] of [[0,'L',-1],[1,'R',1]]){ const Sh=R['s'+n],E=R['e'+n],A_=R['a'+n],set=sel(t=>wt(t,[4+i,6+i,8+i,10+i,12+i,1])>.5&&wt(t,[4+i,6+i,8+i,10+i,12+i])>.12), rings=[], n1=24,n2=22;
  const u=V.unit(V.sub(E,Sh)),w=V.unit(V.sub(A_,E)),h=V.unit(V.sub(E,V.mix(Sh,A_,.5))),X=V.unit(V.cross(u,h));
  const add=(c,dir,l)=>{ const F=V.unit(V.cross(X,dir)),r=[]; for(let x=0;x<N-1;x++){ const t=x/(N-1)*2*Math.PI; r.push(cast(c,V.add(X.map(q=>q*Math.sin(t)),F,Math.cos(t)),set,l<.05?.095:.085)); } const f=ringfill(r); if(!f) return; const ring=f.map((q,x)=>{ const t=x/(N-1)*2*Math.PI,d=V.add(X.map(q=>q*Math.sin(t)),F,Math.cos(t)); return {p:V.add(c,d,q.r*(1+([1.17,1.30,1.08,1.10][look]-1)*ss(.01,.17,l)*mix(1,.30,ss(.55,.80,l)))),n:q.n,w:q.w,uv:[t/(2*Math.PI),l],c}; }); ring.push({...ring[0],uv:[1,l]}); rings.push(ring); };
  for(let y=0;y<n1;y++){ const v=mix(-.12,.93,y/(n1-1)); add(V.add(Sh,u,v*.30),V.unit(V.mix(u,w,.5*ss(.6,1,v))),v*.4); } for(let y=0;y<n2;y++){ const v=mix(.02,1.04,y/(n2-1)); add(V.add(E,w,v*.30),V.unit(V.mix(w,u,.5*ss(.35,0,v))),.4+v*.4); }
  for(const q of rings) for(const p of q){ const l=p.uv[1],v=l/.4,w=new Float64Array(20); if(v<1.02){ const c=.95*ss(.30,-.06,v),h=(1-c)*(1-ss(.0,.62,v)),e=ss(.86,1.02,v)*.5; w[1]=c;w[4+i]=h;w[6+i]=(1-c-h)*(1-e);w[8+i]=(1-c-h)*e; } else { const f=v-1,e=.5+.5*ss(0,.14,f),t=ss(.25,.85,f),z=ss(.93,1.05,f)*.6; w[6+i]=(1-e);w[8+i]=e*(1-t);w[10+i]=e*t*(1-z);w[12+i]=e*t*z; } p.w=w; }
  tube(rings,3+i,{keep:1}); }
 // ---- hands: a palm and five fingers
 for(const [i,n] of [[0,'L'],[1,'R']]){ const A_=R['a'+n],d=R['d'+n],fr=B.B[12+i],set=sel(t=>wt(t,[12+i,10+i])>.5), fin=f=>t=>{let q=0;for(let c=0;c<3;c++)q+=FING[t[c]][(i?5:0)+f];return q/3}, all=t=>[1,2,3,4,5].reduce((s,f)=>s+fin(f)(t),0), palm=set.filter(t=>all(t)<.7), rings=[];
  const root=V.mix(jt('finger2-1.'+n),jt('finger5-1.'+n),.5), ring=(c,ax,X,F,st,far,uv,out)=>{ const r=[]; const dir=t=>V.add(X.map(q=>q*Math.sin(t)),F,Math.cos(t)); for(let x=0;x<N-1;x++) r.push(cast(c,dir(x/(N-1)*2*Math.PI),st,far)); const f=ringfill(r); if(!f) return; const q=f.map((h,x)=>({p:V.add(c,dir(x/(N-1)*2*Math.PI),h.r),n:h.n,w:one(12+i),uv})); q.push(q[0]); out.push(q); };
  const ax=V.unit(V.sub(root,A_)),L=V.len(V.sub(root,A_)); for(let y=0;y<12;y++){ const v=mix(-.12,1.06,y/11); ring(V.add(A_,ax,v*L),ax,fr.X,fr.Z,palm,.075,[.25,.80+.1*v],rings); }
  for(const q of rings.slice(0,2)) for(const p of q) p.w=two(10+i,12+i,.6); tube(rings,5+i,{keep:1});
  for(let f=1;f<=5;f++){ const c=[jt(`finger${f}-1.${n}`),jt(`finger${f}-2.${n}`),jt(`finger${f}-3.${n}`),jt(`finger${f}-3.${n}`,'tail')],out=[],st=set.filter(t=>fin(f)(t)>.35); const ls=[0,1,2].map(q=>V.len(V.sub(c[q+1],c[q]))),T=ls[0]+ls[1]+ls[2];
   for(let y=0;y<8;y++){ let l=[.02,.15,.32,.47,.62,.78,.92,.985][y]*T,q=0; while(q<2&&l>ls[q]){l-=ls[q];q++;} const a=V.unit(V.sub(c[q+1],c[q])); let X=V.unit(V.cross(a,fr.Z)); ring(V.add(c[q],a,l),a,X,V.cross(X,a),st,.022,[.25,.93],out); } if(out.length>2) tube(out,5+i,{keep:1,ends:[c[0],V.add(c[2],V.sub(c[3],c[2]),1.0)]}); } }
 // ---- legs under the shorts, and socks
 for(const [i,n] of [[0,'L'],[1,'R']]){ const H=R['h'+n],K=R['k'+n],F=R['f'+n],set=sel(t=>wt(t,[14+i,16+i,18+i])>.6),rings=[],a=V.unit(V.sub(K,H)),b=V.unit(V.sub(F,K));
  const add=(c,dir,v)=>{ const Z=V.unit(V.add([0,0,1],dir,-dir[2])),X=V.cross(dir,Z).map(q=>-q),r=[]; const D=t=>V.add(X.map(q=>-q*Math.sin(t)),Z,-Math.cos(t)); for(let x=0;x<N-1;x++) r.push(cast(c,D(x/(N-1)*2*Math.PI),set,.12)); const f=ringfill(r); if(!f) return; const g=f.map((h,x)=>{ const sock=ss(.775,.785,v)*.0035; return {p:V.add(c,D(x/(N-1)*2*Math.PI),h.r+sock),n:h.n,w:h.w,uv:[x/(N-1),v]}; }); g.push({...g[0],uv:[1,v]}); rings.push(g); };
  for(let y=0;y<14;y++){ const v=mix(.55,.96,y/13); add(V.add(H,a,v*.465),V.unit(V.mix(a,b,.5*ss(.7,1,v))),v*.5); } for(let y=0;y<26;y++){ const v=mix(.02,.97,y/25); add(V.add(K,b,v*.43),V.unit(V.mix(b,a,.5*ss(.3,0,v))),.5+v*.5); }
  tube(rings,7+i,{keep:1}); }
 // ---- shorts: two halves that meet in the middle and part into legs
 { const hem=.575,top=1.045,all_=sel(t=>wt(t,[0,1,14,15])>.9),memo={},seat=y=>{ const q=Math.max(.885,y),key=q.toFixed(3); if(memo[key]) return memo[key]; const f=[]; for(let x=0;x<N-1;x++){ const t=x/(N-1)*2*Math.PI; f.push(cast([0,q,0],[-Math.sin(t),0,-Math.cos(t)],all_,.27)); } const g=taut(ringfill(f),.96); return memo[key]=g.map((h,x)=>{ const t=x/(N-1)*2*Math.PI; return [-Math.sin(t)*(h.r+.012),-Math.cos(t)*(h.r+.012)]; }); };
  for(const [i,n,s] of [[0,'L',-1],[1,'R',1]]){ const H=R['h'+n],K=R['k'+n],st=sel(t=>wt(t,[14+i])>.5),out=[],ax=y=>{ const v=(H[1]-y)/(H[1]-K[1]); return v<0?[s*.088,y,0]:[mix(s*.088,K[0]+s*.004,v),y,mix(0,K[2],v)]; };
   const hit=(o,d,pl)=>{ let b=0; for(let e=0;e<pl.length;e++){ const A=pl[e],B=pl[(e+1)%pl.length],q=[B[0]-A[0],B[1]-A[1]],D=d[0]*q[1]-d[1]*q[0]; if(Math.abs(D)<1e-9) continue; const u=((A[0]-o[0])*d[1]-(A[1]-o[1])*d[0])/D*1,r=((A[0]-o[0])*q[1]-(A[1]-o[1])*q[0])/D; if(u>=-1e-6&&u<=1.000001&&r>b) b=r; } return b; };
   const L=36; for(let y0=0;y0<L;y0++){ const y=mix(top,hem,y0/(L-1)),c=ax(y),low=ss(.915,.80,y),lg=low>0?taut(ringfill(Array.from({length:N-1},(_,x)=>{const t=x/(N-1)*2*Math.PI;return cast([c[0],Math.min(y,.86),c[2]],[-Math.sin(t),0,-Math.cos(t)],st,.16)})),.9):null, pl=seat(y),inn=mix(0,.012,low), fl=ss(.92,.60,y);
    const ring=[]; for(let x=0;x<N-1;x++){ const t=x/(N-1)*2*Math.PI,d=[-Math.sin(t),-Math.cos(t)]; let hi=hit([c[0],c[2]],d,pl); const wall=d[0]*s<-1e-4?(c[0]*s-inn)/(-d[0]*s):9; hi=Math.min(hi||.1,wall);
      let lo=hi; if(lg){ const want=(W?.100:.112)+.014*Math.max(0,d[0]*s)+.0035*Math.sin(t*5+s*1.3+y*4); lo=Math.min(mix(lg[x].r+.012,Math.max(lg[x].r+.012,want),fl),wall); }
      const r=mix(hi,lo,low)-.004*ss(1.030,1.045,y)+.0016*Math.cos(t*26)*ss(.95,1.01,y), p=[c[0]+d[0]*r,y,c[2]+d[1]*r], w=new Float64Array(20), l=ss(1.01,.80,y), wd=mix(.075,.014,low), sd=ss(-wd,wd,p[0]); w[0]=1-l; w[14]=l*(1-sd); w[15]=l*sd; ring.push({p,w,uv:[x/(N-1),.86-(y-hem)/.465]}); }
    ring.push({...ring[0],uv:[1,ring[0].uv[1]]}); out.push(ring); }
   const e=out.at(-1); out.push(e.map(q=>({...q,p:[q.p[0],q.p[1]-.002,q.p[2]],uv:[q.uv[0],.8645]}))); const c=ax(hem); tube(out,10+i,{axis:y=>ax(mix(top,hem,Math.min(y,L-1)/(L-1))),ends:[[s*.05,1.03,0],[c[0],hem+.05,c[2]]]}); } }
 // ---- shoes: a last, and a collar
 for(const [i,n,s] of [[0,'L',-1],[1,'R',1]]){ const F=R['f'+n], out=[], L=30; const b=one(18+i), f=W?.93:1;
  for(let y=0;y<L;y++){ const e=y/(L-1), z=mix(-.098,.196,.5-.5*Math.cos(Math.PI*e))*f, q=(z/f+.098)/.294; // heel to toe
   const w=(.036+.020*ss(.35,.75,q)-.004*ss(.2,.4,q)*(1-ss(.4,.6,q)))*Math.sqrt(Math.max(.0009,1-Math.pow(Math.abs(q*2-1),q<.5?7:4.2)))*f, top=mix(mix(.028,.002,ss(.42,.66,q)),-.031,ss(.60,.98,q))*1, bx=-s*.010*ss(.4,1,q)+s*.004; const en=Math.sqrt(Math.max(.0009,1-Math.pow(Math.abs(q*2-1),q<.5?9:6))), h=(top+.091), rise=.010*ss(.80,1,q);
   const ring=[]; for(let x=0;x<N;x++){ const t=x/(N-1)*2*Math.PI,cx=-Math.sin(t),cy=-Math.cos(t); const sx=Math.sign(cx)*Math.pow(Math.abs(cx),cy<0?.45:.80),sy=Math.sign(cy)*Math.pow(Math.abs(cy),cy<0?.45:.85); let yy=cy<0?-.091+.032+.032*sy:-.059+(h-.032)*sy; yy=-.062+(yy+.062)*mix(.05,1,en); const lip=yy<-.062?.0045*en:0; ring.push({p:[F[0]+bx+(w+lip*(w>.01?1:0))*sx,F[1]+yy*1+ (yy<-.05?rise:rise*.3),F[2]+z],w:b,uv:[.5+cx*.5,q]}); } out.push(ring); }
  const nose_=(q,z)=>{for(const p of q) {p.z_=z; }}; nose_(out[0],-1);nose_(out[1],-1);nose_(out.at(-1),1);nose_(out.at(-2),1);
  tube(out,12+i,{ends:[[F[0],F[1]-.05,F[2]-.097*f],[F[0]-s*.006,F[1]-.055,F[2]+.195*f]]});
  const col=[]; for(let y=0;y<12;y++){ const v=y/11,yy=mix(-.02,.068,v),r=mix(.049,.0445,ss(0,.7,v))*f; const q=[]; for(let x=0;x<N;x++){ const t=x/(N-1)*2*Math.PI,cx=-Math.sin(t),cz=-Math.cos(t); const roll=v>.9?-.004*(v-.9)*10:0, dip=v*(.012*Math.cos(2*t)+(cz>0?.014*cz:.004*-cz)); q.push({p:[F[0]+cx*(r+roll)*.92,F[1]+yy+dip,F[2]-.010+cz*(r+roll)*(cz>0?1.42-.06*v:1.14)],w:b,uv:[.5+cx*.5,2+v]}); } col.push(q); }
  tube(col,12+i,{ends:[[F[0],F[1]-.02,F[2]-.026],[F[0],F[1]+.02,F[2]-.026]]}); }
 // ---- a knot of hair; braids
 const ball=(c,r,mat,n=14)=>{ const o=[]; for(let y=1;y<n;y++){ const a=y/n*Math.PI,q=[]; for(let x=0;x<N;x++){ const t=x/(N-1)*2*Math.PI; q.push({p:[c[0]-Math.sin(t)*Math.sin(a)*r[0],c[1]+Math.cos(a)*r[1],c[2]-Math.cos(t)*Math.sin(a)*r[2]],w:one(3),uv:[.5,.5]}); } o.push(q); } tube(o,mat); };
 const back=y=>{ const h=cast([0,y,R.hea[2]-.01],[0,0,-1],sel(t=>wt(t,[2,3])>.6),.2); return R.hea[2]-.01-(h?h.r:.09); };
 if(look==2){ const y=R.hea[1]-.022; ball([0,y,back(y)-.014],[.040,.040,.026],14); }
 if(look==3) for(const [x,z] of [[-.056,-.035],[-.036,-.058],[-.012,-.066],[.012,-.066],[.036,-.058],[.056,-.035]]){ const o=[]; for(let y=0;y<6;y++){ const v=y/5,c=[x*(1+.10*v),R.hea[1]-.055-.080*v,R.hea[2]+z-.012*Math.sin(v*2)],r=.0098*(1+.16*Math.sin(v*34))*(1-.45*ss(.8,1,v)); o.push(Array.from({length:N},(_,q)=>{const t=q/(N-1)*2*Math.PI;return{p:[c[0]-Math.sin(t)*r,c[1],c[2]-Math.cos(t)*r],w:one(3),uv:[.5,.5]}})); } tube(o,14); }
 // ---- the cap at Christmas: on this very head
 { const o=[],hr=person.rings,t0=person.top,ey=R.hea[1]; for(const [lift,dy] of [[.010,.060],[.016,.063],[.017,.077],[.012,.081],[.011,.086],[.011,.098]]){ const q=[]; for(let x=0;x<N;x++){ const t=x/(N-1)*2*Math.PI,d=[-Math.sin(t),0,-Math.cos(t)],c=[0,ey+dy-.022*(.5-.5*d[2])*(dy<.095?1:0),R.hea[2]-.012],h=cast(c,d,sel(t=>wt(t,[3])>.6),.2)||{r:.06}; q.push({p:V.add(c,d,h.r+lift+(look==0?.003:0)),w:one(3),uv:[0,dy]}); } o.push(q); }
  const l=o.at(-1); for(let y=1;y<=9;y++){ const v=y/9; const c=[.030*v*v,ey+.098+.070*Math.sin(v*1.5),R.hea[2]-.012-.055*v*v]; o.push(l.map((q,x)=>{ const e=V.sub(q.p,[0,ey+.098,R.hea[2]-.012]); return {p:V.add(c,e,Math.max(.12,Math.cos(v*1.42))),w:q.w,uv:[0,.10+v*.1]}; })); } tube(o,15); const q=o.at(-1).slice(0,N-1).reduce((a,b)=>V.add(a,b.p,1/(N-1)),[0,0,0]); ball(V.add(q,[.004,.008,-.006]),[.024,.024,.024],16,10); }
 return rows; }

const WHO=[['man-1','african','male',.70,0],['man-2','caucasian','male',.85,1],['woman-1','caucasian','female',.65,2],['woman-2','african','female',.70,3]];
const all=WHO.map(w=>person(...w)), H=Math.max(...all.map(r=>r.length)); console.log('rows',all.map(r=>r.length).join(' '),'points',N*H);
if(N*H>65535) throw 'too many points';
// ---- into a picture: seven planes over each other, the four side by side
const PL=7,w=N*4,h=H*PL,px=Buffer.alloc(w*h*3); const LO=[-.9,-.05,-.4],SP=2.1;
all.forEach((rows,k)=>{ while(rows.length<H) rows.push(rows.at(-1).map(q=>({...q,p:rows.at(-1)[0].p}))); rows.forEach((r,y)=>r.forEach((q,x)=>{ const put=(pl,a)=>{const o=((pl*H+y)*w+k*N+x)*3;for(let c=0;c<3;c++)px[o+c]=a[c]}; const s=q.p.map((v,c)=>Math.round(cl((v-LO[c])/SP)*65535)); put(0,s.map(v=>v>>8));put(1,s.map(v=>v&255));
  const t=[...q.w].map((v,i)=>[v,i]).sort((a,b)=>b[0]-a[0]).slice(0,3),sum=t[0][0]+t[1][0]+t[2][0]; put(2,t.map(v=>v[1]*10)); put(3,[Math.round(t[0][0]/sum*255),Math.round(t[1][0]/sum*255),q.mat*10]);
  const n=q.n.map(v=>Math.round((v*.5+.5)*65535)); put(4,n.map(v=>v>>8)); const uv=q.uv.map(v=>Math.round(cl((v+.5)/4)*65535)); put(5,[uv[0]>>8,uv[0]&255,uv[1]>>8]); put(6,[uv[1]&255,n[0]&255,n[1]&255]); })); });
const crcT=Array.from({length:256},(_,n)=>{let c=n;for(let k=0;k<8;k++)c=c&1?0xedb88320^(c>>>1):c>>>1;return c>>>0}),crc=b=>{let c=0xffffffff;for(const x of b)c=crcT[(c^x)&255]^(c>>>8);return(c^0xffffffff)>>>0};
const chunk=(t,d)=>{const b=Buffer.alloc(12+d.length);b.writeUInt32BE(d.length,0);b.write(t,4);d.copy(b,8);b.writeUInt32BE(crc(b.subarray(4,8+d.length)),8+d.length);return b};
const ih=Buffer.alloc(13);ih.writeUInt32BE(w,0);ih.writeUInt32BE(h,4);ih[8]=8;ih[9]=2; const rawp=Buffer.alloc(h*(w*3+1)); for(let y=0;y<h;y++){ rawp[y*(w*3+1)]=1; for(let x=0;x<w*3;x++) rawp[y*(w*3+1)+1+x]=(px[y*w*3+x]-(x>=3?px[y*w*3+x-3]:0))&255; }
fs.writeFileSync(decodeURI(OUT),Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',ih),chunk('IDAT',zlib.deflateSync(rawp,{level:9})),chunk('IEND',Buffer.alloc(0))])); console.log('picture',w,h,fs.statSync(decodeURI(OUT)).size);
