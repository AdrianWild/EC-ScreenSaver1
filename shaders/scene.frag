#version 120
#ifdef GL_ES
precision highp float;
#endif
uniform vec2 uRes; uniform float uT, uAge, uFrame, uId, uVar, uDrift;
uniform vec4 uSeed;

float h11(float p){ p=fract(p*.1031); p*=p+33.33; p*=p+p; return fract(p); }
float h21(vec2 p){ vec3 p3=fract(vec3(p.xyx)*.1031); p3+=dot(p3,p3.yzx+33.33); return fract((p3.x+p3.y)*p3.z); }
float noise(vec2 p){ vec2 i=floor(p), f=fract(p); f=f*f*(3.-2.*f);
  return mix(mix(h21(i),h21(i+vec2(1,0)),f.x), mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x), f.y); }
float fbm(vec2 p){ float v=0., a=.5; for(int i=0;i<4;i++){ v+=a*noise(p); p=p*2.03+vec2(1.7,9.2); a*=.5; } return v; }
float dots(vec2 p, float sc, float rad, float seed){
  vec2 g=p*sc; vec2 i=floor(g), f=fract(g);
  vec2 o=vec2(h21(i+seed), h21(i+seed+17.))*.5+.25;
  float r=rad*(.5+h21(i+seed+5.));
  return smoothstep(r, r*.35, length(f-o))*step(.25,h21(i+seed+9.));
}
vec3 leak(float x){ return vec3(.15,1.,.45)*exp(-pow((x-.12)/.11,2.))+vec3(1.,.8,.1)*exp(-pow((x-.32)/.12,2.))
  +vec3(1.,.35,.04)*exp(-pow((x-.55)/.15,2.))+vec3(.75,.04,.04)*exp(-pow((x-.85)/.22,2.)); }
vec3 spectral(float t){ return clamp(.5+.6*cos(6.2831*(t+vec3(0.,.33,.67))),0.,1.); }
// 0 burn(orange) 1 cool(blue) 2 teal/green 3 magenta/red 4 gold
vec3 pal(float x, float k){
  x=max(x,0.);
  if(k<.5) return vec3(1.-exp(-x*2.2), 1.-exp(-max(x-.35,0.)*1.9), 1.-exp(-max(x-.95,0.)*1.4));
  if(k<1.5) return vec3(1.-exp(-max(x-.85,0.)*1.4), 1.-exp(-max(x-.25,0.)*1.7), 1.-exp(-x*2.2));
  if(k<2.5) return vec3(1.-exp(-max(x-.8,0.)*1.4), 1.-exp(-x*2.), 1.-exp(-max(x-.3,0.)*1.6));
  if(k<3.5) return vec3(1.-exp(-x*2.), 1.-exp(-max(x-.9,0.)*1.5), 1.-exp(-max(x-.4,0.)*1.4));
  return vec3(1.-exp(-x*2.), 1.-exp(-x*1.6), 1.-exp(-max(x-.7,0.)*1.5));
}

// ---- 0 flame wedge + slab
vec3 sFlame(vec2 p,float t,vec4 s){
  float cx=-.25+(s.x-.5)*.5, cy=(s.y-.5)*.15;
  float xr=p.x-cx;
  float spread=.06+max(0.,-xr)*.5;
  float cone=exp(-pow((p.y-cy-.12*xr*xr)/spread,2.)*1.5)*smoothstep(.15,-.1,xr)*smoothstep(-1.7,-.7,xr);
  float mott=.7+.6*fbm(p*vec2(6.,10.)+vec2(t*.15,0.));
  float I=cone*mott*.95;
  float sx=cx+.38+.06*sin(t*.4);
  float slab=smoothstep(sx-.01,sx+.05,p.x)*smoothstep(.4,.3,abs(p.y-cy*.5))*smoothstep(sx+1.,sx+.55,p.x);
  float sm=.65+.7*fbm(p*vec2(3.,14.)-t*.1);
  float blot=smoothstep(.55,.75,fbm(p*vec2(9.,9.)+5.+t*.05));
  I+=slab*sm*(1.-.45*blot)*.7;
  vec3 col=pal(I,0.);
  float edgeL=exp(-pow((p.x-sx)/.012,2.))*smoothstep(.42,.2,abs(p.y));
  col+=vec3(.7,.88,1.)*edgeL*1.1;
  col+=vec3(.05,.35,1.)*exp(-pow((p.x-sx+.035)/.02,2.))*.6*smoothstep(.45,.0,abs(p.y));
  col+=vec3(.15,.75,.25)*cone*smoothstep(0.,-.3,p.y-cy)*.6*mott;
  col+=vec3(.6,.05,.0)*slab*blot*.35;
  return col;
}

