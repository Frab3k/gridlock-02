#pragma once
#include "vendor/picojson.h"
using Json=picojson::value;
using Rows=picojson::array;
using Fields=picojson::object;
static void checkCity(bool ok,const std::string &what) {
  if (!ok) throw std::runtime_error("Invalid world data: "+what);
}
static const Rows &rows(const Json &v,int count=-1) {
  checkCity(v.is<Rows>() && (count<0 || int(v.get<Rows>().size())==count),"array size");
  return v.get<Rows>();
}
static float number(const Json &v,float low=-5000,float high=5000) {
  checkCity(v.is<double>() && v.get<double>()>=low && v.get<double>()<=high,"number outside allowed range");
  return float(v.get<double>());
}
static float field(const Json &v,const char *k,float lo=-5000,float hi=5000) {
  checkCity(v.is<Fields>(),k);
  return number(v.get(k),lo,hi);
}
static const std::string &label(const Json &v,const char *key) {
  checkCity(v.is<Fields>() && v.get(key).is<std::string>(),key);
  return v.get(key).get<std::string>();
}
static void putNumber(Json &v,const char *k,float value) { v.get<Fields>()[k]=Json(double(value)); }
#include "osm_data.hpp"
struct CityData {
  std::shared_ptr<const OsmWorld> osm;  // set for the OpenStreetMap world only
  bool custom=false, loaded=false;
  std::filesystem::path dir;
  Json info,buildings,objects,streets,cases;
  std::map<std::string,size_t> index;
  float crest=-186,toe=-111,relief=20;
  vec2 stadium{278,76};
  float west=50,east=176,bridge=0,traffic=.5f,people=.5f;
  vec3 start{-33,0,-1},roof{-225,0,88.7f};
  vec3 point(const Json &q) const {
    vec3 p{field(q,"x"),1,field(q,"z")};
    if(osm) p.y=osm->at(p.x,p.z)+.1f;
    if(q.contains("building")) {
      auto it=index.find(label(q,"building"));
      checkCity(it!=index.end(),"unknown building");
      auto &b=rows(buildings)[it->second];
      checkCity(b.get("enabled").evaluate_as_boolean(),"mission building disabled");
      p.x+=field(b,"x"); p.z+=field(b,"z");
    }
    return p;
  }
  Json read(const char *file) const {
    std::ifstream f(dir/file,std::ios::binary);
    if(!f) throw std::runtime_error((dir/file).u8string());
    Json v;
    auto err=picojson::parse(v,f);
    if(!err.empty()) throw std::runtime_error(std::string(file)+" "+err.substr(0,160));
    return v;
  }
  void readCases() const {
    for(auto &m:rows(cases,5)) {
      for(auto k:{"title","brief","question","solution","call"}) label(m,k);
      checkCity(m.get("bike").is<bool>(),"bike");
      field(m,"reward",0,100000);field(m,"correct",0,2);
      for(auto &a:rows(m.get("answers"),3)) checkCity(a.is<std::string>(),"answer");
      for(auto &q:rows(m.get("clues"),2)) {point(q);label(q,"target");label(q,"finding");}
    }
  }
  void loadOsm() {
    info=read("world.json");cases=read("missions.json");
    label(info,"name");
    Json pop=read("population.json");
    traffic=field(pop,"traffic",0,1);people=field(pop,"pedestrians",0,1);
    buildings=objects=streets=Json(Rows());
    osm=std::make_shared<const OsmWorld>(read("geo.json"));
    start={osm->spawn.x,osm->at(osm->spawn.x,osm->spawn.y)+.05f,osm->spawn.y};
    roof={osm->roof.x,0,osm->roof.y};
    readCases();
    loaded=true;
  }
  void load(const std::filesystem::path &root,const std::string &name) {
    custom=name!="manhattan";
    dir=root/name;
    if(name=="powisle-osm") {loadOsm();return;}
    info=read("world.json"); buildings=read("buildings.json"); objects=read("objects.json");
    streets=read("streets.json"); cases=read("missions.json");
    Json pop=read("population.json");
    traffic=field(pop,"traffic",0,1); people=field(pop,"pedestrians",0,1);
    label(info,"name");
    auto &spawn=rows(info.get("spawn"),2);
    start={number(spawn[0]),0,number(spawn[1])};
    bridge=field(info,"bridge",-140,140);
    if(custom) {
      if(info.contains("escarpment")) {
        auto &hill=info.get("escarpment");
        crest=field(hill,"topX",-240,-150);toe=field(hill,"bottomX",crest+50,-105);
        relief=field(hill,"height",1,25);
      }
      if(info.contains("stadium")) {
        auto &s=rows(info.get("stadium"),2);
        stadium={number(s[0]),number(s[1])};
      }
      auto &river=rows(info.get("river"),2);
      west=number(river[0],30,100); east=number(river[1],west+40,200);
      for(auto &r:rows(streets)) {
        label(r,"name");field(r,"x");field(r,"z");field(r,"width",1,500);field(r,"depth",1,500);
      }
    } else {
      checkCity(streets.is<Fields>(),"streets");
      for(auto &a:rows(streets.get("avenues"),14)) number(a,6,14);
      for(auto &a:rows(streets.get("streets"),28)) number(a,5,10);
    }
    for(auto &b:rows(buildings)) {
      auto id=label(b,"id");
      checkCity(index.emplace(id,index.size()).second,"duplicate building "+id);
      field(b,"x");field(b,"z");field(b,"color",0,16777215);
      field(b,"width",custom?8:.01f,500);field(b,"depth",custom?6:.01f,500);
      checkCity(b.get("enabled").is<bool>(),"enabled");
      if(custom) {
        field(b,"floors",1,15);checkCity(fabsf(field(b,"front"))==1,"front");
      }
    }
    for(auto &o:rows(objects)) {
      label(o,"id");auto kind=label(o,"kind");
      checkCity(kind=="tree" || kind=="bench" || kind=="lamp","object type");
      field(o,"x");field(o,"z");
    }
    auto &r=info.get("roof");
    auto it=index.find(label(r,"building"));checkCity(it!=index.end(),"roof building");
    auto &b=rows(buildings)[it->second];
    roof={field(b,"x")+field(r,"dx"),0,field(b,"z")+field(r,"dz")};
    readCases();
    loaded=true;
  }
};
static CityData city;

static std::string nextCity;
static bool editingCity=false;
