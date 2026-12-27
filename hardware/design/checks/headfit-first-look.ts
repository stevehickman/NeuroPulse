// First-look head fit: gap from each mapped socket to an idealised head, for several shell sizes.
// Run: bun hardware/design/checks/headfit-first-look.ts <shell scale> <vault height mm>   e.g. "1 100"
// Head length and breadth: ANSUR II (NATICK/TR-15/007, tables 45 to 47; 4,082 men, 1,986 women, US Army 2012).
// Rough: ellipsoid heads, an ASSUMED vault height, coarse seating search, provisional socket map, no hair, no pads.
const map=JSON.parse(await Bun.file(import.meta.dir+"/../../np_socket_map_v1.json").text());
const S=map.sockets.map((s:any)=>[s.xMm,s.yMm,s.zMm]);
const k=+process.argv[2], V=+process.argv[3];
const q=(v:number[],p:number)=>v.slice().sort((a,b)=>a-b)[Math.floor(p*(v.length-1))];
for(const [n,L,B] of [["women p5",178,139.5],["women p50",190,147.5],["men p50",199.5,154],["men p95",212,163.5]] as any){
 const h={a:L/2,b:B/2,c:V*L/199.5};const P:number[][]=[];
 for(let i=0;i<72;i++){const az=i*Math.PI/36;for(let j=0;j<=18;j++){const e=j*Math.PI/36;P.push([h.a*Math.cos(e)*Math.cos(az),h.b*Math.cos(e)*Math.sin(az),-h.c*Math.sin(e)])}for(let d=8;d<=64;d+=8)P.push([h.a*Math.cos(az),h.b*Math.sin(az),d])}
 let best:any=null;
 for(let pit=-10;pit<=20;pit+=10){const t=pit*Math.PI/180,C=Math.cos(t),s=Math.sin(t);
 for(let cx=-30;cx<=15;cx+=5)for(let cz=-70;cz<=0;cz+=5){
  const g=S.map((p:any)=>{const X=p[0]*k-cx,Y=p[1]*k+3,Z=p[2]*k-cz;const x=C*X+s*Z,z=-s*X+C*Z;let m=1e9;for(const o of P){const d=(x-o[0])**2+(Y-o[1])**2+(z-o[2])**2;if(d<m)m=d}
   const r=(x/h.a)**2+(Y/h.b)**2+(z<0?(z/h.c)**2:0);return Math.sqrt(m)*(r<1?-1:1)});
  if(Math.min(...g)<1)continue;const med=q(g,.5);if(!best||med<best.med)best={med,p10:q(g,.1),p90:q(g,.9),w12:g.filter((v:number)=>v<=12).length,w20:g.filter((v:number)=>v<=20).length};}}
 console.log(`shell x${k} vault ${V}`,n,best?JSON.stringify(best,(_,v)=>typeof v=="number"?+v.toFixed(0):v):"does not fit");
}
