  void streetObject(const Json &o) {
    float x=field(o,"x"),z=field(o,"z");
    auto &kind=label(o,"kind");
    if(kind=="tree") tree(x,z,7.f,0x64944b,17+int(fabsf(x*5+z*13)),false,160);
    if(kind=="lamp") lamp(x,z,0);
    if(kind=="bench") bench(x,z,PI/2);
  }

  void district() {
    MB m=mb();
    const float a=::city.west,b=::city.east,z=::city.bridge;
    auto slab=[&](float x,float y,float zz,float w,float h,float d,unsigned color,Mat mat,bool physical) {
      m.st=S(color,mat,.8f);
      m.box({x,y-h*.5f,zz},{w*.5f,h*.5f,d*.5f});
      if(physical) solid(SOL_BOX,{x,y,zz},{w*.5f,0,d*.5f},0,y-h,y,y,SF_CONCRETE);
    };
    // Extend the river and banks past the playable district. Only the near
    // streets participate in collision and navigation.
    Rng skyline(1977);
    for(float side:{-1.f,1.f}) {
      float bank=side<0?a:b;
      for(int row=-10;row<10;row++) {
        float q=200.f*row;
        slab(bank+side*950,-.15f,q+100,1900,10,200,0x657652,M_GRASS,false);
        for(int j=0;j<5;j++) {
          float zz=q+j*40.f+20;
          for(float offset:{62.f,119.f,195.f,286.f,410.f}) {
            if(fabsf(zz)<200 && offset<275) continue;
            float x=bank+side*(offset+skyline.r(-9,9));
            float h=skyline.r(10,36)+(offset>250 && side<0?skyline.r(0,82):0);
            float w=skyline.r(19,34);
            slab(x,h,zz,w,h+1,28,side<0?0x9c9790:0xc2ad93,M_BRICK,false);
            Lot far{};far.mat=M_FACADE;far.F=3.4f;far.G=4;far.wall=skyline.i(2)?0xb29884:0xbab5a8;
            far.style=skyline.i(4);far.seed=skyline.i(150);
            MB face=facade({x-side*(w*.5f+.03f),0,zz-side*14},{0,0,side},{-side,0,0});
            windows(face,far,28,0,28,0,h);
            slab(x,h+2,zz,8,2,7,0x707575,M_METAL,false);
          }
        }
      }
      for(float sign:{-1.f,1.f}) {
        for(int i=0;i<15;i++) {
          float zz=sign*(188.f+i*16.f);
          float x=bank+side*skyline.r(8,27);
          m.st=S(0x496c41,M_GRASS,.9f);
          m.cyl({x,0,zz},{x,skyline.r(6,13),zz},10,4,8,true);
        }
      }
    }
    for(auto span:{vec2{-200,a},vec2{b,350}})
      slab((span.x+span.y)/2,.01f,0,span.y-span.x,.1f,355,0xb4ae9e,M_PAVER,false);
    for(float x:{a-18,b+24})
      for(float q=-155;q<170;q+=22)
        if(fabsf(q-z)>20) slab(x,.06f,q,6,.06f,18,0x779651,M_GRASS,false);
    m.st=S(0x35646a,M_RIVER,.05f,0,.3f);
    for(float q=-2000;q<2000;q+=200)
      m.quad({a,WATER_Y,q+200},{b,WATER_Y,q+200},{b,WATER_Y,q},{a,WATER_Y,q});
    for(auto &r:rows(::city.streets)) {
      float x=field(r,"x"),q=field(r,"z"),w=field(r,"width"),d=field(r,"depth");
      slab(x,.025f,q,w,.04f,d,0x55585a,M_ASPHALT,false);
      for(float u=5;u<std::max(w,d)-2;u+=8) {
        if(w>d) slab(x-w/2+u,.035f,q,3,.01f,.13f,0xf5ebca,M_PLAIN,false);
        else slab(x,.035f,q-d/2+u,.13f,.01f,3,0xf5ebca,M_PLAIN,false);
      }
    }
    // Continuous deck, two pedestrian paths and a pair of cable fans.
    float mid=(a+b)/2;
    slab(mid,.055f,z,b-a+2,1.1f,18,0x494e53,M_ASPHALT,true);
    for(float side:{-1.f,1.f}) {
      float edge=z+side*8.74f;
      slab(mid,.16f,z+side*7.35f,b-a+2,.16f,3,0xcac1ae,M_PAVER,true);
      slab(mid,1.22f,edge,b-a+.5f,1.2f,.19f,0x506273,M_METAL,true);
      m.st=S(0xe4e3d8,M_METAL,.5f);
      float tower=a+.37f*(b-a);
      m.cyl({tower,-5,edge},{tower+3,39,z+side*2},1.15f,.6f,10,true);
      for(int j=1;j<=15;j++) {
        float x=lerp(a,b,j/16.f);
        if(fabsf(x-tower)>5)
          m.cyl({x,1.18f,edge},{tower+2.7f,30+.13f*fabsf(x-tower),z+side*2.6f},.074f,.074f,6,false);
      }
      for(float x:{a,b}) {
        slab(x,.19f,0,.35f,.2f,340,0xe7d5b0,M_STONE,true);
        for(int u=-165;u<170;u+=5) if(fabsf(u-z)>12) {
          slab(x,1.12f,u,.12f,1.12f,5,0x345557,M_METAL,true);
        }
      }
    }
    for(float x=a+3;x<b;x+=7) slab(x,.07f,z,3,.02f,.14f,0xfff1cc,M_PLAIN,false);
    int seed=11;
    for(auto &v:rows(::city.buildings)) {
      if(!v.get("enabled").get<bool>()) continue;
      float x=field(v,"x"),q=field(v,"z"),w=field(v,"width"),d=field(v,"depth"),side=field(v,"front");
      Lot l{};
      l.use=US_TENEMENT;l.G=4.3f;l.F=3.4f;l.floors=int(field(v,"floors"));l.H=l.G+l.F*l.floors;
      l.seed=seed; seed+=5;
      l.style=(seed/5)%5;l.wall=unsigned(field(v,"color",0,16777215));l.trim=0xeee1c8;l.mat=M_FACADE;
      float dx=w*.5f*side,dz=d*.5f*side;
      l.p={{x-dx,q+dz},{x+dx,q+dz},{x+dx,q-dz},{x-dx,q-dz}};
      l.face={FC_STREET,FC_PARTY,FC_PARTY,FC_PARTY};
      l.tier.push_back({l.p,l.face,0,l.H});
      raise(l,seed);
      if(label(v,"id")=="elektrownia") {
        for(float off:{-8.f,-4.f}) {
          vec3 foot{x+off,l.H+CURB,q+5};
          m.st=S(0x954e37,M_BRICK,.9f);
          m.cyl(foot,foot+vec3{0,14,0},1.26f,.82f,14,true);
          solid(SOL_CYL,foot,{1.25f,0,1.25f},0,foot.y,foot.y+14,foot.y+14,SF_BRICK);
          m.st=S(0xdac6a0,M_STONE,.8f);
          for(float h:{11.f,13.4f}) m.cyl(foot+vec3{0,h,0},foot+vec3{0,h+.5f,0},.96f,.96f,14,true);
        }
      }
    }
    for(auto &o:rows(::city.objects)) streetObject(o);
    for(float x:{-198.f,348.f}) slab(x,5,0,1,6,355,0x587152,M_BRICK,true);
    for(float q:{-176.f,176.f}) for(auto span:{vec2{-198,a},vec2{b,348}})
      slab((span.x+span.y)/2,4,q,span.y-span.x,5,1,0x587152,M_BRICK,true);
  }
