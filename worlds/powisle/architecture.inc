  // Coordinates in a facade frame. Street is at local z=0, depth goes inward.
  void riversideBuilding(const Json &v,int seed) {
    float x=field(v,"x"),z=field(v,"z"),w=field(v,"width"),d=field(v,"depth"),s=field(v,"front");
    bool plant=label(v,"id")=="elektrownia",science=label(v,"id")=="kopernik";
    int floors=int(field(v,"floors"));
    float base=terrainY(x,z),rise=science?5.5f:plant?3.7f:3.25f,H=rise*floors;
    vec3 out{0,0,s},right{s,0,0},origin{x,base,z+s*d/2};
    MB m=facade(origin,right,out);
    auto point=[&](float a,float h,float depth){return origin+right*a+vec3{0,h,0}-out*depth;};
    auto box=[&](float a,float h,float q,float width,float height,float depth,unsigned c,Mat mat,bool hit=false) {
      m.st=S(c,mat,.78f);
      m.box({a,h+height/2,-q},{width/2,height/2,depth/2});
      if(hit) solid(SOL_BOX,point(a,h,q),{width/2,0,depth/2},0,base+h,base+h+height,base+h+height,SF_CONCRETE);
    };
    float axis=-.42f*s;
    unsigned brick=unsigned(field(v,"color",0,16777215));
    unsigned frame=plant?0x362f2b:0xeee7d9;
    Mat skin=plant?M_BRICK:M_PLAIN;
    // Leave a real opening through every floor and the roof.
    for(float side:{-1.f,1.f}) {
      float edge=side*w/2,inside=axis+side*1.95f;
      box((edge+inside)/2,0,d/2,fabsf(edge-inside),H,d,brick,skin,true);
      box(axis+side*1.89f,0,4.52f,.12f,H+2.55f,9.04f,0xd4cbb6,M_PLAIN,true);
      box(axis+side*1.18f,0,.06f,1.32f,2.4f,.12f,brick,skin,true);
      box(axis+side*.65f,0,-.08f,.1f,2.45f,.13f,frame,M_STONE);
      box(axis+side*1.37f,H,2.62f,1.02f,2.55f,.15f,0x939390,M_PLAIN,true);
    }
    box(axis,0,(9+d)/2,3.9f,H,d-9,brick,skin,true);
    box(axis,2.45f,1.34f,3.72f,H-2.45f,2.68f,brick,skin,true);
    box(axis,H,9,3.82f,2.55f,.15f,0x8c9190,M_PLAIN,true);
    box(axis,H+2.55f,5.8f,4.02f,.16f,6.65f,0x48494a,M_METAL,true);
    box(axis,2.38f,-.45f,2.55f,.1f,1.15f,0x384343,M_METAL);
    box(axis,2.27f,-.23f,.84f,.07f,.15f,0xffdb94,M_PLAIN);
    // Stairs and landings share the same run and rise as the player path.
    escapes.push_back({point(axis,0,3.65f),right,out,3.7f,rise,floors,false,true,false});
    for(int f=0;f<floors;f++) {
      float h=f*rise;
      box(axis,h+rise/2-.12f,8.32f,3.67f,.12f,1.36f,0x99938c,M_STONE,true);
      box(axis,h+rise-.12f,3.46f,3.67f,.12f,1.48f,0xbfb8ab,M_STONE,true);
      for(int lane:{-1,1}) {
        float a=axis+lane*.82f;
        float start=lane<0?4.5f:7.3f, y=h+(lane<0?0:rise/2);
        for(int i=0;i<10;i++) {
          float q=start-lane*(i+.5f)*.28f,top=y+rise*(i+1)/20;
          box(a,top-.21f,q,1.58f,.21f,.282f,0xaaa79f,M_STONE);
          box(a,top,q+lane*.12f,1.56f,.012f,.04f,0x514b45,M_METAL);
        }
        m.st=S(0x474848,M_METAL,.42f);
        float rail=axis+.07f*lane;
        m.cyl({rail,y+.88f,-start},{rail,y+rise/2+.88f,-start+lane*2.8f},.036f,.036f,5,false);
        for(int i=0;i<=5;i++) {
          vec3 foot{rail,y+rise*i/10,-start+lane*.56f*i};
          m.cyl(foot,foot+vec3{0,.88f,0},.016f,.016f,4,false);
        }
      }
      box(axis,h+1.55f,8.94f,1.35f,1.2f,.035f,0xe6ddba,M_PLAIN);
      box(axis,h+1.5f,8.91f,.055f,1.34f,.045f,0x383e45,M_METAL);

    }
    // Rendered facade bays on all four sides. The boiler hall has steel
    // mullions, tall glazing and brick piers in place of residential balconies.
    for(int wall=0;wall<4;wall++) {
      vec3 n=wall==0?out:wall==1?-out:wall==2?right:-right;
      vec3 r{n.z,0,-n.x};
      float length=wall<2?w:d;
      MB face=facade({x+n.x*w/2,base,z+n.z*d/2},r,n);
      auto panel=[&](float a,float y,float off,float width,float height,float deep,unsigned color,Mat mat) {
        face.st=S(color,mat,.55f);
        face.box({a,y,off},{width*.5f,height*.5f,deep*.5f});
      };
      auto part=[&](float a,float y,float off,float width,float height,float deep,unsigned color,Mat mat) {  // the same, but solid
        panel(a,y,off,width,height,deep,color,mat);
        hold(face,a-width*.5f,a+width*.5f,y-height*.5f,y+height*.5f,off+deep*.5f,off-deep*.5f);
      };
      int bays=std::max(2,int(length/(plant?3.75f:science?4.8f:3.2f)));
      float pitch=length/bays;
      part(0,H-.1f,.07f,length+.24f,.28f,.3f,science?0x5d4939:0xe1d6bc,M_STONE);
      if(plant || science) {
        for(int i=0;i<=bays;i++) {
          float a=-length/2+i*pitch;
          if(!wall && fabsf(a-axis)<1.15f) continue;
          panel(a,H/2,.095f,.32f,H,.28f,plant?0x883f2b:0x56372e,skin);
          part(a,H-.5f,.2f,.51f,.28f,.34f,0xbda381,M_STONE);
        }
      }
      for(int i=0;i<bays;i++) {
        float a=-length/2+(i+.5f)*pitch;
        if(!wall && fabsf(a-axis)<pitch*.5f+1) continue;
        if(plant || science) {
          float low=plant?1.35f:.38f, high=H-(plant?1.65f:2.2f);
          panel(a,(low+high)/2,.048f,pitch-.38f,high-low,.065f,0x27404c,M_WINDOW);
          for(int k=-1;k<=1;k++) panel(a+k*pitch*.225f,(low+high)/2,.108f,.055f,high-low,.055f,0x22292c,M_METAL);
          for(float h=low;h<=high;h+=1.24f) part(a,h,.07f,pitch-.32f,.068f,.135f,0x212b31,M_METAL);
          if(science) panel(a,H-1.08f,.16f,pitch-.055f,1.95f,.38f,i%2?0xa05d40:0x794435,M_METAL);
          continue;
        }
        for(int f=0;f<floors;f++) {
          float h=(f+.54f)*rise;
          part(a,h,.048f,1.66f,1.98f,.1f,frame,M_STONE);
          panel(a,h,.11f,1.47f,1.78f,.05f,0x415766,M_WINDOW);
          panel(a,h,.15f,.065f,1.85f,.04f,frame,M_METAL);
          panel(a,h+.34f,.15f,1.5f,.07f,.04f,frame,M_METAL);
          part(a,h-.97f,.15f,1.89f,.1f,.27f,0xd9d3c4,M_STONE);
          if(f && i%3==seed%3 && wall<2) {
            part(a,h-1.6f,.60f,2.47f,.15f,1.20f,0xcac4b3,M_STONE);
            part(a,h-1.04f,1,2.30f,.98f,.075f,f%2?0xb4b5a9:0x99a6a4,M_METAL);
            for(float dx:{-1.12f,1.12f}) part(a+dx,h-1.03f,.52f,.06f,1,.92f,0x555d5d,M_METAL);
          }
        }
      }
    }
    for(float q:{.13f,d-.13f}) box(0,H,q,w,.68f,.24f,0x847e76,M_STONE,true);
    for(float a:{-w/2+.12f,w/2-.12f}) box(a,H,d/2,.24f,.68f,d,0x847e76,M_STONE,true);
    if(plant || science) {
      // The former coal lift and the glazed central entrance.
      float high=H+(plant?1.9f:0.f);
      box(axis,2.52f,-.21f,3.54f,high-2.52f,.42f,0x354854,M_WINDOW);
      for(int i=-2;i<=2;i++) box(axis+i*.87f,2.5f,-.47f,.085f,high-2.45f,.13f,0x22292c,M_METAL);
      for(float y=3;y<high;y+=1.36f) box(axis,y,-.47f,3.58f,.08f,.13f,0x202527,M_METAL);
      box(axis,3.24f,-.58f,5.45f,2.29f,.22f,0x22292c,M_METAL);
      decal(m,{axis-2.68f,3.27f,.71f},{5.36f,0,0},{0,2.22f,0},tGhost[plant?0:1],.12f);
      if(plant) {
        box(axis,high,-.12f,4.4f,1.3f,1.4f,0x284958,M_METAL);
        for(float dx:{-8.f,8.f}) {
          box(dx,H-1,-.12f,7.8f,.14f,.32f,0x785041,M_METAL);
          for(int k=0;k<12;k++) box(dx-3.63f+k*.66f,H-.85f,-.12f,.25f,.53f,.25f,0x87432c,M_BRICK);
        }
      }
    }
    // Short maintenance ladder on the roof only.
    if(w>=14 && d>=14) {
      float a=3.9f;
      box(a,H,11.8f,3,2.55f,3,0x8e8d85,M_PLAIN,true);
      box(a,H+2.55f,11.8f,3.14f,.1f,3.14f,0x44484c,M_METAL,true);
      escapes.push_back({point(a,H,9.8f),right,out,1,2.65f,0,false,false,true});
      for(float dx:{-.26f,.26f}) box(a+dx,H,10.18f,.05f,3.3f,.05f,0x545659,M_METAL);
      for(float h=.28f;h<2.66f;h+=.3f) box(a,H+h,10.18f,.54f,.04f,.04f,0xa4a4a4,M_METAL);
    }
    if(plant) {
      for(float a:{-8.f,-4.7f}) {
        vec3 p=point(a,H,15);
        m.st=S(0x954e37,M_BRICK,.9f);
        m.cyl({a,H,-15},{a,30,-15},1.26f,.85f,18,true);
        solid(SOL_CYL,p,{1.25f,0,1.25f},0,p.y,base+30,base+30,SF_BRICK);
        for(float h=H+1;h<30;h+=2.5f) box(a,h,15,2.13f,.08f,2.13f,0x3e4547,M_METAL);
      }
      box(8,H,14,5,4,7,0x294c61,M_METAL,true);
      for(float a:{-8.f,-4.f,0.f,4.f}) box(a,H,12,2.8f,1,1.65f,0x58656a,M_WINDOW,true);
    }
    if(science) {
      box(0,H,d/2,w-.6f,.045f,d-.6f,0x678442,M_GRASS);
      for(float q:{18.f,34.f,51.f}) {
        m.st=S(0x6593a3,M_WINDOW,.3f);
        m.cyl({-3,H,-q},{-3,H+1.6f,-q},3.5f,1.6f,8,true);
      }
      m.st=S(0x964328,M_METAL,.55f);
      m.cyl({11,2,-14},{13,13,-14},8,9,9,true);
      solid(SOL_CYL,point(12,0,14),{8,0,8},0,base,base+13,base+13,SF_BRICK);
    }
  }
