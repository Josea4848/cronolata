// All the GLSL shaders of the game.
#pragma once

static const char* GLSL_HEAD = R"(#version 450 core
#define PI 3.14159265
float sat(float x){return clamp(x,0.,1.);}
float luma(vec3 c){return dot(c,vec3(.2126,.7152,.0722));}
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h12(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
)";

static const char* VS_FULL = R"(
out vec2 uv;
void main(){ uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(uv*2-1,0,1); })";

// ---------------------------------------------------------------- Sky
static const char* GLSL_SKY = R"(
uniform sampler3D uNoise;
uniform vec3 uSunDir,uSunCol,uZen,uHor,uGnd; uniform vec4 uSkyP; uniform float uTime; // uSkyP: clouds, stars, type, mountains
uniform vec3 uStorm; // lightning of 1977: flash, drawing, direction
float jag(float y,float s){ float v=0.,a=.5,f=4.; for(int i=0;i<5;i++){ float q=floor(y*f),u=y*f-q; v+=a*(mix(h12(vec2(q,s+float(i)*7.3)),h12(vec2(q+1.,s+float(i)*7.3)),u)-.5); a*=.52; f*=2.15; } return v; }
vec2 bolt(vec2 p,float s){  // stroke and halo: broken trunk and four tapering branches
  float dx=abs(p.x-jag(p.y,s)*.62); vec2 o=vec2(smoothstep(.0062,.0012,dx),exp(-dx*11.)+.6*exp(-dx*48.));
  for(int k=0;k<4;k++){ float fk=float(k),yb=.20+.62*h12(vec2(fk+3.,s)),len=.12+.26*h12(vec2(fk+9.,s)),u=(yb-p.y)/len; if(u<0.||u>1.) continue;
    float sg=h12(vec2(fk+17.,s))<.5?-1.:1.,bx=jag(yb,s)*.62+sg*u*len*(.55+.7*h12(vec2(fk+23.,s)))+(jag(p.y*1.9,s+fk*5.+2.)-jag(yb*1.9,s+fk*5.+2.))*.30; float d2=abs(p.x-bx),f=1.-u;
    o+=vec2(.75*smoothstep(.0044*f+.0006,.0004,d2)*f,.35*exp(-d2*22.)*f); }
  return o*smoothstep(.97,.70,p.y); }
float ridge(float a,float s,float k){ return texture(uNoise,vec3(a*s,k,.37)).r; }
vec3 sky(vec3 d,bool disk){
  float up=max(d.y,0.); vec3 c=mix(uHor,uZen,pow(up,.45));
  float sd=max(dot(d,uSunDir),0.);
  c+=uSunCol*(.035*pow(sd,6.)+.10*pow(sd,64.));
  if(disk) c+=uSunCol*8.*smoothstep(.99945,.9997,sd);
  if(uSkyP.y>0.&&d.y>0.){ vec3 q=d*180.; vec3 i=floor(q); float h=h12(i.xy+i.z*37.); vec3 f=fract(q)-.5; c+=uSkyP.y*smoothstep(.22,.0,length(f))*step(.985,h)*vec3(.8,.9,1.)*(1.+.5*sin(uTime*3.+h*900.)); }
  if(d.y>.01){
    vec2 p=d.xz/(d.y+.12); float t=uTime*.004;
    float n=texture(uNoise,vec3(p*.045+t,.2+t*.3)).r*.65+texture(uNoise,vec3(p*.17-t,.6)).r*.35;
    float cov=smoothstep(1.-uSkyP.x,1.35-uSkyP.x,n+.18);
    float lit=.55+.6*texture(uNoise,vec3((p+uSunDir.xz*.35)*.17-t,.6)).g;
    vec3 cc=mix(uHor*1.15,uSunCol*.22+uZen*.6,.5)*lit*1.25+uSunCol*.10*pow(sd,8.);
    c=mix(c,cc,cov*smoothstep(.01,.16,d.y)*.9);
  }
  if(uSkyP.z>.5&&uSkyP.z<1.5){ // 1977: crack in the sky above the station
    vec2 p=vec2(atan(d.x,-d.z),d.y); float w=texture(uNoise,vec3(p.y*.9,uTime*.05,.1)).r-.5,rise=smoothstep(-.02,.25,d.y);
    float x=p.x-w*.55; float veil=exp(-abs(x)*3.2)*(.35+.65*texture(uNoise,vec3(p.x*1.4,p.y*.25-uTime*.03,uTime*.02)).r); c+=vec3(.55,.12,.75)*veil*.5*rise;
    float tk=uTime*4.5,q=floor(tk),lf=h12(vec2(q,3.)),fx=abs(x-jag(p.y*1.4,q)*.16); c+=vec3(.42,.95,.72)*(.0018/(fx+.0026)*.55+.10*exp(-fx*16.))*step(.35,lf)*lf*(1.-fract(tk))*rise;  // sparks in the rift
    if(uStorm.x>.003){ vec2 b=bolt(vec2(p.x-uStorm.z,p.y),uStorm.y); float near=exp(-abs(p.x-uStorm.z)*1.3); c=c*(1.+uStorm.x*1.5*near)+(vec3(.88,.86,1.)*b.x*11.+vec3(.52,.36,.95)*b.y*.85+vec3(.10,.07,.17)*near)*uStorm.x*smoothstep(-.03,.03,d.y); }
  }
  float az=atan(d.x,-d.z);
  for(int k=0;k<3;k++){ float fk=float(k); float hgt=(.05+.075*(2.-fk)*.5)*uSkyP.w*(.35+1.3*ridge(az,.55+fk*.35,.13+fk*.31)*(.6+.8*ridge(az,2.7,.7+fk*.1)));
    float e=smoothstep(hgt+.0015,hgt-.0015,d.y); vec3 mc=mix(uGnd,uHor,.72-fk*.24); c=mix(c,mc,e); }
  if(d.y<0.) c=mix(c,mix(uHor*.6,uGnd,sat(-d.y*6.)),sat(-d.y*30.));
  return c;
})";

// ---------------------------------------------------------------- Rain of 1977
// The rain map looks at the scenery along the path of the drops and keeps the first thing they hit: whatever lies behind it is under a roof.
static const char* GLSL_RAIN = R"(
uniform sampler2D uRainD; uniform mat4 uRainVP; uniform float uRain;
float openSky(vec3 P){ vec3 q=(uRainVP*vec4(P,1)).xyz; if(any(greaterThan(abs(q.xy),vec2(.998)))) return 1.; vec2 u=q.xy*.5+.5; vec4 s=step(vec4(q.z),textureGather(uRainD,u)); vec2 f=fract(u*vec2(textureSize(uRainD,0))-.5); return mix(mix(s.w,s.z,f.x),mix(s.x,s.y,f.x),f.y); }
// Rings on standing water: three layers of cells, each with a drop that falls again somewhere else
vec2 ripples(vec2 p,float t){ vec2 g=vec2(0); for(int i=0;i<(LITE?1:3);i++){ float fi=float(i); vec2 u=p*(3.1+fi*1.3)+fi*17.3,c=floor(u),f=fract(u); float k=t*(1.7+.35*fi)+h12(c+fi*31.7)*9.,n=mod(floor(k),97.),a=fract(k); vec2 d=f-.32-.36*vec2(h12(c+n*1.7+fi),h12(c.yx+n*2.3+fi+5.)); float r=length(d),w=r-a*.31; g+=d/max(r,1e-3)*sin(w*62.)*exp(-w*w*700.)*(1.-a)*(1.-a); } return g; }
// Drops at rest on a surface: tilt of the little dome in xy, how much of it covers the point in z. Each one shows up, stays a while and leaves room for another
vec3 beads(vec2 q,float s,float amt,float t){ vec2 u=q/s,i=floor(u); float h=h12(i+.5),life=t*(.05+.07*h)+h*7.,n=mod(floor(life),89.),a=fract(life); if(h12(i+n*3.7+1.3)>amt) return vec3(0);
  vec2 c=.5+(vec2(h12(i+n+5.1),h12(i.yx+n+9.2))-.5)*.42; float r=(.12+.17*h12(i+n*1.9+2.7))*smoothstep(0.,.012,a)*smoothstep(1.,.90,a); vec2 d=(fract(u)-c)*vec2(1.,.88)/max(r,1e-3); float l=length(d); return l<1.?vec3(d*l,smoothstep(1.,.80,l)):vec3(0); }
