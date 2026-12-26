  // A copy survives tile rebuilds. Only detached players query nearby live tiles.
  FireEscape escape{};
  unsigned roofArrivals=0;
  vec3 lastRoof{};
  float level = 0, roofY = 0, streetY = 0, pauseAtDeck = 0, scanIn = 0;
  bool vertical = false;
  vec3 stopAt(int i) const {
    vec3 p = escape.landing(i);
    if (!i) p.y = streetY;
    if (i > escape.floors) p.y = roofY;
    return p;
  }
  bool grabEscape(bool grab) {
    if (hero.mode != PM_FOOT || act != A_MOVE || !ground || hero.dead || hero.busted) return false;
    float best = 1.55f;
    int here = -1;
    for (auto &t : W.tile) {
      if (t->state != Tile::LIVE || t->dist(hero.p) > 8) continue;
      for (const auto &e : t->escapes) {
        vec3 rel = hero.p - e.first;
        if (fabsf(dot(rel,e.out)) > (e.interior?6.5f:3.5f) || fabsf(dot(rel,e.along)) > e.width+2) continue;
        vec3 base = e.landing(0), top = e.landing(e.floors+1);
        float groundY = (e.interior || e.roofOnly) ? base.y : W.ground(base.x,base.z,e.first.y-1.6f).y;
        float roof = W.ground(top.x,top.z,top.y+2.f).y;
        for (int i=0; i<=e.floors+1; ++i) {
          vec3 q = e.landing(i);
          if (!i) q.y = groundY;
          if (i>e.floors) q.y = roof;
          if (fabsf(q.y-hero.p.y) > .85f) continue;
          float d = len(flat(q-hero.p));
          if (d>=best || (!i && dot(rel,e.out)<-.35f)) continue;
          best=d;
          here=i;
          escape=e;
          streetY=groundY;
          roofY=roof;
        }
      }
    }
    if (here<0) return false;
    if (!grab) {
      if(escape.interior) {gDash.hint(here>escape.floors?"[E] Stairwell down":"[E] Stairwell to roof",.22f);return true;}
      gDash.hint(here>escape.floors ? "[E] Fire escape down" : "[E] Grab fire escape",.22f);
      return true;
    }
    level=float(here);
    pauseAtDeck=0;
    vertical=false;
    aiming=false;
    aimW=0;
    nearVeh=plat=-1;
    hero.p=stopAt(here);
    hero.v=hv={};
    vy=0;
    hero.yaw=Life::toYaw(-escape.out);
    go(A_LADDER,0,.12f);
    return true;
  }
  void climbEscape(const Input &in,float dt) {
    const int top=escape.floors+1, deck=int(roundf(level));
    const bool atDeck=level==deck;
    if (!escape.interior && in.hit[K_OLLIE]) {
      hv=escape.out*3.5f;
      vy=3.6f;
      hero.v=hv+vec3{0,vy,0};
      fall();
      return;
    }
    int dir=int(in.down[K_UP])-int(in.down[K_DOWN]);
    if (atDeck && in.hit[K_ACT]) {
      toFoot(stopAt(deck),hero.yaw);
      return;
    }
    gDash.hint(escape.interior ? "[W/S] Stairs     [E] Leave at landing" : atDeck ? "[W/S] Climb   [E] Step off   [SPACE] Jump" : "[W/S] Climb   [SPACE] Jump off",.2f);
    hero.v={};
    if (pauseAtDeck>0) { pauseAtDeck=std::max(0.f,pauseAtDeck-dt); return; }
    if (!dir || (level==0 && dir<0) || (level==top && dir>0)) return;
    int lo=dir>0 ? int(floorf(level)) : int(ceilf(level))-1;
    vec3 a=stopAt(lo), b=stopAt(lo+1);
    if (lo==escape.floors && b.y<a.y+.5f) {
      gDash.hint("No safe roof landing. [E] Step off",.25f);
      return;
    }
    // Parameterize by distance so reversing direction retraces the same route.
    vec3 path[12]={a};
    int count=1;
    if(escape.roofOnly) {
      path[count++]={a.x,b.y+.08f,a.z};
    } else if(escape.interior) {
      if(lo) {
        vec3 side=escape.along*.82f,back=-escape.out;
        vec3 half=a+back*4.3f+vec3{0,escape.rise*.5f,0};
        vec3 end=a+vec3{0,escape.rise,0};
        path[count++]=a-side;
        path[count++]=a-side+back*.85f;
        path[count++]=half-side-back*.65f;
        path[count++]=half-side;
        path[count++]=half+side;
        path[count++]=half+side-back*.65f;
        path[count++]=end+side+back*.85f;
        path[count++]=end+side;
        if(lo==escape.floors) path[count++]=end;
      }
    } else if (escape.compact && lo<escape.floors) {
      vec3 rung=escape.landing(0);
      if (lo) path[count++]={rung.x,a.y,rung.z};
      path[count++]={rung.x,b.y,rung.z};
    } else if (!lo) {
      path[count++]={a.x,b.y+.08f,a.z};
    } else if (lo==escape.floors) {
      vec3 ladder=a;
      if (escape.compact) {
        ladder=a-escape.along*.92f;
        path[count++]=ladder;
      }
      float clearance=std::max(b.y+1.35f,a.y+escape.rise+.15f);
      path[count++]={ladder.x,clearance,ladder.z};
      path[count++]={b.x,clearance,b.z};
    } else {
      vec3 left=escape.first+vec3{0,(lo-1)*escape.rise,0};
      vec3 start=left+escape.out*.88f,end=left+escape.along*(escape.width-1)+escape.out*.88f+vec3{0,escape.rise,0};
      if (lo>1) path[count++]=left;
      path[count++]=start;
      path[count++]=start+escape.along*.42f;
      path[count++]=end-escape.along*(.42f+FireEscape::lip);
      path[count++]=end;
    }
    path[count++]=b;
    float total=0;
    for (int i=1;i<count;i++) total+=len(path[i]-path[i-1]);
    float speed=(lo==0 || lo==escape.floors) ? 2.45f : 3.25f;
    level=clampf(level+dir*dt*speed/total,float(lo),float(lo+1));
    float remaining=(level-lo)*total;
    int leg=1;
    while (leg<count-1 && remaining>len(path[leg]-path[leg-1])) {
      remaining-=len(path[leg]-path[leg-1]);
      ++leg;
    }
    vec3 travel=path[leg]-path[leg-1];
    vec3 p=path[leg-1]+travel*sat(remaining/std::max(.001f,len(travel)));
    vertical=len(flat(travel))<.01f;
    vec3 face=vertical ? -escape.out : norm(flat(travel))*float(dir);
    hero.yaw=lerpAng(hero.yaw,Life::toYaw(face),1-expf(-14*dt));
    hero.v=(p-hero.p)/dt;
    hero.p=p;
    phase+=len(hero.v)*dt*6;
    ground=false;
    if (level==lo || level==lo+1) {
      hero.p=stopAt(int(level));
      hero.v={};
      ground=true;
      vertical=false;
      if (level==top && !escape.roofOnly) { ++roofArrivals; lastRoof=hero.p; }
      if (level==0 || level==top) toFoot(hero.p,hero.yaw);
      else pauseAtDeck=.14f;
    }
  }
