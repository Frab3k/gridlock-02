// Rebuild the editable Manhattan catalogue from the original procedural plan.
#define GAME_TEST
#define SDL_MAIN_HANDLED
#include "Urban_Explorer.cpp"
#include "vendor/picojson.h"
#include <iomanip>
int main() {
  std::filesystem::create_directories("build/export");
  gMap.build();
  std::ofstream out("build/export/buildings.json");
  out<<std::setprecision(9)<<"[\n";
  int count=0;
  for (auto &b:gMap.block) if (b.special==BK_CITY) {
    auto lots=Kit::plan(b);
    for (size_t i=0;i<lots.size();i++) {
      auto &l=lots[i];
      if(l.tier.empty()) continue;
      float a=1e6f,c=a,d=-a,f=-a;
      for(auto pt:l.p){a=std::min(a,pt.x);c=std::min(c,pt.y);d=std::max(d,pt.x);f=std::max(f,pt.y);}
      if(count++) out<<",\n";
      out<<"{\"id\":\"lot-"<<b.id<<"-"<<i<<"\",\"x\":"<<(a+d)/2<<",\"z\":"<<(c+f)/2<<",\"width\":"<<d-a<<",\"depth\":"<<f-c<<",\"color\":"<<l.wall<<",\"enabled\":true}";
    }
  }
  out<<"\n]\n";
  fprintf(stderr,"%d buildings exported\n",count);
  using J=picojson::value;
  picojson::array all;
  for(int i=0;i<DEF_N;i++) {
    auto &d=DEF[i]; auto &f=files[i];
    picojson::object item;
    item["title"]=J(d.name);item["brief"]=J(f.brief);item["question"]=J(f.question);
    item["solution"]=J(f.resolution);item["correct"]=J(double(f.correct));item["reward"]=J(double(d.pay));
    item["call"]=J(d.call?d.call:"");item["bike"]=J(f.bikeTest);
    picojson::array options,clues;
    for(auto a:f.answers) options.emplace_back(a);
    for(auto &c:f.clues) {
      picojson::object clue;
      clue["x"]=J(double(c.p.x));clue["z"]=J(double(c.p.z));clue["target"]=J(c.target);clue["finding"]=J(c.finding);
      clues.emplace_back(clue);
    }
    item["clues"]=J(clues);item["answers"]=J(options);
    all.emplace_back(item);
  }
  std::ofstream("build/export/missions.json")<<J(all).serialize(true);
  return !out;
}