// Drops that run down, one in each strip, with the broken trail they leave behind; w is the width of the strip and L how far apart they follow one another
vec3 runs(vec2 q,float w,float L,float amt,float v,float t){ float c=floor(q.x/w),h=h11(c*1.37+3.1),g=h11(c*2.11+8.7); if(g>amt) return vec3(0); float tt=t+.75*sin(t*1.15+h*30.)+.35*sin(t*2.6+h*70.)*.35,y=q.y/L+tt*v*(.5+h)/L+h*7.,n=mod(floor(y),61.),f=fract(y);
  float x=fract(q.x/w)-.5-(sin(q.y/L*7.+h*40.)*.16+sin(q.y/L*19.+h*11.)*.07),R=w*(.13+.08*h12(vec2(c,n))); vec2 d=vec2(x*w,(f-.16)*L)/R; d.y*=d.y>0.?.62:1.; float l=length(d); if(l<1.) return vec3(d*l,smoothstep(1.,.75,l));
  float u=(f-.16)*L/R; if(u<0.) return vec3(0); float fade=1.-smoothstep(4.,17.,u),bw=R*(.30+.22*sin(u*2.1+h*9.)*sin(u*.83))*fade; float e=x*w/max(bw,1e-5); return abs(e)<1.&&fade>.01?vec3(e*.8,0.,smoothstep(1.,.5,abs(e))*fade*.8):vec3(0); }
)";
// Falling drops, splashes and eaves that drip, with no buffer: everything comes out of the number of the instance and the clock.
static const char* VS_RAIN = R"(
uniform mat4 uVP,uRainInv; uniform vec3 uRight,uFall; uniform float uPx; uniform int uKind,uClose; uniform vec4 uEaveA[8],uEaveB[8]; uniform int uEaves; // uPx: size of a pixel one meter away; uFall: direction of the fall; uKind: 0 drops, 1 rings, 2 splashes, 3 eaves
out vec2 q; out vec4 c; flat out vec4 k; out float vz;
vec3 lit(vec3 P){ vec3 vd=normalize(P-uCam),o=giA(P)*.30+(uZen+uHor)*.35+uSunCol*.10; int n=int(cnt.x); for(int i=0;i<n;i++){ vec3 l; float a=lightAtt(i,P,L[i].col.a<=1.5,l); if(a>0.) o+=L[i].col.rgb*a*(.06+.55*pow(sat(dot(vd,l)),4.)); } return o; }
void main(){
  vec2 v=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; float id=float(gl_InstanceID); q=v; c=vec4(0); k=vec4(0); vz=1.; gl_Position=vec4(2,2,2,1); vec2 s=uFall.xz/-uFall.y; vec3 h=vec3(h12(vec2(id,1.7)),h12(vec2(id,5.3)),h12(vec2(id,9.1))); float g=h12(vec2(id,13.7));
  if(uKind==0||uKind==3){
    vec3 P,D=uFall; float len,al=1.;
    if(uKind==0){ bool near=gl_InstanceID<uClose; float W=near?11.:34.,H=near?8.:15.,sp=near?9.2:10.5; sp*=.85+.3*g; float y=uCam.y+(fract(h.y-uTime*sp/H-uCam.y/H)-.5)*H; vec2 a=uCam.xz+s*uCam.y; a+=(fract(h.xz-a/W)-.5)*W; P=vec3(a.x-s.x*y,y,a.y-s.y*y); len=near?.20+.10*g:.42;
      vec3 m=(uRainVP*vec4(P,1)).xyz; if(all(lessThan(abs(m.xy),vec2(.998)))){ if(m.z>textureLod(uRainD,m.xy*.5+.5,0.).r) return; } else if(P.y<0.) return; al=near?1.:1.5; }
    else { int e=gl_InstanceID%uEaves; vec4 A=uEaveA[e],B=uEaveB[e]; float T=.95+.5*h.x,ph=uTime/T+h.y,n=mod(floor(ph),83.),f=fract(ph)*T; float u=(floor(h12(vec2(id,2.9+(g<.35?n:0.)))*A.w)+.5)/A.w; P=mix(A.xyz,B.xyz,u); float fall=4.9*max(f-.22,0.)*max(f-.22,0.); P.y-=fall; if(P.y<B.w) return; D=vec3(0,-1,0); len=.012+.030*9.8*max(f-.22,0.)*.5; al=1.7; }
    vec3 e=P-uCam; float dist=length(e); if(dist<.3) return; vec3 sd=normalize(cross(D,e)); float w0=uKind==3?.0026:.0017,w=max(w0,dist*uPx*.75); al*=min(w0/w,1.)*smoothstep(.35,1.1,dist)*smoothstep(uKind==3?26.:17.5,uKind==3?18.:11.,dist); if(al<.004) return;
    vec3 X=P-D*len*(v.y*.5+.5)+sd*w*v.x; c=vec4(lit(P),al*.62); gl_Position=uVP*vec4(X,1); vz=gl_Position.w; return; }
  float T=uKind==1?.55:.26,ph=uTime/T+h.x*5.,n=mod(floor(ph),211.),f=fract(ph); vec2 r=vec2(h12(vec2(id+n*.37,n+3.3)),h12(vec2(n+7.9,id+n*.61))); float W=uClose>0?11.:16.; vec2 a=uCam.xz+s*uCam.y; a+=(fract(r-a/W)-.5)*W;
  vec4 m=uRainVP*vec4(a.x,0,a.y,1); if(any(greaterThan(abs(m.xy),vec2(.99)))) return; vec2 u=m.xy*.5+.5,px=1./vec2(textureSize(uRainD,0)); float d=textureLod(uRainD,u,0.).r,dx=textureLod(uRainD,u+vec2(px.x,0),0.).r,dy=textureLod(uRainD,u+vec2(0,px.y),0.).r; if(d>.9999) return;
  vec3 P=(uRainInv*vec4(m.xy,d,1)).xyz,Px=(uRainInv*vec4(m.xy+vec2(2.*px.x,0),dx,1)).xyz,Py=(uRainInv*vec4(m.xy+vec2(0,2.*px.y),dy,1)).xyz; vec3 N=normalize(cross(Px-P,Py-P)); if(N.y<0.) N=-N; float dist=distance(P,uCam); if(dist>W*.5+1.||dist<.4||abs(P.y-uCam.y)>7.) return; float fade=smoothstep(W*.5+1.,W*.30,dist);
  if(uKind==1){ if(N.y<.97) return; float R=mix(.012,.075+.05*g,sqrt(f)); vec3 X=P+vec3(v.x,.0,v.y)*R+vec3(0,.004,0); c=vec4(lit(P+vec3(0,.1,0)),fade*(1.-f)*(1.-f)); gl_Position=uVP*vec4(X,1); }
  else { float z=.045+.045*g; vec3 X=P+uRight*v.x*z+vec3(0,1,0)*(v.y*.5+.5)*z*1.5; c=vec4(lit(P+vec3(0,.1,0)),fade*.75); gl_Position=uVP*vec4(X,1); h.y=z/(dist*uPx); }
  k=vec4(f,g*61.,h.y,uKind); vz=gl_Position.w; })";
static const char* FS_RAIN = R"(
in vec2 q; in vec4 c; flat in vec4 k; in float vz; out vec4 o; uniform sampler2D uD,uG1; uniform float uNear; uniform int uKind;
void main(){ float a; ivec2 px=ivec2(gl_FragCoord.xy); float sd=uNear/max(texelFetch(uD,px,0).r,1e-6);
  if(uKind==0||uKind==3){ a=smoothstep(1.,.15,abs(q.x))*smoothstep(-1.,-.72,q.y)*(1.-.75*smoothstep(-.6,1.,q.y)); a*=sat((sd-vz)*30.+.5); }
  else if(uKind==1){ float w=texelFetch(uG1,px,0).w,r=length(q); if(w<0.) discard; if(w>1.5) w-=2.; a=smoothstep(.70,.88,r)*smoothstep(1.,.92,r)*smoothstep(.13,.05,w)*.30*step(vz,sd+.02); }  // only what is smooth with water shows the ring
  else { a=0.; vec2 p=vec2(q.x,(q.y*.5+.5)*1.5); float big=smoothstep(7.,14.,k.z); if(big>0.) for(int i=0;i<6;i++){ float fi=float(i),h=h11(k.y+fi*3.1),g=h11(k.y+fi*5.7+2.); vec2 e=vec2((h-.5)*2.1*k.x,(2.6+1.9*g)*k.x-(4.6+.8*g)*k.x*k.x); a=max(a,smoothstep(.17,.04,length((p-e)*vec2(1.,.62))*(1.+.5*g))*big); } a=max(a,smoothstep(.55,.0,length(p*vec2(1.,1.9)))*max(1.-k.x*2.6,0.)*.6); a=max(a,(1.-big)*.45*smoothstep(.8,0.,length((p-vec2(0,.35))*vec2(1.2,1.5)))); a*=(1.-k.x)*step(vz,sd+.03); }
  a*=c.a; if(a<.003) discard; o=vec4(c.rgb*a,a*.35); })";

// ---------------------------------------------------------------- G-buffer
static const char* VS_GEO = R"(
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec4 aC; layout(location=3) in vec4 aM; layout(location=4) in vec2 aUV;
uniform mat4 uVP,uM; uniform float uTime; uniform float uWind;
invariant gl_Position; out vec3 vW,vL,vN; out vec4 vC,vM; out vec2 vUV; flat out int vId;
void main(){
  vId=int(aM.x*255.+.5); vec4 w=uM*vec4(aP,1);
  if(vId==7){ float k=uWind*(1.-aUV.y*.8); w.xyz+=k*.035*vec3(sin(uTime*1.7+w.x*1.3+w.z),.4*sin(uTime*2.3+w.z*2.),cos(uTime*1.4+w.z*1.1)); }
  vW=w.xyz; vL=aP; vN=mat3(uM)*aN; vC=aC; vM=aM; vUV=aUV; gl_Position=uVP*w; })";