// ---- 1 caustic ripple columns
vec3 sRipple(vec2 p,float t,vec4 s){
  vec3 col=vec3(0.);
  for(int i=0;i<5;i++){
    float fi=float(i);
    float c=(h11(fi*5.3+s.x*13.)-.5)*2.3;
    float w=.05+.1*h11(fi*7.1+s.y*3.);
    float lean=(h11(fi+s.z)-.5)*.3;
    float rag=(fbm(vec2(p.y*5.,fi*10.+t*.2))-.5)*.1;
    float dx=p.x-c-lean*p.y+rag;
    float inside=smoothstep(w,w-.02,abs(dx));
    float bottom=-.6+h11(fi*3.+s.z)*.7;
    float solid=smoothstep(bottom-.1,bottom+.3,p.y+(fbm(p*6.+fi)-.5)*.35);
    float wav=p.y*110.+2.6*fbm(vec2(p.x*14.,p.y*10.)+fi+t*.6);
    float lines=smoothstep(.55,.95,sin(wav)*.5+.5)*(.6+.6*noise(vec2(p.x*40.,p.y*110.)+fi));
    float brk=smoothstep(.35,.6,noise(vec2(p.x*25.,p.y*120.)+fi*7.+t));
    float I=inside*lines*mix(brk*.9,.6+.4*brk,solid);
    I*=(.6+.5*h11(fi*2.+s.w*9.))*(1.05-.3*p.y);
    float k=h11(fi*11.+s.w*3.)<.22?0.:1.;
    col+=pal(I*2.,k);
    col+=vec3(.9,.15,.5)*I*smoothstep(.55,.8,noise(p*vec2(2.,9.)+fi+t*.2))*.6;
  }
  return col+vec3(.0,.015,.05)*(1.-abs(p.y));
}

// ---- 2 droplet-speckled panels
vec3 sPanels(vec2 p,float t,vec4 s){
  float n=4.+floor(s.x*3.);
  float W=2.4/n;
  float xx=p.x+1.2+(s.y-.5)*.3+t*.01;
  float id=floor(xx/W);
  float lx=fract(xx/W)-.5;
  float bulge=.43-.12*p.y*p.y;
  float inside=smoothstep(bulge,bulge-.04,abs(lx))*smoothstep(.62,.45,abs(p.y+.05*sin(id*3.)));
  float edgeb=smoothstep(.05,0.,abs(abs(lx)-bulge+.02))*inside;
  float d=dots(p+vec2(0.,t*.004),55.,.36,id*7.+s.z*50.);
  float d2=dots(p*1.6+vec2(id,0.),55.,.28,id*3.+1.);
  float lit=smoothstep(-.6,.5,p.y+.3*(h21(vec2(id,s.w))-.5))*(.5+.6*h21(vec2(id,4.+s.w)));
  float I=inside*(d*.9+d2*.4+.08)*lit+edgeb*.4*lit;
  vec3 top=s.w>.5?vec3(.35,.9,1.):vec3(.3,1.,.7);
  vec3 bot=vec3(.9,.05,.1);
  float g=smoothstep(.2,-.35,p.y+.15*sin(lx*3.+id))*step(.35,s.z);
  vec3 tint=mix(top,bot,g);
  return tint*I*1.6+vec3(1.)*pow(I,3.)*.5+bot*.12*g*inside;
}

// ---- 3 spectral slatted columns
vec3 sSlat(vec2 p,float t,vec4 s){
  vec3 col=vec3(0.);
  float slat=smoothstep(.10,.2,fract(p.y*(14.+s.y*10.)+t*.03));
  for(int i=0;i<4;i++){
    float fi=float(i);
    float c=(h11(fi*4.1+s.x*9.)-.5)*2.1;
    float w=.07+.08*h11(fi*2.3+s.z);
    float bend=.5*smoothstep(.0,-.5,p.y)*(h11(fi+s.y)-.5);
    float dx=(p.x-c-bend*p.y*p.y*3.)/w;
    float m=smoothstep(1.,.7,abs(dx));
    float g=clamp(dx*.5+.5,0.,1.);
    vec3 sp=leak((1.-g)*.95)*1.25+vec3(.7,.9,1.)*smoothstep(.3,1.,g)*.15;
    if(h11(fi*9.+s.w)<.35) sp=pal((1.4-abs(dx))*1.3,0.);
    float fade=smoothstep(-.75,-.1,p.y+h11(fi*5.)*.5)*(.5+.6*h11(fi+3.+s.w));
    col+=sp*m*fade*(.8+.4*fbm(p*vec2(5.,30.)+fi));
  }
  return col*slat;
}

