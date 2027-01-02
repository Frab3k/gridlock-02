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
  std::shared_ptr<const OsmWorld> osm;  // the only world: Powisle from OpenStreetMap
  bool loaded=false;
  std::filesystem::path dir;
  Json info,cases;
  float traffic=.5f,people=.5f;
  vec3 start{-33,0,-1},roof{-225,0,88.7f};
  vec3 point(const Json &q) const {
    vec3 p{field(q,"x"),1,field(q,"z")};
    if(osm) p.y=osm->at(p.x,p.z)+.1f;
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
  void load(const std::filesystem::path &root) {
    dir=root/"powisle-osm";
    info=read("world.json");cases=read("missions.json");
    label(info,"name");
    Json pop=read("population.json");
    traffic=field(pop,"traffic",0,1);people=field(pop,"pedestrians",0,1);
    {auto w=std::make_shared<OsmWorld>(read("geo.json"));if(std::filesystem::exists(dir/"looks.json")) w->dress(read("looks.json"));osm=w;}
    start={osm->spawn.x,osm->at(osm->spawn.x,osm->spawn.y)+.05f,osm->spawn.y};
    roof={osm->roof.x,0,osm->roof.y};
    readCases();
    loaded=true;
  }
};
static CityData city;
// Three switches of the options. folk: people and whatever drives; parked: cars and motorcycles at the kerb; greens: trees, benches and electric kick scooters. Only the main thread reads them.
struct Scenery { bool folk=true,parked=true,greens=true; };
static Scenery gScene;

static bool bareView=false;  // pictures without the menus and the dashboard
