// Windows integration test. Uses a hidden GL context and never opens a player save.
#define GAME_TEST
#define SDL_MAIN_HANDLED
#include "Urban_Explorer.cpp"
#include <cassert>
#include "city_editor.hpp"

static LONG WINAPI crashed(EXCEPTION_POINTERS *e) {     // where it went wrong, for addr2line or nm
  void *at[14];
  const int n=CaptureStackBackTrace(0,14,at,nullptr);
  const char *base=(const char*)GetModuleHandle(nullptr);
  fprintf(stderr,"crash %08lx at +%llx, from",e->ExceptionRecord->ExceptionCode,(unsigned long long)((const char*)e->ExceptionRecord->ExceptionAddress-base));
  for(int i=0;i<n;i++) fprintf(stderr," +%llx",(unsigned long long)((const char*)at[i]-base));
  fprintf(stderr,"\n");
  return EXCEPTION_EXECUTE_HANDLER;
}
int main() {
  SetUnhandledExceptionFilter(crashed);
  SDL_SetMainReady();
  if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
  auto w = SDL_CreateWindow("Case test",960,540,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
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
      view("poniatowski",{560,45,900},{900,5,540});
      view("on-poniatowski",{900,9.6f,543},{1100,9,478},false);
      view("lazienkowski",{880,50,2060},{1300,5,1760});
      view("on-lazienkowski",{1290,11.5f,1762},{1600,9,1660},false);
      view("stadium",{1290,90,620},{1130,5,150});
      view("armii",{420,60,2300},{250,0,2050});
      {int k=0;for(size_t i=0;i<g.beds.size() && k<4;i+=211) {auto &b=g.beds[i];const std::string q=std::to_string(k++);view(("lawn"+q).c_str(),{b.p.x+9,2.6f,b.p.y+7},{b.p.x-4,1.5f,b.p.y-3});view(("park"+q).c_str(),{b.p.x+30,16,b.p.y+26},{b.p.x-6,0,b.p.y-5});}}
      view("air-all",{420,1500,1900},{420,0,900});
      int nth=0;std::map<int,int> had;
      for(auto &t:g.signs) if(!had[t.kind]++) {const vec3 f=yawDir(t.yaw);view(("sign"+std::to_string(nth++)).c_str(),vec3{t.p.x,2.f,t.p.y}+f*3.2f,vec3{t.p.x,2.1f,t.p.y});}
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
      const int part=atoi(std::getenv("URBAN_HOUSES")),every=std::getenv("URBAN_EVERY")?atoi(std::getenv("URBAN_EVERY")):3;   // every n-th house, from this one
      for(size_t i=part+(std::getenv("URBAN_FROM")?atoi(std::getenv("URBAN_FROM")):0);i<g.houses.size() && SDL_GetTicks()-began<100000;i+=every) {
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
    if(auto places=std::getenv("URBAN_STREETS")) {          // the networks for cars and people, then life on the streets around a few points
      int stuck=0,links=0,lost=0,floating=0;
      for(auto &l:gMap.lane) {
        if(l.link) {links++;continue;}
        if(l.next.empty() && !gMap.node[l.n1].exit) stuck++;
        if(gMap.road[l.road].kind!=RK_BRIDGE) for(vec3 q:l.p) if(fabsf(q.y-g.at(q.x,q.z))>.3f) {floating++;break;}
      }
      for(auto &l:life.net.link) if(l.rev<0) lost++;
      fprintf(stderr,"Lanes %d and %d turns; %d without a way on, %d off the ground. Walks: %d links, %d one-way\n",int(gMap.lane.size())-links,links,stuck,floating,int(life.net.link.size()),lost);
      const std::pair<const char*,vec2> at[]={{"solec",{g.spawn.x,g.spawn.y}},{"nowyswiat",{-560,480}},{"topiel",{-245,95}},{"rozdroze",{-60,1900}},{"waszyngtona",{1590,330}},{"zieleniecka",{1420,-100}},
                                              {"czerniakowska",{560,1700}},{"francuska",{1600,700}},{"wislostrada",{250,250}}};
      int n=0;
      for(auto &c:at) if((n++%3)==atoi(places)) {
        vec3 o{c.second.x,g.at(c.second.x,c.second.y),c.second.y};
        float s=0;const int l=gMap.nearest(o,&s,{0,0,0},false,200);
        if(l>=0) {vec3 d;o=gMap.at(l,s,&d);o+=vec3{-d.z,0,d.x}*(gMap.road[gMap.lane[l].road].hw+1.6f);}
        W.stream(o,{},true);
        player.toFoot({o.x,g.at(o.x,o.z)+.1f,o.z},0);
        game.mode=Game::PLAY;life.reset();
        double sum=0,worst=0;int moving=0,held=0,cars=0;
        const int steps=int(50/DT);
        for(int i=0;i<steps;i++) {
          auto t0=SDL_GetPerformanceCounter();
          game.advance(DT,true);
          double ms=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();
          sum+=ms;worst=std::max(worst,ms);
          if(i>steps/2 && i%60==0) for(auto &a:traffic.ag) if(a.on) {cars++;moving+=a.v>1;held+=a.slow>25;}
        }
        for(auto &q:W.props) if(q.kind==PR_BENCH && q.p.y>hero.p.y+5 && len(q.p-hero.p)<150) fprintf(stderr,"  bench %.1f %.1f %.1f land %.1f floor %.1f\n",q.p.x,q.p.y,q.p.z,g.at(q.p.x,q.p.z),W.ground(q.p.x,q.p.z,q.p.y+.3f).y);
        for(auto &q:life.npc) if(q.on && q.p.y>hero.p.y+5) fprintf(stderr,"  person %.1f %.1f %.1f land %.1f mode %d\n",q.p.x,q.p.y,q.p.z,g.at(q.p.x,q.p.z),q.mode);
        int people=0,near=0,dogs=0,birds=0,off=0;
        for(auto &p:life.npc) if(p.on) {people++;near+=len(p.p-hero.p)<60;dogs+=p.kit!=0;off+=fabsf(p.p.y-W.ground(p.p.x,p.p.z,p.p.y+.6f).y)>.4f;}
        for(auto &b:life.bird) birds+=b.st>=0;
        const int samples=std::max(1,(steps-1)/60-steps/2/60);
        fprintf(stderr,"%s %.0f %.0f: cars %.0f, moving %.0f %%, held up long %.0f %%; people %d (%d near, %d with a dog, pram or bag, %d off the ground), birds %d; step %.2f ms, worst %.1f\n",
                c.first,o.x,o.z,cars/float(samples),100.f*moving/std::max(1,cars),100.f*held/std::max(1,cars),people,near,dogs,off,birds,sum/steps,worst);
        if(auto preview=std::getenv("URBAN_PREVIEW")) {
          vec3 d;float q=0;const int k=gMap.nearest(o,&q,{0,0,0},false,30);
          if(k>=0) gMap.at(k,q,&d);else d={1,0,0};
          int j=0;
          for(vec3 e:{d,d*-1.f,vec3{-d.z,0,d.x},vec3{0,0,0}}) {
            View v;v.eye=hero.p+vec3{0,j==3?26.f:1.7f,0}-(j==3?d*30.f:vec3{0,0,0});v.at=v.keep=j==3?hero.p+d*12.f:v.eye+e*20.f+vec3{0,-.6f,0};
            editingCity=true;for(int i=0;i<3;i++) game.draw(v,DT,0,960,540,1);
            glFinish();auto t0=SDL_GetPerformanceCounter();
            for(int i=0;i<10;i++) game.draw(v,DT,0,960,540,1),glFinish();
            fprintf(stderr,"  view %d: %.1f ms\n",j,100.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency());
            editingCity=false;
            std::vector<unsigned char> shot(960*540*4),flip(shot.size());
            glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());
            for(int y=0;y<540;y++) memcpy(&flip[960*4*y],&shot[960*4*(539-y)],960*4);
            auto surface=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,flip.data(),960*4);
            SDL_SaveBMP(surface,(std::string(preview)+c.first+std::to_string(j++)+".bmp").c_str());SDL_DestroySurface(surface);
          }
        }
      }
      return stuck>0;
    }
    if(std::getenv("URBAN_VIEWS_ONLY")) return 0;
    if(auto part=std::getenv("URBAN_CLIMB")) {
      // Driving: the keys mean the same as on foot, whichever way the vehicle points.
      int bad=0,shots=0;
      auto shot=[&](const char *name,vec3 eye,vec3 at) {
        auto preview=std::getenv("URBAN_PREVIEW");if(!preview) return;
        View v;v.eye=eye;v.at=v.keep=at;
        gEnv.hour=11;game.mode=Game::PLAY;mcam.mode=1;player.pose(DT);{Snap c;c.hour=11;player.write(c);cars.write(c);game.shown=c;}
        for(int i=0;i<3;i++) game.draw(v,DT,0,960,540,1);
        std::vector<unsigned char> px(960*540*4),flip(px.size());
        glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
        for(int y=0;y<540;y++) memcpy(&flip[960*4*y],&px[960*4*(539-y)],960*4);
        auto surface=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,flip.data(),960*4);
        SDL_SaveBMP(surface,(std::string(preview)+name+".bmp").c_str());SDL_DestroySurface(surface);
      };
      {
        vec3 o{g.spawn.x,0,g.spawn.y};float s=0;W.stream({o.x,g.at(o.x,o.z),o.z},{},true);
        const int l=gMap.nearest({o.x,g.at(o.x,o.z),o.z},&s,{0,0,0},false,200);
        vec3 d;o=gMap.at(l,s,&d);W.stream(o,{},true);
        for(int kind:{int(VK_SEDAN),int(VK_CITYBIKE),int(VK_KICK),int(VK_BMX),int(VK_SPORTBIKE)}) {
          hero.mode=PM_FOOT;hero.veh=-1;player.toFoot(o+vec3{0,.2f,0},0);
          const int id=cars.spawn(kind,o,atan2f(d.z,d.x),VM_PARKED);
          assert(id>=0);
          player.enter(id);
          auto &c=cars.v[id];
          Input in{};in.down[K_UP]=true;
          const float want=atan2f(d.z,d.x)+1.1f;                       // the camera looks to the right of the bonnet
          hero.look=yawDir(want);
          float top=0;
          for(int i=0;i<int(4/DT);i++) {player.step(in,DT);cars.step(DT);top=std::max(top,len(flat(c.v)));}
          const float off=fabsf(wrapPi(atan2f(c.fwd().z,c.fwd().x)-want));
          fprintf(stderr,"Drive %s: %.2f rad from the camera after 4 s, top %.1f m/s\n",VEH[kind].name,off,top);
          bad+=off>.45f || top<1.5f;
          
          shot((std::string("ride")+std::to_string(kind)).c_str(),c.p+c.right()*3.2f+c.fwd()*1.6f+vec3{0,1.5f,0},c.p+vec3{0,.7f,0});
          cars.remove(id);hero.veh=-1;hero.mode=PM_FOOT;
        }
      }
      // Balconies: columns of slabs, found among the solids themselves.
      struct Slab{vec3 c,n;float hx,y;};
      int columns=0,up=0,side=0,sideTried=0,caught=0,climbed=0,rails=0;
      auto hold=[&](std::initializer_list<int> keys,float t){Input in{};for(int k:keys) in.down[k]=true;for(int i=0;i<int(t/DT);i++) {in.hit[K_OLLIE]=i==0 && in.down[K_OLLIE];player.step(in,DT);}};
      auto settle=[&](float t){Input in{};for(int i=0;i<int(t/DT);i++) player.step(in,DT);};
      int seen=0;const int from=atoi(part);
      for(auto &b:g.houses) {
        if(!b.plan || b.h<9 || (++seen+from)%23 || columns>=30) continue;
        vec3 mid{(b.lo.x+b.hi.x)*.5f,b.y,(b.lo.y+b.hi.y)*.5f};
        W.stream(mid,{},true);
        std::vector<Slab> sl;
        W.near(mid.x,mid.z,len(b.hi-b.lo)*.5f+2,[&](int,const Solid &q){
          if(q.t==SOL_BOX && fabsf(q.hz-.575f)<.004f && q.thin && fabsf(q.yb-q.y0-.16f)<.01f) {
            Slab a;a.c={q.cx,q.yb,q.cz};a.n={-q.sn,0,q.cs};a.hx=q.hx;a.y=q.yb;
            bool twice=false;for(auto &o:sl) twice|=len(o.c-a.c)<.1f;
            if(!twice) sl.push_back(a);
          }
          return false;});
        if(sl.empty()) continue;
        std::sort(sl.begin(),sl.end(),[](auto &a,auto &b){return a.y<b.y;});
        // 1. up from one balcony to the next
        const Slab *a=nullptr,*hi=nullptr;
        for(auto &q:sl) for(auto &r:sl) if(!a && r.y>q.y+2 && r.y<q.y+3.9f && len(flat(r.c-q.c))<.1f) a=&q,hi=&r;
        if(a) {
          columns++;
          hero.mode=PM_FOOT;hero.veh=-1;player.toFoot(a->c+vec3{0,.02f,0},0);settle(.3f);
          const float y0=hero.p.y;
          hero.look=norm(a->n+vec3{0,1.6f,0});
          hold({K_OLLIE},.05f);
          const bool flew=player.act==Player::A_LEAP;
          settle(.22f);
          if(shots<2) shot(shots?"leap1":"leap0",a->c+a->n*6.f+vec3{a->n.z*4,1.5f,-a->n.x*4},a->c+vec3{0,2,0});
          settle(1.f);
          if(shots<2) shot(shots?"hang1":"hang0",a->c+a->n*4.f+vec3{a->n.z*4,2.5f,-a->n.x*4},a->c+vec3{0,2.2f,0});
          shots++;
          const bool hung=player.act==Player::A_HANG;
          hero.look=norm(a->n*-1.f);
          hold({K_UP},1.8f);settle(1);
          const bool on=hero.p.y>hi->y-.1f && hero.p.y<hi->y+1.2f;
          up+=on;
          if(!on) fprintf(stderr,"  up %s: from %.2f leap %d hang %d, ends at %.2f, slab %.2f, act %d\n",b.id.c_str(),y0,flew,hung,hero.p.y,hi->y,int(player.act));
        }
        // 2. sideways to another balcony on the same floor
        for(auto &q:sl) {
          const Slab *r=nullptr;
          for(auto &o:sl) {const float d=len(o.c-q.c)-o.hx-q.hx;if(&o!=&q && fabsf(o.y-q.y)<.1f && d>.3f && d<4.2f && dot(o.n,q.n)>.9f) r=&o;}
          if(!r) continue;
          sideTried++;
          const vec3 to=norm(flat(r->c-q.c));
          hero.mode=PM_FOOT;hero.veh=-1;player.toFoot(q.c+to*(q.hx-.55f)+vec3{0,.02f,0},0);settle(.3f);
          hero.look=norm(to);
          hold({K_OLLIE},.05f);const bool flew=player.act==Player::A_LEAP;settle(1.3f);
          const bool there=hero.p.y>r->y-2.2f && len(flat(hero.p-r->c))<r->hx+1.2f;
          side+=there;
          if(!there) fprintf(stderr,"  side %s: gap %.1f, leap %d, act %d at %.1f %.1f %.1f, slab %.1f %.1f %.1f\n",b.id.c_str(),len(r->c-q.c)-r->hx-q.hx,flew,int(player.act),hero.p.x,hero.p.y,hero.p.z,r->c.x,r->y,r->c.z);
          break;
        }
        // 3. out of a jump off the street, and up the wall with nothing but W and Space
        for(auto &q:sl) {
          const vec3 at=q.c+q.n*.95f;
          const float gy=W.ground(at.x,at.z,q.y-.5f).y;
          if(q.y-gy>5) continue;
          caught++;
          hero.mode=PM_FOOT;hero.veh=-1;player.toFoot({at.x,gy+.02f,at.z},atan2f(-q.n.z,-q.n.x));settle(.2f);
          hero.look=norm(q.n*-1.f+vec3{0,.3f,0});
          const float y0=hero.p.y;float best=y0;
          for(int i=0;i<16;i++) {hold({K_UP,K_OLLIE},.9f);if(player.act==Player::A_HANG || player.act==Player::A_PERCH || player.ground) best=std::max(best,hero.p.y);}
          if(caught==1) shot("facade",q.c+q.n*13.f+vec3{q.n.z*7,1,-q.n.x*7},q.c+vec3{0,2,0});
          climbed+=best>y0+2.2f;rails+=best>b.y+b.h-1.5f;
          if(best<=y0+2.2f) fprintf(stderr,"  wall %s: from %.1f to %.1f, first slab %.1f\n",b.id.c_str(),y0,best,q.y);
          break;
        }
      }
      fprintf(stderr,"Balconies: up %d of %d, sideways %d of %d; from the street %d of %d, %d reached the roof\n",up,columns,side,sideTried,climbed,caught,rails);
      return bad || columns<5 || up<columns*.9f || side<sideTried*.8f || climbed<caught*.8f;
    }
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
        hero.look=norm(flat(cars.v[id].fwd()));
        player.driving(steer,DT);
        assert(cars.v[id].in.steer>0 && cars.v[id].in.steer<1);
        mcam.mode=0;
        const float was=mcam.yaw;
        mcam.look(80,0,.03f);
        assert(wrapPi(mcam.yaw-was)>0);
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
