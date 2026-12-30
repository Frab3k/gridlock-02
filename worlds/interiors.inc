  // Buildings that can be entered. Included inside Kit::OsmTile. The plans come from tools/interiors.py.
  using House=OsmWorld::House;
  using Plan=OsmWorld::Plan;
  struct Hole { float u0,u1,v0,v1; bool door; };
  static constexpr float WALL=.3f, SLAB=.26f, NICHE=.13f;                // NICHE: from the face of the wall to the glass
  static vec3 on(vec2 p,float y) {return {p.x,y,p.y};}
  void face(MB &m,const Poly &p,float y,bool up) {
    const bool rev=(polyArea(p)>0)==up;
    uint32_t first=0;
    for(size_t i=0;i<p.size();i++) {
      vec2 q=p[rev?p.size()-1-i:i];
      uint32_t v=m.vert({q.x,y,q.y},{0,up?1.f:-1.f,0},q);
      if(!i) first=v;
    }
    for(uint32_t i=1;i+1<p.size();i++) m.tri(first,first+i,first+i+1);
  }
  void slabs(MB &m,const std::vector<Poly> &ps,float y,Finish top,Finish under) {
    m.st=top;for(auto &p:ps) face(m,p,y,true);
    m.st=under;
    for(auto &p:ps) {
      face(m,p,y-SLAB,false);
      const bool rev=polyArea(p)<0;
      for(size_t i=0;i<p.size();i++) {
        vec2 a=p[i],b=p[(i+1)%p.size()];
        if(rev) std::swap(a,b);
        m.quad(on(b,y-SLAB),on(a,y-SLAB),on(a,y),on(b,y));
      }
      k.solidPoly(p,y-SLAB,y,SF_CONCRETE);
    }
  }
  void block(vec3 c,vec3 h,float yaw,Finish s,bool hit=true,int skip=0) {        // c: middle of the underside
    MB m=k.mb();m.X=mAt(c,yaw);m.st=s;
    m.box({0,h.y,0},h,skip);
    if(hit) k.solid(SOL_BOX,c,{h.x,0,h.z},yaw,c.y,c.y+2*h.y,c.y+2*h.y,SF_CONCRETE,h.y<1.2f);
  }
  void slope(vec3 a,vec3 dir,float run,float y0,float y1,float half) {             // walkable flight, thin enough to pass below
    const int n=std::max(1,int(ceilf(run/.8f)));
    for(int i=0;i<n;i++) {
      float ya=lerp(y0,y1,float(i)/n),yb=lerp(y0,y1,float(i+1)/n);
      vec3 c=a+dir*(run*(i+.5f)/n);
      k.solid(SOL_WEDGE,c,{run*.5f/n+.02f,0,half},atan2f(dir.z,dir.x),ya-.22f,ya,yb,SF_CONCRETE);
    }
  }
  void steps(vec3 a,vec3 dir,float run,float y0,float y1,float half,Finish s) {
    const int n=std::max(2,int(roundf(fabsf(y1-y0)/.17f)));
    MB m=k.mb();m.st=s;
    for(int i=0;i<n;i++) {
      vec3 c=a+dir*(run*(i+.5f)/n);
      float top=lerp(y0,y1,(i+1.f)/n);
      m.X=mAt({c.x,0,c.z},atan2f(dir.z,dir.x));
      m.box({0,top-.13f,0},{run*.5f/n+.015f,.13f,half});
    }
    slope(a,dir,run,y0,y1,half);
  }
  // A strip of outer wall with openings. m is a facade frame: x along the wall, y up, z outward.
  void strip(MB &m,float L,float v0,float v1,std::vector<Hole> hs,Finish outer,Finish inner,Finish frame,unsigned glass,bool flush=false) {   // flush: the panes lie in the face of the wall
    std::sort(hs.begin(),hs.end(),[](const Hole &a,const Hole &b){return a.u0<b.u0;});
    auto panel=[&](float a,float b,float c,float d) {
      if(b-a<.005f || d-c<.005f) return;
      m.st=outer;m.quad({a,c,0},{b,c,0},{b,d,0},{a,d,0});
      if(!far) {m.st=inner;m.quad({b,c,-WALL},{a,c,-WALL},{a,d,-WALL},{b,d,-WALL});}
    };
    float at=0;
    for(auto &h:hs) {
      panel(at,h.u0,v0,v1);panel(h.u0,h.u1,v0,h.v0);panel(h.u0,h.u1,h.v1,v1);
      at=h.u1;
      const float d=far?-.12f:-WALL;
      m.st=frame;
      m.quad({h.u0,h.v0,0},{h.u0,h.v0,d},{h.u0,h.v1,d},{h.u0,h.v1,0});
      m.quad({h.u1,h.v0,d},{h.u1,h.v0,0},{h.u1,h.v1,0},{h.u1,h.v1,d});
      m.quad({h.u0,h.v0,0},{h.u1,h.v0,0},{h.u1,h.v0,d},{h.u0,h.v0,d});
      m.quad({h.u0,h.v1,d},{h.u1,h.v1,d},{h.u1,h.v1,0},{h.u0,h.v1,0});
      if(h.door) continue;
      if(!far && !flush) {                                          // sill, lintel and jambs; the sill is as deep as a foot is long
        const Finish trim=S(outer.col*.80f+vec3{.06f,.055f,.05f},M_STONE,.85f);
        const bool head=h.v1<v1-.02f && h.v1-h.v0>.6f;
        if(h.v0>v0+.12f) k.ledge(m,h.u0-.10f,h.u1+.10f,h.v0-.11f,h.v0,.19f,trim,-NICHE);
        if(head) k.ledge(m,h.u0-.10f,h.u1+.10f,h.v1,h.v1+.15f,.11f,trim);
        m.st=trim;for(float e:{h.u0-.09f,h.u1}) m.bbox({e,h.v0,0},{e+.09f,h.v1,.05f},16);
        for(float e:{h.u0-.125f,h.u1+.09f}) m.bbox({e,h.v0,0},{e+.035f,h.v1,.026f},16);      // an outer step on the moulding
        if(head) {                                                   // key stone, and a small cornice over the lintel
          const float c=(h.u0+h.u1)*.5f;m.bbox({c-.09f,h.v1-.015f,0},{c+.09f,h.v1+.19f,.135f},16);
          m.bbox({h.u0-.15f,h.v1+.15f,0},{h.u1+.15f,h.v1+.185f,.15f},16);
        }
        if(h.v0>v0+.35f) for(float e:{h.u0+.02f,h.u1-.12f}) {m.bbox({e,h.v0-.24f,0},{e+.10f,h.v0-.11f,.12f},16);m.bbox({e+.015f,h.v0-.30f,0},{e+.085f,h.v0-.24f,.07f},16);}      // brackets under the sill
        m.st=S(0xb8b4aa,M_METAL,.35f,0,.8f);m.box({(h.u0+h.u1)*.5f+.05f,(h.v0+h.v1)*.5f,-.13f-.045f},{.012f,.055f,.012f});      // the handle inside
        m.st=frame;
      }
      if(far) {m.st=S(glass,M_WINDOW,.2f);m.quad({h.u0,h.v0,d},{h.u1,h.v0,d},{h.u1,h.v1,d},{h.u0,h.v1,d});}
      else {MB g2(&k.glass);g2.X=m.X;g2.st=S(glass,M_PANE,.06f);const float z=flush?-.015f:-.13f;g2.quad({h.u0,h.v0,z},{h.u1,h.v0,z},{h.u1,h.v1,z},{h.u0,h.v1,z});}
      m.st=frame;
      const float w=h.u1-h.u0,t=h.v1-h.v0;
      const int nx=std::max(1,int(roundf(w/1.15f))),ny=t>3?int(roundf(t/1.5f)):1;
      const float zz=flush?-.03f:far?-.09f:-.13f;
      for(int i=0;i<=nx;i++) m.box({lerp(h.u0+.03f,h.u1-.03f,float(i)/nx),(h.v0+h.v1)*.5f,zz},{.03f,t*.5f,.035f},12);
      for(int i=0;i<=ny;i++) m.box({(h.u0+h.u1)*.5f,lerp(h.v0+.03f,h.v1-.03f,float(i)/ny),zz},{w*.5f,.03f,.035f},3);
    }
    panel(at,L,v0,v1);
  }
  struct Side { vec3 o,r,n; float L; bool outer; };
  std::vector<Side> sidesOf(const House &b) {
    std::vector<Side> v;
    for(size_t r=0;r<b.rings.size();r++) {
      auto &q=b.rings[r];
      float side=(polyArea(q)>0?1.f:-1.f)*(r?-1.f:1.f);
      for(size_t i=0;i<q.size();i++) {
        vec2 a=q[i],c=q[(i+1)%q.size()],d=c-a;
        float L=len(d);
        if(L<.05f) continue;
        vec3 n=vec3{d.y,0,-d.x}*(side/L),right{n.z,0,-n.x};
        v.push_back({on(d.x*right.x+d.y*right.z>0?a:c,0),right,n,L,!r});
      }
    }
    return v;
  }
  // Collision of the outer NICHE of a wall: solid between the windows, so that every reveal is a real recess one can stand in.
  void skin(const Side &s,float y,float v0,float v1,std::vector<Hole> hs) {
    if(far) return;
    const float yaw=atan2f(s.r.z,s.r.x);
    std::sort(hs.begin(),hs.end(),[](const Hole &a,const Hole &b){return a.u0<b.u0;});
    auto put=[&](float a,float b,float c,float d) {
      if(b-a>.02f && d-c>.02f) k.solid(SOL_BOX,s.o+s.r*((a+b)*.5f)-s.n*(NICHE*.5f),{(b-a)*.5f,0,NICHE*.5f},yaw,y+c,y+d,y+d,SF_BRICK);
    };
    float lo=v1,hi=v0,at=0;
    for(auto &h:hs) if(!h.door) lo=std::min(lo,h.v0),hi=std::max(hi,h.v1);
    if(lo>=hi) lo=hi=v1;
    auto band=[&](float c,float d) {                                  // a course along the wall, broken by the doors
      float u=0;
      for(auto &h:hs) if(h.door && h.v0<d && h.v1>c) {put(u,h.u0,c,d);put(h.u0,h.u1,std::max(c,h.v1),d);u=h.u1;}
      put(u,s.L,c,d);
    };
    band(v0,lo);band(hi,v1);
    for(auto &h:hs) {
      put(at,h.u0,lo,hi);
      if(!h.door) {put(h.u0,h.u1,lo,h.v0);put(h.u0,h.u1,h.v1,hi);}
      else put(h.u0,h.u1,std::max(lo,h.v1),hi);
      at=h.u1;
    }
    put(at,s.L,lo,hi);
  }
  // Is there room for a balcony, or does another house stand there?
  bool openAir(vec2 q) const {
    for(auto &b:g.houses) {
      if(q.x<b.lo.x || q.x>b.hi.x || q.y<b.lo.y || q.y>b.hi.y) continue;
      bool in=false;
      for(auto &r:b.rings) for(size_t i=0,j=r.size()-1;i<r.size();j=i++)
        if((r[i].y>q.y)!=(r[j].y>q.y) && q.x<(r[j].x-r[i].x)*(q.y-r[i].y)/(r[j].y-r[i].y)+r[i].x) in=!in;
      if(in) return false;
    }
    return true;
  }
  static constexpr float BALCONY=1.15f;
  void balcony(MB &m,float x0,float x1,float y,bool solidFront,Finish slab,Finish iron,unsigned front) {
    const float D=BALCONY,H=1.06f,e=D-.15f;                          // the railing stands back, so that fingers and toes find the edge of the slab
    m.st=slab;m.bbox({x0,y-.16f,0},{x1,y,D},16);
    if(far) {m.st=solidFront?S(front,M_PLAIN,.7f):iron;m.quad({x0+.1f,y,e},{x1-.1f,y,e},{x1-.1f,y+(solidFront?H:.12f),e},{x0+.1f,y+(solidFront?H:.12f),e});return;}
    k.hold(m,x0,x1,y-.16f,y,D);
    m.st=iron;
    m.bbox({x0+.10f,y+H-.05f,e-.03f},{x1-.10f,y+H,e+.03f});
    for(float x:{x0+.10f,x1-.16f}) m.bbox({x,y+H-.05f,0},{x+.06f,y+H,e},16);
    if(solidFront) {
      m.st=S(front,M_PLAIN,.7f);m.bbox({x0+.12f,y+.08f,e-.015f},{x1-.12f,y+H-.08f,e+.015f});
      for(float x:{x0+.115f,x1-.145f}) m.bbox({x,y+.08f,.02f},{x+.03f,y+H-.08f,e});
    } else {
      const int n=std::max(4,int((x1-x0)/.14f));
      for(int i=0;i<=n;i++) {float x=lerp(x0+.12f,x1-.12f,float(i)/n);m.bbox({x-.009f,y,e-.009f},{x+.009f,y+H-.05f,e+.009f},12);}
      for(float x:{x0+.13f,x1-.13f}) for(int i=1;i<7;i++) m.bbox({x-.009f,y,e*i/7-.009f},{x+.009f,y+H-.05f,e*i/7+.009f},12);
    }
    k.hold(m,x0+.10f,x1-.10f,y,y+H,e+.03f,e-.03f);
    for(float x:{x0+.10f,x1-.16f}) k.hold(m,x,x+.06f,y,y+H,e-.03f);
  }
  void hull(const Side &s,const Plan &p,float top,std::vector<Hole> &doors,float doorTop,float skinned=0) {  // collision of one outer wall, open at its doors
    std::vector<vec2> gap;
    for(auto &e:p.entries) {
      vec3 q=on(e.at,0)-s.o;
      float u=dot(q,s.r);
      if(fabsf(dot(q,s.n))<.2f && u>0 && u<s.L && dot(on(e.n,0),s.n)>.9f) {gap.push_back({u-e.w*.5f,u+e.w*.5f});doors.push_back({u-e.w*.5f,u+e.w*.5f,0,doorTop,true});}
    }
    if(far) return;
    float at=0,yaw=atan2f(s.r.z,s.r.x);
    auto put=[&](float a,float b,float y0) {
      if(b-a>.02f) k.solid(SOL_BOX,s.o+s.r*((a+b)*.5f)-s.n*((WALL+skinned)*.5f),{(b-a)*.5f,0,(WALL-skinned)*.5f},yaw,y0,top,top,SF_BRICK);
    };
    std::sort(gap.begin(),gap.end(),[](vec2 a,vec2 b){return a.x<b.x;});
    for(vec2 h:gap) {put(at,h.x,p.y-3);put(h.x,h.y,p.y+doorTop);at=h.y;}
    put(at,s.L,p.y-3);
  }
  void leaf(vec3 hinge,vec3 dir,float w,float h,unsigned col,bool glassy,int group) {
    vec3 c=hinge+dir*(w*.5f);
    int id=k.solid(SOL_BOX,c,{w*.5f,0,.04f},atan2f(dir.z,dir.x),hinge.y,hinge.y+h,hinge.y+h,SF_WOOD);
    k.doors.push_back({hinge,dir,w,h,rgb(col),glassy,group,id});
  }
  void entrance(const Plan &p,const OsmWorld::Entry &e,int group,unsigned col,bool glassy,float h) {
    vec3 n=on(e.n,0),r{n.z,0,-n.x},c=on(e.at,p.y)-n*.15f;
    leaf(c-r*(e.w*.5f),r,e.w*.5f-.01f,h,col,glassy,group);
    leaf(c+r*(e.w*.5f),r*-1.f,e.w*.5f-.01f,h,col,glassy,group);
    if(e.drop>.1f) {
      float run=std::max(1.f,e.drop*2.1f);
      vec3 a=on(e.at,0)+n*(run+.02f);
      steps(a,n*-1.f,run+.12f,p.y-e.drop,p.y,e.w*.5f+.35f,S(0xaaa394,M_STONE,.85f));
    }
    MB m=k.mb();m.X=mAt(on(e.at,p.y+h+.18f)+n*.55f,atan2f(r.z,r.x));m.st=S(0x3c4042,M_METAL,.5f);
    m.box({0,0,0},{e.w*.5f+.4f,.06f,.6f});
    if(!far) k.hold(m,-e.w*.5f-.4f,e.w*.5f+.4f,-.06f,.06f,.6f,-.6f);
  }
  void nameboard(const Plan &p,vec4 art) {                           // the name over every entrance
    for(auto &e:p.entries) {
      vec3 n=on(e.n,0),r{n.z,0,-n.x};
      MB m=k.facade(on(e.at,p.y),r,n);
      m.st=S(0x263033,M_METAL,.5f);m.box({0,4.25f,.3f},{2.5f,1.03f,.06f});
      decal(m,{-2.42f,3.25f,.37f},{4.84f,0,0},{0,2.0f,0},art,.18f);
    }
  }
  void ceilingLight(vec3 p,float yaw,vec3 half={.55f,.025f,.13f}) {
    MB m=k.mb();m.X=mAt(p,yaw);m.st=S(0xfff0d4,M_GLOW,.5f,.55f);m.box({0,0,0},half);
    k.bulbs.push_back(p-vec3{0,.25f,0});
  }
  // ---- what the front of a house is like ----
  enum Front { F_STONE, F_GLASS, F_SMOOTH };                       // with sills and mouldings; an office block of glass; plain, with the windows flush
  static uint32_t dice(const House &b,uint32_t salt) {uint32_t h=2166136261u^salt;for(char c:b.id) h=(h^uint8_t(c))*16777619u;h^=h>>15;return h*2246822519u>>7;}
  static Front frontOf(const House &b) {
    if(b.mat==1) return F_GLASS;
    if(b.mat!=0 || !b.name.empty()) return F_STONE;
    const uint32_t d=dice(b,1)%100;
    if(b.plan && b.plan->kind=="house" && b.h>11 && d<(b.plan->use=="office"?55u:9u)) return F_GLASS;
    return dice(b,2)%100<34?F_SMOOTH:F_STONE;
  }
  static constexpr float GAP=.98f,PIL=.33f,PDEEP=.50f;               // pillars in pairs: clear width between them, their own width and depth
  static bool pillared(const House &b) {return frontOf(b)!=F_STONE && b.plan && b.plan->kind=="house" && b.h>6 && dice(b,3)%100<45;}
  std::vector<float> pairs(const House &b,const Side &s,int bays,const std::vector<Hole> &doors) const {
    std::vector<float> u;
    if(!pillared(b) || !s.outer || bays<3) return u;
    const float pitch=s.L/bays,free=b.plan->shop>=0?3.3f:1.7f;
    if(pitch<2.75f) return u;
    for(int i=1;i<bays;i+=3) {
      const float c=i*pitch;bool ok=true;
      for(auto &d:doors) ok&=c+free<d.u0 || c-free>d.u1;
      for(float o:{.6f,1.6f}) {const vec3 q=s.o+s.r*c+s.n*o;ok=ok && openAir({q.x,q.z});}
      if(ok) u.push_back(c);
    }
    return u;
  }
  void pillars(MB &m,const Side &s,const std::vector<float> &at,float y,float bottom,float top,Finish f) {   // heights in the frame of m, which starts at y
    for(float c:at) {
      for(float e:{-1.f,1.f}) {
        const float a=c+e*(GAP+PIL)*.5f;
        m.st=f;m.bbox({a-PIL*.5f,bottom,0},{a+PIL*.5f,top,PDEEP},16|8);
        if(far) continue;
        for(float h=bottom+3;h<top-.5f;h+=3) {m.st=S(f.col*.72f,M_STONE,.9f);m.bbox({a-PIL*.5f-.004f,h,0},{a+PIL*.5f+.004f,h+.03f,PDEEP+.004f},16);}      // joints
        k.solid(SOL_BOX,s.o+s.r*a+s.n*(PDEEP*.5f),{PIL*.5f,0,PDEEP*.5f},atan2f(s.r.z,s.r.x),y+bottom,y+top,y+top,SF_CONCRETE);
      }
      if(!far) {Shaft q;q.p=s.o+s.r*c;q.p.y=y;q.n=s.n;q.y0=y+bottom;q.y1=y+top;k.shafts.push_back(q);}
    }
  }
  // ---- what stands on a flat roof: aerials, dishes, chimneys, ventilators, air conditioning, solar panels, a water tank ----
  void roofThings(const House &b,float top,int seed) {
    if(far || b.tri.empty()) return;
    const Plan &p=*b.plan;
    std::vector<float> sum;float all=0;
    for(auto &t:b.tri) {all+=fabsf(polyArea(t));sum.push_back(all);}
    if(all<45) return;
    Rng r(int(dice(b,21)&0xffff)+7);
    std::vector<vec3> used;                                          // x, z and radius
    auto place=[&](float rad,vec2 &q) {
      for(int k=0;k<30;k++) {
        const float w=r.f()*all;size_t i=0;while(i+1<sum.size() && sum[i]<w) i++;
        const auto &t=b.tri[i];if(t.size()<3) continue;
        const int m=1+r.i(int(t.size())-2);const float u=sqrtf(r.f()),v=r.f();
        q=t[0]*(1-u)+t[m]*(u*(1-v))+t[m+1]*(u*v);
        bool ok=!p.stairs || len(q-p.s0-p.sd*2.5f-p.sr*1.4f)>5.5f;
        for(auto &c:used) ok=ok && len(q-vec2{c.x,c.y})>c.z+rad+.9f;
        for(auto &ring:b.rings) for(size_t j=0;ok && j<ring.size();j++) {const vec2 a=ring[j],d=ring[(j+1)%ring.size()]-a,e=q-a;ok=len(e-d*sat(dot(e,d)/std::max(.01f,dot(d,d))))>rad+1.5f;}
        if(ok) {used.push_back({q.x,q.y,rad});return true;}
      }
      return false;
    };
    MB m=k.mb();vec2 q;
    const Finish steel=S(0x8f969b,M_METAL,.4f,0,.75f),grey=S(0xb9bcbc,M_METAL,.55f,0,.3f),dark=S(0x33383c,M_METAL,.5f),brick=S(0x8a4a38,M_BRICK,.9f);
    const float yaw=r.r(0,TAU);
    for(int i=0,n=1+(all>220)+(all>600);i<n;i++) if(place(.4f,q)) {     // aerials: a line can be tied to them
      const float H=r.r(3.0f,4.6f),a=yaw+r.r(-.4f,.4f);const vec3 o=on(q,top);
      m.X=mAt(o,a);m.st=steel;m.cyl({0,0,0},{0,H,0},.035f,.026f,12,true);m.cyl({0,0,0},{0,.10f,0},.16f,.14f,16,true);
      for(int j=0;j<3;j++) {const float t=TAU*j/3;m.cyl({0,H*.55f,0},{cosf(t)*.85f,.02f,sinf(t)*.85f},.006f,.006f,5,false);}
      if(r.chance(.7f)) {                                            // for television
        m.cyl({-.75f,H-.25f,0},{.75f,H-.25f,0},.011f,.011f,8,true);
        for(int j=0;j<9;j++) {const float w=lerp(.42f,.20f,j/8.f),x=-.70f+j*.175f;m.cyl({x,H-.25f,-w},{x,H-.25f,w},.007f,.007f,6,true);}
        m.cyl({-.35f,H-.95f,-.35f},{-.35f,H-.95f,.35f},.010f,.010f,6,true);for(float z:{-.3f,-.1f,.1f,.3f}) m.cyl({-.62f,H-.95f,z},{-.08f,H-.95f,z},.006f,.006f,6,true);
      } else {                                                       // for telephones
        m.st=grey;for(int j=0;j<3;j++) {const float t=TAU*j/3;m.X=mAt(o,a+t);m.box({.26f,H-.75f,0},{.05f,.62f,.12f});m.st=steel;m.cyl({0,H-.5f,0},{.24f,H-.5f,0},.018f,.018f,8,false);m.st=grey;}
        m.X=mAt(o,a);m.st=S(0xff3020,M_GLOW,.5f,.8f);m.box({0,H+.05f,0},{.035f,.045f,.035f});
      }
      k.solid(SOL_CYL,o,{.05f,0,.05f},0,top-.2f,top+H,top+H,SF_METAL);
    }
    m.X=mat4();
    for(int i=0,n=all>120?2:1;i<n;i++) if(r.chance(.7f) && place(.8f,q)) {  // chimneys
      const vec3 o=on(q,top);const float h=r.r(.55f,.8f),w=r.r(.28f,.36f),l=r.r(.4f,.8f);
      block(o,{l,h,w},yaw,brick);m.X=mAt(o,yaw);m.st=S(0xa8a49a,M_STONE,.85f);m.box({0,2*h+.05f,0},{l+.07f,.05f,w+.07f});
      m.st=S(0x9a5a40,M_PLAIN,.8f);for(int j=0,c=std::max(1,int(l/.22f));j<c;j++) m.cyl({-l+(j+.5f)*2*l/c,2*h+.1f,0},{-l+(j+.5f)*2*l/c,2*h+.42f,0},.10f,.085f,14,false);
    }
    m.X=mat4();
    for(int i=0,n=p.use=="office"?3:1;i<n;i++) if(r.chance(.75f) && place(1.f,q)) {      // air conditioning
      const vec3 o=on(q,top);block(o,{.75f,.06f,.42f},yaw,dark,false);block(o+vec3{0,.12f,0},{.70f,.42f,.38f},yaw,grey);
      m.X=mAt(o,yaw);m.st=dark;m.cyl({0,.96f,0},{0,.985f,0},.30f,.30f,22,true);m.st=steel;for(int j=0;j<5;j++) m.cyl({0,.985f,0},{0,.99f,0},.06f+.055f*j,.055f+.055f*j,20,false);
      for(int j=0;j<7;j++) m.box({.705f,.24f+j*.10f,0},{.008f,.018f,.32f});
    }
    m.X=mat4();
    for(int i=0;i<2;i++) if(r.chance(.6f) && place(.5f,q)) {             // turning ventilators
      const vec3 o=on(q,top);m.X=mAt(o,0);m.st=steel;m.cyl({0,0,0},{0,.45f,0},.15f,.15f,16,false);m.cyl({0,.45f,0},{0,.60f,0},.17f,.25f,18,false);m.cyl({0,.60f,0},{0,.78f,0},.25f,.08f,18,true);
      k.solid(SOL_CYL,o,{.2f,0,.2f},0,top-.1f,top+.75f,top+.75f,SF_METAL);
    }
    m.X=mat4();
    if(r.chance(.55f) && place(.7f,q)) {                               // a dish
      const vec3 o=on(q,top);m.X=mAt(o,2.4f);m.st=steel;m.cyl({0,0,0},{0,.85f,0},.03f,.03f,10,true);
      const vec3 c{.05f,1.0f,0},ax=norm(vec3{1,.75f,0}),s{0,0,1},u=cross(s,ax);m.st=S(0xdfe1df,M_METAL,.5f,0,.15f);
      const int N=20;for(int e=0;e<4;e++) for(int j=0;j<N;j++) {
        auto pt=[&](int ee,int jj) {const float R=.45f*ee/4,t=TAU*jj/N;return c+(s*cosf(t)+u*sinf(t))*R+ax*(R*R*.8f);};
        m.quad(pt(e,j),pt(e+1,j),pt(e+1,j+1),pt(e,j+1));m.quad(pt(e,j+1),pt(e+1,j+1),pt(e+1,j),pt(e,j));
      }
      m.st=dark;m.cyl(c,c+ax*.42f,.012f,.012f,6,true);m.box(c+ax*.44f,{.03f,.03f,.03f});
    }
    m.X=mat4();
    if(r.chance(.30f) && all>140 && place(2.4f,q)) for(int i=0;i<2;i++) for(int j=0;j<3;j++) {     // solar panels
      const vec3 d=yawDir(1.45f),t{-d.z,0,d.x},o=on(q,top)+d*(i*1.5f-.75f)+t*(j*1.12f-1.12f);
      m.X=mAt(o,1.45f)*mAt({0,0,0},0);m.st=steel;for(float z:{-.45f,.45f}) {m.cyl({-.42f,0,z},{-.42f,.62f,z},.015f,.015f,6,false);m.cyl({.42f,0,z},{.42f,.14f,z},.015f,.015f,6,false);}
      m.st=S(0x16243f,M_METAL,.15f,0,.5f);m.quad({-.48f,.66f,-.52f},{-.48f,.66f,.52f},{.48f,.12f,.52f},{.48f,.12f,-.52f});m.st=grey;m.quad({-.48f,.64f,.52f},{-.48f,.64f,-.52f},{.48f,.10f,-.52f},{.48f,.10f,.52f});
      k.solid(SOL_BOX,o,{.45f,0,.5f},1.45f,top-.1f,top+.5f,top+.5f,SF_METAL,true);
    }
    m.X=mat4();
    if(r.chance(.18f) && all>200 && place(1.3f,q)) {                    // a tank on legs
      const vec3 o=on(q,top);m.X=mAt(o,yaw);m.st=dark;for(float x:{-.6f,.6f}) for(float z:{-.6f,.6f}) m.cyl({x,0,z},{x,1.1f,z},.04f,.04f,8,false);
      m.st=S(0x6d7f86,M_METAL,.5f,0,.4f);m.cyl({0,1.1f,0},{0,2.7f,0},.95f,.95f,28,true);m.cyl({0,2.7f,0},{0,3.0f,0},.98f,.15f,28,true);m.st=dark;for(float h:{1.3f,1.9f,2.5f}) m.cyl({0,h,0},{0,h+.05f,0},.965f,.965f,28,false);
      k.solid(SOL_CYL,o,{.95f,0,.95f},0,top+1.05f,top+2.9f,top+2.9f,SF_METAL);
    }
    m.X=mat4();
  }
  // ---- ordinary houses ----
  void enterable(const House &b,int seed) {
    const Plan &p=*b.plan;
    const float y=p.y,F=p.f,top=b.y+b.h;
    const Front front=frontOf(b);
    const bool office=p.use=="office",curtain=front==F_GLASS,smooth=front!=F_STONE;
    static const unsigned tints[]={0x3f6478,0x35586a,0x4a6a66,0x4b5560};const unsigned tint=tints[dice(b,4)%4];
    Lot l{};l.mat=curtain?M_CURTAIN:M_FACADE;l.style=b.style;l.wall=b.wall;
    Finish outer=curtain?S(rgb(tint)*.55f,M_METAL,.22f,0,.55f):wallOf(l),inner=S(0xdcd6c8,M_PLAIN,.9f),frame=S(curtain||office?0x2b2f31:0xe9e4d8,M_PLAIN,.5f),white=S(0xe4e0d6,M_PLAIN,.9f);
    for(auto &s:sidesOf(b)) {
      std::vector<Hole> doors;
      hull(s,p,top,doors,2.35f,NICHE);
      MB m=k.facade({s.o.x,y,s.o.z},s.r,s.n);
      m.st=S(rgb(b.wall)*.62f,M_STONE,.9f);
      flatWall(m,0,s.L,b.y-2-y,0);
      const int bays=s.L<1.7f?0:std::max(1,int(roundf(s.L/3.2f)));
      const float pitch=bays?s.L/bays:0;
      const std::vector<float> posts=pairs(b,s,bays,doors);
      const float w=bays?!posts.empty()?pitch-GAP-2*PIL-.08f:curtain?pitch-.10f:std::min(1.5f,pitch-.6f):0;
      // Homes have balconies: whole columns of them, where nothing stands in front.
      std::vector<bool> column(bays,false);
      if(!office && !smooth && s.outer && p.n>1 && s.L>5 && w>.9f) for(int i=0;i<bays;i++) {
        const float c=(i+.5f)*pitch;
        if((i*2+seed+int(s.L))%5>1 || c<1.4f || c>s.L-1.4f) continue;
        bool room=true;
        for(float a:{-1.3f,0.f,1.3f}) for(float d:{.4f,1.2f,2.3f}) {vec3 q=s.o+s.r*(c+a)+s.n*d;room&=openAir({q.x,q.z});}
        column[i]=room;
      }
      for(int f=0;f<p.n;f++) {
        std::vector<Hole> hs;
        if(!f) hs=doors;
        for(int i=0;i<bays;i++) {
          float c=(i+.5f)*pitch;
          bool clash=false;
          if(!f) for(auto &d:doors) clash|=c+w*.5f>d.u0-.25f && c-w*.5f<d.u1+.25f;
          if(!clash) hs.push_back({c-w*.5f,c+w*.5f,f*F+(curtain?.12f:f && column[i]?.10f:.9f),f*F+(curtain?F-.34f:std::min(F-.42f,2.5f)),false});
          if(f && column[i]) {
            static const unsigned fronts[]={0xc9b58a,0x8fa3a0,0xb9b4a8,0xa8674e};
            balcony(m,c-std::min(1.35f,pitch*.5f-.06f),c+std::min(1.35f,pitch*.5f-.06f),f*F+.06f,seed%3==0,S(0xb7b2a7,M_STONE,.85f),S(0x2b3033,M_METAL,.5f),fronts[seed/3%4]);
          }
        }
        skin(s,y,f?f*F:b.y-1.2f-y,(f+1)*F>top-y-.6f || f==p.n-1?top-y:(f+1)*F,smooth?f?std::vector<Hole>():doors:hs);
        strip(m,s.L,f*F,(f+1)*F,hs,outer,inner,frame,curtain?tint:0x6f8389,smooth);
        if(smooth && f) {                                            // a flat course hides the edge of the floor
          m.st=curtain?S(rgb(tint)*.42f,M_METAL,.25f,0,.6f):S(rgb(b.wall)*.80f,M_STONE,.9f);
          m.bbox({0,f*F-SLAB-.03f,0},{s.L,f*F+.03f,.034f},16);
        }
        if(curtain && f && !far) for(auto &h:hs) {                   // mirror glass from outside; from inside one looks through it
          m.st=S(rgb(tint)*(.9f+.2f*rnd2(int(h.u0*5)+f*17,seed)),M_CURTAIN,.1f,0,(dice(b,4)%2?5:0)/8.f);
          const float u0=(seed%89+1)*64.f+roundf(h.u0/1.6f)*1.6f,k_=roundf(std::max(1.f,(h.u1-h.u0)/1.6f))*1.6f;
          m.quadUV({h.u0,h.v0,-.008f},{h.u1,h.v0,-.008f},{h.u1,h.v1,-.008f},{h.u0,h.v1,-.008f},{u0,f*3.4f+.25f,u0+k_,f*3.4f+3.35f});
        }
        if(!office && !curtain) for(auto &h:hs) if(!h.door) {        // curtains
          static const unsigned cloth[]={0xe6dfcf,0xb9a78c,0x8f5b4c,0x6f8088,0xa8a878,0xd8c8a8};
          const int c=int(h.u0*7+f*13+s.o.x*3+s.o.z*5)&1023;
          if(c%5==0) continue;
          m.st=S(cloth[c%6],M_CLOTH,.95f);
          const float wide=(h.u1-h.u0)*(c%7==0?.5f:.24f);
          for(int e:{0,1}) for(int j=0;j<3;j++)
            m.box({(e?h.u1-wide*(j+.5f)/3:h.u0+wide*(j+.5f)/3),(h.v0+h.v1)*.5f+.03f,-WALL-.05f-.02f*(j%2)},{wide/6,(h.v1-h.v0)*.5f+.08f,.012f});
        }
      }
      if(!smooth) {
        std::vector<std::pair<float,float>> at;for(auto &d:doors) at.push_back({d.u0-.3f,d.u1+.3f});
        relief(m,s.L,.72f,p.n*F-.24f,p.n,F,rgb(b.wall),s.outer && s.L>6,at);
      }
      if(smooth) {                                                   // nothing to hold on to: a thin coping, and the pillars
        m.st=curtain?S(0x3a4146,M_METAL,.4f,0,.6f):S(rgb(b.wall)*.7f,M_STONE,.9f);m.bbox({0,top-y-.22f,0},{s.L,top-y+.015f,.035f},16);
        pillars(m,s,posts,y,b.y-1.2f-y,top-y,curtain?S(0xb9bfc2,M_STONE,.6f):S(rgb(b.wall)*.92f+vec3{.05f,.05f,.045f},M_STONE,.85f));
      } else if(s.L>1) {
        k.ledge(m,-.07f,s.L+.07f,p.n*F-.29f,p.n*F+.05f,.26f,S(rgb(b.wall)*.7f,M_STONE,.9f),-.02f);
        if(p.n>2 && !curtain) k.ledge(m,0,s.L,F-.16f,F+.02f,.12f,S(rgb(b.wall)*.7f,M_STONE,.9f));
      }
    }
    MB m=k.mb();
    static const unsigned boards[]={0x9a7350,0x7e5b3d,0xb08a62};
    Finish wood=office?S(0x6b7078,M_CLOTH,.95f):S(boards[seed%3],M_WOOD,.6f);
    m.st=wood;for(auto &q:b.tri) {face(m,q,y,true);k.solidPoly(q,y-3,y,SF_CONCRETE);}
    for(int f=1;f<p.n;f++) slabs(m,p.slab,y+f*F,wood,white);
    static const unsigned roofs[]={0x5d5c59,0x6d6860,0x74503f,0x57595d};
    slabs(m,b.tri,top,S(roofs[seed%4],M_ROOF,.92f),white);
    roofThings(b,top,seed);
    m.st=S(office?0xb7b4ac:seed%2?0xc7bba5:0xa9a59c,M_STONE,.45f);
    for(int f=0;f<p.n;f++) for(auto &q:f?p.pavedUp:p.paved) face(m,q,y+f*F+.012f,true);
    const float clear=F-SLAB;
    static const unsigned paint[]={0xd8d0bc,0xc9d0c4,0xd5c5b2,0xc6ccd2};
    Finish wall=S(paint[seed/3%4],M_PLAIN,.9f);
    for(auto &w:p.walls) {
      vec2 a{w.x,w.y},c{w.z,w.w};
      float L=len(c-a);
      if(L<.03f) continue;
      float yaw=atan2f(c.y-a.y,c.x-a.x);
      vec2 q=(a+c)*.5f;
      k.solid(SOL_BOX,on(q,0),{L*.5f,0,.06f},yaw,y-1,top-.3f,top-.3f,SF_CONCRETE);
      for(int f=0;f<p.n;f++) {
        m.X=mAt(on(q,y+f*F),yaw);
        m.st=wall;m.box({0,clear*.5f,0},{L*.5f,clear*.5f,.06f},12);
        m.st=S(0x6a5a4a,M_WOOD,.7f);m.box({0,.05f,0},{L*.5f,.05f,.072f},4);
      }
    }
    m.X=mTrans({0,0,0});
    static const unsigned leafs[]={0x6b4128,0x47545c,0x7a3329,0x54643f};
    int n=0;
    for(auto &d:p.doors) {
      vec3 c=on({d.x,d.y},0),r{d.z,0,d.w};
      float yaw=atan2f(r.z,r.x);
      n++;
      for(int f=0;f<p.n;f++) {
        m.X=mAt({c.x,y+f*F,c.z},yaw);
        m.st=wall;m.box({0,(2.14f+clear)*.5f,0},{.5f,(clear-2.14f)*.5f,.06f},3|8);
        m.st=S(0xd9d2c2,M_WOOD,.6f);
        for(float s:{-.47f,.47f}) m.box({s,1.07f,0},{.035f,1.07f,.085f},12);
        m.box({0,2.12f,0},{.5f,.035f,.085f});
        leaf({c.x-r.x*.43f,y+f*F,c.z-r.z*.43f},r,.86f,2.07f,leafs[(seed+n+f)%4],false,0);
      }
    }
    m.X=mTrans({0,0,0});
    for(auto &e:p.entries) entrance(p,e,1,p.shop>=0?0x3a3e42:office?0x2f3437:leafs[seed%4],office || p.shop>=0,2.3f);
    for(int f=0;f<p.n;f++) for(auto &q:p.paved) {
      vec2 a=(q[0]+q[3])*.5f,c=(q[1]+q[2])*.5f;
      if(len(q[3]-q[0])>len(q[1]-q[0])) {a=(q[0]+q[1])*.5f;c=(q[2]+q[3])*.5f;}
      float L=len(c-a);
      if(std::min(len(q[3]-q[0]),len(q[1]-q[0]))<1.2f) continue;
      for(int i=0,t=std::max(1,int(L/6));i<t;i++) {
        const vec2 at=a+(c-a)*((i+.5f)/t),o=at-p.lo;
        const float s=dot(o,p.lr),v=dot(o,p.ld);
        if(p.lift && s>-.1f && s<OsmWorld::LIFT_W+.2f && v>-.1f && v<OsmWorld::LIFT_D+.6f) continue;     // that is where the shaft stands
        ceilingLight(on(at,y+f*F+clear-.03f),atan2f(c.y-a.y,c.x-a.x));
      }
    }
    if(p.stairs) staircase(p);
    if(p.lift) shaft(p,wall,top);
    int r=seed;
    if(p.shop>=0) streetShop(p,seed);
    for(auto &q:p.rooms) for(int f=p.shop>=0?1:0;f<p.n;f++) {r=r*31+7;furnish(q,y+f*F,clear,office,unsigned(r));}
    if(p.kind=="house") for(auto &e:p.entries) {                // green plants and post boxes in the entrance hall
      vec3 in=on(e.n,0)*-1.f,s{in.z,0,-in.x},c=on(e.at,y)+in*1.1f;
      plant(c+s*1.1f,1.5f,seed);
    }
  }
  void staircase(const Plan &p) {
    const float F=p.f,W=2.8f,near_=1.2f,run=3.f,deep=5.6f;
    const vec3 o=on(p.s0,0),d=on(p.sd,0),r=on(p.sr,0);
    const float yaw=atan2f(d.z,d.x);
    Finish stone=S(0xb3ada0,M_STONE,.7f),iron=S(0x3a3f42,M_METAL,.45f);
    for(int f=0;f+1<p.n;f++) {
      float y=p.y+f*F;
      steps(o+r*(W*.25f)+d*near_,d,run,y,y+F*.5f,W*.25f-.04f,stone);
      steps(o+r*(W*.75f)+d*(near_+run),d*-1.f,run,y+F*.5f,y+F,W*.25f-.04f,stone);
      block(o+r*(W*.5f)+d*((near_+run+deep)*.5f)+vec3{0,y+F*.5f-.2f,0},{(deep-near_-run)*.5f,.1f,W*.5f},yaw,stone);
      ceilingLight(o+r*(W*.5f)+d*(deep-.6f)+vec3{0,y+F-.32f,0},yaw,{.13f,.025f,.5f});
    }
    if(p.n>1) {
      float h=(p.n-1)*F+1;
      block(o+r*(W*.5f)+d*(near_+run*.5f)+vec3{0,p.y,0},{run*.5f,h*.5f,.045f},yaw,iron);
      block(o+r*(W*.25f)+d*(near_-.03f)+vec3{0,p.y+(p.n-1)*F,0},{.03f,.5f,W*.25f},yaw,iron);
    }
  }
  // The shaft of the lift: walls, a steel frame and a call button on every storey. The cab and the doors move, see World::drawLifts.
  void shaft(const Plan &p,Finish wall,float top) {
    const float F=p.f,W=OsmWorld::LIFT_W,D=OsmWorld::LIFT_D,T=.04f;
    const vec3 o=on(p.lo,p.y),d=on(p.ld,0),r=on(p.lr,0);
    const float yr=atan2f(r.z,r.x),yd=atan2f(d.z,d.x);
    auto at=[&](float q,float t,float v) {return o+r*q+d*t+vec3{0,v,0};};
    auto post=[&](vec3 c,float half,float yaw,float y0,float y1) {k.solid(SOL_BOX,c,{half,0,T},yaw,y0,y1,y1,SF_CONCRETE);};
    const float y0=p.y-.5f,y1=top-.27f,L0=LiftCab::Q0,L1=LiftCab::Q1,H=LiftCab::H;
    post(at(W-T,D*.5f+.025f,0),D*.5f-.025f,yd,y0,y1);               // side, back and the two jambs
    post(at(W*.5f+.03f,D-T,0),W*.5f-.03f,yr,y0,y1);
    post(at((.06f+L0)*.5f,.09f,0),(L0-.06f)*.5f,yr,y0,y1);
    post(at((L1+W)*.5f,.09f,0),(W-L1)*.5f,yr,y0,y1);
    LiftCab c;
    c.o=o;c.r=r;c.d=d;c.F=F;c.n=p.n;c.y=p.y+LiftCab::LIP;
    MB m=k.mb();
    const Finish steel=S(0x8f9497,M_METAL,.35f,0,.8f),dark=S(0x2a2d30,M_METAL,.5f);
    for(int f=0;f<p.n;f++) {
      const float v=p.y+f*F,up=f+1<p.n?v+F:y1,ceil_=std::min(up,v+F-SLAB);
      post(at((L0+L1)*.5f,.09f,0),(L1-L0)*.5f,yr,v+H,up-.001f);     // over the door
      const int id=k.solid(SOL_BOX,at((L0+L1)*.5f,.09f,0),{(L1-L0)*.5f,0,T},yr,v,v+H,v+H,SF_METAL);
      if(!f) c.door=id;                                             // the leaves of the storeys, two solids apart
      m.X=mAt({o.x,v,o.z},yr);
      const float z=dot(vec3{-sinf(yr),0,cosf(yr)},d)>0?1.f:-1.f;   // the frame of the mesh may be left-handed to the shaft
      const float h=ceil_-v;
      auto bx=[&](float q0,float q1,float t0,float t1,float a,float b,Finish s) {m.st=s;m.bbox({q0,a,std::min(t0*z,t1*z)},{q1,b,std::max(t0*z,t1*z)});};
      bx(.05f,L0,.05f,.13f,0,h,wall);bx(L1,W,.05f,.13f,0,h,wall);bx(L0,L1,.05f,.13f,H,h,wall);
      bx(W-2*T,W,.13f,D,0,h,wall);bx(.05f,W-2*T,D-2*T,D,0,h,wall);
      bx(L0-.06f,L0,.03f,.14f,0,H+.06f,steel);bx(L1,L1+.06f,.03f,.14f,0,H+.06f,steel);bx(L0,L1,.03f,.14f,H,H+.06f,steel);
      bx(L1+.10f,L1+.19f,.03f,.05f,1.02f,1.22f,steel);
      bx(L1+.125f,L1+.165f,.02f,.03f,1.10f,1.14f,S(0xffb040,M_GLOW,.5f,.6f));
      bx(L0+.25f,L1-.25f,.025f,.05f,H+.08f,H+.24f,dark);            // where the number of the storey is shown
      k.bulbs.push_back(at(.73f,.85f,v-p.y+2.05f));
    }
    m.X=mTrans({0,0,0});
    c.floor=k.solid(SOL_BOX,at(.74f,(.12f+D-.07f)*.5f,0),{.68f,0,(D-.19f)*.5f},yr,c.y-.12f,c.y,c.y,SF_METAL);
    c.roof=k.solid(SOL_BOX,at(.74f,(.12f+D-.07f)*.5f,0),{.68f,0,(D-.19f)*.5f},yr,c.y+2.24f,c.y+2.3f,c.y+2.3f,SF_METAL);
    k.lifts.push_back(c);
  }
  void plant(vec3 c,float h,int seed) {
    MB m=k.mb();Rng r(seed+int(fabsf(c.x*7+c.z*3)));
    m.st=S(0x77706a,M_STONE,.8f);m.cyl(c,c+vec3{0,.5f,0},.24f,.32f,10,true);
    m.st=S(0x4a3a2c,M_WOOD,.9f);m.cyl(c+vec3{0,.4f,0},c+vec3{0,h*.7f,0},.035f,.025f,5,false);
    Kit::foliage(m,c+vec3{0,h*.75f,0},{.2f+h*.17f,h*.32f,.2f+h*.17f},int(28+h*14),r,.13f+.02f*h);
    k.solid(SOL_CYL,c,{.32f,0,.32f},0,c.y,c.y+1.2f,c.y+1.2f,SF_CONCRETE,true);
  }
  void furnish(const OsmWorld::Room &q,float y,float clear,bool office,unsigned seed) {
    if(q.hw<1.15f || q.hd<1.3f) return;
    const vec3 n=on(q.n,0),c=on(q.c,y);
    const float yaw=atan2f(n.z,n.x),X=q.hd-.2f,Z=q.hw-.2f;      // the door lies toward +x
    const vec3 s{-n.z,0,n.x};
    auto put=[&](float x,float z,float yy,vec3 h,unsigned col,Mat mat,bool hit=false) {
      block(c+n*x+s*z+vec3{0,yy,0},h,yaw,S(col,mat,.75f),hit);
    };
    ceilingLight(c+vec3{0,clear-.03f,0},yaw,{.25f,.025f,.25f});
    if(office) {
      int rows=std::min(4,int((2*X-1.4f)/2.3f)),cols=std::min(3,int(2*Z/2.2f));
      for(int i=0;i<rows;i++) for(int j=0;j<cols;j++) {
        float x=-X+.8f+i*2.3f,z=(j-(cols-1)*.5f)*2.2f;
        put(x,z,.7f,{.38f,.025f,.75f},0xcdbb9c,M_WOOD);
        put(x,z-.7f,0,{.34f,.35f,.02f},0x4b4f52,M_METAL);put(x,z+.7f,0,{.34f,.35f,.02f},0x4b4f52,M_METAL);
        put(x-.12f,z,.75f,{.02f,.2f,.3f},0x15181a,M_PLAIN);
        put(x+.72f,z,.42f,{.23f,.04f,.23f},0x2f4858,M_CLOTH);put(x+.93f,z,.5f,{.03f,.28f,.22f},0x2f4858,M_CLOTH);
        k.solid(SOL_BOX,c+n*x+s*z,{.38f,0,.75f},yaw,y,y+.75f,y+.75f,SF_WOOD,true);
      }
      return;
    }
    static const unsigned cloth[]={0x7c4a42,0x47627a,0x6d7a52,0x8a7a5c};
    const unsigned a=cloth[seed%4],b=cloth[seed/4%4];
    const float m=seed/16%2?1.f:-1.f;
    put(-X+1.0f,m*(Z-.75f),.08f,{1.0f,.17f,.72f},0x6b4d34,M_WOOD,true);        // bed
    put(-X+1.0f,m*(Z-.75f),.42f,{.98f,.08f,.70f},a,M_CLOTH);
    put(-X+.25f,m*(Z-.75f),.56f,{.18f,.06f,.5f},0xe8e4da,M_CLOTH);
    if(Z>1.5f) put(-X+.9f,-m*(Z-.28f),0,{.7f,1.0f,.28f},0x8a6a4a,M_WOOD,true);  // wardrobe
    if(X>2.2f) {
      put(X-1.9f,m*(Z-.3f),0,{.95f,.44f,.3f},0xd8d4c8,M_PLAIN,true);           // kitchen
      put(X-1.9f,m*(Z-.3f),.88f,{.97f,.02f,.32f},0x4a4a48,M_STONE);
      put(X-1.9f,m*(Z-.17f),1.45f,{.95f,.32f,.17f},0xcfc8b8,M_PLAIN);
    }
    if(X>2.6f && Z>1.9f) {
      put(.2f,0,.7f,{.45f,.025f,.65f},0x9a7048,M_WOOD);
      put(.2f,0,0,{.05f,.35f,.05f},0x5a4632,M_WOOD);
      for(float e:{-.95f,.95f}) {put(.2f,e,.42f,{.2f,.03f,.2f},0x7a5638,M_WOOD);put(.2f,e*1.2f,.44f,{.2f,.24f,.02f},0x7a5638,M_WOOD);}
      k.solid(SOL_BOX,c+n*.2f,{.45f,0,.65f},yaw,y,y+.73f,y+.73f,SF_WOOD,true);
    }
    if(X>3.1f && Z>2.1f) {
      put(.4f,-m*(Z-.42f),.1f,{.95f,.17f,.42f},b,M_CLOTH,true);                 // sofa
      put(.4f,-m*(Z-.08f),.4f,{.95f,.22f,.1f},b,M_CLOTH);
      put(.4f,-m*(Z-1.5f),.012f,{1.1f,.004f,.8f},a,M_CLOTH);
    }
    if(seed/32%3==0) plant(c-n*(X-.3f)+s*(m*-.2f),1.1f,int(seed%97));
  }
  // ---- shared by the two landmarks ----
  void balustrade(vec3 a,vec3 b,bool solid=true) {
    vec3 d=b-a;float L=len(flat(d));
    if(L<.1f) return;
    MB m=k.mb();m.st=S(0x33383a,M_METAL,.4f,0,.6f);
    m.cyl(a+vec3{0,1.06f,0},b+vec3{0,1.06f,0},.035f,.035f,6,false);
    for(int i=0,n=std::max(1,int(L/2));i<=n;i++) {vec3 p=lerp(a,b,float(i)/n);m.cyl(p,p+vec3{0,1.06f,0},.022f,.022f,4,false);}
    MB g2(&k.glass);g2.st=S(0x9fb4b4,M_PANE,.05f);
    vec3 u{0,.98f,0},v{0,.06f,0};
    g2.quad(a+v,b+v,b+u,a+u);g2.quad(b+v,a+v,a+u,b+u);
    if(solid) k.solid(SOL_BOX,(a+b)*.5f,{L*.5f,0,.05f},atan2f(d.z,d.x),std::min(a.y,b.y)-.1f,std::max(a.y,b.y)+1.06f,std::max(a.y,b.y)+1.06f,SF_METAL,true);
  }
  void flights(const Plan &p,Finish tread) {
    for(auto &q:p.flights) {
      const vec3 d=on(q.d,0),t=on(q.to,0),a=on(q.at,0);
      const float y0=p.y+q.level*p.f,y1=y0+p.f,h=q.w*.5f,yaw=atan2f(d.z,d.x);
      if(q.level) block(a+d*1.2f+vec3{0,y0-.25f,0},{1.22f,.125f,h},yaw,tread);
      steps(a+d*2.4f,d,q.run,y0,y1,h,tread);
      block(a+d*(3.6f+q.run)+vec3{0,y1-.25f,0},{1.22f,.125f,h},yaw,tread);
      vec3 out=t*-(h-.05f),in=t*(h-.05f);
      const int n=5;                                               // sloping sides in short pieces, so that people pass below
      for(int i=0;i<n;i++) for(vec3 e:{out,in}) {
        vec3 b0=a+d*(2.4f+q.run*i/n)+e,b1=a+d*(2.4f+q.run*(i+1)/n)+e;
        b0.y=lerp(y0,y1,float(i)/n);b1.y=lerp(y0,y1,(i+1.f)/n);
        balustrade(b0,b1);
      }
      vec3 e0=a+d*(2.4f+q.run),e1=a+d*(4.8f+q.run);e0.y=e1.y=y1;
      balustrade(e0+out,e1+out);balustrade(e1+out,e1+in);
      if(q.level) {vec3 s0=a,s1=a+d*2.4f;s0.y=s1.y=y0;balustrade(s0+out,s1+out);balustrade(s0+out,s0+in);}
    }
  }
  void shops(const Plan &p,Finish post,bool mall) {
    static const unsigned sign[]={0x1d2527,0x7a3a2a,0x2e4a42,0x8a6a34,0x31415a,0x5a2f45};
    int n=0;
    for(auto &w:p.fronts) {
      vec3 a=on({w.x,w.y},p.y),c=on({w.z,w.w},p.y),d=c-a;
      float L=len(d),yaw=atan2f(d.z,d.x),gap=std::min(2.4f,L*.6f),side=(L-gap)*.5f,H=p.f-SLAB;
      d=d*(1/L);n++;
      for(int f=0;f<p.n;f++) {
        float y=f*p.f,high=std::min(3.f,H);
        MB m=k.mb();m.X=mAt((a+c)*.5f+vec3{0,y,0},yaw);
        m.st=mall?S(sign[(n+f)%6],M_METAL,.5f):S(0xd3d1cb,M_PLAIN,.9f);
        m.box({0,(high+H)*.5f,0},{L*.5f,(H-high)*.5f,.09f});
        m.st=post;
        for(float x:{-L*.5f+.04f,-gap*.5f,gap*.5f,L*.5f-.04f}) m.box({x,high*.5f,0},{.04f,high*.5f,.06f},12);
        if(side>.3f) for(float e:{-1.f,1.f}) {
          float x0=e<0?-L*.5f:gap*.5f,x1=x0+side;
          m.box({(x0+x1)*.5f,.08f,0},{side*.5f,.08f,.05f});
          MB g2(&k.glass);g2.X=m.X;g2.st=S(0x9fb4b4,M_PANE,.05f);
          g2.quad({x0,.16f,0},{x1,.16f,0},{x1,high,0},{x0,high,0});g2.quad({x1,.16f,0},{x0,.16f,0},{x0,high,0},{x1,high,0});
        }
      }
      if(side>.05f) for(float e:{-1.f,1.f})
        k.solid(SOL_BOX,(a+c)*.5f+d*(e*(gap+side)*.5f),{side*.5f,0,.06f},yaw,p.y-1,p.y+p.n*p.f-.3f,p.y+p.n*p.f-.3f,SF_METAL);
    }
  }
  void partitions(const Plan &p,Finish s) {
    MB m=k.mb();
    for(auto &w:p.walls) {
      vec2 a{w.x,w.y},c{w.z,w.w};float L=len(c-a);
      if(L<.03f) continue;
      float yaw=atan2f(c.y-a.y,c.x-a.x),H=p.n*p.f-SLAB;vec2 q=(a+c)*.5f;
      k.solid(SOL_BOX,on(q,0),{L*.5f,0,.08f},yaw,p.y-1,p.y+H,p.y+H,SF_BRICK);
      m.X=mAt(on(q,p.y),yaw);m.st=s;m.box({0,H*.5f,0},{L*.5f,H*.5f,.08f},12);
    }
  }
  void skylight(const Poly &q,float y,bool pitched) {               // glass over an atrium, with steel ribs
    vec2 a=q[0],b=q[1],c=q[2],d=q[3];
    if(len(b-a)<len(d-a)) {vec2 t=a;a=b;b=c;c=d;d=t;}
    const float L=len(b-a),W=len(d-a),up=pitched?W*.16f:.25f;
    const int n=std::max(2,int(L/3));
    MB m=k.mb(),g2(&k.glass);
    g2.st=S(0xa9c0c4,M_PANE,.05f);
    vec3 A=on(a,y),B=on(b,y),C=on(c,y),D=on(d,y),R0=(A+D)*.5f+vec3{0,up,0},R1=(B+C)*.5f+vec3{0,up,0};
    if(far) m.st=S(0x3e5660,M_WINDOW,.2f);
    MB &t=far?m:g2;
    t.quad(A,B,R1,R0);t.quad(B,A,R0,R1);t.quad(C,D,R0,R1);t.quad(D,C,R1,R0);
    m.st=S(pitched?0x2c3435:0xb9b8b2,M_METAL,.5f);
    m.cyl(R0,R1,.09f,.09f,6,false);
    for(int i=0;i<=n;i++) {
      vec3 p=lerp(A,B,float(i)/n),r=lerp(R0,R1,float(i)/n),s=lerp(D,C,float(i)/n);
      m.cyl(p,r,.07f,.07f,5,false);m.cyl(r,s,.07f,.07f,5,false);
      if(!far && pitched && i%2==0) {                               // trusses under the roof
        vec3 low{0,-1.1f,0};
        m.cyl(p+low,s+low,.08f,.08f,5,false);
        for(int j=0;j<8;j++) {
          vec3 u=lerp(p,s,j/8.f)+low,v=lerp(p,s,(j+.5f)/8),w=lerp(p,s,(j+1)/8.f)+low;
          v.y+=up*(1-fabsf((j+.5f)/4-1));
          m.cyl(u,v,.04f,.04f,4,false);m.cyl(v,w,.04f,.04f,4,false);
        }
      }
    }
  }
  static void frameOf(const Poly &q,vec3 &c,vec3 &u,vec3 &v,float &hu,float &hv) {   // u along the longer side
    vec2 a=q[1]-q[0],b=q[3]-q[0];
    if(len(a)<len(b)) std::swap(a,b);
    vec2 m=(q[0]+q[2])*.5f;
    c=on(m,0);hu=len(a)*.5f;hv=len(b)*.5f;u=on(norm(a),0);v=on(norm(b),0);
  }
  void ribbed(vec3 a,float h,Finish s,float w=.2f) {                 // built-up steel column with rivets
    MB m=k.mb();m.X=mAt(a);m.st=s;
    for(float e:{-w,w}) m.box({0,h*.5f,e},{w,h*.5f,.025f},12);
    m.box({0,h*.5f,0},{.03f,h*.5f,w},12);
    m.box({0,.06f,0},{w*1.7f,.06f,w*1.7f});
    for(float y=.5f;y<h-.2f;y+=.55f) for(float e:{-1.f,1.f}) for(float x:{-w*.65f,w*.65f}) m.box({x,y,e*(w+.03f)},{.028f,.028f,.012f});
    k.solid(SOL_BOX,a,{w,0,w},0,a.y,a.y+h,a.y+h,SF_METAL);
  }
  void beam(vec3 a,vec3 b,float d,Finish s) {
    MB m=k.mb();vec3 e=b-a;float L=len(e);
    m.X=mAt((a+b)*.5f,atan2f(e.z,e.x));m.st=s;
    m.box({0,0,0},{L*.5f,d,.025f},3);
    for(float y:{-d,d}) m.box({0,y,0},{L*.5f,.025f,d*.55f},3);
  }
  // ---- Elektrownia Powisle: brick halls, riveted steel, the coal hoppers over the main hall and a food hall in the engine room ----
  void powerStation(const House &b) {
    const Plan &p=*b.plan;
    const float y=p.y,top=b.y+b.h,H=top-y;
    Finish brick=S(0x9c4f38,M_BRICK,.9f),in=S(0xa85d44,M_BRICK,.9f),steel=S(0x283032,M_METAL,.5f),trim=S(0xb9a688,M_STONE,.85f);
    float longest=0;for(auto &s:sidesOf(b)) longest=std::max(longest,s.L);
    for(auto &s:sidesOf(b)) {
      std::vector<Hole> doors;
      hull(s,p,top,doors,3.f);
      MB m=k.facade({s.o.x,y,s.o.z},s.r,s.n);
      m.st=S(0x5e554c,M_STONE,.9f);flatWall(m,0,s.L,b.y-2-y,0);
      const int bays=s.L<2.6f?0:std::max(1,int(roundf(s.L/4.4f)));
      const float pitch=bays?s.L/bays:0,w=std::min(2.9f,pitch-1.1f);
      std::vector<Hole> low=doors,mid,high;
      for(int i=0;i<bays;i++) {
        float c=(i+.5f)*pitch;
        bool clash=false;
        for(auto &d:doors) clash|=c+w*.5f>d.u0-.2f && c-w*.5f<d.u1+.2f;
        low.push_back({c-w*.5f,c+w*.5f,clash?3.9f:1.1f,9.2f,false});
        mid.push_back({c-w*.5f,c+w*.5f,10.4f,13.3f,false});
        high.push_back({c-pitch*.5f+.12f,c+pitch*.5f-.12f,15.f,H-.5f,false});
      }
      // a door may share its bay with a window above it, so the lower wall is split at the door head
      std::vector<Hole> foot=doors,body;
      for(size_t i=doors.size();i<low.size();i++) {
        Hole h=low[i];
        if(h.v0<3.4f) foot.push_back({h.u0,h.u1,h.v0,3.45f,false});
        body.push_back({h.u0,h.u1,std::max(3.45f,h.v0),h.v1,false});
      }
      strip(m,s.L,0,3.45f,foot,brick,in,steel,0x5d747a);
      strip(m,s.L,3.45f,9.8f,body,brick,in,steel,0x5d747a);
      strip(m,s.L,9.8f,14.4f,mid,brick,in,steel,0x5d747a);
      strip(m,s.L,14.4f,H,high,steel,steel,steel,0x4c6068);
      for(int i=0;i<=bays;i++) {                                    // brick piers and corbelled cornice
        float x=std::min(s.L-.3f,std::max(.3f,i*pitch));
        bool clash=!bays;for(auto &d:doors) clash|=x+.4f>d.u0 && x-.4f<d.u1;
        m.st=brick;if(!clash) {m.box({x,7.1f,.1f},{.3f,7.1f,.12f},16);k.hold(m,x-.3f,x+.3f,0,14.2f,.22f);}
      }
      if(s.L>1) {
        k.ledge(m,-.1f,s.L+.1f,14.14f,14.46f,.34f,trim);k.ledge(m,0,s.L,9.73f,9.97f,.20f,trim);
        m.st=brick;for(float x=.3f;x<s.L;x+=.6f) m.box({x,13.95f,.1f},{.14f,.18f,.12f},16);
      }
      if(s.L==longest) {
        MB q=k.facade({s.o.x,y,s.o.z},s.r,s.n);
        q.st=steel;q.box({s.L*.5f,16.6f,.5f},{6.2f,2.6f,.08f});
        decal(q,{s.L*.5f-6,14.1f,.6f},{12,0,0},{0,5.0f,0},tGhost[0],.18f);
      }
    }
    MB m=k.mb();
    m.st=S(0x4c4e4d,M_ROOF,.9f);for(auto &q:p.slab) face(m,q,top,true);
    for(auto &q:p.atria) skylight(q,top,true);
    nameboard(p,tGhost[0]);
    if(far) return;
    Finish floor=S(0x8d8a84,M_STONE,.35f),under=S(0x3b4143,M_PLAIN,.9f);
    m.st=floor;for(auto &q:b.tri) {face(m,q,y,true);k.solidPoly(q,y-3,y,SF_CONCRETE);k.solidPoly(q,top-.3f,top,SF_CONCRETE);}
    for(int f=1;f<p.n;f++) slabs(m,p.slab,y+f*p.f,floor,under);
    m.st=under;for(auto &q:p.slab) face(m,q,y+p.n*p.f,false);        // ceiling of the top shops
    partitions(p,in);shops(p,steel,true);flights(p,S(0x34393b,M_METAL,.6f));
    int g2=1;for(auto &e:p.entries) entrance(p,e,g2++,0x1f2628,true,2.95f);
    for(auto &r:p.rails) balustrade(on(r.a,y+r.level*p.f),on(r.b,y+r.level*p.f));
    const float under12=12;
    Finish old=S(0x3d4f4a,M_METAL,.55f);
    for(size_t h=0;h<p.atria.size();h++) {
      vec3 c,u,v;float hu,hv;frameOf(p.atria[h],c,u,v,hu,hv);c.y=y;
      const int n=std::max(2,int(roundf(2*hu/6.2f)));
      for(int i=0;i<=n;i++) for(float e:{-1.f,1.f}) {                // columns along the galleries
        vec3 a=c+u*lerp(-hu,hu,float(i)/n)+v*(e*(hv+.22f));
        ribbed(a,H-.4f,steel,.17f);
        if(i<n) {
          vec3 z=c+u*lerp(-hu,hu,(i+1.f)/n)+v*(e*(hv+.22f));
          for(int f=1;f<=p.n;f++) beam(a+vec3{0,f*p.f-.5f,0},z+vec3{0,f*p.f-.5f,0},.22f,steel);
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
              for(float yy:{8.4f,11.8f}) beam(a+vec3{0,yy,0},z+vec3{0,yy,0},.3f,old);
              m.X=mTrans({0,0,0});m.st=old;
              if(i%2==0) {m.cyl(a+vec3{0,8.5f,0},z+vec3{0,11.6f,0},.05f,.05f,5,false);m.cyl(a+vec3{0,11.6f,0},z+vec3{0,8.5f,0},.05f,.05f,5,false);}
            }
          }
          for(float yy:{8.4f,11.8f}) beam(c+u*x-v*half+vec3{0,yy,0},c+u*x+v*half+vec3{0,yy,0},.3f,old);
          if(i<cells) {                                            // a coal hopper: an inverted steel pyramid
            vec3 o=c+u*(x+3.3f);
            auto ring=[&](float s,float yy){return std::array<vec3,4>{o-u*(3*s)-v*(half*.86f*s)+vec3{0,yy,0},o+u*(3*s)-v*(half*.86f*s)+vec3{0,yy,0},o+u*(3*s)+v*(half*.86f*s)+vec3{0,yy,0},o-u*(3*s)+v*(half*.86f*s)+vec3{0,yy,0}};};
            auto a=ring(1,11.7f),t=ring(.16f,8.3f);
            m.st=S(0x5b4a40,M_METAL,.7f);
            for(int j=0;j<4;j++) {vec3 a0=a[j],a1=a[(j+1)%4],t0=t[j],t1=t[(j+1)%4];m.quad(t0,t1,a1,a0);m.quad(t1,t0,a0,a1);}
            m.cyl(o+vec3{0,7.7f,0},o+vec3{0,8.4f,0},.3f,.5f,10,true);
          }
        }
        for(int i=0;i<cells;i++) {                                 // seats, plants and stands below the frame
          vec3 o=c+u*((i+.5f-cells*.5f)*6.6f);
          if(i%3==1) kiosk(o,u,i,false);
          else {
            float yaw=atan2f(u.z,u.x);
            block(o,{1.3f,.22f,.35f},yaw,S(0x9a7048,M_WOOD,.6f));
            plant(o+u*2.f,2.6f,i);plant(o-u*2.f,2.2f,i+9);
          }
        }
        vec3 w=c-u*(hu-1.3f);                                      // an instrument board from the old control room
        float yaw=atan2f(v.z,v.x);
        block(w,{2.6f,1.3f,.22f},yaw,S(0x55645f,M_METAL,.5f));
        m.X=mAt(w,yaw);
        for(int i=0;i<9;i++) for(int j=0;j<3;j++) for(float e:{-1.f,1.f}) {
          vec3 q{(i-4)*.55f,1.05f+j*.55f,e*.23f};
          m.st=S(0xe6e0cc,M_PLAIN,.4f);m.cyl(q,q+vec3{0,0,e*.03f},.19f,.19f,14,true);
          m.st=S(0x1a1c1c,M_METAL,.4f);m.box(q+vec3{.04f,.05f,e*.04f},{.012f,.09f,.006f});
        }
        m.X=mTrans({0,0,0});
      } else {                                                     // food hall: 17 kiosks along the sides and 3 bars in the middle
        int left=17;
        for(float e:{-1.f,1.f}) {
          int here=e<0?9:8;
          for(int i=0;i<here && left>0;i++,left--) {
            float x=lerp(-hu+1.6f,hu-1.6f,(i+.5f)/here);
            kiosk(c+u*x+v*(e*(hv-1.1f)),v*(-e),i+int(e*3)+3,true);
          }
        }
        for(int i=0;i<3;i++) {
          vec3 o=c+u*((i-1)*hu*.62f);
          bar(o,u,std::min(hu*.2f,3.2f),i);
          for(float x:{-1.f,0.f,1.f}) lampShade(o+u*(x*1.6f)+vec3{0,2.7f,0},y+p.f*2.4f);
        }
      }
    }
    m.X=mTrans({0,0,0});
    int s=0;
    for(auto &q:p.rooms) for(int f=0;f<p.n;f++) stock(q,y+f*p.f,p.f-SLAB,s++);
  }
  void lampShade(vec3 a,float from) {
    MB m=k.mb();m.st=S(0x1b1f20,M_METAL,.5f);
    if(from>a.y) m.cyl(a,{a.x,from,a.z},.012f,.012f,4,false);
    m.cyl(a,a+vec3{0,.26f,0},.34f,.09f,12,true);
    m.st=S(0xffdca0,M_GLOW,.5f,.75f);m.cyl(a-vec3{0,.03f,0},a,.2f,.2f,10,true);
    k.bulbs.push_back(a-vec3{0,.2f,0});
  }
  void kiosk(vec3 o,vec3 face_,int i,bool food) {
    static const unsigned col[]={0x7c3428,0x2f4f48,0xb0863c,0x2b3a52,0x6a4a34,0x52604a};
    float yaw=atan2f(face_.z,face_.x);
    block(o+face_*.45f,{.32f,.55f,1.0f},yaw,S(0x8e6a48,M_WOOD,.6f));
    block(o+face_*.45f+vec3{0,1.1f,0},{.37f,.025f,1.05f},yaw,S(0x2c2f30,M_STONE,.3f),false);
    block(o-face_*.55f,{.12f,1.15f,1.0f},yaw,S(col[(i+6)%6],M_METAL,.5f));
    block(o+vec3{0,2.35f,0},{.95f,.17f,1.05f},yaw,S(col[(i+6)%6],M_METAL,.5f),false);
    block(o+face_*.93f+vec3{0,2.42f,0},{.03f,.07f,.7f},yaw,S(0xffe0ac,M_GLOW,.5f,.6f),false);
    MB m=k.mb();m.X=mAt(o,yaw);
    if(food) for(int j=0;j<5;j++) {m.st=S(col[(i+j+7)%6],M_PLAIN,.6f);m.cyl({.45f,1.13f,-.8f+j*.4f},{.45f,1.2f,-.8f+j*.4f},.09f,.14f,9,true);}
    k.bulbs.push_back(o+vec3{0,2.1f,0});
  }
  void bar(vec3 o,vec3 u,float half,int i) {
    float yaw=atan2f(u.z,u.x);vec3 v{-u.z,0,u.x};
    block(o,{half,.56f,.5f},yaw,S(i%2?0x37474a:0x6e3b2c,M_METAL,.45f));
    block(o+vec3{0,1.12f,0},{half+.12f,.03f,.62f},yaw,S(0xa87a4c,M_WOOD,.4f),false);
    MB m=k.mb();
    static const unsigned glass[]={0x3a5f3c,0x7a4a22,0xb9b19a,0x5a2430};
    for(float x=-half+.3f;x<half-.2f;x+=.28f) {vec3 q=o+u*x+vec3{0,1.15f,0};m.st=S(glass[int(fabsf(x*9))%4],M_PLAIN,.2f);m.cyl(q,q+vec3{0,.24f,0},.04f,.04f,7,true);m.cyl(q+vec3{0,.24f,0},q+vec3{0,.34f,0},.016f,.014f,5,true);}
    for(float x=-half+.4f;x<half;x+=.85f) for(float e:{-1.f,1.f}) {
      vec3 q=o+u*x+v*(e*1.05f);
      m.st=S(0x23282a,M_METAL,.5f);m.cyl(q,q+vec3{0,.74f,0},.025f,.025f,5,false);m.cyl(q,q+vec3{0,.03f,0},.2f,.2f,10,true);
      m.st=S(0x9a6a3e,M_WOOD,.5f);m.cyl(q+vec3{0,.74f,0},q+vec3{0,.8f,0},.19f,.19f,10,true);
    }
  }
  void stock(const OsmWorld::Room &q,float y,float clear,int i) {       // shelves, racks and a till
    if(q.hw<1.2f || q.hd<1.2f) return;
    static const unsigned col[]={0x8a4b3c,0x3f5c68,0xc2a873,0x5c6e4c,0xd8d2c4,0x44434a};
    const vec3 n=on(q.n,0),s{-n.z,0,n.x},c=on(q.c,y);
    const float yaw=atan2f(n.z,n.x),X=q.hd-.25f,Z=q.hw-.25f;
    ceilingLight(c+vec3{0,clear-.05f,0},yaw,{std::min(1.6f,X*.7f),.03f,.07f});
    for(float e:{-1.f,1.f}) {
      vec3 a=c+s*(e*(Z-.15f))-n*.3f;float L=std::min(X-.5f,3.5f);
      if(L<.4f) continue;
      block(a,{L,1.05f,.16f},yaw,S(0x6b563f,M_WOOD,.6f));
      MB m=k.mb();m.X=mAt(a,yaw);
      for(int r=0;r<4;r++) for(float x=-L+.2f;x<L-.1f;x+=.42f) {m.st=S(col[(i+r+int((x+L)*3))%6],M_CLOTH,.8f);m.box({x,.35f+r*.5f,-e*.2f},{.15f,.13f,.07f});}
    }
    if(Z>1.5f && X>1.6f) {
      block(c-n*(X-.7f),{.3f,.5f,.8f},yaw,S(0x34393b,M_METAL,.5f));
      for(int j=0;j<std::min(3,int(X));j++) {
        vec3 a=c+n*(j*1.5f-.4f);
        block(a,{.3f,.42f,.55f},yaw,S(0xa98658,M_WOOD,.6f));
        block(a+vec3{0,.84f,0},{.24f,.06f,.42f},yaw,S(col[(i+j*2)%6],M_CLOTH,.8f),false);
      }
    }
  }
  // ---- Copernicus Science Centre: glass-fibre concrete panels, crater skylights, a garden on the roof, exhibits and the pendulum ----
  void scienceCentre(const House &b) {
    const Plan &p=*b.plan;
    const float y=p.y,top=b.y+b.h,H=top-y;
    static const unsigned tone[]={0x7d4a35,0x8f5a3f,0x6b4636,0x9a6d50,0x75614f,0x84503a,0xa07a5e,0x5f463a};
    Finish in=S(0xd2d0ca,M_PLAIN,.9f),steel=S(0x3a3f41,M_METAL,.4f),raw=S(0xa5a39d,M_STONE,.8f);
    float longest=0;for(auto &s:sidesOf(b)) longest=std::max(longest,s.L);
    int seed=0;
    for(auto &s:sidesOf(b)) {
      std::vector<Hole> doors;
      hull(s,p,top,doors,3.f);
      MB m=k.facade({s.o.x,y,s.o.z},s.r,s.n);
      m.st=S(0x6b675f,M_STONE,.9f);flatWall(m,0,s.L,b.y-2-y,0);
      std::vector<Hole> low=doors,high;
      const int bays=s.L<1.6f?0:std::max(1,int(roundf(s.L/3)));
      const float pitch=bays?s.L/bays:0;
      for(int i=0;i<bays;i++) {
        float a=i*pitch+.08f,c=(i+1)*pitch-.08f;
        bool clash=false;for(auto &d:doors) clash|=c>d.u0-.1f && a<d.u1+.1f;
        if(!clash) low.push_back({a,c,.15f,3.7f,false});
        if((i*7+seed)%5==0) high.push_back({a+.5f,a+1.1f,5.2f,H-1.6f,false});
      }
      strip(m,s.L,0,4,low,raw,in,steel,0x5d7680);
      strip(m,s.L,4,H,high,S(0x7d4a35,M_STONE,.9f),in,steel,0x5d7680);
      Rng r(900+seed++);
      for(float x=0;x<s.L-.05f;) {                                  // upright panels of uneven width, length and shade
        float w=std::min(s.L-x,r.r(.55f,1.5f)),v=4;
        while(v<H+.55f) {
          float h=std::min(H+.6f-v,r.r(1.6f,4.8f));
          bool clash=false;for(auto &q:high) clash|=x+w>q.u0-.02f && x<q.u1+.02f && v+h>q.v0 && v<q.v1;
          float d=.03f+.05f*r.f();
          m.st=S(rgb(tone[r.i(8)])*r.r(.88f,1.1f),M_STONE,.85f);
          if(!clash) m.box({x+w*.5f,v+h*.5f,d*.5f},{w*.5f-.012f,h*.5f-.012f,d*.5f+.01f},16);
          v+=h;
        }
        x+=w;
      }
      if(s.L==longest) {
        MB q=k.facade({s.o.x,y,s.o.z},s.r,s.n);
        decal(q,{s.L*.5f-5,6.6f,.16f},{10,0,0},{0,4.18f,0},tGhost[1],.15f);
      }
    }
    MB m=k.mb();
    m.st=S(0x64803c,M_GRASS,.92f);for(auto &q:p.slab) face(m,q,top,true);
    for(auto &q:p.atria) skylight(q,top,false);
    Rng r(1473);
    for(size_t i=0;i<p.rooms.size();i++) {                           // roof garden and craters
      auto &q=p.rooms[i];
      if(q.hw<1.5f || q.hd<1.5f) continue;
      vec3 c=on(q.c,top);
      if(i%4==0 && std::min(q.hw,q.hd)>2.2f) {
        float R=std::min(q.hw,q.hd)*.8f;
        m.st=S(0x8d8a80,M_STONE,.9f);m.cyl(c,c+vec3{0,1.5f,0},R,R*.62f,18,false);
        m.st=S(0x4c6a74,M_WINDOW,.2f);m.cyl(c+vec3{0,1.32f,0},c+vec3{0,1.36f,0},R*.62f,R*.62f,18,true);
        continue;
      }
      for(int j=0;j<(far?2:5);j++) {
        vec3 a=c+vec3{r.r(-1,1),0,r.r(-1,1)}*1.1f;float h=r.r(.6f,1.7f);
        if(far) m.crown(a+vec3{0,h*.5f,0},{h*.6f,h*.5f,h*.6f},rgb(0x55743a),float(j));
        else Kit::foliage(m,a+vec3{0,h*.5f,0},{h*.6f,h*.5f,h*.6f},34,r,.16f,.12f);
      }
    }
    nameboard(p,tGhost[1]);
    if(far) return;
    Finish floor=S(0x9c9a95,M_STONE,.25f);
    m.st=floor;for(auto &q:b.tri) {face(m,q,y,true);k.solidPoly(q,y-3,y,SF_CONCRETE);k.solidPoly(q,top-.3f,top,SF_GRASS);}
    for(int f=1;f<p.n;f++) slabs(m,p.slab,y+f*p.f,floor,raw);
    m.st=raw;for(auto &q:p.slab) face(m,q,y+p.n*p.f,false);
    partitions(p,in);shops(p,steel,false);flights(p,raw);
    int g2=1;for(auto &e:p.entries) entrance(p,e,g2++,0x2c3436,true,2.95f);
    for(auto &q:p.rails) balustrade(on(q.a,y+q.level*p.f),on(q.b,y+q.level*p.f));
    for(size_t h=0;h<p.atria.size();h++) {
      vec3 c,u,v;float hu,hv;frameOf(p.atria[h],c,u,v,hu,hv);c.y=y;
      const int n=std::max(2,int(roundf(2*hu/8)));
      for(int i=0;i<=n;i++) for(float e:{-1.f,1.f}) {               // round concrete columns
        vec3 a=c+u*lerp(-hu,hu,float(i)/n)+v*(e*(hv+.35f));
        m.st=raw;m.cyl(a,a+vec3{0,H-.3f,0},.32f,.32f,14,false);
        k.solid(SOL_CYL,a,{.32f,0,.32f},0,y,top,top,SF_CONCRETE);
        if(i<n) lampShade(a+u*(hu/n)-v*(e*1.2f)+vec3{0,p.f-.9f,0},y+p.f-.3f);
      }
      if(h==1 || p.atria.size()==1) {
        k.pendulum={c.x,y,c.z};k.pendulumTop=top-.2f;
        m.st=S(0xb7b3a8,M_STONE,.6f);m.cyl(c,c+vec3{0,.1f,0},3.3f,3.3f,36,true);
        m.st=S(0x6e4a34,M_WOOD,.5f);m.cyl(c+vec3{0,.1f,0},c+vec3{0,.115f,0},2.7f,2.7f,36,true);
        for(int i=0;i<36;i++) {
          vec3 a=c+vec3{cosf(i*TAU/36),0,sinf(i*TAU/36)}*2.45f+vec3{0,.11f,0};
          m.st=S(0xd9c07a,M_METAL,.3f);m.cyl(a,a+vec3{0,.16f,0},.02f,.02f,5,true);
        }
        for(int i=0;i<16;i++) {
          float a0=i*TAU/16,a1=(i+1)*TAU/16;
          balustrade(c+vec3{cosf(a0),0,sinf(a0)}*3.7f,c+vec3{cosf(a1),0,sinf(a1)}*3.7f);
        }
        continue;
      }
      int i=0;
      for(float x=-hu+4.5f;x<=hu-4.5f;x+=7.2f) for(float z=-hv+5;z<=hv-5+.1f;z+=7) exhibit(c+u*x+v*z,i++);
    }
    int i=0;
    for(auto &q:p.rooms) for(int f=0;f<p.n;f++) {
      vec3 a=on(q.c,y+f*p.f);
      ceilingLight(a+vec3{0,p.f-SLAB-.05f,0},0,{.9f,.03f,.07f});
      if(q.hw>1.8f && q.hd>1.8f) exhibit(a,i*3+f*5+1);
      i++;
    }
  }
  void exhibit(vec3 c,int i) {
    static const unsigned hue[]={0xd6452e,0xe8a72c,0x2f7f9f,0x5a9a4a,0x8a4a8a,0xe2e0d8};
    MB m=k.mb();
    Finish base=S(0xe4e2dc,M_PLAIN,.6f),metal=S(0x8d9296,M_METAL,.3f,0,.8f);
    const unsigned a=hue[i%6],b=hue[(i+2)%6];
    m.st=base;m.cyl(c,c+vec3{0,.45f,0},1.05f,1.0f,20,true);
    k.solid(SOL_CYL,c,{1.05f,0,1.05f},0,c.y,c.y+2,c.y+2,SF_CONCRETE,true);
    vec3 o=c+vec3{0,.45f,0};
    switch(i%7) {
      case 0:                                                      // meshing gears
        for(int g_=0;g_<2;g_++) {
          vec3 q=o+vec3{g_?.62f:-.42f,g_?.75f:1.0f,0};float R=g_?.42f:.66f;
          m.st=S(g_?b:a,M_PLAIN,.5f);m.cyl(q-vec3{0,0,.06f},q+vec3{0,0,.06f},R,R,24,true);
          for(int t=0,n=g_?12:18;t<n;t++) {float w=t*TAU/n;vec3 d{cosf(w),sinf(w),0};m.cyl(q+d*(R-.02f),q+d*(R+.1f),.05f,.035f,4,true);}
          m.st=metal;m.cyl(q-vec3{0,0,.15f},q+vec3{0,0,.15f},.06f,.06f,8,true);m.cyl({q.x,o.y,q.z-.13f},{q.x,q.y,q.z-.13f},.04f,.04f,6,false);
        }
        break;
      case 1:                                                      // plasma globe
        m.st=S(0x22262a,M_METAL,.4f);m.cyl(o,o+vec3{0,.4f,0},.3f,.2f,14,true);
        m.st=S(0xb060ff,M_GLOW,.4f,.6f);m.ball(o+vec3{0,.95f,0},{.14f,.14f,.14f},12,8);
        for(int t=0;t<9;t++) {vec3 d=norm(vec3{cosf(t*2.4f),sinf(t*1.7f),sinf(t*2.4f)});m.cyl(o+vec3{0,.95f,0},o+vec3{0,.95f,0}+d*.52f,.012f,.004f,3,false);}
        {MB g2(&k.glass);g2.st=S(0xb8b0d0,M_PANE,.05f);g2.ball(o+vec3{0,.95f,0},{.56f,.56f,.56f},20,12);}
        break;
      case 2:                                                      // water vortex
        {MB g2(&k.glass);g2.st=S(0x8fc0d0,M_PANE,.05f);g2.cyl(o,o+vec3{0,2.4f,0},.5f,.5f,20,false);}
        m.st=S(0x9fd4e4,M_PLAIN,.2f);m.cyl(o+vec3{0,.1f,0},o+vec3{0,2.2f,0},.04f,.36f,14,false);
        m.st=metal;m.cyl(o+vec3{0,2.4f,0},o+vec3{0,2.52f,0},.56f,.56f,20,true);
        break;
      case 3:                                                      // double helix
        for(int t=0;t<26;t++) {
          float w=t*.42f,h=t*.09f;vec3 d{cosf(w)*.45f,0,sinf(w)*.45f},q=o+vec3{0,.12f+h,0};
          m.st=S(a,M_PLAIN,.4f);m.ball(q+d,{.075f,.075f,.075f},7,5);m.st=S(b,M_PLAIN,.4f);m.ball(q-d,{.075f,.075f,.075f},7,5);
          m.st=metal;m.cyl(q+d,q-d,.018f,.018f,4,false);
        }
        break;
      case 4:                                                      // planets around the sun, as Copernicus had them
        m.st=S(0xffc23c,M_GLOW,.4f,.6f);m.ball(o+vec3{0,1.1f,0},{.24f,.24f,.24f},14,9);
        m.st=metal;m.cyl(o,o+vec3{0,1.1f,0},.04f,.04f,6,false);
        for(int t=1;t<6;t++) {
          float R=.3f+t*.16f,w=t*2.1f;vec3 h{0,1.1f,0};
          m.st=metal;for(int j=0;j<20;j++) {float e=j*TAU/20,f=(j+1)*TAU/20;m.cyl(o+h+vec3{cosf(e)*R,0,sinf(e)*R},o+h+vec3{cosf(f)*R,0,sinf(f)*R},.008f,.008f,3,false);}
          m.st=S(hue[t],M_PLAIN,.4f);float z=.05f+.012f*(t*3%5);m.ball(o+h+vec3{cosf(w)*R,0,sinf(w)*R},{z,z,z},9,6);
        }
        break;
      case 5:                                                      // sound tubes
        for(int t=0;t<9;t++) {vec3 q=o+vec3{(t-4)*.2f,0,0};m.st=S(hue[t%5],M_METAL,.35f);m.cyl(q,q+vec3{0,2.3f-t*.18f,0},.075f,.075f,10,true);}
        break;
      default:                                                     // parabolic mirror
        m.st=metal;m.cyl(o,o+vec3{0,.7f,0},.06f,.06f,7,false);
        m.st=S(a,M_METAL,.25f,0,.8f);m.cyl(o+vec3{0,1.3f,-.3f},o+vec3{0,1.3f,.05f},.25f,.95f,26,true);
        m.st=S(0xf0eee6,M_PLAIN,.3f);m.ball(o+vec3{0,1.3f,.55f},{.08f,.08f,.08f},8,6);
    }
  }
  void planetarium(const House &b) {                                 // a boulder with facets of red glass
    vec2 c{b.x,b.z};
    static const float ys[]={-2,1.2f,4.5f,8.5f,12,14.2f,15},rs[]={.94f,1.0f,1.02f,.93f,.68f,.34f,.02f};
    const int seg=22;
    auto &q=b.rings[0];
    auto at=[&](int i,int j) {
      float w=(i%seg)*TAU/seg,best=0;vec2 d{cosf(w),sinf(w)};
      for(size_t e=0;e<q.size();e++) {
        vec2 a=q[e]-c,z=q[(e+1)%q.size()]-q[e];float det=d.x*z.y-d.y*z.x;
        if(fabsf(det)<1e-6f) continue;
        float t=(a.x*z.y-a.y*z.x)/det,s=(a.x*d.y-a.y*d.x)/det;
        if(t>0 && s>=0 && s<=1) best=std::max(best,t);
      }
      float bump=1-.05f*((i%seg*7+j*5)%4)/3.f;
      return vec3{c.x+d.x*best*rs[j]*bump,b.y+ys[j]+(j>0&&j<6?.35f*((i%seg*3+j)%3-1):0),c.y+d.y*best*rs[j]*bump};
    };
    MB m=k.mb();
    static const unsigned red[]={0x6e2a26,0x8a3430,0x5a2422,0x7b4038,0x99463c};
    for(int j=0;j<6;j++) for(int i=0;i<seg;i++) {
      vec3 A=at(i,j),B=at(i+1,j),C=at(i+1,j+1),D=at(i,j+1);
      m.st=S(red[(i*5+j*3)%5],M_METAL,.18f,0,.5f);
      uint32_t v=0;
      for(int t=0;t<2;t++) {
        vec3 x=A,yv=t?C:D,z=t?B:C,n=norm(cross(yv-x,z-x));
        v=m.vert(x,n,{x.x,x.y});m.vert(yv,n,{yv.x,yv.y});m.vert(z,n,{z.x,z.y});m.tri(v,v+1,v+2);
      }
    }
    if(!far) for(auto &p:b.tri) k.solidPoly(p,b.y-3,b.y+11,SF_METAL);
  }