static const char* FS_GEO = R"(
in vec3 vW,vL,vN; in vec4 vC,vM; in vec2 vUV; flat in int vId;
layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2;
uniform sampler3D uNoise; uniform sampler2DArray uTex; uniform sampler2D uScr0,uScr1;
uniform vec4 uAge; uniform vec3 uDust; uniform float uTime,uEmis; uniform int uActive; uniform mat4 uM; uniform float uLocal,uOwn,uWet; uniform vec4 uBurn;  // uWet: how long what the player carries has been out in the rain
vec4 nz(vec3 p){return texture(uNoise,p);}
float dustN(vec3 w){ if(LITE) return .1+.8*nz(w*.21).r; return nz(w*.17).r*.6+nz(w*.9).r*.4; } float mossN(vec3 w){ if(LITE){ vec4 a=nz(w*.16+.5); return a.r*.75+a.g*.25; } return nz(w*.13+.5).r*.6+nz(w*.7).r*.4; } float poolN(vec3 w){return nz(vec3(w.x*.09,.3,w.z*.09)).r;}
vec2 planar(vec3 p,vec3 n){vec3 a=abs(n);return a.y>max(a.x,a.z)?p.xz:a.x>a.z?p.zy:p.xy;}
vec3 bump(vec3 P,vec3 N,float h){vec3 dx=dFdx(P),dy=dFdy(P);float hx=dFdx(h),hy=dFdy(h);vec3 r1=cross(dy,N),r2=cross(N,dx);float det=dot(dx,r1);vec3 g=sign(det)*(hx*r1+hy*r2);return normalize(abs(det)*N-g+N*1e-12);}
vec3 crt(sampler2D s,vec2 uv,float str){
  vec2 q=uv*2-1; q*=1.+.045*dot(q.yx,q.yx); vec2 u=q*.5+.5; if(any(lessThan(u,vec2(0)))||any(greaterThan(u,vec2(1)))) return vec3(0);
  vec2 sz=vec2(textureSize(s,0)); vec3 c=texture(s,u).rgb; c+=textureLod(s,u,2.).rgb*.22+textureLod(s,u,4.).rgb*.20;
  float fw=fwidth(u.y*sz.y*.5); float sl=.5+.5*cos(u.y*sz.y*.5*2.*PI); c*=mix(1.,mix(.72,1.18,sl),sat(1.3-fw*1.6));
  c+=vec3(.007,.028,.013)*(1.+.6*smoothstep(.06,.0,abs(fract(u.y-uTime*.13)-.5)));
  c*=(.94+.06*sin(uTime*57.))*(1.-.55*pow(length(q)*.72,4.)); return c*str;
}
void main(){
  // KIND: -1 any material, 0 all but the two with holes, 2 only leaves
  int id=KIND==2?7:vId; vec3 N=normalize(vN),c=vC.rgb; float em=vC.a*vC.a*32.*uEmis; float rough=vM.y,metal=vM.z; float wear=sat(uAge.x*vM.w);
  c=pow(c,vec3(2.2)); // colors authored in sRGB
  vec3 p=mix(vW,vL,uLocal); vec3 pn=uLocal>.5?normalize(transpose(mat3(uM))*N):N;
  vec3 emis=c*em; float h=0.; bool leaf=false; float ground=1.,bare=0.;
  if(id==20||id==21) p=vec3(vUV,.37); vec4 a1=nz(p*.11),a3=nz(p*1.9+.6),a2=LITE?mix(a1.gbra,a3.brga,.5):nz(p*.47+.3); float n1=a1.r,n2=a2.r,n3=a3.r; vec2 q=id==20||id==21?vUV:planar(p,pn);
  vec3 fw=fwidth(vW),fp=fwidth(p); float wet=uOwn>.5?uWet:0.,flat_=smoothstep(.45,.92,N.y); if(uOwn<.5&&uRain>0.){ wet=openSky(vW+N*.20+vec3((a1.g-.5)*.4*flat_,.04,(a2.g-.5)*.4*flat_)); if(flat_<.5&&vW.y<.6&&wet<.95) wet=max(wet,openSky(vW+N*.55+vec3(0,.25,0))*smoothstep(.55,.08,vW.y+.25*n3)*.9); wet*=uRain; }
  vec3 bd=vec3(0); if(!LITE&&uOwn<.5&&wet>.3&&(id==2||id==3||id==17)){ float e=sat(1.7-length(fp)*230.); if(e>0.){ bd=beads(q,.026,.62,uTime); vec3 b=beads(q+.37,.013,.70,uTime*1.2),t=abs(pn.y)<.75?runs(q,.045,.55,.5,.10,uTime):vec3(0); if(b.z>bd.z) bd=b; if(t.z>.05) bd=t; vec3 a=abs(pn); float hi=max(a.x,max(a.y,a.z)),lo=min(a.x,min(a.y,a.z)); bd*=e*smoothstep(.03,.16,2.*hi+lo-a.x-a.y-a.z); } }
  if(uOwn>1.5&&uWet>.004&&id<20){ float few=id==9?.42:1.; vec3 t=runs(q,.021,.21,uWet*.42*few,.018,uTime); bd=beads(q,.0165,uWet*.46*few,uTime); vec3 b=beads(q+.37,.0085,uWet*.40*few,uTime*1.3); if(b.z>bd.z) bd=b; if(t.z>.05) bd=t; vec3 a=abs(pn); float hi=max(a.x,max(a.y,a.z)),lo=min(a.x,min(a.y,a.z)); bd*=smoothstep(.03,.16,2.*hi+lo-a.x-a.y-a.z); }  // drops on the Tin, which shrink where the drawing would change side
  if(id==5){ float a=vUV.x,cs=cos(a),sn=sin(a); mat3 M=mat3(cs,0.,sn,0.,1.,0.,-sn,0.,cs); q=planar(M*p,M*pn); }  // the grain turns along with the furniture
  if(id==0||id==1){
    float m=n1*.5+n2*.33+n3*.17, th=mix(1.05,.50,wear); float chip=smoothstep(th-.012,th+.02,m);
    vec3 plaster=mix(vec3(.30,.27,.23),vec3(.42,.39,.34),n3)*(.75+.5*n2);
    float deep=id==1?smoothstep(th+.075,th+.10,m):0.; vec2 b=q*vec2(4.,8.); b.x+=.5*mod(floor(b.y),2.); vec2 bf=fract(b); float mort=smoothstep(.0,.08,bf.x)*smoothstep(1.,.92,bf.x)*smoothstep(.0,.14,bf.y)*smoothstep(1.,.86,bf.y);
    vec3 brick=mix(vec3(.33,.29,.25),mix(vec3(.30,.10,.055),vec3(.42,.17,.09),h12(floor(b))),mort)*(.7+.5*n3);
    float st=nz(vec3(p.x*.9,p.y*.07,p.z*.9)).r; vec3 paint=c*(.93+.14*a3.g)*mix(1.,.55+.75*smoothstep(.3,.62,st),wear*.75);
    paint=mix(paint,paint*vec3(.75,.62,.42),wear*.5*smoothstep(.45,.7,n2));
    c=mix(paint,mix(plaster,brick,deep),chip); rough=mix(rough,.95,chip); bare=chip; h=-.006*chip-.012*deep*mix(1.,.4,mort)+.0012*a3.g;
  } else if(id==23){
    float pw=.155, bi=floor(q.y/pw), bf=fract(q.y/pw), bl=2.3, sh=h11(bi+5.)*bl, ji=floor((q.x+sh)/bl), jf=fract((q.x+sh)/bl)*bl; float hb=h12(vec2(bi,ji)+3.1);
    float fin=1.-smoothstep(.0,.05,min(bf,1.-bf)), butt=1.-smoothstep(.0,.006,min(jf,bl-jf)); float gn=nz(vec3(q.x*.55,q.y*7.,hb*4.)).g, pit=smoothstep(.62,.72,nz(vec3(q*5.3,hb*7.)).g);
    c*=(.84+.20*hb)*(.88+.24*gn)*(.86+.28*n1); c*=1.-.30*fin-.35*butt-.16*pit; float side=step(abs(pn.y),.6);
    vec2 tg=fract(vec2(q.x/1.24,(q.y+.31)/.93))-.5; float tie=1.-smoothstep(.014,.020,length(tg*vec2(1.24,.93))); c*=1.-.55*tie*side;
    float run=smoothstep(.44,.70,nz(vec3(p.x*1.3,p.y*.06,p.z*1.3)).r+.10*n3); c*=mix(1.,.52,run*side*(.20+.65*wear)); c=mix(c,c*vec3(.72,.66,.50),wear*.5*smoothstep(.42,.68,n2));
    float m=n1*.5+n2*.33+n3*.17, sp=smoothstep(mix(1.05,.60,wear),mix(1.07,.625,wear),m); vec3 agg=mix(vec3(.16,.14,.12),vec3(.36,.33,.28),nz(p*6.).g); float bar=step(abs(fract(q.y/.22)-.5),.05)*step(.35,wear); agg=mix(agg,vec3(.20,.075,.03),bar); c=mix(c,agg,sp);
    rough=mix(rough,.96,sp); h=.0016*fin+.0012*gn-.003*tie*side-.0008*pit-.010*sp+.006*sp*bar;
  } else if(id==2||id==3){
    float m=n1*.42+n2*.36+n3*.22, th=mix(1.05,id==2?.505:.53,wear); float r=smoothstep(th-.015,th+.03,m), sc=smoothstep(th-.035,th-.02,m)*(1.-r);
    vec3 rust=mix(vec3(.13,.045,.018),vec3(.42,.17,.055),sat(a3.g*1.2+n2*.5-.35)); float brush=nz(p*vec3(1.2,14.,1.2)).g;
    if(id==3){ c*=.88+.24*brush; rough=sat(rough+.12*(brush-.5)); }
    else c=mix(c*(.94+.12*a3.g),vec3(.45,.44,.42),sc*.8);
    float streak=smoothstep(.55,.8,nz(vec3(p.x*1.4,p.y*.09,p.z*1.4)).r)*wear; c=mix(c,rust,streak*.45*step(abs(pn.y),.6));
    c=mix(c,rust,r); rough=mix(rough,.93,r); metal=mix(id==3?metal:mix(metal,1.,sc*.8),0.,r); h=.0025*r*a3.g-.0012*sc;
  } else if(id==4){
    vec2 g=q/.5; vec2 i=floor(g),f=fract(g); float chk=mod(i.x+i.y,2.); float r=h12(i+3.7); vec3 cb=mix(c,vec3(.80,.76,.66),.88); vec3 t=chk<.5?c:cb;
    t*=.90+.16*r+.10*(a3.g-.5); float gr=smoothstep(.0,.02,min(min(f.x,1.-f.x),min(f.y,1.-f.y)));
    float miss=step(1.-wear*.42,r*.6+n1*.55)*step(.2,wear); vec3 cem=vec3(.24,.22,.19)*(.7+.6*n2);
    float dirt=wear*smoothstep(.35,.65,n2*.6+n1*.4); t=mix(t,t*vec3(.42,.36,.28),dirt*.8); t*=mix(.55,1.,gr);
    c=mix(t,cem,miss); rough=mix(mix(rough,.85,sat(dirt+wear*.5)),.95,miss); h=.0015*gr*(1.-miss)-.008*miss+.001*a3.g*wear;
  } else if(id==5||id==24){
    bool up=pn.y>.7,fl=up&&id==24; vec2 g=up?q.yx:q; float pw=.15; float pl=up&&!fl?3.:floor(g.x/pw); float hsh=h11(pl+17.); float gn=nz(vec3(g.x*4.+hsh*9.,g.y*.35+hsh*5.,hsh)).g; float gn2=nz(vec3(g.x*1.3,g.y*.12+hsh,.5)).r;
    c*=(.72+.45*gn)*(.85+.3*gn2)*(fl?.82+.3*hsh:1.); float f=fract(g.x/pw); float gap=fl?smoothstep(.0,.03,f)*smoothstep(1.,.97,f):1.; c*=mix(.3,1.,gap);
    c=mix(c,vec3(luma(c))*vec3(.80,.74,.66),wear*.62); rough=mix(rough,.9,wear); h=.0012*gn*(1.+wear*2.)-.003*(1.-gap);
  } else if(id==6){
    float w=a3.b; c*=(.55+.75*n2)*(.8+.4*n3); w=nz(p*4.1+.2).b; c=mix(c,vec3(.24,.21,.17)*(.6+.8*n3),smoothstep(.78,.86,w)*.38);
    float cr=smoothstep(.93,.99,nz(p*.55).b)*uAge.y; c*=1.-.45*cr; h=.03*n2+.012*n3+.004*w-.012*cr; rough=.95;
  } else if(KIND!=0&&id==7){
    float L=floor(vUV.x*.5); vec4 t=texture(uTex,vec3(vUV.x-L*2.,vUV.y,L)); if(t.a<.45) discard; c*=t.rgb*(.75+.5*n2); c=mix(vec3(luma(c)),c,.74)*vec3(1.16,.88,.92); leaf=true; rough=.7; ground=0.; if(!gl_FrontFacing) N=normalize(N+vec3(0,-.25,0));
  } else if(KIND!=0&&id==8){
    float L=floor(vUV.x*.5); vec4 t=texture(uTex,vec3(vUV.x-L*2.,vUV.y,L)); float tear=n2*.5+n3*.5; if(t.a<.4||tear>mix(1.2,.63,wear*wear)) discard;
    vec3 tc=pow(t.rgb,vec3(2.2)); tc=mix(tc,(vec3(luma(tc))*.6+.12)*vec3(.95,.82,.6),wear*.6); tc*=mix(1.,.45+.8*n1,wear); c*=tc; emis=c*em; h=0.;
  } else if(id==9){
    float L=floor(vUV.x*.5); vec2 u=vec2(vUV.x-L*2.,vUV.y); vec3 s; int li=int(L+.5);
    if(li==0){ s=crt(uScr0,vec2(u.x,1.-u.y)+vec2(-bd.x,bd.y)*.040,1.)*(1.+bd.z*(.35-.9*bd.y)); emis=pow(s,vec3(1.6))*em; c=vec3(.006); rough=.55; metal=1.; }  // only the Chrono-Tin has a tube screen
    else { bool on=li>=100&&li-100==uActive; s=on?texture(uScr1,vec2(u.x,1.-u.y)).rgb:texture(uTex,vec3(u,vC.r*255.)).rgb; vec3 a=pow(s,vec3(2.2)); vec2 e=u*2.-1.; emis=a*em*(1.-.30*dot(e,e)*.5); c=mix(a,vec3(luma(a))*vec3(.62,.50,.36),wear*.55)*mix(1.,.45+.6*n2,wear)*.72; rough=mix(.38,.85,wear); metal=0.; h=0.; }
  } else if(id==11){ vec2 g=q*220.; c*=(.82+.18*sin(g.x)*sin(g.y))*(.8+.4*n2); c=mix(c,c*vec3(.55,.5,.42),wear*smoothstep(.35,.6,n1)); rough=.95; h=.0006*n3;
  } else if(id==12){
    vec2 g=q/.16; vec2 i=floor(g),f=fract(g); float r=h12(i); float gr=smoothstep(.0,.05,min(min(f.x,1.-f.x),min(f.y,1.-f.y))); float miss=step(1.-wear*.34,r*.55+n1*.6)*step(.2,wear);
    vec3 t=c*(.93+.1*r)*mix(vec3(1),vec3(.62,.55,.42),wear*smoothstep(.35,.62,n2)); c=mix(mix(vec3(.26,.25,.22),t,gr),vec3(.27,.25,.22)*(.7+.6*n3),miss); rough=mix(mix(.6,rough,gr),.95,miss); h=.002*gr*(1.-miss)-.004*miss;
  } else if(id==13){ float b=nz(p*vec3(2.6,.5,2.6)).r, d=nz(p*vec3(5.,1.1,5.)).g; c*=.45+.9*b*d*1.6; h=.045*b+.02*d; rough=.95;
  } else if(id==14){ c*=(.65+.6*n2)*(.85+.3*n3); c*=1.-.35*smoothstep(.9,.98,a2.b); h=.012*n3+.02*n2; rough=.95;
  } else if(id==15){ c*=.75+.5*a3.g; float cr=smoothstep(.9,.97,nz(p*.33).b)*wear; c=mix(c,vec3(.05),cr); h=.004*a3.g-.01*cr; rough=.92;
  } else if(id==16){ float f=pow(1.-abs(dot(N,normalize(-vW+vW+N))),2.); float g=nz(p*3.+uTime*.02).r; emis=c*em*(.35+1.5*g*g); c*=.4; rough=.05; h=.002*n3;
  } else if(id==17){ float pt=smoothstep(mix(1.05,.45,wear),mix(1.1,.6,wear),n1*.4+n2*.4+n3*.2); c*=.85+.3*a3.g; c=mix(c,vec3(.10,.30,.24)*(.6+.8*n3),pt); metal=mix(metal,.1,pt); rough=mix(rough,.85,pt);
  } else if(id==18){ vec2 g=q*9.; vec2 i=floor(g),f=fract(g)-.5; float s=mod(i.x+i.y,2.)<.5?1.:-1.; vec2 r=vec2(f.x+s*f.y,f.y-s*f.x)*.7071; float d=smoothstep(.12,.07,abs(r.x))*smoothstep(.40,.34,abs(r.y)); h=.0035*d; c*=.75+.45*d;
    float ru=smoothstep(mix(1.05,.48,wear),mix(1.1,.58,wear),n1*.5+n2*.35+n3*.15); c=mix(c,mix(vec3(.13,.045,.018),vec3(.36,.15,.05),n3),ru); metal=mix(metal,0.,ru); rough=mix(rough,.93,ru);
  } else if(id==19){ c*=.7+.5*n3+.2*n2; h=.0008*n3;
  } else if(id==20){ float f=nz(vec3(q*9.,.2)).r,g=nz(vec3(q*31.,.7)).g; float px=max(length(dFdx(q)),length(dFdy(q)))*400.; float tw=sin((q.x+q.y)*1900.)*(1.-sat(px*1.1)); c*=(.74+.30*f+.22*g)*(1.+.13*tw); rough=.97; h=(.0005*f+.0003*g)*min(1.,length(dFdx(vW))/max(length(dFdx(q)),1e-6)); // twill; the relief follows the scale of the piece
  } else if(id==21){ float f=nz(vec3(q*8.,.5)).r,g=nz(vec3(q*40.,.1)).g; c*=.62+.42*f+.30*g; rough=sat(rough+.30*(f-.45)); h=.0005*g;
  } else if(id==22){ float f=nz(p*8.+.5).r,g=nz(p*61.).g,k=nz(p*143.).b; c*=.68+.38*f+.18*g+.08*k; rough=sat(rough+.30*(f-.5)); h=(.00010*g+.00006*k)*min(1.,length(dFdx(vW))/max(length(dFdx(vL)),1e-6)); }
  // Burned shadow: stains paint, plaster and stripe alike, and fades a little where the paint has already come off
  if(uBurn.w>=0.&&abs(vW.x-uBurn.x)<.03&&uLocal<.5){
    vec2 u=vec2(vW.z-uBurn.z,uBurn.y-vW.y)/2.7+.5; vec4 t=textureLod(uTex,vec3(clamp(u,.004,.996),uBurn.w),0.); float s=t.a*(.80+.24*n3)*(1.-.45*bare);
    c=mix(c,c*vec3(1.30,1.24,1.12),t.r*.55*(1.-bare)); c*=mix(vec3(1),vec3(.115,.100,.090),s); rough=mix(rough,.94,s*.7); }
  if(ground>.5&&id!=9){
    float up=smoothstep(.45,.92,N.y); vec3 w=vW;
    vec4 dn=vec4(0); if(uAge.z>0.) dn=vec4(dustN(w),mossN(w),LITE?n3:nz(w*2.7).r,poolN(w)); else { if(uAge.y>0.) dn.x=dustN(w); if(uAge.w>0.) dn.w=poolN(w); }  // noise of the dust, of the moss, of its colour and of the puddles, read only where the era has them: it is a good part of the cost of the whole picture
    float du=up*uAge.y*smoothstep(.22,.52,dn.x)*(id==6||id==15?.55:1.);
    c=mix(c,uDust*(.75+.5*n3),du*.9); rough=mix(rough,.96,du); metal*=1.-du; h=mix(h,h*.3+.004*n3,du); emis*=1.-du*.8;
    float mk=dn.y; float mo=uAge.z*max(smoothstep(.1,.7,N.y)*smoothstep(.36,.50,mk),smoothstep(.46,.6,mk+.16*smoothstep(2.2,.0,w.y))*.9);
    vec3 mc=mix(vec3(.035,.075,.018),vec3(.12,.20,.045),dn.z)*(.7+.6*a3.g); c=mix(c,mc,mo); rough=mix(rough,.95,mo); metal*=1.-mo; h+=.02*mo*a3.g; emis*=1.-mo*.7;
    float pd=uAge.w*up*smoothstep(.50,.60,dn.w)*step(w.y,.6); c*=1.-.45*uAge.w*up; c=mix(c,c*.5,pd); rough=mix(rough,.035,pd); h*=1.-pd;
  }
  // Rain: what lies under the open sky gets wet. Porous things darken, all of them shine, and the water stands where the floor sinks
  if(wet>.003){
    bool soft=id==6||id==7||id==11||id==13||id==20; float por=soft||id==1||id==23||id==14||id==15||id==24||id==5?1.:id==12||id==8||id==4||id==21||id==22?.6:id==0?.4:.12; if(leaf) por=.35; por=max(por,bare);
    float run=mix(.35+.65*smoothstep(.36,.60,nz(vec3(vW.x*1.7,vW.y*.07,vW.z*1.7)).r+.25*(n3-.5)),1.,uOwn>.5?1.:flat_),k=wet*run; c*=mix(1.,.50,k*por); rough=mix(rough,min(rough,leaf?.34:soft?.55:mix(por>.5?.36:.20,.13,flat_*n2)),k);
    if(uOwn<.5&&!leaf){ float pd=k*flat_*step(vW.y,.6)*smoothstep(.52,.59,nz(vec3(vW.x*.13,.3,vW.z*.13)).r+.16*(n2-.5)-(soft?.06:0.)); if(id==0&&vM.y<.30&&N.y>.99) pd=wet;  // the pool is always full
      if(pd>.01){ c*=mix(1.,.72,pd); rough=mix(rough,.03,pd); h*=1.-pd; metal*=1.-pd; vec2 r=ripples(vW.xz,uTime)*sat(1.6-length(fw.xz)*70.)*.22; N=normalize(mix(N,vec3(0,1,0),pd)+vec3(r.x,0,r.y)*pd); } }
    if(uOwn<.5) bd*=smoothstep(.3,.8,wet); if(bd.z>0.&&id!=9){ vec3 a=abs(pn),T=a.y>max(a.x,a.z)||a.x<=a.z?vec3(1,0,0):vec3(0,0,1),B=a.y>max(a.x,a.z)?vec3(0,0,1):vec3(0,1,0); c*=1.-.22*bd.z*(1.-metal); rough=mix(rough,.05,bd.z); h*=1.-bd.z; N=normalize(N+normalize(mat3(uM)*T)*bd.x*.85+normalize(mat3(uM)*B)*bd.y*.85); }
  }
  if(h!=0.) N=bump(vW,N,h);
  o0=vec4(sqrt(max(c,0.)),metal); o1=vec4(N,leaf?-rough:min(rough,1.)+2.*uOwn); o2=vec4(emis,1);
})";

