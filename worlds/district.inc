#include "powisle/architecture.inc"
  void streetObject(const Json &o) {
    float x=field(o,"x"),z=field(o,"z");
    auto &kind=label(o,"kind");
    if(kind=="tree") {
      int seed=17+int(fabsf(x*5+z*13));
      tree(x,z,7.5f+seed%5,seed%2?0x52733a:0x5e803f,seed,false,380);
    }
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
            if(fabsf(zz)<200 && offset<330) continue;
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
    auto sheet=[&](float x0,float x1,float q0,float q1,float lift,unsigned c,Mat mat){
      m.st=S(c,mat,.84f);
      // Subdivide where the incline meets each plateau. Bridge approaches
      // meet the bank at height zero even where a road ends exactly at it.
      auto h=[&](float x){return lift+::city.relief*sat((::city.toe-x)/(::city.toe-::city.crest));};
      float prev=x0;
      for(float x:{::city.crest,::city.toe,x1}) {
        if(x<=prev || x>x1) continue;
        m.quad({prev,h(prev),q1},{x,h(x),q1},{x,h(x),q0},{prev,h(prev),q0});
        prev=x;
      }
    };
    float top=::city.crest,bottom=::city.toe;
    sheet(-270,top,-178,178,.01f,0xb4ae9e,M_PAVER);
    sheet(top,bottom,-178,178,.01f,0x718849,M_GRASS);
    sheet(bottom,a,-178,178,.01f,0xb4ae9e,M_PAVER);
    sheet(b,350,-178,178,.01f,0x839653,M_GRASS);
    for(float x:{a-18,b+24})
      for(float q=-155;q<170;q+=22)
        if(fabsf(q-z)>20 && (x>a || q>0)) slab(x,.06f,q,6,.06f,18,0x779651,M_GRASS,false);
    m.st=S(0x35646a,M_RIVER,.05f,0,.3f);
    for(float q=-2000;q<2000;q+=200)
      m.quad({a,WATER_Y,q+200},{b,WATER_Y,q+200},{b,WATER_Y,q},{a,WATER_Y,q});
    for(auto &r:rows(::city.streets)) {
      float x=field(r,"x"),q=field(r,"z"),w=field(r,"width"),d=field(r,"depth");
      sheet(x-w/2,x+w/2,q-d/2,q+d/2,w>d?.034f:.025f,0x55585a,M_ASPHALT);
      for(float u=5;u<std::max(w,d)-2;u+=8) {
        float X=w>d?x-w/2+u:x,Z=w>d?q:q-d/2+u,W=w>d?1.5f:.065f,D=w>d?.065f:1.5f;
        sheet(X-W,X+W,Z-D,Z+D,.05f,0xfff4da,M_PLAIN);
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
      float tower=a+.72f*(b-a);
      m.cyl({tower,-5,edge},{tower+3,48,z+side*2},1.15f,.6f,10,true);
      for(int j=1;j<=12;j++) for(int dir:{-1,1}) {
        float x=lerp(tower,dir<0?a:b,j/13.f);
        m.cyl({x,1.18f,edge},{tower+2.7f,30+1.4f*j,z+side*2.6f},.074f,.074f,6,false);
      }
      for(float offset:{2.2f,4.7f})
        for(float x=a+3;x<b;x+=7) slab(x,.07f,z+side*offset,3,.02f,.1f,0xfff6df,M_PLAIN,false);
      for(float x:{a,b}) {
        slab(x,.19f,0,.35f,.2f,340,0xe7d5b0,M_STONE,true);
        for(int u=-165;u<170;u+=5) if(fabsf(u-z)>12 && fabsf(u-157)>10) {
          slab(x,1.12f,u,.12f,1.12f,5,0x345557,M_METAL,true);
        }
      }
    }
    for(float x=a+3;x<b;x+=7) slab(x,.07f,z,3,.02f,.14f,0xfff1cc,M_PLAIN,false);
    int seed=11;
    for(auto &v:rows(::city.buildings)) {
      if(!v.get("enabled").get<bool>()) continue;
      riversideBuilding(v,seed++);
    }
    // Rail crossing and the southern road bridge.
    for(float q:{89.f,157.f}) {
      bool rail=q<100;
      float width=rail?7:13;
      slab(mid,.085f,q,b-a+1,1.35f,width,0x585a5c,M_ASPHALT,true);
      for(float sign:{-1.f,1.f}) {
        slab(mid,1.1f,q+sign*(width/2-.15f),b-a+1,1,.25f,0x777e70,M_METAL,true);
        if(rail) for(float offset:{1.f,2.4f}) slab(mid,.16f,q+sign*offset,b-a,.08f,.1f,0xadada5,M_METAL,false);
      }
      for(int i=1;i<6;i++) slab(lerp(a,b,i/6.f),-.7f,q,2,7,width,0x887f73,M_STONE,true);
      if(rail) for(float x=a;x<b;x+=15) {
        for(float sign:{-1.f,1.f}) slab(x,5,q+sign*3.2f,.15f,5,.15f,0x36434a,M_METAL,false);
        slab(x,5,q,.17f,.18f,7,0x36434a,M_METAL,false);
      }
    }
    // Oval bowl with red and white woven outer skin and a suspended roof.
    vec2 arena=::city.stadium;
    auto ring=[&](int i,float radius,float y) {
      float angle=i*TAU/80;
      return vec3{arena.x+45*radius*cosf(angle),y,arena.y+54*radius*sinf(angle)};
    };
    for(int i=0;i<80;i++) {
      auto skin=[&](float r0,float y0,float r1,float y1,unsigned c) {
        m.st=S(c,M_METAL,.65f);
        vec3 A=ring(i,r0,y0),B=ring(i+1,r0,y0),C=ring(i+1,r1,y1),D=ring(i,r1,y1);
        m.quad(A,D,C,B);m.quad(B,C,D,A);
      };
      skin(.78f,0,.87f,7,0x555c60);
      for(int j=0;j<6;j++) skin(.87f+j*.022f,7+j*3,.87f+(j+1)*.022f,10+j*3,
        (i*13+j*7+i*j*3)%17<8 ? 0xb32033:0xe6e1d9);
      skin(1,25,.89f,29,0xe6e1dd);
      skin(.89f,29,.48f,25,0xf5f2ed);
      vec3 foot=ring(i,.81f,0),tip=ring(i,1.035f,33);
      m.st=S(0xe4e5e2,M_METAL,.5f);
      m.cyl(foot,tip,.22f,.13f,6,true);
      m.cyl(tip,ring(i,.48f,25),.055f,.055f,4,false);
      vec3 q=ring(i,.88f,0),r=ring(i+1,.88f,0);
      solid(SOL_BOX,(q+r)*.5f,{len(q-r)*.51f,0,1.2f},atan2f(r.z-q.z,r.x-q.x),0,25,25,SF_CONCRETE);
    }
    for(auto &o:rows(::city.objects)) streetObject(o);
    for(float x:{-268.f,348.f}) slab(x,terrainY(x,0)+5,0,1,6,355,0x587152,M_BRICK,true);
    for(float q:{-176.f,176.f}) {
      for(float x=-268;x<a;x+=2) slab(x,terrainY(x,q)+4,q,2.05f,5,1,0x587152,M_BRICK,true);
      slab((b+348)/2,4,q,348-b,5,1,0x587152,M_BRICK,true);
    }
  }
