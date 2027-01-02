// Windows integration test. Uses a hidden GL context and never opens a player save.
#define GAME_TEST
#define SDL_MAIN_HANDLED
#include "Urban_Explorer.cpp"
#include <cassert>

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
  city.load("worlds");
  applyCityCases();
  game.init();
  if(city.osm) {
    const OsmWorld &g=*city.osm;
    front.t=2;
    if(auto preview=std::getenv("URBAN_PREVIEW")) {
      auto view=[&](const char *name,vec3 eye,vec3 at,bool above=true) {
        if(above) {eye.y+=g.at(eye.x,eye.z);at.y+=g.at(at.x,at.z);}
        W.stream(eye,{},true);
        View v;v.eye=eye;v.at=at;v.keep=at;
        bareView=true;for(int i=0;i<3;i++) game.draw(v,DT,0,640,360,1);bareView=false;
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
          bareView=true;game.draw(v,DT,0,1280,720,1);bareView=false;glFinish();
          double ms=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();
          if(i>3) {sum+=ms;worst=std::max(worst,ms);}
        }
        fprintf(stderr,"Frame at %.0f %.0f: mean %.1f ms, worst %.1f ms at 1280x720\n",a.x,a.z,sum/40,worst);
      }
    }
    if(std::getenv("URBAN_RIM")) {                           // the building site round the map: the crossings in front of it can be driven, nobody gets out
      int bad=0,n=0,roads=0;
      for(auto &q:g.gates) {
        roads+=q.road;if(!q.road && n++%6) continue;
        if(q.p.y<=g.z0 && q.p.x>g.n0-2 && q.p.x<g.n1+2) continue;
        const vec3 in_{q.n.x,0,q.n.y},o=vec3{q.p.x,q.y+.4f,q.p.y}+in_*5.f;W.stream(o,{},true);player.toFoot(o,0);Input in{};in.down[K_UP]=true;hero.look=in_*-1.f;
        for(int i=0;i<int(9/DT);i++) {in.hit[K_ACT]=i%80==0;player.step(in,DT);}
        const float past=std::max({g.x0-hero.p.x,hero.p.x-g.x1,g.z0-hero.p.z,hero.p.z-g.z1});
        if(past>.1f || hero.p.y<g.at(q.p.x,q.p.y)-3) {bad++;fprintf(stderr,"out at %.0f %.0f: %.1f m past, at %.1f %.1f %.1f\n",q.p.x,q.p.y,past,hero.p.x,hero.p.y,hero.p.z);}
      }
      fprintf(stderr,"%d ways end at the site, %d of them roads\n",int(g.gates.size()),roads);
      int street=0;
      for(int r=0;r<int(gMap.road.size());r++) if(!strcmp(gMap.road[r].name,"Objazd")) {   // one car along every stretch of the street in front of it
        street++;const Lane *l=nullptr;for(auto &x:gMap.lane) if(!x.link && x.road==r) {l=&x;break;}
        const int id_=int(l-&gMap.lane[0]);vec3 d;const vec3 o=gMap.at(id_,2,&d);W.stream(o,{},true);player.toFoot(o+vec3{0,.4f,0},0);
        const int id=cars.spawn(VK_SEDAN,o+vec3{0,.3f,0},atan2f(d.z,d.x),VM_PARKED);player.enter(id);Input in{};in.down[K_UP]=true;float best=0;
        for(int i=0;i<int((6+l->len/6)/DT) && best<l->len-6;i++) {
          if(i%30==0) W.stream(cars.v[id].p,{},true);
          float s=0,bd=1e9f;for(float t=0;t<l->len;t+=2) {const float e=len(flat(gMap.at(id_,t)-cars.v[id].p));if(e<bd) bd=e,s=t;}
          best=std::max(best,s);in.down[K_UP]=len(cars.v[id].v)<11;hero.look=norm(flat(gMap.at(id_,std::min(l->len,s+9))-cars.v[id].p));player.step(in,DT);cars.step(DT);
        }
        if(best<l->len-9) {bad++;fprintf(stderr,"stretch %d of %.0f m: stopped after %.0f at %.1f %.1f %.1f\n",r,l->len,best,cars.v[id].p.x,cars.v[id].p.y,cars.v[id].p.z);}
        player.toFoot(cars.v[id].p+vec3{0,2,0},0);cars.v[id].mode=VM_PARKED;
      }
      fprintf(stderr,"%d stretches driven\nRim: %d faults\n",street,bad);
      return bad!=0;
    }
    if(auto shots=std::getenv("URBAN_DEFENCE")) {             // L: defending himself, the police for whoever began, damages
      int bad=0;auto check=[&](bool ok,const char *w_) {bad+=!ok;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",w_);};
      game.mode=Game::PLAY;gEnv.hour=12.5f;gEnv.rate=0;mcam.mode=1;
      if(auto one=std::getenv("URBAN_WHO")) {  // a picture of one of the people to talk to
        npcTalk.init("",TalkConfig());auto *p=npcTalk.person(one);gEnv.hour=p->open(12.5f)?12.5f:23.f;const vec3 q=p->p+yawDir(p->yaw)*2.2f;W.stream(q,{},true);player.toFoot(onLand(q),0);
        for(int i=0;i<120;i++) game.advance(DT,true);
        const auto &k=p->look;fprintf(stderr,"%s: woman %d skin %.2f %.2f %.2f hair %.2f %.2f %.2f type %d top %d %.2f %.2f %.2f wear %d trim %.2f %.2f %.2f scale %.2f here %d\n",one,k.fem,k.skin.x,k.skin.y,k.skin.z,k.hair.x,k.hair.y,k.hair.z,k.hairT,k.topT,k.top.x,k.top.y,k.top.z,k.wear,k.trim.x,k.trim.y,k.trim.z,k.scale,npcTalk.here(*p));
        std::_Exit(0);
      }
      const vec3 at{-14,0,37};W.stream(at,{},true);player.toFoot(onLand(at),0);for(int i=0;i<120;i++) game.advance(DT,true);
      auto foe=[&](float d) {  // somebody who attacks for no reason
        for(int i=0;i<NPC_N;i++) if(life.npc[i].on && life.npc[i].mode==Life::M_FIGHT) life.drop(i);
        const vec3 q=onLand(hero.p+yawDir(hero.yaw)*d);if(life.slot()<0) life.makeRoom();const int i=life.settle(q,wrapPi(hero.yaw+PI),Life::M_FIGHT,Life::AC_NONE);
        if(i>=0) {auto &n=life.npc[i];n.mode=Life::M_FIGHT;n.t=0;n.a=9;n.b=0;n.fuss=60;n.cool=0;n.guts=1;}return i;
      };
      auto run=[&](float sec,int still=-1) {for(int i=0;i<int(sec*120);i++) {game.advance(DT,true);if(still>=0 && life.npc[still].mode==Life::M_FIGHT) life.npc[still].t=0;}};
      int i=foe(1.1f);check(i>=0,"an attacker");hero.hp=1;run(4,i);check(hero.hp<.99f,"his blows hurt");check(life.npc[i].began && defence.stage==1,"he began, and the police are called");
      check(hero.heat<=0,"nobody is after the player");
      const int c0=defence.blocked;defence.blocked=-50;hero.hp=1;game.in.down[K_SHOVE]=true;run(6,i);check(hero.hp>.999f,"with the fists up nothing gets through");check(defence.blocked>-50,"blows are blocked");
      for(int k=0;k<8;k++) {View v=game.advance(1/30.f);game.mix();game.draw(v,1/30.f,0,960,540,1);if(k==7) {
        std::vector<unsigned char> shot(960*540*4),up(shot.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());for(int y=0;y<540;y++) memcpy(&up[960*4*y],&shot[960*4*(539-y)],960*4);
        auto f=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,up.data(),960*4);SDL_SaveBMP(f,(std::string(shots)+"obrona.bmp").c_str());SDL_DestroySurface(f);}}
      game.in.down[K_SHOVE]=false;(void)c0;defence.blocked=0;
      gEvents.push(EV_PED_HIT,life.npc[i].p,2,i,0);run(.2f,i);check(hero.heat<=0,"hitting back is no crime");
      const long cash=hero.cash;const vec3 far_=life.npc[i].p+vec3{4,0,0};const int cop=police.person(AR_COP,onLand(far_),PI,WP_PISTOL);check(cop>=0,"an officer");
      run(1);check(defence.stage>=2 && life.npc[i].mode!=Life::M_FIGHT,"he puts his hands up");run(4);check(hero.cash==cash+Defence::DAMAGES,"the player is paid damages");
      const int id=defence.id;run(16);check(!life.npc[i].on || life.npc[i].id!=id,"and he is taken away");check(hero.heat<=0,"still no crime");
      for(int k=0;k<LAW_N;k++) if(police.a[k].on) police.drop(k);
      defence=Defence();i=foe(1.1f);defence.blocked=2;run(.1f,i);game.in.hit[K_SHOVE]=game.in.down[K_SHOVE]=true;run(.1f);game.in.down[K_SHOVE]=false;run(.5f);check(life.npc[i].mode!=Life::M_FIGHT,"three shoves and he gives up");
      i=foe(1.1f);life.npc[i].mine=false;life.hit(i,life.npc[i].p+vec3{0,1.4f,0},{1,0,0},.1f);check(life.npc[i].mine,"whoever the player hit first did not begin");
      fprintf(stderr,"%d failed\n",bad);std::_Exit(bad!=0);
    }
    if(auto shots=std::getenv("URBAN_TALK")) {                // people with a story: where they stand, a talk by voice against tools/talk_mock.py, memory
      int bad=0;auto check=[&](bool ok,const char *w_) {bad+=!ok;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",w_);};
      SDL_InitSubSystem(SDL_INIT_AUDIO);
      auto &t=npcTalk;TalkConfig c;c.base="http://127.0.0.1:8791";c.key="test";
      std::filesystem::remove("talk-test/people-memory.json");std::filesystem::remove("talk-test/people-news.json");
      t.init("talk-test",c);game.mode=Game::PLAY;gEnv.hour=12.5f;gEnv.rate=0;mcam.mode=1;
      auto run=[&](float sec) {for(int i=0;i<int(sec*30);i++) {game.advance(1/30.f);SDL_Delay(33);}};
      auto snap=[&](const char *name) {
        View v=game.advance(1/30.f);for(int i=0;i<10;i++) {gDash.big.clear();gDash.line.clear();v=game.advance(1/30.f);game.mix();game.draw(v,1/30.f,0,960,540,1);}
        std::vector<unsigned char> shot(960*540*4),up(shot.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());
        for(int y=0;y<540;y++) memcpy(&up[960*4*y],&shot[960*4*(539-y)],960*4);
        auto f=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,up.data(),960*4);SDL_SaveBMP(f,(std::string(shots)+name+".bmp").c_str());SDL_DestroySurface(f);
      };
      auto go=[&](TalkPerson &p,float d,float turn=0) {  // in front of him, looking at him
        const vec3 f=yawDir(p.yaw);vec3 q=p.p+f*d;W.stream(q,{},true);player.toFoot(onLand(q),0);game.advance(DT,true);
        for(int i=0;i<90;i++) game.advance(DT,true);
        const vec3 at=t.here(p)?life.npc[p.slot].p:p.p;const float y=atan2f(at.z-hero.p.z,at.x-hero.p.x);mcam.yaw=y+turn;mcam.pitch=.05f;hero.yaw=y;hero.look=yawDir(y);
        for(int i=0;i<20;i++) game.advance(DT,true);
      };
      auto say=[&](float sec) {  // holds T; the microphone of the test hears a tone
        game.in.hit[K_T]=game.in.down[K_T]=true;run(sec);
        for(int i=0;i<16000;i++) t.mic.push_back(int16_t(8000*sinf(i*.1f)));
        game.in.down[K_T]=false;
      };
      for(auto &p:t.who) {
        gEnv.hour=p.open(12.5f)?12.5f:23.f;go(p,2.f);const bool ok=t.able(p);fprintf(stderr,"%s: %s, %.1f m from his place\n",p.name.c_str(),ok?"there":"MISSING",ok?len(flat(life.npc[p.slot].p-p.p)):-1.f);
        check(ok,"stands in his place");check(t.near_==int(&p-t.who.data()),"and can be talked to");
        if(&p-t.who.data()>5) {go(p,3.f,.35f);snap(p.id.c_str());}
      }
      {const Look a=t.who[0].look;t.load(city.read("people.json"));check(len(a.top-t.who[0].look.top)<.001f && a.scale==t.who[0].look.scale && a.hairT==t.who[0].look.hairT,"always looks the same");}
      for(auto &p:t.who) for(auto &f:p.friends) if(!t.person(f)) check(false,"a friend who does not exist");
      {  // the cases, without the network: what counts as a testimony and who is the one
        auto at=[&](const char *id)->TalkPerson& {return const_cast<TalkPerson&>(*t.person(id));};
        auto tell_=[&](const char *id,const char *a) {t.now=int(&at(id)-t.who.data());t.weigh(at(id),a);t.settle();t.now=-1;};
        check(t.system(at("linh")).find("tub")==std::string::npos,"no witness before there is a case");
        tell_("krystyna","Zniknęły moje nuty, pomoże mi pan?");check(t.scores==t.DURING,"Krystyna opens the case");
        check(t.system(at("linh")).find("tub")!=std::string::npos && t.system(at("krystyna")).find("wskaże kapitana Piotra")==std::string::npos,"now Linh has something to say");
        tell_("linh","Nie wiem, o czym mówisz.");check(t.count()==0,"an empty answer is no testimony");
        tell_("linh","Widziałam faceta z długą tubą i w białej czapce.");tell_("linh","Tuba i czapka.");check(t.count()==1,"a testimony counts once");
        t.accuse(at("krystyna"),"To był Piotr!");check(t.scores==t.DURING,"too early to accuse");
        tell_("basia","Igor wsiadł do pociągu, to nie on.");tell_("kazimierz","Wiozłem go na Dworzec Wodny.");check(t.scores==t.READY,"three testimonies are enough");
        t.accuse(at("krystyna"),"To był Igor albo Piotr.");check(t.scores==t.READY,"guessing does not help");const long cash=hero.cash;
        t.accuse(at("krystyna"),"Nuty wziął kapitan Piotr.");check(t.scores==t.AFTER && hero.cash>cash,"the right name closes the case");
        missions.story=true;missions.cur=0;check(t.system(at("marek")).find("kostiumy, wi")!=std::string::npos,"Marek is a witness below the escarpment");
        tell_("marek","W skrzyni C leżały kostiumy.");check(t.heardOf("0:marek"),"and that is a testimony too");missions.story=false;missions.cur=-1;
        check(t.system(at("marek")).find("kostiumy, wi")==std::string::npos,"but only during the case");t.keep();t.recall();check(t.scores==t.AFTER && t.told.size()==4,"cases are kept");t.forget();
        check(t.scores==t.BEFORE && t.told.empty(),"and a new game starts them again");
      }
      {  // arrested during a case, which then begins again by itself
        missions.failT=20;missions.cur=0;go(t.who[1],2.f);check(t.near_==1,"a case that failed does not silence the town");
        missions.cur=-1;missions.failed=0;missions.failT=20;missions.restT=100;go(t.who[1],2.f);game.in.hit[K_T]=true;game.advance(DT,true);check(t.now==1 && missions.cur<0,"T beside somebody is for him, not for another try");
        t.end(false);missions.failT=missions.restT=0;missions.failed=-1;
      }
      gEnv.hour=12.5f;auto &h=t.who[0];life.reset();{vec3 far_{-317,0,200};W.stream(far_,{},true);player.toFoot(onLand(far_),0);game.advance(DT,true);}go(h,2.f);
      check(t.system(h).find("południow")==std::string::npos,"what he may not tell yet is not sent to the model");
      say(.7f);check(t.now==0,"T starts a talk");run(.4f);check(t.waiting==1 || !t.turns.empty(),"the words are on their way");
      for(int i=0;i<40 && t.turns.size()<2;i++) run(.1f);
      check(t.turns.size()==2 && t.turns[0].me && !t.turns[1].me,"he is heard and answered");run(.5f);
      check(t.voiced() || t.sh->waitMs>0,"with a voice");fprintf(stderr,"voice after %d ms\n",int(t.sh->waitMs));check(gHush==1,"the street is quieter");snap("rozmowa");
      say(.5f);check(!t.voiced() || t.turns.size()<=3,"speaking interrupts him");for(int i=0;i<40 && t.turns.size()<4;i++) run(.1f);check(t.turns.size()==4,"the talk goes on");
      say(.5f);player.toFoot(onLand(hero.p+yawDir(h.yaw)*9),0);run(.2f);check(t.now<0,"walking away ends it");run(1.5f);check(t.turns.size()<=5 && !t.voiced(),"and a late answer is dropped");
      for(int i=0;i<30 && !h.trust;i++) run(.1f);check(h.trust==1 && h.met==1 && h.notes.size()==1,"he remembers him");
      {double sum=0;for(int i=0;i<60 && !(sum>0);i++) {run(.1f);std::lock_guard<std::mutex> g(t.sh->m);sum=t.sh->total;}fprintf(stderr,"cost %.4f\n",sum);check(sum>.0049 && sum<.02,"the cost of the talk is known");}
      for(int i=0;i<50 && t.news.empty();i++) run(.1f);
      check(t.news.size()==2,"only recent news with a page behind it are kept");
      check(t.system(t.who[1]).find("Dobra jest zamkni")!=std::string::npos && t.system(t.who[2]).find("Dobra jest zamkni")==std::string::npos,"Marek has heard the news that interests him, Zosia has not");
      {std::ifstream f("talk-test/people-news.json");check(bool(f),"the news are kept for the day");t.news.clear();t.paper();check(t.news.size()==2,"and read again without asking");}
      check(t.rumours.size()==1 && t.system(t.who[2]).find("Gda")==std::string::npos,"what he told Halina is not known to Zosia yet");
      gEnv.hour=16;run(1.2f);check(t.system(t.who[2]).find("Od: Halina: Franek")!=std::string::npos,"a few hours later it is");check(t.system(t.who[4]).find("Gda")==std::string::npos,"but not to Emily");
      gEnv.hour=19.5f;run(1.2f);check(t.system(t.who[4]).find("drugiej r")!=std::string::npos,"who hears it at second hand");gEnv.hour=12.5f;
      {const auto r0=t.rumours;t.rumour(h,"Franek wie, kto wynosił paczkę południową bramą.");check(t.rumours.size()==r0.size(),"what she confided is not spread");t.rumours.clear();}
      check(t.system(h).find("południow")!=std::string::npos && t.system(h).find("Franek")!=std::string::npos,"and trusts him with what he saw");
      {const auto w0=t.who;for(auto &p:t.who) p.met=p.trust=0,p.notes.clear(),p.last.clear();t.recall();check(t.rumours.size()==1 && t.rumours[0].heard.size()>3,"the rumours too");check(t.who[0].trust==1 && t.who[0].notes==w0[0].notes && t.who[0].last==w0[0].last,"also after the game was closed");}
      auto &e=t.who[4];go(e,2.f);say(.5f);for(int i=0;i<40 && t.turns.size()<2;i++) run(.1f);
      check(t.turns.size()==2 && t.turns[1].text.find('|')==std::string::npos && !t.turns[1].pl.empty(),"a foreigner gets Polish subtitles");snap("emily-rozmowa");t.end(false);
      go(h,2.f);game.in.hit[K_T]=game.in.down[K_T]=true;run(.1f);game.in.down[K_T]=false;for(int i=0;i<30 && t.turns.empty();i++) run(.1f);check(t.turns.size()==1 && !t.turns[0].me,"a tap gets a greeting");t.end(false);
      gEnv.hour=23;for(int i=0;i<60;i++) game.advance(DT,true);check(!t.here(h),"goes home in the evening");gEnv.hour=12.5f;
      t.sh->cfg.key="wrong";go(t.who[1],2.f);say(.5f);run(1.f);check(!t.waiting && gDash.tip.find("Klucz")!=std::string::npos,"a wrong key is explained");t.end(false);
      t.sh->cfg.key="";go(t.who[1],2.f);game.in.hit[K_T]=true;run(.2f);check(!t.caption.empty() && !t.in,"without a key he says hello and the microphone stays off");snap("bez-klucza");t.end(false);
      t.forget();check(!h.met && h.notes.empty() && !std::filesystem::exists("talk-test/people-memory.json"),"a new game: nobody knows him");
      TalkConfig x;x.base="http://example.com/v1";check(!x.safe(),"the key is never sent unencrypted");
      fprintf(stderr,"%d failed\n",bad);std::_Exit(bad!=0);
    }
    if(std::getenv("URBAN_BRIDGE")) {                        // Most Poniatowskiego on foot and by car, the stairs in its turrets, and the halls of the power station
      int bad=0;
      auto go=[&](vec3 t,float near_,int limit) {
        Input in{};in.down[K_UP]=true;int i=0;
        for(;i<limit && len(flat(t-hero.p))>near_;i++) {if(i%50==0) W.stream(hero.p,{},true);hero.look=norm(flat(t-hero.p));player.step(in,DT);W.stepDoors(hero.p,DT);}
        return len(flat(t-hero.p))<=near_;
      };
      auto put=[&](vec3 p) {W.stream(p,{},true);player.toFoot(p,0);for(int i=0;i<60;i++) player.step(Input{},DT);};
      Kit none;Kit::OsmTile tile{none,g,-9999,9999,-9999,9999,true};
      for(int lane=0;lane<4;lane++) {                               // both pavements and both roadways, from end to end of each part
        const float o=lane==0?-1:lane==1?1:lane==2?-6.8f:6.8f;
        for(int part=0;part<2;part++) {
          const float s0=part?g.ponB0+6:4,s1=part?g.pon.back().s-4:g.ponV1-4;
          auto at=[&](float s) {auto a=tile.axisAt(s);const float w=lane<2?o*(a.hw>12.6f?13.6f:10.6f):o*(s>g.ponV1-110 && !part?1.25f:1.f);return a.c+a.n*w;};
          put(at(s0)+vec3{0,.3f,0});float worst=0,where=0;bool ok=true;
          for(float s=s0+8;s<s1 && ok;s+=8) {ok=go(at(s),1.6f,700);const float dy=fabsf(hero.p.y-tile.axisAt(s).c.y);if(dy>worst) worst=dy,where=s;}
          fprintf(stderr,"lane %d part %d: %s, off the deck by %.2f m at %.0f, at %.0f %.1f %.0f\n",lane,part,ok?"walked":"STUCK",worst,where,hero.p.x,hero.p.y,hero.p.z);
          bad+=!ok || worst>.6f;
        }
      }
      for(auto &t:g.turrets) if(t.stairs) {
        put(t.way[0]+vec3{0,.3f,0});bool ok=true;const int n=int(t.way.size());for(int i=1;i<n;i++) {const bool k=go(t.way[i],.5f,3000);if(!k) fprintf(stderr,"  missed %d: %.1f %.1f %.1f, wanted %.1f %.1f %.1f\n",i,hero.p.x,hero.p.y,hero.p.z,t.way[i].x,t.way[i].y,t.way[i].z);ok=k && ok;}
        const float foot=hero.p.y;bool up=true;for(int i=n-1;i-->0;) up=go(t.way[i],.5f,3000) && up;
        fprintf(stderr,"stairs at %.0f %.0f: down %s to %.1f of %.1f, up %s to %.1f of %.1f\n",t.c.x,t.c.y,ok?"yes":"NO",foot,t.land,up?"yes":"NO",hero.p.y,t.way[0].y);
        bad+=!ok || !up || fabsf(foot-t.land)>.8f || fabsf(hero.p.y-t.way[0].y)>.5f;
      }
      {
        auto a=tile.axisAt(g.ponB0+8);const vec3 o=a.c-a.n*-6.8f+vec3{0,.4f,0};W.stream(o,{},true);player.toFoot(o,0);
        const int id=cars.spawn(VK_SEDAN,o,atan2f(a.d.z,a.d.x),VM_PARKED);player.enter(id);Input in{};in.down[K_UP]=true;float low=1e9f;
        for(int i=0;i<int(30/DT) && dot(cars.v[id].p-o,a.d)<460;i++) {if(i%30==0) W.stream(cars.v[id].p,{},true);const float s=g.ponB0+8+dot(cars.v[id].p-o,a.d)+18;auto b=tile.axisAt(std::min(s,g.pon.back().s));hero.look=norm(flat(b.c+b.n*6.8f-cars.v[id].p));player.step(in,DT);cars.step(DT);low=std::min(low,cars.v[id].p.y-tile.axisAt(s-18).c.y);}
        const float way=dot(cars.v[id].p-o,a.d);fprintf(stderr,"by car %.0f m, lowest %.2f\n",way,low);bad+=way<440 || low<-1;
        player.toFoot(o,0);
      }
      for(auto &b:g.houses) if(b.name.find("Elektrownia Powi")==0 && b.plan) {
        const auto &p=*b.plan;int in_=0;
        for(auto &e:p.entries) {                                    // through every door, 7 metres in
          const vec3 n{e.n.x,0,e.n.y},d{e.at.x,p.y+.2f,e.at.y};put(d+n*4.f+vec3{0,.4f,0});
          Input act{};act.hit[K_ACT]=true;go(d+n*1.1f,.35f,900);player.step(act,DT);for(int i=0;i<90;i++) {player.step(Input{},DT);W.stepDoors(hero.p,DT);}
          const bool ok=go(d-n*4.f,.8f,1500);in_+=ok;fprintf(stderr,"door %.0f %.0f: %s\n",e.at.x,e.at.y,ok?"in":"NO");
        }
        bad+=in_!=int(p.entries.size());
        for(auto &f:p.flights) {
          const vec3 dd{f.d.x,0,f.d.y},o{f.at.x,p.y+f.level*p.f+.3f,f.at.y};put(o+dd*1.f);const bool ok=go(o+dd*(3.8f+f.run),.6f,2500);
          fprintf(stderr,"flight %d: %s, %.1f\n",f.level,ok && fabsf(hero.p.y-p.y-(f.level+1)*p.f)<.4f?"up":"NO",hero.p.y-p.y);bad+=!ok;
        }
        const vec3 r{4.54f,b.y+b.h+.5f,-34.3f};put(r);fprintf(stderr,"terrace at %.2f, wanted %.2f\n",hero.p.y,b.y+b.h);bad+=fabsf(hero.p.y-b.y-b.h)>.3f;
      }
      fprintf(stderr,"Bridge and power station: %d faults\n",bad);
      return bad!=0;
    }
    if(std::getenv("URBAN_HOUSES")) {                       // go through the houses with the ordinary controls
      int good=0,bad=0,all=0,flatDoors=0,flatOk=0;
      const auto began=SDL_GetTicks();
      auto press=[&] {
        Input in{};in.hit[K_ACT]=true;player.step(in,DT);
        for(int i=0;i<80;i++) {player.step(Input{},DT);W.stepDoors(hero.p,DT);}
      };
      auto go=[&](vec3 t,int limit=1700) {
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
        const bool blocked=!go(door-n*1.3f,400);
        need(blocked,"closed door does not block");
        go(door+n*1.05f);hero.look=n*-1.f;press();
        need(go(door-n*1.3f),"entrance");
        if(fail.empty() && p.stairs) {
          const vec3 d{p.sd.x,0,p.sd.y},r{p.sr.x,0,p.sr.y},s0{p.s0.x,p.y,p.s0.y};
          const vec3 mouth=s0-d*.9f;
          const vec3 by{p.lift?p.lr.x*.73f:0,0,p.lift?p.lr.y*.73f:0};   // round the shaft of the lift
          need(go(door-n*1.3f+by) && go(door+by+d*dot(mouth-door,d)),"hall");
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
                go(mouth+r*2.1f);go(front,3400);hero.look=x;
                press();
                if(go(c+x*.8f)) flatOk++;else if(flatDoors-flatOk<6) fprintf(stderr,"flat door %s storey %d stays at %.2f %.2f, door %.2f %.2f\n",b.id.c_str(),f+1,hero.p.x,hero.p.z,c.x,c.z);
                go(c-x*.8f);go(mouth+r*2.1f,3400);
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
          need(go(s+d*(3.7f+q.run),3400) && go(s+d*(3.7f+q.run)+t*(q.w*.5f+1.5f)),"flight");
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
        if(gMap.road[l.road].kind!=RK_BRIDGE) for(vec3 q:l.p) if(fabsf(q.y-g.land(q.x,q.z,q.y))>.3f) {floating++;break;}
      }
      for(auto &l:life.net.link) if(l.rev<0) lost++;
        for(size_t k=0;k<gMap.lane.size();k++) for(size_t m=0;m+1<gMap.lane[k].p.size();m++) {
          const vec3 u=gMap.lane[k].p[m],w=gMap.lane[k].p[m+1];const float run=len(flat(w-u));
          if(run>.5f && fabsf(w.y-u.y)>.15f*run+.05f) fprintf(stderr,"Steep lane %d: %.1f %.2f %.1f to %.1f %.2f %.1f\n",int(k),u.x,u.y,u.z,w.x,w.y,w.z);
        }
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
            bareView=true;for(int i=0;i<3;i++) game.draw(v,DT,0,960,540,1);
            glFinish();auto t0=SDL_GetPerformanceCounter();
            for(int i=0;i<10;i++) game.draw(v,DT,0,960,540,1),glFinish();
            fprintf(stderr,"  view %d: %.1f ms\n",j,100.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency());
            bareView=false;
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
    if(auto rail=std::getenv("URBAN_RAIL")) {               // even streets, the tunnel and the railway
      const int part=atoi(rail);int bad=0;
      auto check=[&](bool ok,const std::string &what) {if(!ok) bad++;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",what.c_str());};
      auto num=[](float v) {char s[24];snprintf(s,24,"%.2f",v);return std::string(s);};
      auto go=[&](vec3 t,int limit=2500) {
        Input in{};in.down[K_UP]=true;
        for(int i=0;i<limit && len(flat(t-hero.p))>.35f;i++) {gTime+=DT;hero.look=norm(flat(t-hero.p));player.step(in,DT);if(i%40==0) W.stream(hero.p,{},true);}
        return len(flat(t-hero.p))<=.4f;
      };
      auto still=[&](int n) {for(int i=0;i<n;i++) {gTime+=DT;player.step(Input{},DT);}};
      auto stand=[&](vec3 p) {W.stream(p,{},true);player.toFoot(p+vec3{0,.1f,0},0);still(30);};
      if(part==0) {
        std::vector<float> bend;float low=1e9f;vec2 at;
        for(auto &r:g.roads) if(r.kind=="road") for(size_t i=0;i+1<r.p.size();i++) {
          const float L=len(r.p[i+1]-r.p[i]);const vec2 d=norm(r.p[i+1]-r.p[i]);
          for(float s=2;s<L-2;s+=2) {const vec2 c=r.p[i]+d*s,a=c-d*2,b=c+d*2;bend.push_back(fabsf(g.at(a.x,a.y)+g.at(b.x,b.y)-2*g.at(c.x,c.y)));}
        }
        std::sort(bend.begin(),bend.end());
        fprintf(stderr,"Bumps of the streets over 4 m: median %.3f, 99 %% %.3f, worst %.3f m\n",bend[bend.size()/2],bend[bend.size()*99/100],bend.back());
        check(bend[bend.size()*99/100]<.09f,"streets are even");
        for(auto &r:g.roads) if(r.kind=="road") for(size_t i=0;i+1<r.p.size();i++) {
          const float L=len(r.p[i+1]-r.p[i]);
          for(float s=0;s<L;s+=2) {
            const vec2 c=r.p[i]+(r.p[i+1]-r.p[i])*(s/L);float y;
            for(auto &t:g.tracks) for(int j=30;j+1<int(t.p.p.size());j++) if(fabsf(t.p.p[j].p.x-c.x)<9 && fabsf(t.p.p[j].p.z-c.y)<9 && t.p.in(j,c.x,c.y,&y)) if(y-1.1f-g.at(c.x,c.y)<low) low=y-1.1f-g.at(c.x,c.y),at=c;
          }
        }
        check(low>4.5f,"least room under the railway "+num(low)+" m at "+num(at.x)+" "+num(at.y));
        for(size_t n=0;n<g.strips.size();n++) if(g.strips[n].kind=="stop") {                      // down one flight of stairs, along the stop and up the other
          const OsmWorld::Strip *s[2]={&g.strips[n+1],&g.strips[n+2]};
          for(int k=0;k<2;k++) {
            const vec3 a=s[k]->p[1].p,b=s[k]->p[0].p,c=s[1-k]->p[0].p,d=s[1-k]->p[1].p;
            const vec3 start=a+norm(flat(a-b))*1.5f;
            stand({start.x,g.at(start.x,start.z),start.z});const float y0=hero.p.y;
            const bool down=go(b);const float y1=hero.p.y;const bool on=go(c);const float y2=hero.p.y;const bool up=go(d+norm(flat(d-c))*1.2f);
            check(down && on && up && fabsf(y1-b.y)<.2f && fabsf(y2-c.y)<.2f && hero.p.y>b.y+4,"stop "+std::to_string(n)+": stairs from "+num(y0)+" to "+num(y1)+", "+num(y2)+" and up to "+num(hero.p.y)+" at "+num(hero.p.x)+" "+num(hero.p.z));
          }
        }
        for(size_t n=0;n<g.strips.size();n++) if(g.strips[n].kind=="road" && !g.strips[n].open) for(int kind:{0,1}) {     // through the tunnel by car and on foot
          auto &p=g.strips[n].p;const vec3 d=norm(flat(p[1].p-p[0].p));vec3 a=p[0].p-d*26.f;a.y=g.at(a.x,a.z)+.4f;
          W.stream(a,{},true);
          if(!kind) {const int id=cars.spawn(VK_SEDAN,a,atan2f(d.z,d.x));player.toFoot(a+vec3{0,0,4},0);player.enter(id);hero.veh=id;cars.v[id].driver=DR_PLAYER;player.mode(PM_CAR);}
          else stand(a);
          float deep=1e9f,off=0;size_t j=0;int steps=0;const vec3 e=p.back().p+norm(flat(p.back().p-p[p.size()-2].p))*22.f;
          for(;steps<int((kind?170:75)/DT) && j<=p.size();steps++) {
            const vec3 t=j<p.size()?p[j].p:e,me=hero.p;
            if(len(flat(t-me))<(kind?1.f:7.f)) {j++;continue;}
            Input in{};in.down[K_UP]=true;in.down[K_SPRINT]=true;hero.stamina=1;hero.look=norm(flat(t-me));gTime+=DT;
            if(!kind && len(cars.v[hero.veh].v)>16) in.down[K_UP]=false;
            if(!kind) cars.step(DT);
            player.step(in,DT);if(steps%30==0) W.stream(hero.p,{},true);
            deep=std::min(deep,hero.p.y);
            if(!kind && steps%1200==0) {auto &c=cars.v[hero.veh];fprintf(stderr,"    car %.0f s at %.1f %.2f %.1f speed %.1f gas %.2f brake %.2f steer %.2f hand %d contacts %d%d%d%d up %.2f mode %d damage %.2f\n",steps*DT,c.p.x,c.p.y,c.p.z,len(c.v),c.in.thr,c.in.brk,c.in.steer,int(c.in.hand),c.contact[0],c.contact[1],c.contact[2],c.contact[3],c.up().y,int(c.mode),c.health);}
          }
          check(j>p.size(),std::string(kind?"on foot":"by car")+" through tunnel "+std::to_string(n)+": "+std::to_string(j)+" of "+std::to_string(p.size()+1)+" points in "+num(steps*DT)+" s, lowest "+num(deep)+", at "+num(hero.p.x)+" "+num(hero.p.y)+" "+num(hero.p.z));
          if(j<=p.size()) for(int i:W.list(hero.p,3)) {const Solid &o=W.sol[i];if(o.y0<hero.p.y+2 && std::max(o.ya,o.yb)>hero.p.y+.4f) fprintf(stderr,"    near: type %d surf %d at %.1f %.1f half %.2f %.2f, %.1f to %.1f, prop %d\n",int(o.t),int(o.surf),o.cx,o.cz,o.hx,o.hz,o.y0,o.ya,o.prop);}
          (void)off;if(!kind) {const int id=hero.veh;player.toFoot(hero.p,0);if(id>=0) cars.v[id].driver=DR_NONE;}
        }
      }
      if(part==1) {
        gTime=400;trains.plan();
        check(trains.track.size()==4,"four tracks");
        std::map<std::string,int> halts;
        for(float t=400;t<900;t+=.5f) trains.each(t,[&](const Trains::Train &a) {if(a.door>.99f) {halts[g.platforms[a.stand].name+std::to_string(a.t->k)]++;}});
        for(auto &h:halts) fprintf(stderr,"  %s open doors for %.0f s of 500\n",h.first.c_str(),h.second*.5f);
        check(halts.size()==4,"suburban trains stop at both stations in both directions");
        for(size_t i=0;i<g.platforms.size();i++) {
          auto &f=g.platforms[i];const auto &q=f.p.p[f.p.p.size()/2];const vec2 c=(q.l+q.r)*.5f;
          bool more=false;const Trains::Track *t=nullptr;for(auto &a:trains.track) if(a.k==f.track) t=&a;
          for(size_t h=0;h<t->halt.size();h++) if(t->halt[h].stand==int(i)) more=h+1<t->halt.size();
          stand({c.x,q.p.y,c.y});
          check(fabsf(hero.p.y-q.p.y)<.1f,"standing on the platform "+f.name);
          // wait for a train and get on through the nearest door
          bool on=false;
          for(int n=0;n<int(260/DT) && !on;n++) {
            Input in{};gTime+=DT;
            trains.each(gTime,[&](const Trains::Train &a) {
              if(a.t->k!=f.track || a.stand!=int(i) || a.door<.9f) return;
              vec3 best;float l=1e9f;
              for(int c=0;c<a.t->cars();c++) for(float d:{-5.f,5.f}) {const vec3 w=xform(a.car(c),{d,.8f,0});if(len(w-hero.p)<l) l=len(w-hero.p),best=w;}
              in.down[K_UP]=true;hero.look=norm(flat(best-hero.p));
            });
            player.step(in,DT);on=trains.ride.on;
          }
          check(on,"boarded at "+f.name+" track "+std::to_string(f.track));
          if(!on) continue;
          const float t0=gTime;vec3 from=hero.p;int left=int(i);bool off=false;float fast=0;
          for(int n=0;n<int(260/DT) && !off;n++) {
            Input in{};gTime+=DT;
            const auto a=trains.make(trains.track[trains.ride.track],trains.ride.n,gTime);fast=std::max(fast,fabsf(a.v));
            if(a.stand<0) left=-1;
            const float x=trains.ride.u-(floorf(trains.ride.u/Trains::UNIT)+.5f)*Trains::UNIT;
            vec3 X;trains.seat(gTime,&X);const vec3 Z{-X.z,0,X.x};
            const float want=x>0?5.f:-5.f;vec3 dir{0,0,0};
            if(a.stand>=0 && left<0 && a.door>.95f) {if(fabsf(x-want)>.25f) dir=X*(-(want-x)*a.t->dir());else dir=Z*float(g.platforms[a.stand].side);}
            else if(left==int(i) || a.stand<0) {if(fabsf(trains.ride.v)>.3f) dir=Z*(trains.ride.v>0?-1.f:1.f);}
            if(len(dir)>.01f) {in.down[K_UP]=true;hero.look=norm(dir);}
            player.step(in,DT);if(n%60==0) W.stream(hero.p,{},true);off=!trains.ride.on;
          }
          still(20);
          std::string where="nowhere";for(auto &p:g.platforms) for(int j=0;j+1<int(p.p.p.size());j++) if(p.p.in(j,hero.p.x,hero.p.z)) where=p.name;
          check(off && (more?where!=f.name && where!="nowhere":where!="nowhere"),"rode "+num(len(hero.p-from))+" m in "+num(gTime-t0)+" s, top speed "+num(fast*3.6f)+" km/h, got off at "+where+" height "+num(hero.p.y));
        }
        const auto &t=trains.track[0];const float mid=t.L*.5f;vec3 p=t.at(mid);                    // standing on the line
        stand(p);bool hit=false;
        for(int n=0;n<int(320/DT) && !hit;n++) {gTime+=DT;player.step(Input{},DT);hit=hero.mode==PM_RAGDOLL;}
        check(hit,"a train knocks down whoever stands on the track");
        for(auto &e:g.stairs) {
          stand(e.b+norm(flat(e.b-e.a))*1.f);hero.mode=PM_FOOT;const bool up=go(e.a+norm(flat(e.a-e.b))*.8f);
          check(up && fabsf(hero.p.y-e.a.y)<.35f,"stairs to a platform or roof: up to "+num(hero.p.y)+" of "+num(e.a.y));
          if(!up) {fprintf(stderr,"    at %.2f %.2f, top %.2f %.2f\n",hero.p.x,hero.p.z,e.a.x,e.a.z);for(int i:W.list(hero.p,.9f)) {const Solid &o=W.sol[i];if(o.y0<hero.p.y+1.6f && std::max(o.ya,o.yb)>hero.p.y+.3f) fprintf(stderr,"    near: type %d surf %d at %.1f %.1f half %.2f %.2f, %.1f to %.1f\n",int(o.t),int(o.surf),o.cx,o.cz,o.hx,o.hz,o.y0,o.ya);}}
        }
      }
      if(part==2) if(auto preview=std::getenv("URBAN_PREVIEW")) {
        auto view=[&](const char *name,vec3 eye,vec3 at) {
          W.stream(eye,{},true);View v;v.eye=eye;v.at=v.keep=at;
          bareView=true;for(int i=0;i<3;i++) game.draw(v,DT,0,640,360,1);bareView=false;
          std::vector<unsigned char> shot(640*360*4),flip(shot.size());glReadPixels(0,0,640,360,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());
          for(int y=0;y<360;y++) memcpy(&flip[640*4*y],&shot[640*4*(359-y)],640*4);
          auto s=SDL_CreateSurfaceFrom(640,360,SDL_PIXELFORMAT_RGBA32,flip.data(),640*4);SDL_SaveBMP(s,(std::string(preview)+name+".bmp").c_str());SDL_DestroySurface(s);
        };
        gEnv.hour=12;trains.plan();gTime=400;
        auto wait=[&](int stand) {for(float t=400;t<900;t+=.5f) {bool ok=false;trains.each(t,[&](const Trains::Train &a) {ok|=a.stand==stand && a.door>.99f;});if(ok) {gTime=t+3;return;}}};
        const OsmWorld::Strip *tube=nullptr,*stop=nullptr;for(auto &s:g.strips) {if(s.kind=="road" && !s.open && !tube) tube=&s;if(s.kind=="stop" && !stop) stop=&s;}
        const vec3 up{0,1.7f,0};
        auto &q=tube->p;const vec3 d=norm(flat(q[1].p-q[0].p)),d2=norm(flat(q.back().p-q[q.size()-2].p));
        view("portal",q[0].p-d*30.f+vec3{0,3,0},q[0].p+up);view("portal2",q.back().p+d2*30.f+vec3{0,3,0},q.back().p+up);
        view("inside",q[6].p+up,q[14].p+up);
        const auto &m=stop->p[1],&e=stop->p[6];view("stop",vec3{(m.l.x+m.r.x)/2,m.p.y+1.7f,(m.l.y+m.r.y)/2},vec3{(e.l.x+e.r.x)/2,m.p.y+1.3f,(e.l.y+e.r.y)/2});
        const auto &s=*(stop+1);const vec3 a=s.p[1].p,b=s.p[0].p;view("stairs",a+norm(flat(a-b))*5.f+vec3{2,2.2f,1},b+vec3{0,3,0});
        for(size_t i=0;i<g.platforms.size();i+=2) {
          auto &f=g.platforms[i];const int n=int(f.p.p.size());wait(int(i));const auto &u=f.p.p[n/5],&v=f.p.p[n*4/5];
          const vec3 x{(u.l.x+u.r.x)/2,u.p.y+1.75f,(u.l.y+u.r.y)/2},y{(v.l.x+v.r.x)/2,v.p.y+1.2f,(v.l.y+v.r.y)/2};
          view(("platform"+std::to_string(i)).c_str(),x,y);view(("station"+std::to_string(i)).c_str(),x+vec3{-34,22,34}*1.f,y);
          trains.each(gTime,[&](const Trains::Train &t) {if(t.stand==int(i)) {const mat4 c=t.car(1);view(("cabin"+std::to_string(i)).c_str(),xform(c,{-4.5f,2.4f,0}),xform(c,{5,2.0f,.3f}));view(("train"+std::to_string(i)).c_str(),xform(c,{-6,2.4f,f.side*8.f}),xform(c,{4,1.8f,0}));}});
        }
        gTime=470;view("river",{560,24,420},{700,15,170});view("viaduct",{470,4+g.at(470,470),470},{425,15,415});view("street",{170,1.8f+g.at(170,745),745},{150,14,690});view("solec",{300,30,660},{150,12,690});view("above",{1100,120,-140},{1100,10,-420});view("mouth",{-20,24,790},{-90,18,840});
      }
      fprintf(stderr,"Railway part %d: %d failures\n",part,bad);
      return bad>0;
    }
    if(std::getenv("URBAN_VIEWS_ONLY")) return 0;
    float snapHour=12;
    auto snap=[&](const std::string &name,vec3 eye,vec3 at) {   // a picture of the world as it is now, people and moving parts included
      auto preview=std::getenv("URBAN_SNAP");if(!preview) return;
      View v;v.eye=eye;v.at=v.keep=at;
      gEnv.hour=snapHour;game.mode=Game::PLAY;player.pose(DT);
      {Snap c;c.hour=snapHour;player.write(c);cars.write(c);life.write(c);game.shown=c;}
      for(int i=0;i<(name.find("mall-shop")==0 || name.find("shop-")==0 ? 70 : 3);i++) game.draw(v,DT,0,960,540,1);
      std::vector<unsigned char> px(960*540*4),flip(px.size());
      glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
      for(int y=0;y<540;y++) memcpy(&flip[960*4*y],&px[960*4*(539-y)],960*4);
      auto surface=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,flip.data(),960*4);
      SDL_SaveBMP(surface,(std::string(preview)+name+".bmp").c_str());SDL_DestroySurface(surface);
    };
    if(auto part=std::getenv("URBAN_LIFTS")) {              // call the lift, ride up and down and step out, with the ordinary controls
      const int every=std::getenv("URBAN_EVERY")?atoi(std::getenv("URBAN_EVERY")):10;
      int seen=0,all=0,good=0,high=0,without=0;
      for(auto &b:g.houses) if(b.plan) {high+=b.plan->n>=OsmWorld::LIFT_FROM && b.plan->kind=="house";without+=b.plan->n>=OsmWorld::LIFT_FROM && b.plan->kind=="house" && !b.plan->lift;if(b.plan->lift) assert(b.plan->n>=OsmWorld::LIFT_FROM);}
      const auto began=SDL_GetTicks();int shots=0;
      for(auto &b:g.houses) {
        if(!b.plan || !b.plan->lift || (++seen+atoi(part))%every || SDL_GetTicks()-began>450000) continue;
        const auto &p=*b.plan;all++;
        const vec3 o{p.lo.x,p.y,p.lo.y},d{p.ld.x,0,p.ld.y},r{p.lr.x,0,p.lr.y};
        W.stream(o,{},true);
        std::string fail;auto need=[&](bool ok,const std::string &what) {if(!ok && fail.empty()) fail=what;return ok;};
        auto step=[&](const Input &in) {gTime+=DT;player.step(in,DT);W.stepDoors(hero.p,DT);hero.p.y+=W.stepLifts(hero.p,DT);};
        auto go=[&](vec3 t,int limit=900) {Input in{};in.down[K_UP]=true;for(int i=0;i<limit && len(flat(t-hero.p))>.12f;i++) {hero.look=norm(flat(t-hero.p));step(in);}return len(flat(t-hero.p))<.2f;};
        auto rest=[&](float s) {Input in{};for(int i=0;i<int(s/DT);i++) step(in);};
        auto press=[&](vec3 look) {hero.look=norm(look);Input in{};in.hit[K_ACT]=true;step(in);};
        const vec3 front=o+r*.76f-d*.8f,cab=o+r*.74f+d*.86f;
        LiftCab *l=nullptr;for(Tile *t:W.houseTile) if(t->state==Tile::LIVE) for(auto &q:t->lifts) if(len(flat(q.o-o))<.1f) l=&q;
        if(!need(l,"no lift")) {fprintf(stderr,"%s: no lift\n",b.id.c_str());continue;}
        hero.mode=PM_FOOT;hero.veh=-1;hero.hp=1;player.toFoot(front,0);rest(.2f);
        need(fabsf(hero.p.y-p.y)<.1f,"stands in the corridor");
        if(shots<2) {snap("lift-shut"+std::to_string(shots),front-d*.55f+r*.9f+vec3{0,1.6f,0},o+r*.76f+vec3{0,1.25f,0});}
        press(d);rest(1);
        if(shots<2) snap("lift-open"+std::to_string(shots),front-d*.5f-r*.5f+vec3{0,1.6f,0},cab+vec3{0,1.1f,0});
        need(go(cab),"into the cab");
        if(shots<2) snap("lift-cab"+std::to_string(shots),cab-d*.5f-r*.35f+vec3{0,1.75f,0},cab+d*.6f+r*.4f+vec3{0,1.4f,0});
        const int to=1+int((seen*7)%(p.n-1));
        for(int i=0;i<to;i++) {press(d);rest(.1f);}
        need(l->pick==to,"choice of storey");
        float drift=0;for(int i=0;i<int(60/DT) && !(l->at==to && l->rests() && l->open>=1);i++) {step(Input{});if(l->v>0) drift=std::max(drift,fabsf(hero.p.y-l->y));}
        need(drift<.06f,"stays on the floor of the cab, off by "+std::to_string(drift));
        const vec3 F{0,to*p.f,0};
        need(fabsf(hero.p.y-(p.y+to*p.f))<.06f,"height upstairs");
        hero.look=d*-1.f;need(go(front+F),"out of the cab upstairs");need(fabsf(hero.p.y-(p.y+to*p.f))<.06f,"corridor upstairs");
        if(shots<2) snap("lift-up"+std::to_string(shots),front+F-d*.55f+r*.9f+vec3{0,1.6f,0},o+F+r*.76f+vec3{0,1.25f,0});
        rest(9);need(l->open<=0,"doors close behind him");
        press(d);rest(1.2f);need(go(cab+F),"in again");
        press(d*.5f+vec3{0,-1,0});for(int i=0;i<int(40/DT) && !(l->rests() && l->at==to-1 && l->open>=1);i++) step(Input{});
        need(l->at==to-1 && fabsf(hero.p.y-(p.y+(to-1)*p.f))<.06f,"one storey down");
        need(go(front+vec3{0,(to-1)*p.f,0}),"out below");
        player.toFoot(front+F+vec3{0,.05f,0},0);rest(.2f);need(!go(cab+F,250),"doors without a cab behind them stay shut");go(front+F);
        press(d);for(int i=0;i<int(20/DT) && !(l->rests() && l->at==to && l->open>=1);i++) step(Input{});need(l->at==to && go(cab+F),"called from upstairs");
        // the hall beside the shaft stays open, and the stairs too
        player.toFoot(o+r*2.1f-d*.9f+vec3{0,.05f,0},0);need(go(o+r*2.13f+d*3.2f),"past the shaft to the entrance");
        shots++;
        if(fail.empty()) good++;else fprintf(stderr,"%s (%d storeys of %.2f): %s; at %.2f %.2f %.2f, q %.2f t %.2f\n",b.id.c_str(),p.n,p.f,fail.c_str(),hero.p.x,hero.p.y-p.y,hero.p.z,l->in(hero.p).x,l->in(hero.p).y);
      }
      fprintf(stderr,"Lifts: %d high houses, %d of them without one; %d of %d ridden without fault\n",high,without,good,all);
      return good<all;
    }
    if(auto part=std::getenv("URBAN_SHOPS")) {              // every kind of shop: look, take, pay, walk out without paying; the shopping centre; thieves
      int bad=0;const int which=atoi(part);
      auto check=[&](bool ok,const std::string &what) {if(!ok) bad++;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",what.c_str());};
      auto step=[&](const Input &k) {gTime+=DT;gEvents.flip();player.step(shopping.before(k,DT),DT);W.stepDoors(hero.p,DT);life.step(DT,hero.p,hero.v,false);police.step(DT);shopping.after(DT);};
      auto rest=[&](float t) {for(int i=0;i<int(t/DT);i++) step(Input{});};
      auto go=[&](vec3 t,int limit=2200,float near_=.3f) {Input in{};in.down[K_UP]=true;for(int i=0;i<limit && len(flat(t-hero.p))>near_;i++) {hero.look=norm(flat(t-hero.p));step(in);}return len(flat(t-hero.p))<=near_+.1f;};
      auto aim=[&](const ShopItem &q,bool click) {
        const vec3 c=q.p+vec3{0,GOODS[q.good].h.y,0};player.camEye=hero.p+vec3{0,1.6f,0};hero.look=norm(c-player.camEye);
        Input k{};k.down[K_AIM]=true;k.hit[K_FIRE]=k.down[K_FIRE]=click;step(k);
      };
      auto shops=[&](std::vector<ShopPlace*> &v) {v.clear();for(Tile *t:W.houseTile) if(t->state==Tile::LIVE) for(auto &q:t->stores) v.push_back(&q);};
      std::vector<ShopPlace*> all;
      if(which==9) {                                        // pictures only: bakery, sports, clothes, grocer
        for(int kind:{int(SH_BAKER),int(SH_SPORT),int(SH_CLOTHES),int(SH_GROCER)}) for(auto &b:g.houses) {
          if(!b.plan || b.plan->shop!=kind) continue;
          const auto &p=*b.plan;const auto &e=p.entries[0];const vec3 door{e.at.x,p.y,e.at.y};vec3 a=door+vec3{e.n.x,0,e.n.y}*3.f;W.stream(a,{},true);a.y=g.at(a.x,a.z)+.1f;player.toFoot(a,0);life.reset();rest(.2f);shops(all);
          ShopPlace *q=nullptr;for(auto *o:all) if(len(flat(o->door()-door))<.6f) q=o;
          if(!q || q->X*q->Z<24) continue;
          hero.p=q->at(q->X-1.5f,q->doorZ,.05f);snap("shop-"+std::to_string(kind),q->at(q->X-.5f,clampf(-q->side*(q->Z-.6f),-q->Z+.5f,q->Z-.5f),2.0f),q->at(-q->X*.45f,q->side*q->Z*.2f,.6f));break;
        }
        return 0;
      }
      if(which==0) {
        int kinds[SH_N]={},n=0,small=0;for(auto &b:g.houses) if(b.plan && b.plan->shop>=0) kinds[b.plan->shop]++,n++;
        std::string s;for(int k:kinds) s+=" "+std::to_string(k);fprintf(stderr,"Street shops: %d, by kind%s\n",n,s.c_str());check(n>120,"enough shops on the streets");
        int seen[SH_N]={},tried=0,entered=0,bought=0,alarms=0,reach=0;
        for(auto &b:g.houses) {
          if(!b.plan || b.plan->shop<0 || seen[b.plan->shop]>=2) continue;
          const auto &p=*b.plan;const auto &e=p.entries[0];const vec3 n0{e.n.x,0,e.n.y},door{e.at.x,p.y,e.at.y};
          seen[p.shop]++;tried++;
          vec3 a=door+n0*std::max(2.2f,e.drop*2.1f+1.f);W.stream(a,{},true);a.y=g.at(a.x,a.z)+.1f;
          shopping.reset();satchel=Satchel();hero.heat=0;hero.cash=500;hero.hp=1;hero.mode=PM_FOOT;player.toFoot(a,0);life.reset();rest(.3f);shops(all);
          ShopPlace *q=nullptr;for(auto *o:all) if(len(flat(o->door()-door))<.6f) q=o;
          if(!q) {check(false,b.id+" has no shop inside");continue;}
          const vec3 c=q->c;
          if(seen[p.shop]==1) snap("street-"+std::to_string(p.shop),door+n0*7.f+vec3{n0.z*2.5f,1.9f,-n0.x*2.5f},door+vec3{0,2,0});
          go(door+n0*1.05f);hero.look=n0*-1.f;{Input k{};k.hit[K_ACT]=true;step(k);}rest(.7f);
          bool ok=go(door-n0*1.35f);
          if(!ok) {fprintf(stderr,"  %s kind %d: not in, at %.2f %.2f of %.2f %.2f\n",b.id.c_str(),p.shop,q->in(hero.p).x,q->in(hero.p).y,q->X,q->Z);continue;}
          entered++;
          const vec3 in0=q->at(q->X-2.4f,clampf(q->doorZ,-q->Z+1.2f,q->Z-1.2f));go(in0,900);rest(.5f);
          q=Shopping::find(c);
          if(seen[p.shop]==1) {vec3 eye=q->at(q->X-.5f,clampf(-q->side*(q->Z-.6f),-q->Z+.5f,q->Z-.5f),1.75f);hero.p.y-=30;snap("shop-"+std::to_string(p.shop),eye,q->at(-q->X*.55f,q->side*q->Z*.25f,.9f));hero.p.y+=30;}
          if(p.shop==SH_SPORT || p.shop==SH_CLOTHES) {               // a backpack is there and can be bought
            bool have=false;int packs=0;for(size_t i=0;i<q->item.size() && !have;i++) if(GOODS[q->item[i].good].shape==GS_PACK) {
              packs++;const ShopItem it=q->item[i];if(seen[p.shop]==1 && packs==1) snap("packs-"+std::to_string(p.shop),it.p+yawDir(it.yaw)*1.5f+vec3{0,.5f,0},it.p+vec3{0,.2f,0});
              for(float dd:{.7f,1.f,1.3f}) {const vec3 w=vec3{it.p.x,q->c.y+.02f,it.p.z}+yawDir(it.yaw)*dd;if(!Player::roomAt(w)) {continue;}player.toFoot(w,0);rest(.05f);q=Shopping::find(c);aim(it,true);if(shopping.bag.empty() || GOODS[shopping.bag[0].good].shape!=GS_PACK) fprintf(stderr,"  at %.1f: %s, he is %.2f from there, in shop %d\n",dd,shopping.bag.empty()?"nothing":GOODS[shopping.bag[0].good].name,len(hero.p-w),shopping.in!=nullptr);if(!shopping.bag.empty()) {have=GOODS[shopping.bag[0].good].shape==GS_PACK;break;}}
            }
            for(int tr=0;tr<200 && !have && shopping.bag.empty();tr++) {   // or from wherever a customer can stand
              const vec3 w=shopping.spot(*q);if(w.y<-900) continue;
              for(size_t i=0;i<q->item.size() && !have;i++) if(GOODS[q->item[i].good].shape==GS_PACK && len(q->item[i].p-w-vec3{0,1.1f,0})<2.2f) {const ShopItem it=q->item[i];player.toFoot(w,0);rest(.05f);q=Shopping::find(c);aim(it,true);have=!shopping.bag.empty() && GOODS[shopping.bag[0].good].shape==GS_PACK;if(have) fprintf(stderr,"  taken from %.2f m\n",len(flat(it.p-w)));break;}
            }
            if(have) {player.toFoot(q->till+vec3{0,.02f,0},0);rest(.1f);Input k{};k.hit[K_ACT]=true;hero.look=norm(flat(q->clerk-hero.p));step(k);}
            check(have && satchel.pack>0 && shopping.bag.empty(),b.id+": a backpack bought in the shop, "+std::to_string(packs)+" looked at");if(!shopping.bag.empty()) shopping.bag.clear();q=Shopping::find(c);
          }
          // two things within reach, from wherever he can stand
          int got=0;
          Rng rr(int(a.x));
          for(int tr=0;tr<60 && got<2;tr++) {                        // stands where a customer could stand
            const vec3 w=shopping.spot(*q);if(w.y<-900) continue;player.toFoot(w,0);rest(.05f);q=Shopping::find(c);
            int best=-1;float bd=2.f;for(size_t i=0;i<q->item.size();i++) if(!q->item[i].gone && GOODS[q->item[i].good].price<100) {const float d=len(q->item[i].p-(hero.p+vec3{0,1.1f,0}));if(d<bd) bd=d,best=int(i);}
            if(best<0) continue;
            const size_t had=shopping.bag.size();aim(q->item[best],false);
            if(shopping.target<0) continue;
            if(got==0 && seen[p.shop]==1) snap("aim-"+std::to_string(p.shop),player.camEye-hero.look*.4f+vec3{0,.1f,0},q->item[best].p);
            aim(q->item[best],true);got+=shopping.bag.size()>had;rest(.4f);
          }
          reach+=got==2;
          const long owe=shopping.owed(),cash=hero.cash;
          if(seen[p.shop]==1) {                                      // pays
            player.toFoot(q->till+vec3{0,.02f,0},0);rest(.1f);const bool at=Player::roomAt(hero.p);Input k{};k.hit[K_ACT]=true;hero.look=norm(flat(q->clerk-hero.p));step(k);
            const bool paid=shopping.bag.empty() && hero.cash==cash-owe && owe>0;bought+=paid;
            if(!paid) fprintf(stderr,"  %s kind %d: till %d, bag %d, owed %ld, cash %ld of %ld, at %.2f %.2f till %.2f %.2f\n",b.id.c_str(),p.shop,at,int(shopping.bag.size()),owe,hero.cash,cash,q->in(hero.p).x,q->in(hero.p).y,q->in(q->till).x,q->in(q->till).y);
          }
          player.toFoot(door-n0*1.25f,0);rest(.1f);
          if(W.useDoor(hero.p,n0,false)==1) {hero.look=n0;Input k{};k.hit[K_ACT]=true;step(k);rest(.6f);}
          go(door+n0*1.6f);rest(.1f);q=Shopping::find(c);
          const bool rang=q->alarm>0;
          if(seen[p.shop]==1) {if(rang) fprintf(stderr,"  %s: alarm after paying\n",b.id.c_str()),bad++;}
          else {alarms+=rang && hero.heat>.5f;if(!rang) fprintf(stderr,"  %s kind %d: no alarm, bag %d, at %.2f %.2f door %.2f\n",b.id.c_str(),p.shop,int(shopping.bag.size()),q->in(hero.p).x,q->in(hero.p).y,q->doorX);}
          small+=int(q->item.size());
        }
        fprintf(stderr,"Shops: %d tried, %d entered, %d with two things in the bag, %d paid, %d alarms; %d goods on average\n",tried,entered,reach,bought,alarms,small/std::max(1,entered));
        check(entered>=tried-1,"shops can be entered");check(bought>=9,"paying works in every kind");check(alarms>=8,"the alarm goes off");
      }
      if(which==1) {
        const auto &b=g.houses[g.stadium];check(b.plan!=nullptr,"the stadium is open");const auto &p=*b.plan;
        for(auto &e:p.entries) fprintf(stderr,"  entrance %.1f %.1f, drop %.2f\n",e.at.x,e.at.y,e.drop);
        const vec3 A{p.entries[0].at.x,p.y,p.entries[0].at.y},B{p.entries[1].at.x,p.y,p.entries[1].at.y},n{p.entries[0].n.x,0,p.entries[0].n.y},u=norm(B-A),v{-u.z,0,u.x},m=(A+B)*.5f;
        const float dr=p.entries[0].drop;vec3 o=A+n*(dr*2.6f+7.f);W.stream(o,{},true);o.y=g.at(o.x,o.z)+.1f;player.toFoot(o,0);life.reset();rest(.5f);
        snap("mall-gate",A+n*24.f+v*7.f+vec3{0,2.2f,0},A+vec3{0,4,0});snap("mall-far",A+n*75.f+vec3{0,10,0},A+vec3{0,12,0});
        for(int i=0;i<4;i++) {go(A+n*(6.f-i*2.5f),1200);fprintf(stderr,"  %.1f m from the door: height %.2f, land %.2f\n",dot(hero.p-A,n),hero.p.y-p.y,g.at(hero.p.x,hero.p.z)-p.y);}
        {const bool in_=go(A-n*3.f,4000);check(in_ && fabsf(hero.p.y-p.y)<.1f,"in by the first entrance, at height "+std::to_string(hero.p.y-p.y));}
        rest(4);
        snap("mall-arcade",A+u*16.f+v*2.f+vec3{0,2,0},m+vec3{0,1.6f,0});
        auto run=[&](vec3 t) {Input in{};in.down[K_UP]=in.down[K_SPRINT]=true;for(int i=0;i<int(80/DT) && len(flat(t-hero.p))>1;i++) {hero.stamina=1;hero.look=norm(flat(t-hero.p));step(in);if(i%30==0) W.stream(hero.p,{},true);}return len(flat(t-hero.p))<=1.2f;};
        check(run(m-u*24.f+v*2.f),"along the arcade to the hall");W.stream(hero.p,{},true);rest(1);
        snap("mall-hall",m-u*26.f+v*4.f+vec3{0,3.2f,0},m+vec3{0,1,0});snap("mall-side",m-u*8.f-v*22.f+vec3{0,2.2f,0},m+u*4.f+v*28.f+vec3{0,2.5f,0});
        shops(all);int nn=0;for(auto *q:all) nn+=q->mall;fprintf(stderr,"  %d shops in the centre\n",nn);check(nn>=30,"shops in the centre");
        int people=0;for(auto &q:life.npc) people+=q.on && fabsf(q.p.y-p.y)<.5f && g.within(b,{q.p.x,q.p.z});fprintf(stderr,"  %d people inside\n",people);
        ShopPlace *q=nullptr;float bd=1e9f;for(auto *s:all) if(s->mall && len(s->door()-hero.p)<bd) bd=len(s->door()-hero.p),q=s;
        const vec3 c=q->c;check(run(q->door()+q->n*1.5f) && go(q->at(q->X-2.2f,0)),std::string("into a shop: ")+q->title());rest(.5f);
        q=Shopping::find(c);snap("mall-shop",q->at(q->X-.8f,-q->side*2.f,1.8f),q->at(-q->X*.5f,q->side*1.5f,1.f));
        for(size_t i=0;i<q->item.size() && shopping.bag.empty();i+=7) {const vec3 w=q->item[i].p;if(fabsf(w.y-q->c.y-1.f)>.45f) continue;const float yy=q->item[i].yaw;player.toFoot(vec3{w.x+cosf(yy)*1.0f,p.y+.02f,w.z+sinf(yy)*1.0f},0);if(!Player::roomAt(hero.p)) continue;rest(.1f);aim(q->item[i],true);}
        check(!shopping.bag.empty(),"took something in the centre");player.toFoot(q->at(q->X-1.f,0,.02f),0);rest(.1f);go(q->door()+q->n*1.5f);rest(.1f);check(Shopping::find(c)->alarm>0,"alarm at the shop front");
        snap("mall-alarm",q->door()+q->n*8.f+vec3{0,2,0},q->door()+vec3{0,2.4f,0});shopping.reset();hero.heat=0;
        run(m-u*24.f-v*11.f);run(m+u*24.f-v*11.f);check(run(B-n*-6.f) && run(B+vec3{p.entries[1].n.x,0,p.entries[1].n.y}*(p.entries[1].drop*2.6f+6.f)),"through and out on the other side");
        fprintf(stderr,"  outside at %.2f, land %.2f\n",hero.p.y,g.at(hero.p.x,hero.p.z));
      }
      if(which==2) {
        vec3 o{-560,0,480};float s=0;o.y=g.at(o.x,o.z);W.stream(o,{},true);const int ln=gMap.nearest(o,&s,{0,0,0},false,200);vec3 d;o=gMap.at(ln,s,&d);o+=vec3{-d.z,0,d.x}*(gMap.road[gMap.lane[ln].road].hw+1.6f);
        game.mode=Game::PLAY;
        for(int kind=0;kind<3;kind++) {
          int runs=0,got=0;long lost=0;
          vec3 at=o;
          if(kind==Thieves::T_SHOP) for(auto &b:g.houses) if(b.plan && b.plan->shop>=0 && len(vec2{b.x+560,b.z-480})<400) {auto &e=b.plan->entries[0];at={e.at.x+e.n.x*11,0,e.at.y+e.n.y*11};if(Player::roomAt({at.x,g.at(at.x,at.z)+.05f,at.z})) break;}
          for(int go_=0;go_<8;go_++) {
            W.stream(at,{},true);player.toFoot({at.x,g.at(at.x,at.z)+.1f,at.z},0);life.reset();hero.cash=200;hero.heat=0;hero.hp=1;thieves.end(999);for(int i=0;i<int(3/DT);i++) game.advance(DT,true);
            bool on=false;for(int i=0;i<int(12/DT) && !on;i++) {if(i%30==0) on=thieves.begin(kind);game.advance(DT,true);}
            if(!on) continue;
            const int done0=thieves.done[kind];for(int i=0;i<int(24/DT) && thieves.stage!=Thieves::RUN && thieves.stage!=Thieves::IDLE;i++) game.advance(DT,true);
            if(thieves.done[kind]==done0) continue;
            runs++;lost+=200-hero.cash;
            if(!runs || runs==1) snap("thief-"+std::to_string(kind),hero.p+vec3{0,3,0},life.npc[thieves.who].p+vec3{0,1,0});
            const int c0=thieves.caught;                              // he is chased and caught
            for(int i=0;i<int(20/DT) && thieves.stage==Thieves::RUN;i++) {const vec3 t=life.npc[thieves.who].p;const vec3 w=flat(t-hero.p);hero.p+=norm(w)*std::min(len(w),7.f*DT);hero.p.y=W.ground(hero.p.x,hero.p.z,hero.p.y+.6f).y;hero.v=norm(w)*7.f;game.advance(DT,true);}
            got+=thieves.caught>c0;
          }
          fprintf(stderr,"Thieves of kind %d: %d thefts in 8 tries, %d caught, $%ld taken from the player\n",kind,runs,got,lost);check(runs>=3 && got>=runs/2,"thief "+std::to_string(kind));
        }
      }
      if(which==3) {                                                 // the map with its marks
        W.stream(hero.p,{},true);
        auto chartAt=[&](const char *name,vec2 at,float mag) {
          auto preview=std::getenv("URBAN_SNAP");if(!preview) return;
          game.mode=Game::PAUSE;front.openMap(true);View v;v.eye=hero.p+vec3{0,2,0};v.at=v.keep=hero.p+vec3{5,2,0};
          for(int i=0;i<12;i++) {chart.look=at;chart.mag=chart.magTo=mag;chart.openT=1;game.draw(v,DT,0,1600,900,1);}
          std::vector<unsigned char> px(1600*900*4),flip(px.size());glReadPixels(0,0,1600,900,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
          for(int y=0;y<900;y++) memcpy(&flip[1600*4*y],&px[1600*4*(899-y)],1600*4);
          auto surface=SDL_CreateSurfaceFrom(1600,900,SDL_PIXELFORMAT_RGBA32,flip.data(),1600*4);SDL_SaveBMP(surface,(std::string(preview)+name+".bmp").c_str());SDL_DestroySurface(surface);
        };
        SDL_SetWindowSize(w,1600,900);
        chartAt("map-near",{-540,520},1.1f);chartAt("map-far",{100,500},.4f);chartAt("map-mall",{1211,165},1.4f);
      }
      return bad>0;
    }
    if(std::getenv("URBAN_GOODS")) {                         // every product close up, and how long the shelves take
      vec3 o{-560,0,480};o.y=g.at(o.x,o.z)+.1f;W.stream(o,{},true);player.toFoot(o,0);game.mode=Game::PLAY;mcam.mode=1;life.reset();
      SDL_SetWindowSize(w,960,540);size_t tri[3]={};
      for(int f=0;f<3;f++) for(int i=0;i<GOOD_N;i++) {Mesh t;MB b(&t);drawGood(b,i,i&3,{0,0,0},0,1,f);tri[f]+=t.i.size()/3;}
      fprintf(stderr,"%d goods; triangles each: %d far, %d on the shelf, %d in the hand\n",GOOD_N,int(tri[0]/GOOD_N),int(tri[1]/GOOD_N),int(tri[2]/GOOD_N));
      {auto t0=SDL_GetPerformanceCounter();Mesh t;MB b(&t);for(int i=0;i<80;i++) drawGood(b,i%GOOD_N,i&3,{0,0,0},0,1,1);fprintf(stderr,"a lot of 80 takes %.1f ms\n",1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency());}
      shopping.fly.clear();const int cols=11;
      for(int page=0;page*33<GOOD_N;page++) {
        shopping.fly.clear();things.ball.clear();
        for(int i=page*33;i<GOOD_N && i<page*33+33;i++) {const int j=i-page*33;const float k=GOODS[i].h.y>.2f?.0f:0;things.ball.push_back({o+vec3{2.2f,1.45f+(2-j/cols)*.46f+k,(5-j%cols)*-.36f*-1.f},{0,0,0},1+i*4+(i&3),0});}
        View v;v.eye=o+vec3{4.3f,2.05f,0};v.at=v.keep=o+vec3{2.2f,2.0f,0};gEnv.hour=12;{Snap c;c.hour=12;player.write(c);cars.write(c);c.pos.y-=60;game.shown=c;}
        for(auto &b:things.ball) b.t=0;bareView=true;for(int i=0;i<3;i++) game.draw(v,DT,0,960,540,2);bareView=false;
        if(auto pr=std::getenv("URBAN_SNAP")) {std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int yy=0;yy<540;yy++) memcpy(&fl[960*4*yy],&px[960*4*(539-yy)],960*4);auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),960*4);SDL_SaveBMP(sf,(std::string(pr)+"goods-"+std::to_string(page)+".bmp").c_str());SDL_DestroySurface(sf);}
      }
      return 0;
    }
    if(std::getenv("URBAN_LOOKS")) {                         // pictures of walls, ground, cars and motion
      auto shot=[&](const char *n,vec2 at,float yaw_,float h,float down,float hour) {
        W.stream({at.x,g.at(at.x,at.y),at.y},{},true);const float y=g.at(at.x,at.y);player.toFoot({at.x,y+.1f,at.y},0);game.mode=Game::PLAY;life.reset();gEnv.hour=hour;for(int i=0;i<int(1.5f/DT);i++) game.advance(DT,true);
        View v;v.eye=vec3{at.x,y+h,at.y};v.at=v.keep=v.eye+yawDir(yaw_)*10.f+vec3{0,-down,0};auto pr=std::getenv("URBAN_SNAP");if(!pr) return;
        {Snap c;c.hour=hour;player.write(c);cars.write(c);life.write(c);c.pos.y-=60;game.shown=c;}
        const bool mv=strstr(n,"move");bareView=true;hero.p.y-=0;for(int i=0;i<5;i++) {if(mv) {gTime+=1/60.f;v.eye=v.eye+yawDir(yaw_)*.28f;v.at=v.keep=v.eye+yawDir(yaw_+.010f*i)*10.f;}game.draw(v,1/60.f,0,1280,720,1);}bareView=false;
        std::vector<unsigned char> px(1280*720*4),fl(px.size());glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int yy=0;yy<720;yy++) memcpy(&fl[1280*4*yy],&px[1280*4*(719-yy)],1280*4);
        auto sf=SDL_CreateSurfaceFrom(1280,720,SDL_PIXELFORMAT_RGBA32,fl.data(),1280*4);SDL_SaveBMP(sf,(std::string(pr)+n+".bmp").c_str());SDL_DestroySurface(sf);
      };
      SDL_SetWindowSize(w,1280,720);SDL_SyncWindow(w);
      shot("look-1",{-560,480},.3f,1.7f,0,12);shot("look-2",{-245,95},1.2f,1.7f,-1,17.3f);shot("look-3",{g.spawn.x,g.spawn.y},.5f,1.7f,-2,9);shot("look-4",{-560,480},2.1f,1.5f,4,12);shot("look-5",{-560,480},.3f,1.7f,0,22.5f);{int n=0;for(size_t i=0;i<g.stops.size() && n<2;i+=37,n++) {auto &t=g.stops[i];const vec3 f=yawDir(t.yaw);shot(n?"look-7":"look-6",{t.p.x+f.x*7.5f+f.z*1.8f,t.p.y+f.z*7.5f-f.x*1.8f},t.yaw+PI-.12f,1.7f,-.6f,14);}}
      shot("look-8",{-245,95},1.9f,1.7f,-3.5f,11);
      shot("look-move",{-560,480},.3f,1.7f,0,12);
      return 0;
    }
    if(std::getenv("URBAN_CARS")) {                          // cars at rest, at speed, over kerbs: the springs and the wheels under them
      int bad=0;auto check=[&](bool ok,const std::string &w_) {bad+=!ok;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",w_.c_str());};
      // a long straight street
      int best=-1;for(size_t i=0;i<gMap.lane.size();i++) if(!gMap.lane[i].link && gMap.road[gMap.lane[i].road].kind!=RK_BRIDGE && (best<0 || gMap.lane[i].len>gMap.lane[best].len)) best=int(i);
      vec3 d;const vec3 o=gMap.at(best,20,&d);W.stream(o,{},true);const float yaw=atan2f(d.z,d.x);
      for(int kind:{int(VK_SEDAN),int(VK_SPORT),int(VK_SUV),int(VK_VAN),int(VK_TRUCK),int(VK_BUS)}) {
        const int id=cars.spawn(kind,{o.x,o.y+.02f,o.z},yaw);if(id<0) continue;player.toFoot(o+vec3{0,.1f,6},0);player.enter(id);
        auto run=[&](float t,auto &&f) {for(int i=0;i<int(t/DT);i++) {f(i*DT);gTime+=DT;gEvents.flip();cars.step(DT);hero.p=cars.v[id].p;if(i%60==0) W.stream(hero.p,cars.v[id].v,true);}};
        auto &c=cars.v[id];run(4,[&](float){c.in=VehCtl();c.in.hand=true;});
        const float y0=c.p.y-W.ground(c.p.x,c.p.z,c.p.y+.6f).y;float jit=0;run(1,[&](float){c.in=VehCtl();c.in.hand=true;jit=std::max(jit,len(c.v)+len(c.w));});
        float top=0,tilt=1,hop=0,body=0,last=0;int air=0,n=0;
        run(9,[&](float t){c.in=VehCtl();c.in.thr=1;top=std::max(top,len(c.v));tilt=std::min(tilt,c.up().y);if(t>4) {for(int w=0;w<4;w++) hop=std::max(hop,fabsf(c.hubV[w])),air+=!c.contact[w];n+=4;body=std::max(body,fabsf(c.v.y-last));}last=c.v.y;});
        const vec3 p0=c.p;const float v0=len(c.v);run(8,[&](float){c.in=VehCtl();c.in.brk=1;});const float brake=len(c.p-p0);
        fprintf(stderr,"  %s: rests %.3f m, quiet %.4f; top %.1f m/s, brakes in %.0f m from %.1f; upright %.3f; wheels move %.2f m/s, body jerks %.3f, off the road %d of %d; springs %.2f %.2f\n",VEH[kind].name,y0,jit,top,brake,v0,tilt,hop,body,air,n,c.susp[0],c.susp[2]);
        check(fabsf(y0)<.06f && jit<.05f,"stands still at its height");check(tilt>.93f && len(c.v)<.3f,"stays upright and stops");
        cars.v[id].driver=DR_NONE;player.toFoot(o+vec3{0,.1f,0},0);cars.remove(id);
      }
      return bad>0;
    }
    if(std::getenv("URBAN_BUS")) {                           // wait at a stop, get on, ride, ask for a stop, get off
      int bad=0,rides=0;auto check=[&](bool ok,const std::string &w_) {bad+=!ok;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",w_.c_str());};
      gEnv.hour=11;int lanes=0;for(auto &v:traffic.stops) lanes+=!v.empty();fprintf(stderr,"%d lanes with stops\n",lanes);
      if(std::getenv("URBAN_WAIT")) {  // how long one waits for a bus; the trains
        game.mode=Game::PLAY;int ok=0,n=0;
        for(size_t i:{14,69,80,91,7,30}) {
          const auto &k=g.stops[i];const vec3 at{k.p.x,g.at(k.p.x,k.p.y)+.2f,k.p.y};gEnv.hour=n%2?13.f:1.f;player.toFoot(Player::freeNear(at,at.y+1),0);W.stream(at,{},true);life.reset();traffic.reset(at);const float h=gEnv.hour;
          int t=0,id=-1;for(;t<int(150/DT) && id<0;t++) {gEnv.hour=h;game.advance(DT,true);hero.hp=1;
            if(t%30==0) for(auto &a:traffic.ag) if(a.on && a.kind==VK_BUS && a.st==Traffic::T_DRIVE && a.halt==Traffic::H_BUS && a.v<.3f && len(flat(a.p-hero.p))<60) id=a.car>=0?a.car:0;}
          n++;ok+=id>=0;{float bd=1e9f,bs=0;int bl=-1;for(size_t l=0;l<traffic.stops.size();l++) for(float s:traffic.stops[l]) if(const float d=len(flat(gMap.at(int(l),s)-at));d<bd) bd=d,bl=int(l),bs=s;int inc=0;for(auto &q:gMap.lane) for(int m:q.next) inc+=m==bl;fprintf(stderr,"   lane %d s %.0f/%.0f at %.0f m, %d ways in, called %.0f wait %.0f; buses:",bl,bs,bl<0?0.f:gMap.lane[bl].len,bd,inc,traffic.callT,traffic.waitT);for(auto &a:traffic.ag) if(a.on && a.kind==VK_BUS) fprintf(stderr," [%d s%.0f v%.1f halt%d d%.0f]",a.plan[0],a.s,a.v,a.halt,len(a.p-at));fprintf(stderr,"\n");}fprintf(stderr,"  stop %zu at %02.0f h: %s after %.0f s\n",i,h,id>=0?"a bus":"nothing",t*DT);
        }
        check(ok>=n-1,"a bus comes to whoever waits");trains.plan();
        for(size_t i=0;i<g.platforms.size();i++) {const auto &f=g.platforms[i].p;const auto &q=f.p[f.p.size()/2];const vec2 c=(q.l+q.r)*.5f;float w=0;std::string to;const int p=trains.platformAt({c.x,q.p.y,c.y},w,to);fprintf(stderr,"  platform %s: %d, next in %.0f s to %s\n",g.platforms[i].name.c_str(),p,w,to.c_str());}
        return 0;
      }
      if(std::getenv("URBAN_PASS")) {  // how many buses that drive past a stop call at it
        int all=0;for(auto &k:g.stops) {float q=0;const int l=gMap.nearest({k.p.x,g.at(k.p.x,k.p.y),k.p.y},&q,{0,0,0},false,12);all+=l>=0;fprintf(stderr," stop %.0f %.0f: lane %d s %.0f of %.0f right %d\n",k.p.x,k.p.y,l,q,l<0?0.f:gMap.lane[l].len,l<0?0:gMap.lane[l].right);}
        int halted=0,passed=0;game.mode=Game::PLAY;
        for(size_t l=0;l<traffic.stops.size();l++) for(float s:traffic.stops[l]) {
          vec3 at=gMap.at(int(l),s);at.x+=18;at.z+=18;W.stream(at,{},true);player.toFoot(Player::freeNear(at,at.y+1),0);life.reset();
          for(auto &a:traffic.ag) if(a.on) traffic.drop(a);
          std::map<int,int> seen;
          for(int i=0;i<int(75/DT);i++) {
            game.advance(DT,true);hero.hp=1;
            if(i%20) continue;
            for(auto &a:traffic.ag) {if(!a.on || a.st!=Traffic::T_DRIVE) continue;
              if(a.kind!=VK_BUS || a.plan[0]!=int(l)) continue;const int key=int(&a-&traffic.ag[0])*1000+a.gen%1000;
              int &w=seen[key];if(a.age<1 && a.s>s-25) w=9;if(w==0 && a.s<s-6) w=1;if(w==1 && a.halt==Traffic::H_BUS && a.v<.3f) w=2,halted++;if(w==1 && a.s>s+12) {w=3,passed++;fprintf(stderr,"  passed lane %d s %.0f/%.0f halt %d v %.1f\n",int(l),s,gMap.lane[l].len,a.halt,a.v);}}
          }
        }
        fprintf(stderr,"%d stops near a lane; %d calls, %d buses drove past\n",all,halted,passed);return 0;
      }
      auto press=[&](int k) {game.in.hit[k]=true;game.advance(DT,true);};
      for(size_t l=0,n=0;l<traffic.stops.size() && n<8;l++) {
        if(traffic.stops[l].empty() || traffic.stops[l][0]<30) continue;
        if(l%3 && lanes>24) continue;
        n++;const float s=traffic.stops[l][0];vec3 d;const vec3 q=gMap.at(int(l),s,&d);const auto &rd=gMap.road[gMap.lane[l].road];
        vec3 at=q+vec3{-d.z,0,d.x}*(rd.hw-rd.fwd[gMap.lane[l].idx]+1.4f);W.stream(at,{},true);at.y=W.ground(at.x,at.z,g.at(at.x,at.z)+1).y+.05f;
        if(!Player::roomAt(at)) at=Player::freeNear(at,at.y+1);
        player.toFoot(at,0);game.mode=Game::PLAY;life.reset();hero.cash=40;hero.heat=0;hero.hp=1;satchel=Satchel();for(int i=0;i<60;i++) game.advance(DT,true);
        int bus=-1;for(int i=0;i<4000 && bus<0;i++) {if(!traffic.put(int(l),std::max(9.f,s-38),true)) {game.advance(DT,true);continue;}for(size_t k=0;k<traffic.ag.size();k++) {auto &a=traffic.ag[k];if(a.on && a.age<.02f && a.plan[0]==int(l)) {if(a.kind==VK_BUS) bus=int(k);else traffic.drop(a);}}}
        if(bus<0) {fprintf(stderr,"  no bus put on lane %d\n",int(l));continue;}
        int id=-1;for(int i=0;i<int(60/DT) && id<0;i++) {game.advance(DT,true);if(!traffic.ag[bus].on) break;id=BusRide::beside(hero.p);}
        if(id<0) {auto &a=traffic.ag[bus];fprintf(stderr,"  lane %d: no bus beside him; on %d halt %d v %.1f, %.1f m away\n",int(l),a.on,a.halt,a.v,len(a.p-hero.p));continue;}
        press(K_ACT);check(busRide.on && hero.cash==38,"on the bus, $2 paid");if(!busRide.on) continue;
        const vec3 from=hero.p;float far_=0,worst=0,up=1;const float hp=hero.hp;
        auto ride=[&](float t) {for(int i=0;i<int(t/DT) && busRide.on;i++) {game.advance(DT,true);if(!busRide.on) break;const vec3 lc=cars.v[busRide.car].local(hero.p);worst=std::max(worst,len(lc-vec3{1.55f,.28f,0}));far_=std::max(far_,len(hero.p-from));}};
        ride(20);
        if(rides==0 && busRide.on) {auto shot=[&](const char *name,float turn) {auto pr=std::getenv("URBAN_SNAP");if(!pr) return;const float y=mcam.yaw;mcam.yaw=cars.v[busRide.car].yaw()+turn;View v;for(int i=0;i<3;i++) v=game.advance(DT,true),game.draw(v,DT,0,960,540,1);std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int yy=0;yy<540;yy++) memcpy(&fl[960*4*yy],&px[960*4*(539-yy)],960*4);auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),960*4);SDL_SaveBMP(sf,(std::string(pr)+name+".bmp").c_str());SDL_DestroySurface(sf);mcam.yaw=y;};
          shot("bus-front",0);shot("bus-side",PI/2);shot("bus-back",PI);shot("bus-left",-1.0f);}
        ride(20);if(busRide.on) {press(K_ACT);check(busRide.asked,"asked for the next stop");}
        ride(150);
        fprintf(stderr,"  rode %.0f m, never more than %.2f m from his place; now off: %d, at %.1f, land %.1f, health %.2f\n",far_,worst,!busRide.on,hero.p.y,W.ground(hero.p.x,hero.p.z,hero.p.y+.5f).y,hero.hp);
        check(!busRide.on && far_>40 && worst<.6f && hero.hp>=hp-.01f,"rode along and got off unhurt");
        const vec3 e=hero.p;vec3 z;for(int i=0;i<60;i++) game.advance(DT,true);vec3 p=hero.p;check(hero.mode==PM_FOOT && !W.collide(p,.2f,.3f,1.6f,z) && len(hero.p-e)<1.5f,"stands free on the pavement");
        rides++;(void)up;
      }
      check(rides>=3,std::to_string(rides)+" rides");return bad>0;
    }
    if(auto shots=std::getenv("URBAN_SWITCH")) {             // the options that hide people with traffic, parked cars, and trees with benches and kick scooters
      int bad=0;auto check=[&](bool ok,const char *w_) {bad+=!ok;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",w_);};
      const vec2 at=std::getenv("URBAN_AT")?vec2{560,1700}:vec2{-560,480};vec3 o{at.x,g.at(at.x,at.y),at.y};float s=0;const int l=gMap.nearest(o,&s,{0,0,0},false,200);vec3 d;o=gMap.at(l,s,&d);o+=vec3{-d.z,0,d.x}*(gMap.road[gMap.lane[l].road].hw+1.6f);
      gEnv.hour=12.5f;W.stream(o,{},true);player.toFoot({o.x,g.at(o.x,o.z)+.1f,o.z},0);game.mode=Game::PLAY;life.reset();
      auto run=[&](float t) {for(int i=0;i<int(t/DT);i++) game.advance(DT,true);};
      struct N {int men=0,figs=0,drive=0,driven=0,law=0,parked=0,kicks=0,moto=0,seats=0;};
      auto count=[&](const char *name) {N n;for(auto &p:life.npc) n.men+=p.on;for(auto &f:life.fig) n.figs+=f.link>=0;for(auto &a:traffic.ag) n.drive+=a.on;for(auto &q:police.a) n.law+=q.on;
        for(auto &v:cars.v) if(v.on) {n.driven+=v.driver>DR_PLAYER;n.parked+=v.mode==VM_PARKED && v.kind!=VK_KICK;n.kicks+=v.kind==VK_KICK;}
        View v;v.eye=hero.p+vec3{0,40,0};v.at=v.eye+vec3{1,-.5f,0};traffic.gather(game.cur,v);for(auto &q:traffic.extra) n.kicks+=q.kind==VK_KICK;
        for(auto &q:life.sites) n.seats+=q.kind==Life::ST_SEAT;
        fprintf(stderr,"%-12s people %d, far %d, driving %d, with a driver %d, police %d, parked %d, kick scooters %d, seats %d\n",name,n.men,n.figs,n.drive,n.driven,n.law,n.parked,n.kicks,n.seats);return n;};
      auto shot=[&](const std::string &name,bool menu) {
        View v=game.advance(0,true);if(!menu) {v.eye=hero.p+vec3{0,5,0}-d*9.f;v.at=v.keep=hero.p+d*30.f+vec3{0,2,0};}
        bareView=!menu;for(int i=0;i<3;i++) game.draw(v,DT,0,960,540,1);bareView=false;
        std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
        for(int y=0;y<540;y++) memcpy(&fl[3840*y],&px[3840*(539-y)],3840);
        auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),3840);SDL_SaveBMP(sf,(std::string(shots)+name+".bmp").c_str());SDL_DestroySurface(sf);};
      auto cells=[&] {auto c=W.cell;for(auto &q:c) std::sort(q.begin(),q.end());return c;};
      auto trunks=[&] {int n=0;for(auto &c:W.cell) for(int i:c) {const Solid &q=W.sol[i];n+=q.green || (q.prop>=0 && World::isGreen(W.props[q.prop].kind));}return n;};
      run(12);const N a=count("both on");shot("-on",false);
      check(a.men+a.figs>20 && a.drive>5 && trunks()>20,"an ordinary street to begin with");
      front.option(7,1);run(.05f);const N b=count("people off");
      check(!b.men && !b.figs && !b.drive && !b.driven && !b.law,"nobody left on foot or at the wheel at once");check(b.parked>=a.parked-1 && b.parked>0,"parked cars stay");
      hero.heat=3;run(20);const N c=count("20 s later");check(!c.men && !c.figs && !c.drive && !c.driven && !c.law && hero.heat<=0 && c.parked>0,"nobody comes back, no police");shot("-nopeople",false);
      const auto before=cells();front.option(9,1);check(!trunks(),"nothing to run into where trees and benches stood");run(.1f);const N e=count("greens off");check(!e.kicks && !e.seats,"no kick scooters, no seats");
      shot("-bare",false);run(5);check(!count("5 s later").kicks,"they stay away");
      const vec3 home=hero.p;{const vec3 q{g.spawn.x,0,g.spawn.y};vec3 z=q;z.y=g.at(z.x,z.z)+.1f;W.stream(z,{},true);player.toFoot(z,0);run(2);check(!trunks(),"nor in streets loaded later");front.option(9,1);check(trunks()>0,"back there too");front.option(9,1);}
      W.stream(home,{},true);player.toFoot(home,0);run(1);front.option(9,1);{const int t=trunks();int rep=0;for(auto q:cells()) rep+=std::adjacent_find(q.begin(),q.end())!=q.end();check(t>20 && !rep,"trees back in place, none twice");}
      front.option(9,1);front.option(9,1);{const auto x=cells();front.option(9,1);front.option(9,1);check(cells()==x,"off and on again changes nothing");}
      front.option(7,1);run(.1f);const N f=count("both on");check(f.men+f.figs>20 && f.drive>5,"streets full again at once");run(10);const N h=count("10 s later");check(h.men+h.figs>20 && h.drive>5 && h.kicks>=(a.kicks>0),"and they stay so");shot("-again",false);
      {                                                       // the parked cars, by themselves
        auto kerb=[&] {int n=0;for(auto &v:cars.v) n+=v.on && v.mode==VM_PARKED && v.s().cls!=VC_BICYCLE;View v;v.eye=hero.p+vec3{0,40,0};v.at=v.eye+vec3{1,-.5f,0};traffic.gather(game.cur,v);for(auto &q:traffic.extra) n+=q.gen>=Traffic::PARKED && VEH[q.kind].cls!=VC_BICYCLE;return n;};
        auto places_=[&] {std::vector<std::pair<int,std::pair<int,int>>> o;for(auto &v:cars.v) if(v.on && v.mode==VM_PARKED && v.gen>=Traffic::PARKED && v.s().cls!=VC_BICYCLE) o.push_back({int(v.gen-Traffic::PARKED),{int(roundf(v.p.x)),int(roundf(v.p.z))}});std::sort(o.begin(),o.end());return o;};
        const int k0=kerb();const auto p0=places_();fprintf(stderr,"parked cars and motorcycles %d, near %d\n",k0,int(p0.size()));check(k0>5 && p0.size()>2,"cars at the kerb");
        front.option(8,1);run(.05f);const int k1=kerb();const N x=count("parked off");check(!k1,"no parked car left at once");check(x.drive>5 && x.men+x.figs>20,"people and traffic go on");shot("-noparked",false);
        run(15);check(!kerb(),"none comes back by itself");
        front.option(8,1);run(.1f);const auto p1=places_();fprintf(stderr,"after: %d, near %d\n",kerb(),int(p1.size()));check(kerb()>=k0*.8f,"they are back at once");
        int same=0;for(auto &q:p1) same+=std::find(p0.begin(),p0.end(),q)!=p0.end();check(same>=int(p0.size())*.7f,"each in its own place");
        {int id=-1;for(auto &v:cars.v) if(v.on && v.mode==VM_PARKED && v.s().cls==VC_CAR && v.gen>=Traffic::PARKED) {id=v.id;break;}
          Vehicle &v=cars.v[id];const uint32_t gen=v.gen;const vec3 was=v.p;v.stolen=true;front.option(8,1);run(1);check(cars.v[id].on && cars.v[id].gen==gen,"a car the player has taken stays");cars.v[id].stolen=false;run(.1f);check(!cars.v[id].on || cars.v[id].gen!=gen,"once it is nobody's it goes too");
          player.toFoot(was+vec3{0,.1f,0},0);front.option(8,1);run(1);int in=0;for(auto &q:cars.v) if(q.on && q.gen==gen) in++;check(!in && len(flat(hero.p-was))<1,"no car appears on top of the player");}
        W.stream(home,{},true);player.toFoot(home,0);run(1);
      }
      {SaveData q;gScene.folk=gScene.parked=false;W.setGreens(false);saves.keep(q);SaveData r_;check(Saves::parse(Saves::text(q),r_) && !r_.folk && !r_.parked && !r_.greens,"saved with the other options");SaveData old;check(old.folk && old.parked && old.greens,"an older save has all on");gScene.folk=gScene.parked=true;W.setGreens(true);}
      game.mode=Game::PAUSE;front.openPause();front.go(Front::OPTIONS);front.opt=7;front.pageT=2;shot("-menu",true);
      front.title=true;front.t=3;front.go(Front::OPTIONS);front.opt=9;front.pageT=2;game.mode=Game::TITLE;shot("-title",true);
      fprintf(stderr,"%d failed\n",bad);return bad>0;
    }
    if(std::getenv("URBAN_HOURS")) {                         // how many people and cars there are at different times of the day
      int bad=0,men[6]={},autos[6]={},k=0;const float hours[]={3,8,12,17,22,3};
      for(vec2 at:{vec2{-560,480},vec2{560,1700}}) {
        k=0;vec3 o{at.x,g.at(at.x,at.y),at.y};float s=0;const int l=gMap.nearest(o,&s,{0,0,0},false,200);vec3 d;o=gMap.at(l,s,&d);o+=vec3{-d.z,0,d.x}*(gMap.road[gMap.lane[l].road].hw+1.6f);
        W.stream(o,{},true);player.toFoot({o.x,g.at(o.x,o.z)+.1f,o.z},0);game.mode=Game::PLAY;gEnv.hour=hours[0];life.reset();
        for(float h:hours) {
          gEnv.hour=h;double ms=0;const int steps=int(100/DT);int near=0,far=0,cars_=0,slow=0,n=0;
          for(int i=0;i<steps;i++) {auto t0=SDL_GetPerformanceCounter();if(i%600==0) gEnv.hour=h;game.advance(DT,true);ms+=1000.*(SDL_GetPerformanceCounter()-t0)/SDL_GetPerformanceFrequency();
            if(i>steps*3/4 && i%60==0) {n++;for(auto &p:life.npc) near+=p.on;for(auto &f:life.fig) far+=f.link>=0;for(auto &a:traffic.ag) if(a.on) cars_++,slow+=a.v<1;}}
          fprintf(stderr,"%5.0f:00 at %.0f %.0f: %d people near, %d farther off; %d cars, %d standing; step %.2f ms\n",h,at.x,at.y,near/n,far/n,cars_/n,slow/n,ms/steps);
          if(slow/n>cars_/n*.6f && cars_/n>12) {std::map<int,int> by;int buses=0,halt=0;for(auto &q:traffic.ag) if(q.on && q.v<1) {by[q.plan[0]]++;buses+=q.kind==VK_BUS;halt+=q.halt!=0;}fprintf(stderr,"  standing: %d buses, %d halted\n",buses,halt);for(auto &q:traffic.ag) if(q.on && q.v<1 && (gMap.lane[q.plan[0]].link || q.st!=0)) fprintf(stderr,"   on a turn: kind %d st %d lane %d s %.0f of %.0f why %c foe %d wait %.0f slow %.0f halt %d car %d at %.0f %.0f lat %.1f/%.1f\n",q.kind,int(q.st),q.plan[0],q.s,gMap.lane[q.plan[0]].len,q.why?q.why:'-',q.foe,q.wait,q.slow,int(q.halt),q.car,q.p.x,q.p.z,q.lat,q.latT);for(auto &q:by) if(q.second>3) {const Lane &l=gMap.lane[q.first];fprintf(stderr,"   lane %d len %.0f link %d: %d cars, stops %d\n",q.first,l.len,l.link,q.second,int(traffic.stops[q.first].size()));for(int i:traffic.ord) if(traffic.ag[i].plan[0]==q.first) {auto &c=traffic.ag[i];fprintf(stderr,"     s %.0f lat %.1f/%.1f kind %d halt %d %.1f why %c foe %d slow %.0f wait %.0f at %.0f %.0f\n",c.s,c.lat,c.latT,c.kind,int(c.halt),c.haltT,c.why?c.why:'-',c.foe,c.slow,c.wait,c.p.x,c.p.z);}}}
          men[k]+=(near+far)/n;autos[k++]+=cars_/n;
        }
      }
      auto check=[&](bool ok,const char *w_) {bad+=!ok;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",w_);};
      check(men[1]>men[2]*1.3f && men[2]>men[0]*2,"crowds in the morning, few people at night");check(men[0]>=6 && men[5]>=6 && men[5]<men[2],"some people at night, also when the day has gone by");
      check(autos[1]>autos[2]*1.3f && autos[2]>autos[0]*2,"morning traffic, empty roads at night");
      return bad>0;
    }
    if(std::getenv("URBAN_PACK")) {                          // pockets, backpack, saving; pictures of the lettering in the streets
      int bad=0;auto check=[&](bool ok,const char *w_) {bad+=!ok;fprintf(stderr,"%s %s\n",ok?"ok  ":"FAIL",w_);};
      vec3 o{-560,0,480};o.y=g.at(o.x,o.z)+.1f;W.stream(o,{},true);player.toFoot(o,0);game.mode=Game::PLAY;life.reset();
      for(int i=0;i<60;i++) game.advance(DT,true);
      auto find=[&](const char *n) {for(int i=0;i<GOOD_N;i++) if(!strcmp(GOODS[i].name,n)) return i;return -1;};
      auto press=[&](int k) {game.in.hit[k]=true;game.advance(DT,true);game.advance(DT,true);};
      Satchel &q=satchel;q=Satchel();
      ShopPlace shop;hero.cash=1000;hero.hp=.5f;
      const char *eight[]={"Bread","Football","Tulips","Jeans","Camera","T-shirt","Trainers","Teddy bear"};for(auto w:eight) shopping.bag.push_back({uint8_t(find(w)),0,false});
      check(shopping.tooMany()==1,"eight things do not fit into seven pockets");shopping.pay(shop);check(hero.cash==1000 && shopping.bag.size()==8,"so the till does not take the money");
      shopping.bag.pop_back();shopping.pay(shop);check(q.room(false)==0 && hero.cash<1000 && shopping.bag.empty(),"seven fit");q=Satchel();for(int i=0;i<12;i++) q.add(find("Bread"),i&3);check(q.count(0)==10 && q.count(1)==2 && !q.slot[2],"the same things lie in piles of ten");q.take(1);q.take(1);check(!q.slot[1],"and go one by one");q=Satchel();for(int i=0;i<7;i++) q.slot[i]=1+find(i==2?"Bread":"Teddy bear")*4;check(hero.hp==.5f,"food is not eaten at the till");
      hero.p.y-=0;snap("bar",hero.p+vec3{-3,2,1},hero.p+vec3{4,1,0});
      press(K_MUSIC);check(q.open,"B opens the pockets without a backpack");snap("pockets",hero.p+vec3{-3,2,1},hero.p+vec3{4,1,0});
      q.cur=SatchelView::at(2)+vec2{20,20};press(K_FIRE);check(q.slot[2]!=0,"nothing moves without a backpack");
      hero.stamina=.2f;const float hp0=hero.hp;press(K_AIM);check(q.slot[2]==0 && hero.stamina>.8f && fabsf(hero.hp-hp0)<.02f,"bread gives him his breath back and does not heal");
      press(K_MUSIC);check(!q.open,"B closes them");
      for(int i=0;i<5;i++) shopping.bag.push_back({uint8_t(find(i==4?"Backpack":i==1?"Laptop":i==2?"Football":"Jacket")),uint8_t(i&3),false});
      hero.cash=2000;check(shopping.tooMany()<=0,"with a new backpack there is room");shopping.pay(shop);check(q.pack && q.room(false)==28-6-4,"the backpack is on and the things are put away");
      for(int i=0;i<30;i++) game.advance(DT,true);check(player.look.bag==1,"it can be seen on his back");
      press(K_MUSIC);q.cur=SatchelView::at(0)+vec2{20,20};press(K_FIRE);check(!q.slot[0] && q.slot[7]+q.slot[8]+q.slot[9]+q.slot[10]+q.slot[11]>0,"a thing goes into the backpack");
      const float yaw=mcam.yaw;const vec3 p0=hero.p;game.in.mx=40;game.in.down[K_UP]=true;for(int i=0;i<60;i++) game.advance(DT,true);game.in.down[K_UP]=false;check(fabsf(mcam.yaw-yaw)<.001f && len(flat(hero.p-p0))<.3f,"he stands still and looks ahead meanwhile");
      for(int i=0;i<GOOD_N && i<200;i+=5) {const int f=q.freeIn(0,21);if(f<0) break;q.slot[f]=1+i*4+i%4;}
      q.cur=SatchelView::at(9)+vec2{20,20};snap("pack",hero.p+vec3{-3,2,1},hero.p+vec3{4,1,0});
      const int had=q.slot[9];press(K_X);check(had && !q.slot[9],"X throws a thing away");
      press(K_PAUSE);check(!q.open && game.mode==Game::PLAY,"ESC closes the backpack and not the game");
      SaveData d=saves.take();const Satchel was=q;SaveOut out;d.each(out);SaveData e;
      {size_t a=0;while(a<out.s.size()) {const size_t z=out.s.find('\n',a);const std::string line=out.s.substr(a,z-a);const size_t sp=line.find(' ');SaveIn in;in.key=line.substr(0,sp);const std::string rest=sp==std::string::npos?"":line.substr(sp);in.p=rest.c_str();e.each(in);a=z+1;}}
      q=Satchel();std::copy(e.goods,e.goods+Satchel::ALL,q.slot);q.pack=e.pack;q.sporty=e.sporty;
      check(!memcmp(q.slot,was.slot,sizeof q.slot) && q.pack==was.pack && q.sporty==was.sporty,"it is all there after saving and loading");
      press(K_INDY);check(mcam.binoculars,"N is for the binoculars");press(K_INDY);check(!mcam.binoculars,"and puts them away");
      snap("back",hero.p-yawDir(hero.yaw)*2.6f+vec3{0,1.6f,0},hero.p+vec3{0,1.2f,0});
      if(std::getenv("URBAN_GYM")) {  // training, the next day, his hands on the wall
        game.mode=Game::PLAY;front.sky=1;gEnv.hour=13;auto run=[&](float t) {for(int i=0;i<int(t/DT);i++) game.advance(DT,true);};
        auto shot=[&](const std::string &n,bool hud,const vec3 *eye=nullptr,const vec3 *at=nullptr) {View v=game.advance(DT,true);if(eye) v.eye=*eye,v.at=*at,v.fov=1.2f;bareView=!hud;for(int i=0;i<3;i++) game.draw(v,DT,0,960,540,1);bareView=false;std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int y=0;y<540;y++) memcpy(&fl[y*960*4],&px[(539-y)*960*4],960*4);auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),960*4);if(auto pr=std::getenv("URBAN_SNAP")) SDL_SaveBMP(sf,(std::string(pr)+"g-"+n+".bmp").c_str());SDL_DestroySurface(sf);};
        int gyms=0,least=99,both=0;vec3 home{};bool have=false;float big=0;
        for(auto &h:g.houses) if(h.plan && h.plan->shop==SH_GYM) {const auto &e=h.plan->entries[0];const vec3 c{e.at.x,h.plan->y,e.at.y};W.stream(c,{},true);Shopping::each(c,20,[&](ShopPlace &x) {if(x.type!=SH_GYM) return;gyms++;int k[2]={};for(auto &q:x.station) {k[q.kind]++;vec3 z,p=q.p-yawDir(q.yaw)*.7f;(void)z;if(!Player::roomAt({p.x,x.c.y+.05f,p.z})) fprintf(stderr,"  %s: no way to a machine of kind %d\n",h.id.c_str(),q.kind);}least=std::min(least,(int)x.station.size());both+=k[0]&&k[1];if(k[0]&&k[1]&&x.X*x.Z>big) big=x.X*x.Z,home=c,have=true;});}
        fprintf(stderr,"  gyms %d, with both kinds %d, at least %d machines\n",gyms,both,least);
        if(have) {
          W.stream(home,{},true);ShopPlace *s=nullptr;Shopping::each(home,20,[&](ShopPlace &x) {if(x.type==SH_GYM) s=&x;});ShopPlace pl=*s;
          fitness=Fitness();hero.cash=100;satchel=Satchel();
          for(int kind=0;kind<2;kind++) {const ShopPlace::Station *q=nullptr;for(auto &t:pl.station) if(t.kind==kind && !q) q=&t;vec3 p=q->p-yawDir(q->yaw)*.8f;p.y=pl.c.y+.05f;player.toFoot(p,q->yaw);mcam.mode=1;mcam.yaw=cam.yaw=q->yaw;run(.4f);const float h0=gEnv.hour;press(K_ACT);const bool on=gym.on();run(3.4f);
            const vec3 f=yawDir(q->yaw),r{-f.z,0,f.x},eye=q->p-f*1.7f+r*(dot(pl.c-q->p,r)>0?1.9f:-1.9f)+vec3{0,1.7f,0},at=q->p+vec3{0,1.05f,0};shot(kind?"lift":"run",false,&eye,&at);if(kind) {mcam.mode=0;run(.6f);shot("lift1",false);mcam.mode=1;}run(12);fprintf(stderr,"  kind %d: started %d, done %d and %d, %.2f h gone, $%ld left\n",kind,on,fitness.runs,fitness.lifts,gEnv.hour-h0,hero.cash);check(on && !gym.on(),"a session begins and ends");}
          const vec3 eye=pl.at(pl.X-.4f,0,1.75f),at=pl.at(-pl.X,0,.9f);shot("gym",false,&eye,&at);
        }
        {const vec3 o{g.spawn.x,g.at(g.spawn.x,g.spawn.y)+.1f,g.spawn.y};W.stream(o,{},true);player.toFoot(o,0);hero.stamina=1;player.windedT=0;run(.3f);
        auto last=[&]() {player.toFoot(o,0);hero.stamina=1;player.windedT=0;run(.2f);float t=0;game.in.down[K_UP]=game.in.down[K_SPRINT]=true;float top=0;while(hero.stamina>0.01f && t<60) {game.advance(DT,true);t+=DT;top=std::max(top,len(flat(hero.v)));if(int(t/DT)%120==0) {hero.p=o;}}game.in.down[K_UP]=game.in.down[K_SPRINT]=false;run(3);return vec2{t,top};};
        const vec2 a=last();fitness.ran=1500;gEnv.hour=23.995f;run(3);const vec2 b=last();fprintf(stderr,"  before: %.1f s of running at %.1f m/s; next day: %.1f s at %.1f m/s; stamina %.2f strength %.2f speed %.2f, hour %.2f\n",a.x,a.y,b.x,b.y,fitness.lasting,fitness.strength,fitness.speed,gEnv.hour);check(b.x>a.x*1.08f && b.y>a.y && fitness.strength>0 && fitness.ran<900,"the next day he lasts longer and is faster");}
        // on a wall, through his own eyes
        gEnv.hour=13;mcam.mode=0;int seen=0;for(auto &h:g.houses) {if(seen) break;if(!h.plan || h.plan->kind!="house" || h.h<9 || OsmWorld::House(h).mat!=0 || Kit::OsmTile::frontOf(h)!=Kit::OsmTile::F_STONE) continue;
          for(auto &q:Ropes::sides(h)) {if(q.L<9 || seen) continue;const vec2 c=q.o+q.r*(q.L*.5f);bool ok=true;for(float t:{1.f,3.f,5.f}) for(auto &o:g.houses) ok&=!Ropes::inside(o,c+q.n*t);if(!ok) continue;
            const vec3 n{q.n.x,0,q.n.y},p{c.x+n.x*.9f,g.at(c.x+n.x*.9f,c.y+n.z*.9f)+.05f,c.y+n.z*.9f};W.stream(p,{},true);if(!Player::roomAt(p)) continue;player.toFoot(p,atan2f(-n.z,-n.x));mcam.yaw=cam.yaw=hero.yaw;mcam.pitch=-.2f;run(.3f);
            for(int k=0;k<6 && player.act!=Player::A_HANG;k++) {game.in.down[K_UP]=true;press(K_OLLIE);run(1.1f);}game.in.down[K_UP]=false;run(.5f);if(player.act!=Player::A_HANG) {if(player.onWall()) player.letGo(n,0);continue;}
            seen++;mcam.yaw=cam.yaw=hero.yaw;mcam.pitch=-.15f;run(.5f);shot("hands",true);mcam.pitch=-.55f;run(.3f);shot("hands-up",true);}}
        fprintf(stderr,"  hanging seen %d\n",seen);
        return 0;
      }
      if(std::getenv("URBAN_HAND")) {  // X throws the thing in the hand away, the right button puts clothes on, in a shop too
        game.mode=Game::PLAY;front.sky=1;auto run=[&](float t) {for(int i=0;i<int(t/DT);i++) game.advance(DT,true);};
        auto tap=[&](float t) {game.in.hit[K_AIM]=game.in.down[K_AIM]=true;run(t);game.in.down[K_AIM]=false;run(.1f);};
        q=Satchel();const char *n[]={"Jacket","Jeans","Dress","Cap","Sports shoes","Shirt"};
        const vec3 o{g.spawn.x,g.at(g.spawn.x,g.spawn.y)+.1f,g.spawn.y};W.stream(o,{},true);player.toFoot(o,0);run(.5f);
        for(int i=0;i<6;i++) {const int f=find(n[i]);q.slot[i]=1+f*4;q.num[i]=1;q.sel=i;tap(.05f);const int p=Things::part(f);fprintf(stderr,"  %s: worn %d\n",n[i],p>=0 && q.worn[p]==q.slot[i]);}
        q=Satchel();q.slot[0]=1+find("Mineral water")*4;q.num[0]=3;press(K_X);check(q.count(0)==2 && things.ball.size()==1 && !player.sneaking,"X throws one away and he does not crouch");run(1.5f);
        const vec3 b=things.ball[0].p;fprintf(stderr,"  it lies %.1f m away, %.2f m up\n",len(flat(b-hero.p)),b.y-W.ground(b.x,b.z,b.y+.3f).y);player.toFoot({b.x-.6f,hero.p.y,b.z},0);run(.3f);press(K_ACT);check(things.ball.empty() && q.count(0)==3,"and E picks it up");
        {int shops=0,with=0,least=99;for(auto &h:g.houses) if(h.plan && h.plan->shop==SH_SPORT) {const auto &e=h.plan->entries[0];const vec3 c{e.at.x,h.plan->y,e.at.y};W.stream(c,{},true);Shopping::each(c,20,[&](ShopPlace &x) {if(x.type!=SH_SPORT) return;int n=0;for(auto &i:x.item) n+=!strcmp(GOODS[i.good].name,"Grapple hook");shops++;with+=n>0;least=std::min(least,n);});}fprintf(stderr,"  sports shops %d, with the hook %d, at least %d in each\n",shops,with,least);check(shops>0 && with==shops,"every sports shop sells the hook");}
        ShopPlace *s=nullptr;for(auto &h:g.houses) if(!s && h.plan && h.plan->shop==SH_CLOTHES) {W.stream({h.plan->entries[0].at.x,h.plan->y,h.plan->entries[0].at.y},{},true);Shopping::each({h.plan->entries[0].at.x,h.plan->y,h.plan->entries[0].at.y},20,[&](ShopPlace &x) {if(!s && x.type==SH_CLOTHES) s=&x;});}
        if(s) {const vec3 in=s->at(s->doorX-1.6f,s->doorZ,.05f);player.toFoot(in,atan2f(s->n.z,s->n.x));mcam.yaw=cam.yaw=hero.yaw;run(.4f);q=Satchel();q.slot[0]=1+find("Jacket")*4;q.num[0]=1;fprintf(stderr,"  in a shop: %d\n",shopping.in!=nullptr);tap(.08f);check(q.worn[0]==q.slot[0],"a short click in the shop puts the jacket on");tap(.08f);check(!q.worn[0],"and off");tap(1.f);check(!q.worn[0],"holding the button only looks at the goods");}
        return 0;
      }
      if(std::getenv("URBAN_CRASH")) {  // crashes, young trees, signs, bikes taken along, the police
        game.mode=Game::PLAY;mcam.mode=1;gEnv.hour=12;front.sky=1;
        auto run=[&](float t) {for(int i=0;i<int(t/DT);i++) game.advance(DT,true);};
        auto view=[&](const std::string &n,vec3 eye,vec3 at) {bareView=true;snapHour=12;snap(n,eye,at);bareView=false;};
        auto empty=[&](int id) {for(auto &o:cars.v) if(o.on && o.id!=id) o.on=false;};
        auto drive=[&](vec3 p,float yaw,float v,int kind=VK_SEDAN) {W.stream(p,{},true);hero.hp=1;hero.dead=false;body.step(DT);player.toFoot(p,yaw);empty(-1);p.y=W.ground(p.x,p.z,p.y+1).y+.3f;const int id=cars.spawn(kind,p,yaw);player.enter(id);hero.veh=id;cars.v[id].driver=DR_PLAYER;player.mode(PM_CAR);mcam.yaw=cam.yaw=yaw;gSwing=0;run(.15f);cars.v[id].v=yawDir(yaw)*v;return id;};
        auto &h=[&]() -> decltype(g.houses[0]) {for(auto &b:g.houses) if(b.plan && b.plan->kind=="house" && b.h>9) for(auto &q:Ropes::sides(b)) {if(q.L<14) continue;const vec2 c=q.o+q.r*(q.L*.5f);bool ok=true;for(float t:{2.f,6.f,10.f,14.f,18.f}) {for(auto &o:g.houses) ok&=!Ropes::inside(o,c+q.n*t);ok&=fabsf(g.at(c.x+q.n.x*t,c.y+q.n.y*t)-b.y)<.5f;}if(ok) return b;}return g.houses[0];}();
        for(float v:{4.f,8.f,14.f,22.f,32.f}) {
          vec3 p;float yaw=0;for(auto &q:Ropes::sides(h)) {if(q.L<14) continue;const vec2 c=q.o+q.r*(q.L*.5f+1.f);p={c.x+q.n.x*8.f,h.y+.2f,c.y+q.n.y*8.f};yaw=atan2f(-q.n.y,-q.n.x);bool ok=true;for(auto &o:g.houses) ok&=!Ropes::inside(o,c+q.n*8.f);if(ok) break;}
          const int id=drive(p,yaw,v);auto &c=cars.v[id];for(int i=0;i<int(2/DT);i++) {empty(id);game.advance(DT,true);}
          fprintf(stderr,"  wall at %.0f m/s: health of the car %.2f, off %x, loose %x, driver %.2f\n",v,c.health,c.broken,c.loose,hero.hp);
        }
        for(int kind=0;kind<2;kind++) {int tried=0;for(size_t i=0;kind?i<g.signs.size():i<g.trees.size();i++) {if(tried>=4) break;const vec2 q=kind?g.signs[i].p:g.trees[i].p;if(!kind && g.trees[i].h>=6) continue;
          float a=-1;for(float t=0;t<TAU;t+=.4f) {bool ok=true;for(float s=-6;s<10;s+=2) {const vec2 e=q+vec2{cosf(t),sinf(t)}*s;for(auto &o:g.houses) ok&=!Ropes::inside(o,e);ok&=fabsf(g.at(e.x,e.y)-g.at(q.x,q.y))<.4f;}if(ok) {a=t;break;}}if(a<0) continue;
          const vec3 d{cosf(a),0,sinf(a)},p=vec3{q.x,g.at(q.x,q.y),q.y}-d*7.f;W.stream(p,{},true);if(W.ray(p+vec3{0,.6f,0},d,6.4f,true)<6.3f) continue;tried++;
          const int id=drive(p,a,14);auto &c=cars.v[id];int pi=-1;for(size_t k=0;k<W.props.size();k++) if(len(flat(W.props[k].p-vec3{q.x,0,q.y}))<.3f && (kind?W.props[k].kind>=PR_ROADSIGN:W.props[k].kind>=PR_SAPLING && W.props[k].kind<PR_ROADSIGN)) pi=int(k);
          if(tried==1) view(kind?"c-sign":"c-tree",vec3{q.x,g.at(q.x,q.y)+2.f,q.y}+vec3{d.z,0,-d.x}*3.f+d*5.f,vec3{q.x,g.at(q.x,q.y)+1.8f,q.y});
          float slow=99;for(int k=0;k<int(.8f/DT);k++) {empty(id);game.advance(DT,true);slow=std::min(slow,len(c.v));if(tried==1 && k==55) view(kind?"c-sign2":"c-tree2",vec3{q.x,g.at(q.x,q.y)+2.f,q.y}+vec3{d.z,0,-d.x}*4.f-d*3.f,vec3{q.x,g.at(q.x,q.y)+1.2f,q.y}+d*2.f);}
          fprintf(stderr,"  %s %zu: prop %d broken %d, from 14 to %.1f m/s, health %.2f, off %x, driver %.2f\n",kind?"sign":"tree",i,pi,pi>=0 && W.props[pi].broken,slow,c.health,c.broken,hero.hp);
        }}
        for(auto &o:cars.v) o.on=false;hero.veh=-1;hero.mode=PM_FOOT;
        const vec3 o{g.spawn.x,g.at(g.spawn.x,g.spawn.y)+.1f,g.spawn.y};
        for(int kind:{int(VK_SPORTBIKE),int(VK_BMX)}) {W.stream(o,{},true);player.toFoot(o,0);empty(-1);const int id=cars.spawn(kind,o+vec3{0,.05f,1.1f},.7f);run(.5f);mcam.yaw=cam.yaw=1.2f;run(.2f);press(K_ACT);const bool got=player.carrying();const vec3 a=hero.p;game.in.down[K_UP]=true;mcam.yaw=cam.yaw=0;run(3);if(got) view(kind==VK_BMX?"c-bmx":"c-moto",hero.p+vec3{2.2f,1.6f,2.6f},hero.p+vec3{0,.9f,0});game.in.down[K_UP]=false;const float far_=len(hero.p-a),by=len(flat(cars.v[id].p-hero.p));press(K_ACT);run(.5f);fprintf(stderr,"  bike %d: taken %d, %.1f m on, %.2f m beside him; put down %d, stands at %.2f of %.2f\n",kind,got,far_,by,!player.carrying(),cars.v[id].p.y,hero.p.y);
          mcam.yaw=cam.yaw=PI/2;run(.2f);press(K_ENTER);run(3.f);fprintf(stderr,"  and he rides it: %d\n",hero.mode==PM_BIKE);if(hero.mode!=PM_FOOT) {press(K_ENTER);run(2);}}
        // the police
        empty(-1);player.toFoot(o,0);hero.heat=0;police.clear();hero.cash=300;run(45);{int n=0;for(auto &q:police.a) n+=q.on && q.role!=AR_THUG;fprintf(stderr,"  officers about after 45 s: %d\n",n);}
        for(float heat:{.9f,1.9f,2.9f}) {hero.busted=hero.dead=false;hero.hp=1;body.step(DT);player.toFoot(o,0);police.clear();hero.heat=heat;police.last=hero.p;police.unseen=0;float t=0;int most=0;float near_=999;for(;t<90 && !hero.busted && hero.heat>0;t+=DT) {hero.hp=1;game.advance(DT,true);int n=0;for(auto &q:police.a) if(q.on && q.role!=AR_THUG && !q.out) n++,near_=std::min(near_,len(q.p-hero.p));most=std::max(most,n);}
          int squads=0;for(auto &q:police.u) squads+=q.on;fprintf(stderr,"  %d stars: caught %d after %.0f s, up to %d officers, closest %.1f m, %d cars, heat now %.1f\n",int(ceilf(heat)),hero.busted,t,most,near_,squads,hero.heat);run(6);}
        hero.busted=hero.dead=false;hero.hp=1;hero.heat=0;police.clear();player.toFoot(o,0);const int c0=thieves.byLaw;int ran=0;for(int k=0;k<4;k++) {thieves.end(0);thieves.next=.1f;for(int i=0;i<int(45/DT);i++) {const int s=thieves.stage;game.advance(DT,true);ran+=s!=Thieves::RUN && thieves.stage==Thieves::RUN;hero.hp=1;}}fprintf(stderr,"  thieves on the run %d, taken by the police %d, away %d\n",ran,thieves.byLaw-c0,thieves.lost);
        return 0;
      }
      if(std::getenv("URBAN_DRIFT")) {  // drifting, the weather, people under roofs
        game.mode=Game::PLAY;mcam.mode=1;gEnv.hour=12;
        auto run=[&](float t) {for(int i=0;i<int(t/DT);i++) game.advance(DT,true);};
        auto dry=[&](float wet,float white) {gEnv.wet=wet;gEnv.white=white;};
        // an open and level place
        vec3 open_{};float best=1e9f;for(size_t l=0;l<gMap.lane.size();l++) for(float d=5;d<gMap.lane[l].len;d+=15) {
          const vec3 p=gMap.at(int(l),d);float bad=0;for(auto &h:g.houses) if(p.x>h.lo.x-55 && p.x<h.hi.x+55 && p.z>h.lo.y-55 && p.z<h.hi.y+55) bad+=5;
          for(int a=0;a<8;a++) for(float r:{20.f,45.f}) bad+=fabsf(g.at(p.x+cosf(a*PI/4)*r,p.z+sinf(a*PI/4)*r)-p.y)*3;
          if(bad<best) best=bad,open_=p;
        }
        fprintf(stderr,"  at %.0f %.0f, badness %.1f\n",open_.x,open_.z,best);
        for(int c=0;c<5;c++) {  // 0 hard turn of the mouse, 1 gentle, 2 hard in the wet, 3 on snow, 4 back and forth
          dry(c==2,c==3);const vec3 p=open_;float yaw=0,far__=0;W.stream(p,{},true);for(float a=0;a<TAU;a+=.13f) {float m=1e9f;for(float e:{0.f,.03f,.5f,1.f,1.4f}) m=std::min(m,W.ray(p+vec3{0,.8f,0}+yawDir(a)*(e>.1f?18.f:0.f),yawDir(a+e),90,true));if(m>far__) far__=m,yaw=a;}fprintf(stderr,"  %.0f m free\n",far__);hero.hp=1;hero.dead=false;player.toFoot(p,yaw);
          for(auto &o:cars.v) o.on=false;for(auto &a:traffic.ag) a.on=false;const int id=cars.spawn(VK_SPORT,p+vec3{0,.3f,0},yaw);if(id<0) {fprintf(stderr,"no car\n");break;}
          player.enter(id);hero.veh=id;cars.v[id].driver=DR_PLAYER;player.mode(PM_CAR);mcam.yaw=cam.yaw=yaw;gSwing=0;run(.2f);auto &v=cars.v[id];v.v=yawDir(yaw)*17.f;
          game.in.down[K_UP]=true;for(int i=0;i<int(.6f/DT);i++) {for(auto &o:cars.v) if(o.on && o.id!=id) o.on=false;v.health=1;game.advance(DT,true);}
          const float v0=len(v.v),y0=v.yaw(),c0=mcam.yaw;float slip=0,camFast=0;bool dr=false;const float amount=c==1?.35f:1.35f;const int n=c==1?60:18;
          for(int i=0;i<n;i++) {game.in.mx=amount/.0032f/Front::gainOf(front.gain)/n;game.advance(DT,true);game.in.mx=0;}
          camFast=wrapPi(mcam.yaw-c0);float tm=0,end=-1;
          for(int i=0;i<int(4/DT);i++) {for(auto &o:cars.v) if(o.on && o.id!=id) o.on=false;const float sv_=len(v.v),yb=v.yaw(),cy_=wrapPi(atan2f(v.v.z,v.v.x)-yb);game.advance(DT,true);tm+=DT;const vec3 f=flat(v.v);if(c==1 && (sv_-len(v.v)>2 || (i%24==0 && i<300))) fprintf(stderr,"    %.2f s: %.1f -> %.1f m/s, slip %.2f, yaw off %.2f, hit %.1f %.2f s ago\n",tm,sv_,len(v.v),cy_,wrapPi(yb-y0),v.hitV,v.hitT);if(len(f)>2) slip=std::max(slip,fabsf(wrapPi(atan2f(f.z,f.x)-v.yaw())));dr|=player.drifts;if(end<0 && fabsf(wrapPi(v.yaw()-y0)-amount)<.12f && !player.drifts) end=tm;
            if(c==4 && i==60 && std::getenv("URBAN_SNAP")) {bareView=true;snapHour=12;snap("d-drift",v.p-yawDir(y0)*7.f+vec3{0,3,0},v.p+vec3{0,.5f,0});bareView=false;}}
          fprintf(stderr,"  case %d: %.1f m/s, camera at once %.2f of %.2f, drift %d, widest angle %.0f deg, turned %.2f, straight again after %.1f s, now %.1f m/s, up %.2f, camera behind by %.2f\n",c,v0,camFast,amount,dr,slip*57.3f,wrapPi(v.yaw()-y0),end,len(v.v),v.up().y,wrapPi(mcam.yaw-v.yaw()));
          game.in.down[K_UP]=false;
        }
        for(auto &o:cars.v) o.on=false;hero.veh=-1;hero.mode=PM_FOOT;dry(0,0);
        // the weather, seen and measured
        const char *nm[]={"","clear","rain","fog","cloudy","storm","snow"};
        vec3 at{};float yawAt=0;for(auto &b:g.houses) if(b.plan && b.plan->shop>=0 && b.plan->n*b.plan->f>3.55f) {const auto &e=b.plan->entries[0];const vec3 o{e.at.x+e.n.x*5,b.plan->y,e.at.y+e.n.y*5};if(fabsf(g.at(o.x,o.z)-b.plan->y)<.7f) {fprintf(stderr,"  shop %s kind %s, %d floors of %.1f\n",b.id.c_str(),b.plan->kind.c_str(),b.plan->n,b.plan->f);at=o;at.y=g.at(o.x,o.z)+.05f;yawAt=atan2f(e.n.y,e.n.x)+PI;break;}}
        for(int k:{2,5,6}) {
          W.stream(at,{},true);player.toFoot(at,yawAt);gEnv.hour=k==5?21.f:13.f;life.reset();front.sky=k;run(k==6?45:k==2?40:18);
          int brolly=0,under=0,all=0,going=0;for(int i=0;i<NPC_N;i++) if(life.npc[i].on) {all++;brolly+=(life.npc[i].kit&KT_UMBRELLA)!=0;under+=life.npc[i].dry && life.npc[i].mode==Life::M_ACT;going+=life.npc[i].dry && life.npc[i].mode==Life::M_GO;}
          fprintf(stderr,"  %s: rain %.2f wet %.2f snow %.2f white %.2f cloud %.2f; people %d, umbrellas %d, under a roof %d and %d on the way, %zu places; wall %.2f road %.2f\n",nm[k],gEnv.rain,gEnv.wet,gEnv.snow,gEnv.white,gEnv.cloud,all,brolly,under,going,life.roofs.size(),gEnv.hold(),gEnv.tread());
          mcam.mode=1;mcam.yaw=cam.yaw=yawAt+.5f;mcam.pitch=.1f;View v=game.advance(DT,true);if(k==5) gEnv.flash=0;
          const vec3 f=yawDir(yawAt),s{-f.z,0,f.x};v.eye=at-f*(k==6?14.f:2.f)+s*(k==6?16.f:3.f)+vec3{0,k==6?6.f:2.2f,0};v.at=at+f*4.f+vec3{0,1.6f,0};if(k==6) v.at=v.eye+norm(f*-1.f+s*.5f)*10.f-vec3{0,2.f,0};v.fov=1.1f;
          bareView=true;for(int i=0;i<3;i++) game.draw(v,DT,0,960,540,1);bareView=false;std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int y=0;y<540;y++) memcpy(&fl[y*960*4],&px[(539-y)*960*4],960*4);auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),960*4);if(auto pr=std::getenv("URBAN_SNAP")) SDL_SaveBMP(sf,(std::string(pr)+"w-"+nm[k]+".bmp").c_str());SDL_DestroySurface(sf);
        }
        front.sky=1;for(float h:{8.f,13.f,17.f,23.f,3.f}) {gEnv.hour=h;gEnv.rain=gEnv.snow=0;life.reset();run(8);int n=0;for(int i=0;i<NPC_N;i++) n+=life.npc[i].on;fprintf(stderr,"  %02.0f h: %d people close by, share %.2f\n",h,n,Life::crowd());}
        return 0;
      }
      if(std::getenv("URBAN_ROPE")) {  // ropes, the hook, falls and wounds
        if(std::getenv("URBAN_WET")) gEnv.wet=1;
        game.mode=Game::PLAY;mcam.mode=1;gEnv.hour=11;
        auto shot=[&](const std::string &n) {View v=game.advance(DT,true);for(int i=0;i<2;i++) game.draw(v,DT,0,960,540,1);std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int y=0;y<540;y++) memcpy(&fl[y*960*4],&px[(539-y)*960*4],960*4);auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),960*4);if(auto pr=std::getenv("URBAN_SNAP")) SDL_SaveBMP(sf,(std::string(pr)+"r-"+n+".bmp").c_str());SDL_DestroySurface(sf);};
        auto run=[&](float t) {for(int i=0;i<int(t/DT);i++) game.advance(DT,true);};
        auto face=[&](vec3 d) {mcam.yaw=cam.yaw=atan2f(d.z,d.x);hero.look=norm(d);hero.yaw=mcam.yaw;};
        auto put=[&](vec3 p,vec3 d) {W.stream(p,{},true);player.toFoot(p,atan2f(d.z,d.x));life.reset();face(d);run(.3f);face(d);};
        auto view=[&](const std::string &n,vec3 eye,vec3 at) {bareView=true;snapHour=11;snap(n,eye,at);bareView=false;};
        {const auto t0=std::chrono::steady_clock::now();ropes.plan();fprintf(stderr,"  planned in %.0f ms, %zu ropes\n",std::chrono::duration<float,std::milli>(std::chrono::steady_clock::now()-t0).count(),ropes.all.size());}
        int roofOk=0,roofN=0,winOk=0,winN=0;
        for(size_t i=0;i<ropes.all.size();i++) {
          const Rope r=ropes.all[i];if(r.post0?roofN>=4:winN>=4) continue;
          const vec3 d=norm(flat(r.b-r.a));W.stream(r.a,{},true);
          if(r.post0) {vec3 p=r.a-d*.6f;p.y=r.a.y-1.f;put(p,d);} else {put(r.a+d*2.f-vec3{0,1,0},d);player.mountRope(int(i),.15f);}
          if(r.post0) press(K_ACT);
          const bool on=player.act==Player::A_ROPE;int k=0;bool pic=false;
          for(;k<int(40/DT) && player.act==Player::A_ROPE;k++) {face(d);game.in.down[K_UP]=true;game.advance(DT,true);if(!pic && player.ropeU>.45f && (r.post0?roofN<2:winN<1)) {pic=true;const vec3 t{-d.z,0,d.x};view(r.post0?"r-walk"+std::to_string(roofN):"r-window",hero.p+t*4.5f-d*3.f+vec3{0,2.2f,0},hero.p+vec3{0,.9f,0});}}
          game.in.down[K_UP]=false;run(.8f);
          if(r.post0) {roofN++;const bool ok=on && player.ground && fabsf(hero.p.y-(r.b.y-1))<.8f && len(flat(hero.p-r.b))<2.5f;roofOk+=ok;if(!ok) fprintf(stderr,"  roof rope %zu: on %d act %d ground %d y %.1f of %.1f, %.1f m from the end\n",i,on,int(player.act),player.ground,hero.p.y,r.b.y-1,len(flat(hero.p-r.b)));}
          else {winN++;const bool ok=player.act==Player::A_HANG || player.act==Player::A_PERCH;winOk+=ok;if(!ok) fprintf(stderr,"  window rope %zu: act %d y %.1f of %.1f, u %.2f\n",i,int(player.act),hero.p.y,r.b.y,player.ropeU);}
        }
        check(roofN>2 && roofOk==roofN,"from roof to roof");check(winN>2 && winOk>=winN-1,"from window to window");
        // the hook
        int up=0,hung=0,tried=0;
        for(auto &b:g.houses) {
          if(tried>=7) break;
          if(!b.plan || b.plan->kind!="house" || b.h<11 || b.h>19 || b.plan->shop>=0) continue;
          for(auto &q:Ropes::sides(b)) {
            if(q.L<8) continue;
            const vec2 c=q.o+q.r*(q.L*.5f),o=c+q.n*7.f;bool free=true;for(float t:{1.f,3.f,5.f,7.f,8.5f}) for(auto &h:g.houses) free&=!Ropes::inside(h,c+q.n*t);if(!free) continue;
            vec3 p{o.x,g.at(o.x,o.y)+.1f,o.y};const vec3 n{q.n.x,0,q.n.y};put(p,n*-1.f);
            const float top=b.y+b.h;if(top-hero.p.y>20) break;
            for(int kind=0;kind<2;kind++) {
              put(p,n*-1.f);hero.hp=1;const vec3 goal{c.x,kind?top-1.f:b.y+6.3f,c.y};for(int k=0;k<8;k++) {const vec3 e=player.camEye;hero.look=norm(goal-e);mcam.yaw=cam.yaw=atan2f(hero.look.z,hero.look.x);mcam.pitch=asinf(hero.look.y);game.advance(DT,true);}
              hero.look=norm(goal-player.camEye);ropes.held=-1;player.hook();
              if(ropes.held<0) {fprintf(stderr,"  %s kind %d: no hold\n",b.id.c_str(),kind);continue;}
              const bool edge=ropes.all[ropes.held].edge;run(.4f);if(tried==0 && kind==0) view("r-held",hero.p+n*3.f+vec3{n.z,0,-n.x}*3.f+vec3{0,2,0},hero.p-n*3.f+vec3{0,3,0});
              const vec3 a=ropes.all[ropes.held].a;player.hook();const Rope r=ropes.all.back();put(vec3{a.x,hero.p.y,a.z}+n*.75f,n*-1.f);press(K_ACT);const bool on=player.act==Player::A_ROPE;int k=0;bool pic=false;const float y0=hero.p.y;if(!on) {float u=0;fprintf(stderr,"  not on: a %.1f %.1f %.1f b %.1f %.1f %.1f he %.1f %.1f %.1f act %d near %d\n",r.a.x,r.a.y,r.a.z,r.b.x,r.b.y,r.b.z,hero.p.x,hero.p.y,hero.p.z,int(player.act),ropes.near(hero.p,u));}
              for(;k<int(45/DT) && player.act==Player::A_ROPE && (kind || hero.p.y<a.y-1.95f);k++) {game.in.down[K_UP]=true;game.advance(DT,true);if(!pic && tried<2 && hero.p.y>y0+3) {pic=true;view("r-climb"+std::to_string(tried*2+kind),hero.p+n*3.2f+vec3{n.z,0,-n.x}*2.f+vec3{0,1.8f,0},hero.p+vec3{0,1,0});}}
              game.in.down[K_UP]=false;run(1.2f);
              if(!kind) hung+=on && hero.p.y>y0+2.5f;else up+=on && edge && fabsf(hero.p.y-top)<.5f && player.ground;
              if(kind && !(on && edge && fabsf(hero.p.y-top)<.5f)) fprintf(stderr,"  %s: hook %.1f loose %d on %d edge %d y %.1f, roof %.1f, act %d\n",b.id.c_str(),a.y,r.loose,on,edge,hero.p.y,top,int(player.act));
              if(player.onWall()) player.letGo(n,0);
            }
            tried++;break;
          }
        }
        fprintf(stderr,"  hook: %d tries, %d on the free line, %d up to the roof\n",tried,hung,up);check(tried>2 && hung>=tried-1 && up>=tried-1,"the hook");
        // from an aerial to the house next door
        int tied=0,crossed=0,seen=0;
        for(size_t i=0;i<ropes.all.size() && seen<14 && crossed<2;i++) {
          const Rope r=ropes.all[i];if(!r.post0) continue;W.stream(r.a,{},true);int s=-1;float bd=16;
          for(size_t k=0;k<W.sol.size();k++) {const Solid &q=W.sol[k];if(q.t!=SOL_CYL || q.hx>.055f || q.yb<r.a.y+1 || q.y0>r.a.y) continue;const float d=len(vec2{q.cx-r.a.x,q.cz-r.a.z});if(d<bd) bd=d,s=int(k);}
          if(s<0) continue;
          seen++;const Solid q=W.sol[s];const vec3 to=flat(r.b-r.a);vec3 p{q.cx+norm(to).x*.7f,r.a.y-1,q.cz+norm(to).z*.7f};put(p,to);
          Rope h;h.mine=true;h.na=norm(to)*-1.f;h.a=vec3{r.b.x,r.b.y-.95f,r.b.z}+h.na*.72f;h.edge=true;h.b=hero.p;h.born=gTime-1;ropes.all.push_back(h);ropes.held=int(ropes.all.size())-1;player.hook();
          const bool t=ropes.held<0 && !ropes.all.back().loose;if(!t) {ropes.held=-1;ropes.all.pop_back();continue;}
          tied++;if(tied==1) {const vec3 c=hero.p;const vec3 n=norm(to);view("r-aerial",c-n*4.5f+vec3{n.z,0,-n.x}*4.f+vec3{0,3.2f,0},c+n*3.f+vec3{0,.8f,0});}
          float u=0;const int id=int(ropes.all.size())-1;player.mountRope(id,.9f);for(int k=0;k<int(40/DT) && player.act==Player::A_ROPE;k++) {face(ropes.all[id].a-ropes.all[id].b);game.in.down[K_UP]=true;game.advance(DT,true);}(void)u;
          game.in.down[K_UP]=false;run(1);crossed+=player.ground && fabsf(hero.p.y-(r.b.y-1))<.8f;
        }
        fprintf(stderr,"  tied to an aerial %d times, crossed %d\n",tied,crossed);check(tied>0 && crossed>0,"a line from an aerial to the next house");
        // falls
        put({g.spawn.x,g.at(g.spawn.x,g.spawn.y)+.1f,g.spawn.y},{1,0,0});const vec3 o=hero.p;
        auto drop=[&](float h,bool roll) {hero.hp=1;body.step(DT);game.advance(DT,true);player.toFoot(o,0);run(.1f);hero.p=o+vec3{0,h,0};player.fall();bool hit=false;for(int i=0;i<int(4/DT) && !hero.dead;i++) {if(roll && !hit && player.act==Player::A_AIR && hero.p.y<o.y+1.6f) game.in.hit[K_DOWN]=hit=true;game.advance(DT,true);}return hero.hp;};
        for(float h:{3.f,4.5f,6.f,8.f,11.f}) {const float a=drop(h,false),l=body.legs(),b=drop(h,true);fprintf(stderr,"  fall of %.1f m: %.2f left, legs %.2f; with a roll %.2f\n",h,a,l,b);if(h==6) check(b>a+.05f && l<.9f,"a roll helps, and it is the legs that are hurt");}
        hero.hp=1;hero.dead=false;body.step(DT);player.toFoot(o,0);run(.5f);hero.hurt(.35f,Limbs::LEGS);body.step(DT);game.in.down[K_UP]=game.in.down[K_SPRINT]=true;run(1.5f);const float slow=len(hero.v);game.in.down[K_UP]=game.in.down[K_SPRINT]=false;
        q=Satchel();q.slot[0]=1+find("Bandage")*4;q.num[0]=3;q.slot[1]=1+find("Grapple hook")*4;q.slot[2]=1+find("Bread")*4;hero.hurt(.08f,Limbs::ARM_R);hero.hurt(.2f,Limbs::HEAD);hero.hitAt=Limbs::HEAD;game.advance(DT,true);run(.6f);shot("hud");
        press(K_AIM);check(q.screen==4,"a bandage asks where");shot("heal");const float hp=hero.hp;const int k0=BodyView::under();press(K_FIRE);check(k0>=0 && body.miss[k0]==0 && hero.hp>hp && hero.hp<1 && q.count(0)==2,"and heals that part only");
        while(q.screen==4 && q.count(0)) {int w=-1;for(int k=0;k<Limbs::N;k++) if(body.miss[k]>0) w=k;if(w<0) break;const auto R=BodyView::rect(w,ink.W*.5f,150,BodyView::BIG);q.cur={R.x+R.w*.5f,R.y+R.h*.5f};press(K_FIRE);}
        body.numb=0;run(1);fprintf(stderr,"  with hurt legs %.1f m/s, now %.2f health\n",slow,hero.hp);check(slow<5.5f,"hurt legs are slow");
        q.sel=1;run(.3f);shot("hook");
        return 0;
      }
      if(std::getenv("URBAN_FRONT")) {  // the fronts of the houses, the pillars, the way on the map, cars by the hour
        using T=Kit::OsmTile;int nf[3]={},np=0;for(auto &b:g.houses) if(b.plan && b.plan->kind=="house") nf[T::frontOf(b)]++,np+=T::pillared(b);
        fprintf(stderr,"  houses with floors: stone %d, glass %d, smooth %d; with pillars %d\n",nf[0],nf[1],nf[2],np);
        game.mode=Game::PLAY;int pics[3]={},climbed=0,tried=0;
        for(auto &b:g.houses) {
          if(!b.plan || b.plan->kind!="house" || !T::pillared(b) || tried>=(std::getenv("URBAN_ONLY")?2:5) || b.h<9) continue;
          const vec2 o{(b.lo.x+b.hi.x)/2,(b.lo.y+b.hi.y)/2};vec3 at{b.hi.x+3,0,o.y};at.y=g.at(at.x,at.z)+.1f;player.toFoot(at,0);W.stream(at,{},true);
          Shaft s;bool have=false;for(Tile *t:W.houseTile) if(t->state==Tile::LIVE) for(auto &q:t->shafts) if(!have && q.p.x>b.lo.x-1 && q.p.x<b.hi.x+1 && q.p.z>b.lo.y-1 && q.p.z<b.hi.y+1) {s=q;have=true;}
          if(!have) continue;
          tried++;vec3 f=s.p+s.n*.9f;f.y=W.ground(f.x,f.z,s.p.y+1.5f).y+.05f;player.toFoot(f,atan2f(-s.n.z,-s.n.x));hero.look=s.n*-1.f;mcam.yaw=cam.yaw=hero.yaw;for(int i=0;i<30;i++) game.advance(DT,true);
          const float y0=hero.p.y;press(K_OLLIE);const bool in=player.act==Player::A_BRACE;int i=0;
          for(;i<int(60/DT) && (player.onWall() || player.act==Player::A_CLIMB);i++) {game.in.down[K_UP]=true;game.advance(DT,true);if(tried<3 && hero.p.y>y0+3.2f && pics[2]<tried) {pics[2]=tried;game.in.down[K_UP]=false;const vec3 t{s.n.z,0,-s.n.x};mcam.mode=1;bareView=true;snap("brace-"+std::to_string(tried),hero.p+s.n*3.2f+t*1.6f+vec3{0,1.6f,0},hero.p+vec3{0,1.f,0});bareView=false;}}
          game.in.down[K_UP]=false;for(int k=0;k<60;k++) game.advance(DT,true);
          fprintf(stderr,"  %s front %d: in %d, from %.1f to %.1f, roof %.1f, %.0f s, act %d ground %d\n",b.id.c_str(),int(T::frontOf(b)),in,y0,hero.p.y,s.y1,i*DT,int(player.act),player.ground);
          climbed+=in && fabsf(hero.p.y-s.y1)<.4f && player.ground;
          if(tried<=3) {bareView=true;const float d=11;snap("front-p"+std::to_string(tried),s.p+s.n*d+vec3{s.n.z*d*.4f,2.5f,-s.n.x*d*.4f},s.p+vec3{0,b.h*.42f,0});bareView=false;}
        }
        check(tried>1 && climbed==tried,"he climbs between the pillars on to the roof");
        for(int kind:{1,2}) for(auto &b:g.houses) {
          if(!b.plan || b.plan->kind!="house" || T::frontOf(b)!=kind || T::pillared(b) || b.h<14 || pics[kind-1]>=2 || b.plan->entries.empty()) continue;
          const auto &e=b.plan->entries[0];const vec3 n{e.n.x,0,e.n.y},c{e.at.x,b.y,e.at.y};if(!g.houses.size()) break;
          vec3 at=c+n*4.f;at.y=g.at(at.x,at.z)+.1f;player.toFoot(at,0);W.stream(at,{},true);pics[kind-1]++;const float d=b.h*.8f+7;bareView=true;snap("front-"+std::to_string(kind)+std::to_string(pics[kind-1]),c+n*d+vec3{n.z*d*.45f,3,-n.x*d*.45f},c+vec3{0,b.h*.4f,0});bareView=false;
        }
        {const vec3 a{9.8f,0,-20},bs[]={{-600,0,300},{700,0,-300},{200,0,1500},{-300,0,-500}};int ok=0;for(vec3 b:bs) {auto w=Pavement::route(g,a,b);float L=0;for(size_t i=0;i+1<w.size();i++) L+=len(flat(w[i+1]-w[i]));fprintf(stderr,"  way: %zu points, %.0f m, straight %.0f m\n",w.size(),L,len(flat(b-a)));ok+=w.size()>5 && L<3*len(flat(b-a));}check(ok==4,"a way along the streets");}
        player.toFoot({g.spawn.x,g.at(g.spawn.x,g.spawn.y)+.2f,g.spawn.y},0);W.stream(hero.p,{},true);gDash.pinOn=true;gDash.pin={-600,0,300};
        {gEnv.hour=12;for(int i=0;i<120;i++) game.advance(DT,true);auto shot=[&](const std::string &n) {View v=game.advance(DT,true);for(int i=0;i<4;i++) {game.draw(v,DT,0,960,540,1);std::this_thread::sleep_for(std::chrono::milliseconds(150));}std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int y=0;y<540;y++) memcpy(&fl[y*960*4],&px[(539-y)*960*4],960*4);auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),960*4);if(auto pr=std::getenv("URBAN_SNAP")) SDL_SaveBMP(sf,(std::string(pr)+n+".bmp").c_str());SDL_DestroySurface(sf);};
         gDash.pinOn=true;gDash.pin={-420,0,260};satchel=Satchel();shot("way-hud");satchel.map=true;shot("way-map0");shot("way-map");press(K_PAUSE);satchel.map=false;game.mode=Game::PLAY;}
        if(!std::getenv("URBAN_ONLY")) for(float h:{8.f,13.f,23.f,2.f}) {gEnv.hour=h;for(int i=0;i<int(50/DT);i++) {gEnv.hour=h;game.advance(DT,true);hero.hp=1;}int n=0,bus=0;for(auto &a:traffic.ag) if(a.on && a.st==Traffic::T_DRIVE) n++,bus+=a.kind==VK_BUS;fprintf(stderr,"  %02.0f h: %d vehicles, %d buses\n",h,n,bus);}
        return 0;
      }
      if(std::getenv("URBAN_CARPIC")) {
        int n=0;for(int kind:{int(VK_CAB),int(VK_COMPACT),int(VK_SUV),int(VK_SPORT),int(VK_VAN),int(VK_BUS)}) {const vec3 o=hero.p;const int id=cars.spawn(kind,{o.x+9,g.at(o.x+9,o.z)+.3f,o.z},.6f);if(id<0) continue;for(int i=0;i<90;i++) game.advance(DT,true);const vec3 v=cars.v[id].p;const float L=kind==VK_BUS?1.9f:1;bareView=true;snapHour=10;snap("carpic-"+std::to_string(n++),v+vec3{3.6f*L,1.5f*L,2.6f*L},v+vec3{0,.1f,0});bareView=false;cars.remove(id);}
        return 0;
      }
      if(std::getenv("URBAN_SHADE")) {  // the shadow of a car by the hour, on the road and on grass
        for(int place=0;place<2;place++) {
          vec3 o=hero.p;if(place) {for(int k=0;k<4000;k++) {const vec3 t{hero.p.x+(k%63-31)*2.f,0,hero.p.z+(k/63-31)*2.f};if(len(t-flat(hero.p))>25 && W.ground(t.x,t.z,g.at(t.x,t.z)+1).surf==SF_GRASS) {o={t.x,g.at(t.x,t.z)+.1f,t.z};break;}}W.stream(o,{},true);}
          const int id=cars.spawn(VK_CAB,{o.x+6,g.at(o.x+6,o.z)+.3f,o.z},.4f);if(id<0) continue;
          for(float h:{6.3f,8.f,10.f,13.f,17.f}) {gEnv.hour=h;gEnv.rain=gEnv.wet=gEnv.fog=0;for(int i=0;i<120;i++) game.advance(DT,true);snapHour=h;gEnv.hour=h;const vec3 v=cars.v[id].p;bareView=true;snap("shade-"+std::to_string(place)+"-"+std::to_string((int)h),v+vec3{-6.5f,4.2f,5.f},v+vec3{0,.4f,0});bareView=false;}
          cars.remove(id);
        }
        return 0;
      }
      if(std::getenv("URBAN_ALT")) {  // ALT on foot, from the key to the step
        game.mode=Game::PLAY;for(int i=0;i<60;i++) game.advance(DT,true);
        Held h;const vec3 a=hero.p,f=norm(flat(hero.look));h.set(SRC_ALT,true,game.in);for(int i=0;i<int(1.5f/DT);i++) game.advance(DT,true);
        const float d=dot(hero.p-a,f),turn=dot(yawDir(hero.yaw),f);h.set(SRC_ALT,false,game.in);for(int i=0;i<40;i++) game.advance(DT,true);const vec3 b=hero.p;for(int i=0;i<60;i++) game.advance(DT,true);
        fprintf(stderr,"  went %.2f m, faces ahead %.2f\n",d,turn);check(d<-1 && turn>.9f,"ALT walks backwards, looking ahead");check(len(hero.p-b)<.05f,"and stops when it is let go");return 0;
      }
      if(std::getenv("URBAN_WET")) {
        {bool wet=false;for(float d=0;d<3000 && !wet;d+=6) for(int k=0;k<8 && !wet;k++) {const vec3 t{hero.p.x+cosf(k*PI/4)*d,0,hero.p.z+sinf(k*PI/4)*d};if(waterY(t.x,t.z)>-90 && waterY(t.x,t.z)>g.at(t.x,t.z)+1.8f) {W.stream(t,{},true);player.toFoot({t.x,waterY(t.x,t.z)-.8f,t.z},0);wet=true;}}
         fprintf(stderr,"  water %d at %.0f %.0f %.1f, ground %.1f\n",wet,hero.p.x,hero.p.z,waterY(hero.p.x,hero.p.z),g.at(hero.p.x,hero.p.z));for(int i=0;i<240;i++) game.advance(DT,true);q.slot[0]=1+find("Bandage")*4;hero.hp=.5f;q.sel=0;check(hero.mode==PM_SWIM,"he swims");mcam.turned=-1;press(K_COUNT-1);game.advance(DT,true);q.sel=0;press(K_AIM);check(hero.hp>.9f,"pockets work in the water");}
        return 0;
      }
      // the screens of the telephone, the laptop and the game console
      if(std::getenv("URBAN_GADGET")) {
        auto code=[&](const char *n,int v=0) {return 1+find(n)*4+v;};
        auto shot=[&](const std::string &n) {View v=game.advance(DT,true);game.draw(v,DT,0,960,540,1);game.draw(v,DT,0,960,540,1);std::vector<unsigned char> px(960*540*4),fl(px.size());glReadPixels(0,0,960,540,GL_RGBA,GL_UNSIGNED_BYTE,px.data());for(int y=0;y<540;y++) memcpy(&fl[y*960*4],&px[(539-y)*960*4],960*4);auto sf=SDL_CreateSurfaceFrom(960,540,SDL_PIXELFORMAT_RGBA32,fl.data(),960*4);if(auto pr=std::getenv("URBAN_SNAP")) SDL_SaveBMP(sf,(std::string(pr)+"g-"+n+".bmp").c_str());SDL_DestroySurface(sf);};
        q=Satchel();q.pack=1;hero.cash=300;photos.open("Z:/tmp/w/album");
        q.slot[0]=code("Mobile phone");q.slot[1]=code("Laptop");q.slot[2]=code("Game cartridge");q.slot[3]=code("Camera, unpacked");q.slot[4]=code("Video camera");q.slot[7]=code("Football");
        q.sel=3;press(K_AIM);shot("snap");press(K_AIM);shot("snap2");check(photos.files.size()>=2 && photos.mine(1)>=0,"the camera keeps its photos");
        q.sel=0;press(K_FIRE);check(q.screen==1,"left button opens the telephone");shot("phone");
        using G=GadgetView;
        G::press(G::CAMERA);shot("phonecam");const size_t had=photos.files.size();press(K_FIRE);shot("phoneshot");check(photos.files.size()==had+1,"the telephone takes photos");
        press(K_ACT);check(film.on,"and films");shot("film");for(int i=0;i<30;i++) {mcam.yaw+=.02f;View v=game.advance(DT,true);game.draw(v,.034f,0,1280,720,1);}press(K_ACT);check(!film.on && film.ok,"which are saved");
        press(K_AIM);check(q.app==0 && q.screen==1,"right button goes back");
        for(int a:{int(G::PHOTOS),int(G::MUSIC),int(G::GAMES),int(G::SHOP),int(G::NEWS)}) {G::press(a);shot("phone-"+std::to_string(a));G::press(G::BACK);}
        G::press(G::SONG+ST_BLUE);check(snd.pocket==ST_BLUE && snd.station==ST_BLUE,"music");G::press(G::SONG);check(!snd.pocket,"stops");
        press(K_MUSIC);check(!q.screen,"B puts it away");
        q.sel=1;press(K_FIRE);check(q.screen==2,"the laptop");shot("lap");for(int a:{int(G::PHOTOS),int(G::MUSIC),int(G::SHOP)}) {G::press(a);shot("lap-"+std::to_string(a));if(a==G::SHOP) {const long c=hero.cash;G::press(G::GOODS_+find("Tulips"));check(hero.cash==c-10 && q.has(code("Tulips",0))+q.has(code("Tulips",1))+q.has(code("Tulips",2))+q.has(code("Tulips",3)),"the shop delivers");}G::press(G::BACK);}press(K_MUSIC);
        q.sel=2;press(K_FIRE);check(q.screen==3,"the console");for(int k=0;k<3;k++) {G::press(G::GAME+k);for(int i=0;i<90;i++) {if(k==0 && i==70) game.in.hit[K_UP]=true;if(k==2) game.in.down[K_LEFT]=i>40;game.advance(DT,true);}game.in.down[K_LEFT]=false;shot("game-"+std::to_string(k));check(arcade.game==k,"a game");for(int i=0;i<3000 && !arcade.over;i++) arcade.step(game.in,.02f);check(k==1 || arcade.over,"it can be lost");G::press(G::BACK);}press(K_MUSIC);
        q.sel=4;press(K_AIM);check(film.on,"the video camera");q.sel=5;press(K_X);check(!film.on,"put away, it stops");
        {const char *n[]={"Headphones","Headphones, unpacked","Camera","Building blocks","Bread","Mineral water","Teddy bear","Roses","Sports shoes","Jacket","Bandage","Board game","Novel","T-shirt","Doughnut","Cap","Milk","Tin of beans"};int at=7;for(auto w:n) if(find(w)>=0) q.slot[at++]=code(w,at%4);}press(K_MUSIC);q.cur=SatchelView::at(Satchel::ALL)+vec2{20,20};shot("pack");shot("pack");press(K_FIRE);check(missions.notebook && photos.page,"a photo is enlarged");shot("photo");missions.notebook=photos.page=false;
        {const float x=hero.p.x,z=hero.p.z;for(int i=0;i<30;i++) game.advance(DT,true);game.in.hit[K_LEFT]=true;const vec3 a=hero.p;const vec3 f=norm(flat(hero.look));for(int i=0;i<60;i++) game.advance(DT,true);const vec3 d=hero.p-a;fprintf(stderr,"  dodge: side %.2f ahead %.2f\n",dot(d,vec3{-f.z,0,f.x}),dot(d,f));for(int i=0;i<60;i++) game.advance(DT,true);game.in.hit[K_DOWN]=true;const vec3 b=hero.p;for(int i=0;i<200;i++) game.advance(DT,true);fprintf(stderr,"  roll: ahead %.2f\n",dot(hero.p-b,f));(void)x;(void)z;}
        return 0;
      }
      // the wheel, and what the things are for
      {
        q=Satchel();auto code=[&](const char *n,int v=0) {return 1+find(n)*4+v;};
        const char *all[]={"Mineral water","Bandage","T-shirt","Football","Tulips","Jeans","Mobile phone"};for(int i=0;i<7;i++) q.slot[i]=code(all[i],1);
        o.y=g.at(o.x,o.z)+.1f;W.stream(o,{},true);player.toFoot(o,0);hero.look={1,0,0};mcam.yaw=0;
        for(int i=0;i<40;i++) game.advance(DT,true);
        mcam.wheel(-1);game.advance(DT,true);check(q.sel==1,"the wheel goes to the next pocket");mcam.wheel(1);game.advance(DT,true);check(q.sel==0,"and back");mcam.wheel(1);game.advance(DT,true);check(q.sel==6,"and round the end");mcam.wheel(-1);game.advance(DT,true);
        hero.has[1]=true;for(int k:{K_1,K_2,K_3,K_4,K_5}) press(k);check(q.sel==0,"the number keys leave the pocket alone");press(K_1);
        hero.stamina=.2f;hero.hp=.4f;press(K_AIM);check(!q.slot[0] && hero.stamina>.8f && hero.hp<.45f,"water refreshes and does not heal");
        mcam.wheel(-1);game.advance(DT,true);snap("held-bandage",hero.p+vec3{1.9f,1.5f,1.1f},hero.p+vec3{0,1,0});press(K_AIM);check(!q.slot[1] && hero.hp>.85f,"a bandage heals");
        mcam.wheel(-1);game.advance(DT,true);press(K_AIM);for(int i=0;i<9;i++) game.advance(DT,true);check(q.slot[2] && q.worn[0]==q.slot[2] && !player.look.hero,"the shirt is on");
        mcam.wheel(-3);game.advance(DT,true);q.sel=5;press(K_AIM);check(q.worn[1]==q.slot[5],"the jeans are on");q.sel=3;q.shownT=2;
        snap("held-ball",hero.p+vec3{2.1f,1.5f,.9f},hero.p+vec3{0,1,0});
        mcam.mode=1;const char *hold[]={"Football","Tulips","Jacket","Bread","Laptop","Mineral water"};const int keep=q.slot[3];for(int i=0;i<6;i++) {q.slot[3]=code(hold[i],1);snap("hand-"+std::to_string(i),hero.p+vec3{1.9f,1.5f,1.1f},hero.p+vec3{0,1,0});}q.slot[3]=keep;mcam.mode=0;
        q.sel=2;press(K_AIM);check(!q.worn[0] && player.look.hero,"the shirt is off again");
        q.sel=3;press(K_AIM);check(!q.slot[3] && things.ball.size()==1,"the ball is thrown");float low=1e9f,high=0;for(int i=0;i<int(6/DT);i++) {game.advance(DT,true);if(things.ball.empty()) break;const vec3 b=things.ball[0].p;low=std::min(low,b.y-g.at(b.x,b.z));high=std::max(high,len(b-hero.p));}
        check(things.ball.size()==1 && low>-.1f && high>4 && len(things.ball[0].v)<1.5f,"it flies, bounces and comes to rest");fprintf(stderr,"  %.1f m away, lowest %.2f\n",high,low);
        {const vec3 b=things.ball[0].p;player.toFoot({b.x-.7f,g.at(b.x,b.z)+.05f,b.z},0);for(int i=0;i<20;i++) game.advance(DT,true);press(K_ACT);check(things.ball.empty() && q.slot[3]==code("Football",1),"and is picked up");}
        int who=-1;for(int i=0;i<NPC_N;i++) {auto &n=life.npc[i];if(n.on && n.rag<0 && !n.puppet && n.mode==Life::M_WALK) {who=i;break;}}
        if(who>=0) {const vec3 a=life.npc[who].p;player.toFoot(a+vec3{1.2f,.05f,0},0);q.sel=4;press(K_AIM);check(!q.slot[4],"flowers are given to somebody");}
        q.sel=6;press(K_AIM);check(things.torch,"the telephone is a torch");
        for(int i=0;i<GOOD_N;i++) {q.slot[0]=1+i*4;q.sel=0;q.map=false;const char *v=things.verb(0);if(GOODS[i].shop==SH_GROCER || GOODS[i].shop==SH_CHEMIST || GOODS[i].shop==SH_N) fprintf(stderr,"  %s: %s\n",GOODS[i].name,v);things.act(0);things.ball.clear();q.screen=0;}q.map=false;q.slot[0]=0;
        hero.hp=1;
        snd.music=true;
      }
      // the lettering
      auto look=[&](const char *n,vec2 at,float yaw_,float dist,float h,float to) {W.stream({at.x,g.at(at.x,at.y),at.y},{},true);const float y=g.at(at.x,at.y);const vec3 f=yawDir(yaw_);player.toFoot(vec3{at.x,y+.1f,at.y}-f*3.f,0);bareView=true;snap(n,vec3{at.x,y+h,at.y}+f*dist,{at.x,y+to,at.y});bareView=false;};
      {auto &t=g.stops[1];look("stop-a",t.p,t.yaw+.35f,5,1.7f,1.3f);look("stop-b",t.p,t.yaw+PI-.35f,5,1.7f,1.3f);}
      int seen[3]={};for(auto &t:g.kiosks) if(t.kind<3 && !seen[t.kind]++) {look(("kiosk-"+std::to_string(t.kind)).c_str(),t.p,t.yaw,4.5f,1.8f,1.6f);look(("kioskb-"+std::to_string(t.kind)).c_str(),t.p,t.yaw+PI/2,4.5f,1.8f,1.6f);look(("kioskc-"+std::to_string(t.kind)).c_str(),t.p,t.yaw-PI/2,4.5f,1.8f,1.6f);}
      for(auto &b:g.houses) {const bool el=b.name.find("Elektrownia Powi")==0;if(!el && b.name!="Centrum Nauki Kopernik") continue;for(int i=0;i<4;i++) {const float a=i*PI/2+.6f;W.stream({b.x,0,b.z},{},true);bareView=true;snap((el?"wall-e":"wall-k")+std::to_string(i),{b.x+cosf(a)*85,b.y+38,b.z+sinf(a)*85},{b.x,b.y+10,b.z});bareView=false;}}
      {int n=0;const vec3 c=hero.p;W.stream(o,{},true);player.toFoot(o,0);(void)c;o.x-=30;o.z+=12;for(int kind:{int(VK_CAB),int(VK_POLICE),int(VK_VAN),int(VK_VAN),int(VK_TRUCK),int(VK_TRUCK),int(VK_TRUCK),int(VK_TRUCK),int(VK_BUS),int(VK_BUS)}) {
        const int id=cars.spawn(kind,{o.x+30,g.at(o.x+30,o.z)+.3f,o.z},0);if(id<0) continue;for(int i=0;i<60;i++) game.advance(DT,true);
        const float L=kind==VK_BUS?9.f:kind==VK_TRUCK?7.f:5.f;const vec3 v=cars.v[id].p;bareView=true;snap("car-"+std::to_string(n++),v+vec3{-L*.7f,1.6f,L},v+vec3{0,.9f,0});bareView=false;cars.remove(id);}}
      return bad>0;
    }
    if(std::getenv("URBAN_PEOPLE")) {                        // drive among people, run over prams and dogs, watch where people stop
      vec3 o{-560,g.at(-560,480),480};float s=0;
      W.stream(o,{},true);const int ln=gMap.nearest(o,&s,{0,0,0},false,200);vec3 dl;o=gMap.at(ln,s,&dl);
      W.stream(o,{},true);player.toFoot(o+vec3{0,.1f,0},0);game.mode=Game::PLAY;life.reset();
      gEnv.hour=7.6f;life.reset();long ran=0;
      int fear=0,moans=0,stops=0,mid=0,was[NPC_N]={},prams=0,dogs=0,keptP=0,keptD=0,back=0;long up=0;
      std::map<const char*,int> said;
      auto watch=[&] {
        for(int i=0;i<NPC_N;i++) {
          auto &n=life.npc[i];if(!n.on) {was[i]=0;continue;}up++;
          const bool scared=n.mode==Life::M_FLEE || n.mode==Life::M_COWER || n.mode==Life::M_DIVE,thief=thieves.stage!=Thieves::IDLE && Thieves::there(thieves.who,thieves.id) && thieves.who==i;
          ran+=scared && thief;fear+=scared && !thief;
          if(n.sayT>0 && n.say) for(int k=0;k<L_GRUMBLE.n;k++) if(L_GRUMBLE.v[k]==n.say && n.sayT>1.4f) said[n.say]++;
          const bool stop=n.mode==Life::M_ACT && (n.hold==HD_TEXT || n.hold==HD_CALL) && n.sp<.1f && n.t>1;
          if(stop && !was[i] && n.link>=0) {
            stops++;const auto &l=life.net.link[n.link];const vec3 rt{-l.d.z,0,l.d.x};const float q=dot(n.p-l.p,rt);
            if(q>l.lo+.02f && q<l.hi-.02f) mid++;
          }
          was[i]=stop;
        }
      };
      for(int i=0;i<int(150/DT);i++) {for(auto &n:life.npc) if(n.on && n.stopT>9 && n.id%2) n.stopT=1;game.advance(DT,true);if(i%6==0) watch();}
      fprintf(stderr,"On foot: %d stops with a telephone, %d of them on the way itself; afraid %d of %ld\n",stops,mid,fear,up);
      // a car that is driven straight at one person after another
      fear=0;up=0;int hits=0,aside=0,tries=0;
      for(int go=0;go<40;go++) {
        int who=-1;for(int i=0,j=go*7;i<NPC_N;i++,j++) {auto &n=life.npc[j%NPC_N];if(n.on && n.rag<0 && n.mode==Life::M_WALK && len(n.p-hero.p)<60) {who=j%NPC_N;break;}}
        if(who<0) break;
        tries++;auto &n=life.npc[who];const int id0=n.id;const vec3 f=norm(flat(n.v)+yawDir(n.yaw)*.1f),a=n.p-f*9.f;
        const int id=cars.spawn(VK_SEDAN,{a.x,a.y+.1f,a.z},atan2f(f.z,f.x));if(id<0) continue;
        player.toFoot(a+vec3{0,.1f,0},0);player.enter(id);cars.v[id].v=f*6.f;
        bool hit=false;
        for(int i=0;i<int(4/DT);i++) {cars.v[id].in.thr=.3f;gTime+=DT;gEvents.flip();cars.step(DT);hero.p=cars.v[id].p;life.step(DT,hero.p,cars.v[id].v,false);if(i%6==0) watch();if(n.id!=id0) break;hit|=n.rag>=0;}
        hits+=hit;aside+=!hit;
        cars.v[id].driver=DR_NONE;player.toFoot(o+vec3{0,.1f,0},0);cars.remove(id);
        for(int i=0;i<int(2/DT);i++) game.advance(DT,true);
      }
      for(auto &q:said) moans+=q.second>0;
      fprintf(stderr,"By car: %d people driven at, %d hit, %d stepped aside; afraid %d of %ld; %d different grumbles heard\n",tries,hits,aside,fear,up,moans);
      fprintf(stderr,"Running thief: %ld\n",ran);
      // prams and dogs
      int bad=fear>0 || mid>stops/10;
      for(int kind:{int(KT_PRAM),int(KT_DOG)}) for(int go=0;go<6;go++) {
        int who=-1;for(int i=0;i<NPC_N;i++) {auto &n=life.npc[(i+go*11)%NPC_N];if(n.on && n.rag<0 && !n.kit && !n.jog && !n.puppet && !n.vendor && n.mode==Life::M_WALK && n.mate<0 && len(n.p-hero.p)<45) {who=(i+go*11)%NPC_N;break;}}
        if(who<0) continue;
        auto &n=life.npc[who];n.kit=kind;n.look.hold=0;n.hold=HD_NONE;n.pet=n.p;n.petYaw=n.yaw;n.hp=1;
        (kind==KT_PRAM?prams:dogs)++;
        for(int i=0;i<int(1.5f/DT);i++) game.advance(DT,true);
        const std::string nm=kind==KT_PRAM?"pram":"dog";const vec3 side{-sinf(n.yaw),0,cosf(n.yaw)};
        if(!go) snap(nm+"-before",n.p+side*3.4f+yawDir(n.yaw)*.6f+vec3{0,1.7f,0},n.p+yawDir(n.yaw)*.5f+vec3{0,.7f,0});
        const vec3 v=yawDir(n.yaw)*5.f+side*2.f;life.hit(who,n.p+vec3{0,.8f,0},v+vec3{0,1.5f,0},.25f);n.ran=true;n.by=0;
        bool there=true;float worst=0;
        const int id0=n.id;vec3 last=n.pet;
        for(int i=0;i<int(26/DT) && n.id==id0 && n.on;i++) {
          game.advance(DT,true);if(n.id!=id0 || !n.on) break;there&=(n.kit&kind)!=0;worst=std::max(worst,len(n.pet-last));last=n.pet;
          if(!go && i==int(2/DT)) snap(nm+"-after",n.p+side*4.5f+vec3{0,2.2f,0},(n.p+n.pet)*.5f+vec3{0,.4f,0});
          if(kind==KT_PRAM && there && !n.loose && n.rag<0 && n.mode==Life::M_WALK) {back++;break;}
        }
        if(there && worst<.4f) (kind==KT_PRAM?keptP:keptD)++;else fprintf(stderr,"  %s: there %d, largest jump %.2f m\n",nm.c_str(),there,worst);
        if(!go) snap(nm+"-end",n.p+side*3.4f+vec3{0,1.7f,0},n.p+vec3{0,.7f,0});
      }
      fprintf(stderr,"Prams kept %d of %d, taken up again %d; dogs kept %d of %d\n",keptP,prams,back,keptD,dogs);
      return bad || keptP<prams || keptD<dogs;
    }
    if(auto part=std::getenv("URBAN_WALLS")) {              // climb at random on the outside of houses: nobody may end up behind a wall
      Rng r(77+atoi(part));
      const int every=std::getenv("URBAN_EVERY")?atoi(std::getenv("URBAN_EVERY")):12;
      int tried=0,through=0,seen=0;float high=0;long wall=0,all=0;std::map<std::string,int> how;
      auto inside=[&](const OsmWorld::House &b,vec3 p) {
        if(p.y>b.y+b.h-.45f || p.y<b.y-3) return false;
        bool in=false;float edge=1e9f;const vec2 q{p.x,p.z};
        for(auto &o:b.rings) for(size_t i=0,j=o.size()-1;i<o.size();j=i++) {
          if((o[i].y>q.y)!=(o[j].y>q.y) && q.x<(o[j].x-o[i].x)*(q.y-o[i].y)/(o[j].y-o[i].y)+o[i].x) in=!in;
          const vec2 e=o[j]-o[i];const float L=dot(e,e),t=L>0?clampf(dot(q-o[i],e)/L,0,1):0;edge=std::min(edge,len(q-(o[i]+e*t)));
        }
        return in && edge>.24f;
      };
      const auto began=SDL_GetTicks();
      for(auto &b:g.houses) {
        if(!b.plan || b.plan->kind=="mall" || b.plan->kind=="science" || (++seen+atoi(part))%every) continue;
        if(SDL_GetTicks()-began>400000) break;
        W.stream({b.x,b.y,b.z},{},true);
        auto &o=b.rings[0];
        for(int go=0;go<3;go++) {
          const int i=r.i(int(o.size()));const vec2 u=o[i],v=o[(i+1)%o.size()];const float L=len(v-u);if(L<2) continue;
          vec2 c=u+(v-u)*r.r(.15f,.85f),n{(v.y-u.y)/L,-(v.x-u.x)/L};
          if(inside(b,{c.x+n.x,b.y+1,c.y+n.y})) n=n*-1.f;
          vec3 at{c.x+n.x*.75f,0,c.y+n.y*.75f},N{n.x,0,n.y};at.y=W.ground(at.x,at.z,b.y+2.5f).y;
          if(!Player::roomAt(at)) continue;
          tried++;hero.mode=PM_FOOT;hero.veh=-1;hero.hp=1;player.toFoot(at,atan2f(-n.y,-n.x));
          for(float t=0;t<45;) {
            Input in{};const float len_=r.r(.15f,1.3f);
            const int k=r.i(12);
            if(k<7) in.down[K_UP]=true;else if(k<8) in.down[K_DOWN]=true;
            if(k==5 || k==8 || k==9) in.down[K_LEFT]=true;
            if(k==6 || k==10 || k==11) in.down[K_RIGHT]=true;
            const float turn=r.chance(.7f)?r.r(-.5f,.5f):r.r(-3,3);
            hero.look=norm(yawDir(atan2f(-n.y,-n.x)+turn)+vec3{0,r.r(-.6f,1.3f),0});
            const bool hop=r.chance(.5f);in.down[K_SPRINT]=r.chance(.2f);
            for(int s=0;s<int(len_/DT);s++,t+=DT) {
              in.hit[K_OLLIE]=hop && s==0;in.down[K_OLLIE]=hop && s<30;
              const int was=player.act;const vec3 p0=hero.p;
              hero.hp=1;hero.stamina=1;gTime+=DT;player.step(in,DT);W.stepDoors(hero.p,DT);
              all++;wall+=player.onWall();high=std::max(high,hero.p.y-b.y);
              const bool over=player.act==Player::A_CLIMB || player.act==Player::A_FENCE || player.act==Player::A_VAULT;   // half way over the edge of a roof
              if(hero.mode==PM_FOOT && !over && inside(b,hero.p)) {
                through++;how[std::to_string(was)+">"+std::to_string(int(player.act))]++;
                if(through<25) fprintf(stderr,"  through %s: act %d to %d, %.2f %.2f %.2f to %.2f %.2f %.2f, floor height %.2f of %.1f\n",b.id.c_str(),was,int(player.act),p0.x,p0.y,p0.z,hero.p.x,hero.p.y,hero.p.z,hero.p.y-b.plan->y,b.h);
                t=99;break;
              }
              if(hero.mode!=PM_FOOT || len(flat(hero.p-at))>30) {t=99;break;}
            }
          }
        }
      }
      for(auto &h:how) fprintf(stderr,"  acts %s: %d\n",h.first.c_str(),h.second);
      fprintf(stderr,"Walls: %d climbs, %d ended inside a house; %.0f %% of the time on the wall, highest %.1f m\n",tried,through,100.*wall/std::max(1L,all),high);
      return through>0;
    }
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
      auto hold=[&](std::initializer_list<int> keys,float t){Input in{};for(int k:keys) in.down[k]=true;for(int i=0;i<int(t/DT);i++) {in.hit[K_OLLIE]=i==0 && in.down[K_OLLIE];hero.hp=1;player.step(in,DT);}};
      auto settle=[&](float t){Input in{};for(int i=0;i<int(t/DT);i++) {hero.hp=1;player.step(in,DT);}};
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
      float low=walk(a,b,48000);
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
    fprintf(stderr,"Steps rise %.1f m, %.1f %.1f to %.1f %.1f\n",rise,a.x,a.y,b.x,b.y);
    auto flight=climb->p;if(len(flight.front()-a)>.01f) std::reverse(flight.begin(),flight.end());
    for(size_t i=0;i+1<flight.size();i++) {const vec2 u=flight[i],v=flight[i+1];walk({u.x,g.at(u.x,u.y),u.y},{v.x,g.at(v.x,v.y),v.y},14000);}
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
      foot.y=W.ground(foot.x,foot.z,e.first.y-1.6f).y;
      player.toFoot(foot,0);
      stepPlayer(K_ACT,true);
      if(player.act!=Player::A_LADDER) fprintf(stderr,"Access fail %.2f %.2f %.2f\n",hero.p.x,hero.p.y,hero.p.z);
      assert(player.act==Player::A_LADDER);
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
    if (tested==5) break;
  }
  fprintf(stderr,"Access routes: %d\n",tested);
  assert(tested>0);
  player.toFoot(city.start,0);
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
  assert(player.hv.z>1.4f && player.hv.z<2 && fabsf(hero.yaw)<.1f);
  for (int i=0;i<60;++i) stepPlayer(K_DOWN);
  assert(player.hv.x < -1.4f && fabsf(hero.yaw)<.1f);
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