static const char* FS_SHADOW = R"(
in vec3 vW,vL,vN; in vec4 vC,vM; in vec2 vUV; flat in int vId; uniform sampler2DArray uTex; uniform int uBare;  // uBare: with no leaves, for the rain map
void main(){ if(vId==7&&uBare==1) discard; if(vId==7||vId==8){ float L=floor(vUV.x*.5); if(texture(uTex,vec3(vUV.x-L*2.,vUV.y,L)).a<.45) discard; } })";

// ---------------------------------------------------------------- Shared lighting block
static const char* GLSL_LIGHT = R"(
struct Li{vec4 pr,col,dir,lo,hi;};
layout(std140,binding=0) uniform Lights{ Li L[24]; vec4 cnt; };
uniform sampler2DShadow uSunSh,uLampSh; uniform mat4 uLampVP; uniform samplerCubeArrayShadow uCubeSh; uniform mat4 uSunVP;
uniform sampler3D uGIr,uGIg,uGIb; uniform vec3 uGIo,uGIs; uniform vec3 uCam; uniform float uFrame; uniform float uAmb;
vec4 giTex(sampler3D s,vec3 u){return texture(s,u);}
// Inside a room only that room's probes count: without this, outdoor light leaks in at the corners.
vec3 giRoom(vec3 P,vec3 N,vec3 q){ vec3 r=P+N*.12; if(r.y<0.||abs(r.x)>18.) return q;
  if(r.z>-4.&&r.z<6.){ if(r.y<5.5) return clamp(q,vec3(-17,.55,-3.5),vec3(17,4.95,5.5)); }
  else if(r.z<=-4.){ if(r.x<-6.){ if(r.z>-16.&&r.y<4.) return clamp(q,vec3(-17,.55,-15.5),vec3(-7,3.85,-4.5)); } else if(r.x<6.){ if(r.z>-18.&&r.y<8.) return clamp(q,vec3(-5,.55,-17.5),vec3(5,7.15,-4.5)); } else if(r.z>-14.&&r.y<4.) return clamp(q,vec3(7,.55,-13.5),vec3(17,3.85,-4.5)); }
  else if(r.x<-6.&&r.z<16.&&r.y<4.5) return clamp(q,vec3(-17,.55,6.5),vec3(-7,3.85,15.5)); return q; }
vec3 giE(vec3 P,vec3 N){ vec3 u=(giRoom(P,N,P+N*.55)-uGIo)/uGIs; vec4 n=vec4(1,N);
  return max(vec3(dot(texture(uGIr,u),n),dot(texture(uGIg,u),n),dot(texture(uGIb,u),n)),0.)*uAmb; }
vec3 giS(vec3 P,vec3 N,vec3 R){ vec3 u=(giRoom(P,N,P+R*.6)-uGIo)/uGIs; vec4 n=vec4(1,R); return max(vec3(dot(texture(uGIr,u),n),dot(texture(uGIg,u),n),dot(texture(uGIb,u),n)),0.)*uAmb; }
vec3 giA(vec3 P){ vec3 u=(P-uGIo)/uGIs; return max(vec3(texture(uGIr,u).x,texture(uGIg,u).x,texture(uGIb,u).x),0.)*uAmb; }
const vec2 PD[8]=vec2[](vec2(-.33,-.93),vec2(.79,-.53),vec2(-.86,.11),vec2(.12,-.15),vec2(.55,.35),vec2(-.35,.55),vec2(.22,.92),vec2(.95,.12));
float sunVis(vec3 P,vec3 N,float rnd,int n){ vec3 q=(uSunVP*vec4(P+N*.035,1)).xyz; if(any(greaterThan(abs(q.xy),vec2(1)))) return 1.; q.xy=q.xy*.5+.5; float s=0.; float a=rnd*6.283; mat2 R=mat2(cos(a),sin(a),-sin(a),cos(a)); float w=.00055*mix(5.,1.,smoothstep(.6,.95,distance(P,uCam)));  // what is in the hand would show the little squares of the shadow map
  for(int i=0;i<n;i++) s+=texture(uSunSh,vec3(q.xy+R*PD[i]*w,q.z-.0004)); return s/float(n); }