// ---- 4 glowing slat stacks (VU blocks)
vec3 sStacks(vec2 p,float t,vec4 s){
  vec2 q=p; bool mir=s.z>.4; if(mir) q.y=abs(q.y);
  float rowY=mir? .33+.08*s.x : (s.x-.5)*.2;
  float bw=.14+.08*s.y;
  float xx=q.x+t*.02*(s.y-.5)+3.;
  float id=floor(xx/bw);
  float lx=fract(xx/bw)-.5;
  float hgt=.07+.1*h11(id*1.3+s.x*20.);
  float pres=step(.25,h11(id*7.7+s.x*3.));
  float ly=(q.y-rowY)/hgt;
  float box=smoothstep(.44,.3,abs(lx))*smoothstep(1.,.8,abs(ly));
  float slats=smoothstep(.5,.15,abs(fract(ly*3.5+.5)-.5));
  float I=box*slats*pres*(.6+.6*h11(id+2.+s.w))*(.85+.3*noise(vec2(lx*20.,ly*5.)+id));
  vec3 c=pal(I*2.3,s.w>.5?0.:1.);
  c+=vec3(.2,.5,1.)*smoothstep(.1,.0,abs(lx+.37))*slats*pres*.5*smoothstep(1.2,.8,abs(ly));
  c+=vec3(1.,.1,.1)*smoothstep(.1,.0,abs(lx-.37))*slats*pres*.4*smoothstep(1.2,.8,abs(ly));
  return c;
}

// ---- 5 glowing ladder
vec3 sLadder(vec2 p,float t,vec4 s){
  float cx=(s.x-.5)*.9;
  float w=.05+.03*s.y;
  float gapC=(s.z-.5)*.3, gapH=.08+.08*s.y;
  float dx=abs(p.x-cx-.008*sin(p.y*20.+t))/w;
  float rung=smoothstep(.45,.1,abs(fract(p.y*(11.+4.*s.z)+t*.05)-.5));
  float colm=smoothstep(1.,.75,dx)*(1.-smoothstep(gapH,gapH-.03,abs(p.y-gapC)));
  float I=colm*rung*(1.1-dx*.6)*(.8+.4*fbm(p*vec2(10.,40.)));
  vec3 c=pal(I*2.,s.w>.3?0.:1.);
  c+=vec3(1.,.4,.1)*exp(-dx*1.5)*.07*colm;
  float tick=step(.6,h11(floor(p.y*40.)))*smoothstep(.006,.0,abs(p.x-cx-w*1.7))*step(abs(p.y),.45);
  return c+vec3(1.,.2,.1)*tick*.6;
}

// ---- 6 layered data band
vec3 sBand(vec2 p,float t,vec4 s){
  vec3 col=vec3(0.);
  float jump=floor(t*8.);
  for(int r=0;r<3;r++){
    float fr=float(r);
    float cy=(fr-1.)*(.22+.1*s.x)*step(.3,s.z)+(s.y-.5)*.08;
    float hh=fr==1.?.06+.05*s.y:.02+.02*s.x;
    float y=abs(p.y-cy);
    float core=smoothstep(hh,hh*.4,y);
    float freq=fr==1.?80.:150.;
    float idx=floor(p.x*freq+t*(fr-1.)*3.+step(.75,h11(jump+fr+s.z))*h11(jump*3.+fr)*50.);
    float bars=smoothstep(.3,.85,h11(idx*1.7+fr*31.+s.w*100.));
    float hs=fbm(vec2(p.x*2.,fr*5.+t*.5));
    float I=core*bars*(1.-.4*y/hh)*(.6+.8*hs);
    I*=smoothstep(1.3,.3,abs(p.x+(s.x-.5)*.5));
    col+=mix(pal(I*2.4,0.),pal(I*2.4,1.),smoothstep(.45,.6,noise(vec2(p.x*3.+fr*9.,t*.3))));
  }
  return col;
}

