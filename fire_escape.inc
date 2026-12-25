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
    float best = 1.65f;
    int here = -1;
    for (auto &t : W.tile) {
      if (t->state != Tile::LIVE || t->dist(hero.p) > 8) continue;
      for (const auto &e : t->escapes) {
        vec3 rel = hero.p - e.first;
        if (fabsf(dot(rel,e.out)) > 3 || fabsf(dot(rel,e.along)) > e.width+2) continue;
        vec3 base = e.landing(0), top = e.landing(e.floors+1);
        float groundY = W.ground(base.x,base.z,e.first.y-1.6f).y;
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
    if (in.hit[K_OLLIE]) {
      hv=escape.out*3.5f;
      vy=3.6f;
      hero.v=hv+vec3{0,vy,0};
      fall();
      return;
    }
    int dir=int(in.down[K_UP])-int(in.down[K_DOWN]);
    if (atDeck && (in.hit[K_ACT] || (pauseAtDeck>0 && !dir))) {
      toFoot(stopAt(deck),hero.yaw);
      return;
    }
    gDash.hint(atDeck ? "[W/S] Climb   [E] Step off   [SPACE] Jump" : "[W/S] Climb   [SPACE] Jump off",.2f);
    hero.v={};
    if (pauseAtDeck>0) { pauseAtDeck=std::max(0.f,pauseAtDeck-dt); return; }
    if (!dir || (level==0 && dir<0) || (level==top && dir>0)) return;
    int lo=dir>0 ? int(floorf(level)) : int(ceilf(level))-1;
    vec3 a=stopAt(lo), b=stopAt(lo+1);
    if (lo==escape.floors && b.y<a.y+.5f) {
      gDash.hint("No safe roof landing. [E] Step off",.25f);
      return;
    }
    float speed=(lo==0 || lo==escape.floors) ? 2.15f : 2.9f;
    level=clampf(level+dir*dt*speed/std::max(1.f,len(b-a)),float(lo),float(lo+1));
    float u=level-lo;
    vec3 p=lerp(a,b,u);
    vertical=lo==0 || lo==escape.floors;
    if (!lo) {
      p=lerp(a,b,smooth(.80f,1,u));
      p.y=lerp(a.y,b.y+1.f,u)-smooth(.90f,1,u);
    } else if (lo==escape.floors) {
      vec3 ladder=escape.first+escape.along*(escape.width*.5f-.08f);
      p=lerp(lerp(a,ladder,smooth(0,.27f,u)),b,smooth(.70f,1,u));
      p.y=lerp(a.y,b.y+1.05f,smooth(.22f,.82f,u))-1.05f*smooth(.90f,1,u);
      vertical=u>.22f;
    }
    hero.yaw=Life::toYaw(vertical ? -escape.out : norm(flat(b-a)));
    hero.v=(p-hero.p)/dt;
    hero.p=p;
    phase+=len(hero.v)*dt*6;
    ground=false;
    if (level==lo || level==lo+1) {
      hero.p=stopAt(int(level));
      hero.v={};
      ground=true;
      vertical=false;
      if (level==top) { ++roofArrivals; lastRoof=hero.p; }
      if (level==0 || level==top) toFoot(hero.p,hero.yaw);
      else pauseAtDeck=.42f;
    }
  }