float cubeVis(int idx,vec3 lp,float r,vec3 P,vec3 N,float rnd){ vec3 v=P+N*.045-lp; vec3 a=abs(v); float z=max(a.x,max(a.y,a.z)); float n=.04; float dref=r/(r-n)-(r*n)/(r-n)/z;
  if(LITE) return texture(uCubeSh,vec4(v,float(idx)),dref-.0009); float s=0.; vec3 t=normalize(cross(v,vec3(.3,.9,.2))),b=normalize(cross(v,t)); float ang=rnd*6.283; for(int i=0;i<4;i++){ vec2 o=PD[i*2]; o=vec2(o.x*cos(ang)-o.y*sin(ang),o.x*sin(ang)+o.y*cos(ang))*.035; s+=texture(uCubeSh,vec4(v+(t*o.x+b*o.y)*min(z,2.5),float(idx)),dref-.0006); } return s*.25; }
// Flashlight (cor.a = 2): strong core, wide glow around it and the faint ring the reflector draws at the edge.
float lampBeam(float c){ if(c<=.05) return 0.; float t=sqrt(max(1.-c*c,0.))/c; return exp(-t*t*30.)+.26*(1.-smoothstep(.20,.66,t))+.05*exp(-(t-.33)*(t-.33)*900.); }
float lampVis(vec3 P,vec3 N,float rnd,int n){ vec4 h=uLampVP*vec4(P+N*.03,1); if(h.w<=0.) return 1.; vec3 q=h.xyz/h.w; if(any(greaterThan(abs(q.xy),vec2(1)))) return 1.; q.xy=q.xy*.5+.5; float s=0.,a=rnd*6.283,w=.0016+.0022*sat(1.-h.w*.12); mat2 R=mat2(cos(a),sin(a),-sin(a),cos(a)); for(int i=0;i<n;i++) s+=texture(uLampSh,vec3(q.xy+R*PD[i]*w,q.z-.00012)); return s/float(n); }
float lightAtt(int i,vec3 P,bool bx,out vec3 l){ vec3 d=L[i].pr.xyz-P; float r=L[i].pr.w,dd=dot(d,d); l=vec3(0,1,0); if(dd>r*r) return 0.; if((bx||L[i].lo.w<0.)&&(any(lessThan(P,L[i].lo.xyz))||any(greaterThan(P,L[i].hi.xyz)))) return 0.;
  float ds=sqrt(dd); l=d/ds; float w=1.-dd*dd/(r*r*r*r); float a=w*w/(dd+.06); if(L[i].col.a>1.5){ a=w*w/(dd*.45+2.)*lampBeam(dot(-l,L[i].dir.xyz)); if(bx) a*=.10*smoothstep(.8,4.,ds); } else if(L[i].dir.w<-1.2) a=w*w/(dd+.45)*(.30+.70*smoothstep(-.45,.95,dot(-l,L[i].dir.xyz))); else if(L[i].dir.w>-1.) a*=smoothstep(L[i].dir.w,L[i].hi.w,dot(-l,L[i].dir.xyz)); return a; }
float D_(float nh,float a){float a2=a*a;float d=nh*nh*(a2-1.)+1.;return a2/(PI*d*d);}
vec3 brdf(vec3 N,vec3 V,vec3 l,vec3 alb,vec3 F0,float rough,float metal){ vec3 H=normalize(V+l); float nl=sat(dot(N,l)),nv=max(dot(N,V),.05),nh=sat(dot(N,H)),vh=sat(dot(V,H)); float a=max(rough*rough,.003);
  float k=(rough+1.);k=k*k/8.; float G=1./((nl*(1.-k)+k)*(nv*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-vh,5.); return (alb*(1.-metal)*(1.-F)/PI+F*D_(nh,a)*G*.25)*nl; }
)";

static const char* FS_LIGHT = R"(
in vec2 uv; out vec4 o;
uniform sampler2D uG0,uG1,uG2,uD,uAO,uHist; uniform mat4 uInvVP,uVP,uPrevVP; uniform float uNear; uniform int uSSR,uAOOn;
vec3 pos(vec2 u,float d){vec4 h=uInvVP*vec4(u*2-1,d,1);return h.xyz/h.w;}
// The player's body: capsules between the point and the light, with a penumbra that opens with distance. i0 skips the legs when the point belongs to them.
uniform vec4 uBodyA[20],uBodyB[20],uBodyS; uniform int uBodyN; uniform float uBodyK;
float bodyVis(vec3 P,vec3 l,float far,float size,int i0){
  vec3 oo=P-uBodyS.xyz; float el=1.-l.y*l.y,lh=dot(l,oo),tt=el>1e-4?clamp((oo.y*l.y-lh)/el,0.,far):0.; float sy=clamp(oo.y+l.y*tt,-.62,.62); tt=clamp(l.y*sy-lh,0.,far); vec3 q=oo+l*tt; q.y-=sy; float R=uBodyS.w+size*tt; if(dot(q,q)>R*R) return 1.; float v=1.;  // before anything else, a single capsule around the body
  for(int i=i0;i<uBodyN;i++){ vec3 A=uBodyA[i].xyz,b=uBodyB[i].xyz-A,o=P-A; float r=uBodyA[i].w,bb=max(dot(b,b),1e-6),bl=dot(b,l),bo=dot(b,o),lo=dot(l,o),den=bb-bl*bl;
    float s=den>1e-5?clamp((bo-bl*lo)/den,0.,1.):0.; float t=clamp(s*bl-lo,0.,far); s=clamp((bo+t*bl)/bb,0.,1.); t=clamp(s*bl-lo,0.,far); float k=.005+size*t; v*=smoothstep(-k,k,length(o+l*t-b*s)-r); if(v<.004) return 0.; }
  return v; }
float bodyAO(vec3 P,vec3 N){ vec3 c=uBodyS.xyz-P; if(dot(c.xz,c.xz)>1.4) return 1.; float v=1.; for(int i=0;i<min(uBodyN,7);i++){ vec3 A=uBodyA[i].xyz,b=uBodyB[i].xyz-A; vec3 q=A+b*clamp(dot(P-A,b)/max(dot(b,b),1e-6),0.,1.)-P; float d2=dot(q,q),r=uBodyA[i].w; v*=1.-.75*sat(dot(N,q)/sqrt(d2)+.15)*min(r*r/d2,1.); } return v; }
void main(){
  float d=texelFetch(uD,ivec2(gl_FragCoord.xy),0).r; 
  if(d<=0.){ vec4 h=uInvVP*vec4(uv*2-1,.5,1); o=vec4(sky(normalize(h.xyz/h.w-uCam),true),1); return; }
  vec4 g0=texelFetch(uG0,ivec2(gl_FragCoord.xy),0),g1=texelFetch(uG1,ivec2(gl_FragCoord.xy),0); vec3 em=texelFetch(uG2,ivec2(gl_FragCoord.xy),0).rgb;
  vec3 P=pos(uv,d),N=normalize(g1.xyz),V=normalize(uCam-P); bool leaf=g1.w<0.; int own=g1.w>3.5?2:g1.w>1.5?1:0; float rough=max(abs(g1.w)-2.*float(own),.03); bool body=uBodyN>0&&own<2; int i0=own*6; vec3 alb=g0.rgb*g0.rgb; float metal=g0.a;
  vec3 F0=mix(vec3(.04),alb,metal); float rnd=LITE?.13:fract(ign(gl_FragCoord.xy)+uFrame*.61803); float ao=texture(uAO,uv).r,touch=mix(1.,ao,.85); float bias=uNear/d<.35?.15:1.;
  vec3 c=em;  // touch: the shadow maps are too coarse for the line where a mug meets the table, so the lamps, which are never points, lose part of their light there too
  if(dot(uSunCol,vec3(1))>.001){ float nl=dot(N,uSunDir); if(nl>0.||leaf){ float s=sunVis(P,N*bias,rnd,LITE?4:8); if(body&&s>0.) s*=mix(1.,bodyVis(P,uSunDir,60.,.018,i0),uBodyK); s*=mix(1.,ao,.6); if(s>0.){ if(leaf) c+=uSunCol*s*alb*(.32*sat(nl*.6+.4)+.55*pow(sat(dot(-V,uSunDir)),3.)+.1); else c+=uSunCol*s*brdf(N,V,uSunDir,alb,F0,rough,metal); } } }
  int n=int(cnt.x);
  for(int i=0;i<n;i++){ vec3 l; float a=lightAtt(i,P,false,l); if(a<=0.0005) continue; float nl=dot(N,l); if(nl<=0.&&!leaf) continue; int si=int(L[i].lo.w); float s=1.; if(L[i].col.a>1.5){ s=lampVis(P,N,rnd,LITE?4:8); if(own==2) s*=.01; } else if(si>=0) s=cubeVis(si,L[i].pr.xyz,L[i].pr.w,P,N*bias,rnd); if(s<=0.) continue; if(body&&L[i].col.a<.5&&a*nl*dot(L[i].col.rgb,vec3(.34))>.006){ float D=distance(P,L[i].pr.xyz); s*=mix(1.,bodyVis(P,l,D,.09/max(D,.5),i0),uBodyK); }
    c+=L[i].col.rgb*a*s*touch*(leaf?alb*.25*sat(nl*.5+.5):brdf(N,V,l,alb,F0,rough,metal)); }
  vec3 E,R=reflect(-V,N),spec; if(LITE){ vec3 u=(giRoom(P,N,P+N*.55)-uGIo)/uGIs; vec4 a=texture(uGIr,u),b=texture(uGIg,u),h=texture(uGIb,u),n1=vec4(1,N),r1=vec4(1,R); E=max(vec3(dot(a,n1),dot(b,n1),dot(h,n1)),0.)*uAmb; spec=max(vec3(dot(a,r1),dot(b,r1),dot(h,r1)),0.)*uAmb/PI*1.4; } else { E=giE(P,N); spec=giS(P,N,R)/PI*1.4; }
  if(uAOOn>0&&body&&own==0) ao*=mix(1.,bodyAO(P,N),uBodyK); float nv=sat(dot(N,V)); vec2 ab=vec2(-1.04,1.04)*(min((1.-rough)*(1.-rough),exp2(-9.28*nv))*(1.-rough)+.0425-.0275*rough)+vec2(1.04,0.)*0.+vec2(-.572,.022)*rough+vec2(1.,-.04)*1.; 
  vec3 Fe=F0*sat(ab.x*.8+.1)+sat(.35*pow(1.-nv,5.)*(1.-rough)); float so=sat(pow(nv+ao,rough)-1.+ao);
  if(uRain>0.&&rough<.36&&!leaf&&own==0&&R.y>0.) spec=mix(spec,sky(R,false),uRain*openSky(P+N*.2)*smoothstep(.36,.12,rough)*(1.-metal*.5));  // the wet floor mirrors the sky of the storm
  if(uSSR>0&&rough<.5&&!leaf){ // screen-space reflection
    vec3 rr=normalize(R+(vec3(h12(gl_FragCoord.xy+uFrame),h12(gl_FragCoord.yx+uFrame*1.7),h12(gl_FragCoord.xy*1.3+uFrame))-.5)*rough*rough*1.4); float t=.05+.12*rnd; float st=.10; 
    for(int i=0;i<26;i++){ vec3 q=P+N*.02+rr*t; vec4 h=uVP*vec4(q,1); if(h.w<uNear) break; vec2 u=h.xy/h.w*.5+.5; if(any(lessThan(u,vec2(0)))||any(greaterThan(u,vec2(1)))) break; float sd=uNear/max(texture(uD,u).r,1e-6); float dz=h.w-sd;
      if(dz>0.&&dz<.12+st*1.3&&sd>.35){ vec4 ph=uPrevVP*vec4(q,1); vec2 pu=ph.xy/ph.w*.5+.5; vec2 e=smoothstep(vec2(0),vec2(.08),pu)*smoothstep(vec2(1),vec2(.92),pu); vec3 hc=min(texture(uHist,pu).rgb,vec3(12)); spec=mix(spec,hc,e.x*e.y*smoothstep(.5,.25,rough)); so=max(so,.8); break; }
      t+=st; st*=1.17; } }
  vec3 many=max(vec3(ao),((ao*(2.0404*alb-.3324)-(4.7951*alb-.6417))*ao+2.7552*alb+.6903)*ao);  // in a light-coloured corner the light bounces several times: it darkens less, and in its own colour
  c+=E*alb*(1.-metal)*many/PI*(leaf?1.25:1.)+spec*Fe*so;
  o=vec4(LITE&&any(isnan(c))?vec3(0):c,1);  // with no averaging afterwards, nothing else would stop a bad point from spreading through the glow
})";

