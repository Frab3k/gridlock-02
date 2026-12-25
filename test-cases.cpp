// Windows integration test. Uses a hidden GL context and never opens a player save.
#define GAME_TEST
#define SDL_MAIN_HANDLED
#include "Urban_Explorer.cpp"
#include <cassert>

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
  game.init();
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
