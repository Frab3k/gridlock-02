  // Shops. Included inside Kit::OsmTile. Each kind is fitted out like a real shop of its kind; every piece on the shelves can be bought, see shopping.inc.
  struct Fitter {
    OsmTile &t;
    ShopPlace &p;
    int seed;
    MB m;
    std::vector<int> stock;                                          // goods of this shop
    static constexpr size_t MOST=4200;
    Fitter(OsmTile &t_,ShopPlace &p_,int seed_):t(t_),p(p_),seed(seed_),m(t_.k.mb()) {for(int i=0;i<GOOD_N;i++) if(GOODS[i].shop==p.type && forSale(i)) stock.push_back(i);}
    float yaw(float dx,float dz) const {const vec3 d=p.n*dx+p.s*dz;return atan2f(d.z,d.x);}
    void box(float x,float z,float y,vec3 h,Finish f,bool hit=false,int skip=0) {t.block(p.at(x,z,y),h,yaw(1,0),f,hit,skip);}   // h: depth, height, width
    void put(int good,float x,float z,float y,float fx,float fz) {
      if(p.item.size()<MOST) p.item.push_back({p.at(x,z,y),yaw(fx,fz),uint8_t(good),uint8_t((int(p.item.size()/5)+seed)&3)});
    }
    static float step(int g) {return GOODS[g].h.z*2+(GOODS[g].shape==GS_BOOK?.004f:GOODS[g].shape==GS_HANG?.05f:.022f);}
    // Shelves L long, starting at (x,z) and running along (dx,dz); the customer stands on the side (fx,fz). y: heights of the boards.
    void shelf(float x,float z,float dx,float dz,float fx,float fz,float L,std::vector<float> y,float depth,float top,Finish body,Finish board,const std::vector<int> &goods,bool back=true) {
      if(L<.7f || goods.empty()) return;
      auto part=[&](float a,float b,float lo,float hi,float d0,float d1,Finish f) {       // along, up, out from the back
        const float ca=(a+b)*.5f,cd=(d0+d1)*.5f;
        MB q=t.k.mb();q.X=mAt(p.at(x+dx*ca+fx*cd,z+dz*ca+fz*cd,0),yaw(fx,fz));q.st=f;
        q.bbox({-(d1-d0)*.5f,lo,-(b-a)*.5f},{(d1-d0)*.5f,hi,(b-a)*.5f});
      };
      if(back) part(0,L,0,top,0,.03f,body);
      part(0,L,0,.09f,.03f,depth-.04f,body);
      const int n=std::max(1,int(roundf(L/1.2f)));
      for(int i=0;i<=n;i++) {const float a=std::min(L-.03f,L*i/n);part(a,a+.03f,0,top,.02f,depth-.02f,body);}
      for(float v:y) {part(0,L,v-.025f,v,.02f,depth,board);part(0,L,v-.045f,v-.003f,depth,depth+.008f,S(p.type==SH_GROCER?0xf2d23a:0xf0f0ec,M_PLAIN,.6f));}
      const vec3 c=p.at(x+dx*L*.5f+fx*depth*.5f,z+dz*L*.5f+fz*depth*.5f,0);
      t.k.solid(SOL_BOX,c,{depth*.5f,0,L*.5f},yaw(fx,fz),p.c.y,p.c.y+top,p.c.y+top,SF_METAL,top<1.2f);
      for(size_t l=0;l<y.size();l++) {
        const float room=(l+1<y.size()?y[l+1]:top+.25f)-y[l]-.03f;
        for(int i=0;i<n;i++) {                                       // every bay shows one kind of goods side by side, as on real shelves
          int g=-1;
          for(size_t k=0;k<goods.size() && g<0;k++) {const int c_=goods[(i+l*2+k+seed)%goods.size()];if(GOODS[c_].h.y*2<room) g=c_;}
          if(g<0) continue;
          const float w=step(g),a0=L*i/n+.04f,a1=L*(i+1)/n-.01f;
          for(float a=a0+w*.5f;a+w*.5f<a1;a+=w) for(int row=0;row<(p.X*p.Z>26?1:2);row++) {
            const float d=depth-.025f-GOODS[g].h.x-row*(2*GOODS[g].h.x+.008f);
            if(d-GOODS[g].h.x<.03f) break;
            put(g,x+dx*a+fx*d,z+dz*a+fz*d,y[l],fx,fz);
          }
        }
      }
    }
    // Shelves along the walls and, where there is room, free-standing rows with two sides.
    void walls(std::vector<float> y,float depth,float top,Finish body,Finish board,const std::vector<int> &side,const std::vector<int> &rear,bool rearToo=true) {
      const float X=p.X,Z=p.Z,front=X-2.5f,L=front-(-X+.75f);
      if(rearToo) shelf(-X+.04f,-Z+.65f,0,1,1,0,2*Z-1.3f,y,depth,top,body,board,rear);
      for(float e:{-1.f,1.f}) shelf(-X+.75f,e*(Z-.04f),1,0,0,-e,L,y,depth,top,body,board,side);
    }
    void rows(std::vector<float> y,float depth,float top,Finish body,Finish board,const std::vector<int> &goods) {
      const float x0=-p.X+1.75f,L=std::min(9.f,p.X-3.0f-x0),room=p.Z-1.75f;
      if(L<1.2f || room<.35f) return;
      const int n=std::max(1,int((2*room+1.35f)/2.05f));
      for(int i=0;i<n;i++) {
        const float z=(i-(n-1)*.5f)*2.05f;
        for(float e:{-1.f,1.f}) shelf(x0,z,1,0,0,e,L,y,depth,top,body,board,goods,true);
      }
    }
    template<class F> void tables(float w,float d,F &&f) {           // f(x,z,index) for tables that fit in the middle
      const float x0=-p.X+2.0f,x1=p.X-3.0f,z1=p.Z-1.7f;
      if(x1<x0-.2f || z1<0) return;
      const int nx=std::max(1,int((x1-x0)/(2*d+1.15f))+1),nz=std::max(1,int(2*z1/(2*w+1.15f))+1);
      int i=0;
      for(int a=0;a<nx;a++) for(int b=0;b<nz;b++) f(nx>1?lerp(x0,x1,float(a)/(nx-1)):(x0+x1)*.5f,nz>1?lerp(-z1,z1,float(b)/(nz-1)):0.f,i++);
    }
    void table(float x,float z,float d,float w,float h,Finish top,Finish leg) {
      box(x,z,h-.04f,{d,.02f,w},top);
      for(float a:{-1.f,1.f}) for(float b:{-1.f,1.f}) box(x+a*(d-.05f),z+b*(w-.05f),0,{.025f,(h-.04f)*.5f,.025f},leg);
      t.k.solid(SOL_BOX,p.at(x,z),{d,0,w},yaw(1,0),p.c.y,p.c.y+h,p.c.y+h,SF_WOOD,true);
    }
    void mannequin(float x,float z,int i) {
      static const unsigned top[]={0x8a2f3a,0x2f4a66,0xd9cdb8,0x3f5a48},low[]={0x23262c,0x2f4666,0x5a4a3a,0x1f2126};
      m.X=mAt(p.at(x,z),yaw(1,0));
      const Finish skin=S(0xe9e4dc,M_PLAIN,.35f);
      m.st=S(0xb9bdc0,M_METAL,.3f);m.cyl({0,0,0},{0,.02f,0},.18f,.18f,14,true);
      for(float e:{-.085f,.085f}) {m.st=S(low[i&3],M_CLOTH,.95f);m.cyl({0,.10f,e},{0,.92f,e*.8f},.065f,.088f,9,false);m.st=skin;m.cyl({0,.02f,e},{0,.10f,e},.035f,.05f,7,false);}
      m.st=S(top[i&3],M_CLOTH,.95f);m.cyl({0,.88f,0},{0,1.12f,0},.145f,.125f,12,false);m.cyl({0,1.12f,0},{0,1.42f,0},.125f,.17f,12,false);m.cyl({0,1.42f,0},{0,1.48f,0},.17f,.06f,12,false);
      for(float e:{-1.f,1.f}) {m.st=S(top[i&3],M_CLOTH,.95f);m.cyl({0,1.42f,e*.17f},{.03f,1.12f,e*.24f},.05f,.042f,7,false);m.st=skin;m.cyl({.03f,1.12f,e*.24f},{.12f,.88f,e*.22f},.036f,.028f,7,true);}
      m.st=skin;m.cyl({0,1.46f,0},{0,1.56f,0},.045f,.045f,8,false);m.ball({0,1.66f,0},{.085f,.115f,.075f},12,8);
      m.X=mTrans({0,0,0});
      t.k.solid(SOL_CYL,p.at(x,z),{.2f,0,.2f},0,p.c.y,p.c.y+1.75f,p.c.y+1.75f,SF_CONCRETE,true);
    }
    void sign(vec4 uv,float x,float z,float y,float fx,float fz,float w,float h,float glow=.12f) {   // a board that faces (fx,fz), its middle at height y
      const vec3 f=p.n*fx+p.s*fz,r{f.z,0,-f.x};
      MB q=t.k.facade(p.at(x,z,0),r,f);
      q.st=S(0x26282b,M_METAL,.5f);q.box({0,y,-.02f},{w*.5f+.02f,h*.5f+.02f,.02f});
      decal(q,{-w*.5f,y-h*.5f,.004f},{w,0,0},{0,h,0},uv,glow);
    }
    std::vector<int> only(std::initializer_list<const char*> names) const {
      std::vector<int> v;for(int g:stock) for(auto *n:names) if(!strcmp(GOODS[g].name,n)) v.push_back(g);
      return v.empty()?stock:v;
    }
    void counter() {                                                 // the till by the way out, with the clerk behind it
      const float x=p.X-1.45f,z=p.side*(p.Z-1.25f);
      const bool belt=p.type==SH_GROCER;
      const Finish body=p.type==SH_BAKER || p.type==SH_BOOKS || p.type==SH_FLOWERS?S(0x8a6440,M_WOOD,.55f):S(0xe6e6e2,M_PLAIN,.4f),top=S(belt?0x1d1f22:0x3a3d40,belt?M_RUBBER:M_STONE,.4f);
      box(x,z,0,{.75f,.44f,.30f},body,true);box(x,z,.88f,{.78f,.02f,.33f},top);
      if(belt) box(x-.25f,z,.90f,{.45f,.006f,.2f},S(0x101214,M_RUBBER,.9f));
      box(x+.45f,z,.90f,{.10f,.05f,.13f},S(0x2a2d31,M_PLAIN,.5f));   // the register, its screen towards the clerk, and a card reader
      box(x+.45f,z-.06f*p.side,1.0f,{.13f,.10f,.012f},S(0x1c1e21,M_PLAIN,.4f));
      box(x+.45f,z-.06f*p.side+.014f*p.side,1.02f,{.115f,.08f,.002f},S(0x9ad0f0,M_GLOW,.4f,.5f));
      box(x+.10f,z-p.side*.2f,.90f,{.045f,.02f,.03f},S(0x303338,M_PLAIN,.5f));
      sign(ShopSigns::pay,x,z,2.25f,0,-p.side,.66f,.22f,.3f);
      for(float e:{-.28f,.28f}) {m.X=mTrans({0,0,0});m.st=S(0x8d9296,M_METAL,.4f);m.cyl(p.at(x+e,z,2.36f),p.at(x+e,z,p.H),.005f,.005f,3,false);}
      p.till=p.at(x,z-p.side*.75f);p.clerk=p.at(x+.1f,z+p.side*.62f);
    }
    void gates() {                                                   // the aerials that watch what is carried out
      for(float e:{-1.f,1.f}) {
        const float z=p.doorZ+e*(p.doorW*.5f+(p.mall?.04f:.14f)),x=p.doorX-(p.mall?.55f:.95f);
        box(x,z,0,{.24f,.03f,.05f},S(0x6a6e72,M_PLAIN,.5f));
        box(x,z,.06f,{.21f,.72f,.018f},S(0xd8dbdd,M_PLAIN,.35f));box(x,z,.20f,{.13f,.52f,.021f},S(0xa9c3cc,M_PLAIN,.2f));
        box(x,z,1.50f,{.21f,.02f,.022f},S(0xb0302c,M_PLAIN,.4f));
        t.k.solid(SOL_BOX,p.at(x,z),{.22f,0,.03f},yaw(1,0),p.c.y,p.c.y+1.54f,p.c.y+1.54f,SF_METAL,true);
      }
    }
    void lights() {
      const int nx=std::max(1,int(p.X/2.4f)),nz=std::max(1,int(p.Z/2.4f));
      for(int a=0;a<nx;a++) for(int b=0;b<nz;b++) {
        const float x=(2*(a+.5f)/nx-1)*p.X,z=(2*(b+.5f)/nz-1)*p.Z;
        MB q=t.k.mb();q.X=mAt(p.at(x,z,p.H-.03f),yaw(1,0));q.st=S(p.type==SH_BAKER||p.type==SH_BOOKS?0xffe4b8:0xfafcff,M_GLOW,.5f,.6f);q.box({0,0,0},{.62f,.02f,.10f});
        if((a+b)%2==0 || nx*nz<4) t.k.bulbs.push_back(p.at(x,z,p.H-.35f));
      }
    }
    void run() {
      static const unsigned floor[]={0xdad9d4,0xb99a74,0xcfc6b8,0xc3c6c8,0x9a6f48,0xe6e8e6,0xb98f62,0x6d7276,0xd9d3c2,0xa9a59a,0x3a3d42};
      static const unsigned wall[]={0xeef0ea,0xe9e4da,0xe6dfd2,0xdfe3e6,0xd8c9a8,0xf0f4f1,0xead6b2,0xe4e6e8,0xf2e2b0,0xdfe6d6,0xd9dcdf};
      const bool wood=p.type==SH_CLOTHES || p.type==SH_BOOKS || p.type==SH_BAKER;
      m.X=mAt(p.at(0,0,.014f),yaw(1,0));m.st=S(floor[p.type],wood?M_WOOD:M_STONE,wood?.55f:.3f);
      m.quad({-p.X,0,p.Z},{p.X,0,p.Z},{p.X,0,-p.Z},{-p.X,0,-p.Z});
      const Finish w=S(wall[p.type],M_PLAIN,.9f);
      box(-p.X-.05f,0,0,{.05f,p.H*.5f,p.Z},w,p.solid);for(float e:{-1.f,1.f}) box(0,e*(p.Z+.05f),0,{p.X,p.H*.5f,.05f},w,p.solid);
      m.X=mTrans({0,0,0});
      lights();counter();if(p.type!=SH_GYM) gates();
      const Finish white=S(0xeceeed,M_METAL,.45f),grey=S(0xb9bdc0,M_METAL,.4f),oak=S(0xa87a4a,M_WOOD,.6f),dark=S(0x2a2c30,M_METAL,.5f),black=S(0x17181a,M_PLAIN,.6f);
      const float X=p.X,Z=p.Z;
      switch(p.type) {
        case SH_GROCER: {
          const auto drinks=only({"Milk","Mineral water","Orange juice"}),dry=only({"Tin of beans","Pasta","Cereal","Crisps","Mineral water","Orange juice","Bread"});
          shelf(-X+.04f,-Z+.65f,0,1,1,0,2*Z-1.3f,{.22f,.66f,1.10f,1.54f},.52f,2.02f,S(0xf4f6f7,M_PLAIN,.3f),S(0xdfe6ea,M_PLAIN,.3f),drinks);       // the cold shelves
          box(-X+.38f,0,2.02f,{.36f,.10f,Z-.63f},S(0xf4f6f7,M_PLAIN,.3f));box(-X+.60f,0,1.97f,{.03f,.012f,Z-.70f},S(0xe8f6ff,M_GLOW,.4f,.8f));
          for(float e:{-1.f,1.f}) shelf(-X+.95f,e*(Z-.04f),1,0,0,-e,X-2.5f+X-.95f-(e==-p.side?1.9f:0),{.14f,.54f,.94f,1.34f},.40f,1.80f,white,grey,dry);
          rows({.14f,.50f,.86f,1.22f},.36f,1.56f,white,grey,dry);
          const int apple=only({"Apple"})[0];                        // fruit in sloping crates by the door
          for(int i=0;i<3;i++) {
            const float x=X-4.05f+i*.62f,z=-p.side*(Z-.42f);
            if(x<-X+1.2f) continue;
            box(x,z,0,{.29f,.34f,.36f},S(0x3a5a34,M_PLAIN,.7f),true);box(x,z,.68f,{.28f,.05f,.34f},oak);
            for(int a=0;a<5;a++) for(int b=0;b<6;b++) {put(apple,x-.21f+a*.105f,z-.27f+b*.108f,.75f,0,p.side);if(!p.item.empty()) p.item.back().var=uint8_t(i);}
          }
          break;
        }
        case SH_CLOTHES: {
          const auto hang=only({"Jacket","Dress","Shirt"}),fold=only({"T-shirt","Jeans"});
          for(float e:{-1.f,1.f}) {                                  // rails along the walls, a shelf above them
            const float x0=-X+(e==p.side?2.1f:.4f),L=X-2.6f-x0,z=e*(Z-.36f);
            if(L<1) continue;
            m.st=S(0xb0b4b6,M_METAL,.3f);m.cyl(p.at(x0,z,1.72f),p.at(x0+L,z,1.72f),.014f,.014f,6,true);
            for(int i=0,n=std::max(1,int(L/1.5f));i<=n;i++) m.cyl(p.at(x0+L*i/n,z,1.72f),p.at(x0+L*i/n,e*Z,1.72f),.01f,.01f,5,false);
            box(x0+L*.5f,e*(Z-.18f),2.0f,{L*.5f,.015f,.17f},oak);
            for(float a:{L-.25f,L-.62f}) {put(only({"City backpack"})[0],x0+a,e*(Z-.24f),1.70f-.46f,0,-e);p.item.back().var=uint8_t(int(a*3+seed+(e>0))&3);}
            for(float a=.06f;a<L-.90f;a+=.085f) {const int g=hang[int(a/1.05f+(e>0?1:0))%hang.size()];put(g,x0+a,z,1.68f-GOODS[g].h.y*2,0,-e);p.item.back().var=uint8_t(int(a/.35f)&3);}
            for(float a=.2f;a<L-.1f;a+=.34f) for(int k=0;k<3;k++) {put(fold[int(a/1.4f)%fold.size()],x0+a,e*(Z-.18f),2.03f+k*.042f,0,-e);p.item.back().var=uint8_t(int(a/.34f)&3);}
          }
          tables(.75f,.48f,[&](float x,float z,int i) {              // jumpers and jeans in piles
            table(x,z,.48f,.75f,.80f,oak,dark);
            for(int a=0;a<2;a++) for(int b=0;b<5;b++) for(int k=0;k<5;k++) {const int g=fold[(i+a+b)%fold.size()];put(g,x-.23f+a*.46f,z-.56f+b*.28f,.80f+k*GOODS[g].h.y*2.05f,a?1:-1,0);p.item.back().var=uint8_t((b+i)&3);}
          });
          for(int i=0;i<2;i++) if(fabsf(-p.side*(Z-.6f-i*.8f)-p.doorZ)>p.doorW*.5f+.5f) mannequin(X-.75f,-p.side*(Z-.6f-i*.8f),seed+i);
          const float cz=p.side*(Z-.62f);                            // two fitting rooms in the corner
          for(int i=0;i<2 && i*1.0f<2*Z-3;i++) {
            const float z=cz-p.side*i*1.05f;
            box(-X+.6f,z+p.side*.52f,0,{.58f,1.05f,.02f},white,true);box(-X+.6f,z-p.side*.52f,0,{.58f,1.05f,.02f},white,true);
            m.st=S(0x7a2f3a,M_CLOTH,.95f);for(int k=0;k<5;k++) m.cyl(p.at(-X+1.16f,z-p.side*(.45f-k*.1f),.12f),p.at(-X+1.16f,z-p.side*(.45f-k*.1f),2.0f),.05f,.045f,6,false);
            box(-X+.03f,z,.2f,{.01f,.85f,.3f},S(0xc9d6da,M_METAL,.04f,0,1));
          }
          break;
        }
        case SH_SHOES: {
          walls({.24f,.60f,.96f,1.32f,1.68f},.34f,2.05f,oak,S(0xf0ede6,M_PLAIN,.5f),stock,stock);
          tables(.55f,.32f,[&](float x,float z,int i) {
            if(i%2==0) {                                             // a bench to try them on, and a low mirror
              box(x,z,.0f,{.05f,.19f,.45f},dark);box(x,z,.38f,{.24f,.05f,.62f},S(0x8a3a32,M_CLOTH,.9f),true);
              box(x+.62f,z,0,{.02f,.28f,.22f},dark);box(x+.598f,z,.03f,{.003f,.24f,.19f},S(0xc9d6da,M_METAL,.04f,0,1));
            } else {
              table(x,z,.32f,.55f,.62f,oak,dark);
              for(int a=0;a<4;a++) {put(stock[(i/2+a)%stock.size()],x,z-.39f+a*.26f,.62f,1,0);}
            }
          });
          break;
        }
        case SH_TECH: {
          const auto boxes=only({"Headphones","Camera","Video game"});
          for(float e:{-1.f,1.f}) shelf(-X+.75f,e*(Z-.04f),1,0,0,-e,2*X-3.25f,{.20f,.58f,.96f,1.34f},.34f,1.78f,dark,S(0x4a4e53,M_METAL,.5f),boxes);
          box(-X+.05f,0,0,{.05f,p.H*.45f,Z-.7f},black);              // the wall of televisions
          for(int r=0;r<2;r++) for(float z=-Z+1.45f;z<Z-1.3f;z+=1.42f) {
            static const unsigned pic[]={0x3a7ac0,0x5aa04a,0xd87a3a,0x7a4ab0,0x2fa0a0,0xc04a5a};
            const int c=int(fabsf(z*3))+r*2;
            box(-X+.13f,z,.72f+r*.92f,{.03f,.39f,.66f},black);box(-X+.163f,z,.75f+r*.92f,{.002f,.36f,.63f},S(pic[c%6],M_GLOW,.4f,.5f));
            box(-X+.166f,z,.75f+r*.92f,{.002f,.13f,.63f},S(rgb(pic[c%6])*.45f,M_GLOW,.4f,.35f));
          }
          const int phone=only({"Mobile phone"})[0],lap=only({"Laptop"})[0];
          tables(.95f,.42f,[&](float x,float z,int i) {
            table(x,z,.42f,.95f,.86f,S(0xc49a66,M_WOOD,.5f),S(0xb9bdc0,M_METAL,.4f));
            for(int b=0;b<(i%2?4:6);b++) for(float e:{-1.f,1.f}) {const float n=i%2?4:6,zz=z-.95f+(b+.5f)*1.9f/n;put(i%2?lap:phone,x+e*(i%2?.18f:.24f),zz,.86f,e,0);}
          });
          break;
        }
        case SH_BOOKS: {
          walls({.12f,.44f,.76f,1.08f,1.40f,1.72f},.26f,2.08f,S(0x7a5232,M_WOOD,.6f),S(0x8f6340,M_WOOD,.6f),stock,stock);
          tables(.70f,.42f,[&](float x,float z,int i) {              // new titles lying in piles
            table(x,z,.42f,.70f,.76f,S(0x8f6340,M_WOOD,.6f),S(0x5a3c24,M_WOOD,.7f));
            for(int a=0;a<2;a++) for(int b=0;b<5;b++) {const int g=stock[(i+a*2+b)%stock.size()];put(g,x-.2f+a*.4f,z-.54f+b*.27f,.76f,a?1:-1,0);p.item.back().var=uint8_t((a+b)&3);}
          });
          break;
        }
        case SH_CHEMIST:
          walls({.16f,.50f,.84f,1.18f,1.52f},.30f,1.90f,white,S(0xf4f8f6,M_PLAIN,.35f),stock,stock);
          rows({.14f,.46f,.78f,1.10f},.28f,1.40f,white,S(0xf4f8f6,M_PLAIN,.35f),stock);
          for(float e:{0.f,1.f}) box(-X+.40f,0,2.25f,{.01f,e?.07f:.21f,e?.21f:.07f},S(0x35c070,M_GLOW,.5f,.7f));
          break;
        case SH_BAKER: {
          const auto big=only({"Rye bread"}),small=only({"Bread roll","Doughnut"}),cake=only({"Cheesecake","Doughnut"});
          shelf(-X+.04f,-Z+.65f,0,1,1,0,2*Z-1.3f,{.55f,.92f,1.29f,1.66f},.42f,2.05f,S(0x7a5232,M_WOOD,.6f),S(0xb98a56,M_WOOD,.6f),big);
          const float L=std::min(4.2f,2*X-4.2f);                     // cakes in a lit case along the wall
          if(L>1) {
            const float x=-X+1.5f+L*.5f,z=-p.side*(Z-.45f);
            box(x,z,0,{L*.5f,.40f,.38f},S(0x5a3a24,M_WOOD,.6f),true);
            for(float y:{.82f,1.14f}) {box(x,z,y-.012f,{L*.5f,.008f,.34f},S(0xe8eef0,M_PLAIN,.2f));for(float a=.12f;a<L-.1f;a+=.17f) for(float b:{-.1f,.12f}) put((int(a/.9f)&1)?small[0]:cake[int(a/1.8f)%cake.size()],x-L*.5f+a,z+p.side*b,y,0,p.side);}
            box(x,z,1.38f,{L*.5f,.015f,.36f},S(0xd9dcdd,M_METAL,.3f));box(x,z+p.side*.3f,1.36f,{L*.48f,.008f,.02f},S(0xffeac0,M_GLOW,.5f,.8f));
          }
          tables(.45f,.45f,[&](float x,float z,int i) {              // a few coffee tables, with room to walk between them
            if(i%4) return;
            m.st=S(0x2a2c30,M_METAL,.5f);m.cyl(p.at(x,z,0),p.at(x,z,.02f),.24f,.24f,12,true);m.cyl(p.at(x,z,0),p.at(x,z,.72f),.03f,.03f,7,false);
            m.st=S(0xb98a56,M_WOOD,.5f);m.cyl(p.at(x,z,.72f),p.at(x,z,.75f),.36f,.36f,18,true);
            t.k.solid(SOL_CYL,p.at(x,z),{.34f,0,.34f},0,p.c.y,p.c.y+.75f,p.c.y+.75f,SF_WOOD,true);
            for(float e:{-1.f,1.f}) {box(x,z+e*.62f,.42f,{.18f,.02f,.18f},S(0x7a5232,M_WOOD,.6f));box(x,z+e*.79f,.46f,{.18f,.2f,.015f},S(0x7a5232,M_WOOD,.6f));for(float a:{-.15f,.15f}) for(float b:{-.15f,.15f}) box(x+a,z+e*.62f+b,0,{.012f,.21f,.012f},S(0x2a2c30,M_METAL,.5f));}
            m.st=S(0xf4f2ec,M_PLAIN,.3f);m.cyl(p.at(x+.1f,z,.75f),p.at(x+.1f,z,.81f),.028f,.038f,9,true);
          });
          break;
        }
        case SH_SPORT: {
          const auto shirt=only({"Fan shirt"}),rest=only({"Grapple hook","Cap","Football"}),ball=only({"Football"});
          shelf(-X+.04f,-Z+.65f,0,1,1,0,2*Z-1.3f,{.20f,.62f,1.04f,1.46f},.40f,1.95f,dark,grey,rest);
          for(float e:{-1.f,1.f}) {
            const float x0=-X+.8f,L=X-2.6f-x0,z=e*(Z-.36f);if(L<1) continue;
            shelf(x0,e*(Z-.04f),1,0,0,-e,L-.95f,{.14f,.52f,.90f},.38f,1.16f,dark,grey,rest);   // balls and caps below, shirts above
            for(float y:{1.05f,1.98f}) {m.st=S(0xb0b4b6,M_METAL,.3f);const float r0=y<1.5f?L-.85f:0;m.cyl(p.at(x0+r0,z,y),p.at(x0+L,z,y),.013f,.013f,6,true);for(int i=0,n=std::max(1,int((L-r0)/1.5f));i<=n;i++) m.cyl(p.at(x0+r0+(L-r0)*i/n,z,y),p.at(x0+r0+(L-r0)*i/n,e*Z,y),.01f,.01f,5,false);
              if(y<1.5f) for(float a:{L-.25f,L-.62f}) {put(only({"Backpack"})[0],x0+a,e*(Z-.24f),y-.46f,0,-e);p.item.back().var=uint8_t(int(a*3+seed+(e>0))&3);}
              if(y>1.5f) for(float a=.06f;a<L-.04f;a+=.10f) {put(shirt[0],x0+a,z,y-.04f-.72f,0,-e);p.item.back().var=uint8_t(int(a/.7f)&1);}}
          }
          tables(.55f,.45f,[&](float x,float z,int) {                // a wire basket full of balls
            m.st=S(0x9a9ea2,M_METAL,.4f);
            for(int i=0;i<20;i++) {const float a=i*TAU/20;m.cyl(p.at(x+cosf(a)*.46f,z+sinf(a)*.46f,0),p.at(x+cosf(a)*.5f,z+sinf(a)*.5f,.72f),.006f,.006f,3,false);}
            for(float y:{.02f,.36f,.72f}) for(int i=0;i<20;i++) {const float a=i*TAU/20,b=(i+1)*TAU/20,r=.46f+.04f*y;m.cyl(p.at(x+cosf(a)*r,z+sinf(a)*r,y),p.at(x+cosf(b)*r,z+sinf(b)*r,y),.007f,.007f,3,false);}
            t.k.solid(SOL_CYL,p.at(x,z),{.48f,0,.48f},0,p.c.y,p.c.y+.72f,p.c.y+.72f,SF_METAL,true);
            for(int l=0;l<3;l++) for(int i=0;i<7;i++) {const float a=i*TAU/6+l*.5f,r=i<6?.29f:0;put(ball[0],x+cosf(a)*r,z+sinf(a)*r,.06f+l*.21f,1,0);}
          });
          break;
        }
        case SH_GYM: {                                               // treadmills along one wall, barbells along the other
          const float x0=-X+1.05f,x1=X-3.1f;
          const int n=std::max(1,int((x1-x0)/1.55f)+1);
          for(int e=0;e<2;e++) for(int i=0;i<n;i++) {
            const float side=e?p.side:-p.side,x=n>1?lerp(x0,std::max(x0,x1),float(i)/(n-1)):x0;
            if(Z<1.6f && e) continue;
            const vec3 face=p.s*side;                                 // everybody looks at his wall
            const float a=atan2f(face.z,face.x);
            if(!e) {
              const float z=side*(Z-1.15f);const vec3 o=p.at(x,z);
              MB q=t.k.mb();q.X=mAt(o,a);
              q.st=dark;q.roundBox({0,.07f,0},{.86f,.07f,.36f},.03f);q.st=S(0x0e0f10,M_RUBBER,.95f);q.box({-.06f,.145f,0},{.72f,.006f,.25f});
              q.st=S(0xa8adb1,M_METAL,.35f);for(float w:{-.33f,.33f}) {q.cyl({.66f,.12f,w},{.80f,1.18f,w},.026f,.026f,14,true);q.cyl({.78f,1.05f,w},{.28f,.98f,w},.018f,.018f,12,true);}
              q.st=black;q.box({.80f,1.24f,0},{.04f,.14f,.36f});q.st=S(0x6ad0ff,M_GLOW,.4f,.5f);q.box({.757f,1.26f,0},{.004f,.09f,.20f});
              t.k.solid(SOL_BOX,o,{.86f,0,.36f},a,p.c.y,p.c.y+.14f,p.c.y+.14f,SF_WOOD,true);
              p.station.push_back({o+face*-.02f+vec3{0,.15f,0},a,0});
            } else {
              const float z=side*(Z-.95f);const vec3 o=p.at(x,z);
              MB q=t.k.mb();q.X=mAt(o,a);
              q.st=S(0x1d1f22,M_RUBBER,.95f);q.box({-.10f,.008f,0},{.62f,.008f,.70f});
              q.st=dark;for(float w:{-.44f,.44f}) {q.box({.60f,.72f,w},{.035f,.72f,.035f});q.box({.50f,.03f,w},{.26f,.03f,.035f});q.box({.55f,1.12f,w},{.05f,.02f,.03f});}
              q.st=S(0xb4b8bc,M_METAL,.25f,0,.8f);q.cyl({.53f,1.16f,-.78f},{.53f,1.16f,.78f},.014f,.014f,12,true);
              for(float w:{-1.f,1.f}) {q.st=S(0x17181a,M_RUBBER,.6f);q.cyl({.53f,1.16f,w*.56f},{.53f,1.16f,w*.62f},.205f,.205f,26,true);q.st=S(0x2a5ab0,M_RUBBER,.5f);q.cyl({.53f,1.16f,w*.625f},{.53f,1.16f,w*.66f},.16f,.16f,24,true);}
              t.k.solid(SOL_BOX,o+face*.60f,{.10f,0,.70f},a,p.c.y,p.c.y+1.4f,p.c.y+1.4f,SF_METAL,true);
              p.station.push_back({o+face*-.15f+vec3{0,.02f,0},a,1});
            }
          }
          const float ml=std::max(.6f,(x1-x0)*.5f+.7f),mx=(x0+std::max(x0,x1))*.5f;     // stripes on the wall
          box(mx,p.side*(Z-.02f),1.62f,{ml,.11f,.012f},S(0xb8282c,M_PLAIN,.6f));box(mx,p.side*(Z-.02f),1.90f,{ml,.04f,.012f},S(0x17181c,M_PLAIN,.6f));
          box(-X+.35f,0,0,{.24f,.02f,std::min(1.2f,Z-1.3f)},dark,true);box(-X+.35f,0,.55f,{.24f,.02f,std::min(1.2f,Z-1.3f)},dark);     // dumbbells on a rack
          for(int l=0;l<2;l++) for(float z=-std::min(1.1f,Z-1.4f);z<std::min(1.1f,Z-1.4f);z+=.26f) {
            const float r=.055f+.012f*(l^1);MB q=t.k.mb();q.X=mAt(p.at(-X+.35f,z,l*.55f+.04f+r),yaw(1,0));q.st=S(0x9ea3a7,M_METAL,.3f,0,.7f);q.cyl({-.08f,0,0},{.08f,0,0},.014f,.014f,10,true);
            q.st=black;for(float e:{-1.f,1.f}) q.cyl({e*.08f,0,0},{e*.16f,0,0},r,r,6,true);
          }
          break;
        }
        case SH_TOYS:
          walls({.16f,.58f,1.00f,1.42f},.40f,1.90f,S(0xf0b81e,M_PLAIN,.5f),S(0x2a7ac0,M_PLAIN,.5f),stock,stock);
          rows({.14f,.52f,.90f},.36f,1.30f,S(0xd8402c,M_PLAIN,.5f),S(0xf4f2ec,M_PLAIN,.5f),stock);
          break;
        case SH_FLOWERS: {
          auto bucket=[&](float x,float z,float y,int g,int v) {
            m.st=S(0x5f6a6e,M_METAL,.5f);m.cyl(p.at(x,z,y),p.at(x,z,y+.26f),.10f,.13f,12,true);
            for(int i=0;i<4;i++) {const float a=i*TAU/4+.4f;put(g,x+cosf(a)*.055f,z+sinf(a)*.055f,y+.12f,1,0);p.item.back().var=uint8_t(v&3);}
          };
          for(int r=0;r<3;r++) {                                     // steps along the rear wall and the free side
            box(-X+.2f+.36f*(2-r)*1.f,0,0,{.18f,.12f+.19f*r,Z-.7f},oak,true);
            for(float z=-Z+.95f;z<Z-.8f;z+=.34f) bucket(-X+.2f+.36f*(2-r),z,.24f+.38f*r,stock[(int((z+Z)/1.05f)+r)%stock.size()],int((z+Z)/.34f)+r);
          }
          tables(.60f,.40f,[&](float x,float z,int i) {
            table(x,z,.40f,.60f,.60f,oak,dark);
            for(int a=0;a<2;a++) for(int b=0;b<3;b++) bucket(x-.19f+a*.38f,z-.38f+b*.38f,.60f,stock[(i+a+b)%stock.size()],i+a*2+b);
          });
          for(float e:{-1.f,1.f}) t.plant(p.at(-X+1.9f,e*(Z-.4f)),1.5f,seed+int(e*3));
          break;
        }
      }
      if((seed*7+3)%4==0 && p.H>2.7f) sign(ShopSigns::sale,-X+.09f,0,p.H-.42f,1,0,.6f,.6f,.1f);
      m.X=mTrans({0,0,0});
    }
  };
  void fitShop(ShopPlace p,int seed) {
    p.side=p.doorZ>0?-1:1;
    Fitter f{*this,p,seed};f.run();
    k.stores.push_back(std::move(p));
  }
  // A shop in a small house on the street: one room behind the door.
  void streetShop(const Plan &p,int seed) {
    const auto &q=p.rooms[0];const auto &e=p.entries[0];
    ShopPlace s;s.c=on(q.c,p.y);s.n=on(q.n,0);s.s={-s.n.z,0,s.n.x};s.X=q.hd-.12f;s.Z=q.hw-.12f;s.H=p.f-SLAB-.02f;
    const vec2 d=s.in(on(e.at,p.y));
    s.doorX=d.x;s.doorZ=d.y;
    if(s.X>7.5f) {const float o=s.X-7.5f;s.c+=s.n*o;s.doorX-=o;s.X=7.5f;s.solid=true;}        // only the front part of a large room, next to its door
    if(s.Z>7.5f) {const float o=clampf(s.doorZ,-(s.Z-7.5f),s.Z-7.5f);s.c+=s.s*o;s.doorZ-=o;s.Z=7.5f;s.solid=true;}
s.doorW=e.w;s.type=p.shop;s.name=p.shopName;
    fitShop(s,seed);
    // the name over the door, an awning in its colours and a small sign across the pavement
    const vec3 n=on(e.n,0),r{n.z,0,-n.x};
    MB m=k.facade(on(e.at,p.y),r,n);
    const ShopName &w=SHOP_NAME[p.shop][p.shopName];
    m.st=S(0x26282b,M_METAL,.5f);m.box({0,2.92f,.09f},{1.62f,.29f,.09f});
    decal(m,{-1.58f,2.66f,.185f},{3.16f,0,0},{0,.514f,0},ShopSigns::front[p.shop][p.shopName],.25f);
    m.st=S(w.bg,M_PLAIN,.6f);m.box({1.95f,2.75f,.45f},{.03f,.30f,.30f});
    m.st=S(w.fg,M_PLAIN,.6f);m.box({1.95f,2.75f,.45f},{.034f,.17f,.17f});
    m.st=S(0x26282b,M_METAL,.5f);m.box({1.95f,3.07f,.38f},{.015f,.015f,.38f});
    if(p.n*p.f>3.55f) {                                                   // an awning: people wait under it for the rain to stop
      const int N=10;const float X=1.80f,y0=3.46f,y1=3.24f,z0=.20f,z1=1.55f;
      for(int i=0;i<N;i++) {
        const float a=lerp(-X,X,float(i)/N),b=lerp(-X,X,float(i+1)/N);
        m.st=S(i&1?0xe9e4d6:w.bg,M_CLOTH,.9f);
        m.quad({a,y1,z1},{b,y1,z1},{b,y0,z0},{a,y0,z0});m.quad({a,y0,z0},{b,y0,z0},{b,y1,z1},{a,y1,z1});
        m.quad({a,y1-.20f,z1},{b,y1-.20f,z1},{b,y1,z1},{a,y1,z1});m.quad({a,y1,z1},{b,y1,z1},{b,y1-.20f,z1},{a,y1-.20f,z1});
      }
      m.st=S(0x26282b,M_METAL,.5f);for(float x:{-X,X}) m.cyl({x,y0,z0-.18f},{x,y1,z1},.014f,.014f,8,false);m.cyl({-X,y1,z1},{X,y1,z1},.014f,.014f,8,false);
    }
  }
  // ---- the shopping centre under the roof of the stadium: two arcades that meet at an indoor pitch ----
  static constexpr float AISLE=OsmWorld::MALL_AISLE,HALL=OsmWorld::MALL_HALL,SHOPH=4.4f,ARCH=9;
  void arena(const House &b,int seed) {
    const Plan &p=*b.plan;
    const float F=p.y,top=b.y+b.h;
    const vec3 A=on(p.entries[0].at,F),B=on(p.entries[1].at,F),u=norm(B-A),v{-u.z,0,u.x},mid=(A+B)*.5f;
    const float R=len(B-A)*.5f,yu=atan2f(u.z,u.x);
    arenaShell(b);
    for(auto &e:p.entries) {                                         // the name over both entrances
      const vec3 n=on(e.n,0),r{n.z,0,-n.x};MB m=k.facade(on(e.at,F),r,n);
      m.st=S(0xb9bdc0,M_METAL,.4f);m.box({0,4.45f,1.0f},{5.2f,.12f,1.1f});for(float x:{-4.9f,4.9f}) m.box({x,2.2f,1.95f},{.12f,2.2f,.12f});
      m.st=S(0x26282b,M_METAL,.5f);m.box({0,5.35f,1.95f},{5.1f,.76f,.08f});
      decal(m,{-5,4.64f,2.04f},{10,0,0},{0,1.42f,0},ShopSigns::mall,.35f);
      m.st=S(0x26282b,M_METAL,.5f);m.box({0,12.2f,1.9f},{9.2f,1.36f,.12f});for(float x:{-7.f,7.f}) m.box({x,12.2f,.9f},{.1f,.1f,1.f});
      decal(m,{-9,10.93f,2.04f},{18,0,0},{0,2.55f,0},ShopSigns::mall,.45f);
      if(!far) for(float x:{-4.9f,4.9f}) k.solid(SOL_BOX,on(e.at,F)+r*x+n*1.95f,{.12f,0,.12f},0,F-6,F+4.4f,F+4.4f,SF_METAL);
    }
    if(far) return;
    for(auto &s:sidesOf(b)) {std::vector<Hole> d;hull(s,p,top,d,4.3f);}
    MB m=k.mb();
    auto at=[&](float a,float c,float y=0) {return mid+u*a+v*c+vec3{0,y,0};};
    auto box=[&](float a,float c,float y,vec3 h,Finish f,bool hit=false) {block(at(a,c,y),h,yu,f,hit);};
    auto floor=[&](float a0,float a1,float c0,float c1,Finish f) {
      Poly q{{at(a0,c0).x,at(a0,c0).z},{at(a1,c0).x,at(a1,c0).z},{at(a1,c1).x,at(a1,c1).z},{at(a0,c1).x,at(a0,c1).z}};
      m.st=f;face(m,q,F,true);k.solidPoly(q,F-4,F,SF_CONCRETE);
    };
    const Finish stone=S(0xd2cec6,M_STONE,.22f),band=S(0x8f2a30,M_STONE,.25f),white=S(0xeeece6,M_PLAIN,.85f),steel=S(0xc3c7ca,M_METAL,.35f),red=S(0xc21f2c,M_METAL,.45f),ceil_=S(0xf2f1ec,M_PLAIN,.9f);
    auto lamp=[&](float a,float c,float y,vec3 h) {MB q=k.mb();q.X=mAt(at(a,c,y),yu);q.st=S(0xfff4e0,M_GLOW,.5f,.7f);q.box({0,0,0},h);k.bulbs.push_back(at(a,c,y-.4f));};
    // the entrances, down to the promenade outside
    for(int i=0;i<2;i++) {
      auto &e=p.entries[i];const vec3 n=on(e.n,0),o=on(e.at,0);const float run=std::max(1.f,e.drop*2.6f+.6f),yn=atan2f(n.z,n.x);
      block(o+n*.55f+vec3{0,F-.3f,0},{1.05f,.15f,e.w*.5f+.4f},yn,stone);
      if(e.drop>.05f) steps(o+n*(1.5f+run),n*-1.f,run,F-e.drop-.05f,F,e.w*.5f+.3f,S(0xaaa394,M_STONE,.85f));
      for(float s:{-1.f,1.f}) {const vec3 r{-n.z,0,n.x};block(o+r*(s*(e.w*.5f-.12f))-n*.15f+vec3{0,F,0},{.2f,2.15f,.12f},yn,steel,true);}
    }
    const float end=R-.2f,first=R-OsmWorld::MALL_FIRST;                                // shops begin eleven metres inside
    for(float s:{-1.f,1.f}) {
      const float a0=s<0?-end:HALL,a1=s<0?-HALL:end;
      floor(a0,a1,-AISLE,AISLE,stone);
      m.X=mAt(at((a0+a1)*.5f,0,.012f),yu);m.st=band;for(float c:{-AISLE+.5f,AISLE-.5f}) m.quad({-(a1-a0)*.5f,0,c+.12f},{(a1-a0)*.5f,0,c+.12f},{(a1-a0)*.5f,0,c-.12f},{-(a1-a0)*.5f,0,c-.12f});
      m.X=mTrans({0,0,0});
      box((a0+a1)*.5f,0,ARCH,{(a1-a0)*.5f,.1f,AISLE+.2f},ceil_,true);
      for(float a=HALL+5;a<end-3;a+=10) {
        lamp(s*a,0,ARCH-.05f,{1.8f,.04f,.35f});
        for(float c:{-3.6f,3.6f}) {MB q=k.mb();q.X=mAt(at(s*a,c,ARCH-.05f),yu);q.st=S(0xf6fbff,M_GLOW,.5f,.5f);q.box({0,0,0},{3.4f,.04f,.12f});}
        box(s*(a+5),0,ARCH-.55f,{.12f,.26f,AISLE},red);
      }
      for(float a=HALL+13,i=0;a<end-14;a+=20,i++) {                  // benches and trees down the middle
        box(s*a,0,0,{1.7f,.22f,.42f},S(0xa87a4a,M_WOOD,.6f),true);plant(at(s*(a-2.5f),0),2.8f,seed+int(a));plant(at(s*(a+2.5f),0),2.6f,seed+int(a)+7);
      }
      for(float c:{-1.f,1.f}) {                                      // plain walls by the entrance, the wall above the shop fronts, and the end of the hall
        const float w0=first,w1=end;
        box(s*(w0+w1)*.5f,c*(AISLE+.12f),0,{(w1-w0)*.5f,ARCH*.5f,.12f},white,true);
        box(s*(HALL+first)*.5f,c*(AISLE+.12f),SHOPH,{(first-HALL)*.5f,(ARCH-SHOPH)*.5f,.12f},white,true);
        box(s*(HALL+first)*.5f,c*(AISLE-.02f),SHOPH+.9f,{(first-HALL)*.5f,.05f,.03f},red);
      }
      box(s*(HALL+.12f),0,ARCH,{.12f,3.5f,AISLE},white,true);
    }
    floor(-HALL,HALL,-HALL,HALL,stone);
    box(0,0,16,{HALL+.3f,.1f,HALL+.3f},ceil_,true);
    for(int a=-2;a<=2;a++) for(int c=-2;c<=2;c++) {MB q=k.mb();q.X=mAt(at(a*11.f,c*11.f,15.93f),yu);q.st=S(0xf8fbff,M_GLOW,.5f,.75f);q.box({0,0,0},{3.6f,.03f,3.6f});if((a+c)%2==0) k.bulbs.push_back(at(a*11.f,c*11.f,8.f));}
    // walls of the hall: the arcades open into two of them, three shops into each of the others
    for(float s:{-1.f,1.f}) {
      for(float c:{-1.f,1.f}) box(s*(HALL+.12f),c*(HALL+AISLE)*.5f,0,{.12f,8,(HALL-AISLE)*.5f},white,true);
      box(0,s*(HALL+.12f),SHOPH,{HALL,(16-SHOPH)*.5f,.12f},white,true);
      for(int i=0;i<6;i++) {const float x=(i-2.5f)*8.6f;box(x,s*(HALL-.05f),7.2f,{1.3f,3.4f,.03f},i&1?red:S(0xf4f2ee,M_CLOTH,.8f));}
      for(float e:{-1.f,1.f}) box(e*(HALL-2),s*(HALL+.12f),0,{2.1f,SHOPH*.5f,.12f},white,true);
    }
    // the pitch
    m.X=mAt(at(0,0,.014f),yu);m.st=S(0x3f8a3a,M_GRASS,.95f);m.quad({-13,0,8},{13,0,8},{13,0,-8},{-13,0,-8});
    m.st=S(0xf4f6f2,M_PLAIN,.8f);
    auto line=[&](float x0,float x1,float z0,float z1) {m.quad({x0,.006f,z1},{x1,.006f,z1},{x1,.006f,z0},{x0,.006f,z0});};
    line(-12.5f,12.5f,-7.5f,-7.42f);line(-12.5f,12.5f,7.42f,7.5f);line(-12.5f,-12.42f,-7.5f,7.5f);line(12.42f,12.5f,-7.5f,7.5f);line(-.04f,.04f,-7.5f,7.5f);
    for(float s:{-1.f,1.f}) {line(s*9.5f-.04f,s*9.5f+.04f,-3.5f,3.5f);line(std::min(s*9.5f,s*12.5f),std::max(s*9.5f,s*12.5f),-3.54f,-3.46f);line(std::min(s*9.5f,s*12.5f),std::max(s*9.5f,s*12.5f),3.46f,3.54f);}
    for(int i=0;i<28;i++) {const float a=i*TAU/28,q=(i+1)*TAU/28;m.cyl({cosf(a)*2.4f,.012f,sinf(a)*2.4f},{cosf(q)*2.4f,.012f,sinf(q)*2.4f},.03f,.03f,4,false);}
    for(float s:{-1.f,1.f}) {
      m.st=S(0xf4f6f6,M_PLAIN,.4f);for(float z:{-1.5f,1.5f}) m.cyl({s*12.5f,0,z},{s*12.5f,2,z},.05f,.05f,8,true);m.cyl({s*12.5f,2,-1.5f},{s*12.5f,2,1.5f},.05f,.05f,8,true);
      m.st=S(0xd8dcdc,M_PLAIN,.8f);for(int i=0;i<=10;i++) {m.cyl({s*12.5f,2,-1.5f+i*.3f},{s*13.4f,0,-1.5f+i*.3f},.006f,.006f,3,false);if(i<8) m.cyl({s*(12.5f+.9f*i/8),2-2.f*i/8,-1.5f},{s*(12.5f+.9f*i/8),2-2.f*i/8,1.5f},.006f,.006f,3,false);}
      for(float z:{-1.5f,1.5f}) k.solid(SOL_CYL,at(s*12.5f,z),{.06f,0,.06f},0,F,F+2,F+2,SF_METAL,true);
    }
    m.X=mTrans({0,0,0});
    for(int i=0;i<8;i++) {                                           // places to eat around it
      const float a=(i%4-1.5f)*9,c=(i<4?-1.f:1.f)*12.2f;
      if(i%2) kiosk(at(a,c),v*(i<4?1.f:-1.f),i+2,true);
      else for(float e:{-1.6f,1.6f}) {
        m.st=S(0xb98a56,M_WOOD,.5f);m.cyl(at(a+e,c,.72f),at(a+e,c,.75f),.45f,.45f,18,true);m.st=S(0x2a2c30,M_METAL,.5f);m.cyl(at(a+e,c),at(a+e,c,.72f),.035f,.035f,7,false);
        k.solid(SOL_CYL,at(a+e,c),{.4f,0,.4f},0,F,F+.75f,F+.75f,SF_WOOD,true);
        for(float q:{-1.f,1.f}) box(a+e+q*.75f,c,0,{.2f,.23f,.2f},S(i%4?0xc8402c:0xeceae4,M_PLAIN,.5f));
      }
    }
    for(float s:{-1.f,1.f}) for(float c:{-1.f,1.f}) plant(at(s*24,c*24),3.4f,seed+int(s*3+c));
    // the shops
    int n=0;
    auto unit=[&](vec3 front,vec3 dir,int type,int name) {                             // front: middle of its open side; dir: out of the shop
      const float W=16,D=16;
      ShopPlace q;q.n=dir;q.s={-dir.z,0,dir.x};q.c=front-dir*(D*.5f);q.X=D*.5f-.15f;q.Z=W*.5f-.15f;q.H=SHOPH-.1f;q.doorX=D*.5f;q.doorZ=0;q.doorW=4;q.mall=true;
      q.type=type;q.name=name;
      const float y=atan2f(dir.z,dir.x);
      Poly f{{q.at(-D*.5f,-W*.5f).x,q.at(-D*.5f,-W*.5f).z},{q.at(D*.5f,-W*.5f).x,q.at(D*.5f,-W*.5f).z},{q.at(D*.5f,W*.5f).x,q.at(D*.5f,W*.5f).z},{q.at(-D*.5f,W*.5f).x,q.at(-D*.5f,W*.5f).z}};
      m.st=stone;face(m,f,F,true);k.solidPoly(f,F-4,F,SF_CONCRETE);
      block(q.at(0,0,SHOPH),{D*.5f,.1f,W*.5f},y,ceil_);k.solidPoly(f,F+SHOPH,F+SHOPH+.3f,SF_CONCRETE);
      block(q.at(-D*.5f,0),{.12f,SHOPH*.5f,W*.5f},y,white,true);for(float e:{-1.f,1.f}) block(q.at(0,e*W*.5f),{D*.5f,SHOPH*.5f,.12f},y,white,true);
      const ShopName &w=SHOP_NAME[q.type][q.name];
      const Finish trim=S(w.bg,M_METAL,.45f);
      block(q.at(D*.5f,0,3.2f),{.14f,(SHOPH-3.2f)*.5f,W*.5f},y,trim,true);
      for(float e:{-1.f,1.f}) {                                      // glass to either side of the opening
        const float z0=2.05f,z1=W*.5f-.1f,c=(z0+z1)*.5f*e,h=(z1-z0)*.5f;
        block(q.at(D*.5f,c),{.08f,.09f,h},y,trim);block(q.at(D*.5f,e*z0),{.07f,1.6f,.05f},y,steel);block(q.at(D*.5f,e*(z0+z1)*.5f),{.04f,1.6f,.03f},y,steel);
        k.solid(SOL_BOX,q.at(D*.5f,c),{.06f,0,h},y,F,F+3.2f,F+3.2f,SF_METAL);
        MB g2(&k.glass);g2.X=mAt(q.at(D*.5f,c),y);g2.st=S(0xa9bcbc,M_PANE,.05f);
        g2.quad({0,.18f,h},{0,.18f,-h},{0,3.2f,-h},{0,3.2f,h});g2.quad({0,.18f,-h},{0,.18f,h},{0,3.2f,h},{0,3.2f,-h});
      }
      const vec3 r{dir.z,0,-dir.x};MB z=k.facade(q.at(D*.5f+.15f,0),r,dir);
      decal(z,{-3.1f,3.27f,.012f},{6.2f,0,0},{0,1.008f,0},ShopSigns::front[q.type][q.name],.35f);
      fitShop(q,seed+n*17);n++;
    };
    const int per=int((first-HALL)/16);
    for(auto &q:OsmWorld::mallUnits(p)) unit(on(q.front,F),on(q.dir,0),q.type,q.name);
    for(float s:{-1.f,1.f}) {                                        // what is left between the last shop and the plain wall
      const float a0=HALL+per*16.f;if(first-a0>.05f) for(float c:{-1.f,1.f}) box(s*(a0+first)*.5f,c*(AISLE+.12f),0,{(first-a0)*.5f,SHOPH*.5f,.12f},white,true);
    }
  }
  // The red and white mesh of the stadium, with openings for the entrances.
  void arenaShell(const House &b) {
    const Plan &p=*b.plan;const float base=b.y,H=b.h;
    for(auto &s:sidesOf(b)) {
      MB m=k.facade({s.o.x,base,s.o.z},s.r,s.n);
      float g0=1e9f,g1=-1e9f;
      for(auto &e:p.entries) {const vec3 q=on(e.at,0)-s.o;const float u=dot(q,s.r);if(fabsf(dot(q,s.n))<.2f && u>0 && u<s.L && dot(on(e.n,0),s.n)>.9f) g0=u-e.w*.5f,g1=u+e.w*.5f;}
      std::vector<float> cut{0};const int n=std::max(1,int(roundf(s.L/2.6f)));
      for(int j=1;j<=n;j++) cut.push_back(s.L*j/n);
      if(g1>g0) {cut.push_back(g0);cut.push_back(g1);std::sort(cut.begin(),cut.end());}
      for(size_t j=0;j+1<cut.size();j++) for(int t=0;t<5;t++) {
        const float a=cut[j],c=cut[j+1];if(c-a<.02f) continue;
        const float v=rnd2(int(s.o.x*3)+int(j)*7,int(s.o.z*3)+t*13),f=(t+.5f)/5,y0=(t?3.5f:-1.f)+(H-3.5f)*t/5,y1=3.5f+(H-3.5f)*(t+1)/5;
        m.st=S(rgb(v<.16f+.5f*fabsf(f-.45f)?0xc21f2c:v<.7f?0xe9e7e2:0xb9bdc0)*(.94f+.1f*v),M_METAL,.45f,0,.3f);
        const bool gap=(a+c)*.5f>g0 && (a+c)*.5f<g1;const float lo=p.y-base,hi=lo+4.3f;
        if(!gap) flatWall(m,a,c,y0,y1);
        else {flatWall(m,a,c,y0,std::min(y1,lo));flatWall(m,a,c,std::max(y0,hi),y1);}
      }
    }
    MB m=k.mb();m.st=S(0xe6e6e0,M_PLAIN,.6f);for(auto &q:b.tri) {face(m,q,base+H,true);if(!far) k.solidPoly(q,base+H-.5f,base+H,SF_CONCRETE);}
  }
