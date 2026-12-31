  // Houses dressed after Street View, see OsmWorld::Look and worlds/powisle-osm/looks.json. Included inside Kit::OsmTile.
  void glassBalcony(MB &m,float x0,float x1,float y,float D,Finish slab) {
    m.st=slab;m.bbox({x0,y-.18f,0},{x1,y,D},16);
    if(far) {m.st=S(0x8fa3a6,M_WINDOW,.2f);m.quad({x0+.05f,y,D-.05f},{x1-.05f,y,D-.05f},{x1-.05f,y+1.f,D-.05f},{x0+.05f,y+1.f,D-.05f});return;}
    k.hold(m,x0,x1,y-.18f,y,D);
    MB g2(&k.glass);g2.X=m.X;g2.st=S(0xa9bcbc,M_PANE,.05f);
    both(g2,{x0+.05f,y+.04f,D-.05f},{x1-.05f,y+.04f,D-.05f},{x1-.05f,y+1.03f,D-.05f},{x0+.05f,y+1.03f,D-.05f});
    for(float x:{x0+.05f,x1-.05f}) both(g2,{x,y+.04f,0},{x,y+.04f,D-.05f},{x,y+1.03f,D-.05f},{x,y+1.03f,0});
    m.st=S(0x9ea4a5,M_METAL,.35f,0,.7f);m.bbox({x0+.03f,y+1.03f,D-.08f},{x1-.03f,y+1.07f,D-.02f});for(float x:{x0+.05f,x1-.05f}) m.bbox({x-.02f,y+1.03f,0},{x+.02f,y+1.07f,D-.05f},16);
    k.hold(m,x0+.03f,x1-.03f,y,y+1.05f,D-.02f,D-.08f);for(float x:{x0+.05f,x1-.05f}) k.hold(m,x-.03f,x+.03f,y,y+1.05f,D-.05f);
  }
  void dressed(const House &b,int seed,bool blind) {                  // blind: nobody can go in, or it is seen from afar
    const OsmWorld::Look &l=*b.look;const Plan *p=b.plan.get();
    const float top=b.y+b.h,y=p?p->y:b.y+.12f;const int n=p?p->n:l.floors?l.floors:std::max(1,int(roundf(b.h/3.2f)));const float F=p?p->f:(top-y)/n;
    const Mat mat=l.mat=="brick"?M_BRICK:l.mat=="tiles" || l.mat=="stone"?M_STONE:l.mat=="metal"?M_METAL:M_PLAIN;
    const Finish outer=S(l.wall,mat,mat==M_METAL?.45f:.9f),low=S(l.ground=="same"?l.wall:l.gcol,l.ground=="stone"?M_STONE:l.ground=="shop"?M_PLAIN:mat,.85f),inner=S(0xdcd6c8,M_PLAIN,.9f),frame=S(l.frame,M_PLAIN,.5f),slab=S(0x9d9b95,M_PLAIN,.85f),iron=S(0x2b3033,M_METAL,.5f,0,.3f),wood=S(0x8a5e36,M_WOOD,.6f);
    int nth=0;
    for(auto &s:sidesOf(b)) {
      nth++;std::vector<Hole> doors;
      if(!blind) hull(s,*p,top,doors,2.35f,NICHE);
      MB m=k.facade({s.o.x,y,s.o.z},s.r,s.n);
      m.st=S(low.col*.7f,M_STONE,.9f);flatWall(m,0,s.L,b.y-1.6f-y,0);
      const vec3 q=s.o+s.r*(s.L*.5f)+s.n*1.3f;const float next=roofAt({q.x,q.z})-y;const bool clear=next<1;      // nothing but bricks as far up as another house stands against it
      const int bays=next>top-y-1.5f || s.L<1.9f?0:std::max(1,int(roundf(s.L/l.pitch)));const float pitch=bays?s.L/bays:0,w=std::min(l.w,pitch-.35f);
      std::vector<float> column(bays,1e9f);std::vector<bool> stairs_(bays,false);const bool out_=l.balcony!="none" && l.balcony!="french" && l.balcony!="long";
      if(out_ && s.L>4) for(int i=0;i<bays;i++) {const float c=(i+.5f)*pitch;if((i+(nth%2?0:1)*0)%l.every!=l.phase%l.every || c<1.1f || c>s.L-1.1f) continue;const vec3 a=s.o+s.r*c+s.n*2.2f;column[i]=roofAt({a.x,a.z})-y+.3f;}
      const bool along=l.balcony=="long" && s.L>7 && bays && openAir({s.o.x+s.r.x*s.L*.5f+s.n.x*2.4f,s.o.z+s.r.z*s.L*.5f+s.n.z*2.4f});
      for(int f=0;f<n;f++) {
        const float y0=f*F,y1=f==n-1?top-y:(f+1)*F;std::vector<Hole> hs;if(!f) hs=doors;
        const bool shut=y0<next-.3f;const bool shop=!f && clear && l.ground=="shop" && s.L>4;
        if(!shut) for(int i=0;i<bays;i++) {
          const float c=(i+.5f)*pitch,W=shop?pitch-.45f:w;bool clash=false;if(!f) for(auto &d:doors) clash|=c+W*.5f>d.u0-.25f && c-W*.5f<d.u1+.25f;
          if(clash) continue;
          if(!blind && p->stairs && f+1<n) {                          // the half landing of the stairs would cut through the window: a lower one above it
            const vec3 e=s.o+s.r*c;const vec2 e_=vec2{e.x,e.z}-p->s0-p->sd*5.6f-p->sr*1.4f;
            if(fabsf(dot(e_,p->sr))<1.5f+W*.5f && fabsf(dot(e_,p->sd))<1.1f) {const float v=std::min(W,1.6f);hs.push_back({c-v*.5f,c+v*.5f,y0+F*.5f+.1f,y0+F-.32f,false});if(f<n) stairs_[i]=true;continue;}
          }
          const bool deep=f && (column[i]<y0 || along || l.balcony=="french");
          hs.push_back({c-W*.5f,c+W*.5f,y0+(shop?.18f:deep?.08f:std::min(l.lo,F-1.f)),y0+(shop?std::min(F-.45f,2.85f):std::min(F-.25f,l.hi)),false});
        }
        const Finish face_=f?outer:low;
        if(blind) {
          m.st=face_;flatWall(m,0,s.L,y0,y1);
          for(auto &h:hs) if(!h.door) {
            m.st=S(shop?0x2f3d43:0x4a5c64,M_WINDOW,.2f);m.quad({h.u0,h.v0,.03f},{h.u1,h.v0,.03f},{h.u1,h.v1,.03f},{h.u0,h.v1,.03f});
            if(!far) {m.st=frame;for(float x:{h.u0,(h.u0+h.u1)*.5f-.03f,h.u1-.06f}) m.bbox({x,h.v0,.02f},{x+.06f,h.v1,.06f},16);for(float z:{h.v0,h.v1-.06f}) m.bbox({h.u0,z,.02f},{h.u1,z+.06f,.06f},16);}
            else if(l.frame>0x909090 && !shop) {m.st=frame;m.quad({(h.u0+h.u1)*.5f-.06f,h.v0,.045f},{(h.u0+h.u1)*.5f+.06f,h.v0,.045f},{(h.u0+h.u1)*.5f+.06f,h.v1,.045f},{(h.u0+h.u1)*.5f-.06f,h.v1,.045f});}
          }
        } else {
          skin(s,y,f?y0:b.y-1.2f-y,y1,l.trim?hs:f?std::vector<Hole>():doors);
          strip(m,s.L,y0,y1,hs,face_,inner,shop?S(0x25292b,M_METAL,.5f,0,.3f):frame,0x6f8389,!l.trim);
          if(!f && l.arches) for(auto &h:hs) if(!h.door) archHead(m,h.u0,h.u1,h.v1-(h.u1-h.u0)*.5f,h.v1,face_,S(low.col*.85f,M_STONE,.85f),true);
          if(!shop && p->use!="office" && !(l.arches && !f)) for(auto &h:hs) if(!h.door) {      // curtains
            static const unsigned cloth[]={0xe6dfcf,0xd8d2c4,0xb9a78c,0xcfd4d2,0xd8c8a8};const int c=int(h.u0*7+f*13+s.o.x*3+s.o.z*5)&1023;if(c%4==0) continue;
            m.st=S(cloth[c%5],M_CLOTH,.95f);const float wide=(h.u1-h.u0)*(c%7==0?.45f:.2f);
            for(int e:{0,1}) for(int j=0;j<2;j++) m.box({(e?h.u1-wide*(j+.5f)/2:h.u0+wide*(j+.5f)/2),(h.v0+h.v1)*.5f+.03f,-WALL-.05f-.02f*(j%2)},{wide/4,(h.v1-h.v0)*.5f+.05f,.012f});
          }
        }
        if(shop && clear) {m.st=S(low.col*.75f,M_PLAIN,.7f);m.bbox({0,y1-.42f,0},{s.L,y1-.04f,.10f},16);}
        if(!f && l.ground=="stone") {m.st=S(low.col*.9f,M_STONE,.85f);m.bbox({0,y1-.10f,0},{s.L,y1+.05f,.09f},16);}
        {m.st=face_;if(!far && y1<top-y-.3f) m.bbox({0,y1-.26f,0},{s.L,y1+.06f,.014f},16);}   // the edge of the floor stays behind it
        if(f && !shut) for(int i=0;i<bays;i++) {
          const float c=(i+.5f)*pitch,a=std::max(.05f,c-std::max(w*.5f+.25f,std::min(1.35f,pitch*.5f-.06f))),z=std::min(s.L-.05f,c+std::max(w*.5f+.25f,std::min(1.35f,pitch*.5f-.06f)));
          if(stairs_[i]) continue;
          if(column[i]<y0) {
            if(l.balcony=="glass") glassBalcony(m,a,z,y0+.04f,BALCONY,slab);else balcony(m,a,z,y0+.04f,l.balcony=="solid",slab,iron,l.bcol);
          } else if(l.balcony=="french" && !far) {
            m.st=iron;const float h0=y0+.12f;for(float v:{h0,h0+.95f}) m.bbox({c-w*.5f-.04f,v,.05f},{c+w*.5f+.04f,v+.035f,.13f});for(float x=c-w*.5f;x<=c+w*.5f+.01f;x+=.12f) m.bbox({x-.008f,h0,.08f},{x+.008f,h0+.95f,.096f},12);
          }
          if(l.boxes && (i*2+f*3+nth)%4==0 && w>1.2f) {                // a frame of timber stands out around some of the windows
            const float u0=c-w*.27f,u1=c+w*.27f,v0=y0+.12f,v1=y0+std::min(F-.12f,l.hi+.25f),D=.34f;m.st=wood;
            m.bbox({u0-.32f,v0,0},{u0,v1,D},16);m.bbox({u1,v0,0},{u1+.32f,v1,D},16);m.bbox({u0,v0,0},{u1,v0+.24f,D},16);m.bbox({u0,v1-.24f,0},{u1,v1,D},16);
          }
        }
        if(f && along) {
          glassBalcony(m,.06f,s.L-.06f,y0+.04f,1.45f,slab);
          if(!far) for(float x=pitch*2;x<s.L-2;x+=pitch*2) {m.st=slab;m.bbox({x-.07f,y0+.04f,0},{x+.07f,y1-.14f,1.40f},16);}
          if(l.screens && !far) for(int i=0;i<bays;i++) if((i+f)%2) {   // sliding screens of slats
            const float c=(i+.5f)*pitch;m.st=S(0x26282a,M_METAL,.5f,0,.3f);m.bbox({c-.62f,y0+.1f,1.36f},{c-.57f,y1-.2f,1.43f});m.bbox({c+.57f,y0+.1f,1.36f},{c+.62f,y1-.2f,1.43f});for(float v=y0+.1f;v<y1-.25f;v+=.17f) m.quad({c-.6f,v,1.40f},{c+.6f,v+.10f,1.40f},{c+.6f,v+.18f,1.40f},{c-.6f,v+.08f,1.40f});
          }
        }
        if(l.grid && bays) {                                           // a steel frame stands in front
          const Finish st=S(0x2b3133,M_METAL,.5f,0,.35f);if(far) {m.st=st;m.bbox({0,y1-.32f,0},{s.L,y1-.04f,.15f},16|1|2);} else {rivetedBeam(m,0,s.L,y1-.18f,st,.14f);if(f) k.hold(m,0,s.L,y0-.32f,y0-.04f,.19f);}
        }
      }
      if(l.grid && bays) for(int i=0;i<=bays;i++) {const float x=std::min(s.L-.15f,std::max(.15f,i*pitch));bool door=false;for(auto &d:doors) door|=x+.15f>d.u0 && x-.15f<d.u1;m.st=S(0x2b3133,M_METAL,.5f,0,.35f);m.bbox({x-.13f,door?2.6f:0.f,0},{x+.13f,top-y,.16f},16|4);}
      if(l.band && bays>1) for(int i=0;i<=bays;i+=l.every) {const float x=std::min(s.L-.25f,std::max(.25f,i*pitch));bool door=false;for(auto &d:doors) door|=x+.3f>d.u0 && x-.3f<d.u1;if(!door) {m.st=S(l.band,M_PLAIN,.9f);m.bbox({x-.24f,.1f,0},{x+.24f,top-y,.22f},16|4);}}
      if(s.L>.6f) {if(far) {m.st=S(outer.col*.8f,M_PLAIN,.8f);m.bbox({0,top-y-.2f,0},{s.L,top-y+.03f,.10f},16);} else k.ledge(m,-.05f,s.L+.05f,top-y-.20f,top-y+.06f,.14f,S(outer.col*.8f,M_PLAIN,.8f),-.02f);}
    }
    MB m=k.mb();
    if(blind) {
      m.st=S(l.roof,l.roof==0x5f7a40?M_GRASS:M_ROOF,.92f);for(auto &q:b.tri) face(m,q,top,true);
      if(!far) for(auto &q:b.tri) k.solidPoly(q,b.low<1?b.y-3:b.y+b.low,top,SF_CONCRETE);
    }
    if(l.pent) {                                                      // a glass storey set back on the roof
      auto &r=b.rings[0];vec2 c{0,0};float A=0;
      for(size_t i=0;i<r.size();i++) {const vec2 a=r[i],z=r[(i+1)%r.size()];const float t=a.x*z.y-z.x*a.y;A+=t;c=c+(a+z)*t;}
      c=c*(1/(3*A));const float R=sqrtf(fabsf(A)*.5f/PI),sc=1-2.3f/std::max(R,4.f),h=2.9f;auto in=[&](vec2 q) {return c+(q-c)*sc;};
      const float side=A>0?1.f:-1.f;
      for(size_t i=0;i<r.size();i++) {
        const vec2 a=in(r[i]),z=in(r[(i+1)%r.size()]),d=z-a;const float L=len(d);if(L<.4f) continue;
        const vec3 nn=vec3{d.y,0,-d.x}*(side/L),rr{nn.z,0,-nn.x};const vec2 o=d.x*rr.x+d.y*rr.z>0?a:z;MB f=k.facade({o.x,top,o.y},rr,nn);
        f.st=S(l.pent,M_WINDOW,.18f);flatWall(f,0,L,0,h);
        if(!far) {f.st=iron;const int c_=std::max(1,int(L/1.6f));for(int j=0;j<=c_;j++) f.bbox({L*j/c_-.03f,0,0},{L*j/c_+.03f,h,.06f},16);}f.st=S(0x33393c,M_METAL,.5f);f.bbox({-.1f,h-.12f,-.1f},{L+.1f,h+.10f,.22f});
      }
      m.st=S(0x5b5b58,M_ROOF,.92f);for(auto &q:b.tri) {Poly t;for(vec2 v:q) t.push_back(in(v));face(m,t,top+h,true);if(!far) k.solidPoly(t,top,top+h,SF_CONCRETE);}
    }
    (void)seed;
  }
