// Called only on the GL thread, between frames. Finish all reads of the old city
// before replacing data used by the tile workers and navigation.
struct CityEditor {
  vec3 focus{};
  float altitude=90;
  std::string selection,status;
  bool object=false;
  int tool=0;
  void reload(CityData &next) {
    if(chart.job.valid()) chart.job.get();
    W.shut();
    W.jobs.clear();
    for(auto &t:W.tile) {
      if(t->state==Tile::LIVE) W.drop(*t);
      delete t->kit;t->kit=nullptr;
      t->cm=Cooked();t->cg=Cooked();t->state=Tile::EMPTY;
      t->far.free();
    }
    bool roads=!city.custom && city.streets.serialize()!=next.streets.serialize();
    missions.call.clear();gDash.blips.clear();
    city=std::move(next);
    applyCityCases();
    if(roads) { gMap=RoadMap();gMap.build(); }
    if(!city.custom) World::parallel(int(W.tile.size()),[&](int i) {
      auto &t=*W.tile[i];
      Kit k;World::buildFar(t,k);t.cm=cook(k.mesh,128);
    });
    for(auto &t:W.tile) {
      if(!t->cm.i.empty()) t->far.commit(t->cm);
      t->cm=Cooked();
    }
    W.stop=false;
    for(int i=0;i<W.workers;i++) W.pool.emplace_back([]{W.run();});
    W.stream(hero.p,{},true);
    if(editingCity) W.stream(focus,{},true);
    chart.part.clear();chart.vb.clear();chart.way.clear();chart.rn=0;
    chart.build();chart.cut({0,0},1e9f);
    chart.n=GLsizei(chart.vb.size());
    glBindBuffer(GL_ARRAY_BUFFER,chart.vbo);
    glBufferData(GL_ARRAY_BUFFER,chart.vb.size()*sizeof(Chart::V),chart.vb.data(),GL_STATIC_DRAW);
    chart.vb.clear();
    if(city.custom) missions.populateBanks();
    if(missions.story && missions.cur>=0 && missions.cur<DEF_N) missions.begin(missions.cur,false);
    selection.clear();tool=0;
    status="City reloaded";
    fprintf(stderr,"Reload OK: %s\n",label(city.info,"name").c_str());
  }
  void zoom(float ticks){altitude=clampf(altitude*powf(.9f,ticks),32,480);}
  void pan(float x,float z) {
    focus.x=clampf(focus.x+x*altitude*.0013f,city.custom?-260.f:MAP_X0,city.custom?340.f:MAP_X1);
    focus.z=clampf(focus.z+z*altitude*.0013f,city.custom?-170.f:MAP_Z0,city.custom?170.f:MAP_Z1);
  }
  void select() {
    selection.clear();tool=0;
    float best=std::max(3.f,altitude*.06f);
    for(auto type:{false,true}) for(auto &r:rows(type?city.objects:city.buildings)) {
      if(!type && !r.get("enabled").get<bool>()) continue;
      float dx=fabsf(field(r,"x")-focus.x),dz=fabsf(field(r,"z")-focus.z);
      float d=sqrtf(dx*dx+dz*dz);
      if(!type && dx<field(r,"width")/2 && dz<field(r,"depth")/2) d*=.12f;
      if(d<best){best=d;selection=label(r,"id");object=type;}
    }
    status=selection.empty()?"No object here":"Move crosshair, then ENTER to place";
  }
  void edit(bool remove) {
    if(!tool && selection.empty()) return;
    if(remove && tool) {tool=0;return;}
    bool obj=tool?tool!=4:object;
    const char *file=obj?"objects.json":"buildings.json";
    auto data=city.read(file);
    checkCity(data.is<Rows>(),"expected a list");
    auto &list=data.get<Rows>();
    const char *kinds[]={"","tree","lamp","bench","building"};
    if(tool) {
      Fields item;
      item["id"]=Json(std::string(kinds[tool])+"-"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count()));
      if(obj) item["kind"]=Json(kinds[tool]);
      else {
        item["enabled"]=Json(true);item["width"]=Json(16.);item["depth"]=Json(14.);
        item["floors"]=Json(3.);item["front"]=Json(-1.);item["color"]=Json(12547696.);
      }
      list.emplace_back(item);
    }
    auto it=tool?list.end()-1:std::find_if(list.begin(),list.end(),[&](auto &v){return label(v,"id")==selection;});
    checkCity(it!=list.end(),"selection changed on disk");
    if(remove) {
      checkCity(city.cases.serialize().find("\""+selection+"\"")==std::string::npos && selection!=label(city.info.get("roof"),"building"),"building used by a case");
      if(obj || city.custom) list.erase(it);
      else it->get<Fields>()["enabled"]=Json(false);
    } else {
      float x=roundf(focus.x*2)/2,z=roundf(focus.z*2)/2;
      if(!obj) {
        float w=field(*it,"width")/2,d=field(*it,"depth")/2;
        if(!city.custom) checkCity(fabsf(field(*it,"x")-x)<15 && fabsf(field(*it,"z")-z)<15,"keep lot in its block");
        if(city.custom) {
          checkCity((x+w<city.west || x-w>city.east) && x-w>-268 && x+w<348 && fabsf(z)+d<175,"outside dry land");
          checkCity(x+w<city.crest || x-w>city.toe,"escarpment");
          checkCity(fabsf(city.stadium.x-x)>w+47 || fabsf(city.stadium.y-z)>d+54,"stadium");
          for(auto &road:rows(city.streets))
            checkCity(fabsf(field(road,"x")-x)>=w+field(road,"width")/2 || fabsf(field(road,"z")-z)>=d+field(road,"depth")/2,"road occupied");
        }
        checkCity(fabsf(hero.p.x-x)>w+.4f || fabsf(hero.p.z-z)>d+.4f,"player inside footprint");
        for(auto &r:list) if(&r!=&*it && r.get("enabled").get<bool>())
          checkCity(fabsf(field(r,"x")-x)>=w+field(r,"width")/2-.01f || fabsf(field(r,"z")-z)>=d+field(r,"depth")/2-.01f,"another building here");
      }
      putNumber(*it,"x",x);putNumber(*it,"z",z);
    }
    auto path=city.dir.u8string();
    auto old=city.read(file).serialize(true);
    checkCity(Saves::write(path,(std::string(file)+".bak").c_str(),old),"backup failed");
    checkCity(Saves::write(path,file,data.serialize(true)),"write failed");
    CityData next;
    try {next.load(city.dir.parent_path(),city.dir.filename().string());}
    catch(...) {Saves::write(path,file,old);throw;}
    reload(next);
    status="Saved   /   "+std::string(file);
  }
  void key(SDL_Scancode code) {
    if(city.osm) {gDash.hint("This map is generated from OpenStreetMap. Edit geo.json with tools/import_osm.py",4);return;}
    try {
      if(code==SDL_SCANCODE_F2 || code==SDL_SCANCODE_ESCAPE) {
        if(editingCity) {
          W.stream(hero.p,{},true);
          editingCity=false;
        } else {
          editingCity=true;focus=hero.p;focus.y=0;selection.clear();tool=0;status="Select a building or object";
        }
      } else if(code==SDL_SCANCODE_F5) {
        CityData next;next.load(city.dir.parent_path(),city.dir.filename().string());reload(next);
        gDash.hint("City reloaded",3);
      } else if(code==SDL_SCANCODE_SPACE) select();
      else if(code==SDL_SCANCODE_RETURN) edit(false);
      else if(code==SDL_SCANCODE_DELETE) edit(true);
      else if(code>=SDL_SCANCODE_1 && code<=(city.custom?SDL_SCANCODE_4:SDL_SCANCODE_3)) {
        tool=int(code-SDL_SCANCODE_1)+1;selection.clear();
        status="ENTER to place";
      }
    } catch(const std::exception &e) {
      status=e.what();gDash.hint(status,4);fprintf(stderr,"%s\n",e.what());
    }
  }
  void frame(int w,int h,float scale,float dt) {
    const bool *keys=SDL_GetKeyboardState(nullptr);
    pan((keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A])*dt*380,(keys[SDL_SCANCODE_S]-keys[SDL_SCANCODE_W])*dt*380);
    W.stream(focus,{});
    View v;v.at=focus;v.keep=focus;v.eye=focus+vec3{0,altitude,.05f*altitude};v.fov=.92f;
    game.draw(v,dt,0,w,h,scale);
    ink.begin(0,w,h);
    float x=ink.W/2,y=ink.H/2;
    auto white=Ink::C(0xfff6df),gold=Ink::C(Ink::CAB),night=Ink::C(0x101924,.94f);
    ink.box(16,16,ink.W-32,68,8,night);
    ink.text(FN_TAPE,19,32,37,gold,"WORLD EDITOR   /   "+label(city.info,"name"));
    ink.text(FN_BODY,17,32,63,white,"Mouse / WASD   Pan      Wheel   Zoom      Click   Select      Enter   Save      Del   Remove      F5   Reload      F2   Exit");
    ink.box(x-13,y-1,26,2,1,gold);ink.box(x-1,y-13,2,26,1,gold);
    ink.box(16,ink.H-87,ink.W-32,71,8,night);
    std::string mode=tool==1?"Tree":tool==2?"Lamp":tool==3?"Bench":tool==4?"Building":selection;
    ink.text(FN_TAPE,17,32,ink.H-64,gold,fmt("X %.1f    Z %.1f    ",focus.x,focus.z)+mode+"   "+status);
    ink.text(FN_BODY,17,32,ink.H-39,white,city.custom?"1  Tree       2  Lamp       3  Bench       4  Building":"1  Tree       2  Lamp       3  Bench");
    ink.flush();
  }
};
static CityEditor editor;
