  // Elektrownia Powisle. Included inside Kit::OsmTile. The boiler house of 1924-26 is a basilica of riveted steel filled with brick: aisles, a higher nave with
  // a glazed roof, four steel chimneys (two of 33 m, two of 30 m, 2.2 m across), the coal crane that became a lift and the blue box over the front.
  // The machine hall of 1905-38 stands across its end: plain brick with round-arched windows below, pairs of small arches above and a gabled roof.
  static void both(MB &m,vec3 a,vec3 b,vec3 c,vec3 d) {m.quad(a,b,c,d);m.quad(b,a,d,c);}
  // Brick that turns the top of a rectangular opening into a round arch, with a ring of headers and a key stone of sandstone.
  void archHead(MB &m,float u0,float u1,float spring,float v1,Finish brick,Finish ring,bool key) {
    const float x=(u0+u1)*.5f,r=(u1-u0)*.5f;const int N=far?5:12;
    auto P=[&](float t,float q,float z) {return vec3{x-cosf(t)*q,spring+sinf(t)*q,z};};
    for(int i=0;i<N;i++) {
      const float a=PI*i/N,b=PI*(i+1)/N;const vec3 p=P(a,r,.02f),q=P(b,r,.02f);
      m.st=brick;m.quad(p,q,{q.x,v1+.02f,.02f},{p.x,v1+.02f,.02f});
      if(far) continue;
      m.quad({p.x,p.y,-.32f},{q.x,q.y,-.32f},{q.x,v1+.02f,-.32f},{p.x,v1+.02f,-.32f});m.quad({q.x,q.y,-.32f},{p.x,p.y,-.32f},{p.x,v1+.02f,-.32f},{q.x,v1+.02f,-.32f});
      m.quad({p.x,p.y,-.32f},{q.x,q.y,-.32f},{q.x,q.y,.02f},{p.x,p.y,.02f});
      m.st=ring;const float R=r+.24f,z=.07f;m.quad(P(a,r,z),P(b,r,z),P(b,R,z),P(a,R,z));m.quad(P(a,R,z),P(b,R,z),P(b,R,.0f),P(a,R,.0f));m.quad(P(b,r,z),P(a,r,z),P(a,r,0),P(b,r,0));
    }
    if(!far && key) {m.st=S(0xb3a688,M_STONE,.85f);m.bbox({x-.13f,spring+r-.05f,0},{x+.13f,spring+r+.36f,.13f},16);}
  }
  // A gabled roof. o: middle of the eaves plane, a along the ridge (half length L), w across (half width W). Sheet below and above, glass between them.
  void gabled(vec3 o,vec3 a,float L,vec3 w,float W,float rise,float g0,float g1,bool trusses) {
    MB m=k.mb(),g2(&k.glass);
    const Finish sheet=S(0x54595a,M_CORRUGATE,.6f,0,.2f),under=S(0x8b9190,M_PLAIN,.8f),steel=S(0x2b3133,M_METAL,.5f);
    auto at=[&](float x,float e,float t) {return o+a*x+w*(e*lerp(W,0,t))+vec3{0,rise*t,0};};
    for(float e:{-1.f,1.f}) {
      auto band_=[&](float t0,float t1) {m.st=sheet;turned(m,at(-L,e,t0),at(L,e,t0),at(L,e,t1),at(-L,e,t1),{0,1,0});const vec3 d{0,-.09f,0};m.st=under;turned(m,at(-L,e,t0)+d,at(L,e,t0)+d,at(L,e,t1)+d,at(-L,e,t1)+d,{0,-1,0});};
      band_(0,g0);band_(g1,1);
      if(far) {m.st=S(0x4d6670,M_WINDOW,.2f);turned(m,at(-L,e,g0),at(L,e,g0),at(L,e,g1),at(-L,e,g1),{0,1,0});}
      else {g2.st=S(0xa9c0c4,M_PANE,.05f);both(g2,at(-L,e,g0),at(L,e,g0),at(L,e,g1),at(-L,e,g1));}
      m.st=steel;const int n=std::max(2,int(2*L/(far?6.f:1.55f)));
      for(int i=0;i<=n;i++) {const float x=lerp(-L,L,float(i)/n);m.cyl(at(x,e,g0),at(x,e,g1),.045f,.045f,4,false);}      // glazing bars
      for(float t:{g0,(g0+g1)*.5f,g1}) m.cyl(at(-L,e,t)+vec3{0,.03f,0},at(L,e,t)+vec3{0,.03f,0},.05f,.05f,4,false);
      const vec3 q0=at(-L,e,0),q1=at(L,e,0);m.st=sheet;turned(m,q0,q1,q1+vec3{0,-.32f,0},q0+vec3{0,-.32f,0},w*e);m.cyl(q0+w*(e*.08f),q1+w*(e*.08f),.11f,.11f,6,true);   // fascia and gutter
      if(!far) {
        const vec3 mid=o+w*(e*W*.5f),up=w*-e;
        k.solid(SOL_WEDGE,mid,{W*.5f,0,L},atan2f(up.z,up.x),o.y-.3f,o.y,o.y+rise,SF_METAL);
      }
    }
    m.st=steel;m.cyl(at(-L,1,1)+vec3{0,.05f,0},at(L,1,1)+vec3{0,.05f,0},.10f,.10f,6,true);
    if(far || !trusses) return;
    const int n=std::max(1,int(roundf(2*L/6.2f)));
    for(int i=0;i<=n;i++) {                                            // riveted trusses under it
      const float x=lerp(-L+.3f,L-.3f,float(i)/n);const vec3 low{0,-.35f,0};
      auto top=[&](float s) {return o+a*x+w*(s*W)+vec3{0,rise*(1-fabsf(s))-.14f,0};};
      auto bot=[&](float s) {return o+a*x+w*(s*W)+low;};
      beam(bot(-1),bot(1),.10f,steel);
      m.st=steel;for(float e:{-1.f,1.f}) m.cyl(top(e),top(0),.10f,.10f,6,false);const int c=8;
      for(int j=0;j<c;j++) {const float s0=-1+2.f*j/c,s1=-1+2.f*(j+1)/c;if(j) m.cyl(bot(s0),top(s0),.045f,.045f,5,false);if(j<c/2) m.cyl(top(s0),bot(s1),.04f,.04f,5,false);else m.cyl(bot(s0),top(s1),.04f,.04f,5,false);}
      if(i<n) {const float z=lerp(-L+.3f,L-.3f,(i+1.f)/n);for(float s:{-.75f,-.5f,-.25f,.25f,.5f,.75f}) m.cyl(top(s)+vec3{0,.04f,0},top(s)+a*(z-x)+vec3{0,.04f,0},.05f,.05f,5,false);}
    }
  }
  // The triangle of a gable. Facade frame with x from 0 to 2W, y from 0.
  void gableWall(MB &m,float W,float rise,Finish out,Finish in) {
    auto t=[&](vec3 a,vec3 b,vec3 c,vec3 n) {const uint32_t v=m.vert(a,n,{a.x,a.y});m.vert(b,n,{b.x,b.y});m.vert(c,n,{c.x,c.y});m.tri(v,v+1,v+2);};
    m.st=out;t({0,0,0},{2*W,0,0},{W,rise,0},{0,0,1});if(!far) {m.st=in;t({2*W,0,-.3f},{0,0,-.3f},{W,rise,-.3f},{0,0,-1});}
  }
  void rivetedPost(MB &m,float x,float y0,float y1,Finish steel,float w=.17f) {
    m.st=steel;m.bbox({x-w,y0,.12f},{x+w,y1,.155f},16);m.bbox({x-.04f,y0,0},{x+.04f,y1,.12f},16);m.bbox({x-w,y0,0},{x+w,y1,.03f},16);
    if(!far) for(float y=y0+.3f;y<y1;y+=.62f) for(float e:{-w*.62f,w*.62f}) m.bbox({x+e-.026f,y,.155f},{x+e+.026f,y+.052f,.172f},16|1|2|4);
  }
  void rivetedBeam(MB &m,float x0,float x1,float y,Finish steel,float h=.17f) {
    m.st=steel;m.bbox({x0,y-h,.11f},{x1,y+h,.15f},16);m.bbox({x0,y-h,0},{x1,y-h+.04f,.19f},16);m.bbox({x0,y+h-.04f,0},{x1,y+h,.19f},16);
    if(!far) for(float x=x0+.3f;x<x1;x+=.62f) for(float e:{-h*.6f,h*.6f}) m.bbox({x,y+e-.026f,.15f},{x+.052f,y+e+.026f,.167f},16|1|2|4);
  }
  void chimney(vec3 a,float top,bool crown) {                          // hollow steel, as rebuilt in 2020
    MB m=k.mb();const float R=1.1f;const int n=far?12:28;
    const Finish black=S(0xb9bcb9,M_PLAIN,.6f),dark=S(0x9a9d9b,M_PLAIN,.6f);
    const float cone=crown?top-2.6f:top;
    m.st=black;m.cyl(a,{a.x,cone,a.z},R,R,n,false);
    if(crown) {m.cyl({a.x,cone,a.z},{a.x,top-.35f,a.z},R,1.75f,n,false);m.cyl({a.x,top-.35f,a.z},{a.x,top,a.z},1.75f,1.75f,n,false);m.st=dark;m.cyl({a.x,top-.12f,a.z},{a.x,top-.10f,a.z},1.68f,1.68f,n,true);}
    else {m.cyl({a.x,top-.5f,a.z},{a.x,top,a.z},R+.12f,R+.12f,n,false);m.st=dark;m.cyl({a.x,top-.12f,a.z},{a.x,top-.10f,a.z},R+.05f,R+.05f,n,true);}
    if(far) return;
    m.st=dark;for(float y=a.y+.1f;y<cone-1;y+=3.9f) {m.cyl({a.x,y,a.z},{a.x,y+.16f,a.z},R+.07f,R+.07f,n,true);for(int i=0;i<18;i++) {const float t=TAU*i/18;m.ball({a.x+cosf(t)*(R+.07f),y+.08f,a.z+sinf(t)*(R+.07f)},{.035f,.035f,.035f},5,3);}}
    m.cyl(a,a+vec3{0,.5f,0},R+.5f,R+.05f,n,false);
    for(float e:{-.22f,.22f}) m.cyl({a.x+e,a.y,a.z+R+.22f},{a.x+e,cone-.4f,a.z+R+.22f},.022f,.022f,5,false);
    for(float y=a.y+.3f;y<cone-.5f;y+=.32f) m.cyl({a.x-.22f,y,a.z+R+.22f},{a.x+.22f,y,a.z+R+.22f},.013f,.013f,4,false);
    m.st=S(0xff3020,M_GLOW,.5f,.8f);m.ball({a.x+R,cone-.8f,a.z},{.09f,.12f,.09f},8,6);
    k.solid(SOL_CYL,a,{R,0,R},0,a.y-.3f,top,top,SF_METAL);
  }
  void neon(vec3 c,vec3 n,float w,float h,vec4 art,bool twoSided=false) {   // letters of light on a dark board; c: its middle
    for(int s=0;s<(twoSided?2:1);s++) {
      const vec3 o=s?n*-1.f:n,r{o.z,0,-o.x};MB m=k.facade(c-r*(w*.5f)-vec3{0,h*.5f,0}+o*.05f,r,o);
      m.st=S(0x15191b,M_METAL,.5f);m.bbox({-.06f,-.06f,-.05f},{w+.06f,h+.06f,.0f});decal(m,{0,0,.012f},{w,0,0},{0,h,0},art,.62f);
    }
  }
  void hangingPlant(vec3 a,float from,int seed) {
    MB m=k.mb();m.st=S(0x1b1f20,M_METAL,.5f);m.cyl(a,{a.x,from,a.z},.01f,.01f,4,false);m.st=S(0x3a3d3c,M_METAL,.5f);m.cyl(a-vec3{0,.25f,0},a,.16f,.22f,10,true);
    Rng r(seed+77);Kit::foliage(m,a-vec3{0,.22f,0},{.42f,.42f,.42f},30,r,.13f);
  }
  void longTable(vec3 o,vec3 u,float half) {                           // for everybody, with benches of old wood on steel legs
    const float yaw=atan2f(u.z,u.x);const vec3 v{-u.z,0,u.x};const Finish wood=S(0x7a5434,M_WOOD,.55f),steel=S(0x24292b,M_METAL,.5f);
    block(o+vec3{0,.72f,0},{half,.03f,.42f},yaw,wood,false);k.solid(SOL_BOX,o,{half,0,.42f},yaw,o.y,o.y+.78f,o.y+.78f,SF_WOOD,true);
    for(float e:{-1.f,1.f}) {
      block(o+u*(e*(half-.25f)),{.03f,.36f,.36f},yaw,steel,false);block(o+v*(e*.78f)+vec3{0,.42f,0},{half,.025f,.16f},yaw,wood,false);
      for(float q:{-1.f,1.f}) block(o+v*(e*.78f)+u*(q*(half-.3f)),{.03f,.21f,.13f},yaw,steel,false);
      k.solid(SOL_BOX,o+v*(e*.78f),{half,0,.16f},yaw,o.y,o.y+.46f,o.y+.46f,SF_WOOD,true);
    }
  }
  void powerStation(const House &b) {
    const Plan &p=*b.plan;
    const float y=p.y,E=b.y+b.h,H=E-y,T=E+5.05f,ridge=4.4f;             // E: the flat roofs and the terraces, T: the eaves of the nave
    const Finish brick=S(0x8f4a33,M_BRICK,.92f),hallBrick=S(0x8a4a36,M_BRICK,.92f),in=S(0x7a4a3a,M_BRICK,.92f),steel=S(0x2a3032,M_METAL,.5f,0,.40f),stone=S(0x9e937d,M_STONE,.85f),plinth=S(0x57504a,M_STONE,.9f),pale=S(0x9a553c,M_BRICK,.92f);
    vec3 c,u,v;float hu,hv;frameOf(p.atria[0],c,u,v,hu,hv);              // the nave: u towards ulica Dobra, v along it
    if(u.x>0) u=u*-1.f;
    if(v.z<0) v=v*-1.f;
    const float NV=hv+1.2f;float uF=-1e9f,uJ=-1e9f,j0=1e9f,j1=-1e9f;
    auto U=[&](vec3 q) {return dot(flat(q)-c,u);};auto V=[&](vec3 q) {return dot(flat(q)-c,v);};
    for(vec2 q:b.rings[0]) {const vec3 w=on(q,0);if(fabsf(V(w))>10) uF=std::max(uF,U(w));uJ=std::max(uJ,U(w));}
    for(vec2 q:b.rings[0]) {const vec3 w=on(q,0);if(U(w)>uF+.8f) j0=std::min(j0,V(w)),j1=std::max(j1,V(w));}
    const float uE=-hu-1.2f,uC=-31.7f;
    auto W=[&](float a,float s,float h) {return c+u*a+v*s+vec3{0,h,0};};   // h is absolute
    int nth=0;
    // ---- outer walls up to the terraces ----
    for(auto &s:sidesOf(b)) {
      std::vector<Hole> doors;
      hull(s,p,E,doors,3.f);
      const vec3 mid=s.o+s.r*(s.L*.5f);const bool hall=U(mid)<-20.1f,crane=s.L<3.6f && U(mid)>uF-.3f;
      MB m=k.facade({s.o.x,y,s.o.z},s.r,s.n);nth++;
      m.st=plinth;flatWall(m,0,s.L,b.y-2-y,0);
      if(crane) {                                                     // the glazed foot of the lift tower
        std::vector<Hole> gl;if(s.L>.6f) for(float v0=.15f;v0<H-1;v0+=3.05f) gl.push_back({.12f,s.L-.12f,v0,std::min(H-.12f,v0+2.9f),false});
        for(auto &q:gl) strip(m,s.L,q.v0-.15f,q.v1+(q.v1>H-.2f?.12f:0.f),{q},steel,steel,steel,0x7fb4cc,true);
        for(float x:{.1f,s.L-.1f}) if(s.L>.6f) rivetedPost(m,x,0,H,steel,.10f);
        continue;
      }
      auto clash=[&](float a,float z) {for(auto &d:doors) if(z>d.u0-.25f && a<d.u1+.25f) return true;return false;};
      if(!hall) {
        const int bays=s.L<2.6f?0:std::max(1,int(roundf(s.L/4.4f)));const float pitch=bays?s.L/bays:0,w=pitch-1.45f;
        const float lev[]={0,4.9f,9.8f,13.9f,H},win[3][2]={{.25f,3.6f},{0,0},{9.95f,13.1f}};
        for(int f=0;f<4;f++) {
          std::vector<Hole> hs;if(!f) hs=doors;
          if(f==0 || f==2) for(int i=0;i<bays;i++) {const float x=(i+.5f)*pitch;if(!f && clash(x-w*.5f,x+w*.5f)) continue;hs.push_back({x-w*.5f,x+w*.5f,win[f][0],win[f][1],false});}
          strip(m,s.L,lev[f],lev[f+1],hs,S(brick.col*(.90f+.07f*((f*2+nth)%3)),M_BRICK,.92f),in,steel,0x5b7076,true);
        }
        for(int i=0;i<=bays && bays;i++) {const float x=std::min(s.L-.17f,std::max(.17f,i*pitch));if(!clash(x-.2f,x+.2f)) rivetedPost(m,x,0,H,steel);else rivetedPost(m,x,3.05f,H,steel);}
        if(s.L>1) {
          for(float h:{4.9f,9.8f,13.9f}) {rivetedBeam(m,0,s.L,h,steel);if(!far) k.hold(m,0,s.L,h-.17f,h+.17f,.19f);}
          k.ledge(m,-.08f,s.L+.08f,H-.24f,H+.07f,.26f,steel);
        }
        if(!far && bays) {
          for(int i=0;i<bays;i++) {                                    // thin posts at the windows, a lattice under the roof
            const float x=(i+.5f)*pitch;m.st=steel;
            for(float e:{x-w*.5f-.11f,x+w*.5f+.01f}) if(!clash(e,e+.1f)) m.bbox({e,0,0},{e+.10f,13.9f,.07f},16);
            {m.st=steel;for(int q=1;q<6;q++) {const float a=x-w*.5f+w*q/6;m.bbox({a-.018f,win[2][0],-.02f},{a+.018f,win[2][1],.03f},16);}for(int q=1;q<6;q++) {const float a=lerp(win[2][0],win[2][1],q/6.f);m.bbox({x-w*.5f,a-.018f,-.02f},{x+w*.5f,a+.018f,.03f},16);}}
            for(int f:{0,2}) for(float h:{win[f][0]-.10f,win[f][1]}) if(f || !clash(x-w*.5f,x+w*.5f)) m.bbox({x-w*.5f-.11f,h,0},{x+w*.5f+.11f,h+.10f,.07f},16);
            const int z=3;for(int q=0;q<z;q++) {const float a=i*pitch+pitch*q/z,e=a+pitch/z;m.cyl({a,14.07f,.07f},{(a+e)*.5f,H-.26f,.07f},.035f,.035f,4,false);m.cyl({(a+e)*.5f,H-.26f,.07f},{e,14.07f,.07f},.035f,.035f,4,false);}
          }
          Rng r(nth*31+5);                                            // brick mended at different times
          for(int i=0;i<bays*3;i++) {
            const int q=r.i(bays),f=r.i(3);const float free=(pitch-w)*.5f-.32f,a=(r.chance(.5f)?q*pitch+.18f:(q+1)*pitch-.18f-free),h0=lev[f]+.2f+r.f()*2.2f;
            if(clash(a,a+free) || free<.2f) continue;
            m.st=S((r.chance(.5f)?pale.col:brick.col*1.28f)*r.r(.85f,1.05f),M_BRICK,.92f);m.quad({a,h0,.012f},{a+free,h0,.012f},{a+free,h0+r.r(.6f,1.9f),.012f},{a,h0+r.r(.6f,1.9f),.012f});
          }
        }
      } else if(V(mid)<-35 && s.L>12) {                               // a curtain of glass between two piers of brick
        const float pr=2.3f;m.st=hallBrick;for(float a:{0.f,s.L-pr}) {m.bbox({a,0,-.4f},{a+pr,H,.12f},0);}
        if(far) {m.st=S(0x3f4c54,M_WINDOW,.15f);flatWall(m,pr,s.L-pr,0,H);}
        else {MB g2(&k.glass);g2.X=m.X;g2.st=S(0x6d8088,M_PANE,.04f);both(g2,{pr,.1f,0},{s.L-pr,.1f,0},{s.L-pr,H,0},{pr,H,0});}
        m.st=steel;const int c_=std::max(3,int(roundf((s.L-2*pr)/2.3f))),r_=6;for(int i=0;i<=c_;i++) {const float x=lerp(pr,s.L-pr,float(i)/c_);m.bbox({x-.03f,0,-.10f},{x+.03f,H,-.03f});}for(int i=0;i<=r_;i++) m.bbox({pr,H*i/r_-.03f,-.10f},{s.L-pr,H*i/r_+.03f,-.03f});
        for(auto &d:doors) {m.st=steel;m.bbox({d.u0-.12f,0,-.1f},{d.u0,3.f,.10f});m.bbox({d.u1,0,-.1f},{d.u1+.12f,3.f,.10f});m.bbox({d.u0-.12f,3.f,-.1f},{d.u1+.12f,3.15f,.10f});}
      } else {
        const int bays=s.L<2.6f?0:std::max(1,int(roundf(s.L/3.35f)));const float pitch=bays?s.L/bays:0,w=std::min(1.9f,pitch-1.1f),sp=5.15f,two=std::min(.78f,pitch*.25f);
        std::vector<Hole> low=doors,high;
        for(int i=0;i<bays;i++) {
          const float x=(i+.5f)*pitch;if(!clash(x-w*.5f,x+w*.5f)) low.push_back({x-w*.5f,x+w*.5f,.95f,sp+w*.5f,false});
          for(int e=-1;e<=1;e++) high.push_back({x+e*.78f-.29f,x+e*.78f+.29f,9.2f,10.75f,false});
        }
        const Finish frame=S(0x2f3d3a,M_METAL,.5f);
        strip(m,s.L,0,7.5f,low,hallBrick,in,frame,0x5f757a,true);strip(m,s.L,7.5f,13,high,hallBrick,in,frame,0x5f757a,true);
        m.st=hallBrick;flatWall(m,0,s.L,13,H);if(!far) {m.st=in;m.quad({s.L,13,-WALL},{0,13,-WALL},{0,H,-WALL},{s.L,H,-WALL});}
        for(auto &q:low) if(!q.door) archHead(m,q.u0,q.u1,sp,q.v1,hallBrick,pale,true);
        if(!far) for(auto &q:high) {m.st=stone;m.bbox({q.u0-.10f,q.v0-.16f,0},{q.u1+.10f,q.v0,.12f},16);m.bbox({q.u0-.12f,q.v1,0},{q.u1+.12f,q.v1+.2f,.10f},16);}
        for(int i=0;i<=bays && bays;i++) {                             // lesenes
          const float x=std::min(s.L-.28f,std::max(.28f,i*pitch));if(clash(x-.3f,x+.3f)) continue;
          m.st=hallBrick;m.bbox({x-.28f,0,0},{x+.28f,13.05f,.17f},16);if(!far) k.hold(m,x-.28f,x+.28f,0,13.05f,.17f);
        }
        if(!far) for(int i=0;i<bays;i++) {
          const float x=(i+.5f)*pitch;if(!clash(x-w*.5f,x+w*.5f)) k.ledge(m,x-w*.5f-.15f,x+w*.5f+.15f,.78f,.95f,.18f,stone);
          for(float a=i*pitch+.42f;a<(i+1)*pitch-.36f;a+=.44f) {        // the frieze of little arches
            m.st=hallBrick;m.bbox({a-.09f,12.55f,0},{a+.09f,13.1f,.12f},16);m.cyl({a+.22f,12.92f,0},{a+.22f,12.92f,.10f},.13f,.13f,8,true);
          }
        }
        if(s.L>1) {m.st=hallBrick;m.bbox({0,13.05f,0},{s.L,13.5f,.17f},16);k.ledge(m,0,s.L,7.4f,7.62f,.16f,stone);k.ledge(m,-.1f,s.L+.1f,14.55f,14.85f,.34f,stone);m.st=hallBrick;m.bbox({0,14.85f,0},{s.L,H,.1f},16);k.ledge(m,-.05f,s.L+.05f,H-.1f,H+.07f,.2f,stone);}
        if(!far) {m.st=hallBrick;for(float a=.3f;a<s.L;a+=.46f) m.bbox({a,14.2f,0},{a+.2f,14.55f,.22f},16);}
      }
    }
    // ---- roofs ----
    MB m=k.mb();
    m.st=S(0x4c4e4d,M_ROOF,.9f);for(auto &q:p.slab) face(m,q,E,true);
    gabled(W((uE+uF)*.5f,0,T),u,(uF-uE)*.5f+.35f,v,NV+.45f,ridge,.42f,.93f,true);
    auto upper=[&](float a0,float s0,float a1,float s1,vec3 n,float h0,float h1,int kind) {      // a wall that stands on the flat roof, seen from n. kind 0: glazed steel, 1: brick in steel
      vec3 r{n.z,0,-n.x},A=W(a0,s0,h0),B=W(a1,s1,h0);if(dot(B-A,r)<0) std::swap(A,B);
      const float L=len(B-A),h=h1-h0;MB f=k.facade(A,r,n);
      const int bays=std::max(1,int(roundf(L/(kind?3.2f:4.6f))));const float pitch=L/bays;std::vector<Hole> hs;
      if(h>.9f && kind<2) for(int i=0;i<bays;i++) hs.push_back({i*pitch+(kind?.55f:.2f),(i+1)*pitch-(kind?.55f:.2f),h>3?.85f:.28f,h-(h>3?.55f:.16f),false});
      strip(f,L,0,h,hs,kind?brick:S(0x3a4143,M_METAL,.5f),kind?in:S(0x5a6364,M_METAL,.6f),steel,0x64797f,true);
      for(int i=0;i<=bays;i++) rivetedPost(f,std::min(L-.14f,std::max(.14f,i*pitch)),0,h,steel,.13f);
      rivetedBeam(f,0,L,h-.14f,steel,.13f);
      if(kind==2 && !far) for(int i=0;i<bays;i++) {f.st=steel;f.cyl({i*pitch,.1f,.08f},{(i+1)*pitch,h-.3f,.08f},.045f,.045f,5,false);f.cyl({(i+1)*pitch,.1f,.08f},{i*pitch,h-.3f,.08f},.045f,.045f,5,false);}
      if(!far) {const vec3 q=(A+B)*.5f-n*.15f;k.solid(SOL_BOX,q,{L*.5f,0,.15f},atan2f(r.z,r.x),h0-.3f,h1,h1,SF_METAL);}
      return f;
    };
    const float VA=17.3f,rA=3.05f,uW=-20.5f;                            // the aisles: how far out, how much their roofs rise, where the machine hall begins
    for(float e:{-1.f,1.f}) {
      upper(uE,e*NV,uF,e*NV,v*e,E+rA,T,0);
      const vec3 a0=W(uE,e*NV,E),a1=W(uF,e*NV,E),h_{0,rA,0};m.st=in;turned(m,a0,a1,a1+h_,a0+h_,v*-e);m.st=brick;turned(m,a0,a1,a1+h_,a0+h_,v*e);
      if(!far) k.solid(SOL_BOX,(a0+a1)*.5f-v*(e*.15f),{len(a1-a0)*.5f,0,.15f},atan2f(u.z,u.x),E-.3f,E+rA,E+rA,SF_BRICK);
      const vec3 b0=W(uW,e*VA,E+.08f),b1=W(uF+.25f,e*VA,E+.08f),c0=W(uW,e*NV,E+rA),c1=W(uF+.25f,e*NV,E+rA);m.st=S(0x54595a,M_CORRUGATE,.6f,0,.2f);turned(m,b0,b1,c1,c0,{0,1,0});
      m.st=brick;for(float q:{uF+.02f,uW}) {const vec3 p0=W(q,e*VA,E),p1=W(q,e*NV,E),p2=W(q,e*NV,E+rA),n_=q>0?u:u*-1.f;const uint32_t i=m.vert(p0,n_,{p0.z,p0.y});m.vert(p1,n_,{p1.z,p1.y});m.vert(p2,n_,{p2.z,p2.y});if(dot(cross(p1-p0,p2-p0),n_)>0) m.tri(i,i+1,i+2);else m.tri(i,i+2,i+1);}
      m.st=steel;m.cyl(W(uF+.12f,e*VA,E+.1f),W(uF+.12f,e*NV,E+rA+.05f),.13f,.13f,6,true);
      if(!far) {const vec3 md=W((uW+uF)*.5f,e*(VA+NV)*.5f,0),up=v*-e;k.solid(SOL_WEDGE,md,{(VA-NV)*.5f,0,(uF-uW)*.5f+.2f},atan2f(up.z,up.x),E-.1f,E+.08f,E+rA,SF_METAL);}
    }
    for(int f=0;f<2;f++) {                                             // the gables of the nave
      const vec3 n=f?u*-1.f:u;const float a=f?uE:uF;MB g3=upper(a,-NV,a,NV,n,E,T,2);
      g3.X.m[13]=T;gableWall(g3,NV,ridge,brick,in);
      g3.st=steel;for(float x:{NV*.5f,NV,NV*1.5f}) {const float h=ridge*(1-fabsf(x/NV-1));rivetedPost(g3,x,0,h-.05f,steel,.11f);}
      for(float s:{-1.f,1.f}) {const vec3 a0{NV-s*NV,0,.1f},b0{NV,ridge,.1f};g3.cyl(a0,b0,.12f,.12f,6,false);}
      rivetedBeam(g3,NV*.42f,NV*1.58f,ridge*.40f,steel,.10f);
    }
    // two gabled roofs over the machine hall, before and behind the nave, set back behind a walkway
    for(int i=0;i<2;i++) {
      float s0=i?NV+1.2f:-1e9f,s1=i?-1e9f:-NV-1.2f;
      for(vec2 q:b.rings[0]) {const vec3 w=on(q,0);if(U(w)>-20.3f) continue;if(i) s1=std::max(s1,V(w));else s0=std::max(s0,-1e8f),s0=s0<-1e7f?V(w):std::min(s0,V(w));}
      if(i) s1-=.35f;else s0+=.45f;
      const float wide=8.35f,kn=E+.25f,up=6.1f;if(s1-s0<8) continue;
      gabled(W(uC,(s0+s1)*.5f,kn),v,(s1-s0)*.5f+.3f,u,wide+.25f,up,.30f,.62f,true);
      {                                                               // the lantern along the ridge
        const float lw=2.6f,y0=kn+up*(1-lw/wide)-.05f,y1=y0+1.5f,a0=s0+(i?1.f:0.f),a1=s1-(i?0.f:1.f);
        for(float e:{-1.f,1.f}) {
          vec3 A=W(uC+e*lw,a0,y0),B=W(uC+e*lw,a1,y0);const vec3 nn=u*e,rr{nn.z,0,-nn.x};if(dot(B-A,rr)<0) std::swap(A,B);MB f=k.facade(A,rr,nn);const float L=len(B-A);
          f.st=S(0x44525a,M_WINDOW,.2f);flatWall(f,0,L,0,1.5f);f.st=steel;if(!far) for(float x=0;x<=L;x+=1.05f) f.bbox({x-.025f,0,0},{x+.025f,1.5f,.05f},16);f.bbox({0,1.38f,-.1f},{L,1.6f,.25f});f.bbox({0,-.1f,0},{L,.08f,.08f},16);
          m.st=S(0x3d4244,M_CORRUGATE,.6f,0,.2f);turned(m,W(uC+e*(lw+.25f),a0,y1+.05f),W(uC+e*(lw+.25f),a1,y1+.05f),W(uC,a1,y1+1.35f),W(uC,a0,y1+1.35f),{0,1,0});
        }
        for(float q:{a0,a1}) {m.st=S(0x3d4244,M_METAL,.5f);turned(m,W(uC-lw,q,y0),W(uC+lw,q,y0),W(uC+lw,q,y1),W(uC-lw,q,y1),v*(q==a0?-1.f:1.f));turned(m,W(uC-lw,q,y1),W(uC+lw,q,y1),W(uC+.02f,q,y1+1.35f),W(uC-.02f,q,y1+1.35f),v*(q==a0?-1.f:1.f));}
        if(!far) {const vec3 md=W(uC,(a0+a1)*.5f,0);k.solid(SOL_BOX,md,{(a1-a0)*.5f,0,lw},atan2f(v.z,v.x),y0,y1+.6f,y1+.6f,SF_METAL);}
        const int dn=std::max(1,int((s1-s0)/9.5f));
        for(int j=0;j<dn;j++) for(float e:{-1.f,1.f}) {                // dormers with round heads
          const vec3 nn=u*e,rr{nn.z,0,-nn.x},o=W(uC+e*(wide-.9f),lerp(s0,s1,(j+.5f)/dn),kn+.3f);MB f=k.facade(o,rr,nn);const float R=1.25f;
          arched(f,0,0,2*R-.25f,1.0f,S(0x34444c,M_WINDOW,.2f),steel,0,.14f);f.st=S(0x3a3f41,M_METAL,.5f);
          const int N=far?5:12;for(int z=0;z<N;z++) {const float t0=PI*z/N,t1=PI*(z+1)/N;const vec3 p0{cosf(t0)*R,1.f+sinf(t0)*R,.12f},p1{cosf(t1)*R,1.f+sinf(t1)*R,.12f};vec3 q0=p0,q1=p1;q0.z=-(q0.y+.3f)*wide/up-.3f;q1.z=-(q1.y+.3f)*wide/up-.3f;f.quad(p0,q0,q1,p1);f.quad(p1,q1,q0,p0);}
          for(float x:{-R,R}) {const vec3 p0{x,-.2f,.12f},p1{x,1.f,.12f},q1{x,1.f,-1.3f*wide/up-.3f},q0{x,-.2f,-.4f};both(f,p0,p1,q1,q0);}
          if(!far) {f.st=steel;for(float x:{-.45f,0.f,.45f}) f.bbox({x-.02f,0,.02f},{x+.02f,1.9f,.06f},16);}
        }
      }
      for(float e:{-1.f,1.f}) {
        upper(uC+e*wide,s0,uC+e*wide,s1,u*e,E,kn,2);
        MB g3=upper(uC-wide,e<0?s0:s1,uC+wide,e<0?s0:s1,v*e,E,kn,2);g3.X.m[13]=kn;
        const bool glass_=!i && e<0;gableWall(g3,wide,up,glass_?S(0x3f4c54,M_WINDOW,.15f):hallBrick,glass_?S(0x5a676d,M_WINDOW,.2f):in);
        if(glass_) {g3.st=steel;for(int z=1;z<8;z++) {const float x=2*wide*z/8,t=up*(1-fabsf(x/wide-1));g3.bbox({x-.03f,0,.01f},{x+.03f,t,.07f},16);}for(int z=1;z<3;z++) {const float t=up*z/3,x=wide*t/up;g3.bbox({x,t-.03f,.01f},{2*wide-x,t+.03f,.07f},16);}for(float z:{0.f,1.f}) g3.cyl({z*2*wide,0,.1f},{wide,up,.1f},.22f,.22f,6,true);continue;}
        for(float x:{-.45f,.45f}) arched(g3,wide+x,.7f,.62f,1.75f,S(0x3a4a50,M_WINDOW,.2f),pale,0,.14f);           // a pair of arches in the gable
      }
    }
    // ---- chimneys, the lift in the coal crane, the blue box, dormers, letters ----
    for(float e:{-1.f,1.f}) {chimney(W(uF-6,e*(NV+3.6f),E),b.y+33,true);chimney(W(uF-27,e*(NV+3.6f),E),b.y+30,false);}
    if(j1>j0) {
      const float hx=(j1-j0)*.5f,hz=(uJ-uF)*.5f+.2f,up=T+ridge+.3f;const vec3 o=W((uJ+uF)*.5f,(j0+j1)*.5f,E);
      fourSides(o,v,u,hx,hz,[&](MB &f,float L,int) {
        const float h=up-E;for(float v0=.1f;v0<h-.4f;v0+=2.55f) strip(f,L,v0-.1f,std::min(h,v0+2.45f),{{.12f,L-.12f,v0,std::min(h-.12f,v0+2.35f),false}},steel,steel,steel,0x7fb4cc,true);
        for(float x:{.1f,L-.1f}) rivetedPost(f,x,0,h,steel,.10f);
      });
      m.X=mAt(o+vec3{0,up-E,0},atan2f(u.z,u.x));
      m.st=S(0xe8ece8,M_GLOW,.5f,.30f);m.box({0,-(up-y)*.55f,0},{hz-.45f,1.15f,hx-.35f});m.X=mat4();     // the cab, lit from inside
      if(!far) k.solid(SOL_BOX,o,{hz,0,hx},atan2f(u.z,u.x),E-.3f,up+.24f,up+.24f,SF_METAL);
    }
    if(j1>j0) {
      const vec3 o=W((uJ+uF)*.5f-.2f,(j0+j1)*.5f,T+ridge+.3f);const float bx=2.35f,bz=2.2f,bh=3.5f;        // the blue box that looks over the square
      fourSides(o,v,u,bx,bz,[&](MB &f,float L,int) {
        const Finish blue=S(0x1f5fae,M_METAL,.5f,0,.1f);f.st=blue;flatWall(f,0,L,0,bh);f.st=S(0x174a8a,M_METAL,.5f,0,.1f);if(!far) for(float x=0;x<=L+.01f;x+=L/8) f.bbox({x-.02f,0,0},{x+.02f,bh,.03f},16);
        f.st=S(0x1b2a38,M_WINDOW,.2f);f.quad({L*.5f-.55f,1.55f,.04f},{L*.5f+.55f,1.55f,.04f},{L*.5f+.55f,2.75f,.04f},{L*.5f-.55f,2.75f,.04f});f.st=S(0xd9dcdc,M_PLAIN,.5f);for(float z:{-.55f,-.02f,.51f}) f.bbox({L*.5f+z,1.55f,.03f},{L*.5f+z+.04f,2.75f,.08f},16);for(float z:{1.55f,2.12f,2.71f}) f.bbox({L*.5f-.55f,z,.03f},{L*.5f+.55f,z+.04f,.08f},16);
      });
      m.X=mAt(o,atan2f(v.z,v.x));m.st=S(0x1a4f93,M_METAL,.5f);const vec3 t{0,bh+.95f,0},c0{-bx-.2f,bh,-bz-.2f},c1{bx+.2f,bh,-bz-.2f},c2{bx+.2f,bh,bz+.2f},c3{-bx-.2f,bh,bz+.2f};
      for(auto &q:{std::make_pair(c0,c1),std::make_pair(c1,c2),std::make_pair(c2,c3),std::make_pair(c3,c0)}) turned(m,q.first,q.second,t+vec3{.02f,0,0},t-vec3{.02f,0,0},(q.first+q.second)*.5f-vec3{0,bh-.8f,0});
      m.X=mat4();if(!far) k.solid(SOL_BOX,o,{bx,0,bz},atan2f(v.z,v.x),o.y-.1f,o.y+bh+.5f,o.y+bh+.5f,SF_METAL);
    }
    for(int i=0;i<5;i++) for(float e:{-1.f,1.f}) {                     // dormers on the sheet part of the roof
      const float a=lerp(uE+8,uF-13,i/4.f),h=T+ridge*.09f;const vec3 o=W(a,e*(NV-1.15f),h);
      m.X=mAt(o,atan2f(v.z*e,v.x*e));m.st=S(0x43484a,M_CORRUGATE,.6f);m.bbox({-3.0f,0,-1.3f},{0,1.62f,1.3f},4|2);m.bbox({-3.1f,1.6f,-1.45f},{.22f,1.72f,1.45f});
      m.st=S(0x5b7076,M_WINDOW,.2f);m.quad({.0f,.12f,1.2f},{.0f,.12f,-1.2f},{.0f,1.5f,-1.2f},{.0f,1.5f,1.2f});m.st=steel;for(float z:{-1.2f,-.4f,.4f,1.2f}) m.bbox({-.02f,.0f,z-.04f},{.05f,1.6f,z+.04f});
    }
    m.X=mat4();
    nameboard(p,tGhost[0]);
    if(far) return;
    // ---- inside ----
    const Finish floor=S(0x7f7d78,M_STONE,.30f),under=S(0x33393b,M_PLAIN,.9f);
    m.st=floor;for(auto &q:b.tri) {face(m,q,y,true);k.solidPoly(q,y-3,y,SF_CONCRETE);}
    for(auto &q:p.slab) k.solidPoly(q,E-.32f,E,SF_CONCRETE);
    for(int f=1;f<p.n;f++) slabs(m,p.slab,y+f*p.f,floor,under);
    m.st=under;for(auto &q:p.slab) face(m,q,y+p.n*p.f,false);        // ceiling of the top shops
    partitions(p,in);shops(p,steel,true);flights(p,S(0x2b3032,M_METAL,.6f));
    int g2=1;for(auto &e:p.entries) entrance(p,e,g2++,0x1f2628,true,2.95f);
    for(auto &r:p.rails) balustrade(on(r.a,y+r.level*p.f),on(r.b,y+r.level*p.f));
    const float under12=12;
    const Finish old=S(0x35322f,M_METAL,.6f,0,.25f),hopper=S(0x4a4542,M_METAL,.65f,0,.15f);
    for(size_t h=0;h<p.atria.size();h++) {
      vec3 c,u,v;float hu,hv;frameOf(p.atria[h],c,u,v,hu,hv);c.y=y;
      const int n=std::max(2,int(roundf(2*hu/6.2f)));
      for(int i=0;i<=n;i++) for(float e:{-1.f,1.f}) {                // columns along the galleries
        vec3 a=c+u*lerp(-hu,hu,float(i)/n)+v*(e*(hv+.22f));
        ribbed(a,H-.05f,steel,.17f);
        if(i<n) {
          vec3 z=c+u*lerp(-hu,hu,(i+1.f)/n)+v*(e*(hv+.22f));
          for(int f=1;f<=p.n;f++) beam(a+vec3{0,f*p.f-.5f,0},z+vec3{0,f*p.f-.5f,0},.22f,steel);
          if(!h && i%3==1) {MB q=k.mb();q.st=steel;q.cyl(a+vec3{0,10.2f,0},z+vec3{0,14.4f,0},.045f,.045f,5,false);q.cyl(a+vec3{0,14.4f,0},z+vec3{0,10.2f,0},.045f,.045f,5,false);}
          vec3 l=(a+z)*.5f+vec3{0,3.4f,0};
          lampShade(l-v*(e*1.1f),y+p.f-.3f);
        }
      }
      if(!h) {                                                     // the kept frame of the boiler house, up to 12 metres
        const float half=std::min(hv-3.6f,4.f);
        const int cells=std::max(2,int((2*hu-8)/7));
        if(half>1.4f) for(int i=0;i<=cells;i++) {
          float x=(i-cells*.5f)*6.6f;
          for(float e:{-1.f,1.f}) {
            ribbed(c+u*x+v*(e*half),under12,old,.24f);
            if(i<cells) {
              vec3 a=c+u*x+v*(e*half),z=a+u*6.6f;
              for(float yy:{7.6f,11.8f}) beam(a+vec3{0,yy,0},z+vec3{0,yy,0},.3f,old);
              m.X=mTrans({0,0,0});m.st=old;
              if(i%2==0) {m.cyl(a+vec3{0,7.7f,0},z+vec3{0,11.6f,0},.05f,.05f,5,false);m.cyl(a+vec3{0,11.6f,0},z+vec3{0,7.7f,0},.05f,.05f,5,false);}
            }
          }
          for(float yy:{7.6f,11.8f}) beam(c+u*x-v*half+vec3{0,yy,0},c+u*x+v*half+vec3{0,yy,0},.3f,old);
          if(i<cells) {                                            // a coal hopper: an inverted steel pyramid with ribs and a gate at the bottom
            vec3 o=c+u*(x+3.3f);const float W0=half*.92f;
            auto ring=[&](float s,float yy){return std::array<vec3,4>{o-u*(3.1f*s)-v*(W0*s)+vec3{0,yy,0},o+u*(3.1f*s)-v*(W0*s)+vec3{0,yy,0},o+u*(3.1f*s)+v*(W0*s)+vec3{0,yy,0},o-u*(3.1f*s)+v*(W0*s)+vec3{0,yy,0}};};
            auto a=ring(1,11.7f),t=ring(.17f,6.5f),z=ring(1,13.4f);
            for(int j=0;j<4;j++) {
              const int q=(j+1)%4;m.st=hopper;both(m,t[j],t[q],a[q],a[j]);both(m,a[j],a[q],z[q],z[j]);
              const vec3 out=norm(flat((a[j]+a[q])*.5f-o))*.05f;
              m.st=old;for(float f:{.18f,.42f,.68f,1.f}) m.cyl(lerp(t[j],a[j],f)+out,lerp(t[q],a[q],f)+out,.055f,.055f,4,false);m.cyl(t[j],a[j],.06f,.06f,5,false);m.cyl(a[j],z[j],.06f,.06f,5,false);m.cyl(z[j],z[q],.06f,.06f,5,false);
              for(float f:{.25f,.5f,.75f}) {const vec3 lo=lerp(t[j],t[q],f),hi=lerp(a[j],a[q],f);m.cyl(lo+out,hi+out,.035f,.035f,4,false);for(int d=1;d<7;d++) m.box(lerp(lo,hi,d/7.f)+out*1.6f,{.03f,.03f,.03f},4);}
            }
            m.st=old;m.cyl(o+vec3{0,5.8f,0},o+vec3{0,6.6f,0},.34f,.52f,12,true);m.st=S(0xa8452c,M_METAL,.5f);m.cyl(o+vec3{0,6.1f,-.62f},o+vec3{0,6.1f,-.56f},.2f,.2f,12,true);m.cyl(o+vec3{0,6.1f,-.6f},o+vec3{0,6.1f,0},.03f,.03f,5,false);
            m.st=S(0xffdca0,M_GLOW,.5f,.5f);m.cyl(o+vec3{0,5.74f,0},o+vec3{0,5.8f,0},.26f,.26f,12,true);if(i%2==0) k.bulbs.push_back(o+vec3{0,5.5f,0});
          }
        }
        for(int i=0;i<cells;i++) {                                 // seats, plants and stands below the frame
          vec3 o=c+u*((i+.5f-cells*.5f)*6.6f);
          if(i%3==1) kiosk(o,u,i,false);
          else {
            float yaw=atan2f(u.z,u.x);
            block(o,{1.3f,.22f,.35f},yaw,S(0x7d5836,M_WOOD,.6f));
            plant(o+u*2.f,2.6f,i);plant(o-u*2.f,2.2f,i+9);
          }
        }
        for(float e:{-1.f,1.f}) for(float s=-hu+3;s<hu-3;s+=4) {   // footbridges high up under the roof, kept from the days of coal
          const vec3 a=c+u*s+v*(e*(hv-1.0f))+vec3{0,E-y+.55f,0},z=a+u*std::min(4.f,hu-3-s);
          const float yaw=atan2f(u.z,u.x);m.X=mAt((a+z)*.5f,yaw);m.st=steel;m.box({0,0,0},{len(z-a)*.5f,.04f,.55f});for(float q:{-.52f,.52f}) {m.box({0,1.02f,q},{len(z-a)*.5f,.025f,.025f});m.box({0,.55f,q},{len(z-a)*.5f,.018f,.018f});m.box({-len(z-a)*.5f,.5f,q},{.025f,.5f,.025f});}
          m.X=mat4();m.cyl(a+v*(e*.5f),a+v*(e*.5f)+vec3{0,3.9f,0},.03f,.03f,4,false);
        }
        for(float s:{-hu*.55f,hu*.05f,hu*.62f}) {const float yaw=atan2f(v.z,v.x);m.X=mAt(c+u*s+vec3{0,E-y+.55f,0},yaw);m.st=steel;m.box({0,0,0},{hv-1.5f,.04f,.5f});for(float q:{-.48f,.48f}) {m.box({0,1.02f,q},{hv-1.5f,.025f,.025f});m.box({0,.55f,q},{hv-1.5f,.018f,.018f});}m.X=mat4();}
        {                                                          // the chandelier of cut steel tubes with bare bulbs
          const vec3 o=c+u*(hu-4.6f)+vec3{0,8.2f,0};m.st=steel;m.cyl(o+vec3{0,2.2f,0},{o.x,T-.5f,o.z},.02f,.02f,4,false);Rng r(42);
          for(int i=0;i<34;i++) {const float t=i*2.4f,R=.18f+.032f*i;const vec3 q=o+vec3{cosf(t)*R,r.r(-1.0f,1.0f),sinf(t)*R};const float L=r.r(.5f,1.1f);m.st=S(0x8b9092,M_METAL,.35f,0,.8f);m.cyl(q,q+vec3{0,L,0},.055f,.055f,8,false);m.st=S(0xffd08a,M_GLOW,.5f,.85f);m.ball(q-vec3{0,.03f,0},{.045f,.06f,.045f},7,5);m.st=steel;m.cyl(q+vec3{0,L,0},o+vec3{0,2.2f,0},.006f,.006f,3,false);}
          k.bulbs.push_back(o-vec3{0,1.2f,0});
        }
        neon(c-u*(hu-.3f)+vec3{0,p.f+3.2f,0},u,5.2f,1.05f,tPlant[3],true);
        vec3 w=c-u*(hu-1.3f);                                      // an instrument board from the old control room
        float yaw=atan2f(v.z,v.x);
        block(w,{2.6f,1.3f,.22f},yaw,S(0x4d5a55,M_METAL,.5f));
        m.X=mAt(w,yaw);
        for(int i=0;i<9;i++) for(int j=0;j<3;j++) for(float e:{-1.f,1.f}) {
          vec3 q{(i-4)*.55f,1.05f+j*.55f,e*.23f};
          m.st=S(0xe6e0cc,M_PLAIN,.4f);m.cyl(q,q+vec3{0,0,e*.03f},.19f,.19f,14,true);
          m.st=S(0x1a1c1c,M_METAL,.4f);m.box(q+vec3{.04f,.05f,e*.04f},{.012f,.09f,.006f});
        }
        m.X=mTrans({0,0,0});
      } else {                                                     // food hall: 17 kiosks along the sides, 3 bars and long tables in the middle
        int left=17;
        for(float e:{-1.f,1.f}) {
          int here=e<0?9:8;
          for(int i=0;i<here && left>0;i++,left--) {
            float x=lerp(-hu+1.6f,hu-1.6f,(i+.5f)/here);
            const vec3 o=c+u*x+v*(e*(hv-1.1f));
            kiosk(o,v*(-e),i+int(e*3)+3,true);
            neon(o-v*(e*1.02f)+vec3{0,2.92f,0},v*(-e),1.9f,.48f,tPlant[4+(left%12)]);
          }
        }
        for(int i=0;i<3;i++) {
          vec3 o=c+u*((i-1)*hu*.62f);
          bar(o,u,std::min(hu*.17f,2.8f),i);
          for(float x:{-1.f,0.f,1.f}) lampShade(o+u*(x*1.6f)+vec3{0,2.7f,0},y+p.f*2.4f);
          for(float x:{-.8f,.8f}) hangingPlant(o+u*x+vec3{0,3.3f,0},y+p.f*2.4f,i*5+int(x*3));
          if(i<2) longTable(o+u*(hu*.31f),u,1.7f);
        }
        for(float x=-hu+1.5f;x<hu-1;x+=2.1f) {                     // strings of bulbs from gallery to gallery
          vec3 a=c+u*x-v*(hv-.1f)+vec3{0,4.55f,0},z=c+u*(x+1.f)+v*(hv-.1f)+vec3{0,4.55f,0},l=a;
          for(int i=1;i<=9;i++) {const float t=i/9.f;const vec3 q=lerp(a,z,t)-vec3{0,.55f*4*t*(1-t),0};m.st=S(0x15181a,M_RUBBER,.8f);m.cyl(l,q,.008f,.008f,3,false);l=q;if(i<9) {m.st=S(0xffd9a0,M_GLOW,.5f,.75f);m.ball(q-vec3{0,.05f,0},{.04f,.055f,.04f},6,4);}}
        }
        neon(c-u*(hu-.4f)+vec3{0,p.f+2.f,0},u,4.6f,1.0f,tPlant[2],true);neon(c+u*(hu-.4f)+vec3{0,p.f+2.f,0},u*-1.f,4.6f,1.0f,tPlant[2],true);
        {                                                          // the travelling crane that served the turbines
          const float gy=12.6f;for(float e:{-1.f,1.f}) beam(c-u*(hu-.2f)+v*(e*(hv-.12f))+vec3{0,gy,0},c+u*(hu-.2f)+v*(e*(hv-.12f))+vec3{0,gy,0},.24f,steel);
          const Finish yellow=S(0xb98a24,M_METAL,.5f);const vec3 o=c+u*(hu*.3f)+vec3{0,gy+.55f,0};
          for(float s:{-.8f,.8f}) beam(o+u*s-v*(hv-.12f),o+u*s+v*(hv-.12f),.30f,yellow);
          block(o+v*1.1f+vec3{0,.32f,0},{.75f,.38f,.6f},atan2f(u.z,u.x),yellow,false);m.st=steel;m.cyl(o+v*1.1f+vec3{0,.3f,0},o+v*1.1f-vec3{0,2.2f,0},.025f,.025f,4,false);m.st=yellow;m.box(o+v*1.1f-vec3{0,2.45f,0},{.16f,.26f,.2f});
        }
      }
    }
    m.X=mTrans({0,0,0});
    int s=0;
    for(auto &q:p.rooms) for(int f=0;f<p.n;f++) stock(q,y+f*p.f,p.f-SLAB,s++);
  }
