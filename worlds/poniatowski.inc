  // Most Poniatowskiego and its viaduct. Included inside Kit::OsmTile. The axis, the piers and the turrets come from OsmWorld::poniatowski().
  // Bridge: 506 m, eight spans of 32, 55, 68, 80, 68, 58, 58 and 38 m between stone piers. The four spans blown up in 1944 were rebuilt with solid girders.
  using Ring_=std::vector<vec2>;
  static void turned(MB &m,vec3 a,vec3 b,vec3 c,vec3 d,vec3 out) {    // a quad that faces out, whatever the order of its corners
    if(dot(cross(b-a,c-a),out)<0) m.quad(a,d,c,b);else m.quad(a,b,c,d);
  }
  struct Along { vec3 c,d,n; float hw; };                             // a place on the axis: n to the right, hw half the width of the deck
  Along axisAt(float s) const {
    auto &q=g.pon;size_t i=1;while(i+1<q.size() && q[i].s<s) i++;
    const auto &a=q[i-1],&b=q[i];const float t=(s-a.s)/(b.s-a.s);
    Along o;o.c=lerp(a.p,b.p,t);o.d=norm(flat(b.p-a.p));o.n={-o.d.z,0,o.d.x};o.hw=lerp(a.hw,b.hw,t);return o;
  }
  // An arched opening drawn on a wall: a dark or glazed panel with a stone surround and a key stone. Facade frame.
  void arched(MB &m,float x,float y0,float w,float spring,Finish panel,Finish trim,float z=0,float band_=.22f) {
    const int N=far?6:12;const float r=w*.5f;
    m.st=panel;
    m.quad({x-r,y0,z+.02f},{x+r,y0,z+.02f},{x+r,spring,z+.02f},{x-r,spring,z+.02f});
    vec3 c{x,spring,z+.02f};
    for(int i=0;i<N;i++) {
      const float a=PI*i/N,b=PI*(i+1)/N;const uint32_t v=m.vert(c,{0,0,1},{0,0});
      m.vert({x+cosf(a)*r,spring+sinf(a)*r,z+.02f},{0,0,1},{cosf(a)*r,sinf(a)*r});m.vert({x+cosf(b)*r,spring+sinf(b)*r,z+.02f},{0,0,1},{cosf(b)*r,sinf(b)*r});m.tri(v,v+1,v+2);
    }
    if(far) return;
    m.st=trim;const float R=r+band_,Z=z+.10f;
    for(float e:{-1.f,1.f}) m.bbox({e<0?x-R:x+r,y0,z},{e<0?x-r:x+R,spring,Z},16);
    for(int i=0;i<N;i++) {
      const float a=PI*i/N,b=PI*(i+1)/N;
      auto p=[&](float t,float q,float zz) {return vec3{x+cosf(t)*q,spring+sinf(t)*q,zz};};
      m.quad(p(a,r,Z),p(a,R,Z),p(b,R,Z),p(b,r,Z));m.quad(p(a,R,Z),p(a,R,z),p(b,R,z),p(b,R,Z));m.quad(p(a,r,z),p(a,r,Z),p(b,r,Z),p(b,r,z));
    }
    m.bbox({x-.14f,spring+r-.04f,z},{x+.14f,spring+R+.10f,Z+.06f},16);
  }
  void course(MB &m,float L,float y,float h,float out,Finish f) {m.st=f;m.bbox({-out,y,0},{L+out,y+h,out},16);}
  // A free-standing block with four fronts: f(m, width, side) draws on each. Side 0 looks along +n.
  template<class F> void fourSides(vec3 c,vec3 d,vec3 n,float hx,float hz,F &&f) {
    const std::pair<vec3,vec2> q[]={{n,{hx,hz}},{d,{hz,hx}},{n*-1.f,{hx,hz}},{d*-1.f,{hz,hx}}};
    for(int i=0;i<4;i++) {const vec3 o=q[i].first,r{o.z,0,-o.x};MB m=k.facade(c+o*q[i].second.y-r*q[i].second.x,r,o);f(m,q[i].second.x*2,i);}
  }
  // Colours after Street View, 2024-26: ivory plaster on the towers, grey concrete under the deck, dark iron railings, granite at the foot.
  static Finish plaster() {return S(0xc9c7c0,M_PLAIN,.9f);}
  static Finish mould() {return S(0xb9b4a8,M_PLAIN,.88f);}
  static Finish concrete() {return S(0xa3a39f,M_PLAIN,.9f);}
  static Finish graniteOf() {return S(0x74736f,M_STONE,.9f);}
  static Finish ironwork() {return S(0x232b29,M_METAL,.5f,0,.4f);}
  // The attic of the towers: a low wall with merlons, a pedestal with a ball on each corner; scrolls: curved gables at both ends. Facade frame.
  void merlons(MB &m,float L,float y,bool scrolls=false) {
    const Finish w=plaster(),t=mould();
    m.st=t;m.bbox({-.40f,y-.34f,-.4f},{L+.40f,y-.12f,.40f});m.bbox({-.26f,y-.56f,-.2f},{L+.26f,y-.34f,.24f},16);m.st=w;m.bbox({0,y-.12f,-.34f},{L,y+.46f,.02f});
    for(float x:{.27f,L-.27f}) {
      m.st=w;m.bbox({x-.27f,y-.12f,-.56f},{x+.27f,y+1.05f,.04f});m.st=t;m.bbox({x-.33f,y+1.05f,-.62f},{x+.33f,y+1.17f,.10f});
      if(!far) {m.cyl({x,y+1.17f,-.26f},{x,y+1.34f,-.26f},.14f,.10f,10,false);m.ball({x,y+1.56f,-.26f},{.27f,.27f,.27f},12,8);}
    }
    if(far) {m.st=w;m.bbox({.6f,y+.46f,-.3f},{L-.6f,y+.8f,0});return;}
    const float a=scrolls?2.7f:.75f;
    if(scrolls) for(float e:{0.f,1.f}) {                               // a curve that falls from the corner towards the middle
      const int N=8;for(int i=0;i<N;i++) {
        auto h=[&](float f) {return y+.46f+.95f*(1-f)*(1-f)*(1+.35f*sinf(f*PI));};const float f0=float(i)/N,f1=float(i+1)/N,x0=.54f+(a-.54f)*f0,x1=.54f+(a-.54f)*f1;
        const float A=e>0?L-x1:x0,B=e>0?L-x0:x1,hA=e>0?h(f1):h(f0),hB=e>0?h(f0):h(f1);
        m.st=w;m.quad({A,y+.4f,0},{B,y+.4f,0},{B,hB,0},{A,hA,0});m.quad({B,y+.4f,-.3f},{A,y+.4f,-.3f},{A,hA,-.3f},{B,hB,-.3f});m.st=t;m.quad({A,hA,.05f},{B,hB,.05f},{B,hB,-.35f},{A,hA,-.35f});
      }
    }
    const int n=std::max(1,int(roundf((L-2*a)/1.15f)));
    for(int i=0;i<n;i++) {
      const float x=a+(L-2*a)*(i+.5f)/n;m.st=w;m.bbox({x-.31f,y+.46f,-.31f},{x+.31f,y+.76f,-.01f});m.cyl({x,y+.76f,-.31f},{x,y+.76f,-.01f},.23f,.23f,12,true);m.st=t;m.bbox({x-.36f,y+.70f,-.35f},{x+.36f,y+.76f,.03f});
    }
  }
  void smallWindow(MB &m,float x,float y,float w,float h) {
    const Finish g=S(0x2c363b,M_WINDOW,.25f);m.st=g;m.quad({x-w*.5f,y,.012f},{x+w*.5f,y,.012f},{x+w*.5f,y+h,.012f},{x-w*.5f,y+h,.012f});
    if(!far) {m.st=mould();m.bbox({x-w*.5f-.12f,y-.12f,0},{x+w*.5f+.12f,y,.12f},16);m.bbox({x-w*.5f-.10f,y+h,0},{x+w*.5f+.10f,y+h+.10f,.08f},16);for(float e:{-1.f,1.f}) m.bbox({x+e*(w*.5f+.045f)-.045f,y,0},{x+e*(w*.5f+.045f)+.045f,y+h,.06f},16);}
  }
  void ironLamp(MB &m,float x,float y) {                              // a wrought bracket on a corner with a hanging lamp
    if(far) return;
    m.st=ironwork();m.cyl({x,y-.7f,.10f},{x,y+.9f,.10f},.03f,.03f,6,true);vec3 q{x,y+.2f,.10f};
    for(int i=1;i<=8;i++) {const float t=PI*1.15f*i/8;const vec3 z{x,y+.2f+.55f*sinf(t),.10f+.52f*(1-cosf(t))};m.cyl(q,z,.026f,.026f,5,false);q=z;}
    m.cyl({x,y-.4f,.10f},{x,y+.45f,.72f},.02f,.02f,5,false);for(int i=0;i<10;i++) {const float t=i*.7f,r=.17f-.013f*i;m.ball({x,y-.05f+sinf(t)*r,.36f+cosf(t)*r},{.022f,.022f,.022f},5,3);}
    m.cyl(q,q-vec3{0,.2f,0},.02f,.02f,4,false);m.cyl(q-vec3{0,.2f,0},q-vec3{0,.42f,0},.05f,.24f,10,true);m.st=S(0xffe2b0,M_GLOW,.5f,.55f);m.ball(q-vec3{0,.47f,0},{.13f,.12f,.13f},8,5);
    k.emit.push_back({6,xform(m.X,q-vec3{0,.6f,0})});
  }
  // A gate tower: square, slender and flat-topped, about 16 m above the pavement, with a low arcade beside it. c on the deck, d along the bridge, n away from the road.
  void gateTower(vec3 c,vec3 d,vec3 n,float land,float tall,bool wing) {
    const Finish wall=plaster(),light=mould(),deep=S(0x25221f,M_PLAIN,.95f),glass=S(0x2c363b,M_WINDOW,.25f);
    const float hx=2.6f,hz=2.6f,yaw=atan2f(d.z,d.x),foot=c.y-land+1.5f;
    fourSides(c,d,n,hx,hz,[&](MB &m,float L,int side) {
      m.st=graniteOf();flatWall(m,0,L,-foot,0);
      m.st=wall;flatWall(m,0,L,0,tall);
      m.st=graniteOf();m.bbox({-.12f,-.05f,0},{L+.12f,.85f,.12f},16);course(m,L,.85f,.12f,.16f,light);
      arched(m,L*.5f,.02f,2.1f,2.55f,deep,light,.0f,.24f);
      smallWindow(m,L*.5f,5.3f,.55f,1.05f);smallWindow(m,L*.5f,7.6f,.55f,1.05f);
      if(!far) {m.st=glass;m.cyl({L*.5f,9.75f,0},{L*.5f,9.75f,.02f},.34f,.34f,18,true);m.st=light;for(int i=0;i<18;i++) {const float a=TAU*i/18,b=TAU*(i+1)/18;auto P=[&](float t,float r) {return vec3{L*.5f+cosf(t)*r,9.75f+sinf(t)*r,.07f};};m.quad(P(a,.34f),P(a,.48f),P(b,.48f),P(b,.34f));}}
      m.st=light;m.bbox({-.34f,10.95f,-.1f},{L+.34f,11.18f,.34f});m.bbox({-.20f,10.72f,0},{L+.20f,10.95f,.20f},16);
      for(int i=-1;i<=1;i++) arched(m,L*.5f+i*1.28f,11.85f,.62f,13.05f,glass,light,0,.13f);
      m.st=light;if(!far) for(int i=-1;i<=1;i++) m.bbox({L*.5f+i*1.28f-.46f,11.62f,0},{L*.5f+i*1.28f+.46f,11.78f,.12f},16);
      merlons(m,L,tall);
      if(side%2==0) for(float x:{.12f,L-.12f}) ironLamp(m,x,8.6f);
    });
    MB m=k.mb();m.X=mAt({c.x,c.y+tall-.1f,c.z},yaw);m.st=S(0x6d6c68,M_ROOF,.9f);m.box({0,.1f,0},{hx-.05f,.1f,hz-.05f},4);
    if(!far) k.solid(SOL_BOX,c,{hx,0,hz},yaw,land-1,c.y+tall+.1f,c.y+tall+.1f,SF_CONCRETE);
    if(!wing) return;
    const float wx=3.9f,wz=2.1f;const vec3 w=c+d*(hx+wx)+n*(hz-wz);    // three glazed arches under an attic
    fourSides(w,d,n,wx,wz,[&](MB &m,float L,int side) {
      if(side==3) return;
      m.st=graniteOf();flatWall(m,0,L,-foot,0);m.st=wall;flatWall(m,0,L,0,4.5f);m.st=graniteOf();m.bbox({-.1f,-.05f,0},{L+.1f,.7f,.10f},16);
      const int q=L>6?3:1;for(int i=0;i<q;i++) {
        const float x=L*(i+.5f)/q,W=q>1?1.75f:1.5f;arched(m,x,.7f,W,2.45f,glass,light,0,.2f);
        if(!far) {m.st=S(0x59605f,M_METAL,.5f);for(int j=-3;j<=3;j++) for(float e:{-1.f,1.f}) {const float a=x+j*.42f;m.cyl({std::max(x-W*.5f,std::min(x+W*.5f,a-e*.6f)),.75f,.03f},{std::max(x-W*.5f,std::min(x+W*.5f,a+e*.6f)),2.5f,.03f},.012f,.012f,4,false);}}      // lattice
      }
      if(!far && q>1) for(int i=0;i<=q;i++) {const float x=i==0?.2f:i==q?L-.2f:L*i/q;m.st=light;m.cyl({x,.7f,.16f},{x,2.5f,.16f},.15f,.13f,12,false);m.bbox({x-.21f,2.48f,0},{x+.21f,2.68f,.36f},16);m.bbox({x-.21f,.55f,0},{x+.21f,.75f,.36f},16);}
      merlons(m,L,4.9f,L>6);
    });
    m.X=mAt({w.x,c.y+4.75f,w.z},yaw);m.st=S(0x6d6c68,M_ROOF,.9f);m.box({0,.1f,0},{wx-.05f,.1f,wz-.05f},4);
    if(!far) k.solid(SOL_BOX,w,{wx,0,wz},yaw,land-1,c.y+4.95f,c.y+4.95f,SF_CONCRETE);
  }
  // A round bastion behind a gate tower: rough stone below, a balustrade around the terrace.
  void bastion(const House &b) {
    float land=1e9f;for(vec2 q:b.rings[0]) land=std::min(land,g.at(q.x,q.y));
    const float top=b.x<900?15.62f:14.5f;const Finish wall=S(0x9b968b,M_STONE,.92f),light=mould();
    MB m=k.mb();m.st=S(0xaaa79e,M_PAVER,.8f);for(auto &p:b.tri) {face(m,p,top,true);if(!far) k.solidPoly(p,land-1,top,SF_CONCRETE);}
    for(auto &s:sidesOf(b)) {
      MB f=k.facade({s.o.x,top,s.o.z},s.r,s.n);f.st=wall;flatWall(f,0,s.L,land-1-top,0);
      f.st=light;f.bbox({0,-.35f,0},{s.L,-.05f,.16f},16);f.bbox({0,.0f,-.28f},{s.L,.16f,0});f.bbox({0,.9f,-.3f},{s.L,1.06f,.02f});
      if(far) continue;
      const int n=std::max(1,int(s.L/.42f));for(int i=0;i<n;i++) f.bbox({s.L*(i+.5f)/n-.09f,.16f,-.22f},{s.L*(i+.5f)/n+.09f,.9f,-.06f},12);
      k.hold(f,0,s.L,0,1.06f,0,-.28f);
    }
  }
  // A turret of the viaduct: a plastered block from the street to well above the deck. Three arches and columns face the pavement. Four of them hold a straight flight of stairs.
  void turret(const OsmWorld::Turret &t) {
    if(!mine(t.c.x,t.c.y)) return;
    const Along a=axisAt(t.s);const vec3 n=a.n*t.side,d=a.d;
    const float hx=6.6f,hz=1.75f,yaw=atan2f(d.z,d.x),land=t.land,H=5.15f;const vec3 c{t.c.x,a.c.y,t.c.y};const float foot=c.y-land+1.f,G=-foot+1.f;   // G: the street
    const Finish wall=plaster(),light=mould(),deep=S(0x25221f,M_PLAIN,.95f),glass=S(0x2c363b,M_WINDOW,.25f),inner=S(0xb5b1a7,M_PLAIN,.92f);
    const float rise=c.y-land,run=rise/.80f,A=4.5f,exit_=lerp(0.f,rise,sat((run-(A+hx))/run));          // the height of the stairs where they leave through the end wall
    auto panel=[&](MB &m,float x0,float x1,float y0,float y1) {flatWall(m,x0,x1,y0,y1);if(t.stairs && !far && x1-x0>.01f && y1-y0>.01f) {const Finish keep=m.st;m.st=inner;m.quad({x1,y0,-.3f},{x0,y0,-.3f},{x0,y1,-.3f},{x1,y1,-.3f});m.st=keep;}};
    fourSides(c,d,n,hx,hz,[&](MB &m,float L,int side) {
      const bool end=side==1 || side==3,down=t.stairs && end && (side==1?1.f:-1.f)==-t.end;
      auto along=[&](float x) {return dot(xform(m.X,{x,0,0})-c,d)*t.end;};       // towards the upper end of the stairs
      m.st=wall;
      if(side==2) {                                                   // towards the pavement
        const float y0=t.stairs?G-1:-.02f;float x=along(0)>0?1.2f:L-1.2f;     // the door at the head of the stairs
        if(t.stairs) {
          panel(m,0,x-.62f,y0,H);panel(m,x+.62f,L,y0,H);panel(m,x-.62f,x+.62f,2.35f,H);panel(m,x-.62f,x+.62f,y0,-.02f);
          m.st=light;m.bbox({x-.82f,0,0},{x-.62f,2.5f,.10f},16);m.bbox({x+.62f,0,0},{x+.82f,2.5f,.10f},16);m.bbox({x-.82f,2.35f,0},{x+.82f,2.6f,.13f},16);
          m.st=inner;m.quad({x-.62f,0,-.3f},{x-.62f,0,0},{x-.62f,2.35f,0},{x-.62f,2.35f,-.3f});m.quad({x+.62f,0,0},{x+.62f,0,-.3f},{x+.62f,2.35f,-.3f},{x+.62f,2.35f,0});
          k.hold(m,0,x-.62f,y0,H,0,-.3f);k.hold(m,x+.62f,L,y0,H,0,-.3f);k.hold(m,x-.62f,x+.62f,2.35f,H,0,-.3f);
        } else {x=-9;flatWall(m,0,L,y0,H);}
        for(float q:{1.2f,L-1.2f}) if(fabsf(q-x)>.5f) arched(m,q,1.2f,.62f,2.25f,glass,light,0,.14f);
        for(int i=-1;i<=1;i++) {
          const float q=L*.5f+i*2.2f;arched(m,q,.05f,1.72f,2.2f,glass,light,0,.17f);
          if(!far) {m.st=S(0x9a8f5a,M_METAL,.5f);for(int j=-3;j<=3;j++) for(float e:{-1.f,1.f}) {const float w=q+j*.42f;m.cyl({std::max(q-.86f,std::min(q+.86f,w-e*.7f)),.1f,.03f},{std::max(q-.86f,std::min(q+.86f,w+e*.7f)),2.2f,.03f},.010f,.010f,4,false);}}
        }
        if(!far) for(int i=0;i<4;i++) {const float q=L*.5f+(i-1.5f)*2.2f;m.st=light;m.cyl({q,.25f,.20f},{q,2.1f,.20f},.17f,.145f,14,false);m.bbox({q-.24f,0,0},{q+.24f,.25f,.44f},16);m.bbox({q-.23f,2.08f,0},{q+.23f,2.32f,.43f},16);}
        m.st=light;m.bbox({0,3.55f,0},{L,3.67f,.10f},16);
      } else {
        const float x0=L*.5f-1.2f,x1=L*.5f+1.2f,top=G+exit_+2.5f;
        if(down) {panel(m,0,x0,-foot,H);panel(m,x1,L,-foot,H);panel(m,x0,x1,top,H);k.hold(m,0,x0,-foot,H,0,-.3f);k.hold(m,x1,L,-foot,H,0,-.3f);k.hold(m,x0,x1,top,H,0,-.3f);
          m.st=light;m.bbox({x0-.16f,G,0},{x0,top+.18f,.10f},16);m.bbox({x1,G,0},{x1+.16f,top+.18f,.10f},16);m.bbox({x0,top,0},{x1,top+.18f,.10f},16);}
        else {panel(m,0,L,-foot,H);if(t.stairs) k.hold(m,0,L,-foot,H,0,-.3f);}
        m.st=graniteOf();if(down) {m.bbox({-.12f,-foot,0},{x0-.16f,G+.9f,.12f},16);m.bbox({x1+.16f,-foot,0},{L+.12f,G+.9f,.12f},16);} else m.bbox({-.12f,-foot,0},{L+.12f,G+.9f,.12f},16);
        // the cornice below the deck, small windows and a shop in the foot, after the turrets at Solec and Kruczkowskiego
        m.st=light;m.bbox({-.34f,-1.75f,0},{L+.34f,-1.52f,.34f});m.bbox({-.2f,-1.98f,0},{L+.2f,-1.75f,.2f},16);
        if(!end) {
          arched(m,L*.5f,G+.2f,4.3f,G+1.0f,S(0x2b3a40,M_WINDOW,.2f),light,0,.34f);
          if(!far) {m.st=S(0x2a2d2e,M_METAL,.5f);for(float x:{-1.1f,0.f,1.1f}) m.bbox({L*.5f+x-.03f,G+.2f,.02f},{L*.5f+x+.03f,G+3.f-fabsf(x)*.4f,.07f},16);m.bbox({L*.5f-2.1f,G+1.75f,.02f},{L*.5f+2.1f,G+1.82f,.07f},16);}
          const float y=-5.4f;for(int i=0;i<4;i++) arched(m,L*.5f+(i-1.5f)*1.0f,y,.52f,y+1.05f,glass,light,0,.12f);for(float x:{1.7f,L-1.7f}) arched(m,x,y,.52f,y+1.05f,glass,light,0,.12f);
          m.st=S(0x3a3f41,M_WINDOW,.3f);for(float x:{1.35f,1.95f,L*.5f-2.2f,L*.5f-1.32f,L*.5f-.44f,L*.5f+.44f,L*.5f+1.32f,L*.5f+2.2f,L-1.95f,L-1.35f}) m.quad({x-.21f,-2.95f,.012f},{x+.21f,-2.95f,.012f},{x+.21f,-2.55f,.012f},{x-.21f,-2.55f,.012f});
          for(int i=-1;i<=1;i++) arched(m,L*.5f+i*1.85f,1.0f,1.05f,2.55f,glass,light,0,.18f);for(float x:{1.5f,L-1.5f}) arched(m,x,1.2f,.55f,2.5f,glass,light,0,.13f);
        } else {arched(m,L*.5f,1.2f,.62f,2.4f,glass,light,0,.14f);if(!down) arched(m,L*.5f,-5.4f,.52f,-4.35f,glass,light,0,.12f);}
      }
      merlons(m,L,H+.35f,!end);
      if(!end) for(float x:{.15f,L-.15f}) ironLamp(m,x,H-1.0f);
    });
    MB m=k.mb();m.X=mAt({c.x,c.y+H,c.z},yaw);m.st=S(0x6d6c68,M_ROOF,.9f);m.box({0,.1f,0},{hx-.05f,.1f,hz-.05f});m.X=mat4();
    if(far) return;
    if(!t.stairs) {k.solid(SOL_BOX,c,{hx,0,hz},yaw,land-1,c.y+H+.2f,c.y+H+.2f,SF_CONCRETE);return;}
    k.solid(SOL_BOX,c,{hx,0,hz},yaw,c.y+H-.1f,c.y+H+.2f,c.y+H+.2f,SF_CONCRETE);k.solid(SOL_BOX,c+n*(hz-.15f),{hx,0,.15f},yaw,land-1,c.y+H,c.y+H,SF_CONCRETE);
    // one straight flight: from the door at the pavement down through the other end to the street
    const vec3 e=d*t.end;const Finish tread=S(0x9d9a92,M_STONE,.85f);auto low=[&](vec3 q,float y) {q.y=y;return q;};
    steps(low(c+e*(A-run),0),e,run,land+.02f,c.y-.02f,1.18f,tread);
    block(low(c+e*((A+hx-.3f)*.5f),c.y-.24f),{(hx-.3f-A)*.5f+.02f,.11f,hz-.3f},yaw,tread);
    const int N=8;for(int i=0;i<N;i++) for(float s:{-1.f,1.f}) {        // walls beside the steps outside, rails inside
      const float a0=A-run+run*i/N,a1=A-run+run*(i+1)/N,y1=land+rise*(i+1)/N;const vec3 p=c+e*((a0+a1)*.5f)+n*(s*1.32f);
      if(a1<-hx+.2f) block(low(p,land-.6f),{(a1-a0)*.5f+.01f,(y1+.85f-land+.6f)*.5f,.14f},yaw,mould());
      else if(a0>-hx+.2f) {vec3 q0=c+e*a0+n*(s*1.24f),q1=c+e*a1+n*(s*1.24f);m.st=ironwork();m.cyl(low(q0,land+rise*i/N+.95f),low(q1,y1+.95f),.025f,.025f,6,false);}
    }
    for(float f:{.25f,.6f,.93f}) k.bulbs.push_back(low(c+e*(A-run*(1-f)),land+rise*f+2.3f));
  }
  void mast(vec3 p,vec3 in) {                                         // lamp and tram wires hang on the same dark green post
    MB m=k.mb();m.st=S(0x2b3a36,M_METAL,.5f,0,.2f);
    m.cyl(p,p+vec3{0,.6f,0},.20f,.16f,10,false);m.cyl(p+vec3{0,.6f,0},p+vec3{0,8.6f,0},.105f,.07f,10,true);for(float y:{.6f,2.2f,5.9f,7.2f}) m.cyl(p+vec3{0,y,0},p+vec3{0,y+.10f,0},.15f,.15f,10,true);m.ball(p+vec3{0,8.7f,0},{.09f,.12f,.09f},8,5);
    const vec3 a=p+vec3{0,7.25f,0},b=p+in*2.1f+vec3{0,7.75f,0};m.cyl(a,b,.045f,.04f,7,true);m.cyl(p+vec3{0,7.75f,0},p+in*.9f+vec3{0,7.47f,0},.02f,.02f,5,false);
    m.st=S(0x20282a,M_METAL,.5f);m.X=mAt(b+in*.3f,atan2f(in.z,in.x));m.box({0,0,0},{.42f,.05f,.17f});m.st=S(0xfff0d0,M_GLOW,.5f,.6f);m.box({0,-.055f,0},{.36f,.012f,.13f});
    k.emit.push_back({6,b+in*.3f-vec3{0,.25f,0}});
    k.solid(SOL_CYL,p,{.15f,0,.15f},0,p.y-.2f,p.y+8.6f,p.y+8.6f,SF_METAL,true);
  }
  bool stairsAt(vec3 p) const {                                       // does a flight of stairs leave the deck here?
    for(auto &d:g.decks) if(!d.pon && (d.kind=="steps" || d.kind=="walk")) for(size_t i=0;i+1<d.p.size();i++) {
      const vec3 u=d.p[i+1]-d.p[i],v=p-d.p[i];const float t=sat(dot(flat(v),flat(u))/std::max(.01f,dot(flat(u),flat(u))));const vec3 x=v-u*t;
      if(len(flat(x))<d.width*.5f+.35f && fabsf(x.y)<1.7f) return true;
    }
    return false;
  }
  void poniatowski() {
    if(g.pon.size()<4) return;
    MB m=k.mb();
    const Finish grey=S(0x77797a,M_ASPHALT,.85f),con=concrete(),conDark=S(0x83847f,M_PLAIN,.92f),girderF=S(0x7e878b,M_PLAIN,.7f),iron=ironwork();
    const Finish steel=S(0x8b9698,M_METAL,.5f,0,.1f),steelDark=S(0x6b7678,M_METAL,.55f,0,.1f),rust=S(0x9a5a4c,M_PLAIN,.85f);
    const float V0=g.pon.front().s,V1=g.ponV1,B0=g.ponB0,B1=g.pon.back().s,T=.45f;
    auto P=[](const Along &q,float o,float y) {return q.c+q.n*o+vec3{0,y,0};};
    // ---- deck and railing, in short lengths ----
    for(float s=V0;s<B1-.01f;) {
      const bool bridge=s>=B0-.01f;
      float e=s+(far?10.f:3.8f);
      if(!bridge && s>=V1-.01f) {s=B0;continue;}
      e=std::min(e,bridge?B1:V1);
      const Along a=axisAt(s+.001f),b=axisAt(e-.001f);const vec3 mid=(a.c+b.c)*.5f;
      if(mine(mid.x,mid.z)) {
        const float yaw=atan2f(a.d.z,a.d.x),L=len(flat(b.c-a.c)),lip=.35f;
        m.st=grey;turned(m,P(a,-a.hw,-.07f),P(b,-b.hw,-.07f),P(b,b.hw,-.07f),P(a,a.hw,-.07f),{0,1,0});
        m.st=bridge?steelDark:S(0x5f6567,M_PLAIN,.85f);turned(m,P(a,-a.hw-lip,-T),P(b,-b.hw-lip,-T),P(b,b.hw+lip,-T),P(a,a.hw+lip,-T),{0,-1,0});
        if(!far) k.solid(SOL_WEDGE,mid,{L*.5f+.05f,0,(a.hw+b.hw)*.5f+lip},b.c.y>=a.c.y?yaw:yaw+PI,mid.y-T,std::min(a.c.y,b.c.y)-.07f,std::max(a.c.y,b.c.y)-.07f,SF_CONCRETE);
        for(float side:{-1.f,1.f}) {
          const vec3 n=a.n*side;auto E=[&](const Along &q,float o,float y) {return P(q,side*(q.hw+o),y);};
          m.st=bridge?rust:girderF;turned(m,E(a,lip,-T),E(b,lip,-T),E(b,lip,.10f),E(a,lip,.10f),n);m.st=con;turned(m,E(a,-.3f,.10f),E(b,-.3f,.10f),E(b,lip,.10f),E(a,lip,.10f),{0,1,0});turned(m,E(a,-.3f,-.05f),E(b,-.3f,-.05f),E(b,-.3f,.10f),E(a,-.3f,.10f),n*-1.f);
          const vec3 pa=E(a,.06f,0),pb=E(b,.06f,0),pm=(pa+pb)*.5f;bool open=false;
          if(!far) for(float t:{.1f,.5f,.9f}) open=open || stairsAt(lerp(pa,pb,t));
          for(auto &t:g.turrets) if(t.side==side && fabsf(t.s-(s+e)*.5f)<6.5f) open=true;           // the wall of a turret stands here
          MB f=k.facade(side>0?E(b,0,0):E(a,0,0),side>0?a.d*-1.f:a.d,n);        // x along the edge, z outwards
          if(dot(xdir(f.X,{0,0,1}),n)<0) f=k.facade(side>0?E(a,0,0):E(b,0,0),side>0?a.d:a.d*-1.f,n);
          if(!open) {                                                  // dark iron, as along the whole crossing
            f.st=iron;f.bbox({0,1.08f,.02f},{L,1.15f,.10f});f.bbox({0,.20f,.04f},{L,.25f,.08f});f.bbox({0,.86f,.045f},{L,.90f,.075f});f.bbox({-.05f,.10f,0},{.05f,1.22f,.12f});
            if(far) f.bbox({0,.5f,.05f},{L,.62f,.07f});
            else {f.bbox({L*.5f-.03f,.10f,.03f},{L*.5f+.03f,1.10f,.09f});for(float x=.13f;x<L-.05f;x+=.13f) f.bbox({x-.009f,.22f,.051f},{x+.009f,1.09f,.069f},12);for(float x=.26f;x<L-.1f;x+=.52f) for(int i=0;i<4;i++) {const float t0=TAU*i/4+PI/4;f.bbox({x+cosf(t0)*.055f-.014f,.975f+sinf(t0)*.055f-.014f,.05f},{x+cosf(t0)*.055f+.014f,.975f+sinf(t0)*.055f+.014f,.07f});}}
            if(!far) k.solid(SOL_BOX,pm,{L*.5f+.02f,0,.07f},yaw,mid.y-.4f,mid.y+1.15f,mid.y+1.15f,SF_METAL);
          }
          // the edge of the deck: a girder set back, brackets that carry the lip
          const float in=bridge?.9f:.95f;
          m.st=bridge?steel:girderF;turned(m,E(a,-in,-1.35f),E(b,-in,-1.35f),E(b,-in,-T),E(a,-in,-T),n);m.st=bridge?steelDark:conDark;turned(m,E(a,-in,-1.35f),E(b,-in,-1.35f),E(b,-in-.4f,-1.35f),E(a,-in-.4f,-1.35f),{0,-1,0});turned(m,E(a,-in-.4f,-1.35f),E(b,-in-.4f,-1.35f),E(b,-in-.4f,-T),E(a,-in-.4f,-T),n*-1.f);
          if(!far) for(float x:{L*.25f,L*.75f}) {
            f.st=bridge?steel:girderF;for(float w:{-.09f,.09f}) {if(w<0) f.quad({x+w,-1.25f,-in},{x+w,-.78f,lip-.05f},{x+w,-T,lip-.05f},{x+w,-T,-in});else f.quad({x+w,-.78f,lip-.05f},{x+w,-1.25f,-in},{x+w,-T,-in},{x+w,-T,lip-.05f});}
            f.quad({x-.09f,-1.25f,-in},{x+.09f,-1.25f,-in},{x+.09f,-.78f,lip-.05f},{x-.09f,-.78f,lip-.05f});f.quad({x-.09f,-.78f,lip-.05f},{x+.09f,-.78f,lip-.05f},{x+.09f,-T,lip-.05f},{x-.09f,-T,lip-.05f});
          }
        }
        if(!far) {m.st=bridge?steelDark:conDark;m.cyl(P(a,-a.hw+1,-.85f),P(a,a.hw-1,-.85f),.22f,.22f,5,false);      // a cross beam
          for(float o:{-3.2f,3.2f}) {MB q=k.mb();q.X=mAt((P(a,o,0)+P(b,o,0))*.5f,atan2f(a.d.z,a.d.x));q.st=S(0x9a968c,M_STONE,.85f);q.box({0,.05f,0},{L*.5f,.09f,.13f},4);}}                       // kerbs of the tram bed
      }
      s=e;
    }
    // ---- the viaduct: slender arches of reinforced concrete with posts that carry the deck, about 19 m from pier to pier ----
    auto &pier=g.ponPier;
    for(size_t i=0;i<pier.size();i++) {
      const Along a=axisAt(pier[i].s);const float t=pier[i].half,yaw=atan2f(a.d.z,a.d.x);
      const float ribs[]={-(a.hw-.75f),-4.4f,4.4f,a.hw-.75f};
      if(mine(a.c.x,a.c.z)) for(int r=0;r<4;r++) {
        const vec3 c=a.c+a.n*ribs[r];const float base=g.at(c.x,c.z),top=a.c.y-1.3f;const bool outer=r==0 || r==3;const float hz=outer?.85f:.7f,sd=r<2?-1.f:1.f;
        if(top-base<.6f) continue;
        MB q=k.mb();q.X=mAt({c.x,0,c.z},yaw);
        q.st=con;q.bbox({-t,base-1,-hz},{t,top,hz},12);q.bbox({-t*.8f,top-.05f,-hz},{t*.8f,a.c.y-T,hz},12);
        q.st=graniteOf();q.bbox({-t-.28f,base-1,-hz-.24f},{t+.28f,base+1.25f,hz+.24f},4);
        if(outer) {                                                   // a shaft in front that ends in a pedestal for the lamp
          const float z0=sd*hz,z1=sd*(hz+.42f);auto bz=[&](float x0,float x1,float y0,float y1,float a0,float a1) {q.bbox({x0,y0,std::min(a0,a1)},{x1,y1,std::max(a0,a1)});};
          q.st=con;bz(-t*.72f,t*.72f,base+1.2f,a.c.y-1.7f,z0,z1);bz(-t*.95f,t*.95f,a.c.y-1.75f,a.c.y-1.3f,z0-sd*.1f,z1+sd*.12f);bz(-t*.6f,t*.6f,a.c.y-1.3f,a.c.y+.25f,z0-sd*.1f,z1+sd*.30f);
          q.st=mould();bz(-t*.72f,t*.72f,a.c.y+.25f,a.c.y+.40f,z0-sd*.18f,z1+sd*.42f);q.st=con;bz(-.42f,.42f,a.c.y+.40f,a.c.y+1.25f,z0+sd*.02f,z1+sd*.22f);q.st=mould();bz(-.5f,.5f,a.c.y+1.25f,a.c.y+1.36f,z0-sd*.05f,z1+sd*.30f);
        }
        if(!far) k.solid(SOL_BOX,c,{t+.1f,0,hz+.1f},yaw,base-1,top,top,SF_CONCRETE);
        if(!far && r<3) {const float o=(ribs[r]+ribs[r+1])*.5f,w=(ribs[r+1]-ribs[r])*.5f;MB z=k.mb();z.X=mAt({a.c.x+a.n.x*o,0,a.c.z+a.n.z*o},yaw);z.st=conDark;z.bbox({-.35f,a.c.y-2.5f,-w},{.35f,a.c.y-1.3f,w});}
      }
      if(i+1==pier.size()) break;
      const float s0=pier[i].s+t,s1=pier[i+1].s-pier[i+1].half,span=s1-s0;if(span<1) continue;
      const Along cen=axisAt((s0+s1)*.5f);if(!mine(cen.c.x,cen.c.z)) continue;
      const float land=g.at(cen.c.x,cen.c.z),room=cen.c.y-2.35f-land,rise=std::max(1.2f,std::min(span*.42f,room-1.5f));
      const int N=far?8:18;auto yOf=[&](float f) {const float u=2*f-1;return -2.35f-rise*(1-sqrtf(std::max(0.f,1-u*u)));};
      for(int r=0;r<4;r++) {
        const bool outer=r==0 || r==3;if(far && !outer) continue;
        auto off=[&](const Along &q) {return outer?(r?1.f:-1.f)*(q.hw-.75f):r==1?-4.4f:4.4f;};const float hz=outer?.62f:.45f;
        for(int j=0;j<N;j++) {
          const float f0=.5f-.5f*cosf(PI*j/N),f1=.5f-.5f*cosf(PI*(j+1)/N);const Along a=axisAt(s0+span*f0),b=axisAt(s0+span*f1);
          auto R=[&](const Along &q,float f,float z,float up) {const float u=2*f-1;return P(q,off(q)+z,yOf(f)+up*std::max(.25f,sqrtf(std::max(0.f,1-u*u))))+q.d*(up*u*.75f);};
          m.st=con;const vec3 mid=(R(a,f0,0,0)+R(b,f1,0,0))*.5f,cc=cen.c-vec3{0,2.35f+rise,0}+cen.n*off(cen);
          for(float e:{-1.f,1.f}) turned(m,R(a,f0,e*hz,0),R(b,f1,e*hz,0),R(b,f1,e*hz,.98f),R(a,f0,e*hz,.98f),a.n*e);
          m.st=conDark;turned(m,R(a,f0,-hz,0),R(b,f1,-hz,0),R(b,f1,hz,0),R(a,f0,hz,0),cc-mid);m.st=con;turned(m,R(a,f0,-hz,.98f),R(b,f1,-hz,.98f),R(b,f1,hz,.98f),R(a,f0,hz,.98f),mid-cc+vec3{0,.01f,0});
        }
        const int posts=std::max(2,int(roundf(span/3.3f)));
        for(int j=1;j<posts;j++) {
          const float f=float(j)/posts;const Along a=axisAt(s0+span*f);const float y=yOf(f)+.75f,top=-1.3f;if(top-y<.25f) continue;
          MB q=k.mb();q.X=mAt(a.c+a.n*off(a),atan2f(a.d.z,a.d.x));q.st=con;q.bbox({-.36f,y,-hz*.8f},{.36f,top,hz*.8f},12);if(!far && top-y>1) q.bbox({-.52f,top-.32f,-hz*.95f},{.52f,top,hz*.95f},8);
        }
      }
      // ---- the shops of the Arkada centre: low glass fronts inside the arches with ivy on a mesh above them ----
      if(cen.c.x>g.arkada.x && cen.c.x<g.arkada.y) for(float side:{-1.f,1.f}) {
        const float o=cen.hw-1.9f;const vec3 n=cen.n*side,A=axisAt(s0).c+n*o,B=axisAt(s1).c+n*o,md=(A+B)*.5f;const float y0=std::min(g.at(A.x,A.z),g.at(B.x,B.z)),hs=3.1f;
        vec3 rr{n.z,0,-n.x};MB f=k.facade(dot(B-A,rr)>0?vec3{A.x,y0,A.z}:vec3{B.x,y0,B.z},rr,n);const float L=span;
        f.st=S(0x8e8b84,M_PLAIN,.9f);flatWall(f,0,L,-1,.45f);f.st=S(0x31444a,M_WINDOW,.2f);flatWall(f,.2f,L-.2f,.45f,hs-.35f);
        f.st=S(0xc9ccca,M_METAL,.5f);const int c=std::max(3,int(L/1.9f));for(int j=0;j<=c;j++) {const float x=lerp(.2f,L-.2f,float(j)/c);f.bbox({x-.05f,0,0},{x+.05f,hs-.3f,.08f},16);}f.bbox({0,hs-.4f,0},{L,hs,.14f},16);
        for(int j=0;j<14;j++) {                                        // ivy, up to the arch
          const float f0=float(j)/14,f1=float(j+1)/14,t0=cen.c.y+yOf(f0)-y0+.2f,t1=cen.c.y+yOf(f1)-y0+.2f;if(std::max(t0,t1)<hs) continue;
          f.st=S(j%3?0x39482a:0x465232,M_PLAIN,.95f);f.quad({L*f0,hs,.02f},{L*f1,hs,.02f},{L*f1,std::max(hs,t1),.02f},{L*f0,std::max(hs,t0),.02f});
          if(!far) {Rng r(int(i)*31+j);for(int z=0;z<9;z++) {const float h=lerp(hs+.2f,std::max(hs+.3f,(t0+t1)*.5f-.3f),r.f());f.st=S(r.chance(.25f)?0x7a6a4a:0x50692f,M_LEAF,.9f);MB w=k.mb();Kit::foliage(w,xform(f.X,{L*(f0+f1)*.5f+r.r(-.4f,.4f),h,.12f}),{.6f,.5f,.6f},12,r,.15f);}}
        }
        if(!far) k.solid(SOL_BOX,{md.x,0,md.z},{L*.5f,0,.15f},atan2f(cen.d.z,cen.d.x),y0-1,y0+std::min(room,8.f),y0+std::min(room,8.f),SF_CONCRETE);
      }
    }
    // ---- the bridge over the river: braced arches near the banks, plainer arches in the four spans rebuilt in 1946 ----
    static const float spans[]={32,55,68,80,68,58,58,38};
    const float gap=(B1-B0-457)/7.f;float s=B0;
    for(int i=0;i<8;i++) {
      const float s0=s,s1=s+spans[i],L=spans[i],rise=std::min(L*.105f,7.6f);const bool plain=i>=2 && i<=5;
      const int N=std::max(8,2*int(L/(far?9.f:7.f)));
      auto low=[&](float f) {const float u=2*f-1;return -2.0f-rise*u*u;};
      for(int j=0;j<N;j++) {
        const float f0=float(j)/N,f1=float(j+1)/N;const Along a=axisAt(s0+L*f0),b=axisAt(s0+L*f1);const vec3 mid=(a.c+b.c)*.5f;
        if(!mine(mid.x,mid.z)) continue;
        for(float o:{-11.f,-6.6f,-2.2f,2.2f,6.6f,11.f}) {
          const bool outer=fabsf(o)>9;if(far && !outer) continue;
          const int sub=far?1:3;
          for(int q=0;q<sub;q++) {                                    // the arched chord, a riveted box
            const float g0=lerp(f0,f1,float(q)/sub),g1=lerp(f0,f1,(q+1.f)/sub);const Along A=axisAt(s0+L*g0),B=axisAt(s0+L*g1);const float D=plain?1.05f:.62f;
            m.st=steel;for(float e:{-1.f,1.f}) turned(m,P(A,o+e*.20f,low(g0)),P(B,o+e*.20f,low(g1)),P(B,o+e*.20f,low(g1)+D),P(A,o+e*.20f,low(g0)+D),A.n*e);
            m.st=steelDark;turned(m,P(A,o-.30f,low(g0)),P(B,o-.30f,low(g1)),P(B,o+.30f,low(g1)),P(A,o+.30f,low(g0)),{0,-1,0});m.st=steel;turned(m,P(A,o-.30f,low(g0)+D),P(B,o-.30f,low(g1)+D),P(B,o+.30f,low(g1)+D),P(A,o+.30f,low(g0)+D),{0,1,0});
          }
          m.st=steel;const float D=plain?1.0f:.55f,y0=low(f0)+D,y1=low(f1)+D;
          {const vec3 A=P(a,o,-1.55f),B=P(b,o,-1.55f);const Along h=axisAt(s0+L*(f0+f1)*.5f);MB q=k.mb();q.X=mAt((A+B)*.5f,atan2f(h.d.z,h.d.x));q.st=steel;q.box({0,0,0},{len(B-A)*.5f+.02f,.17f,.18f},3);}      // the chord under the deck
          if(-1.7f-y0>.5f) {MB q=k.mb();q.X=mAt(P(a,o,0),atan2f(a.d.z,a.d.x));q.st=steel;q.bbox({-.16f,y0-.1f,-.13f},{.16f,-1.4f,.13f},12);}
          if(!plain && -1.7f-std::min(y0,y1)>.9f) {const bool left=f0<.5f;const vec3 A=left?P(a,o,-1.6f):P(a,o,y0),B=left?P(b,o,y1):P(b,o,-1.6f);m.st=steel;m.cyl(A,B,.13f,.13f,far?4:6,false);}
        }
        if(!far) {
          m.st=steelDark;const float y=low(f0)+.4f;m.cyl(P(a,-11,y),P(a,11,y),.09f,.09f,5,false);
          if(j%2==0) for(float o:{-11.f,-6.6f,-2.2f,2.2f,6.6f}) if(-1.7f-y>1) {m.cyl(P(a,o,y),P(a,o+4.4f,-1.6f),.05f,.05f,4,false);m.cyl(P(a,o+4.4f,y),P(a,o,-1.6f),.05f,.05f,4,false);}
          for(float o:{-11.f,-2.2f,6.6f}) m.cyl(P(a,o,y),P(b,o+4.4f,low(f1)+.4f),.05f,.05f,4,false);
        }
      }
      s=s1;
      if(i==7) break;
      // a pier faced with granite, rounded towards the stream on both sides
      const Along c=axisAt(s+gap*.5f);s+=gap;
      if(!mine(c.c.x,c.c.z)) continue;
      const float yaw=atan2f(c.d.z,c.d.x),h=gap*.5f,sp=c.c.y-2.2f-std::max(rise,std::min(spans[i+1]*.105f,7.6f)),bot=std::min(g.at(c.c.x,c.c.z),WATER_Y)-2,W=12.f;
      MB q=k.mb();q.X=mAt({c.c.x,0,c.c.z},yaw);const int seg=far?10:26;
      const Finish granite=S(0x7c766b,M_STONE,.9f),coping=S(0x8e887c,M_STONE,.85f);
      q.st=granite;q.bbox({-h,bot,-W},{h,sp,W},4);for(float e:{-1.f,1.f}) q.cyl({0,bot,e*W},{0,sp,e*W},h*1.06f,h,seg,false);
      q.st=coping;q.bbox({-h-.22f,sp-.35f,-W},{h+.22f,sp+.15f,W});for(float e:{-1.f,1.f}) {q.cyl({0,sp-.35f,e*W},{0,sp-.1f,e*W},h,h+.32f,seg,false);q.cyl({0,sp-.1f,e*W},{0,sp+.15f,e*W},h+.32f,h+.2f,seg,true);}
      const float hh=h*.62f;q.st=granite;q.bbox({-hh,sp+.1f,-W},{hh,c.c.y-T,W},12);for(float e:{-1.f,1.f}) {q.cyl({0,sp+.1f,e*W},{0,c.c.y-1.3f,e*W},hh+.1f,hh,seg,false);q.st=coping;q.cyl({0,c.c.y-1.3f,e*W},{0,c.c.y-.9f,e*W},hh,hh+.3f,seg,false);q.cyl({0,c.c.y-.9f,e*W},{0,c.c.y+.1f,e*W},hh+.3f,hh+.3f,seg,true);q.st=granite;}
      if(i==0 || i==1 || i==6) for(float e:{-1.f,1.f}) {               // what is left of the stone seats
        const float z=e*(W+.55f);auto bz=[&](float x0,float x1,float y0,float y1,float a0,float a1) {q.bbox({x0,y0,std::min(a0,a1)},{x1,y1,std::max(a0,a1)});};
        q.st=coping;bz(-1.5f,1.5f,c.c.y+.1f,c.c.y+1.25f,z,z+e*.5f);bz(-.85f,.85f,c.c.y+1.25f,c.c.y+1.75f,z,z+e*.45f);for(float x:{-1.2f,1.2f}) {bz(x-.32f,x+.32f,c.c.y+.1f,c.c.y+1.5f,z-e*.1f,z+e*.6f);if(!far) q.ball({x,c.c.y+1.72f,z+e*.25f},{.24f,.24f,.24f},10,7);}
        if(!far) k.solid(SOL_BOX,c.c+c.n*(z+e*.25f),{1.5f,0,.3f},yaw,c.c.y-.2f,c.c.y+1.4f,c.c.y+1.4f,SF_CONCRETE);
      }
      if(!far) {
        k.solid(SOL_BOX,c.c,{h,0,W},yaw,bot,sp+.15f,sp+.15f,SF_CONCRETE);k.solid(SOL_BOX,c.c,{hh,0,W},yaw,sp,c.c.y-T,c.c.y-T,SF_CONCRETE);
        for(float e:{-1.f,1.f}) {k.solid(SOL_CYL,c.c+c.n*(e*W),{h*1.06f,0,h*1.06f},0,bot,sp+.15f,sp+.15f,SF_CONCRETE);k.solid(SOL_CYL,c.c+c.n*(e*W),{hh,0,hh},0,sp,c.c.y,c.c.y,SF_CONCRETE);}
      }
    }
    // ---- towers, turrets, stairs beside the first abutment, lamps and the wires of the tramway ----
    for(auto &t:g.turrets) turret(t);
    for(float side:{-1.f,1.f}) {
      const Along w=axisAt(B0-5.6f),e=axisAt(B1+.0f);
      const vec3 a=w.c+w.n*(side*15.4f),b=e.c+e.d*(side>0?6.5f:5.f)+e.n*(side*15.4f);
      auto lowest=[&](vec3 c) {float y=c.y;for(float x:{-4.f,0.f,4.f}) for(float z:{-3.f,0.f,3.f}) y=std::min(y,g.at(c.x+x,c.z+z));return y;};
      if(mine(a.x,a.z)) gateTower(a,w.d*-1.f,w.n*side,lowest(a),15.2f,true);
      if(mine(b.x,b.z)) gateTower(b,e.d,e.n*side,lowest(b),15.2f,true);
      if(mine(a.x,a.z)) {                                             // the forecourt between the pavement of the bridge and the tower
        const Along q0=axisAt(B0-14.5f),q1=axisAt(B0+2.4f);
        auto F=[&](const Along &q,float o,float y) {return P(q,side*o,y);};
        m.st=S(0xaaa79e,M_PAVER,.8f);turned(m,F(q0,9.8f,-.02f),F(q1,9.8f,-.02f),F(q1,13.2f,-.02f),F(q0,13.2f,-.02f),{0,1,0});
        m.st=con;turned(m,F(q1,9.8f,-.02f),F(q1,13.2f,-.02f),F(q1,13.2f,-9.f),F(q1,9.8f,-9.f),q1.d);turned(m,F(q0,13.2f,-.02f),F(q1,13.2f,-.02f),F(q1,13.2f,-9.f),F(q0,13.2f,-9.f),q1.n*side);
        if(!far) k.solid(SOL_BOX,(F(q0,11.5f,0)+F(q1,11.5f,0))*.5f,{8.45f,0,1.7f},atan2f(q0.d.z,q0.d.x),q0.c.y-9,q0.c.y-.02f,q0.c.y-.02f,SF_CONCRETE);
        // one straight flight down to the embankment street, away from the bridge
        const Along o=axisAt(B0+1.0f);const vec3 n=o.n*side,top=o.c+n*13.1f;vec3 f=top;float run=8;
        for(int i=0;i<4;i++) {f=top+n*run;run=(o.c.y-g.at(f.x,f.z))/.66f;}
        f=top+n*run;const float y0=g.at(f.x,f.z);const float yaw=atan2f(n.z,n.x);
        if(!far) {vec3 q=f;q.y=0;steps(q,n*-1.f,run,y0+.02f,o.c.y-.02f,1.25f,S(0x9d9a92,M_STONE,.85f));}
        for(int i=0;i<7;i++) for(float z:{-1.f,1.f}) {
          const float h1=lerp(o.c.y,y0,float(i)/7);vec3 q=top+n*(run*(i+.5f)/7)+o.d*(z*1.4f);const float l=std::min(g.at(q.x,q.z),y0)-.8f;q.y=l;MB w2=k.mb();w2.X=mAt(q,yaw);w2.st=S(0x9b968b,M_STONE,.92f);w2.box({0,(h1+.95f-l)*.5f,0},{run/14+.01f,(h1+.95f-l)*.5f,.16f},4);
          w2.st=mould();w2.box({0,h1+.95f-l+.05f,0},{run/14+.02f,.05f,.22f});if(!far) k.solid(SOL_BOX,q,{run/14+.01f,0,.16f},yaw,l,h1+.95f,h1+.95f,SF_CONCRETE);
        }
      }
    }
    // lamps stand over the piers of the viaduct and at even distances on the bridge
    std::vector<float> at;for(size_t i=1;i+1<pier.size();i+=2) at.push_back(pier[i].s);const size_t onLand=at.size();for(float q=B0+14;q<B1-8;q+=33) at.push_back(q);
    for(size_t i=0;i<at.size();i++) {
      const Along a=axisAt(at[i]);if(!mine(a.c.x,a.c.z)) continue;
      const bool last=i+1==at.size() || i+1==onLand;const Along b=axisAt(last?at[i]:at[i+1]);const vec3 h{0,5.8f,0};
      vec3 tip[2];bool have[2];
      for(int z=0;z<2;z++) {
        const float e=z?1.f:-1.f;const vec3 p=a.c+a.n*(e*(a.hw+(i<onLand?.32f:-.42f)))+vec3{0,i<onLand?1.36f:.02f,0};bool busy=stairsAt(p-vec3{0,1.3f,0});for(auto &t:g.turrets) busy|=t.side==e && fabsf(t.s-at[i])<8.5f;
        have[z]=!busy;tip[z]=p+vec3{0,(i<onLand?5.4f:6.7f),0};if(!busy && !far) mast(p,a.n*-e);
      }
      if(far) continue;
      m.st=S(0x33383a,M_METAL,.5f);const vec3 L0=a.c+a.n*-1.35f+h+vec3{0,.62f,0},R0=a.c+a.n*1.35f+h+vec3{0,.62f,0};
      if(have[0]) m.cyl(tip[0],L0,.012f,.012f,3,false);m.cyl(L0,R0,.012f,.012f,3,false);if(have[1]) m.cyl(R0,tip[1],.012f,.012f,3,false);
      if(!last) for(float e:{-1.35f,1.35f}) {const vec3 A=a.c+a.n*e,B=b.c+b.n*e,md=(A+B)*.5f+h+vec3{0,.12f,0};m.cyl(A+h,B+h,.012f,.012f,3,false);m.cyl(A+h+vec3{0,.6f,0},md,.010f,.010f,3,false);m.cyl(md,B+h+vec3{0,.6f,0},.010f,.010f,3,false);}
    }
  }
