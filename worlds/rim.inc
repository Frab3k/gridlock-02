  // Where the map ends: a building site. Every street runs up to striped barriers with a board, and hoardings and site fences close the rest.
  // The junctions in front of them come from tools/edge.py. Included inside Kit::OsmTile.
  void barrier(MB &m,float w,bool lit) {                               // in the frame of the wall: along x from -w/2 to w/2, y up, z towards the town
    const int n=std::max(1,int(roundf(w/2.3f)));const float L=w/n;
    for(int i=0;i<n;i++) {
      const float a=-w*.5f+i*L+.08f,b=a+L-.16f;
      m.st=S(0x8d9294,M_METAL,.5f,0,.5f);for(float x:{a+.22f,b-.22f}) m.bbox({x-.025f,0,-.025f},{x+.025f,1.24f,.025f});
      m.st=S(0x2c2d2e,M_PLAIN,.9f);for(float x:{a+.22f,b-.22f}) m.bbox({x-.14f,0,-.42f},{x+.14f,.11f,.42f});
      for(float y:{.32f,.66f,1.0f}) {
        m.st=S(0xeeeeea,M_PLAIN,.5f);m.bbox({a,y,.03f},{b,y+.2f,.055f});
        decal(m,{a,y,.060f},{b-a,0,0},{0,.2f,0},tRim[1],.06f);decal(m,{b,y,.026f},{a-b,0,0},{0,.2f,0},tRim[1],.06f);
      }
      if(lit) for(float x:{a+.22f,b-.22f}) {m.st=S(0x26282a,M_PLAIN,.7f);m.bbox({x-.07f,1.24f,-.05f},{x+.07f,1.36f,.05f});m.st=S(0xffa62a,M_GLOW,.4f,.8f);m.cyl({x,1.46f,-.045f},{x,1.46f,.045f},.09f,.09f,12,true);}
    }
  }
  void board(MB &m,vec3 c,float w,float h,const vec4 &art) {            // c: the middle of the lower edge, on two posts
    m.st=S(0x8d9294,M_METAL,.5f,0,.5f);for(float e:{-1.f,1.f}) m.cyl({c.x+e*w*.36f,0,c.z-.05f},{c.x+e*w*.36f,c.y+h,c.z-.05f},.035f,.035f,7,true);
    m.st=S(0x9da2a3,M_METAL,.5f,0,.4f);m.bbox({c.x-w*.5f,c.y,c.z-.02f},{c.x+w*.5f,c.y+h,c.z+.01f});decal(m,{c.x-w*.5f,c.y,c.z+.05f},{w,0,0},{0,h,0},art,.10f);
  }
  void hoarding(MB &m,vec3 a,vec3 b,vec3 n,int kind,int nth) {          // one panel, a to b on the ground, n towards the town
    const vec3 u{0,1,0},r=norm(b-a);const float L=len(b-a);
    auto post=[&](vec3 p,float t,float h,Finish f) {m.st=f;m.cyl(p-u*.5f,p+u*h,t,t,6,true);};
    const Finish zinc=S(0x9aa0a2,M_METAL,.5f,0,.5f);
    if(kind==1) {                                                      // panels of mesh in concrete feet, most of them with a green sheet
      for(vec3 p:{a+r*.04f,b-r*.04f}) {post(p,.022f,2.05f,zinc);m.st=S(0x8f8d88,M_PLAIN,.9f);const vec3 e=r*.11f,f=n*.35f,h=u*.14f;m.quad(p-e+f+h,p+e+f+h,p+e-f+h,p-e-f+h);both(m,p-e+f-u*.2f,p+e+f-u*.2f,p+e+f+h,p-e+f+h);}
      m.st=zinc;for(float y:{.18f,2.03f}) m.cyl(a+u*y,b+u*y,.02f,.02f,5,false);
      if(nth%7!=3) {m.st=S(nth/5%2?0x2f6b4a:0x2c5f86,M_CLOTH,.9f);both(m,a+u*.22f-n*.01f,b+u*.22f-n*.01f,b+u*2.0f-n*.01f,a+u*2.0f-n*.01f);}
      m.st=S(0xb0b5b6,M_FENCE);both(m,a+u*.18f+n*.02f,b+u*.18f+n*.02f,b+u*2.03f+n*.02f,a+u*2.03f+n*.02f);
      return;
    }
    const float h=kind==2?2.0f:2.25f;
    const unsigned col=kind==0?nth%2?0xe4e6e4:0x2f6ea8:kind==2?nth%3?0x9c8360:0x8d7450:nth%2?0x8f9698:0xd7dad6;
    m.st=S(col,kind==2?M_WOOD:M_CORRUGATE,.6f,0,kind==2?0:.15f);both(m,a-u*.35f,b-u*.35f,b+u*h,a+u*h);
    m.st=S(0x6c7072,M_METAL,.5f,0,.4f);m.cyl(a+u*h,b+u*h,.04f,.04f,6,false);post(a-n*.06f,.045f,h+.04f,zinc);
    if(kind==2) {const float s=.16f;const vec3 rr{n.z,0,-n.x};const bool f=dot(rr,r)>0;decal(m,(f?a:b)+n*.04f+u*(h-.36f),f?b-a:a-b,u*s,tRim[1],.03f);}
  }
  void border() {
    auto side=[&](vec2 A,vec2 B,vec2 n2,bool open_) {                   // A to B with the town on the side of n2; to the right when seen from the town
      const float whole=len(B-A);const int N=std::max(1,int(roundf(whole/3)));const vec3 n{n2.x,0,n2.y};
      for(int i=0;i<N;i++) {
        const vec2 a=A+(B-A)*(float(i)/N),b=A+(B-A)*(float(i+1)/N),c=(a+b)*.5f;
        if(!mine(c.x,c.y)) continue;
        if(open_ && c.x>g.n0 && c.x<g.n1) continue;                     // the way to the station beyond the edge
        bool line=false;
        for(auto &t:g.tracks) if(c.y<g.nz0+260) for(size_t q=0;q<t.p.p.size();q++) line|=len(vec2{t.p.p[q].p.x,t.p.p[q].p.z}-c)<5.5f;
        const float L=len(b-a),ya=g.at(a.x,a.y),yb=g.at(b.x,b.y),y=std::max(ya,yb);
        k.solid(SOL_BOX,{c.x,0,c.y},{L*.5f+.1f,0,.25f},atan2f(b.y-a.y,b.x-a.x),-9,y+60,y+60,SF_METAL);
        if(y<-1.6f || line) continue;
        MB m=k.mb();const int part=int((c.x*(n.z!=0)+c.y*(n.x!=0)+5000)/45);static const int kinds[]={0,1,2,1,3,1,0};
        bool gate=false;for(auto &q:g.gates) if(q.road && !q.deck) gate|=len(q.p-c)<q.w*.5f+3;
        hoarding(m,{a.x,ya,a.y},{b.x,yb,b.y},n,gate?0:kinds[(part*5+(n.x>0)*3+(n.z>0)*2)%7],i);
        if(!gate && i%9==4) {const vec3 o{c.x,(ya+yb)*.5f+.85f,c.y},r{n.z,0,-n.x};const vec3 e=n*.09f-r*1.05f;decal(m,o+e,r*2.1f,{0,.79f,0},tRim[i/9%2?2:3],.05f);}
      }
    };
    side({g.x1,g.z0},{g.x0,g.z0},{0,1},true);side({g.x0,g.z1},{g.x1,g.z1},{0,-1},false);side({g.x0,g.z0},{g.x0,g.z1},{1,0},false);side({g.x1,g.z1},{g.x1,g.z0},{-1,0},false);
    if(g.n1>g.n0) {                                                    // round the station
      side({g.n1,g.nz0},{g.n0,g.nz0},{0,1},false);side({g.n0,g.nz0},{g.n0,g.z0},{1,0},false);side({g.n1,g.z0},{g.n1,g.nz0},{-1,0},false);
    }
    int nth=0;
    for(auto &q:g.gates) {
      nth++;
      if(q.n.y>0 && q.p.x>g.n0-2 && q.p.x<g.n1+2) continue;            // the way to the station
      const vec3 n{q.n.x,0,q.n.y};const vec3 at{q.p.x+n.x*1.7f,q.y,q.p.y+n.z*1.7f};
      if(!mine(at.x,at.z) || q.y<-1.5f) continue;
      MB m=k.mb();const float yaw=atan2f(-n.x,n.z);                     // x along the fence, z towards the town
      m.X=mAt(at,yaw);
      const float w=q.w+(q.road?1.2f:.3f);barrier(m,w,q.road);
      k.solid(SOL_BOX,at,{w*.5f,0,.12f},yaw,at.y-.3f,at.y+1.25f,at.y+1.25f,SF_WOOD,true);
      if(!q.road) {if(q.w>1.9f) board(m,{0,1.32f,-.1f},1.5f,.56f,tRim[3]);continue;}
      board(m,{0,1.5f,-.25f},q.w>5?3.4f:2.4f,q.w>5?1.27f:.9f,tRim[0]);
      const float e=w*.5f-.1f;                                          // no entry for anybody
      m.st=S(0x8d9294,M_METAL,.5f,0,.5f);m.cyl({e+.45f,0,.1f},{e+.45f,2.6f,.1f},.032f,.032f,7,true);
      m.st=S(0xb3161c,M_PLAIN,.5f,.08f);m.cyl({e+.45f,2.25f,.13f},{e+.45f,2.25f,.15f},.36f,.36f,24,true);m.st=S(0xf6f6f2,M_PLAIN,.5f,.08f);m.cyl({e+.45f,2.25f,.15f},{e+.45f,2.25f,.158f},.27f,.27f,24,true);
      if(q.deck) {                                                      // up here the fence on the ground is of no use
        const vec3 r{n.z,0,-n.x},o=at-n*1.7f;MB f=k.mb();const int c=std::max(1,int((q.w+1)/2.6f));
        for(int i=0;i<c;i++) hoarding(f,o+r*((q.w+1)*(float(i)/c-.5f)),o+r*((q.w+1)*(float(i+1)/c-.5f)),n,0,i);
      }
      for(float s:{-1.f,1.f}) {const vec3 p=at+n*(1.1f+.4f*(nth%3))+vec3{n.z,0,-n.x}*(s*(w*.5f-.4f-.5f*(nth%2)));k.prop(PR_CONE,q.deck?p:onGround(p),float(nth));}
      if(!q.deck && q.w>5) {const vec3 p=onGround(at+vec3{n.z,0,-n.x}*(w*.5f+2.4f)-n*.1f);m.X=mat4();m.st=S(nth%2?0x93815f:0x85827b,M_ROOF,.98f);m.cyl(p-vec3{0,.2f,0},p+vec3{0,.95f,0},1.25f,.12f,14,true);k.solid(SOL_CYL,p,{.8f,0,.8f},0,p.y-.2f,p.y+.7f,p.y+.7f,SF_GRASS);}
    }
  }
