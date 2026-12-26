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
    city.load("worlds",std::string(name)=="powisle");
    applyCityCases();
  }
  game.init();
  if(city.custom) {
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
  if(city.custom) {
    player.toFoot({-100,0,0},0);
    hero.look={-1,0,0};
    Input walk{}; walk.down[K_UP]=true;
    for(int i=0;i<5000 && hero.p.x>-192;i++) player.step(walk,DT);
    fprintf(stderr,"Escarpment: %.1f at %.2f\n",hero.p.y,hero.p.x);
    assert(hero.p.x<=-192 && fabsf(hero.p.y-20)<.2f);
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
      if(!city.custom) foot.y=W.ground(foot.x,foot.z,e.first.y-1.6f).y;
      player.toFoot(foot,0);
      stepPlayer(K_ACT,true);
      if(player.act!=Player::A_LADDER) fprintf(stderr,"Access fail %.2f %.2f %.2f\n",hero.p.x,hero.p.y,hero.p.z);
      assert(player.act==Player::A_LADDER);
      if(city.custom) {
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
  player.toFoot({-33,0,-1},0);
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