// Ambient occlusion by horizons (GTAO): in a few vertical planes through the point, how high the surroundings rise on each side; what is left open between the two
// horizons, weighted by the slope of the surface, is how much of the ambient light arrives. The noise changes every frame and the temporal anti-aliasing averages it.
static const char* FS_AO = R"(
in vec2 uv; out float o; uniform sampler2D uG1,uD; uniform mat4 uInvVP; uniform vec3 uEye,uRight,uUp; uniform vec2 uLens; uniform float uNear,uFrame;
vec3 at(vec2 u,float d){ vec4 h=uInvVP*vec4(u*2-1,d,1); return h.xyz/h.w; }
void main(){ float d=texture(uD,uv).r; if(d<=0.){o=1.;return;} vec3 P=at(uv,d),N=normalize(texture(uG1,uv).xyz),V=normalize(uEye-P); float vz=uNear/d,R=min(1.1,vz*.45); P+=N*.0025*vz;
  vec2 px=1./vec2(textureSize(uD,0)); vec2 reach=min(R*uLens/vz,vec2(.22)); if(reach.y<px.y*2.){o=1.;return;}  // radius in fractions of the screen
  float n1=ign(gl_FragCoord.xy+5.588*mod(uFrame,64.)),n2=fract(ign(gl_FragCoord.yx+vec2(17.3,3.1))+uFrame*.61803),vis=0.; const int SL=3,ST=5;
  for(int i=0;i<SL;i++){ float f=(float(i)+n1)*PI/float(SL); vec2 w=vec2(cos(f),sin(f)); vec3 D=uRight*w.x+uUp*w.y,O=D-V*dot(D,V),A=normalize(cross(O,V)),Q=N-A*dot(N,A); float ql=length(Q)+1e-5; float cn=sat(dot(Q,V)/ql),n=sign(dot(O,Q))*acos(cn); vec2 low=cos(vec2(n+PI*.5,n-PI*.5)),hc=low;
    for(int k=0;k<ST;k++){ float s=(float(k)+n2)/float(ST); s=s*s*.96+.04; vec2 of=w*reach*s; of+=sign(of)*px*.75;
      for(int e=0;e<2;e++){ vec2 u=uv+(e==0?of:-of); if(any(lessThan(u,vec2(0)))||any(greaterThan(u,vec2(1)))) continue; vec3 q=at(u,max(textureLod(uD,u,0.).r,1e-7))-P; float l=length(q); float c=mix(low[e],dot(q/l,V),sat((R-l)/(R*.65))); hc[e]=max(hc[e],c); } }
    float h0=n+max(-acos(clamp(hc.y,-1.,1.))-n,-PI*.5),h1=n+min(acos(clamp(hc.x,-1.,1.))-n,PI*.5),sn=sin(n); vis+=ql*.25*(cn+2.*h0*sn-cos(2.*h0-n)+cn+2.*h1*sn-cos(2.*h1-n)); }
  o=pow(sat(vis/float(SL)),1.9); })";
static const char* FS_AOBLUR = R"(
in vec2 uv; out float o; uniform sampler2D uAO,uD; uniform float uNear;
void main(){ vec2 px=1./vec2(textureSize(uAO,0)); float z=uNear/max(texture(uD,uv).r,1e-6),s=0.,w=0.; for(int y=-2;y<2;y++)for(int x=-2;x<2;x++){ vec2 u=uv+(vec2(x,y)+.5)*px; float zz=uNear/max(texture(uD,u).r,1e-6); float k=max(0.,1.-abs(zz-z)/(z*.04+.01))+1e-4; s+=texture(uAO,u).r*k; w+=k; } o=s/w; })";

static const char* FS_FOG = R"(
in vec2 uv; out vec4 o; uniform sampler2D uD; uniform mat4 uInvVP; uniform vec4 uFog; uniform vec3 uFogCol; uniform int uK; // density, decay, sun, lights
void main(){ float d=texture(uD,uv).r; vec4 h=uInvVP*vec4(uv*2-1,max(d,1e-5),1); vec3 P=h.xyz/h.w; vec3 rd=P-uCam; float len=length(rd); rd/=len; float all=len; len=min(len,46.);
  int K=uK; float rnd=fract(ign(gl_FragCoord.xy)+(LITE?0.:uFrame*.61803)); float T=1.; vec3 S=vec3(0); float g=.55,cs=dot(rd,uSunDir); float ph=(1.-g*g)/(4.*PI*pow(1.+g*g-2.*g*cs,1.5))+.03; float t0=0.; int n=int(cnt.x);
  for(int i=0;i<K;i++){ float u=(float(i)+rnd)/float(K); float t=len*u*u; float dt=len*(2.*u)/float(K); vec3 p=uCam+rd*t; float de=uFog.x*(exp(-max(p.y,0.)*uFog.y))*(.55+.9*texture(uNoise,p*.06+vec3(uTime*.006,0,uTime*.004)).r);
    vec3 a=giA(p)*.10*uFogCol; a+=uSunCol*ph*uFog.z*sunVis(p,vec3(0),fract(rnd+float(i)*.37),1);
    for(int k=0;k<n;k++){ vec3 l; float at=lightAtt(k,p,true,l); if(at>.0005&&L[k].col.a>1.5) at*=lampVis(p,vec3(0),fract(rnd+float(i)*.37),1); if(at>.0005) a+=L[k].col.rgb*min(at,6.)*.055*uFog.w; }
    float e=exp(-de*dt); S+=T*a*(1.-e); T*=e; }
  if(d>0.&&all>46.){ float e=exp(-(all-46.)*uFog.x*.42); S+=T*sky(normalize(vec3(rd.x,.012,rd.z)),false)*(1.-e); T*=e; }  // beyond the volume, the color of the horizon, below the lowest ridge: any higher and its gaps become bands on the hill
  o=vec4(S,T); })";
static const char* FS_FOGAPPLY = R"(
in vec2 uv; out vec4 o; uniform sampler2D uFogT,uD; uniform float uNear;
void main(){ vec2 px=1./vec2(textureSize(uFogT,0)); float z=uNear/max(texture(uD,uv).r,1e-5); vec4 s=vec4(0); float w=0.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ vec2 u=uv+vec2(x,y)*px; float zz=uNear/max(texture(uD,u).r,1e-5); float k=1./(.02+abs(zz-z)/z)*(x==0&&y==0?2.:1.); s+=texture(uFogT,u)*k; w+=k; } s/=w; o=vec4(s.rgb,s.a); })";

// ---------------------------------------------------------------- Transparents
static const char* FS_GLASS = R"(
in vec3 vW,vL,vN; in vec4 vC,vM; in vec2 vUV; flat in int vId; out vec4 o; uniform vec4 uAge; uniform vec3 uDust; uniform float uEmis;
void main(){ float fw=length(fwidth(vW)); vec3 N=normalize(vN),V=normalize(uCam-vW); if(dot(N,V)<0.) N=-N; float f=.04+.96*pow(1.-dot(N,V),5.); vec3 R=reflect(-V,N); vec3 c=pow(vC.rgb,vec3(2.2)); float em=vC.a*vC.a*32.*uEmis;
  float w=uAge.x*vM.w; float n=texture(uNoise,vW*.6).r*.6+texture(uNoise,vW*2.1).r*.4; float dirt=w*smoothstep(.35,.7,n)*.75; float s=sunVis(vW,N*.0,.3,LITE?1:2); vec3 H=normalize(V+uSunDir);
  vec3 E=LITE?giE(vW,N)*2.:giE(vW,-N)+giE(vW,N); vec3 col=(giE(vW+R*.5,R)/PI*1.5+sky(R,false)*.35*s)*f+c*E*.06; col+=uSunCol*s*(pow(sat(dot(N,H)),400.)*3.+.06*c*sat(abs(dot(N,uSunDir)))); float a=sat(vM.y*.5+f*.6); col+=mix(uDust,vec3(.05,.10,.03),uAge.z)*dirt*(E/PI+uSunCol*s*.15); a=max(a,dirt*.85);
  if(uRain>0.){ // rain on the panes that have the sky on one of their sides
    float o1=openSky(vW-N*.9+vec3(0,.05,0)),o2=openSky(vW+N*.9+vec3(0,.05,0)),wet=uRain*max(o1,o2);
    if(wet>.01){ vec3 T=abs(N.y)>.985?vec3(1,0,0):normalize(cross(vec3(0,1,0),N)),B=cross(N,T); if(B.y<0.) B=-B; vec2 p=vec2(dot(vW,T),dot(vW,B)); float near=smoothstep(.016,.0040,fw),film=wet*(.035+.05*(1.-near)); vec3 d=vec3(0);
      if(near>0.){ d=beads(p,.040,.55*wet,uTime); vec3 b=beads(p*1.07+3.7,.019,.60*wet,uTime*1.2),r=runs(p,.075,1.15,.62*wet,.42*mix(.35,1.,sat(1.-abs(N.y))),uTime); if(b.z>d.z) d=b; if(r.z>.04) d=r; d.z*=near; }
      if(d.z>.03){ vec3 through=o1>.5?-N:N,Dv=normalize(through-(T*d.x+B*d.y)*1.15),Nd=normalize(N+(T*d.x+B*d.y)*.9); vec3 env=giE(vW+through*.5,-Dv)/PI*.55+(o1>.5?sky(Dv,false)*.85:vec3(0))+uSunCol*.06; int n=int(cnt.x);
        for(int i=0;i<n;i++){ vec3 l; float at=lightAtt(i,vW,L[i].col.a<=1.5,l); if(at>0.) env+=L[i].col.rgb*at*(pow(sat(dot(Nd,normalize(V+l))),90.)*.9+pow(sat(dot(Dv,l)),24.)*.12); }
        col=mix(col,env*(.45+.55*smoothstep(1.,.35,length(d.xy))),d.z*.8); a=max(a,d.z*.62); }
      col+=film*(E*.5/PI+uSunCol*.05); a=max(a,film); } }
  o=vec4(col+c*em,a); })";
