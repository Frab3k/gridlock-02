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
#include "rail.inc"
    void sheet(MB &m,const Poly &p,float lift) {outside(p,0,[&](const Poly &q) {lay(m,q,lift);});}
    void lay(MB &m,const Poly &p,float lift) {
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
        float lift=t=="plaza" || t=="parking" ? .02f : t=="bed" ? .03f : t=="water" ? .03f : t=="sand" || t=="pitch" ? .025f : .015f;
        m.st=t=="water" ? S(0x35646a,M_RIVER,.05f,0,.3f) : t=="plaza" ? S(0xbab3a4,M_PAVER,.8f) : t=="sand" ? S(0xb7a27a,M_PLAIN,.95f) :
             t=="pitch" ? S(0x7c5a48,M_PLAIN,.9f) : t=="bed" ? S(0x4a3626,M_ROOF,.95f) : t=="parking" ? S(0x66696a,M_ASPHALT,.86f) : S(t=="wood" ? 0x55703a : 0x7fa547,M_GRASS,.9f);
        for(auto &p:a.tri) drape(m,p,lift);
      }
      if(!far) {                                                     // a stone edge between grass and pavement
        m.st=S(0xc9c4b6,M_STONE,.85f);
        for(auto &r:g.rims) ribbon(m,r,.17f,.03f);
        for(auto &r:g.roads) if(r.kind=="road") ribbon(m,r.p,r.width+.42f,.042f);
        else if(r.kind=="walk") ribbon(m,r.p,r.width+.2f,.032f);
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
    void crossings() {
      MB m=k.mb();
      for(auto &z:g.zebra) {
        if(fabsf(z.p.x-(x0+x1)/2)>(x1-x0)/2+20 || fabsf(z.p.y-(z0+z1)/2)>(z1-z0)/2+20) continue;
        const vec2 d{cosf(z.angle),sinf(z.angle)},n{-d.y,d.x};
        const int bars=std::max(2,int((z.width-.3f)/1.0f));
        m.st=S(0xf3f1e8,M_PLAIN,.75f);
        for(int i=0;i<bars;i++) {
          const vec2 c=z.p+n*((i-(bars-1)*.5f)*z.width/bars),e=d*2.f,f=n*.25f;
          drape(m,{c-e-f,c+e-f,c+e+f,c-e+f},.068f);
        }
      }
      if(far) return;
      m.st=S(0xf3f1e8,M_PLAIN,.75f);
      for(auto &j:gMap.node) if(j.signal) for(int i:j.in) {            // stop lines
        const Lane &l=gMap.lane[i];
        vec3 d;const vec3 p=gMap.at(i,l.len,&d);
        if(p.x<x0-6 || p.x>x1+6 || p.z<z0-6 || p.z>z1+6) continue;
        const vec2 c=vec2{p.x,p.z}+vec2{d.x,d.z}*.5f,e=vec2{d.x,d.z}*.2f,n=vec2{-d.z,d.x}*1.5f;
        drape(m,{c-e-n,c+e-n,c+e+n,c-e+n},.068f);
        if(l.right<0) {vec3 h;const vec3 q=Kit::signalPost(i,h);if(mine(q.x,q.z)) k.prop(PR_SIGPOLE,q,atan2f(-h.z,-h.x));}
      }
      for(auto &j:gMap.node) if(j.exit && j.p.x>g.x0 && j.p.x<g.x1 && j.p.z>g.z0 && j.p.z<g.z1 && mine(j.p.x,j.p.z)) {     // the mouth of a tunnel
        const int i=j.in.empty()?j.out.empty()?-1:j.out[0]:j.in[0];
        if(i<0) continue;
        vec3 d;gMap.at(i,j.in.empty()?0:gMap.lane[i].len,&d);
        const float w=gMap.road[gMap.lane[i].road].hw+.6f,yaw=atan2f(d.z,d.x);
        const vec3 at=onGround(j.p)+norm(flat(d))*(j.in.empty()?-1.5f:1.5f);
        m.X=mAt(at,yaw);
        m.st=S(0x08090a,M_PLAIN,1);m.box({0,2.3f,0},{.6f,2.6f,w});
        m.st=S(0x9a968c,M_STONE,.9f);
        for(float s:{-1.f,1.f}) m.box({0,2.4f,s*(w+.35f)},{1.2f,2.8f,.35f});
        m.box({0,5.2f,0},{1.2f,.6f,w+.7f});
        m.X=mat4();
        k.solid(SOL_BOX,at,{.6f,0,w+.7f},yaw,at.y-1,at.y+5.8f,at.y+5.8f,SF_CONCRETE);
      }
    }
    vec3 onGround(vec3 p) const {p.y=g.at(p.x,p.z);return p;}
    vec3 onGround(vec2 p) const {return {p.x,g.at(p.x,p.y),p.y};}
    // Polish road signs; the face looks along +x.
    void stopPost(const OsmWorld::Thing &t) {                        // the post of a bus stop: pictogram, name, lines and a timetable
      MB m=k.mb();
      const vec3 f=yawDir(t.yaw),q{-f.z,0,f.x},at=onGround(vec2{t.p.x,t.p.y}+vec2{f.x,f.z}*3.0f-vec2{q.x,q.z}*.55f);
      m.X=mAt(at,t.yaw);
      m.st=S(0x3a3f44,M_METAL,.45f,0,.4f);m.cyl({0,-.3f,0},{0,3.05f,0},.04f,.04f,18,true);m.cyl({0,0,0},{0,.09f,0},.11f,.09f,18,true);
      m.roundBox({0,2.55f,.34f},{.035f,.46f,.32f},.02f);m.roundBox({0,1.94f,.52f},{.028f,.11f,.50f},.015f);m.roundBox({0,1.28f,.22f},{.028f,.36f,.20f},.015f);
      const auto n=tStopName.find(g.streetAt(t.p));
      for(float s:{-1.f,1.f}) {
        const float x=s*.0365f;
        decal(m,{x,2.11f,s>0?.65f:.03f},{0,0,-s*.62f},{0,.88f,0},tBusStop,.10f);
        if(n!=tStopName.end()) decal(m,{s*.0295f,1.845f,s>0?1.01f:.03f},{0,0,-s*.98f},{0,.19f,0},n->second,.08f);
        decal(m,{s*.0295f,.94f,s>0?.41f:.03f},{0,0,-s*.38f},{0,.68f,0},tTimes,.06f);
      }
      k.solid(SOL_CYL,at,{.06f,0,.06f},0,at.y-.3f,at.y+3,at.y+3,SF_METAL);
    }
    static constexpr float YOUNG[4]={4.2f,4.9f,5.5f,3.7f};                       // heights of the young trees
    // The models of what gives way to a car: young trees and road signs. They stand on y=0 and look along +x.
    void model(int kind) {
      if(kind>=PR_ROADSIGN && kind<PR_ROADSIGN+12) {roadSign(kind-PR_ROADSIGN);return;}
      if(kind<PR_SAPLING || kind>=PR_SAPLING+4) return;
      static const unsigned leaf[]={0x86a24a,0x9a5a4a,0x7c9a52,0xc98a9a};
      const int i=kind-PR_SAPLING;const float h=YOUNG[i];
      k.tree(0,0,h,leaf[i],51+i*7,false,170);
      k.sol.clear();k.solid(SOL_CYL,{0,0,0},{.10f,0,.10f},0,-.3f,2.6f,2.6f,SF_WOOD,true);
      MB m=k.mb();m.crown({0,h*.68f,0},{h*.2f,h*.2f,h*.2f},rgb(leaf[i])*.8f,i*3.f);
    }
    void roadSign(int kind) {
      MB m=k.mb();
      m.st=S(0x9aa0a2,M_METAL,.5f,0,.5f);
      m.cyl({0,0,0},{0,2.75f,0},.032f,.032f,7,true);
      const vec3 c{.045f,2.42f,0};
      auto face=[&](unsigned col,std::vector<vec2> p,float x) {       // p: to the right and up, seen from the front
        for(int back=0;back<(x<.02f?2:1);back++) {
          m.st=back?S(0x8a8e90,M_METAL,.6f):S(col,M_PLAIN,.5f,.08f);
          uint32_t first=0;
          for(size_t i=0;i<p.size();i++) {
            const vec2 q=p[back?p.size()-1-i:i];
            const uint32_t v=m.vert(c+vec3{x-back*.012f,q.y,-q.x},{back?-1.f:1.f,0,0},q);
            if(!i) first=v;
          }
          for(uint32_t i=1;i+1<p.size();i++) m.tri(first,first+i,first+i+1);
        }
      };
      auto round=[](float r,int n=20,float turn=0) {std::vector<vec2> p;for(int i=0;i<n;i++) p.push_back({cosf(turn+TAU*i/n)*r,sinf(turn+TAU*i/n)*r});return p;};
      auto box=[](float w,float h) {return std::vector<vec2>{{-w,-h},{w,-h},{w,h},{-w,h}};};
      auto print=[&](int i,float w,float h) {decal(m,c+vec3{.012f,-h,w},{0,0,-2*w},{0,2*h,0},tPolish[i],.08f);};
      const unsigned red=0xb3161c,blue=0x1a4fa0,white=0xf6f6f2,yellow=0xf4c21a;
      switch(kind) {
        case 0: face(blue,box(.3f,.3f),0);print(0,.3f,.3f);break;
        case 1: face(red,{{0,-.36f},{.4f,.33f},{-.4f,.33f}},0);face(yellow,{{0,-.22f},{.28f,.26f},{-.28f,.26f}},.008f);break;
        case 2: face(red,round(.38f,8,PI/8),0);print(5,.3f,.135f);break;
        case 3: face(white,round(.42f,4),0);face(yellow,round(.31f,4),.008f);break;
        case 4: case 5: face(red,round(.35f),0);face(white,round(.27f),.008f);print(kind+2,.18f,.125f);break;
        case 6: face(red,round(.35f),0);face(blue,round(.28f),.006f);face(red,{{-.23f,.16f},{.16f,-.23f},{.23f,-.16f},{-.16f,.23f}},.010f);break;
        case 7: face(blue,box(.3f,.3f),0);print(1,.3f,.3f);break;
        case 8: face(white,round(.35f),0);face(blue,round(.33f),.006f);print(2,.22f,.165f);break;
        case 9: face(blue,box(.3f,.3f),0);print(3,.3f,.3f);break;
        case 10: face(red,round(.35f),0);face(white,box(.25f,.055f),.008f);break;
        default: face(blue,box(.3f,.3f),0);print(4,.3f,.3f);
      }
      k.solid(SOL_CYL,{0,0,0},{.05f,0,.05f},0,-.3f,2.75f,2.75f,SF_METAL,true);
    }
    void flowers(MB &m,vec3 c,float a,float b,float angle,int n,Rng &r) {
      const vec3 d{cosf(angle),0,sinf(angle)},s{-d.z,0,d.x};
      static const unsigned col[]={0xd8304a,0xf2b21e,0xf4ecdf,0x9a4fb8,0xe8709c,0xf07a28};
      const unsigned one=col[r.i(6)],two=col[r.i(6)];
      for(int i=0;i<n;i++) {
        const float t=r.r(0,TAU),q=sqrtf(r.f());
        const vec3 p=c+d*(cosf(t)*q*a)+s*(sinf(t)*q*b)+vec3{0,r.r(.10f,.3f),0};
        const vec3 nn=norm(r.dir()+vec3{0,1.4f,0}),u=norm(cross(nn,r.dir())),w=cross(nn,u);
        const float z=r.r(.09f,.17f);
        m.st=S(r.chance(.55f)?rgb(q<.55f?one:two):rgb(0x4c7a30)*r.r(.7f,1.2f),M_LEAF);
        m.quadUV(p-u*z-w*z,p+u*z-w*z,p+u*z+w*z,p-u*z+w*z,{0,0,1,1});
      }
    }
    void bed(const OsmWorld::Bed &b) {
      MB m=k.mb();
      const int n=far?8:18;
      const vec2 d{cosf(b.angle),sinf(b.angle)},s{-d.y,d.x};
      Poly in;
      for(int i=0;i<n;i++) in.push_back(b.p+d*(cosf(i*TAU/n)*b.a)+s*(sinf(i*TAU/n)*b.b));
      m.st=S(far?0x8a5a4a:0x4a3626,M_ROOF,.95f);
      drape(m,in,.03f);
      if(far) return;
      m.st=S(0xd6d0c0,M_STONE,.8f);
      for(int i=0;i<n;i++) {
        const vec3 p=onGround(in[i]),q=onGround(in[(i+1)%n]),c=(p+q)*.5f;
        m.X=mAt(c,atan2f(q.z-p.z,q.x-p.x));
        m.box({0,.07f,0},{len(flat(q-p))*.5f+.03f,.09f,.075f},4);
      }
      m.X=mat4();
      Rng r(int(fabsf(b.p.x*7+b.p.y*3))+5);
      flowers(m,onGround(b.p),b.a*.9f,b.b*.9f,b.angle,int(26*b.a*b.b),r);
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
    // What stands out from the face of a house: a cornice on blocks, corner stones, mouldings between the floors, a rainwater pipe.
    void relief(MB &m,float L,float y0,float y1,int floors,float rise,vec3 wall,bool pipe,const std::vector<std::pair<float,float>> &doors) {
      if(far || L<1.6f || y1-y0<2.6f) return;
      const Finish stone=S(wall*.86f+vec3{.05f,.047f,.04f},M_STONE,.85f),dark=S(wall*.66f,M_STONE,.9f);
      m.st=stone;
      m.bbox({-.05f,y1-.42f,0},{L+.05f,y1-.33f,.06f},16);m.bbox({-.05f,y1-.56f,0},{L+.05f,y1-.52f,.03f},16);
      const int n=std::max(2,int(L/.42f));
      for(int i=0;i<n;i++) {const float x=L*(i+.5f)/n;m.bbox({x-.075f,y1-.52f,0},{x+.075f,y1-.42f,.085f},16);}      // the blocks under the cornice
      if(L>4.5f) for(float e:{0.f,1.f}) {                              // corner stones, long and short in turn
        const int k_=int((y1-.6f-y0)/.38f);
        for(int i=0;i<k_;i++) {
          const float w=i&1?.24f:.40f,a=e>0?L-w:0,y=y0+.02f+i*.38f;
          bool clash=false;for(auto &d:doors) clash|=y<2.7f && a<d.second && a+w>d.first;
          if(!clash) m.bbox({a,y,0},{a+w,y+.35f,.028f},16);
        }
      }
      m.st=dark;
      for(int f=1;f<floors;f++) {const float y=f*rise-.02f;if(y>y0+1 && y<y1-1) {m.bbox({0,y-.05f,0},{L,y+.05f,.032f},16);m.bbox({0,y+.05f,0},{L,y+.075f,.055f},16);}}
      if(pipe && L>6) {
        float x=.62f;for(auto &d:doors) if(x>d.first-.15f && x<d.second+.15f) x=d.second+.35f;
        if(x<L-.3f) {
          m.st=S(0x6f7678,M_METAL,.45f,0,.5f);
          m.cyl({x,y0+.22f,.10f},{x,y1-.62f,.10f},.045f,.045f,12,false);
          m.cyl({x,y0+.22f,.10f},{x,y0+.08f,.20f},.045f,.045f,12,true);
          m.cyl({x,y1-.62f,.10f},{x,y1-.44f,.11f},.05f,.10f,12,false);
          for(float y=y0+.8f;y<y1-1;y+=1.9f) {m.cyl({x,y,.10f},{x,y+.045f,.10f},.056f,.056f,12,true);m.bbox({x-.02f,y,0},{x+.02f,y+.045f,.10f},16);}
        }
      }
    }
    static float rnd2(int a,int b) {uint32_t h=uint32_t(a)*73856093u^uint32_t(b)*19349663u;h^=h>>13;h*=0x5bd1e995u;h^=h>>15;return (h&0xffff)/65536.f;}
    void house(const OsmWorld::House &b,int seed) {
      if(b.look && !(far && b.look->guess)) {dressed(b,seed,true);return;}   // from afar a guessed house is drawn by the shader alone
      const float base=b.y,H=b.h;
      const int n=std::max(1,int(roundf((H-b.low)/3.3f)));
      Lot l{};
      const Front front=frontOf(b);
      l.mat=front==F_GLASS?M_CURTAIN:M_FACADE;l.F=l.G=(H-b.low)/n;l.wall=b.wall;l.style=b.style;l.seed=seed%150;l.H=H;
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
          if(b.name=="Stadion Narodowy") {                             // the white and red mesh of its shell
            const int n=std::max(1,int(roundf(L/2.6f)));
            for(int j=0;j<n;j++) for(int t=0;t<5;t++) {
              const float u=rnd2(int(o.x*3)+j*7,int(o.y*3)+t*13),f=(t+.5f)/5;
              m.st=S(rgb(u<.16f+.5f*fabsf(f-.45f)?0xc21f2c:u<.7f?0xe9e7e2:0xb9bdc0)*(.94f+.1f*u),M_METAL,.45f,0,.3f);
              flatWall(m,L*j/n,L*(j+1)/n,3.5f+(H-3.5f)*t/5,3.5f+(H-3.5f)*(t+1)/5);
              if(!far && !t) {m.st=S(0x5c6468,M_PANE,.2f);flatWall(m,L*j/n,L*(j+1)/n,0,3.5f);}
            }
            if(far) {m.st=S(0x5c6468,M_PLAIN,.5f);flatWall(m,0,L,0,3.5f);}
          }
          else if(b.mat<2 && L>2.2f) {windows(m,l,L,0,L,b.low,H);if(front==F_STONE || b.low>=1) k.trims(m,l,L,0,L,b.low,H-.3f,b.mat==1?rgb(0x565c60):rgb(b.wall)*.78f);}
          else {m.st=S(b.wall,M_PLAIN,.9f);flatWall(m,0,L,b.low,H);}
          if(b.grid) {const int bays=std::max(1,int(roundf(L/3.2f)));m.st=S(0x2b3133,M_METAL,.5f,0,.35f);for(int j=0;j<=bays;j++) m.box({std::min(L-.13f,std::max(.13f,L*j/bays)),H*.5f,.07f},{.13f,H*.5f,.08f},4|16);for(int j=1;j<=n;j++) m.box({L*.5f,H*j/n-.17f,.08f},{L*.5f,.15f,.09f},16);}
          m.st=S(rgb(b.wall)*.62f,M_STONE,.9f);
          if(b.low<1) flatWall(m,0,L,-1.2f,0);
          if(far || L<1) continue;
          if(front!=F_STONE && b.mat<2 && b.low<1) m.bbox({0,H-.22f,0},{L,H+.015f,.035f},16);
          else k.ledge(m,-.07f,L+.07f,H-.29f,H+.05f,.24f,S(rgb(b.wall)*.62f,M_STONE,.9f),-.02f);
          if(b.low<1 && b.mat<2) m.box({L*.5f,.35f,.03f},{L*.5f,.35f,.04f});
          if(b.mat==0 && L>2.2f && front==F_STONE && !b.grid) relief(m,L,b.low<1?.72f:b.low,H,n,(H-b.low)/n,rgb(b.wall),!r && b.low<1 && i%2==0,{{L*.5f-1.1f,L*.5f+1.1f}});
          if(!r && i==longest && b.mat<2 && L>5) {
            float y=std::max(0.f,g.at((a.x+c.x)/2+out.x,(a.y+c.y)/2+out.z)-base);
            m.st=S(0x3a2c22,M_WOOD,.6f);m.box({L*.5f,y+1.25f,.05f},{.8f,1.25f,.07f});
            m.st=S(0xcfc6b2,M_STONE,.8f);m.box({L*.5f,y+2.62f,.12f},{1.05f,.1f,.22f});k.hold(m,L*.5f-1.05f,L*.5f+1.05f,y+2.52f,y+2.72f,.34f);
            int sign=b.name=="Elektrownia Powi\u015ble"?0:b.name=="Centrum Nauki Kopernik"?1:-1;
            if(sign>=0) decal(m,{L*.5f-std::min(5.f,L*.45f),H-5.2f,.13f},{std::min(10.f,L*.9f),0,0},{0,std::min(10.f,L*.9f)*.418f,0},tGhost[sign],.12f);
          }
        }
      }
      MB m=k.mb();
      static const unsigned roof[]={0x5d5c59,0x6d6860,0x74503f,0x57595d};
      m.st=b.name=="Stadion Narodowy"?S(0xe6e6e0,M_PLAIN,.6f):S(b.name.find("Biblioteka Uniw")==0?0x5f7a40:roof[seed%4],b.name.find("Biblioteka Uniw")==0?M_GRASS:M_ROOF,.92f);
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
#include "poniatowski.inc"
#include "plant.inc"
#include "looks.inc"
#include "rim.inc"
#include "shops.inc"
    // A house with a floor plan has a tile of its own; its street tile keeps a solid block in its place until that is loaded.
    void whole(int i) {
      const size_t from=k.sol.size();
      inside(i);
      clearTunnels(from);
    }
    void inside(int i) {
      const House &b=g.houses[i];
      const std::string &t=b.plan->kind;
      if(t=="mall") powerStation(b);
      else if(t=="arena") arena(b,i+1);
      else if(t=="science") scienceCentre(b);
      else if(far) house(b,i+1);
      else enterable(b,i+1);
    }
    void deck(const OsmWorld::Deck &d) {
      const float w=d.width*.5f;
      for(vec3 p:d.piers) if(mine(p.x,p.z)) {
        MB m=k.mb();
        const float land=g.at(p.x,p.z),r=std::min(1.1f,w*.45f);
        m.st=S(0x9a9284,M_STONE,.9f);
        m.cyl({p.x,land-1,p.z},{p.x,p.y-1,p.z},r,r,far?6:10,false);
        k.solid(SOL_CYL,p,{r,0,r},0,land-1,p.y-1,p.y-1,SF_CONCRETE);
      }
      const bool cable=d.name.find("Most \u015awi")==0 && d.width>25,road=d.kind=="road",rail=d.kind=="rail";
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
          strip(-w,w,0,d.pon?.3f:rail||road?1.1f:.45f,rail?d.pon?0x7f776b:0x6f675c:road?0x55585a:0xb4ae9e,rail?d.pon?M_PLAIN:M_ROOF:road?M_ASPHALT:M_PAVER);
          if(cable) for(float s:{-1.f,1.f}) strip(s>0?w-5:-w,s>0?w:-w+5,.03f,.03f,0xc2bcae,M_PAVER);
          if(rail) for(float o:{-.72f,.72f}) strip(o-.05f,o+.05f,d.pon?.03f:.1f,.1f,d.pon?0x55585a:0xa3a3a0,M_METAL);
          if(cable) for(float o:{0.f,-3.6f,3.6f}) {
            m.st=S(0xf2ead2,M_PLAIN,.8f);
            vec3 e=dir*1.5f,f=n*.07f,q=c+n*o+vec3{0,.02f,0};
            m.quad(q-e+f,q+e+f,q+e-f,q-e-f);
          }
          if(road && !cable && d.width>5.4f) {                 // the dashes in the middle
            const float l=L/parts;
            m.st=S(0xf2ead2,M_PLAIN,.8f);
            for(float s=2;s+3<l;s+=8) {
              const vec3 p=lerp(a,b,s/l)+vec3{0,.02f,0},q=lerp(a,b,(s+3)/l)+vec3{0,.02f,0},f=n*.07f;
              m.quad(p+f,q+f,q-f,p-f);
            }
          }
          if(far) continue;
          float yaw=atan2f(dir.z,dir.x),half=L/parts*.5f+.12f;
          bool up=b.y>=a.y;
          k.solid(SOL_WEDGE,c,{half,0,w},up?yaw:yaw+PI,std::min(a.y,b.y)-(d.pon?.3f:rail||road?1.1f:.45f),std::min(a.y,b.y),std::max(a.y,b.y),SF_CONCRETE);
          const bool high=g.at(c.x,c.z)<c.y-1.2f;
          if(high && !rail && !d.pon) for(float s:{-1.f,1.f}) {                // none where the trains run
            const vec3 mid=c+n*(s*(w-.08f));
            bool open=false;                                         // no railing where two decks run into each other
            for(auto &o:g.decks) if(&o!=&d) for(size_t e=0;e+1<o.p.size() && !open;e++) {
              const vec3 u=o.p[e+1]-o.p[e],v=mid-o.p[e],x=v-u*sat(dot(v,u)/std::max(dot(u,u),.01f));
              open=fabsf(x.y)<1.3f && len(flat(x))<o.width*.5f+.25f;
            }
            if(open) continue;
            vec3 p=a+n*(s*(w-.08f)),q=b+n*(s*(w-.08f)),h{0,1.1f,0};
            float half_=half;                                        // the railing stops short of a corner where the way turns to that side
            const float cut=std::min(d.width*.5f+.2f,L/parts*.9f);
            if(!j && i) {const vec3 e=norm(flat(d.p[i]-d.p[i-1]));if(dot(n*s,e*-1.f)>.3f) {p=lerp(p,q,cut/(L/parts));half_-=cut*.5f;}}
            if(j+1==parts && i+2<d.p.size()) {const vec3 e=norm(flat(d.p[i+2]-d.p[i+1]));if(dot(n*s,e)>.3f) {q=lerp(q,p,std::min(.95f,cut/std::max(.05f,len(flat(q-p)))));half_-=cut*.5f;}}
            if(half_<.12f || len(flat(q-p))<.1f) continue;
            m.st=S(0x506273,M_METAL,.5f);
            m.cyl(p+h,q+h,.04f,.04f,5,false);m.cyl(p+h*.55f,q+h*.55f,.025f,.025f,4,false);
            for(int t=0;t<7;t++) {vec3 o=lerp(p,q,t/7.f);m.cyl(o,o+h,.028f,.028f,4,false);}
            k.solid(SOL_BOX,(p+q)*.5f,{half_,0,.06f},yaw,std::min(a.y,b.y)-.3f,c.y+1.1f,c.y+1.1f,SF_METAL,true);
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
    void build() {
      findPits();
      ground();
      tubes();
      railway();
      const size_t mineOnly=k.sol.size();
      crossings();
      for(auto &b:g.beds) if(mine(b.p.x,b.p.y)) bed(b);
      int seed=0;
      for(auto &b:g.houses) {
        seed++;
        if(!mine(b.x,b.z)) continue;
        if(b.style==-2) bastion(b);
        if(b.style<0) continue;                                       // drawn with Most Poniatowskiego
        if(b.name.find("Planetarium")!=std::string::npos) planetarium(b);
        else if(!b.plan) house(b,seed);
        else if(!far) {
          k.blocks.push_back({seed-1,int(k.sol.size()),int(b.tri.size()),b.y-3,b.y+b.h});
          for(auto &p:b.tri) k.solidPoly(p,b.y-3,b.y+b.h,SF_CONCRETE);
        }
      }
      for(auto &d:g.decks) deck(d);
      poniatowski();
      if(!far) {
        border();
        for(vec2 p:g.lamps) if(mine(p.x,p.y)) lamp(p);
        auto stand=[&](int kind,const OsmWorld::Thing &t,vec3 off={0,0,0}) {
          if(!mine(t.p.x,t.p.y)) return;
          const vec3 f=yawDir(t.yaw);
          k.prop(kind,onGround(vec2{t.p.x,t.p.y}+vec2{f.x,f.z}*off.x),t.yaw+off.z);
        };
        for(auto &t:g.benches) stand(PR_BENCH,t);
        for(auto &t:g.racks) for(int i=0;i<t.kind;i++) stand(PR_BIKERACK,t,{(i-(t.kind-1)*.5f)*2.3f,0,0});
        for(auto &t:g.stops) {stand(PR_SHELTER,t);if(mine(t.p.x,t.p.y)) stopPost(t);}
        for(vec2 p:g.bins) if(mine(p.x,p.y)) k.prop(PR_TRASH,onGround(p));
        for(auto &t:g.signs) if(mine(t.p.x,t.p.y)) {
          bool post=false;if(t.kind==9) for(auto &q:g.stops) post|=len(q.p-t.p)<7;      // the stop has its own post
          if(!post) k.prop(PR_ROADSIGN+(t.kind>=0 && t.kind<11?t.kind:11),onGround(t.p),t.yaw);
        }
        for(auto &t:g.kiosks) {
          if(t.kind==0) stand(PR_NEWSSTAND,t,{0,0,-PI/2});
          else if(t.kind==1) stand(PR_CART,t);
          else if(mine(t.p.x,t.p.y)) {
            MB m=k.mb();const vec3 a=onGround(t.p);
            m.st=S(0x2d3a34,M_METAL,.6f);m.cyl(a,a+vec3{0,.4f,0},.72f,.68f,18,true);m.cyl(a+vec3{0,3.1f,0},a+vec3{0,3.35f,0},.76f,.7f,18,true);
            m.cyl(a+vec3{0,3.35f,0},a+vec3{0,3.9f,0},.6f,.05f,18,true);
            m.st=S(0xd9cfb4,M_PLAIN,.9f);m.cyl(a+vec3{0,.4f,0},a+vec3{0,3.1f,0},.62f,.62f,18,false);
            for(int i=0;i<5;i++) {const float q=i*TAU/5;const vec3 n{cosf(q),0,sinf(q)},s{n.z,0,-n.x};decal(m,a+n*.64f-s*.36f+vec3{0,.8f,0},s*.72f,{0,1.9f,0},tPosters[(i+int(fabsf(t.p.x)))%12]);}
            k.solid(SOL_CYL,a,{.72f,0,.72f},0,a.y-.3f,a.y+3.3f,a.y+3.3f,SF_CONCRETE);
          }
        }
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
        if(q.kind==3) {if(!far) flowers(m,c,.75f,.75f,0,14,r);continue;}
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
      std::swap(k.mesh,k.green);                                    // trees have a mesh of their own, so that the option can hide them
      const size_t trunks=k.sol.size();
      for(auto &t:g.trees) if(mine(t.p.x,t.p.y)) {
        const float h=t.h,x=t.p.x,z=t.p.y,y=g.at(x,z);
        const int s=17+int(fabsf(x*5+z*13));
        static const unsigned small[]={0x86a24a,0x9a5a4a,0x7c9a52,0xc98a9a},big[]={0x52733a,0x5e803f,0x4b6a38,0x66883c,0x436236};
        const unsigned leaf=h<6?small[s%4]:big[s%5];
        const vec3 col=rgb(leaf);
        if(far) {
          m.crown({x,y+h*.62f,z},{h*.27f,h*.36f,h*.27f},col*.9f,x);
          continue;
        }
        if(h<6) {                                                   // the small ones break when a car drives into them
          int b=s%4;                                                 // the colour it has from afar
          k.prop(PR_SAPLING+b,{x,y,z},float(s%63)*.1f);
          continue;
        }
        k.tree(x,z,h,leaf,s,false,h<11?180:300);
        m.crown({x,y+h*.68f,z},{h*.2f,h*.2f,h*.2f},col*.8f,x);
        if(h>11) for(int i=0;i<3;i++) {
          const float a=x+i*TAU/3;
          m.crown({x+cosf(a)*h*.15f,y+h*(.58f+.06f*i),z+sinf(a)*h*.15f},{h*.15f,h*.14f,h*.15f},col*.72f,a);
        }
        if(t.pit) {                                                  // a small bed in the pavement
          Rng r(s);
          const vec2 p=t.p;
          m.st=S(0xd6d0c0,M_STONE,.8f);drape(m,{p+vec2{-.95f,-.95f},p+vec2{.95f,-.95f},p+vec2{.95f,.95f},p+vec2{-.95f,.95f}},.034f);
          m.st=S(0x4a3626,M_ROOF,.95f);drape(m,{p+vec2{-.8f,-.8f},p+vec2{.8f,-.8f},p+vec2{.8f,.8f},p+vec2{-.8f,.8f}},.045f);
          if(s%5<3) flowers(m,{x,y,z},.7f,.7f,0,12,r);
        }
      }
      std::swap(k.mesh,k.green);
      for(size_t i=trunks;i<k.sol.size();i++) k.sol[i].green=true;
      clearTunnels(mineOnly);
    }
  };
  // Water, and a plain backdrop past the edge of the elevation data.
#include "palace.inc"
  void osmBackdrop() {
    const OsmWorld &g=*::city.osm;
    MB m=mb();
    m.st=S(0x35646a,M_RIVER,.05f,0,.3f);
    for(float x=-3000;x<3000;x+=200) for(float z=-3000;z<3000;z+=200)
      m.quad({x,WATER_Y,z+200},{x+200,WATER_Y,z+200},{x+200,WATER_Y,z},{x,WATER_Y,z});
    const float X0=g.tx,Z0=g.tz,X1=X0+(g.nx-1)*g.step,Z1=Z0+(g.nz-1)*g.step;
    for(auto &t:g.tracks) {
      const auto &q=t.p.p;const vec3 a=q.back().p,d=norm(a-q[q.size()-2].p),b=a+d*950.f,n=norm(vec3{-d.z,0,d.x})*2.2f,h{0,a.y-2,0};
      m.st=S(0x6f675c,M_ROOF,.95f);m.quad(a+n,b+n,b-n,a-n);
      m.st=S(0x9a9284,M_STONE,.9f);m.quad(a-n,b-n,b-n-h,a-n-h);m.quad(b+n,a+n,a+n-h,b+n-h);
    }
    m.st=S(0x6d7a55,M_GRASS,.95f);
    Rng r(1944);
    for(float x=-3000;x<3000;x+=100) for(float z=-3000;z<3000;z+=100) {
      vec2 c{x+50,z+50};
      if(c.x>X0 && c.x<X1 && c.y>Z0 && c.y<Z1) continue;
      if(fabsf(c.x-g.river(c.y))<330) continue;            // keep the river open upstream and downstream
      float y=g.east(c.x,c.y)?3.f:c.x<X0+100?24.f:5.f;
      m.st=S(0x7d7257,M_PLAIN,.98f);m.bbox({x,-6,z},{x+100,y-.02f,z+100});
      m.st=S(0x6d7a55,M_GRASS,.95f);m.quad({x,y,z+100},{x+100,y,z+100},{x+100,y,z},{x,y,z});
      if(len(c)>2300 || len(c-PALACE)<190) continue;
      for(int i=0;i<3;i++) {
        float w=r.r(9,17),d=r.r(7,13),h=r.r(9,24),X=x+r.r(20,80),Z=z+r.r(20,80);
        m.st=S(PLASTER_FAR[r.i(4)],M_PLAIN,.9f);
        m.bbox({X-w,y-1,Z-d},{X+w,y+h,Z+d},4);
      }
    }
    palaceOfCulture();
    const vec2 crane[]={{-1015,250},{-1040,1330},{-990,1900},{-430,2390},{860,2400},{1850,720},{1840,1330},{-560,-690},{1240,-690}};
    int nth=0;
    for(vec2 c:crane) {                                              // tower cranes over the building sites round the map
      const float y=g.east(c.x,c.y)?3.f:c.x<X0+100?24.f:5.f,h=38+(nth*13)%17,t=nth*1.9f+.4f;const vec3 d{cosf(t),0,sinf(t)},n{-d.z,0,d.x},o{c.x,y,c.y},u{0,1,0};nth++;
      m.st=S(nth%3?0xd9a41e:0xb8402c,M_METAL,.5f,0,.8f);
      auto lattice=[&](vec3 a,vec3 b,vec3 p,vec3 q,float w,float bay) {
        const vec3 e[4]={p*w+q*w,p*w-q*w,p*-w-q*w,p*-w+q*w};const int k_=std::max(1,int(len(b-a)/bay));
        for(int i=0;i<4;i++) {m.cyl(a+e[i],b+e[i],.10f,.10f,4,false);for(int j=0;j<k_;j++) m.cyl(lerp(a,b,float(j)/k_)+e[i],lerp(a,b,float(j+1)/k_)+e[(i+1)%4],.05f,.05f,3,false);}
      };
      lattice(o,o+u*h,d,n,.8f,2.4f);lattice(o+u*h-d*13.f,o+u*h+d*46.f,u,n,.55f,2.f);
      m.cyl(o+u*(h+7),o+u*h,.12f,.5f,5,false);m.cyl(o+u*(h+7),o+u*h+d*32.f,.05f,.05f,3,false);m.cyl(o+u*(h+7),o+u*h-d*12.f,.05f,.05f,3,false);
      m.cyl(o+u*h+d*27.f,o+u*(h-17)+d*27.f,.04f,.04f,3,false);
      m.st=S(0x8f8d88,M_PLAIN,.9f);m.box(o+u*(h-1)-d*11.f,{1.1f,1.4f,1.1f});m.st=S(0xe8e8e4,M_PLAIN,.6f);m.box(o+u*(h-1.6f)+d*1.7f,{.8f,1.f,.8f});
    }
  }
  static constexpr unsigned PLASTER_FAR[4]={0xb9ab95,0xc9c0b0,0xa9a194,0xbda184};
