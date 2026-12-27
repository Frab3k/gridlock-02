    // Tunnels, stairs into them, railway tracks and stations. Included into OsmTile.
    std::vector<Poly> pits;                                          // open cuttings: the surface is left out here
    void findPits() {
      for(auto &s:g.strips) if(s.open) for(size_t i=0;i+1<s.p.size();i++) {
        Poly q{s.p[i].l,s.p[i+1].l,s.p[i+1].r,s.p[i].r};
        bool near=false;
        for(vec2 v:q) near|=v.x>x0-30 && v.x<x1+30 && v.y>z0-30 && v.y<z1+30;
        if(near) pits.push_back(q);
      }
    }
    // Calls f with what is left of p outside the cuttings.
    template<class F> void outside(const Poly &p,size_t from,F &&f) {
      if(p.size()<3 || fabsf(polyArea(p))<1e-4f) return;
      for(size_t k=from;k<pits.size();k++) {
        const Poly &q=pits[k];
        vec2 lo{1e9f,1e9f},hi{-1e9f,-1e9f},a=lo,b=hi;
        for(vec2 v:q) {lo={std::min(lo.x,v.x),std::min(lo.y,v.y)};hi={std::max(hi.x,v.x),std::max(hi.y,v.y)};}
        for(vec2 v:p) {a={std::min(a.x,v.x),std::min(a.y,v.y)};b={std::max(b.x,v.x),std::max(b.y,v.y)};}
        if(b.x<=lo.x || a.x>=hi.x || b.y<=lo.y || a.y>=hi.y) continue;
        Poly rest=p;
        const float turn=polyArea(q)>0?1.f:-1.f;
        for(size_t e=0;e<q.size() && rest.size()>2;e++) {
          const vec2 d=norm(q[(e+1)%q.size()]-q[e]),in=vec2{-d.y,d.x}*turn;
          outside(clipPoly(rest,q[e],in*-1.f),k+1,f);
          rest=clipPoly(rest,q[e],in);
        }
        return;
      }
      f(p);
    }
    // What stands on the surface must not reach down into a tunnel below it with its foundations.
    void clearTunnels(size_t from) {
      for(size_t i=from;i<k.sol.size();i++) {
        Solid &s=k.sol[i];
        float top=-1e9f;
        const float a=s.t==SOL_POLY?s.hx:std::max(s.hx,s.hz),b=s.t==SOL_POLY?s.hz:a;
        const int nx=std::max(1,int(ceilf(a/2.5f))),nz=std::max(1,int(ceilf(b/2.5f)));
        for(int u=-nx;u<=nx;u++) for(int v=-nz;v<=nz;v++)
          g.below(s.cx+a*u/nx,s.cz+b*v/nz,[&](const OsmWorld::Strip &q,float f) {if(!q.open) top=std::max(top,f+q.clear+.52f);});
        if(s.y0<top && std::min(s.ya,s.yb)>top) s.y0=top;
      }
    }
    struct Below { bool open=false,shut=false; float top=0; };       // top: ceiling of what is there
    Below around(vec2 p,float y,const OsmWorld::Strip *not_) const {
      Below r;
      g.below(p.x,p.y,[&](const OsmWorld::Strip &s,float f) {
        if(&s==not_ || fabsf(f-y)>3) return;
        if(s.open) r.open=true; else {r.shut=true;r.top=std::max(r.top,f+s.clear);}
      });
      return r;
    }
    void slabWall(vec2 a,vec2 b,vec2 out,float y0,float y1,const Finish &f,float t=.3f) {   // stands outside the line a-b
      if(y1-y0<.05f) return;
      const vec2 c=(a+b)*.5f+out*(t*.5f);
      const float L=len(b-a),yaw=atan2f(b.y-a.y,b.x-a.x);
      MB m=k.mb();
      m.X=mAt({c.x,(y0+y1)*.5f,c.y},yaw);m.st=f;m.box({0,0,0},{L*.5f+.02f,(y1-y0)*.5f,t*.5f});
      if(!far) k.solid(SOL_BOX,{c.x,0,c.y},{L*.5f+.05f,0,t*.5f},yaw,y0,y1,y1,SF_CONCRETE);
    }
    void flat4(MB &m,vec3 a,vec3 b,vec3 c,vec3 d) {                  // a quad that faces up, whichever way round it comes
      if(cross(b-a,c-a).y<0) m.quad(a,d,c,b); else m.quad(a,b,c,d);
    }
    // Points across a strip between cross-sections: t along, o to the right.
    static vec3 on(const OsmWorld::Strip &s,size_t i,float t,float o,float up=0) {
      const auto &a=s.p[i],&b=s.p[i+1];
      auto side=[&](const OsmWorld::Strip::Pt &q) {const vec2 n=norm(q.r-q.l);return vec3{q.p.x+n.x*o,q.p.y+up,q.p.z+n.y*o};};
      return lerp(side(a),side(b),t);
    }
    void band(MB &m,const OsmWorld::Strip &s,size_t i,float t0,float t1,float o0,float o1,float up) {
      flat4(m,on(s,i,t0,o0,up),on(s,i,t1,o0,up),on(s,i,t1,o1,up),on(s,i,t0,o1,up));
    }
    void tubes() {
      const Finish wall=S(0xb4b0a6,M_STONE,.85f),tile=S(0xd8d6cc,M_PLAIN,.5f);
      for(auto &s:g.strips) {
        const bool road=s.kind=="road",stop=s.kind=="stop",steps=s.kind=="stairs";
        const Finish side=road || stop?tile:wall;
        float run=0;
        for(size_t i=0;i+1<s.p.size();i++) {
          const auto &A=s.p[i],&B=s.p[i+1];
          const float L=len(flat(B.p-A.p));
          const int parts=std::max(1,int(ceilf(L/2.5f)));
          for(int j=0;j<parts;j++,run+=L/parts) {
            const float t0=float(j)/parts,t1=float(j+1)/parts;
            const vec3 a=lerp(A.p,B.p,t0),b=lerp(A.p,B.p,t1),c=(a+b)*.5f;
            if(!mine(c.x,c.z)) continue;
            MB m=k.mb();
            const float lo=A.lo,hi=A.hi,q0=t0,q1=t1;
            auto wide=[&](float o0,float o1,float up) {band(m,s,i,q0,q1,o0,o1,up);};
            const float l=lerp(A.lo,B.lo,(t0+t1)*.5f),r=lerp(A.hi,B.hi,(t0+t1)*.5f);
            if(road) {
              m.st=S(0x505355,M_ASPHALT,.8f);wide(l,r,0);
              m.st=S(0xb9b5a9,M_PAVER,.8f);wide(l,l+1.35f,.02f);wide(r-1.35f,r,.02f);
              m.st=S(0xf3f1e8,M_PLAIN,.75f);wide(l+1.35f,l+1.5f,.025f);wide(r-1.5f,r-1.35f,.025f);
              if((i+j)%2==0) wide(-.07f,.07f,.025f);
            } else if(stop) {
              m.st=S(0xc4bfb2,M_PAVER,.8f);wide(l,r,0);
              m.st=S(0xf2c21a,M_PLAIN,.7f);wide(l+.35f,l+.5f,.01f);
              m.st=wall;const vec3 p=on(s,i,t0,l),q=on(s,i,t1,l),d{0,.2f,0};m.quad(p,q,q-d,p-d);m.quad(q,p,p-d,q-d);
            } else if(!steps) {m.st=S(0x6f675c,M_ROOF,.95f);wide(l,r,-.02f);}
            for(float e:{-1.f,1.f}) {                                // the sides
              const vec3 p=on(s,i,t0,e<0?l:r),q=on(s,i,t1,e<0?l:r);
              const vec2 u{p.x,p.z},v{q.x,q.z},d=norm(v-u),out=vec2{-d.y,d.x}*e,o=(u+v)*.5f+out*.5f;
              const float y=(p.y+q.y)*.5f,low=std::min(p.y,q.y)-.6f;
              const Below x=around(o,y,&s);
              if(!s.open) {if(!x.open && !x.shut) slabWall(u,v,out,low,y+s.clear+.1f,side);continue;}
              if(x.open) continue;
              const float land=g.at(o.x,o.y),top=land-y>1?land+1:land+.12f;
              if(x.shut) slabWall(u,v,out,x.top,top,wall);
              else if(land-y>.2f) slabWall(u,v,out,low,top,wall);
            }
            if(!s.open) {
              m.st=S(0xa9a69c,M_STONE,.9f);
              const vec3 p=on(s,i,t0,l,s.clear),q=on(s,i,t1,l,s.clear),u=on(s,i,t1,r,s.clear),v=on(s,i,t0,r,s.clear);
              if(cross(q-p,u-p).y>0) m.quad(p,v,u,q); else m.quad(p,q,u,v);
              if(!far) {
                k.solidPoly({{p.x,p.z},{q.x,q.z},{u.x,u.z},{v.x,v.z}},c.y+s.clear,c.y+s.clear+.5f,SF_CONCRETE);
                if((i+j)%3==0 && s.kind!="rail") {
                  const vec2 d=norm(vec2{b.x-a.x,b.z-a.z});
                  for(float o:{l*.55f+r*.45f}) {
                    const vec3 h=on(s,i,(t0+t1)*.5f,o,s.clear-.08f);
                    m.X=mAt(h,atan2f(d.y,d.x));m.st=S(0xfff2d6,M_GLOW,.5f,.95f);m.box({0,0,0},{.9f,.05f,.13f});m.X=mat4();
                    k.emit.push_back({6,h-vec3{0,.25f,0}});
                  }
                }
              }
            }
          }
        }
        for(int e=0;e<2;e++) if(e?s.cap1:s.cap0) {                   // the ends
          const size_t i=e?s.p.size()-1:0;const auto &q=s.p[i];
          const vec2 d=norm(vec2{q.p.x-s.p[e?i-1:1].p.x,q.p.z-s.p[e?i-1:1].p.z}),n=norm(q.r-q.l);
          const float W=q.hi-q.lo;const int parts=std::max(1,int(roundf(W/.75f)));
          for(int j=0;j<parts;j++) {
            const vec2 u=q.l+n*(W*j/parts),v=q.l+n*(W*(j+1)/parts),o=(u+v)*.5f+d*.5f;
            if(!mine(o.x,o.y)) continue;
            const Below x=around(o,q.p.y,&s);
            if(!s.open) {if(!x.open && !x.shut) slabWall(u,v,d,q.p.y-.6f,q.p.y+s.clear+.1f,side);continue;}
            const float land=std::max(g.at(o.x,o.y),q.p.y+(x.shut?x.top-q.p.y+.8f:0));
            float rim=1;for(auto &t:g.stairs) if(len(vec2{t.a.x,t.a.z}-(u+v)*.5f)<t.w*.5f+.45f) rim=std::min(rim,t.a.y-.04f-land);   // the way on to the stairs
            if(x.shut) slabWall(u,v,d,x.top,land+rim,wall);
            else if(!x.open && land>q.p.y+.2f) slabWall(u,v,d,q.p.y-.6f,land+1,wall);
          }
        }
        if(steps && s.p.size()==2) {
          const vec3 a=s.p[0].p,b=s.p[1].p,c=(a+b)*.5f;
          if(mine(c.x,c.z)) flight(b,a,s.p[0].hi-s.p[0].lo,false);
        }
        if(stop && !far) {
          const size_t n=s.p.size()/2;
          for(size_t i=1;i+1<s.p.size();i+=2) {                      // benches along the wall
            const vec3 c=on(s,i,.5f,s.p[i].hi-.5f);
            if(!mine(c.x,c.z)) continue;
            const vec3 d=flat(s.p[i+1].p-s.p[i].p);const float yaw=atan2f(d.z,d.x);
            MB m=k.mb();m.X=mAt(c,yaw);m.st=S(0x8a5a34,M_WOOD,.6f);m.box({0,.46f,0},{.9f,.04f,.22f});m.st=S(0x3a3f43,M_METAL,.5f);for(float x:{-.7f,.7f}) m.box({x,.22f,0},{.04f,.22f,.2f});m.X=mat4();
            k.solid(SOL_BOX,c,{.9f,0,.22f},yaw,c.y-.1f,c.y+.5f,c.y+.5f,SF_WOOD,true);
          }
          const vec3 c=on(s,n,0,s.p[n].hi-.02f,2.3f);
          if(mine(c.x,c.z)) {
            const vec2 q=norm(s.p[n].r-s.p[n].l);const vec3 r=vec3{-q.y,0,q.x}*-6.4f;MB m=k.mb();decal(m,c-r*.5f,r,{0,.8f,0},tRailName[2],.3f);
          }
        }
      }
    }
    // Stairs between two points; solid: they stand free and need a body to walk on.
    void flight(vec3 top,vec3 low,float w,bool solid) {
      const vec3 d=flat(low-top);const float L=len(d),H=top.y-low.y,yaw=atan2f(d.z,d.x);
      if(L<.5f) return;
      const int n=std::max(1,int(roundf(H/.17f)));
      MB m=k.mb();m.X=mAt({top.x,low.y,top.z},yaw);
      m.st=S(0xc6c0b2,M_STONE,.85f);
      const float base=solid?1.2f:.35f;
      for(int i=0;i<n;i++) {const float h=H*(n-i)/n;const float bottom=solid?-base:std::max(-base,h-.6f);m.bbox({L*i/n,bottom,-w*.5f},{L*(i+1)/n,h-H*.5f/n,w*.5f},far?4:0);}
      m.X=mat4();
      if(far) return;
      if(solid) {
        const vec3 c=(top+low)*.5f;
        k.solid(SOL_WEDGE,c,{L*.5f,0,w*.5f},yaw+PI,low.y-1.2f,low.y,top.y,SF_CONCRETE);
        const vec3 e=d*(1/L),s{-e.z,0,e.x};
        for(float q:{-1.f,1.f}) {
          const vec3 p=top+s*(q*(w*.5f-.05f)),r=low+s*(q*(w*.5f-.05f)),u{0,1,0};
          m.st=S(0x506273,M_METAL,.5f);m.cyl(p+u,r+u,.035f,.035f,6);
          const int posts=std::max(2,int(L/1.6f));for(int i=0;i<=posts;i++) {const vec3 o=lerp(p,r,float(i)/posts);m.cyl(o,o+u,.025f,.025f,5,false);}
          const int bits=std::max(1,int(L/1.5f));
          for(int i=0;i<bits;i++) {const vec3 a=lerp(p,r,float(i)/bits),b=lerp(p,r,float(i+1)/bits),o=(a+b)*.5f;k.solid(SOL_BOX,o,{L/bits*.5f,0,.04f},yaw,b.y-.3f,a.y+.95f,a.y+.95f,SF_METAL,true);}
        }
      }
    }
    void rails(MB &m,vec3 a,vec3 b) {                                // one straight piece of track
      const vec3 d=flat(b-a);const float L=len(d);if(L<.05f) return;
      const vec3 e=d*(1/L),n{-e.z,0,e.x};
      m.st=S(0x9c9890,M_STONE,.9f);
      if(!far) for(float s=.3f;s<L;s+=.65f) {const vec3 c=lerp(a,b,s/L)+vec3{0,.05f,0},f=e*.12f,w=n*1.25f;m.quad(c-f+w,c+f+w,c+f-w,c-f-w);}
      m.st=S(0x8f8f8d,M_METAL,.4f);
      for(float o:{-.75f,.75f}) {
        const vec3 w=n*.04f,p=a+n*o,q=b+n*o,u{0,.15f,0},z{0,-.02f,0};
        m.quad(p+w+u,q+w+u,q-w+u,p-w+u);m.quad(p-w+z,p-w+u,q-w+u,q-w+z);m.quad(q+w+z,q+w+u,p+w+u,p+w+z);
      }
    }
    void railway() {
      const Finish bed=S(0x6f675c,M_ROOF,.95f),stone=S(0x9a9284,M_STONE,.9f),metal=S(0x506273,M_METAL,.5f);
      for(auto &t:g.tracks) {
        auto &s=t.p;float run=0;
        for(size_t i=0;i+1<s.p.size();i++) {
          const auto &A=s.p[i],&B=s.p[i+1];const vec3 c=(A.p+B.p)*.5f;const float L=len(flat(B.p-A.p));run+=L;
          if(!mine(c.x,c.z)) continue;
          MB m=k.mb();
          const bool high=A.high && B.high,dark=run<152;
          const float land=std::min({g.at(A.l.x,A.l.y),g.at(A.r.x,A.r.y),g.at(B.l.x,B.l.y),g.at(B.r.x,B.r.y),g.at(c.x,c.z)});
          const float deep=dark?1.f:high?1.1f:std::max(1.f,c.y-land+.6f);
          m.st=bed;band(m,s,i,0,1,A.lo,A.hi,0);
          m.st=stone;
          for(float e:{-1.f,1.f}) {
            const float o=e<0?A.lo:A.hi;
            if(dark || fabsf(o)<2.19f) continue;                     // the next track lies right beside this one
            const vec3 p=on(s,i,0,o),q=on(s,i,1,o),d{0,deep,0};
            if(e<0) m.quad(p,q,q-d,p-d); else m.quad(q,p,p-d,q-d);
            if(!high || far) continue;
            const vec3 r=on(s,i,0,o-e*.08f),v=on(s,i,1,o-e*.08f),h{0,1.1f,0};
            m.st=metal;m.cyl(r+h,v+h,.04f,.04f,5,false);m.cyl(r+h*.55f,v+h*.55f,.025f,.025f,4,false);
            for(int j=0;j<3;j++) {const vec3 u=lerp(r,v,j/3.f);m.cyl(u,u+h,.028f,.028f,4,false);}
            const vec3 w=(r+v)*.5f;k.solid(SOL_BOX,w,{L*.5f+.05f,0,.06f},atan2f(v.z-r.z,v.x-r.x),w.y-.3f,w.y+1.1f,w.y+1.1f,SF_METAL,true);
            m.st=stone;
          }
          if(high) {
            const vec3 p=on(s,i,0,A.lo,-1.1f),q=on(s,i,1,A.lo,-1.1f),u=on(s,i,1,A.hi,-1.1f),v=on(s,i,0,A.hi,-1.1f);
            if(cross(q-p,u-p).y>0) m.quad(p,v,u,q); else m.quad(p,q,u,v);
          }
          for(const auto *q:{&A,&B}) if(A.high!=B.high) {            // the abutment
            if(q->high) continue;
            const float y=q->p.y,low=std::min(g.at(q->l.x,q->l.y),g.at(q->r.x,q->r.y))-.8f;const vec3 a{q->l.x,y-.02f,q->l.y},b{q->r.x,y-.02f,q->r.y},z{0,y-.02f-low,0};
            m.quad(a,b,b-z,a-z);m.quad(b,a,a-z,b-z);
          }
          rails(m,A.p,B.p);
          if(!far) {
            if(!dark && run>160) {m.st=S(0x2a2c2e,M_METAL,.6f);m.cyl(A.p+vec3{0,5.62f,0},B.p+vec3{0,5.62f,0},.018f,.018f,4,false);}
            k.solidPoly({A.l,B.l,B.r,A.r},c.y-deep,c.y,SF_CONCRETE);
          }
        }
      }
      for(vec3 p:g.pillars) if(mine(p.x,p.z)) {
        const float land=g.at(p.x,p.z);MB m=k.mb();m.st=stone;m.cyl({p.x,land-1,p.z},{p.x,p.y-1.05f,p.z},.8f,.8f,far?6:12,false);
        k.solid(SOL_CYL,p,{.8f,0,.8f},0,land-1,p.y-1.1f,p.y-1.1f,SF_CONCRETE);
      }
      for(auto &q:g.gantries) if(!far && mine(q.a.x,q.a.y)) {
        MB m=k.mb();m.st=S(0x8b9296,M_METAL,.5f);
        for(vec2 p:{q.a,q.b}) {
          const float low=std::min(q.y-1.f,g.at(p.x,p.y))-.3f;
          m.cyl({p.x,low,p.y},{p.x,q.y+7.2f,p.y},.14f,.11f,8);k.solid(SOL_CYL,{p.x,0,p.y},{.15f,0,.15f},0,low,q.y+7.2f,q.y+7.2f,SF_METAL,true);
        }
        m.cyl({q.a.x,q.y+6.6f,q.a.y},{q.b.x,q.y+6.6f,q.b.y},.07f,.07f,6);m.cyl({q.a.x,q.y+7.1f,q.a.y},{q.b.x,q.y+7.1f,q.b.y},.05f,.05f,6);
      }
      for(auto &f:g.platforms) {
        auto &s=f.p;const int name=f.name.find("Pow")==0?0:1;const float T=float(f.side);
        const size_t n=s.p.size()-1;
        for(size_t i=0;i<n;i++) {
          const auto &A=s.p[i],&B=s.p[i+1];const vec3 c=(A.p+B.p)*.5f;const vec3 q=on(s,i,.5f,(A.lo+A.hi)*.5f);
          if(!mine(q.x,q.z)) continue;
          const float in=T>0?A.lo:A.hi,out=T>0?A.hi:A.lo,W=A.hi-A.lo;   // in: the edge at the track
          MB m=k.mb();
          m.st=S(0xb7b2a6,M_PAVER,.8f);band(m,s,i,0,1,A.lo,A.hi,0);
          m.st=S(0xf4f2ea,M_PLAIN,.7f);band(m,s,i,0,1,in,in+T*.14f,.012f);
          m.st=S(0xf2c21a,M_PLAIN,.7f);band(m,s,i,0,1,in+T*.75f,in+T*.95f,.012f);
          const float land=std::min({g.at(A.l.x,A.l.y),g.at(A.r.x,A.r.y),g.at(B.l.x,B.l.y),g.at(B.r.x,B.r.y)}),deep=std::max(1.f,c.y-land+.6f);
          m.st=stone;
          for(float o:{A.lo,A.hi}) {const vec3 p=on(s,i,0,o),r=on(s,i,1,o),d{0,deep,0};m.quad(p,r,r-d,p-d);m.quad(r,p,p-d,r-d);}
          if(!i || i+1==n) {const auto &e=i?B:A;const vec3 a{e.l.x,e.p.y,e.l.y},b{e.r.x,e.p.y,e.r.y},d{0,deep,0};m.quad(a,b,b-d,a-d);m.quad(b,a,a-d,b-d);}
          if(!far) k.solidPoly({A.l,B.l,B.r,A.r},c.y-deep,c.y,SF_CONCRETE);
          const vec3 d3=flat(B.p-A.p);const float yaw=atan2f(d3.z,d3.x),L=len(d3);
          const bool roof=i>n*.22f && i<n*.74f;const float mid=(A.lo+A.hi)*.5f;
          if(roof) {
            m.X=mAt(on(s,i,.5f,mid,3.55f),yaw);m.st=S(0x4c565c,M_METAL,.6f);m.box({0,0,0},{L*.5f+.05f,.09f,W*.5f-.3f});m.X=mat4();
            if(i%2==0) {
              const vec3 p=on(s,i,0,mid);m.st=metal;m.cyl(p,p+vec3{0,3.5f,0},.11f,.11f,10,false);
              if(!far) k.solid(SOL_CYL,p,{.12f,0,.12f},0,p.y-.2f,p.y+3.5f,p.y+3.5f,SF_METAL,true);
            }
            if(!far && i%2) {
              const vec3 h=on(s,i,.5f,mid,3.4f);m.X=mAt(h,yaw);m.st=S(0xfff2d6,M_GLOW,.5f,.8f);m.box({0,0,0},{1.1f,.04f,.1f});m.X=mat4();k.emit.push_back({6,h-vec3{0,.2f,0}});
            }
          }
          if(far) continue;
          if(i%3==1) {
            const vec3 p=on(s,i,.5f,mid);m.X=mAt(p,yaw);m.st=S(0x8a5a34,M_WOOD,.6f);m.box({0,.46f,0},{.95f,.04f,.24f});m.box({0,.8f,T*.24f},{.95f,.16f,.03f});m.st=S(0x3a3f43,M_METAL,.5f);for(float x:{-.75f,.75f}) m.box({x,.22f,0},{.04f,.22f,.22f});m.X=mat4();
            k.solid(SOL_BOX,p,{.95f,0,.24f},yaw,p.y-.1f,p.y+.5f,p.y+.5f,SF_WOOD,true);
          }
          if(i%8==4) {                                               // the name of the station, to be read from both sides
            const float o=mid+T*.7f;const vec3 p=on(s,i,.5f,o,2.35f),e=d3*(1/L),nn{-e.z,0,e.x};
            m.st=S(0x16306a,M_PLAIN,.5f);m.X=mAt(p+vec3{0,.3f,0},yaw);m.box({0,0,0},{2.45f,.32f,.03f});m.st=metal;for(float x:{-2.2f,2.2f}) m.box({x,-1.4f,0},{.04f,1.3f,.04f});m.X=mat4();
            decal(m,p-e*2.4f+nn*.045f,e*4.8f,{0,.6f,0},tRailName[name],.25f);decal(m,p+e*2.4f-nn*.045f,e*-4.8f,{0,.6f,0},tRailName[name],.25f);
          }
          const vec3 beyond=on(s,i,.5f,out+T*.8f);
          if(beyond.y-g.at(beyond.x,beyond.z)>1.f) {                  // a railing where the land falls away, but not in front of the stairs
            const vec3 p=on(s,i,0,out-T*.08f),q2=on(s,i,1,out-T*.08f),h{0,1.1f,0},w=(p+q2)*.5f;bool gap=false;
            for(auto &e:g.stairs) gap|=len(flat(e.a-w))<e.w*.5f+L*.5f+.2f && fabsf(e.a.y-w.y)<1;
            if(!gap) {
              m.st=metal;m.cyl(p+h,q2+h,.04f,.04f,5,false);m.cyl(p+h*.55f,q2+h*.55f,.025f,.025f,4,false);
              for(int j=0;j<5;j++) {const vec3 u=lerp(p,q2,j/5.f);m.cyl(u,u+h,.028f,.028f,4,false);}
              k.solid(SOL_BOX,w,{L*.5f+.03f,0,.05f},yaw,w.y-.3f,w.y+1.1f,w.y+1.1f,SF_METAL,true);
            }
          }
        }
      }
      for(auto &e:g.stairs) {const vec3 c=(e.a+e.b)*.5f;if(mine(c.x,c.z)) flight(e.a,e.b,e.w,true);}
    }
