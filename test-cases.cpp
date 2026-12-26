// Windows integration test. Uses a hidden GL context and never opens a player save.
#define GAME_TEST
#define SDL_MAIN_HANDLED
#include "Urban_Explorer.cpp"
#include <cassert>
#include "city_editor.hpp"

int main() {
  SDL_SetMainReady();
  if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
  auto w = SDL_CreateWindow("Case test",640,360,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
  auto ctx = w ? SDL_GL_CreateContext(w) : nullptr;
  glewExperimental = GL_TRUE;
  if (!ctx || glewInit()!=GLEW_OK) return 2;
  glGetError();
  if (auto name=std::getenv("URBAN_TEST_CITY")) {
    city.load("worlds",name);
    applyCityCases();
  }
  game.init();
  if(city.custom && !city.osm) {
    front.t=2;
    game.frame(.016f,0,640,360,1);
    assert(glGetError()==GL_NO_ERROR);
    if(auto preview=std::getenv("URBAN_PREVIEW")) {
      auto photograph=[&](const std::string &name) {
      std::vector<unsigned char> shot(640*360*4),flipped(shot.size());
      glReadPixels(0,0,640,360,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());
      for(int y=0;y<360;y++) memcpy(&flipped[640*4*y],&shot[640*4*(359-y)],640*4);
      auto surface=SDL_CreateSurfaceFrom(640,360,SDL_PIXELFORMAT_RGBA32,flipped.data(),640*4);
      assert(surface && SDL_SaveBMP(surface,name.c_str()));
      SDL_DestroySurface(surface);
      };
      photograph(preview);
      auto view=[&](const char *name,vec3 eye,vec3 at) {
        View v;v.eye=eye;v.at=at;v.keep=at;
        editingCity=true;game.draw(v,DT,0,640,360,1);editingCity=false;
        photograph(std::string(preview)+name+".bmp");
      };
      view("plant",{-20,4,8},{-33,11,-26});
      view("river",{-55,79,-78},{177,0,32});
      view("stairs",{-33.42f,1.63f,-18.95f},{-34,2.25f,-23});
      view("hill",{-91,4,0},{-180,20,0});
    }
    for(int dir:{1,-1}) {
      player.toFoot({dir>0 ? city.west-5 : city.east+5,0,city.bridge},0);
      hero.look={float(dir),0,0};
      Input walk{};
      walk.down[K_UP]=true;
      for(int i=0;i<8000 && (dir>0?hero.p.x<city.east+4:hero.p.x>city.west-4);i++) {
        player.step(walk,DT);
        assert(hero.p.y>-.2f && hero.mode==PM_FOOT);
      }
      fprintf(stderr,"Bridge crossing ends at %.1f, %.1f\n",hero.p.x,hero.p.z);
      assert(dir>0?hero.p.x>=city.east+4:hero.p.x<=city.west-4);
    }
    player.toFoot(city.start,0);
    auto base=std::filesystem::temp_directory_path()/("urban-edit-"+std::to_string(GetCurrentProcessId()));
    assert(std::filesystem::create_directory(base));
    auto temp=base/"powisle";
    std::filesystem::copy(city.dir,temp);
    city.dir=temp;
    editor.key(SDL_SCANCODE_F2);
    editor.frame(640,360,1,DT);
    auto n=rows(city.objects).size();
    editor.focus={-35,0,110};
    editor.key(SDL_SCANCODE_1);editor.key(SDL_SCANCODE_RETURN);
    assert(rows(city.objects).size()==n+1);
    editor.select();assert(editor.object);
    editor.key(SDL_SCANCODE_DELETE);
    assert(rows(city.objects).size()==n);
    editor.focus={-33,0,-26};editor.select();
    assert(editor.selection=="elektrownia");
    editor.focus.x+=1;
    editor.key(SDL_SCANCODE_RETURN);
    assert(fabsf(city.roof.x+32.42f)<.01f);
    editor.select();editor.focus.x-=1;
    editor.key(SDL_SCANCODE_RETURN);
    assert(fabsf(city.roof.x+33.42f)<.01f);
    editor.key(SDL_SCANCODE_F5);editor.key(SDL_SCANCODE_F2);
    assert(!editingCity && glGetError()==GL_NO_ERROR);
    for(auto &file:std::filesystem::directory_iterator(temp)) std::filesystem::remove(file.path());
    std::filesystem::remove(temp);std::filesystem::remove(base);
    fprintf(stderr,"PASS editor save, remove and reload\n");
  }
  if(city.custom && !city.osm) {
    player.toFoot({-100,0,0},0);
    hero.look={-1,0,0};
    Input walk{}; walk.down[K_UP]=true;
    for(int i=0;i<5000 && hero.p.x>-192;i++) player.step(walk,DT);
    fprintf(stderr,"Escarpment: %.1f at %.2f\n",hero.p.y,hero.p.x);
    assert(hero.p.x<=-192 && fabsf(hero.p.y-20)<.2f);
  }
  if(city.osm) {
    const OsmWorld &g=*city.osm;
    front.t=2;
    if(auto preview=std::getenv("URBAN_PREVIEW")) {
      auto view=[&](const char *name,vec3 eye,vec3 at,bool above=true) {
        if(above) {eye.y+=g.at(eye.x,eye.z);at.y+=g.at(at.x,at.z);}
        W.stream(eye,{},true);
        View v;v.eye=eye;v.at=at;v.keep=at;
        editingCity=true;for(int i=0;i<3;i++) game.draw(v,DT,0,640,360,1);editingCity=false;
        std::vector<unsigned char> shot(640*360*4),flipped(shot.size());
        glReadPixels(0,0,640,360,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());
        for(int y=0;y<360;y++) memcpy(&flipped[640*4*y],&shot[640*4*(359-y)],640*4);
        auto surface=SDL_CreateSurfaceFrom(640,360,SDL_PIXELFORMAT_RGBA32,flipped.data(),640*4);
        assert(surface && SDL_SaveBMP(surface,(std::string(preview)+name+".bmp").c_str()));
        SDL_DestroySurface(surface);
      };
      view("air",{330,230,420},{-60,0,-20});
      view("top",{-40,640,60},{-40,0,0});
      view("plant",{g.spawn.x+14,2,g.spawn.y-24},{0,9,-10});
      view("street",{-245,1.7f,95},{-205,3,150});
      view("scarp",{-330,40,150},{-560,0,20});
      view("bridge",{215,14,75},{440,6,-125});
      view("ladder",{g.spawn.x,2,g.spawn.y-6},{g.ladder.at.x,9,g.ladder.at.z});
      for(auto &b:g.houses) if(b.plan) {
        const OsmWorld::Plan &p=*b.plan;
        auto &e=p.entries[p.kind=="mall"?p.entries.size()-1:0];
        const vec3 door{e.at.x,p.y+1.65f,e.at.y},n{e.n.x,0,e.n.y};
        if(p.kind=="mall" || p.kind=="science") {
          const std::string k=p.kind;
          view((k+"-out").c_str(),door+n*38.f+vec3{0,3,0},door+vec3{0,5,0},false);
          vec3 side{n.z,0,-n.x};
          view((k+"-far").c_str(),door+n*75.f+side*50.f+vec3{0,28,0},door,false);
          for(size_t i=0;i<p.atria.size();i++) {
            auto &q=p.atria[i];
            vec2 a=(q[0]+q[1])*.5f,c=(q[2]+q[3])*.5f;
            if(len(q[1]-q[0])>len(q[2]-q[1])) {a=(q[1]+q[2])*.5f;c=(q[3]+q[0])*.5f;}
            vec2 m=(a+c)*.5f;a=a+(m-a)*.1f;
            view((k+"-hall"+std::to_string(i)).c_str(),{a.x,p.y+1.7f,a.y},{m.x,p.y+3.f,m.y},false);
            view((k+"-up"+std::to_string(i)).c_str(),{q[0].x,p.y+p.f+1.7f,q[0].y},{m.x,p.y+3.f,m.y},false);
          }
          auto &f=p.rooms[p.rooms.size()/2];
          view((k+"-room").c_str(),{f.c.x+f.n.x*(f.hd+1),p.y+1.65f,f.c.y+f.n.y*(f.hd+1)},{f.c.x,p.y+1.2f,f.c.y},false);
        }
      }
      const OsmWorld::House *h=nullptr;
      for(auto &b:g.houses) if(b.plan && b.plan->stairs && b.plan->use=="flat" && b.plan->n>3 && (!h || len(vec2{b.x,b.z})<len(vec2{h->x,h->z}))) h=&b;
      const OsmWorld::Plan &p=*h->plan;
      auto &e=p.entries[0];
      const vec3 n{e.n.x,0,e.n.y},door{e.at.x,p.y+1.65f,e.at.y},d{p.sd.x,0,p.sd.y},rr{p.sr.x,0,p.sr.y},s0{p.s0.x,p.y+1.65f,p.s0.y};
      view("house-out",door+n*17.f,door+vec3{0,3,0},false);
      view("house-door",door+n*4.f,door,false);
      view("house-hall",door-n*.6f,door-n*7.f,false);
      view("house-stair",s0-d*1.5f+rr*1.4f,s0+d*4.f+rr*1.4f,false);
      auto &c=p.doors[p.doors.size()/2];
      vec3 at{c.x,p.y+p.f+1.65f,c.y};
      vec3 along=len(vec3{s0.x,at.y,s0.z}-at)>3?norm(flat(s0-at)):rr;
      view("house-corridor",vec3{s0.x,at.y,s0.z}-d*.9f,at,false);
      (void)along;
      auto &f=p.rooms[p.rooms.size()/2];
      view("house-room",{f.c.x+f.n.x*(f.hd-.4f),p.y+p.f+1.65f,f.c.y+f.n.y*(f.hd-.4f)},{f.c.x-f.n.x*f.hd,p.y+p.f+.9f,f.c.y-f.n.y*f.hd},false);
      // Frame time on the street, in the middle of the densest part, with the GPU finished each time.
      for(vec3 a:{vec3{-245,1.7f,95},vec3{-420,1.7f,200},vec3{door.x+n.x*6,1.7f,door.z+n.z*6}}) {
        a.y+=g.at(a.x,a.z);W.stream(a,{},true);
        double worst=0,sum=0;
        for(int i=0;i<44;i++) {
          float t=i*TAU/40;View v;v.eye=a;v.at=v.keep=a+vec3{cosf(t),0,sinf(t)}*20.f;
          auto t0=SDL_GetPerformanceCounter();
          editingCity=true;game.draw(v,DT,0,1280,720,1);editingCity=false;glFinish();
          double ms=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();
          if(i>3) {sum+=ms;worst=std::max(worst,ms);}
        }
        fprintf(stderr,"Frame at %.0f %.0f: mean %.1f ms, worst %.1f ms at 1280x720\n",a.x,a.z,sum/40,worst);
      }
    }
    if(std::getenv("URBAN_HOUSES")) {                       // go through the houses with the ordinary controls
      int good=0,bad=0,all=0,flatDoors=0,flatOk=0;
      const auto began=SDL_GetTicks();
      auto press=[&] {
        Input in{};in.hit[K_ACT]=true;player.step(in,DT);
        for(int i=0;i<80;i++) {player.step(Input{},DT);W.stepDoors(hero.p,DT);}
      };
      auto go=[&](vec3 t,int limit=700) {
        Input in{};in.down[K_UP]=true;
        for(int i=0;i<limit && len(flat(t-hero.p))>.3f;i++) {hero.look=norm(flat(t-hero.p));player.step(in,DT);W.stepDoors(hero.p,DT);}
        return len(flat(t-hero.p))<=.35f;
      };
      const int part=atoi(std::getenv("URBAN_HOUSES"));                // 0, 1 or 2: every third house
      for(size_t i=part;i<g.houses.size() && SDL_GetTicks()-began<150000;i+=3) {
        auto &b=g.houses[i];
        if(!b.plan) continue;
        all++;
        const OsmWorld::Plan &p=*b.plan;
        auto &e=p.entries[0];
        const vec3 n{e.n.x,0,e.n.y},door{e.at.x,p.y,e.at.y};
        const float out=std::max(2.2f,e.drop*2.1f+1.f);
        vec3 a=door+n*out;
        W.stream(a,{},true);
        a.y=g.at(a.x,a.z)+.1f;player.toFoot(a,0);
        for(int t=0;t<20;t++) player.step(Input{},DT);
        std::string fail;
        auto need=[&](bool ok,const char *what) {if(!ok && fail.empty()) fail=what;return fail.empty();};
        go(door+n*1.05f);
        const bool blocked=!go(door-n*1.3f,200);
        need(blocked,"closed door does not block");
        go(door+n*1.05f);hero.look=n*-1.f;press();
        need(go(door-n*1.3f),"entrance");
        if(fail.empty() && p.stairs) {
          const vec3 d{p.sd.x,0,p.sd.y},r{p.sr.x,0,p.sr.y},s0{p.s0.x,p.y,p.s0.y};
          const vec3 mouth=s0-d*.9f;
          need(go(door+d*dot(mouth-door,d)),"hall");
          need(go(mouth+r*.7f),"corridor");
          for(int f=0;f+1<p.n && fail.empty();f++) {
            need(go(s0+r*.7f+d*.6f) && go(s0+r*.7f+d*4.85f) && go(s0+r*2.1f+d*4.85f) && go(s0+r*2.1f+d*.5f),"stairs");
            need(fabsf(hero.p.y-(p.y+(f+1)*p.f))<.12f,"storey height");
            if(fail.empty()) {                              // one door on each storey
              const vec4 *q=nullptr;float best=1e9f;
              for(auto &w:p.doors) {
                vec3 c{w.x,0,w.y};float side=fabsf(dot(c-mouth,d)),l=len(flat(c-mouth));
                if(side<1.3f && l<best && fabsf(w.z*d.x+w.w*d.z)<.3f) {best=l;q=&w;}
              }
              if(q) {
                vec3 c{q->x,0,q->y},x=d*(dot(c-mouth,d)>0?1.f:-1.f),front=c-x*.75f;
                flatDoors++;
                go(mouth+r*2.1f);go(front,1500);hero.look=x;
                press();
                if(go(c+x*.8f)) flatOk++;else if(flatDoors-flatOk<6) fprintf(stderr,"flat door %s storey %d stays at %.2f %.2f, door %.2f %.2f\n",b.id.c_str(),f+1,hero.p.x,hero.p.z,c.x,c.z);
                go(c-x*.8f);go(mouth+r*2.1f,1500);
              }
              need(go(mouth+r*.7f),"back to the stairs");
            }
          }
        }
        for(auto &q:p.flights) if(fail.empty()) {                  // open stairs up to the next gallery
          const vec3 d{q.d.x,0,q.d.y},t{q.to.x,0,q.to.y},s{q.at.x,p.y+q.level*p.f+.05f,q.at.y};
          player.toFoot(q.level?s+d*1.2f+t*(q.w*.5f+1.2f):s+d*1.2f,0);
          for(int k=0;k<20;k++) player.step(Input{},DT);
          if(q.level) need(go(s+d*1.2f),"onto the flight");
          need(go(s+d*(3.7f+q.run),1500) && go(s+d*(3.7f+q.run)+t*(q.w*.5f+1.5f)),"flight");
          need(fabsf(hero.p.y-(p.y+(q.level+1)*p.f))<.12f,"gallery height");
          if(fail.empty()) fprintf(stderr,"%s: gallery %d reached\n",b.name.c_str(),q.level+1);
        }
        if(fail.empty()) good++;
        else if(++bad<25) fprintf(stderr,"%s %s (%s, %d storeys): %s, at %.2f %.2f %.2f\n",b.id.c_str(),b.name.c_str(),p.kind.c_str(),p.n,fail.c_str(),hero.p.x,hero.p.y-p.y,hero.p.z);
      }
      fprintf(stderr,"Houses walked: %d of %d good; flat doors %d of %d; %.0f s\n",good,all,flatOk,flatDoors,(SDL_GetTicks()-began)/1000.);
      return bad*20>all;
    }
    if(std::getenv("URBAN_VIEWS_ONLY")) return 0;
    auto &deck=*std::find_if(g.decks.begin(),g.decks.end(),[](auto &d){return d.name.find("Most \u015awi")==0;});
    auto walk=[&](vec3 a,vec3 b,int limit) {
      W.stream(a,{},true);player.toFoot(onLand(a+vec3{0,.5f,0}),0);
      Input in{};in.down[K_UP]=true;
      float low=1e9f;
      for(int i=0;i<limit && len(flat(b-hero.p))>2;i++) {
        hero.look=norm(flat(b-hero.p));
        if(i%60==0) W.stream(hero.p,{},true);
        player.step(in,DT);low=std::min(low,hero.p.y);
      }
      fprintf(stderr,"Walk ends %.1f m from target at y %.2f, lowest %.2f\n",len(flat(b-hero.p)),hero.p.y,low);
      return low;
    };
    for(int dir:{0,1}) {
      vec3 a=lerp(deck.p.front(),deck.p.back(),dir?1.004f:-.004f),b=lerp(deck.p.front(),deck.p.back(),dir?-.004f:1.004f);
      vec3 side=norm(cross(flat(b-a),vec3{0,1,0}))*8.f;
      a+=side;b+=side;a.y=g.at(a.x,a.z);b.y=g.at(b.x,b.z);
      float low=walk(a,b,20000);
      assert(len(flat(b-hero.p))<=2 && low>5 && hero.mode==PM_FOOT);
    }
    // The longest climb along one mapped flight of steps.
    const OsmWorld::Road *climb=nullptr;float rise=0;
    for(auto &r:g.roads) if(r.kind=="steps") {
      vec2 a=r.p.front(),b=r.p.back();float d=fabsf(g.at(a.x,a.y)-g.at(b.x,b.y));
      if(d>rise && r.p.size()<4 && a.x<-200) {rise=d;climb=&r;}
    }
    assert(climb);
    vec2 a=climb->p.front(),b=climb->p.back();
    if(g.at(a.x,a.y)>g.at(b.x,b.y)) std::swap(a,b);
    fprintf(stderr,"Steps rise %.1f m\n",rise);
    walk({a.x,g.at(a.x,a.y),a.y},{b.x,g.at(b.x,b.y),b.y},6000);
    assert(len(flat(hero.p-vec3{b.x,0,b.y}))<=2);
    W.stream(city.start,{},true);
    assert(glGetError()==GL_NO_ERROR);
  }
  // Traverse live collision geometry in both directions with normal input.
  int tested=0;
  auto stepPlayer=[](Key k,bool press=false) {
    Input in{};
    in.down[k]=true;
    in.hit[k]=press;
    player.step(in,DT);
  };
  for (auto &tile: W.tile) if (tile->state==Tile::LIVE) {
    for (auto &e: tile->escapes) {
      auto foot=e.landing(0);
      if(!city.custom || city.osm) foot.y=W.ground(foot.x,foot.z,e.first.y-1.6f).y;
      player.toFoot(foot,0);
      stepPlayer(K_ACT,true);
      if(player.act!=Player::A_LADDER) fprintf(stderr,"Access fail %.2f %.2f %.2f\n",hero.p.x,hero.p.y,hero.p.z);
      assert(player.act==Player::A_LADDER);
      if(city.custom && !city.osm) {
        assert(e.interior || e.roofOnly);
        auto checkBody=[&] {
          vec3 q=hero.p,n;int id=-1;
          if(W.collide(q,.29f,.015f,1.65f,n,-1,&id) && len(q-hero.p)>.003f) {
            fprintf(stderr,"Blocked at %.2f %.2f %.2f level %.3f solid %.2f %.2f %.2f..%.2f\\n", hero.p.x,hero.p.y,hero.p.z,player.level,W.sol[id].cx,W.sol[id].cz,W.sol[id].y0,W.sol[id].yb);
            assert(false);
          }
        };
        for(int i=0;i<10000 && player.act==Player::A_LADDER;i++) {stepPlayer(K_UP); checkBody();}
        assert(player.act==Player::A_MOVE && player.level==e.floors+1);
        for(int i=0;i<20;i++) player.step(Input{},DT);
        assert(player.ground);
        stepPlayer(K_ACT,true);
        assert(player.act==Player::A_LADDER);
        for(int i=0;i<10000 && player.act==Player::A_LADDER;i++) {stepPlayer(K_DOWN);checkBody();}
        assert(player.level==0 && player.ground);
        ++tested;
        continue;
      }
      for (int i=0;i<2000 && player.level<1;i++) stepPlayer(K_UP);
      assert(player.level==1);
      stepPlayer(K_ACT,true);
      assert(player.act==Player::A_MOVE);
      for(int i=0;i<30;i++) player.step(Input{},DT);
      assert(player.ground && fabsf(hero.p.y-e.first.y)<.2f);
      stepPlayer(K_ACT,true);
      assert(player.act==Player::A_LADDER);
      for(int i=0;i<18000 && player.act==Player::A_LADDER;i++) stepPlayer(K_UP);
      fprintf(stderr,"Roof %d: %.1f %.1f %.1f, %d balconies, level %.2f\n",tested,hero.p.x,hero.p.y,hero.p.z,e.floors,player.level);
      assert(player.act==Player::A_MOVE && player.level==e.floors+1);
      for(int i=0;i<30;i++) player.step(Input{},DT);
      assert(player.ground);
      stepPlayer(K_ACT,true);
      assert(player.act==Player::A_LADDER);
      for(int i=0;i<18000 && player.act==Player::A_LADDER;i++) stepPlayer(K_DOWN);
      assert(player.level==0 && player.ground);
      stepPlayer(K_ACT,true);
      for(int i=0;i<60;i++) stepPlayer(K_UP);
      stepPlayer(K_OLLIE,true);
      assert(player.act==Player::A_AIR && player.vy>0);
      if (++tested==5) break;
    }
    if (!city.custom && tested==5) break;
  }
  fprintf(stderr,"Access routes: %d\n",tested);
  assert(tested>0);
  player.toFoot(city.osm?city.start:vec3{-33,0,-1},0);
  assert(hero.mode == PM_FOOT);
  assert(fabsf(VEH[VK_BMX].wheelR * 2 - .6096f) < .00001f);
  auto key = [](int k) {
    Input in{};
    in.hit[k] = true;
    missions.keys(in);
  };
  auto &m = missions;
  hero.look={1,0,0};
  for (int i=0;i<60;++i) stepPlayer(K_RIGHT);
  assert(player.hv.z>3 && fabsf(hero.yaw)<.1f);
  for (int i=0;i<60;++i) stepPlayer(K_DOWN);
  assert(player.hv.x < -3 && fabsf(hero.yaw)<.1f);
  for (int i=0; i<DEF_N; ++i) {
    assert(m.open(i));
    if (i+1<STAKEOUT) assert(!m.open(i+1));
    auto &file = files[i];
    W.stream(DEF[i].at,{},true);
    m.begin(i,false);
    if (i==STAKEOUT) {
      m.step(DT);
      assert(m.located);
      player.toFoot(m.ladderBase,0);
      stepPlayer(K_ACT,true);
      for(int n=0;n<15000 && player.act==Player::A_LADDER;++n) stepPlayer(K_UP);
      m.step(DT);
      assert(m.st==1 && m.act[1].on);
      View v;
      v.eye=hero.p+vec3{0,1.61f,0};
      v.at=m.watchPoint();
      m.observe(v,1);
      assert(!m.watched && mcam.canObserve());
      mcam.binoculars=true;
      mcam.wheel(40);
      assert(mcam.targetZoom==10);
      mcam.wheel(-40);
      assert(mcam.targetZoom==2);
      mcam.wheel(4);
      mcam.look(0,0,1);
      assert(fabsf(mcam.zoom-4)<.001f);
      v.fov=2*atanf(tanf(.53f)/mcam.zoom);
      v.at=v.eye+vec3{0,1,0};
      m.observe(v,1);
      assert(!m.watched && !m.framed(v));
      v.at=m.watchPoint();
      assert(m.framed(v));
      auto temp=std::filesystem::temp_directory_path()/("urban-test-"+std::to_string(GetCurrentProcessId()));
      assert(std::filesystem::create_directory(temp));
      photos.open(temp.u8string());
      glBindFramebuffer(GL_FRAMEBUFFER,0);
      glDisable(GL_SCISSOR_TEST);
      glClearColor(.9f,.2f,.4f,1);
      glClear(GL_COLOR_BUFFER_BIT);
      assert(photos.capture(0,640,360));
      assert(photos.capture(0,640,360));
      photos.open(temp.u8string());
      assert(photos.files.size()==2);
      key(K_NOTES); key(K_HORN); key(K_LEFT);
      assert(photos.page && photos.selected==0);
      photos.bind();
      std::vector<unsigned char> rgb(512*288*3);
      glGetTexImage(GL_TEXTURE_2D,0,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
      assert(rgb[0]>220 && rgb[1]<60 && rgb[2]>95);
      key(K_HORN); key(K_NOTES);
      assert(!m.notebook && !photos.page);
      m.observe(v,5);
      assert(m.st==1);
      game.mode=Game::PLAY;
      game.shown=game.cur;
      game.shown.pos=hero.p;
      game.shown.mode=PM_FOOT;
      game.in.hit[K_FIRE]=true;
      game.menu(DT);
      assert(photos.shutter);
      game.draw(v,DT,0,640,360,1);
      assert(!photos.shutter && m.photographed && photos.files.size()==3);
      key(K_NOTES); key(K_HORN);
      game.draw(v,DT,0,640,360,1);
      assert(photos.loaded==2 && glGetError()==GL_NO_ERROR);
      key(K_HORN); key(K_NOTES);
      fprintf(stderr,"PASS binocular shutter and notebook rendering\n");
      for (auto &file:photos.files) std::filesystem::remove(file);
      std::filesystem::remove(temp/"evidence");
      std::filesystem::remove(temp);

      m.watched=0;
      for (int n=0;n<720 && m.st==1;++n) {
        m.step(DT);
        v.at=m.watchPoint();
        m.observe(v,DT);
      }
      fprintf(stderr,"Observed %.2fs from %.1f %.1f %.1f to %.1f %.1f %.1f\n",m.watched,v.eye.x,v.eye.y,v.eye.z,v.at.x,v.at.y,v.at.z);
      assert(m.st==2 && !mcam.binoculars);
    } else for (int j=0;j<2;j++) {
      auto point = file.clues[j].p;
      W.stream(point,{},true);
      player.toFoot(onLand(point),0);
      key(K_ACT);
      m.step(DT);
      assert(m.st == j+1);
      if (j==0 && file.bikeTest) {
        m.step(DT);
        assert(m.veh(0) && m.veh(0)->kind==VK_BMX);
        int id=m.car[0].i;
        player.enter(id);
        Input steer{};
        steer.down[K_RIGHT]=true;
        cars.v[id].contact[0]=true;
        player.driving(steer,DT);
        assert(cars.v[id].in.steer>0 && cars.v[id].in.steer<1);
        mcam.mode=0;
        mcam.look(80,0,.03f);
        assert(mcam.driverYaw>0);
        auto &b=gBikes[id];
        b.mode=BM_AIR;
        b.airT=.23f;
        m.step(DT);
        assert(m.inAir && !m.landed);
        b.mode=BM_ROLL;
        cars.v[id].contact[0]=true;
        cars.v[id].contact[2]=false;
        m.step(DT);
        assert(!m.landed);
        cars.v[id].contact[2]=true;
        m.step(DT);
        assert(m.landed);
        cars.v[id].driver=DR_NONE;
      }
    }
    key(K_NOTES);
    assert(m.notebook);
    if (m.answer==file.correct) key(K_DOWN);
    key(K_OK);
    assert(m.rejected && m.cur==i);
    for (int n=0;n<3 && m.answer!=file.correct;++n) key(K_DOWN);
    key(K_OK);
    assert(!m.notebook && m.cur==-1 && (m.done & (1u<<i)));
    fprintf(stderr,"PASS %s\n", DEF[i].name);
  }
  snd.stop();
  W.shut();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(w);
  SDL_Quit();
}
