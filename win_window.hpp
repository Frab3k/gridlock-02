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
        held.set(SRC_ALT,e.key.mod & SDL_KMOD_LALT,in);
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
    static int told=-1;
    if (int(k*20)!=told) { told=int(k*20); fprintf(stderr,"loading %d%%\n",told*5); }
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    front.loading(k,0,w,h);
    SDL_GL_SwapWindow(win);
  }
  void run() {
    saves.open(Saves::folder()+("/"+city.dir.filename().string()));
    {
      TalkConfig talk;
      if (!talk.read(std::filesystem::u8path(SDL_GetBasePath())/"rozmowy.txt") || talk.key.empty()) talk.read(std::filesystem::u8path(Saves::folder())/"rozmowy.txt");
      npcTalk.init(saves.dir,talk);
    }
    game.init([this](float k){ loading(k); });
    game.warm(0,w,h,scale,[this](float k){ loading(.95f+.05f*k); });
    game.in=Input();
    ready=true;
    fprintf(stderr,"sound\n");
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
      game.frame(dt,0,w,h,scale*R.scale);
      pace.cost(std::max(float(now()-t)*1000,R.gpuMs));
      double delay=pace.wait(now());
      if (delay>0) SDL_DelayPrecise(Uint64(delay*1e9));
      t=now();
      SDL_GL_SwapWindow(win);
      pace.shown(t,now());
    }
    fprintf(stderr,"closed: window %d, menu %d\n",int(quit),int(front.quit));
    npcTalk.end(true); saves.quit(); grab(false); snd.stop(); W.shut();
  }
};
// What the game says goes into log.txt beside it, and so does the place where it falls over.
static LONG WINAPI fallen(EXCEPTION_POINTERS *e) {
  const auto base=(uintptr_t)GetModuleHandleW(nullptr);
  fprintf(stderr,"CRASH %08lx at %llx (module %llx)\n",(unsigned long)e->ExceptionRecord->ExceptionCode,(unsigned long long)((uintptr_t)e->ExceptionRecord->ExceptionAddress-base),(unsigned long long)base);
  wchar_t name[MAX_PATH]=L"?";
  HMODULE m=nullptr;
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)e->ExceptionRecord->ExceptionAddress,&m)) GetModuleFileNameW(m,name,MAX_PATH);
  fprintf(stderr,"in %ls +%llx\n",name,(unsigned long long)((uintptr_t)e->ExceptionRecord->ExceptionAddress-(uintptr_t)m));
  if (e->ExceptionRecord->ExceptionCode!=EXCEPTION_STACK_OVERFLOW) {
    CONTEXT c=*e->ContextRecord;
    for (int i=0;i<40 && c.Rip;i++) {
      fprintf(stderr," %llx",(unsigned long long)(c.Rip-base));
      DWORD64 b=0;
      auto f=RtlLookupFunctionEntry(c.Rip,&b,nullptr);
      if (!f) { c.Rip=*(DWORD64*)c.Rsp; c.Rsp+=8; continue; }
      void *h=nullptr; DWORD64 fr=0;
      RtlVirtualUnwind(UNW_FLAG_NHANDLER,b,c.Rip,f,&c,&h,&fr,nullptr);
    }
    fprintf(stderr,"\n");
  }
  fflush(stderr);
  return EXCEPTION_EXECUTE_HANDLER;
}
static void openLog() {
  if (const char *base=SDL_GetBasePath()) _wfreopen((std::filesystem::u8path(base)/"log.txt").c_str(),L"w",stderr);
  setvbuf(stderr,nullptr,_IONBF,0);
  SetUnhandledExceptionFilter(fallen);
  std::set_terminate([] {
    try { if (auto p=std::current_exception()) std::rethrow_exception(p); fprintf(stderr,"terminate\n"); }
    catch (const std::exception &e) { fprintf(stderr,"terminate: %s\n",e.what()); }
    catch (...) { fprintf(stderr,"terminate: unknown\n"); }
    RaiseException(0xE0000001,0,0,nullptr);
  });
  std::atexit([] { fprintf(stderr,"exit\n"); });
  fprintf(stderr,"start\n");
}
int main(int, char **) {
  openLog();
  try {
    city.load(std::filesystem::u8path(SDL_GetBasePath())/"worlds");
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
  SDL_SetWindowTitle(app.win,("Urban_Explorer  /  "+label(city.info,"name")).c_str());
  app.run();
  SDL_GL_DestroyContext(app.ctx);
  SDL_DestroyWindow(app.win);
  SDL_Quit();
  return 0;
}