// ---- 7 frosted blue field with glitch sliver
vec3 sFrost(vec2 p,float t,vec4 s){
  float band=smoothstep(.25,.0,abs(p.x-(s.x-.5)*1.5));
  float n=fbm(p*vec2(3.,1.5)+t*.05);
  vec3 bg=vec3(.02,.12,.42)*(.55+.6*n)*(1.-.75*band)*smoothstep(-1.4,0.,p.x*(s.y>.5?1.:-1.)+.6);
  float spk=dots(p,220.,.3,s.z*40.)*.15;
  vec2 g=p-vec2((s.z-.5)*.8,-.22+(s.y-.5)*.06);   // sliver sits below the title
  float sl=smoothstep(.035,.0,abs(g.y+.01*sin(g.x*40.-t*13.2)))*smoothstep(.35,.2,abs(g.x));
  float cells=step(.35,h11(floor(g.x*90.)+s.w*9.))*(.6+.4*sin(g.y*400.));
  vec3 c=bg+vec3(.3,.6,1.)*spk;
  c+=vec3(.75,.9,1.)*sl*cells*1.3+vec3(.2,.4,1.)*sl*.4;
  c+=vec3(.6,.8,1.)*exp(-pow(g.y/.06,2.))*smoothstep(.5,.1,abs(g.x))*.15;
  return c;
}

// ---- 8 mirrored chevron glow
vec3 sChevron(vec2 p,float t,vec4 s){
  vec2 a=abs(p);
  float steps=5.+floor(s.z*6.);
  bool stepped=p.x*(s.w-.5)<0.;
  if(stepped) a.x=mix(a.x,floor(a.x*steps+.5)/steps,.6);
  float k=.35+.3*s.x;
  float target=k*a.x*(1.+.35*sin(a.x*2.5+t*.25+s.y*6.));
  float d=abs(a.y-target);
  float x=d*4.2+(stepped?0.:.3);
  vec3 c=leak(x)*smoothstep(0.,.3,a.x+.05)*(1.1-.35*a.x);
  c*=.75+.5*fbm(p*vec2(4.,12.)+t*.1);
  return c+vec3(1.,.9,.7)*exp(-d*45.)*.3;
}

// ---- 9 twisted blob row
vec3 sBlobs(vec2 p,float t,vec4 s){
  float acc=0.;
  float rowY=.2+.1*s.x;
  float sp=.38+.15*s.y;
  float cx=p.x+t*.03*(s.z-.5)+5.;
  float id=floor(cx/sp+.5);
  for(int k=0;k<2;k++){
    float fk=float(k);
    float yy=fk==0.?rowY:-.52;
    vec2 d=vec2(cx-id*sp,p.y-yy);
    d+=(vec2(fbm(p*3.+id+t*.15),fbm(p*3.-id+t*.15))-.5)*.12;
    float r=.09+.05*h11(id+s.w*10.+fk);
    float lobes=.5+.5*sin(d.y/r*4.+d.x/r*2.+id);
    float L=length(d*vec2(1.,.75));
    float blob=smoothstep(r,r*.1,L)*(.65+.35*lobes);
    float pres=step(.2,h11(id*3.3+s.x+fk*7.));
    acc+=blob*pres*(.55+.7*h11(id+1.+fk))*(1.+.3*fbm(d*30.));
  }
  vec3 tint=s.w>.5?vec3(1.,.92,.25):vec3(.55,1.,.35);
  return tint*acc*1.3+vec3(1.)*pow(acc,4.)*.5;
}

// ---- 10 volumetric gas clouds
vec3 sGas(vec2 p,float t,vec4 s){
  vec3 col=vec3(0.);
  for(int i=0;i<3;i++){
    float fi=float(i);
    vec2 c=vec2((h11(fi+s.x*9.)-.5)*1.8,(h11(fi*3.+s.y*7.)-.5)*.9);
    c+=vec2(sin(t*.2+fi),cos(t*.17+fi))*.02;
    vec2 d=p-c;
    float r=.16+.14*h11(fi*5.+s.z);
    float n=fbm(d*5.+fi*4.+t*.12);
    float L=length(d*vec2(.9,1.))+(n-.5)*.18;
    float body=smoothstep(r,r*.3,L);
    float core=smoothstep(r*.6,0.,L)*n;
    float spk=dots(p+fi,160.,.3,fi*11.)*smoothstep(r*1.6,r,L)*.5;
    vec3 tint=mix(vec3(.2,1.,.3),vec3(.3,.9,1.),h11(fi+s.w*5.)*.6);
    col+=tint*body*(.5+.8*n)+vec3(.9,1.,.8)*core*.6+tint*spk;
  }
  return col;
}

