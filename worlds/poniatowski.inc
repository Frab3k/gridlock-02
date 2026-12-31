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
  // A steep hipped roof of tiles over a rectangle, with a ridge along x, a flared eave and spikes. m.X holds its place.
  void hipped(MB &m,vec3 c,float hx,float hz,float h,Finish tile,Finish green) {
    const float rx=std::max(.05f,hx-hz*.9f),e=.38f;
    auto ring=[&](float t,float y) {                                  // t from the eave (0) to the ridge (1)
      const float x=lerp(hx+e,rx,t),z=lerp(hz+e,.05f,t);return std::array<vec3,4>{c+vec3{-x,y,-z},c+vec3{x,y,-z},c+vec3{x,y,z},c+vec3{-x,y,z}};
    };
    const std::pair<float,float> prof[]={{0,0},{.22f,h*.13f},{.62f,h*.52f},{1,h}};
    m.st=tile;
    for(int i=0;i<3;i++) {
      auto a=ring(prof[i].first,prof[i].second),b=ring(prof[i+1].first,prof[i+1].second);
      for(int j=0;j<4;j++) {const vec3 out=norm((a[j]+a[(j+1)%4])*.5f-c)+vec3{0,.3f,0};turned(m,a[j],a[(j+1)%4],b[(j+1)%4],b[j],out);}
    }
    auto a=ring(0,0),b=ring(.25f,-.22f);
    m.st=S(0xa3967c,M_STONE,.85f);for(int j=0;j<4;j++) turned(m,b[j],b[(j+1)%4],a[(j+1)%4],a[j],vec3{0,-1,0});
    if(far) return;
    m.st=green;m.cyl(c+vec3{-rx,h,0},c+vec3{rx,h,0},.09f,.09f,7,true);
    for(float s:{-1.f,1.f}) {const vec3 p=c+vec3{s*rx,h,0};m.cyl(p,p+vec3{0,.5f,0},.10f,.06f,7,false);m.ball(p+vec3{0,.6f,0},{.17f,.17f,.17f},9,6);m.cyl(p+vec3{0,.7f,0},p+vec3{0,1.5f,0},.045f,.008f,6,false);}
  }
  // Polish Renaissance parapet: scrolls and pinnacles over a cornice. Facade frame, a wall of width L.
  void attica(MB &m,float L,float y,Finish stone) {
    m.st=stone;m.bbox({-.18f,y,-.35f},{L+.18f,y+.22f,.24f});m.bbox({-.08f,y-.16f,-.2f},{L+.08f,y,.12f},16);
    if(far) {m.bbox({0,y+.22f,-.2f},{L,y+.95f,.05f});return;}
    const int n=std::max(2,int(roundf(L/1.25f)));
    for(int i=0;i<n;i++) {
      const float x=L*(i+.5f)/n,w=L/n*.5f-.06f;
      m.bbox({x-w,y+.22f,-.16f},{x+w,y+.52f,.04f});m.bbox({x-w*.62f,y+.52f,-.16f},{x+w*.62f,y+.82f,.04f});m.cyl({x,y+.82f,-.16f},{x,y+.82f,.04f},w*.62f,w*.62f,12,true);
    }
    for(int i=0;i<=n;i++) {
      const float x=L*i/n;m.bbox({x-.13f,y+.22f,-.19f},{x+.13f,y+.95f,.07f});m.cyl({x,y+.95f,-.06f},{x,y+1.55f,-.06f},.12f,.02f,6,false);m.ball({x,y+1.55f,-.06f},{.07f,.07f,.07f},6,4);
    }
  }
  void course(MB &m,float L,float y,float h,float out,Finish f) {m.st=f;m.bbox({-out,y,0},{L+out,y+h,out},16);}
  // A free-standing block with four fronts: f(m, width, side) draws on each. Side 0 looks along +n.
  template<class F> void fourSides(vec3 c,vec3 d,vec3 n,float hx,float hz,F &&f) {
    const std::pair<vec3,vec2> q[]={{n,{hx,hz}},{d,{hz,hx}},{n*-1.f,{hx,hz}},{d*-1.f,{hz,hx}}};
    for(int i=0;i<4;i++) {const vec3 o=q[i].first,r{o.z,0,-o.x};MB m=k.facade(c+o*q[i].second.y-r*q[i].second.x,r,o);f(m,q[i].second.x*2,i);}
  }
  static Finish stoneOf(int i) {static const unsigned c[]={0xb7b0a0,0xa39c8d,0xc6c0b2};return S(c[i%3],M_STONE,.86f);}
  // A gate tower at the head of the bridge. c on the deck, d along the bridge towards the town, n away from the roadway.
  void gateTower(vec3 c,vec3 d,vec3 n,float land,float tall,bool wing,int seed) {
    const Finish wall=stoneOf(0),dark=stoneOf(1),light=stoneOf(2),tile=S(0x4b352d,M_ROOF,.75f),green=S(0x6d9a86,M_METAL,.6f),glass=S(0x27343a,M_WINDOW,.2f),deep=S(0x241f1b,M_PLAIN,.95f);
    const float hx=3.3f,hz=3.1f,yaw=atan2f(d.z,d.x),foot=c.y-land+1.5f;
    fourSides(c,d,n,hx,hz,[&](MB &m,float L,int side) {
      m.st=dark;flatWall(m,0,L,-foot,0);
      m.st=wall;flatWall(m,0,L,0,tall);
      course(m,L,-.05f,.55f,.16f,dark);course(m,L,5.2f,.28f,.16f,light);course(m,L,tall-5.3f,.30f,.18f,light);course(m,L,tall-.55f,.32f,.26f,light);
      if(!far) {
        for(float x:{0.f,L}) for(int i=0;i<int((tall-.8f)/.55f);i++) {const float w=i&1?.42f:.68f;m.st=i&1?dark:light;m.bbox({x>0?L-w:0,.55f+i*.55f,0},{x>0?L:w,.55f+i*.55f+.50f,.07f},16);}
        if(foot>4) for(float y=-foot+.6f;y<-.4f;y+=.62f) {m.st=S(0x8f8570,M_STONE,.9f);m.bbox({0,y,0},{L,y+.03f,.012f},16);}
      }
      arched(m,L*.5f,.5f,2.1f,2.7f,side==2 || side==1?deep:glass,light,0,.30f);                  // the gate on the ground floor
      for(float e:{-1.f,1.f}) arched(m,L*.5f+e*.78f,6.3f,.86f,8.0f,glass,light,0,.18f);           // a pair of windows
      if(!far) {m.st=light;m.bbox({L*.5f-1.6f,6.05f,0},{L*.5f+1.6f,6.28f,.24f},16);m.bbox({L*.5f-1.5f,8.95f,0},{L*.5f+1.5f,9.15f,.16f},16);}
      for(int i=-1;i<=1;i++) arched(m,L*.5f+i*1.45f,tall-4.6f,1.02f,tall-2.5f,deep,light,0,.16f); // the loggia under the roof
      if(!far) {
        for(int i=0;i<4;i++) {m.st=light;const float x=L*.5f+(i-1.5f)*1.45f;m.cyl({x,tall-4.6f,.14f},{x,tall-2.55f,.14f},.13f,.11f,10,false);m.bbox({x-.2f,tall-2.6f,.0f},{x+.2f,tall-2.42f,.32f},16);}
        m.st=light;m.bbox({.5f,tall-4.9f,0},{L-.5f,tall-4.62f,.42f},16);
        for(float x=.8f;x<L-.7f;x+=.32f) m.cyl({x,tall-4.62f,.36f},{x,tall-3.95f,.36f},.055f,.055f,6,false);
        m.bbox({.5f,tall-3.95f,.28f},{L-.5f,tall-3.82f,.44f});
        if(side==2) {                                                 // the arms of the city over the gate: a shield with the mermaid's red field
          const float y=9.9f;if(y<tall-5.6f) {m.st=light;m.box({L*.5f,y+.1f,.08f},{.75f,.72f,.08f});m.st=S(0x9d2a2a,M_PLAIN,.6f);m.box({L*.5f,y+.15f,.17f},{.42f,.45f,.02f});m.st=S(0xd9b24a,M_METAL,.35f,0,.8f);m.ball({L*.5f,y+.95f,.12f},{.32f,.22f,.12f},9,6);}
        }
      }
      attica(m,L,tall-.2f,light);
    });
    MB m=k.mb();m.X=mAt({c.x,c.y+tall-.05f,c.z},yaw);
    m.st=dark;m.box({0,.05f,0},{hx,.05f,hz},4);
    hipped(m,{0,.25f,0},hx-.25f,hz-.25f,7.2f,tile,green);
    if(!far) k.solid(SOL_BOX,c,{hx,0,hz},yaw,land-1,c.y+tall+.6f,c.y+tall+.6f,SF_CONCRETE);
    if(!wing) return;
    const float wx=3.7f,wz=2.5f;const vec3 w=c+d*(hx+wx)-n*(hz-wz);    // the lower arcade beside it
    fourSides(w,d,n,wx,wz,[&](MB &m,float L,int side) {
      if(side==3) return;                                             // stands against the tower
      m.st=dark;flatWall(m,0,L,-foot,0);m.st=wall;flatWall(m,0,L,0,5.4f);
      course(m,L,-.05f,.5f,.14f,dark);course(m,L,5.0f,.3f,.2f,light);
      const int n_=L>6?2:1;for(int i=0;i<n_;i++) arched(m,L*(i+.5f)/n_,.45f,2.0f,2.6f,side==2?deep:glass,light,0,.26f);
      if(!far && n_>1) for(float x:{.35f,L*.5f,L-.35f}) {m.st=light;m.bbox({x-.24f,.45f,0},{x+.24f,5.0f,.13f},16);m.bbox({x-.32f,4.5f,0},{x+.32f,4.75f,.2f},16);}
      attica(m,L,5.35f,light);
    });
    m.X=mAt({w.x,c.y+5.45f,w.z},yaw);hipped(m,{0,.1f,0},wx-.35f,wz-.35f,3.0f,tile,green);
    if(!far) k.solid(SOL_BOX,w,{wx,0,wz},yaw,land-1,c.y+6.2f,c.y+6.2f,SF_CONCRETE);
    (void)seed;
  }
  // A round bastion with stairs behind a gate tower: stone, with a balustrade around its terrace.
  void bastion(const House &b) {
    float land=1e9f;for(vec2 q:b.rings[0]) land=std::min(land,g.at(q.x,q.y));
    const float top=b.x<900?15.62f:14.5f;const Finish wall=stoneOf(1),light=stoneOf(2);
    MB m=k.mb();m.st=S(0xb4ae9e,M_PAVER,.8f);for(auto &p:b.tri) {face(m,p,top,true);if(!far) k.solidPoly(p,land-1,top,SF_CONCRETE);}
    for(auto &s:sidesOf(b)) {
      MB f=k.facade({s.o.x,top,s.o.z},s.r,s.n);f.st=wall;flatWall(f,0,s.L,land-1-top,0);
      f.st=light;f.bbox({0,-.35f,0},{s.L,-.05f,.16f},16);f.bbox({0,.0f,-.28f},{s.L,.16f,0});f.bbox({0,.9f,-.3f},{s.L,1.06f,.02f});
      if(far) continue;
      const int n=std::max(1,int(s.L/.32f));for(int i=0;i<n;i++) f.cyl({s.L*(i+.5f)/n,.16f,-.14f},{s.L*(i+.5f)/n,.9f,-.14f},.085f,.06f,7,false);
      k.hold(f,0,s.L,0,1.06f,0,-.28f);
    }
  }
  // A turret of the viaduct: a stone shaft from the street to the deck and an open pavilion with a steep roof on top. Four of them hold stairs.
  void turret(const OsmWorld::Turret &t) {
    if(!mine(t.c.x,t.c.y)) return;
    const Along a=axisAt(t.s);const vec3 n=a.n*t.side,d=a.d;
    const vec3 c{t.c.x,a.c.y,t.c.y};const float hx=6.6f,hz=1.75f,yaw=atan2f(d.z,d.x),land=t.land,foot=c.y-land+1.f;
    const Finish wall=stoneOf(1),light=stoneOf(2),body=stoneOf(0),tile=S(0x4b352d,M_ROOF,.75f),green=S(0x6d9a86,M_METAL,.6f),niche=S(0x8b8477,M_STONE,.92f);
    fourSides(c,d,n,hx,hz,[&](MB &m,float L,int side) {
      const bool end=side==1 || side==3,open=t.stairs && end && (side==1?1.f:-1.f)==t.end;
      if(!(t.stairs && side==2)) {
        m.st=wall;
        if(open) {                                                    // the way in from the street
          const bool low=dot(xdir(m.X,{1,0,0}),n)<0;const float a=low?.36f:L-1.70f,z=a+1.34f,h=-foot+1.f+2.45f;
          flatWall(m,0,a,-foot,-.02f);flatWall(m,z,L,-foot,-.02f);flatWall(m,a,z,h,-.02f);
          m.st=light;m.bbox({a-.16f,-foot,0},{a,h+.16f,.10f},16);m.bbox({z,-foot,0},{z+.16f,h+.16f,.10f},16);m.bbox({a,h,0},{z,h+.16f,.10f},16);
          m.st=wall;m.quad({a,-foot,-.3f},{a,-foot,0},{a,h,0},{a,h,-.3f});m.quad({z,-foot,0},{z,-foot,-.3f},{z,h,-.3f},{z,h,0});m.quad({a,h,0},{z,h,0},{z,h,-.3f},{a,h,-.3f});
          k.hold(m,0,a,-foot,-.02f,0,-.3f);k.hold(m,z,L,-foot,-.02f,0,-.3f);k.hold(m,a,z,h,-.02f,0,-.3f);
        } else {flatWall(m,0,L,-foot,-.02f);if(t.stairs) k.hold(m,0,L,-foot,-.02f,0,-.3f);}
        if(t.stairs) {
          m.st=S(0x9c9482,M_STONE,.9f);const bool low=dot(xdir(m.X,{1,0,0}),n)<0;const float a=open?low?.36f:L-1.70f:0,z=open?a+1.34f:0,h=-foot+1.f+2.45f;
          auto back=[&](float x0,float x1,float y0,float y1) {if(x1-x0>.01f) m.quad({x1,y0,-.3f},{x0,y0,-.3f},{x0,y1,-.3f},{x1,y1,-.3f});};
          if(open) {back(0,a,-foot,-.02f);back(z,L,-foot,-.02f);back(a,z,h,-.02f);} else back(0,L,-foot,-.02f);
        }
        course(m,L,-.7f,.5f,.2f,light);if(!open) course(m,L,-foot,1.6f,.12f,light);
        if(!end) {
          const float sp=std::min(-2.4f,-foot+1.6f+(foot-2)*.55f);
          for(int i=0;i<3;i++) arched(m,L*(i+.5f)/3,-foot+1.6f,2.5f,std::max(-foot+2.4f,sp),niche,light,0,.3f);
        }
      }
      // the pavilion: pillars and round arches
      const float P=.42f,H=4.1f;const int bays=end?1:3;const float w=(L-P*(bays+1))/bays,r=std::min(w*.5f,1.5f),sp=H-.55f-r;
      m.st=body;for(int i=0;i<=bays;i++) {
        const float x=i*(w+P);m.st=body;m.bbox({x,0,-P},{x+P,H,0});m.st=light;m.bbox({x-.05f,0,-P-.05f},{x+P+.05f,.35f,.06f});m.bbox({x-.05f,sp-.12f,-P-.05f},{x+P+.05f,sp+.05f,.06f});
      }
      m.st=body;
      for(int i=0;i<bays;i++) {
        const float x=P+i*(w+P)+w*.5f;const int N=far?5:10;
        for(int j=0;j<N;j++) {
          const float a0=PI-PI*j/N,a1=PI-PI*(j+1)/N,x0=x+cosf(a0)*w*.5f,x1=x+cosf(a1)*w*.5f,y0=sp+sinf(a0)*r,y1=sp+sinf(a1)*r;
          m.quad({x0,y0,0},{x1,y1,0},{x1,H,0},{x0,H,0});m.quad({x1,y1,-P},{x0,y0,-P},{x0,H,-P},{x1,H,-P});m.quad({x0,y0,-P},{x1,y1,-P},{x1,y1,0},{x0,y0,0});
        }
        const bool way=side==2 && (!t.stairs || fabsf(dot(xform(m.X,{P+i*(w+P)+w*.5f,0,0})-c,d)-t.end*4.3f)<1.5f);
        if(!far && !way) {                                            // a low wall between the pillars, but not where one comes in from the pavement
          m.st=light;m.bbox({P+i*(w+P),.95f,-P*.7f},{P+i*(w+P)+w,1.1f,-P*.1f});
          for(float q=P+i*(w+P)+.15f;q<P+i*(w+P)+w;q+=.36f) m.cyl({q,0,-P*.4f},{q,.95f,-P*.4f},.075f,.06f,7,false);
          k.hold(m,P+i*(w+P),P+i*(w+P)+w,0,1.1f,-P*.1f,-P*.7f);m.st=body;
        }
      }
      if(!far) for(int i=0;i<=bays;i++) {const float x=i*(w+P);k.hold(m,x,x+P,0,H,0,-P);}
      attica(m,L,H,light);
    });
    MB m=k.mb();m.X=mAt({c.x,c.y+4.1f,c.z},yaw);m.st=light;m.box({0,.06f,0},{hx,.06f,hz});
    hipped(m,{0,.2f,0},hx-.25f,hz-.2f,3.6f,tile,green);
    if(!t.stairs) {m.X=mAt({c.x,c.y-.2f,c.z},yaw);m.st=light;m.box({0,.09f,0},{hx,.09f,hz});}
    if(far) return;
    if(!t.stairs) k.solid(SOL_BOX,c,{hx,0,hz},yaw,land-1,c.y-.02f,c.y-.02f,SF_CONCRETE);
    else {
      const vec3 e=d*t.end;const float Y=c.y-.02f,half=(Y+land)*.5f,run=10.2f,A=5.3f;const Finish tread=S(0xa9a294,M_STONE,.8f),iron=S(0x2f3a36,M_METAL,.5f);
      const vec3 o=c+n*.72f,i=c-n*.72f;auto flat_=[&](vec3 q) {q.y=0;return q;};
      steps(flat_(o+e*A),e*-1.f,run,land+.02f,half,.70f,tread);         // up along the outside, back along the viaduct
      block(flat_(c-e*(run-A+.72f))+vec3{0,half-.24f,0},{.76f,.12f,1.44f},yaw,tread);
      steps(flat_(i-e*(run-A)),e,run,half,Y,.70f,tread);
      block(flat_(i+e*(A+.65f))+vec3{0,Y-.24f,0},{.66f,.12f,.72f},yaw,tread);block(flat_(o+e*(A-.35f))+vec3{0,Y-.24f,0},{1.66f,.12f,.72f},yaw,tread);
      block(flat_(o+e*(A+.6f))+vec3{0,land-.3f,0},{.75f,.16f,.72f},yaw,tread);
      for(int q=0;q<5;q++) {vec3 a=flat_(c-e*(run-A)+e*(run*q/5)),b=flat_(c-e*(run-A)+e*(run*(q+1)/5));a.y=lerp(half,Y,q/5.f);b.y=lerp(half,Y,(q+1)/5.f);balustrade(a,b);}
      {vec3 a=c+n*.02f+e*(A-2.f),b=a+n*1.42f;a.y=b.y=Y;balustrade(a,b);}
      MB w=k.mb();w.X=mAt({c.x-n.x*(hz-.08f),0,c.z-n.z*(hz-.08f)},yaw);w.st=S(0x9c9482,M_STONE,.9f);w.box({0,(land-1+Y-.2f)*.5f,0},{hx,(Y-.2f-land+1)*.5f,.08f});k.solid(SOL_BOX,c-n*(hz-.08f),{hx,0,.08f},yaw,land-1,Y-.05f,Y-.05f,SF_CONCRETE);
      k.bulbs.push_back(flat_(c-e*4.f)+vec3{0,half+2.4f,0});k.bulbs.push_back(flat_(c+e*4.5f)+vec3{0,land+2.3f,0});
    }
    k.solid(SOL_BOX,c,{hx,0,hz},yaw,c.y+4.1f,c.y+4.6f,c.y+4.6f,SF_CONCRETE);
    k.emit.push_back({6,c+vec3{0,3.4f,0}});
  }
  void bridgeLamp(vec3 p,vec3 in) {                                   // a cast-iron post with an arm over the pavement
    MB m=k.mb();m.st=S(0x2f3a36,M_METAL,.5f);
    m.cyl(p,p+vec3{0,.9f,0},.15f,.11f,8,false);m.cyl(p+vec3{0,.9f,0},p+vec3{0,6.6f,0},.075f,.05f,8,false);m.cyl(p+vec3{0,.9f,0},p+vec3{0,1.02f,0},.14f,.14f,10,true);
    const vec3 t=p+vec3{0,6.6f,0};vec3 q=t;
    for(int i=1;i<=6;i++) {const float w=PI*.75f*i/6;const vec3 z=t+in*(.75f*(1-cosf(w)))+vec3{0,.75f*sinf(w),0};m.cyl(q,z,.04f,.04f,6,false);q=z;}
    m.st=S(0x26302d,M_METAL,.5f);m.cyl(q-vec3{0,.05f,0},q-vec3{0,.32f,0},.07f,.27f,12,true);
    m.st=S(0xffe2b0,M_GLOW,.5f,.55f);m.ball(q-vec3{0,.38f,0},{.17f,.15f,.17f},10,6);
    k.emit.push_back({6,q-vec3{0,.5f,0}});
    k.solid(SOL_CYL,p,{.12f,0,.12f},0,p.y-.2f,p.y+6.6f,p.y+6.6f,SF_METAL,true);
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
    const Finish stone=stoneOf(0),dark=stoneOf(1),light=stoneOf(2),soffit=S(0x9d9789,M_STONE,.9f);
    const Finish steel=S(0x66766f,M_METAL,.5f,0,.2f),deepSteel=S(0x4b5854,M_METAL,.55f),grey=S(0x77797a,M_ASPHALT,.85f);
    const float V0=g.pon.front().s,V1=g.ponV1,B0=g.ponB0,B1=g.pon.back().s,T=1.15f;
    // ---- deck, cornice and parapet, in short lengths ----
    for(float s=V0;s<B1-.01f;) {
      const bool bridge=s>=B0-.01f;
      float e=s+(far?10.f:3.8f);
      if(!bridge && s>=V1-.01f) {s=B0;continue;}
      if(!bridge) e=std::min(e,V1);else e=std::min(e,B1);
      const Along a=axisAt(s+.001f),b=axisAt(e-.001f);const vec3 mid=(a.c+b.c)*.5f;
      if(mine(mid.x,mid.z)) {
        const vec3 up{0,-.07f,0},lo{0,-T,0};
        auto P=[&](const Along &q,float o,vec3 h) {return q.c+q.n*o+h;};
        m.st=grey;turned(m,P(a,-a.hw,up),P(b,-b.hw,up),P(b,b.hw,up),P(a,a.hw,up),{0,1,0});
        m.st=bridge?deepSteel:soffit;if(bridge) turned(m,P(a,-a.hw,lo),P(b,-b.hw,lo),P(b,b.hw,lo),P(a,a.hw,lo),{0,-1,0});
        const float yaw=atan2f(a.d.z,a.d.x),L=len(flat(b.c-a.c));
        if(!far) k.solid(SOL_WEDGE,mid,{L*.5f+.05f,0,(a.hw+b.hw)*.5f},b.c.y>=a.c.y?yaw:yaw+PI,mid.y-T,std::min(a.c.y,b.c.y)-.07f,std::max(a.c.y,b.c.y)-.07f,SF_CONCRETE);
        for(float side:{-1.f,1.f}) {
          const vec3 n=a.n*side;
          auto E=[&](const Along &q,float o,float y) {return q.c+q.n*(side*(q.hw+o))+vec3{0,y,0};};
          m.st=bridge?steel:stone;turned(m,E(a,0,-T),E(b,0,-T),E(b,0,.0f),E(a,0,.0f),n);
          // the parapet, open where stairs go down
          const vec3 pa=E(a,-.18f,0),pb=E(b,-.18f,0),pm=(pa+pb)*.5f;
          bool open=false;
          if(!far) for(float t:{.1f,.5f,.9f}) open=open || stairsAt(lerp(pa,pb,t));
          for(auto &t:g.turrets) if(t.side==side && fabsf(t.s-(s+e)*.5f)<8.6f) open=true;           // the pavilion is open towards the pavement
          MB f=k.facade(side>0?E(b,0,0):E(a,0,0),side>0?a.d*-1.f:a.d,n);        // x along the edge, z outwards
          if(dot(xdir(f.X,{0,0,1}),n)<0) f=k.facade(side>0?E(a,0,0):E(b,0,0),side>0?a.d:a.d*-1.f,n);
          const float slope=(xform(f.X,{0,0,0}).y==E(a,0,0).y)?(b.c.y-a.c.y):(a.c.y-b.c.y);(void)slope;
          if(!bridge) {
            f.st=light;f.bbox({0,-.28f,0},{L,.02f,.30f},16);f.bbox({0,-.42f,0},{L,-.28f,.18f},16);
            if(!far) {f.st=dark;for(float x=.48f;x<L;x+=.95f) {f.bbox({x-.13f,-.86f,0},{x+.13f,-.42f,.24f},16);f.bbox({x-.10f,-1.08f,0},{x+.10f,-.86f,.12f},16);}}
            if(!open) {
              f.st=light;f.bbox({0,.02f,-.30f},{L,.20f,-.04f});f.bbox({0,.92f,-.32f},{L,1.10f,-.02f});
              f.st=stone;f.bbox({-.24f,.02f,-.36f},{.24f,1.18f,.02f});f.st=light;f.bbox({-.30f,1.18f,-.42f},{.30f,1.30f,.08f});
              if(far) {f.st=dark;f.bbox({0,.2f,-.2f},{L,.92f,-.14f});}
              else {f.st=stone;for(float x=.42f;x<L-.25f;x+=.30f) {f.cyl({x,.2f,-.17f},{x,.48f,-.17f},.055f,.095f,7,false);f.cyl({x,.48f,-.17f},{x,.92f,-.17f},.095f,.05f,7,false);}}
            }
          } else {                                                      // the plain steel railing of 1946
            f.st=steel;f.bbox({0,-.95f,0},{L,-.80f,.12f},16);f.bbox({0,-.10f,0},{L,.04f,.16f},16);
            if(!open) {
              f.st=deepSteel;f.bbox({0,1.06f,-.22f},{L,1.14f,-.12f});f.bbox({0,.14f,-.19f},{L,.18f,-.15f});f.bbox({0,0,-.23f},{.10f,1.10f,-.11f});f.bbox({L*.5f-.04f,0,-.21f},{L*.5f+.04f,1.10f,-.13f});
              if(far) f.bbox({0,.55f,-.18f},{L,.62f,-.16f});else for(float x=.14f;x<L;x+=.145f) f.bbox({x-.010f,.16f,-.18f},{x+.010f,1.07f,-.16f},12);
            }
            if(!far) for(float x:{0.f,L*.5f}) {f.st=steel;f.bbox({x-.05f,-T,0},{x+.05f,-.1f,.09f},16);}
          }
          if(!far && !open) k.solid(SOL_BOX,pm,{L*.5f+.02f,0,.13f},yaw,mid.y-.4f,mid.y+1.12f,mid.y+1.12f,bridge?SF_METAL:SF_CONCRETE);
        }
      }
      s=e;
    }
    // ---- the viaduct: arches of reinforced concrete, about 19 m from pier to pier ----
    auto &pier=g.ponPier;
    for(size_t i=0;i<pier.size();i++) {
      const Along a=axisAt(pier[i].s);const float t=pier[i].half,H=a.hw-.25f;
      if(mine(a.c.x,a.c.z)) for(float side:{-1.f,1.f}) {
        const vec3 c=a.c+a.n*(side*(H+2.0f)*.5f);const float half=(H-2.0f)*.5f,yaw=atan2f(a.d.z,a.d.x);
        float base=1e9f;for(float o:{-half,0.f,half}) {const vec3 q=c+a.n*o;base=std::min(base,std::max(g.at(q.x,q.z),g.ponRoof(q.x,q.z)));}
        MB q=k.mb();q.X=mAt({c.x,0,c.z},yaw);
        const float top=a.c.y-T;if(top-base<.5f) continue;
        q.st=soffit;q.bbox({-t,base-1,-half},{t,top,half},12);
        q.st=dark;q.bbox({-t-.14f,base-1,-half-.05f},{t+.14f,std::min(top,base+1.1f),half+.12f},4);
        // a pilaster on the face of the viaduct, up to the cornice
        const float zf=side*half+side*.25f;
        q.st=stone;q.bbox({-t*.72f,base-1,std::min(zf,zf+side*.32f)},{t*.72f,a.c.y-.42f,std::max(zf,zf+side*.32f)});
        if(!far) {
          q.st=light;q.bbox({-t*.86f,a.c.y-1.55f,std::min(zf,zf+side*.44f)},{t*.86f,a.c.y-1.25f,std::max(zf,zf+side*.44f)});
          for(float y=base+1.6f;y<top-1.2f;y+=.78f) {q.st=dark;q.bbox({-t*.72f-.01f,y,std::min(zf,zf+side*.335f)},{t*.72f+.01f,y+.045f,std::max(zf,zf+side*.335f)});}
          k.solid(SOL_BOX,c,{t,0,half+.1f},yaw,base-1,top,top,SF_CONCRETE);
        }
      }
      // a small arch that joins the two halves of the pier
      if(mine(a.c.x,a.c.z)) {MB q=k.mb();q.X=mAt({a.c.x,0,a.c.z},atan2f(a.d.z,a.d.x));q.st=soffit;q.bbox({-t,a.c.y-T-2.2f,-2.05f},{t,a.c.y-T,2.05f},8);}
      if(i+1==pier.size()) break;
      const float s0=pier[i].s+t,s1=pier[i+1].s-pier[i+1].half,span=s1-s0;if(span<1) continue;
      const Along cen=axisAt((s0+s1)*.5f);
      const float land=g.at(cen.c.x,cen.c.z),room=cen.c.y-T-.25f-land,rise=std::max(1.4f,std::min(std::min(span*.36f,room-4.9f),7.f));
      const int N=far?8:18;
      auto yOf=[&](float f) {const float u=2*f-1;return -T-.25f-rise*(1-sqrtf(std::max(0.f,1-u*u)));};
      for(int j=0;j<N;j++) {
        const float f0=.5f-.5f*cosf(PI*j/N),f1=.5f-.5f*cosf(PI*(j+1)/N);
        const Along a=axisAt(s0+span*f0),b=axisAt(s0+span*f1);const vec3 mid=(a.c+b.c)*.5f;
        if(!mine(mid.x,mid.z)) continue;
        const float y0=yOf(f0),y1=yOf(f1);
        auto P=[&](const Along &q,float o,float y) {return q.c+q.n*o+vec3{0,y,0};};
        m.st=soffit;turned(m,P(a,-a.hw,y0),P(b,-b.hw,y1),P(b,b.hw,y1),P(a,a.hw,y0),(cen.c-vec3{0,T+rise,0})-(mid+vec3{0,(y0+y1)*.5f,0}));
        for(float e:{-1.f,1.f}) {
          m.st=stone;turned(m,P(a,e*a.hw,y0),P(b,e*b.hw,y1),P(b,e*b.hw,-T+.01f),P(a,e*a.hw,-T+.01f),a.n*e);
          if(far) continue;
          const float w=.55f,o=.10f;m.st=light;                         // the ring of the arch
          auto R=[&](const Along &q,float y,float f,float up) {const float u=2*f-1;return P(q,e*(q.hw+o),y+up*std::max(.35f,sqrtf(std::max(0.f,1-u*u))))+q.d*(up*u*.8f);};
          turned(m,R(a,y0,f0,0),R(b,y1,f1,0),R(b,y1,f1,w),R(a,y0,f0,w),a.n*e);
          turned(m,R(a,y0,f0,w),R(b,y1,f1,w),R(b,y1,f1,w)-b.n*(e*o),R(a,y0,f0,w)-a.n*(e*o),{0,1,0});
        }
      }
      if(!far && mine(cen.c.x,cen.c.z)) for(float e:{-1.f,1.f}) {        // key stone
        MB q=k.mb();q.X=mAt(cen.c+cen.n*(e*(cen.hw+.12f)),atan2f(cen.d.z,cen.d.x));q.st=light;q.bbox({-.32f,-T-.32f,-.14f},{.32f,-.42f,.14f});
      }
    }
    // ---- the bridge over the river ----
    static const float spans[]={32,55,68,80,68,58,58,38};
    const float gap=(B1-B0-457)/7.f;float s=B0;
    for(int i=0;i<8;i++) {
      const float s0=s,s1=s+spans[i],L=spans[i],rise=L*.082f;const bool girder=i>=2 && i<=5;
      const int N=far?10:std::max(10,int(L/3.2f));
      auto low=[&](float f) {const float u=2*f-1;return -T-.95f-rise*u*u;};
      for(int j=0;j<N;j++) {
        const float f0=float(j)/N,f1=float(j+1)/N;const Along a=axisAt(s0+L*f0),b=axisAt(s0+L*f1);const vec3 mid=(a.c+b.c)*.5f;
        if(!mine(mid.x,mid.z)) continue;
        const float y0=low(f0),y1=low(f1);
        for(float o:{-10.6f,-3.6f,3.6f,10.6f}) {
          const bool outer=fabsf(o)>9;if(far && !outer) continue;
          auto P=[&](const Along &q,float z,float y) {return q.c+q.n*(o+z)+vec3{0,y,0};};
          m.st=steel;
          for(float e:{-1.f,1.f}) {
            const vec3 n=a.n*e;const float z=e*.14f;
            if(girder) turned(m,P(a,z,y0),P(b,z,y1),P(b,z,-T),P(a,z,-T),n);
            else {turned(m,P(a,z,y0),P(b,z,y1),P(b,z,y1+.95f),P(a,z,y0+.95f),n);turned(m,P(a,z,-T-.5f),P(b,z,-T-.5f),P(b,z,-T),P(a,z,-T),n);}
          }
          m.st=deepSteel;turned(m,P(a,-.36f,y0),P(b,-.36f,y1),P(b,.36f,y1),P(a,.36f,y0),{0,-1,0});turned(m,P(a,-.36f,y0+.06f),P(b,-.36f,y1+.06f),P(b,.36f,y1+.06f),P(a,.36f,y0+.06f),{0,1,0});
          if(!girder) {
            turned(m,P(a,-.30f,y0+.95f),P(b,-.30f,y1+.95f),P(b,.30f,y1+.95f),P(a,.30f,y0+.95f),{0,1,0});
            if(-T-.5f>y0+1.1f) {m.st=steel;m.cyl(P(a,0,y0+.95f),P(a,0,-T-.45f),.17f,.17f,far?4:8,false);}       // posts between the arch and the deck
          } else if(!far && outer) {                                    // stiffeners, with a longitudinal rib
            const float e=o>0?1.f:-1.f;MB q=k.mb();q.X=mAt(a.c+a.n*(o+e*.14f),atan2f(a.d.z,a.d.x));q.st=deepSteel;q.bbox({-.05f,y0,std::min(0.f,e*.16f)},{.05f,-T,std::max(0.f,e*.16f)});
          }
        }
        if(!far && j%2==0) {                                           // cross girders and bracing
          m.st=deepSteel;const float y=low(f0)+.5f;
          for(float o:{-10.6f,-3.6f,3.6f}) {const vec3 A=a.c+a.n*o,B=a.c+a.n*(o+7.f);
            m.cyl(A+vec3{0,y,0},B+vec3{0,y,0},.09f,.09f,5,false);m.cyl(A+vec3{0,-T-.25f,0},B+vec3{0,-T-.25f,0},.14f,.14f,5,false);
            if(-T-.4f>y+.9f) {m.cyl(A+vec3{0,y,0},B+vec3{0,-T-.3f,0},.06f,.06f,4,false);m.cyl(B+vec3{0,y,0},A+vec3{0,-T-.3f,0},.06f,.06f,4,false);}
          }
        }
      }
      s=s1;
      if(i==7) break;
      // a pier faced with granite, rounded towards the stream on both sides
      const Along c=axisAt(s+gap*.5f);s+=gap;
      if(!mine(c.c.x,c.c.z)) continue;
      const float yaw=atan2f(c.d.z,c.d.x),h=gap*.5f,sp=std::min(c.c.y-T-.95f-std::max(rise,(i<7?spans[i+1]:0)*.082f)-.2f,c.c.y-3.f),bot=std::min(g.at(c.c.x,c.c.z),WATER_Y)-2;
      MB q=k.mb();q.X=mAt({c.c.x,0,c.c.z},yaw);const float W=11.6f;
      const Finish granite=S(0xa69e90,M_STONE,.88f),coping=S(0xc4bba8,M_STONE,.82f);
      q.st=granite;q.bbox({-h,bot,-W},{h,sp,W},4);for(float e:{-1.f,1.f}) q.cyl({0,bot,e*W},{0,sp,e*W},h*1.06f,h,far?10:22,false);
      q.st=coping;q.bbox({-h-.2f,sp-.1f,-W},{h+.2f,sp+.45f,W});for(float e:{-1.f,1.f}) {q.cyl({0,sp-.1f,e*W},{0,sp+.45f,e*W},h+.2f,h+.2f,far?10:22,true);q.cyl({0,sp+.45f,e*W},{0,sp+1.7f,e*W},h,.3f,far?10:22,false);}
      q.st=granite;q.bbox({-h*.78f,sp+.4f,-W-.2f},{h*.78f,c.c.y-T,W+.2f},12);
      q.st=coping;for(float e:{-1.f,1.f}) {q.bbox({-h*.55f,sp+.4f,std::min(e*W,e*(W+.95f))},{h*.55f,c.c.y-.1f,std::max(e*W,e*(W+.95f))});q.bbox({-h*.62f,c.c.y-.75f,std::min(e*W,e*(W+1.12f))},{h*.62f,c.c.y-.35f,std::max(e*W,e*(W+1.12f))});}
      if(!far) {
        for(float y=std::max(bot+2,WATER_Y-.4f);y<sp-.4f;y+=.85f) {q.st=S(0x827b6e,M_STONE,.92f);q.bbox({-h-.012f,y,-W},{h+.012f,y+.05f,W},12);for(float e:{-1.f,1.f}) q.cyl({0,y,e*W},{0,y+.05f,e*W},h*1.06f+.01f,h*1.06f+.01f,22,false);}
        k.solid(SOL_BOX,c.c,{h,0,W},yaw,bot,sp+.45f,sp+.45f,SF_CONCRETE);k.solid(SOL_BOX,c.c,{h*.78f,0,W+.2f},yaw,sp,c.c.y-T,c.c.y-T,SF_CONCRETE);
        for(float e:{-1.f,1.f}) k.solid(SOL_CYL,c.c+c.n*(e*W),{h*1.06f,0,h*1.06f},0,bot,sp+.45f,sp+.45f,SF_CONCRETE);
      }
    }
    // ---- towers, turrets, lamps and the wires of the tramway ----
    for(auto &t:g.turrets) turret(t);
    for(float side:{-1.f,1.f}) {
      const Along w=axisAt(B0-6.8f),e=axisAt(B1+.0f);
      const vec3 a=w.c+w.n*(side*16.0f),b=e.c+e.d*(side>0?6.5f:5.f)+e.n*(side*16.2f);
      auto lowest=[&](vec3 c) {float y=c.y;for(float x:{-5.f,0.f,5.f}) for(float z:{-3.f,0.f,3.f}) y=std::min(y,g.at(c.x+x,c.z+z));return y;};
      if(mine(a.x,a.z)) gateTower(a,w.d*-1.f,w.n*side,lowest(a),15.6f,true,int(side)+2);
      if(mine(b.x,b.z)) {
        gateTower(b,e.d,e.n*side,lowest(b),10.8f,false,int(side)+5);                                  // rebuilt in 1985-90, lower ones on the Praga side
        MB q=k.mb();q.X=mAt(b-e.n*(side*3.35f)-vec3{0,.6f,0},atan2f(e.d.z,e.d.x));q.st=light;q.box({0,.28f,0},{3.3f,.28f,1.1f});       // from the pavement to its gate
        if(!far) k.solid(SOL_BOX,b-e.n*(side*3.35f),{3.3f,0,1.1f},atan2f(e.d.z,e.d.x),b.y-.8f,b.y-.04f,b.y-.04f,SF_CONCRETE);
      }
      if(mine(a.x,a.z)) {                                             // the forecourt between the pavement of the bridge and the tower
        const Along q0=axisAt(B0-14.5f),q1=axisAt(B0+.2f);const vec3 u{0,-.02f,0},v{0,-3.f,0};
        auto P=[&](const Along &q,float o,vec3 h) {return q.c+q.n*(side*o)+h;};
        m.st=S(0xb4ae9e,M_PAVER,.8f);turned(m,P(q0,9.8f,u),P(q1,9.8f,u),P(q1,13.2f,u),P(q0,13.2f,u),{0,1,0});
        m.st=stone;turned(m,P(q1,9.8f,u),P(q1,13.2f,u),P(q1,13.2f,v),P(q1,9.8f,v),q1.d);turned(m,P(q0,13.2f,u),P(q1,13.2f,u),P(q1,13.2f,v),P(q0,13.2f,v),q1.n*side);
        if(!far) k.solid(SOL_BOX,(P(q0,11.5f,{0,0,0})+P(q1,11.5f,{0,0,0}))*.5f,{7.35f,0,1.7f},atan2f(q0.d.z,q0.d.x),q0.c.y-3,q0.c.y-.02f,q0.c.y-.02f,SF_CONCRETE);
      }
    }
    if(!far) for(int part=0;part<2;part++) {
      const float s0=part?B0+12:V0+10,s1=part?B1-8:V1-6;int i=0;
      for(float q=s0;q<s1;q+=32,i++) {
        const Along a=axisAt(q),b=axisAt(std::min(q+32,s1));
        if(!mine(a.c.x,a.c.z)) continue;
        for(float e:{-1.f,1.f}) {
          const vec3 p=a.c+a.n*(e*(a.hw-.55f));bool busy=stairsAt(p);for(auto &t:g.turrets) busy|=t.side==e && fabsf(t.s-q)<8;
          if(!busy) bridgeLamp(p,a.n*-e);
          const vec3 r=a.c+a.n*(e*3.28f);m.st=S(0x3a4442,M_METAL,.5f);m.cyl(r-vec3{0,.05f,0},r+vec3{0,7.2f,0},.09f,.07f,8,true);m.cyl(r+vec3{0,6.3f,0},r+vec3{0,5.95f,0}-a.n*(e*2.2f),.035f,.035f,5,false);
          k.solid(SOL_CYL,r,{.1f,0,.1f},0,r.y-.2f,r.y+7.2f,r.y+7.2f,SF_METAL,true);
          m.st=S(0x3b3027,M_METAL,.5f);const vec3 h{0,5.8f,0},A=a.c+a.n*(e*1.35f),B=b.c+b.n*(e*1.35f);m.cyl(A+h,B+h,.012f,.012f,3,false);m.cyl(A+h+vec3{0,1.f,0},(A+B)*.5f+h+vec3{0,.35f,0},.010f,.010f,3,false);m.cyl((A+B)*.5f+h+vec3{0,.35f,0},B+h+vec3{0,1.f,0},.010f,.010f,3,false);
        }
      }
    }
  }
