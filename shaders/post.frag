#version 120
#ifdef GL_ES
precision highp float;
#endif
uniform sampler2D uTex, uTitle; uniform vec4 uBox; uniform float uFrame, uCutK, uCutFx, uExpo, uTitleOn, uTitleInv;
uniform vec3 uTitleCol, uTitleHalo; uniform float uWig;
uniform sampler2D uCodes; uniform float uCodesOn; uniform vec2 uCodeOff;
float h(vec2 p){ vec3 p3=fract(vec3(p.xyx)*.1031); p3+=dot(p3,p3.yzx+33.33); return fract((p3.x+p3.y)*p3.z); }
void main(){
  vec2 fc=gl_FragCoord.xy;
  vec2 uv=(fc-uBox.xy)/uBox.zw;
  if(uv.x<0.||uv.x>1.||uv.y<0.||uv.y>1.){ gl_FragColor=vec4(0.,0.,0.,1.); return; }
  float fr=uFrame;
  uv+=vec2(h(vec2(fr,1.))-.5,h(vec2(fr,2.))-.5)*vec2(.0012,.002)+vec2(sin(fr*.05)*.001,0.);   // gate weave
  vec2 c=uv-.5;
  vec2 dir=normalize(c+1e-4)*(.002+.012*dot(c,c))+vec2(.0015,0.);
  vec3 col=vec3(texture2D(uTex,uv+dir).r,texture2D(uTex,uv).g,texture2D(uTex,uv-dir).b);
  vec3 bl=vec3(0.), hal=vec3(0.);
  vec2 asp=vec2(uBox.w/uBox.z,1.);
  for(int i=0;i<12;i++){
    float a=float(i)*.5236+.2; vec2 o=vec2(cos(a),sin(a))*asp;
    vec3 s1=texture2D(uTex,uv+o*.008).rgb, s2=texture2D(uTex,uv+o*.024).rgb;
    bl+=s1+s2; hal+=max(s1-.5,0.)+max(s2-.5,0.);
  }
  col+=bl/24.*.45+hal/24.*vec3(1.,.3,.12)*1.5;            // bloom + red halation
  if(uCutFx>.5&&uCutFx<1.5){                               // blue flash cut
    if(uCutK<.5){
      float band=smoothstep(.12,0.,abs(uv.x-.25))+smoothstep(.08,0.,abs(uv.x-.62))*.7;
      col=vec3(.02,.17,.5)*(1.-.7*band)*(.85+.3*h(floor(uv*80.)));
    } else if(uCutK<2.5) col=col*vec3(1.5,.8,1.1)+vec3(.05,0.,.12);
  } else if(uCutFx>1.5) col*=min(1.,.2+uCutK*.2);         // exposure ramp-in cut
  col*=uExpo;
  col*=.95+.1*h(vec2(fr,7.));                              // density flicker
  vec2 vc=c*vec2(1.,1.4); col*=1.-dot(vc,vc)*.9;
  col=1.-exp(-col*1.5);
  if(uTitleOn>.5){
    // same travelling sine ripple as the blue look's glitch sliver, plus a little per-scanline shimmer
    vec2 tv=uv;
    tv.y+=uWig*.0095*sin(uv.x*95.6-fr*.55)*(.75+.25*sin(fr*.07));
    tv.x+=uWig*(h(vec2(floor(uv.y*130.),fr))-.5)*.0016;
    vec3 m=vec3(texture2D(uTitle,tv+vec2(.0012,0.)).r, texture2D(uTitle,tv).r, texture2D(uTitle,tv-vec2(.0012,0.)).r);
    if(uTitleInv>.5) col=mix(col,1.-col,m);
    else {
      float hl=0.; vec2 asp2=vec2(uBox.w/uBox.z,1.);
      for(int i=0;i<12;i++){ float a=float(i)*.5236+.26; vec2 o=vec2(cos(a),sin(a))*asp2;
        hl+=texture2D(uTitle,tv+o*.006).r+texture2D(uTitle,tv+o*.016).r; }
      hl/=24.;
      col+=uTitleHalo*hl*.55;                                   // soft blue halo
      col=mix(col,uTitleCol*(.94+.06*h(vec2(fr,11.))),m);      // luminous letters
    }
  }
  if(uCodesOn>.5){                                          // film-edge numbers (screen blend)
    vec3 cc=texture2D(uCodes,uv+uCodeOff).rgb*(.88+.14*h(vec2(fr,13.)));
    col=1.-(1.-col)*(1.-cc);
  }
  vec2 gp=floor(fc/1.5);
  vec3 g=vec3(h(gp+fr*1.7),h(gp+fr*2.3+5.),h(gp+fr*3.1+9.))-.5;
  float lum=dot(col,vec3(.3,.5,.2));
  col+=(g*.6+g.x*.4)*(.045+.12*lum*(1.-lum));             // film grain
  vec2 dc=floor(uv*vec2(240.,100.));
  float dust=step(.99985,h(dc+fr*3.3));
  col=mix(col,vec3(h(dc+1.)>.5?.85:0.),dust*.7);           // dust specks
  col+=vec3(0.,.004,.012);
  gl_FragColor=vec4(clamp(col,0.,1.),1.);
}