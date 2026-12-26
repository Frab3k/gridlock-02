// SDL scancodes represent physical keys. Reuse Held's original source IDs.
static int keySource(SDL_Scancode code) {
  static constexpr int letters[] = {0,11,8,2,14,3,5,4,34,38,40,37,46,45,31,35,12,15,1,17,32,9,13,7,16,6};
  if (code>=SDL_SCANCODE_A && code<=SDL_SCANCODE_Z) return letters[code-SDL_SCANCODE_A];
  switch(code) {
    case SDL_SCANCODE_UP: return 126;
    case SDL_SCANCODE_DOWN: return 125;
    case SDL_SCANCODE_LEFT: return 123;
    case SDL_SCANCODE_RIGHT: return 124;
    case SDL_SCANCODE_SPACE: return 49;
    case SDL_SCANCODE_ESCAPE: return 53;
    case SDL_SCANCODE_TAB: return 48;
    case SDL_SCANCODE_RETURN: return 36;
    case SDL_SCANCODE_KP_ENTER: return 76;
    case SDL_SCANCODE_1: return 18;
    case SDL_SCANCODE_2: return 19;
    case SDL_SCANCODE_3: return 20;
    case SDL_SCANCODE_4: return 21;
    case SDL_SCANCODE_5: return 23;
    default: return -1;
  }
}
#include "city_editor.hpp"
struct Desktop {
  SDL_Window *win = nullptr;
  SDL_GLContext ctx = nullptr;
  Held held;
  Pacer pace;
  bool quit=false, ready=false, grabbed=false, menu=true;
  int w=1280,h=720;
  float scale=1;
  static double now() { return SDL_GetTicksNS()*1e-9; }
  void place() {
    SDL_GetWindowSizeInPixels(win,&w,&h);
    w=std::max(w,1); h=std::max(h,1);
    scale=std::min(1.f,1700.f/w);
    if (auto mode=SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win))) pace.screen(mode->refresh_rate);
  }
  bool open() {
    if (!SDL_Init(SDL_INIT_VIDEO)) return false;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) SDL_Log("No audio: %s",SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    win=SDL_CreateWindow("Urban_Explorer",w,h,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
    if (!win) return false;
    SDL_SetWindowMinimumSize(win,640,360);
    ctx=SDL_GL_CreateContext(win);
    if (!ctx) return false;
    glewExperimental=GL_TRUE;
    if (glewInit()!=GLEW_OK || !GLEW_VERSION_4_1) return SDL_SetError("OpenGL 4.1 required");
    glGetError();
    fprintf(stderr,"GPU: %s / %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
    SDL_GL_SetSwapInterval(1);
    place();
    for (int i=0;i<26;i++) {
      auto key=SDL_GetKeyFromScancode(SDL_Scancode(SDL_SCANCODE_A+i),SDL_KMOD_NONE,false);
      ink.label[i]=key>32 && key<127 ? char(toupper(key)) : char('A'+i);
    }
    return true;
  }
  void grab(bool on) {
    if (grabbed!=on && SDL_SetWindowRelativeMouseMode(win,on)) grabbed=on;
  }
  void event(const SDL_Event &e) {
    if (e.type==SDL_EVENT_QUIT || e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) quit=true;
    if (e.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || e.type==SDL_EVENT_WINDOW_DISPLAY_CHANGED) place();
    if (!ready) return;
    if(e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && game.mode==Game::PLAY) {
      auto code=e.key.scancode;
      if(code==SDL_SCANCODE_F2 || code==SDL_SCANCODE_F5 || editingCity) {
        if(!editingCity && (hero.mode!=PM_FOOT || player.act==Player::A_LADDER || missions.notebook)) {
          gDash.hint("Stand on foot and close the notebook first",2);
          return;
        }
        held.none(game.in);
        editor.key(code);
        return;
      }
    }
    if(editingCity) {
      if(e.type==SDL_EVENT_MOUSE_WHEEL) editor.zoom(e.wheel.y);
      if(e.type==SDL_EVENT_MOUSE_MOTION && grabbed) editor.pan(e.motion.xrel,e.motion.yrel);
      if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT) {
        if(!grabbed) grab(true); else editor.key(SDL_SCANCODE_SPACE);
      }
      if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST) grab(false);
      return;
    }
    auto &in=game.in;
    switch(e.type) {
      case SDL_EVENT_WINDOW_FOCUS_LOST:
        held.none(in); grab(false); front.press=false;
        if (game.mode==Game::PLAY) { game.mode=Game::PAUSE; front.openPause(); }
        break;
      case SDL_EVENT_KEY_DOWN:
      case SDL_EVENT_KEY_UP: {
        if (e.key.repeat) break;
        if (e.key.down && e.key.scancode==SDL_SCANCODE_F11)
          SDL_SetWindowFullscreen(win,!(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN));
        held.set(SRC_SHIFT,e.key.mod & SDL_KMOD_SHIFT,in);
        held.set(SRC_CTRL,e.key.mod & SDL_KMOD_CTRL,in);
        held.set(keySource(e.key.scancode),e.key.down,in);
        break;
      }
      case SDL_EVENT_MOUSE_MOTION:
        if (grabbed) { in.mx+=e.motion.xrel; in.my+=e.motion.yrel; }
        else front.point(e.motion.x/w,e.motion.y/h);
        break;
      case SDL_EVENT_MOUSE_WHEEL:
        if (menu) front.wheel+=e.wheel.y;
        else if (game.mode==Game::PLAY)
          mcam.wheel(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y);
        break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP: {
        bool left=e.button.button==SDL_BUTTON_LEFT;
        if (!left && e.button.button!=SDL_BUTTON_RIGHT) break;
        if (menu && left) {
          front.point(e.button.x/w,e.button.y/h);
          if (!e.button.down) front.click=front.press;
          front.press=e.button.down;
        } else if (grabbed) held.set(left?SRC_LEFT:SRC_RIGHT,e.button.down,in);
        else if (left && e.button.down && game.mode==Game::PLAY) grab(true);
        break;
      }
    }
  }
  void pump() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) event(e);
  }
  void loading(float k) {
    pump();
    if (quit) { saves.quit(); W.shut(); std::exit(0); }
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    front.loading(k,0,w,h);
    SDL_GL_SwapWindow(win);
  }
  void run() {
    saves.open(Saves::folder()+(city.custom?"/"+city.dir.filename().string():std::string()));
    game.init([this](float k){ loading(k); });
    game.warm(0,w,h,scale,[this](float k){ loading(.95f+.05f*k); });
    game.in=Input();
    ready=true;
    snd.start();
    fprintf(stderr,"Ready\n");
    while (!quit && !front.quit) {
      bool menus=game.mode==Game::TITLE || game.mode==Game::PAUSE;
      if (menus!=menu) {
        menu=menus; front.press=false;
        grab(!menu && (SDL_GetWindowFlags(win)&SDL_WINDOW_INPUT_FOCUS));
      }
      pump();
      auto flags=SDL_GetWindowFlags(win);
      ears.away=!(flags&SDL_WINDOW_INPUT_FOCUS);
      R.dozing=ears.away || (flags&SDL_WINDOW_MINIMIZED);
      if (flags&SDL_WINDOW_MINIMIZED) { SDL_Delay(50); continue; }
      if (R.dozing) SDL_Delay(40);
      double t=now();
      float dt=pace.step(t);
      if(editingCity) editor.frame(w,h,scale*R.scale,dt);
      else game.frame(dt,0,w,h,scale*R.scale);
      pace.cost(std::max(float(now()-t)*1000,R.gpuMs));
      double delay=pace.wait(now());
      if (delay>0) SDL_DelayPrecise(Uint64(delay*1e9));
      t=now();
      SDL_GL_SwapWindow(win);
      pace.shown(t,now());
    }
    saves.quit(); grab(false); snd.stop(); W.shut();
  }
};
int main(int argc, char **argv) {
  std::string world=argc<2?"powisle":argv[1];
  if(world.rfind("--",0)==0) world=world.substr(2);
  if(world!="manhattan" && world!="powisle-osm") world="powisle";
  try {
    city.load(std::filesystem::u8path(SDL_GetBasePath())/"worlds",world);
    applyCityCases();
  } catch(const std::exception &e) {
    fprintf(stderr,"%s\n",e.what());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Urban Explorer - world",e.what(),nullptr);
    return 1;
  }
  Desktop app;
  if (!app.open()) {
    fprintf(stderr,"Startup failed: %s\n",SDL_GetError());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Urban_Explorer",SDL_GetError(),app.win);
    return 1;
  }
  SDL_SetWindowTitle(app.win,("Urban_Explorer  /  "+label(city.info,"name")+"  /  F2 Editor   F5 Reload").c_str());
  app.run();
  SDL_GL_DestroyContext(app.ctx);
  SDL_DestroyWindow(app.win);
  SDL_Quit();
  if(!nextCity.empty()) {
    wchar_t exe[32768];
    GetModuleFileNameW(nullptr,exe,32768);
    std::wstring cmd=L"\""+std::wstring(exe)+L"\" --"+std::wstring(nextCity.begin(),nextCity.end());
    STARTUPINFOW si{}; si.cb=sizeof(si); PROCESS_INFORMATION proc{};
    if(!CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&proc)) return 1;
    CloseHandle(proc.hThread); CloseHandle(proc.hProcess);
  }
  return 0;
}
