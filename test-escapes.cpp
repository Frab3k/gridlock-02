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
  city.load("worlds","manhattan");
  applyCityCases();
  game.init();

  int routes=0,bad=0,tiles=0,decks=0;
  std::vector<bool> seen(W.tile.size());
  for (auto &target:W.tile) {
    if (seen[target->id] || target->kind==TK_WATER) continue;
    vec3 center{(target->x0+target->x1)/2,0,(target->z0+target->z1)/2};
    W.stream(center,{},true);
    for (auto &t:W.tile) {
      if (seen[t->id] || t->state!=Tile::LIVE || t->dist(center)>120) continue;
      seen[t->id]=true;
      ++tiles;
      for (auto &e:t->escapes) {
        ++routes;
        vec3 base=e.landing(0);
        base.y=W.ground(base.x,base.z,e.first.y-1.6f).y;
        player.toFoot(base,0);
        bool failed=false;
        auto report=[&](const char *why,int id=-1) {
          if (failed) return;
          failed=true;
          fprintf(stderr,"%s tile=%d kind=%d base=%.2f,%.2f,%.2f w=%.2f level=%.3f/%d pos=%.2f,%.2f,%.2f roof=%.2f",why,t->id,int(t->kind),base.x,base.y,base.z,e.width,player.level,e.floors,hero.p.x,hero.p.y,hero.p.z,player.roofY);
          if(id>=0) {
            auto &o=W.sol[id];
            fprintf(stderr," solid=%.2f,%.2f size=%.2f,%.2f y=%.2f..%.2f",o.cx,o.cz,o.hx,o.hz,o.y0,o.top(0));
          }
          fprintf(stderr,"\n");
        };
        for (int dir:{1,-1}) {
          if (!player.grabEscape(true) || len(player.escape.first-e.first)>.01f) { report("GRAB"); break; }
          Input in{};
          in.down[dir>0 ? K_UP:K_DOWN]=true;
          for (int j=0;j<6000 && player.act==Player::A_LADDER;++j) {
            vec3 prev=hero.p;
            player.climbEscape(in,1.f/45);
            if (len(hero.p-prev)>.11f) report("JUMP");
            vec3 q=hero.p,n;
            int id=-1;
            if (W.collide(q,.29f,.015f,1.65f,n,-1,&id) && len(q-hero.p)>.003f) report("CLIP",id);
            if(player.ground && len(prev-hero.p)>0) {
              ++decks;
              if(fabsf(W.ground(q.x,q.z,q.y+.12f).y-q.y)>.05f) report("FLOOR");
            }
          }
          if(player.act!=Player::A_MOVE || player.level!=(dir>0 ? e.floors+1 : 0)) { report("END"); break; }
        }
        bad+=failed;
      }
    }
    fprintf(stderr,"Checked %d/%d tiles, %d routes, %d failures\n",tiles,int(W.tile.size())-1,routes,bad);
  }
  fprintf(stderr,"TOTAL tiles=%d routes=%d landings=%d failures=%d\n",tiles,routes,decks,bad);
  W.shut();
  SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(w);
  SDL_Quit();
  return bad || !routes || tiles+1!=int(W.tile.size());
}
