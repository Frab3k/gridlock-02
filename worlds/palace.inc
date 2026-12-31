  // Palac Kultury i Nauki, 1955, on its real spot 590 m west of the edge of the map: nobody can walk there, it stands on the skyline.
  // 187.7 m to the roof and 237 m with the spire. Included inside Kit, drawn with osmBackdrop(). Heights after published figures, the outline after photographs.
  static constexpr vec2 PALACE{-1493.5f,1000.1f};
  void palaceOfCulture() {
    MB m=mb();const float y=30;                                       // x towards Marszalkowska, z along it
    m.X=mAt({PALACE.x,y,PALACE.y},-.314f);
    const vec3 stone=rgb(0xcdbf9f);
    const Finish wall=S(stone,M_FACADE,.9f,0,3/8.f),plain=S(stone*1.02f,M_STONE,.9f),pale=S(stone*1.1f,M_STONE,.85f),roof=S(0x7d7a70,M_ROOF,.9f),glass=S(0x4a5960,M_WINDOW,.2f),metal=S(0x8f8a78,M_METAL,.4f,0,.6f);
    m.st=S(0xa9a498,M_PAVER,.9f);m.bbox({-150,-8,-165},{190,.1f,165},4);
    auto body=[&](vec3 lo,vec3 hi) {                                  // a block with a cornice and a parapet
      m.st=wall;m.bbox(lo,hi,4);m.st=pale;m.bbox({lo.x-.9f,hi.y-1.6f,lo.z-.9f},{hi.x+.9f,hi.y+.3f,hi.z+.9f});
      m.st=plain;m.bbox({lo.x-.2f,hi.y+.3f,lo.z-.2f},{hi.x+.2f,hi.y+2.2f,hi.z+.2f},4);
    };
    auto crownOf=[&](float x,float z,float w,float h,float t) {       // the attic: small obelisks on the corners, merlons between them
      m.st=pale;for(float a:{-w,w}) for(float b:{-w,w}) {m.bbox({x+a-1,h,z+b-1},{x+a+1,h+t,z+b+1},4);m.cyl({x+a,h+t,z+b},{x+a,h+t*1.9f,z+b},.9f,.05f,4,false);}
      const int n=std::max(2,int(w/2.6f));for(int i=1;i<n;i++) for(float s:{-1.f,1.f}) {const float u=-w+2*w*i/n;m.bbox({x+u-.6f,h,z+s*w-.4f},{x+u+.6f,h+t*.62f,z+s*w+.4f},4);m.bbox({x+s*w-.4f,h,z+u-.6f},{x+s*w+.4f,h+t*.62f,z+u+.6f},4);}
    };
    auto columns=[&](float x,float z0,float z1,float h,int n) {       // a portico facing the square
      m.st=pale;for(int i=0;i<=n;i++) {const float z=z0+(z1-z0)*i/n;m.cyl({x,2,z},{x,h,z},1.05f,.95f,12,false);}
      m.bbox({x-1.6f,h,z0-1.6f},{x+1.6f,h+3,z1+1.6f});m.bbox({x-2.5f,0,z0-3},{x+3.5f,1,z1+3},4);m.bbox({x-2.5f,1,z0-3},{x+2,2,z1+3},4);
    };
    body({-48,0,-52},{42,26,52});columns(47,-22,22,20,10);m.st=plain;m.bbox({41,23,-24},{49,29,24});m.st=glass;m.bbox({42,3,-20},{42.4f,19,20},4|8);      // the entrance hall
    for(float s:{-1.f,1.f}) {                                         // the wings with the theatres and the museum, and the pavilions at their ends
      body({-30,0,s>0?52.f:-118.f},{30,20,s>0?118.f:-52.f});
      body({-36,0,s>0?100.f:-132.f},{52,25,s>0?132.f:-100.f});columns(56,s*116-11,s*116+11,19,6);
      crownOf(8,s*116,15,27,4);
    }
    m.st=wall;m.cyl({-82,0,0},{-82,24,0},36,36,40,false);m.st=pale;m.cyl({-82,22.5f,0},{-82,25,0},37,37,40,true);m.st=roof;m.cyl({-82,25,0},{-82,31,0},33,8,40,true);      // the round Congress Hall behind
    for(float a:{-1.f,1.f}) for(float b:{-1.f,1.f}) {                 // four lower towers at the corners of the high one
      const float x=a*22,z=b*25;body({x-9,26,z-9},{x+9,64,z+9});crownOf(x,z,8.4f,66,4.5f);m.st=wall;m.bbox({x-5.5f,66,z-5.5f},{x+5.5f,73,z+5.5f},4);m.st=roof;m.cyl({x,73,z},{x,80,z},6.5f,.4f,4,false);
    }
    body({-22,26,-22},{22,46,22});body({-18,46,-18},{18,112,18});      // the high tower; its piers run up to the terrace on the 30th floor
    m.st=plain;for(int i=0;i<=6;i++) for(float s:{-1.f,1.f}) {const float u=-18+6.f*i;m.bbox({u-.7f,46,s*18-.5f},{u+.7f,110,s*18+.5f},4);m.bbox({s*18-.5f,46,u-.7f},{s*18+.5f,110,u+.7f},4);}
    m.st=S(0x3c4144,M_WINDOW,.3f);for(int i=0;i<5;i++) for(float s:{-1.f,1.f}) {const float u=-12+6.f*i;m.bbox({u-1.5f,114.4f,s*17.4f-.9f},{u+1.5f,119,s*17.4f+.9f},4);m.bbox({s*17.4f-.9f,114.4f,u-1.5f},{s*17.4f+.9f,119,u+1.5f},4);}
    m.st=pale;m.bbox({-17.4f,114.2f,-17.4f},{17.4f,121,17.4f},4);crownOf(0,0,16.6f,121,6);
    body({-12.5f,121,-12.5f},{12.5f,139,12.5f});crownOf(0,0,11.8f,141,5);
    body({-8.6f,141,-8.6f},{8.6f,155,8.6f});
    m.st=plain;m.bbox({-7,157,-7},{7,170,7},4);                        // the clocks of 2001, six metres across
    for(int q=0;q<4;q++) {
      const float a=q*PI*.5f;const vec3 n{cosf(a),0,sinf(a)},r{-n.z,0,n.x},c=n*7.f+vec3{0,163.4f,0};
      m.st=S(0xf1ecd9,M_GLOW,.5f,.25f);m.cyl(c-n*.1f,c+n*.35f,3.1f,3.1f,28,true);m.st=S(0x2a2520,M_PLAIN,.6f);
      m.cyl(c+n*.42f,c+n*.42f+vec3{0,2.4f,0},.14f,.09f,4,false);m.cyl(c+n*.42f,c+n*.42f+r*1.6f+vec3{0,.5f,0},.17f,.12f,4,false);
      for(int i=0;i<12;i++) {const float t=i*TAU/12;const vec3 o=c+n*.4f+r*(cosf(t)*2.7f)+vec3{0,sinf(t)*2.7f,0};m.box(o,{.16f,.16f,.16f});}
    }
    crownOf(0,0,6.6f,170,4);
    m.st=wall;m.bbox({-4.6f,170,-4.6f},{4.6f,179,4.6f},4);m.st=pale;m.bbox({-5.2f,178.4f,-5.2f},{5.2f,179.6f,5.2f});
    m.st=plain;m.cyl({0,179.6f,0},{0,187.7f,0},3.6f,2.2f,8,true);
    m.st=metal;m.cyl({0,187.7f,0},{0,206,0},1.7f,1.0f,8,true);m.cyl({0,206,0},{0,237,0},.8f,.12f,6,true);for(float h:{194.f,201.f,208.f,215.f}) m.cyl({0,h,0},{0,h+.5f,0},1.9f,1.9f,8,true);
    m.st=S(0xff3020,M_GLOW,.5f,1);for(float h:{188.6f,237.f}) m.ball({0,h,0},{.7f,.7f,.7f},6,5);
    m.X=mat4();
  }