static const char* VS_PART = R"(
layout(location=0) in vec4 aP; layout(location=1) in vec4 aC; layout(location=2) in vec4 aK; // pos+size, color+additive, type+rot+stretch+light
uniform mat4 uVP; uniform vec3 uRight,uUp; out vec2 q; out vec4 c; flat out vec4 k; out float vz; 
void main(){ vec2 v=vec2(gl_VertexID&1,gl_VertexID>>1)*2-1; q=v; k=aK; float cs=cos(aK.y),sn=sin(aK.y); vec2 r=vec2(v.x*cs-v.y*sn*aK.z,v.x*sn+v.y*cs*aK.z)*aP.w; vec3 w=aP.xyz+uRight*r.x+uUp*r.y; vec3 li=mix(vec3(1),giA(aP.xyz)*.35+uSunCol*.12*sunVis(aP.xyz,vec3(0),.2,1),aK.w); c=vec4(aC.rgb*li,aC.a); gl_Position=uVP*vec4(w,1); vz=gl_Position.w; })";
static const char* FS_PART = R"(
in vec2 q; in vec4 c; flat in vec4 k; in float vz; out vec4 o; uniform sampler2D uD; uniform float uNear; 
void main(){ float r=length(q); float a; int t=int(k.x+.5); if(t==0) a=smoothstep(1.,.0,r); else if(t==1){ float n=texture(uNoise,vec3(q*.22+k.y,k.y*.3)).r; a=smoothstep(1.,.15,r+(n-.5)*.9)*.8; } else if(t==2) a=smoothstep(1.,.7,abs(q.x)*2.2+q.y*q.y); else if(t==4){ float y=q.y*.5+.5; float n=texture(uNoise,vec3(q.x*.18+k.z*.37,y*.35-uTime*.55,k.z*.21)).r-.5; float x=abs(q.x+n*1.5*y); float w=.62*sqrt(sat(y*5.))*pow(max(1.-y,0.),.75); a=smoothstep(w,w*.25,x)*smoothstep(0.,.12,y)*step(.001,w); } else a=step(r,.8);
  float sd=uNear/max(texelFetch(uD,ivec2(gl_FragCoord.xy),0).r,1e-6); a*=sat((sd-vz)/(t==1?.6:.05))*sat((vz-.25)*3.); a*=abs(c.a); if(a<.002) discard; o=c.a<0.?vec4(c.rgb*a,0.):vec4(c.rgb*a,a); })";

// ---------------------------------------------------------------- Post
static const char* FS_TAA = R"(
in vec2 uv; out vec4 o; uniform sampler2D uCur,uHist,uD; uniform mat4 uInvVP,uPrevVP; uniform float uReset,uNear,uFast,uNew;  // uNew: how much more of the new frame is kept, for a sharper picture when the camera does not jitter
vec3 tm(vec3 c){return c/(1.+luma(c));} vec3 itm(vec3 c){return c/max(1.-luma(c),1e-4);}
void main(){ vec2 px=1./vec2(textureSize(uCur,0)); vec3 c=tm(texture(uCur,uv).rgb),m=c,m2=c*c; float dm=texture(uD,uv).r; vec2 du=vec2(0);
  for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ if(x==0&&y==0) continue; vec2 u=uv+vec2(x,y)*px; vec3 s=tm(texture(uCur,u).rgb); m+=s; m2+=s*s; float d=texture(uD,u).r; if(d>dm){dm=d;du=vec2(x,y)*px;} }
  m/=9.; vec3 sg=sqrt(max(m2/9.-m*m,0.)); float d=max(dm,1e-5); vec2 hu; if(uNear/d<.34) hu=uv; else { vec4 h=uInvVP*vec4((uv+du)*2-1,d,1); vec4 p=uPrevVP*vec4(h.xyz/h.w,1); hu=p.xy/p.w*.5+.5-du; }
  if(uReset>.5||any(lessThan(hu,vec2(0)))||any(greaterThan(hu,vec2(1)))){ o=vec4(max(itm(c),0.),1); return; }
  vec3 H=tm(texture(uHist,hu).rgb); H=clamp(H,m-sg*1.25,m+sg*1.25); float vel=length((hu-uv)/px); float k=mix(.07,.16,sat(vel*.04))*uNew; if(uNear/d<.34) k=.2; if(uFast>.5) k=max(k,dm<=0.?.6:.3); o=vec4(max(itm(mix(H,c,k)),0.),1); if(any(isnan(o))) o=vec4(0,0,0,1); })";

// FXAA: looks for edges in the finished frame alone, by brightness as the eye will see it (already exposed), walks along each one to its two ends, and mixes the pixel with its neighbor across the edge.
static const char* FS_FXAA = R"(
in vec2 uv; out vec4 o; uniform sampler2D uCur,uExpo; float ex=1.; vec2 px;
vec3 tm(vec3 c){return c/(1.+luma(c));} vec3 itm(vec3 c){return c/max(1.-luma(c),1e-4);} float L(vec2 u){ float l=luma(texture(uCur,u).rgb)*ex; return sqrt(l/(1.+l)); }
void main(){ px=1./vec2(textureSize(uCur,0)); vec3 c=max(texture(uCur,uv).rgb,0.); o=any(isnan(c))?vec4(0,0,0,1):vec4(c,1); ex=texture(uExpo,vec2(.5)).r; if(!(ex>0.)) ex=1.;
  float M=L(uv),N=L(uv+vec2(0,px.y)),S=L(uv-vec2(0,px.y)),E=L(uv+vec2(px.x,0)),W=L(uv-vec2(px.x,0)),hi=max(M,max(max(N,S),max(E,W))),lo=min(M,min(min(N,S),min(E,W))),rg=hi-lo; if(!(rg>max(.035,hi*.11))) return;
  float NE=L(uv+px),SW=L(uv-px),NW=L(uv+vec2(-px.x,px.y)),SE=L(uv+vec2(px.x,-px.y)); bool hz=abs(NW+SW-2.*W)+2.*abs(N+S-2.*M)+abs(NE+SE-2.*E)>=abs(NW+NE-2.*N)+2.*abs(W+E-2.*M)+abs(SW+SE-2.*S);
  float a=hz?N:E,b=hz?S:W,ga=abs(a-M),gb=abs(b-M); vec2 ac=(hz?vec2(0,px.y):vec2(px.x,0))*(ga>=gb?1.:-1.),al=hz?vec2(px.x,0):vec2(0,px.y); float mid=.5*((ga>=gb?a:b)+M),g=.25*max(ga,gb);
  float dp=0.,dn=0.,ep=0.,en=0.; bool fp=false,fn=false; for(int i=0;i<10&&!(fp&&fn);i++){ float st=i<5?1.:i<8?2.:4.; if(!fp){ dp+=st; vec2 u=uv+al*dp; ep=.5*(L(u)+L(u+ac))-mid; fp=abs(ep)>=g; } if(!fn){ dn+=st; vec2 u=uv-al*dn; en=.5*(L(u)+L(u+ac))-mid; fn=abs(en)>=g; } }
  float k=(((dp<dn?ep:en)<0.)!=(M-mid<0.))?.5-min(dp,dn)/(dp+dn):0.,sp=sat(abs((2.*(N+S+E+W)+NE+NW+SE+SW)/12.-M)/rg); sp=sp*sp*(3.-2.*sp); k=max(k,sp*sp*.75);
  vec3 r=itm(mix(tm(c*ex),tm(max(texture(uCur,uv+ac).rgb,0.)*ex),k))/ex; if(!any(isnan(r))) o=vec4(r,1); })";

static const char* FS_DOWN = R"(
in vec2 uv; out vec4 o; uniform sampler2D uS; uniform float uFirst;
vec3 s(vec2 u){vec3 c=min(texture(uS,u).rgb,vec3(60)); return uFirst>.5?c/(1.+luma(c)*.08):c;}
void main(){ vec2 p=1./vec2(textureSize(uS,0)); if(LITE){ o=vec4((s(uv+p*vec2(-.75,-.75))+s(uv+p*vec2(.75,-.75))+s(uv+p*vec2(-.75,.75))+s(uv+p*vec2(.75,.75)))*.25,1); return; } vec3 a=s(uv)*.125; a+=(s(uv+p*vec2(-1,-1))+s(uv+p*vec2(1,-1))+s(uv+p*vec2(-1,1))+s(uv+p*vec2(1,1)))*.125; a+=(s(uv+p*vec2(-2,-2))+s(uv+p*vec2(2,-2))+s(uv+p*vec2(-2,2))+s(uv+p*vec2(2,2)))*.03125; a+=(s(uv+p*vec2(0,-2))+s(uv+p*vec2(-2,0))+s(uv+p*vec2(2,0))+s(uv+p*vec2(0,2)))*.0625; o=vec4(a,1); })";
static const char* FS_UP = R"(
in vec2 uv; out vec4 o; uniform sampler2D uS;
void main(){ vec2 p=1.2/vec2(textureSize(uS,0)); vec3 a=texture(uS,uv).rgb*4.; a+=(texture(uS,uv+vec2(p.x,0)).rgb+texture(uS,uv-vec2(p.x,0)).rgb+texture(uS,uv+vec2(0,p.y)).rgb+texture(uS,uv-vec2(0,p.y)).rgb)*2.; a+=texture(uS,uv+p).rgb+texture(uS,uv-p).rgb+texture(uS,uv+vec2(p.x,-p.y)).rgb+texture(uS,uv+vec2(-p.x,p.y)).rgb; o=vec4(a/16.,1); })";
static const char* FS_EXPO = R"(
in vec2 uv; out vec4 o; uniform sampler2D uS,uPrev; uniform float uK; uniform vec3 uRange; // minimum, maximum, target
void main(){ float l=0.; for(int y=0;y<6;y++)for(int x=0;x<8;x++){ vec2 u=(vec2(x,y)+.5)/vec2(8,6); l+=log(luma(texture(uS,u).rgb)+.0008); } l=exp(l/48.); float e=clamp(uRange.z/l,uRange.x,uRange.y); float p=texture(uPrev,vec2(.5)).r; if(p<=0.||isnan(p)) p=e; o=vec4(mix(p,e,uK)); })";

