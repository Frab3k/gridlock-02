  // One tile of the OpenStreetMap world. The far version leaves out collision and small objects.
  struct OsmTile {
    Kit &k;
    const OsmWorld &g;
    float x0,x1,z0,z1;
    bool far;
    bool mine(float x,float z) const {return x>=x0 && x<x1 && z>=z0 && z<z1;}
    vec3 normal(float x,float z) const {
      const float e=g.step*.75f;
      return norm(vec3{g.at(x-e,z)-g.at(x+e,z),2*e,g.at(x,z-e)-g.at(x,z+e)});
    }
    void sheet(MB &m,const Poly &p,float lift) {
      if(p.size()<3 || fabsf(polyArea(p))<1e-4f) return;
      const bool rev=polyArea(p)>0;
      uint32_t first=0;
      for(size_t i=0;i<p.size();i++) {
        vec2 q=p[rev?p.size()-1-i:i];
        uint32_t v=m.vert({q.x,g.at(q.x,q.y)+lift,q.y},normal(q.x,q.y),q);
        if(!i) first=v;
      }
      for(uint32_t i=1;i+1<p.size();i++) m.tri(first,first+i,first+i+1);
    }
    // Lay a convex polygon on the ground, cut along the terrain triangles so that it follows them exactly.
    void drape(MB &m,const Poly &in,float lift) {
      vec2 lo{1e9f,1e9f},hi{-1e9f,-1e9f};
      for(vec2 q:in) {lo={std::min(lo.x,q.x),std::min(lo.y,q.y)};hi={std::max(hi.x,q.x),std::max(hi.y,q.y)};}
      if(hi.x<=x0 || lo.x>=x1 || hi.y<=z0 || lo.y>=z1) return;
      if(far) lift*=6;
      const float s=g.step,d=sqrtf(.5f);
      int a=std::max(int((x0-g.tx)/s),int(floorf((lo.x-g.tx)/s))),b=std::min(int((x1-g.tx)/s)-1,int(floorf((hi.x-g.tx)/s)));
      int c=std::max(int((z0-g.tz)/s),int(floorf((lo.y-g.tz)/s))),e=std::min(int((z1-g.tz)/s)-1,int(floorf((hi.y-g.tz)/s)));
      for(int j=c;j<=e;j++) {
        vec2 q{g.tx,g.tz+j*s};
        Poly row=clipPoly(clipPoly(in,q,{0,1}),q+vec2{0,s},{0,-1});
        if(row.size()<3) continue;
        for(int i=a;i<=b;i++) {
          vec2 o{g.tx+i*s,q.y};
          Poly cell=clipPoly(clipPoly(row,o,{1,0}),o+vec2{s,0},{-1,0});
          if(cell.size()<3) continue;
          sheet(m,clipPoly(cell,o,{d,-d}),lift);
          sheet(m,clipPoly(cell,o,{-d,d}),lift);
        }
      }
    }
    void ribbon(MB &m,const OsmWorld::Ring &p,float w,float lift) {
      for(size_t i=0;i+1<p.size();i++) {
        vec2 a=p[i],b=p[i+1];
        if(len(b-a)<.02f) continue;
        vec2 d=norm(b-a),n=vec2{-d.y,d.x}*(w*.5f);
        drape(m,{a-n,b-n,b+n,a+n},lift);
        if(i && w>1) {
          Poly disc;
          for(int j=0;j<8;j++) disc.push_back(a+vec2{cosf(j*TAU/8),sinf(j*TAU/8)}*(w*.5f));
          drape(m,disc,lift);
        }
      }
    }
    void ground() {
      MB m=k.mb();
      for(float z=z0;z<z1-.1f;z+=g.step) for(float x=x0;x<x1-.1f;x+=g.step) {
        const float s=g.step;
        const float top=std::max({g.at(x,z),g.at(x+s,z),g.at(x,z+s),g.at(x+s,z+s)});
        if(top<-5) continue;
        bool steep=normal(x+s/2,z+s/2).y<.955f || !(x>=g.x0 && x<g.x1 && z>=g.z0 && z<g.z1);
        bool quay=top>-1.6f && std::min({g.at(x,z),g.at(x+s,z),g.at(x,z+s),g.at(x+s,z+s)})<-1.6f;
        m.st=quay ? S(0x9d978a,M_STONE,.85f) : steep ? S(0x6d8447,M_GRASS,.9f) : S(0xaaa59a,M_PAVER,.84f);
        sheet(m,{{x,z},{x+s,z},{x+s,z+s}},0);
        sheet(m,{{x,z},{x+s,z+s},{x,z+s}},0);
      }
      for(auto &a:g.areas) {
        const std::string &t=a.kind;
        float lift=t=="plaza" ? .02f : t=="water" ? .03f : t=="sand" || t=="pitch" ? .025f : .015f;
        m.st=t=="water" ? S(0x35646a,M_RIVER,.05f,0,.3f) : t=="plaza" ? S(0xbab3a4,M_PAVER,.8f) : t=="sand" ? S(0xb7a27a,M_PLAIN,.95f) :
             t=="pitch" ? S(0x7c5a48,M_PLAIN,.9f) : S(t=="wood" ? 0x5f7a40 : 0x718849,M_GRASS,.9f);
        for(auto &p:a.tri) drape(m,p,lift);
      }
      for(auto &r:g.roads) {
        const std::string &t=r.kind;
        if(far && t!="road" && t!="rail") continue;
        if(t=="road") {
          m.st=S(0x55585a,M_ASPHALT,.84f);ribbon(m,r.p,r.width,.05f);
          if(!far && r.width>5.4f) marks(m,r.p);
        } else if(t=="rail") {
          m.st=S(0x6f675c,M_ROOF,.95f);ribbon(m,r.p,3.2f,.045f);
          m.st=S(0xa3a3a0,M_METAL,.4f);
          for(float o:{-.72f,.72f}) ribbon(m,shifted(r.p,o),.09f,.1f);
        } else if(t=="cycle") {m.st=S(0x8d5a4c,M_ASPHALT,.85f);ribbon(m,r.p,r.width,.04f);}
        else if(t=="steps") {
          m.st=S(0xb9b2a2,M_STONE,.85f);ribbon(m,r.p,r.width,.045f);
          m.st=S(0x7d786d,M_STONE,.85f);
          stripes(r.p,.7f,[&](vec2 a,vec2 d) {vec2 n=vec2{-d.y,d.x}*(r.width*.5f),e=d*.07f;drape(m,{a-n-e,a-n+e,a+n+e,a+n-e},.06f);});
        } else {m.st=S(0xc2bcae,M_PAVER,.8f);ribbon(m,r.p,r.width,.035f);}
      }
    }
    static OsmWorld::Ring shifted(const OsmWorld::Ring &p,float o) {
      OsmWorld::Ring r;
      for(size_t i=0;i<p.size();i++) {
        vec2 d=norm(p[std::min(i+1,p.size()-1)]-p[i?i-1:0]);
        r.push_back(p[i]+vec2{-d.y,d.x}*o);
      }
      return r;
    }
    template<class F> static void stripes(const OsmWorld::Ring &p,float every,F &&f) {
      for(size_t i=0;i+1<p.size();i++) {
        float L=len(p[i+1]-p[i]);
        if(L<.1f) continue;
        vec2 d=norm(p[i+1]-p[i]);
        for(float s=every/2;s<L;s+=every) f(p[i]+d*s,d);
      }
    }
    void marks(MB &m,const OsmWorld::Ring &p) {
      m.st=S(0xf2ead2,M_PLAIN,.8f);
      stripes(p,8,[&](vec2 a,vec2 d) {vec2 n=vec2{-d.y,d.x}*.065f,e=d*1.5f;drape(m,{a-n-e,a-n+e,a+n+e,a+n-e},.065f);});
    }
    void house(const OsmWorld::House &b,int seed) {
      const float base=b.y,H=b.h;
      const int n=std::max(1,int(roundf((H-b.low)/3.3f)));
      Lot l{};
      l.mat=b.mat==1?M_CURTAIN:M_FACADE;l.F=l.G=(H-b.low)/n;l.wall=b.wall;l.style=b.style;l.seed=seed%150;l.H=H;
      size_t longest=0;float best=0;
      for(size_t i=0;i<b.rings[0].size();i++) {
        float L=len(b.rings[0][(i+1)%b.rings[0].size()]-b.rings[0][i]);
        if(L>best) {best=L;longest=i;}
      }
      for(size_t r=0;r<b.rings.size();r++) {
        auto &q=b.rings[r];
        float side=(polyArea(q)>0?1.f:-1.f)*(r?-1.f:1.f);
        for(size_t i=0;i<q.size();i++) {
          vec2 a=q[i],c=q[(i+1)%q.size()],d=c-a;
          float L=len(d);
          if(L<.05f) continue;
          vec3 out=vec3{d.y,0,-d.x}*(side/L),right{out.z,0,-out.x};
          vec2 o=d.x*right.x+d.y*right.z>0?a:c;
          MB m=k.facade({o.x,base,o.y},right,out);
          if(b.mat<2 && L>2.2f) windows(m,l,L,0,L,b.low,H);
          else {m.st=S(b.wall,M_PLAIN,.9f);flatWall(m,0,L,b.low,H);}
          m.st=S(rgb(b.wall)*.62f,M_STONE,.9f);
          if(b.low<1) flatWall(m,0,L,-2,0);
          if(far || L<1) continue;
          m.box({L*.5f,H-.12f,.07f},{L*.5f+.07f,.17f,.09f});
          if(b.low<1 && b.mat<2) m.box({L*.5f,.35f,.03f},{L*.5f,.35f,.04f});
          if(!r && i==longest && b.mat<2 && L>5) {
            float y=std::max(0.f,g.at((a.x+c.x)/2+out.x,(a.y+c.y)/2+out.z)-base);
            m.st=S(0x3a2c22,M_WOOD,.6f);m.box({L*.5f,y+1.25f,.05f},{.8f,1.25f,.07f});
            m.st=S(0xcfc6b2,M_STONE,.8f);m.box({L*.5f,y+2.62f,.12f},{1.05f,.1f,.22f});
            int sign=b.name=="Elektrownia Powi\u015ble"?0:b.name=="Centrum Nauki Kopernik"?1:-1;
            if(sign>=0) decal(m,{L*.5f-std::min(5.f,L*.45f),H-5.2f,.13f},{std::min(10.f,L*.9f),0,0},{0,std::min(10.f,L*.9f)*.418f,0},tGhost[sign],.12f);
          }
        }
      }
      MB m=k.mb();
      static const unsigned roof[]={0x5d5c59,0x6d6860,0x74503f,0x57595d};
      m.st=S(b.name.find("Biblioteka Uniw")==0?0x5f7a40:roof[seed%4],b.name.find("Biblioteka Uniw")==0?M_GRASS:M_ROOF,.92f);
      for(auto &p:b.tri) {
        const bool rev=polyArea(p)>0;
        uint32_t first=0;
        for(size_t i=0;i<p.size();i++) {
          vec2 q=p[rev?p.size()-1-i:i];
          uint32_t v=m.vert({q.x,base+H,q.y},{0,1,0},q);
          if(!i) first=v;
        }
        for(uint32_t i=1;i+1<p.size();i++) m.tri(first,first+i,first+i+1);
        if(!far) k.solidPoly(p,b.low<1?base-3:base+b.low,base+H,SF_CONCRETE);
      }
    }
#include "interiors.inc"
    // A house with a floor plan has a tile of its own; its street tile keeps a solid block in its place until that is loaded.
    void whole(int i) {
      const House &b=g.houses[i];
      const std::string &t=b.plan->kind;
      if(t=="mall") powerStation(b);
      else if(t=="science") scienceCentre(b);
      else if(far) house(b,i+1);
      else enterable(b,i+1);
    }
    void deck(const OsmWorld::Deck &d) {
      const float w=d.width*.5f;
      const bool cable=d.name.find("Most \u015awi")==0,road=d.kind=="road",rail=d.kind=="rail";
      MB m=k.mb();
      for(size_t i=0;i+1<d.p.size();i++) {
        vec3 A=d.p[i],B=d.p[i+1];
        float L=len(flat(B-A));
        if(L<.05f) continue;
        vec3 dir=flat(B-A)*(1/L),n{-dir.z,0,dir.x};
        const int parts=std::max(1,int(ceilf(L/14)));
        for(int j=0;j<parts;j++) {
          vec3 a=lerp(A,B,float(j)/parts),b=lerp(A,B,float(j+1)/parts),c=(a+b)*.5f;
          if(!mine(c.x,c.z)) continue;
          auto strip=[&](float s,float t,float up,float thick,unsigned col,Mat mat) {
            m.st=S(col,mat,.8f);
            vec3 u{0,up,0},v{0,up-thick,0};
            vec3 p=a+n*s,q=b+n*s,r=b+n*t,o=a+n*t;           // n is to the right of dir seen from above
            m.quad(o+u,r+u,q+u,p+u);m.quad(p+v,q+v,r+v,o+v);
            m.quad(p+u,q+u,q+v,p+v);m.quad(r+u,o+u,o+v,r+v);
          };
          strip(-w,w,0,rail||road?1.1f:.45f,rail?0x6f675c:road?0x55585a:0xb4ae9e,rail?M_ROOF:road?M_ASPHALT:M_PAVER);
          if(cable) for(float s:{-1.f,1.f}) strip(s>0?w-5:-w,s>0?w:-w+5,.03f,.03f,0xc2bcae,M_PAVER);
          if(rail) for(float o:{-.72f,.72f}) strip(o-.05f,o+.05f,.1f,.1f,0xa3a3a0,M_METAL);
          if(cable) for(float o:{0.f,-3.6f,3.6f}) {
            m.st=S(0xf2ead2,M_PLAIN,.8f);
            vec3 e=dir*1.5f,f=n*.07f,q=c+n*o+vec3{0,.02f,0};
            m.quad(q-e+f,q+e+f,q+e-f,q-e-f);
          }
          if(far) continue;
          float yaw=atan2f(dir.z,dir.x),half=L/parts*.5f+.12f;
          bool up=b.y>=a.y;
          k.solid(SOL_WEDGE,c,{half,0,w},up?yaw:yaw+PI,std::min(a.y,b.y)-(rail||road?1.1f:.45f),std::min(a.y,b.y),std::max(a.y,b.y),SF_CONCRETE);
          const bool high=g.at(c.x,c.z)<c.y-1.2f;
          if(high) for(float s:{-1.f,1.f}) {
            vec3 p=a+n*(s*(w-.08f)),q=b+n*(s*(w-.08f)),h{0,1.1f,0};
            m.st=S(0x506273,M_METAL,.5f);
            m.cyl(p+h,q+h,.04f,.04f,5,false);m.cyl(p+h*.55f,q+h*.55f,.025f,.025f,4,false);
            for(int t=0;t<7;t++) {vec3 o=lerp(p,q,t/7.f);m.cyl(o,o+h,.028f,.028f,4,false);}
            k.solid(SOL_BOX,(p+q)*.5f,{half,0,.06f},yaw,std::min(a.y,b.y)-.3f,c.y+1.1f,c.y+1.1f,SF_METAL,true);
          }
          float land=g.at(c.x,c.z);
          if(!cable && (rail||road) && j%3==1 && land<c.y-3) {
            m.st=S(0x887f73,M_STONE,.9f);
            m.cyl({c.x,land-1,c.z},{c.x,c.y-1,c.z},1.1f,1.1f,10,false);
            k.solid(SOL_CYL,c,{1.1f,0,1.1f},0,land-1,c.y-1,c.y-1,SF_CONCRETE);
          }
        }
        if(cable) {                                          // the tower position follows the earlier model, it is not mapped in OSM
          vec3 q=lerp(A,B,.72f);
          if(!mine(q.x,q.z)) continue;
          m.st=S(0xe4e3d8,M_METAL,.5f);
          vec3 top=q+vec3{0,78,0};
          for(float s:{-1.f,1.f}) {
            vec3 foot=q+n*(s*(w+1.6f));
            m.cyl({foot.x,-9,foot.z},top+n*(s*1.4f),1.9f,1.0f,10,true);
            k.solid(SOL_CYL,foot,{1.9f,0,1.9f},0,-9,q.y+12,q.y+12,SF_METAL);
            for(int t=1;t<=12;t++) for(int side:{-1,1}) {
              vec3 at=lerp(q,side<0?A:B,t/12.6f)+n*(s*(w-.4f));
              m.cyl(at,top-vec3{0,24-1.9f*t,0},.09f,.09f,4,false);
            }
          }
        }
      }
    }
    void lamp(vec2 p) {
      MB m=k.mb();
      vec3 a{p.x,g.at(p.x,p.y),p.y},b=a+vec3{0,5.2f,0};
      m.st=S(0x33383b,M_METAL,.5f);m.cyl(a,b,.075f,.05f,8,true);
      m.st=S(0xffe2b0,M_GLOW,.5f,.55f);m.cyl(b,b+vec3{0,.42f,0},.16f,.22f,8,true);
      k.emit.push_back({6,b+vec3{0,.2f,0}});
      k.solid(SOL_CYL,a,{.09f,0,.09f},0,a.y-.5f,b.y,b.y,SF_METAL,true);
    }
    void border() {
      auto wall=[&](vec2 a,vec2 b) {
        vec2 c=(a+b)*.5f;
        if(!mine(c.x,c.y)) return;
        float L=len(b-a),yaw=atan2f(b.y-a.y,b.x-a.x),y=std::max(g.at(a.x,a.y),g.at(b.x,b.y));
        k.solid(SOL_BOX,{c.x,0,c.y},{L*.5f+.1f,0,.6f},yaw,-9,y+60,y+60,SF_BRICK);
        if(y<-1.6f) return;
        MB m=k.mb();m.X=mAt({c.x,y+.6f,c.y},yaw);m.st=S(0x4f6b3c,M_GRASS,.95f);
        m.box({0,0,0},{L*.5f,1.5f,.55f});
      };
      for(float x=g.x0;x<g.x1;x+=4) {wall({x,g.z0},{x+4,g.z0});wall({x,g.z1},{x+4,g.z1});}
      for(float z=g.z0;z<g.z1;z+=4) {wall({g.x0,z},{g.x0,z+4});wall({g.x1,z},{g.x1,z+4});}
    }
    void build() {
      ground();
      int seed=0;
      for(auto &b:g.houses) {
        seed++;
        if(!mine(b.x,b.z)) continue;
        if(b.name.find("Planetarium")!=std::string::npos) planetarium(b);
        else if(!b.plan) house(b,seed);
        else if(!far) {
          k.blocks.push_back({seed-1,int(k.sol.size()),int(b.tri.size()),b.y-3,b.y+b.h});
          for(auto &p:b.tri) k.solidPoly(p,b.y-3,b.y+b.h,SF_CONCRETE);
        }
      }
      for(auto &d:g.decks) deck(d);
      if(!far) {
        border();
        for(vec2 p:g.lamps) if(mine(p.x,p.y)) lamp(p);
        for(vec2 p:g.benches) if(mine(p.x,p.y)) k.bench(p.x,p.y,PI/2);
        auto &l=g.ladder;
        if(mine(l.at.x,l.at.z)) {
          MB m=k.facade(l.at,{l.out.z,0,-l.out.x},l.out);
          k.escapeLite(m,0,3,l.ground,l.floors,l.rise,7);
        }
      }
      MB m=k.mb();
      for(auto &q:g.bushes) if(mine(q.p.x,q.p.y)) {
        const vec3 c{q.p.x,g.at(q.p.x,q.p.y),q.p.y};
        Rng r(int(fabsf(c.x*31+c.z*17)));
        const vec3 leaf=rgb(r.i(2)?0x4d6e35:0x5c7f3e);
        if(!q.kind) {
          if(far) m.crown(c+vec3{0,q.size*.45f,0},{q.size*.6f,q.size*.55f,q.size*.6f},leaf,c.x);
          else {
            m.crown(c+vec3{0,q.size*.42f,0},{q.size*.45f,q.size*.45f,q.size*.45f},leaf*.75f,c.x);
            Kit::foliage(m,c+vec3{0,q.size*.5f,0},{q.size*.65f,q.size*.5f,q.size*.65f},40,r,.13f+.05f*q.size,r.i(4)?0.f:.2f);
          }
          continue;
        }
        const vec3 d{cosf(q.angle),0,sinf(q.angle)};
        const float a=g.at(c.x-d.x*q.size*.5f,c.z-d.z*q.size*.5f),b=g.at(c.x+d.x*q.size*.5f,c.z+d.z*q.size*.5f),low=std::min({a,b,c.y});
        if(q.kind==1) {
          const float h=std::max({a,b,c.y})+.95f-low;
          m.X=mAt({c.x,low,c.z},q.angle);m.st=S(leaf*.8f,M_GRASS,.95f);
          m.box({0,h*.5f,0},{q.size*.52f,h*.5f,.3f},4);m.X=mTrans({0,0,0});
          if(!far) {
            for(int i=0;i<4;i++) Kit::foliage(m,{c.x+d.x*q.size*(i-1.5f)*.27f,low+h*.6f,c.z+d.z*q.size*(i-1.5f)*.27f},{.36f,h*.45f,.36f},16,r,.12f);
            k.solid(SOL_BOX,c,{q.size*.5f,0,.28f},q.angle,low-.5f,low+h,low+h,SF_GRASS,true);
          }
        } else if(!far) {
          m.X=mAt({c.x,low,c.z},q.angle);m.st=S(0x4a3828,M_ROOF,.95f);
          m.box({0,.02f+(c.y-low),0},{q.size*.5f,.06f,.36f},4);m.X=mTrans({0,0,0});
          for(int i=0;i<4;i++) Kit::foliage(m,{c.x+d.x*q.size*(i-1.5f)*.25f,c.y+.24f,c.z+d.z*q.size*(i-1.5f)*.25f},{.34f,.2f,.3f},13,r,.1f,.45f);
        }
      }
      for(auto &t:g.trees) if(mine(t.x,t.y)) {
        int s=17+int(fabsf(t.x*5+t.y*13));
        unsigned leaf=s%3==0?0x52733a:s%3==1?0x5e803f:0x4b6a38;
        if(!far) {
          k.tree(t.x,t.y,t.z,leaf,s,false,170);
          m.crown({t.x,g.at(t.x,t.y)+t.z*.68f,t.y},{t.z*.2f,t.z*.2f,t.z*.2f},rgb(leaf)*.8f,t.x);
          continue;
        }
        m.st=S(leaf,M_GRASS,.9f);
        m.crown({t.x,g.at(t.x,t.y)+t.z*.62f,t.y},{t.z*.27f,t.z*.36f,t.z*.27f},rgb(leaf)*.9f,t.x);
      }
    }
  };
  // Water, and a plain backdrop past the edge of the elevation data.
  void osmBackdrop() {
    const OsmWorld &g=*::city.osm;
    MB m=mb();
    m.st=S(0x35646a,M_RIVER,.05f,0,.3f);
    for(float x=-3000;x<3000;x+=200) for(float z=-3000;z<3000;z+=200)
      m.quad({x,WATER_Y,z+200},{x+200,WATER_Y,z+200},{x+200,WATER_Y,z},{x,WATER_Y,z});
    const float X0=g.tx,Z0=g.tz,X1=X0+(g.nx-1)*g.step,Z1=Z0+(g.nz-1)*g.step;
    Rng r(1944);
    for(float x=-3000;x<3000;x+=100) for(float z=-3000;z<3000;z+=100) {
      vec2 c{x+50,z+50};
      if(c.x>X0 && c.x<X1 && c.y>Z0 && c.y<Z1) continue;
      if(fabsf(c.x-(410+.82f*c.y))<330) continue;            // keep the river open upstream and downstream
      float y=OsmWorld::east(c.x,c.y)?3.f:c.x<X0+100?24.f:5.f;
      m.st=S(0x6d7a55,M_GRASS,.95f);
      m.bbox({x,-6,z},{x+100,y,z+100});
      if(len(c)>2300) continue;
      for(int i=0;i<3;i++) {
        float w=r.r(9,17),d=r.r(7,13),h=r.r(9,24),X=x+r.r(20,80),Z=z+r.r(20,80);
        m.st=S(PLASTER_FAR[r.i(4)],M_PLAIN,.9f);
        m.bbox({X-w,y-1,Z-d},{X+w,y+h,Z+d},4);
      }
    }
  }
  static constexpr unsigned PLASTER_FAR[4]={0xb9ab95,0xc9c0b0,0xa9a194,0xbda184};
