// Adventure campaign. Keep entries in story order: the save stores one bit per case.
static Def DEF[] = {
    {"THE EMPTY ENVELOPE", C_MINA, {-38,1,8.4f}, -PI/2, {-1,-1,-1}, 150, true, nullptr},
    {"THE SILENT COURIER", C_MURRAY, {-77.2f,1,20}, PI, {0,-1,-1}, 300, false,
     "Murray here. The cab camera caught a courier. Meet me on Tenth, just south of 47th."},
    {"THE WRONG CLOCK", C_MO, {253.5f,1,200}, 0, {1,-1,-1}, 500, false,
     "Mo at dispatch. Our courier has an alibi. Come to Eighth and 44th."},
    {"FRAME THIRTEEN", C_MINA, {429.5f,1,126}, 0, {2,-1,-1}, 900, false,
     "The negatives show a forged demolition order. Meet me in Times Square. We can still save the block."},
    {"EYES ABOVE 47TH", C_MINA, {-225,1,86}, 0, {-1,-1,-1}, 450, true,
     "Take the fire escape on 46th. Watch the man across the street."}
};
static const int DEF_N = sizeof DEF / sizeof *DEF;
static constexpr int STAKEOUT=4; // Appended to preserve previous save IDs.
struct Evidence {
  vec3 p;
  const char *target, *finding;
};
struct CaseFile {
  const char *brief;
  Evidence clues[2];
  const char *question, *answers[3];
  int correct;
  const char *resolution;
  bool bikeTest;
};
static CaseFile files[] = {
  {"My negatives vanished. The thief left an envelope by the phone. Check the postmark.",
   {{{-38,1,8.4f},"Inspect the pay phone on 47th","The envelope was stamped at 8:12. A cab receipt is tucked inside."},
    {{-28.6f,1,7.7f},"Read the receipt beside the Urban 24","Three cabs stopped here. 14 left at 8:05, 41 at 8:09 and 17 at 8:15."}},
   "Which cab could have taken the stamped envelope?", {"Cab 14","Cab 17","Cab 41"}, 1,
   "Cab 17. That's Murray's cab. He keeps a camera on the dash.", false},
  {"A courier rode away with the film. Check the dash camera, then test the shortcut on the Urban 24.",
   {{{-77.2f,1,20},"Review Murray's dash camera","The rider wore a green bag. Their rear wheel left a double stripe."},
    {{-78.1f,1,-27.7f},"Inspect the tracks north of 47th","Green riders A and C signed in. Only B and C use twin-rib tires."}},
   "Which rider matches both pieces of evidence?", {"Courier A","Courier B","Courier C"}, 2,
   "C is our witness. Someone changed the collection time on her slip.", true},
  {"The depot clock ran fast. Check the time against the street camera, then find the dispatch slip.",
   {{{253.5f,1,200},"Compare the two clocks at dispatch","The depot clock reads 9:17 when the street camera reads 9:05."},
    {{301,1,-299.3f},"Read the dispatch slip at the pickup point","The slip records a pickup at 9:30 on the depot clock."}},
   "When was the envelope really collected?", {"9:18","9:30","9:42"}, 0,
   "9:18. The building was empty by then. The courier hid the film at a newsstand.", false},
  {"Find the missing frame and compare its seal to the city's permit register.",
   {{{429.5f,1,126},"Collect frame 13 in Times Square","The order bears a triangular seal and the initials P.L."},
    {{626.5f,1,40},"Check the permit register on 47th","P. Lake uses a square. P. Lott and D. Lane both use triangles."}},
   "Who stamped the forged demolition order?", {"P. Lake","P. Lott","D. Lane"}, 1,
   "The paper printed frame 13. The city stopped the demolition. 47th Street is safe.", false},
  {"Use the marked fire escape. The suspect is on the opposite sidewalk. Watch him from the roof.",
   {{{-225,1,86},"Climb the fire escape","From the roof you see a man pacing across 46th Street."},
    {{-225,1,67},"Track the suspect","He counts three steps, stops, and checks a watch. His coat carries a P.L. badge."}},
   "Which initials are on the suspect's badge?", {"M.R.","D.L.","P.L."}, 2,
   "P.L. Keep those initials in mind. The photographer may have caught him on film.", false}
};
static_assert(sizeof files / sizeof *files == DEF_N);

static void applyCityCases() {
  TRAFFIC_SHARE=city.traffic;
  PEDESTRIAN_SHARE=city.people;
  if(city.custom) {
    DS_NAME[DS_HELLS]="POWISLE";DS_NAME[DS_EAST]="PRAGA";DS_NAME[DS_BRIDGE]="WISLA";
  }
  for(int i=0;i<DEF_N;i++) {
    auto &data=rows(city.cases)[i];auto &d=DEF[i];auto &f=files[i];
    d.name=label(data,"title").c_str();
    d.pay=long(field(data,"reward",0,100000));
    auto &call=label(data,"call");
    d.call=call.empty()?nullptr:call.c_str();
    f.brief=label(data,"brief").c_str();f.question=label(data,"question").c_str();
    f.resolution=label(data,"solution").c_str();f.correct=int(field(data,"correct"));
    f.bikeTest=data.get("bike").get<bool>();
    for(int k=0;k<3;k++) f.answers[k]=rows(data.get("answers"))[k].get<std::string>().c_str();
    for(int k=0;k<2;k++) {
      auto &q=rows(data.get("clues"))[k];
      f.clues[k]={city.point(q),label(q,"target").c_str(),label(q,"finding").c_str()};
    }
    d.at=f.clues[0].p;
    if(city.custom) d.phone=true;
  }
}