static const char* FS_FINAL = R"(
in vec2 uv; out vec4 o; uniform sampler2D uS,uBloom,uExpo; uniform float uTime,uWarp,uFade,uBloomK,uStatic,uRoll,uSync,uTape,uBlur,uExpoK,uVig; uniform vec3 uLift,uGain,uFadeCol; uniform float uSatu,uGamma,uAspect; uniform vec4 uFilt; uniform float uFine,uBright; uniform int uFilm;  // filter: block side in pixels, strength, line period, tones; uFine = 1 keeps reading clean
vec2 soft=vec2(0); vec3 shot(vec2 p){ if(soft.x<=0.) return texture(uS,p).rgb; return (texture(uS,p+soft).rgb+texture(uS,p-soft).rgb+texture(uS,p+vec2(soft.x,-soft.y)).rgb+texture(uS,p+vec2(-soft.x,soft.y)).rgb)*.25; }
vec3 aces(vec3 v){ v=mat3(.59719,.07600,.02840,.35458,.90834,.13383,.04823,.01566,.83777)*v; vec3 a=v*(v+.0245786)-.000090537,b=v*(.983729*v+.4329510)+.238081; v=a/b; return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*v,0.,1.); }
void main(){ float F=uFilt.y,raw=1.-uFine; vec2 res=gl_FragCoord.xy/uv,cell=floor(gl_FragCoord.xy/uFilt.x),V=mix(uv,(cell+.5)*uFilt.x/res,uFilt.x>1.?raw:0.); soft=uFilt.x>1.?raw*.25*uFilt.x/res:vec2(0);
  vec2 q=V-.5; float r2=dot(q*vec2(uAspect/1.6,1),q*vec2(uAspect/1.6,1)); vec2 u=V; u+=q*(r2*.044-.026)*F*raw; float st=uStatic,tv=sat(max(max(st,uTape),uSync)),seam=0.,head=0.,tb=0.;
  u+=q*uWarp*(-.55*r2+.10*sin(uTime*31.+r2*40.));
  if(tv>0.){ // analog TV changing channels: curved tube, lost sync, rolling picture and VHS tape
    u+=q*r2*.20*tv; vec2 e=abs(u-.5); seam=smoothstep(.497,.503,max(e.x,e.y)); float ln=floor(uv.y*270.),fr=floor(uTime*30.);
    u.y=u.y+uRoll; if(uRoll!=0.){ u.y=fract(u.y); seam=max(seam,smoothstep(.455,.47,abs(u.y-.5))); }
    float hold=uSync*uSync*((uv.y-.5)*(1.5+.5*sin(uTime*7.))+.10*sin(uv.y*17.+uTime*27.)+.05*sin(uv.y*61.-uTime*45.)); float cut=h12(vec2(floor(uv.y*14.+fr*.37),fr))-.5; float jit=h12(vec2(ln,fr))-.5;
    tb=max(uTape,st)*smoothstep(.10,.0,abs(uv.y-fract(.12+uTime*.33))); head=uTape*smoothstep(.055,.035,uv.y);
    u.x+=hold+max(st,uSync)*(cut*cut*cut*.55+.014*jit)+uTape*(.003*jit+.09*exp(-(1.-uv.y)*12.)*sin(uTime*11.))+tb*.07*(jit+.2)+head*(.07+.10*jit);
    float wrap=smoothstep(.0,.12,uSync); if(uSync>.004){ u.x=fract(u.x); seam=max(seam,wrap*smoothstep(.468,.48,abs(u.x-.5))); } u=clamp(u,0.,1.); }
  vec2 ca=q*r2*(.006+uWarp*.12+.010*F*raw)+vec2(tv*.006,0.); vec3 c=LITE&&tv<=0.&&uWarp==0.?shot(u):vec3(shot(u+ca).r,shot(u).g,shot(u-ca).b);
  vec2 px=1./vec2(textureSize(uS,0)); vec3 bl=(texture(uS,u+vec2(px.x,0)).rgb+texture(uS,u-vec2(px.x,0)).rgb+texture(uS,u+vec2(0,px.y)).rgb+texture(uS,u-vec2(0,px.y)).rgb)*.25; c=max(c+(c-min(bl,c*3.))*.35,0.);
  if(uTape>0.){ // VHS: color smeared and late to the right, ghost image, and black and white until the color locks
    vec2 k=vec2(.0085,0); vec3 cc=(texture(uS,u-k*.4).rgb+texture(uS,u-k).rgb+texture(uS,u-k*1.7).rgb+texture(uS,u-k*2.5).rgb)*.25; float l=luma(c); float lock=smoothstep(1.,.72,uTape); vec3 gh=texture(uS,max(u-vec2(.034,0),0.)).rgb; c=mix(c,mix(vec3(l),cc*min(l/max(luma(cc),1e-4),4.),lock),sat(uTape*1.6)); c+=mix(vec3(luma(gh)),gh,lock)*.20*uTape; }
  vec3 b=texture(uBloom,u).rgb; c=mix(c,b,uBloomK);
  if(uBlur>0.){ vec3 s=vec3(0); for(int i=0;i<16;i++){ float a=float(i)*2.4; s+=texture(uBloom,u+vec2(cos(a),sin(a)*uAspect)*sqrt(float(i)+.5)*.0042*uBlur).rgb; } c=mix(c,s/16.,sat(uBlur)); }
  float ex=texture(uExpo,vec2(.5)).r*uExpoK; c*=ex; c*=1.-uVig*smoothstep(.12,.72,r2);
  c=aces(c); c=pow(c,vec3(1./2.2)); c=pow(max(c*uGain+uLift*(1.-c),0.),vec3(uGamma)); c=mix(vec3(luma(c)),c,uSatu);
  float g=h12(gl_FragCoord.xy+fract(uTime*7.13)*511.)-.5; c+=g*.028*(1.-.5*luma(c));
  if(F>0.){ // grainy film seen on an old monitor: contrast, grain, few tones with dithering, lines and a band that passes slowly
    float k=F*mix(.35,1.,raw),l=luma(c); c=mix(c,c*c*(3.-2.*c),.34*k); c=mix(vec3(l),c,1.-.10*k); c*=1.-.30*k*smoothstep(.10,.62,r2); float t=floor(uTime*24.); vec2 s=floor(gl_FragCoord.xy/floor(uFilt.x*.5+.5))+vec2(fract(t*.317)*733.,fract(t*.731)*419.); float n=h12(s)+h12(s+61.7)-1.; c+=n*(.058*k)*(.45+.55*smoothstep(0.,.35,l)-.4*l)+(vec3(h12(s+7.1),h12(s+19.3),h12(s+37.9))-.5)*.012*k;  // grain finer than the block and weaker in the dark
   
    ivec2 b=ivec2(cell)&3; int m=b.x^b.y; float by=(float(((m&1)<<3)|((b.y&1)<<2)|(m&2)|((b.y&2)>>1))+.5)/16.-.5; c=mix(c,floor(c*uFilt.w+.5+by)/uFilt.w,.45*k*raw);
    float ln=.5+.5*cos(gl_FragCoord.y/uFilt.z*2.*PI); c*=1.-.20*k*ln+.07*k; c*=1.+.05*k*smoothstep(.10,.0,abs(uv.y-fract(-uTime*.055)*1.3+.15)); c=max(c,0.); }
  if(tv>0.){ vec2 sp=floor(uv*vec2(300.*uAspect*.75,300.)); float t=floor(uTime*60.); float n=h12(sp+vec2(fract(t*.317)*733.,fract(t*.731)*419.)); float n2=h12(vec2(floor(sp.x*.22),sp.y)+fract(t*.513)*391.); float snow=.06+1.15*mix(n,n*n2*1.7,.5); float band=.55+.45*sin(uv.y*7.-uTime*17.);
    float k=sat(st*st*1.15*band+smoothstep(.75,1.,st)); c=mix(vec3(luma(c)),c,1.-.6*st); c*=1.-seam*.94; c=mix(c,vec3(snow)*vec3(.92,1.,.96),k*.95); c+=step(1.-.06*st,n2)*st*.45;
    c=mix(c,vec3(n*n2*1.6),head*.75); c+=step(.90,n2)*tb*.55; c+=(n-.5)*.10*uTape; c*=1.-.16*tv*(.5+.5*cos(uv.y*300.*2.*PI)); vec2 d=max(abs(q)-vec2(.5)+vec2(.05/uAspect,.05),0.)*vec2(uAspect,1.); c*=1.-tv*smoothstep(.046,.052,length(d)); }
  if(uFilm==1){ // 16 mm film: warm black and white, coarse grain, vertical scratches, dust and flickering light
    float t=floor(uTime*18.),l=luma(c); l=l*l*(3.-2.*l)*.80+l*.22; vec2 s=floor(gl_FragCoord.xy/max(1.,floor(res.y/540.))); l+=(h12(s+vec2(fract(t*.317)*733.,fract(t*.731)*419.))-.5)*.17; l*=.90+.13*h12(vec2(t,3.)); l*=1.-.85*smoothstep(.10,.46,r2);
    for(int i=0;i<3;i++){ float x=h12(vec2(floor(t/(7.+float(i)*5.)),float(i)+9.)); l+=.20*smoothstep(.0011,.0,abs(uv.x-x-.002*sin(uv.y*9.+t)))*step(.45,h12(vec2(t,float(i)))); } vec2 d=vec2(h12(vec2(t,5.)),h12(vec2(t,6.))); l-=.6*smoothstep(.010,.004,length((uv-d)*vec2(uAspect,1.)))*step(.62,h12(vec2(t,7.))); c=max(l,0.)*vec3(1.,.94,.80); }
  if(uFilm==2){ // robot's memory: a single eye, blue-green, with scan lines
    float l=luma(c); c=mix(c,l*vec3(.62,1.12,1.02),.72); c*=.80+.20*cos(uv.y*res.y/3.*2.*PI); c+=(h12(gl_FragCoord.xy+fract(uTime)*311.)-.5)*.07; float e=length((uv-.5)*vec2(uAspect*.86,1.)); c*=1.-smoothstep(.46,.62,e); c+=vec3(.05,.10,.09)*smoothstep(.02,.0,abs(e-.60)); }
  if(uBright!=1.) c=pow(max(c,0.),vec3(uBright));
  c=mix(c,uFadeCol,uFade); o=vec4(c,1); })";

// ---------------------------------------------------------------- 2D (the Tin's screen, panels and interface)
static const char* VS_2D = R"(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC; layout(location=3) in float aT; uniform vec2 uSize; uniform float uFlip; out vec2 uv; out vec4 c; flat out int t; flat out float tq;
void main(){ uv=aUV; c=aC; t=int(aT+.5); tq=aT-float(t); vec2 p=aP/uSize*2-1; gl_Position=vec4(p.x,-p.y*uFlip,0,1); })";
static const char* FS_2D = R"(
in vec2 uv; in vec4 c; flat in int t; flat in float tq; out vec4 o; uniform sampler2D uMono,uDisp,uUi,uPeek; uniform sampler2DArray uTex; uniform float uTime;
void main(){ if(t==0){ o=c; } else if(t>=100){ o=texture(uTex,vec3(uv,t-100))*c; } else if(t==1||t==2||t==6){ float d=t==1?texture(uMono,uv).r:t==2?texture(uDisp,uv).r:texture(uUi,uv).r; float w=max(fwidth(d),.001)*.7; o=vec4(c.rgb,c.a*smoothstep(.5-w,.5+w,d)); }
  else if(t==3){ vec3 s=texture(uPeek,uv).rgb; float l=luma(s*c.a); l=l/(l+.55); l=pow(l,.85); vec2 px=1./vec2(textureSize(uPeek,0)); float e=abs(luma(texture(uPeek,uv+vec2(px.x,0)).rgb)-luma(texture(uPeek,uv-vec2(px.x,0)).rgb))+abs(luma(texture(uPeek,uv+vec2(0,px.y)).rgb)-luma(texture(uPeek,uv-vec2(0,px.y)).rgb)); l+=sat(e*c.a*.8)*.35; l*=.86+.14*sin(uv.y*700.); l+=(h12(uv*999.+uTime)-.5)*.10; o=vec4(c.rgb*l,1); } 
  else if(t==5){ float f=floor(uTime*40.); float n=h12(floor(uv*vec2(200,150))+vec2(fract(f*.37)*511.,fract(f*.73)*217.)); o=vec4(c.rgb*n*(.6+.4*sin(uv.y*11.+uTime*30.)),c.a); }
  else if(t==4){ float r=length(uv); o=vec4(c.rgb,c.a*smoothstep(1.,.92,r)); }
  else if(t==7){ o=vec4(c.rgb,c.a*sat((1.-abs(uv.y))/max(fwidth(uv.y),1e-5)+.5)); }
  else if(t==8){ float r=length(uv),w=max(length(vec2(dFdx(uv.x),dFdy(uv.y)))*.7071,1e-5),i=tq/.4; o=vec4(c.rgb,c.a*sat((1.-r)/w+.5)*(i>.001?sat((r-i)/w+.5):1.)); } else o=c; })";