// ---- 11 comet streaks
vec3 sComets(vec2 p,float t,vec4 s){
  vec3 col=vec3(0.);
  for(int i=0;i<3;i++){
    float fi=float(i);
    float cy=(fi-1.)*(.24+.06*s.x)+(s.y-.5)*.05;
    float hx=-.95+(h11(fi+s.z*7.)-.5)*.3+t*.01;
    float len=1.2+.8*h11(fi*2.+s.x);
    float u=(p.x-hx)/len;
    float th=mix(.07,.008,clamp(u,0.,1.))*(1.+.4*h11(fi+s.w))+(fi==2.?.03:0.);
    float sag=.05*u*u*(h11(fi*4.)-.5);
    float dy=abs(p.y-cy-sag);
    float m=smoothstep(th,th*.2,dy)*smoothstep(-.06,.02,u)*smoothstep(1.,.6,u);
    float tex=.7+.5*fbm(vec2(p.x*8.,p.y*30.)+fi+t*.2);
    vec3 c=mix(vec3(.45,.85,1.),vec3(.95,.2,.65),smoothstep(.15,.7,u));
    c=mix(c,vec3(.9,.1,.15),smoothstep(.6,1.,u));
    col+=c*m*tex*1.2+vec3(1.)*pow(m,4.)*smoothstep(.3,0.,u)*.4;
    col+=vec3(.2,.3,1.)*exp(-dy*12.)*smoothstep(.4,0.,u)*smoothstep(-.1,0.,u)*.12;
  }
  return col;
}

// ---- 12 speckled bottle row
vec3 sBottles(vec2 p,float t,vec4 s){
  float n=10.+floor(s.x*6.);
  float W=2.4/n;
  float xx=p.x+1.2+t*.008;
  float id=floor(xx/W);
  float lx=fract(xx/W)-.5;
  float w=mix(.42,.16,smoothstep(-.1,.3,p.y+(h11(id+s.y)-.5)*.2))*(1.+.4*(fbm(vec2(id,p.y*4.))-.5));
  float body=smoothstep(w,w-.08,abs(lx))*smoothstep(.48,.3,p.y)*smoothstep(-.42,-.32,p.y);
  float d=dots(p,75.,.42,id+s.z*30.);
  vec3 c=spectral(h11(id*3.+s.w)*.35+.25+p.y*.25);
  float I=body*(d*1.1+.08)*(.5+.6*h11(id*5.));
  vec3 col=c*I*1.3;
  col+=vec3(.6,.8,.2)*dots(p,200.,.35,3.)*smoothstep(.04,0.,abs(p.y+.42))*.8;
  return col;
}

vec3 scene(float id,vec2 p,float t,vec4 s){
  if(id<.5) return sFlame(p,t,s);
  if(id<1.5) return sRipple(p,t,s);
  if(id<2.5) return sPanels(p,t,s);
  if(id<3.5) return sSlat(p,t,s);
  if(id<4.5) return sStacks(p,t,s);
  if(id<5.5) return sLadder(p,t,s);
  if(id<6.5) return sBand(p,t,s);
  if(id<7.5) return sFrost(p,t,s);
  if(id<8.5) return sChevron(p,t,s);
  if(id<9.5) return sBlobs(p,t,s);
  if(id<10.5) return sGas(p,t,s);
  if(id<11.5) return sComets(p,t,s);
  return sBottles(p,t,s);
}

void main(){
  vec2 p=(gl_FragCoord.xy-.5*uRes)/uRes.y;
  p*=1.-.025*uAge;                 // slow camera creep
  p.x+=uDrift*uAge;
  vec4 s=uSeed;
  if(uVar>.5){ s.xy=fract(s.xy+vec2(.37,.61)); s.z=fract(s.z+.23); }   // B composition for strobing shots
  vec3 col=scene(uId,p,uT,s);
  col*=.92+.16*noise(p*vec2(60.,40.)+uFrame*13.1);                      // per-frame boil
  gl_FragColor=vec4(col,1.);
}