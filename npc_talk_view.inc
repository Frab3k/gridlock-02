// What a talk looks like: a sign over those who can be talked to, the subtitles of the one who speaks and, if wanted, the whole talk at the side.
struct NpcTalkView {
  template <class Project>
  static void draw(const Snap &s, const View &v, Project &&project) {
#ifdef _WIN32
    if (!npcTalk.ready) return;
    auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    for (size_t i = 0; i < npcTalk.who.size(); i++) {
      const TalkPerson &p = npcTalk.who[i];
      if (!npcTalk.able(p) || int(i) == npcTalk.now) continue;
      const vec3 at = s.npc[p.slot].p + vec3{0, 2.12f, 0}, to = at - v.eye;
      const float d = len(to);
      float x, y;
      if (d > 16 || !project(at, x, y) || ::W.ray(v.eye, to / d, d) < d - .5f) continue;
      const float a = sat((16 - d) * .4f), z = clampf(90 / d, 11, 17);
      Ink::Dim dim(ink, a);
      ink.box(x - z, y - z * .75f, z * 2, z * 1.3f, z * .5f, C(p.met ? 0x7ad0ff : 0xffc62e));
      ink.poly({{x - 4, y + z * .5f}, {x + 5, y + z * .5f}, {x - 4, y + z * .95f}}, C(p.met ? 0x7ad0ff : 0xffc62e));
      for (int k = -1; k <= 1; k++) ink.disc(x + k * z * .5f, y - z * .1f, z * .15f, C(0x17141f));
      if (p.met && d < 9) ink.text(FN_BODY, 16, x, y - z - 6, C(0xffffff), p.name, 0);
    }
    const float X = ink.W * .5f, B = ink.H - 104;
    if (!npcTalk.caption.empty()) {
      const bool foreign = !npcTalk.captionPl.empty();
      const float z = 22, who = ink.width(FN_CAPS, 20, npcTalk.captionWho + ":") + 9, room = std::min(ink.W - 480, 760.f);
      auto l = ink.even(FN_BODY, z, npcTalk.caption, room - who);
      auto q = foreign ? ink.even(FN_BODY, 19, npcTalk.captionPl, room) : std::vector<std::string>();
      const float h = l.size() * 27.f + q.size() * 24.f + 12;
      float wide = 0;
      for (size_t i = 0; i < l.size(); i++) wide = std::max(wide, ink.width(FN_BODY, z, l[i]) + (i ? 0 : who));
      for (auto &t : q) wide = std::max(wide, ink.width(FN_BODY, 19, t));
      ink.shade(X - wide * .5f - 24, B - h, wide + 48, h, 14, 10, C(Ink::NIGHT, .72f));
      for (size_t i = 0; i < l.size(); i++) {
        const float w = ink.width(FN_BODY, z, l[i]) + (i ? 0 : who), x = X - w * .5f, y = B - h + 19 + i * 27;
        if (!i) ink.text(FN_CAPS, 20, x, y, C(Ink::CAB), npcTalk.captionWho + ":");
        ink.text(FN_BODY, z, x + (i ? 0 : who), y, C(0xffffff), l[i]);
      }
      for (size_t i = 0; i < q.size(); i++) ink.text(FN_BODY, 19, X, B - h + 17 + l.size() * 27 + i * 24, C(0xb9d9ee), q[i], 0);
    }
    if (npcTalk.scores != NpcTalk::BEFORE && (npcTalk.newsT > 0 || (npcTalk.now >= 0 && npcTalk.scores != NpcTalk::AFTER))) {  // the case, at the top of the middle
      const int n = npcTalk.count();
      std::string names;
      for (auto &k : npcTalk.told)
        if (k.compare(0, 5, "nuty:") == 0)
          if (auto *q = npcTalk.person(k.substr(5))) names += (names.empty() ? "" : ", ") + q->name;
      const std::string a = "ZAGINIONE NUTY", b = npcTalk.scores == NpcTalk::AFTER    ? "Sprawa rozwiązana"
                                                   : npcTalk.scores == NpcTalk::READY ? "Powiedz pani Krystynie, kto wziął nuty. Zeznali: " + names
                                                                                     : fmt("Zeznania %d z %d", n, NpcTalk::ENOUGH) + (names.empty() ? "" : ": " + names);
      const float w = std::max(ink.width(FN_CAPS, 16, a), ink.width(FN_BODY, 17, b)) + 32, x = X - w * .5f;
      ink.plate(x, 96, w, 54, .8f, 8);
      ink.text(FN_CAPS, 16, X, 112, C(Ink::CAB), a, 0);
      ink.text(FN_BODY, 17, X, 135, C(0xffffff), b, 0);
    }
    if (npcTalk.now < 0) return;
    const TalkPerson &p = npcTalk.who[npcTalk.now];
    if (!npcTalk.offline()) {
      const std::string m = npcTalk.hold ? "Słucham..." : npcTalk.waiting ? "..." : "Przytrzymaj, aby mówić";
      const float w = ink.width(FN_BODY, 17, m) + 52, x = X - w * .5f, y = ink.H - 90;
      ink.plate(x, y, w, 30, .82f, 8);
      ink.key(x + 9, y + 15, "T", 14, Ink::CAB);
      ink.text(FN_BODY, 17, x + 42, y + 15.5f, C(0xffffff), m);
      if (npcTalk.hold) ink.box(x + 8, y + 32, (w - 16) * sat(npcTalk.micLevel * 3), 3, 1, C(0x66eac5));
    }
    if (npcTalk.offline() || !npcTalk.sh->cfg.panel || npcTalk.turns.empty()) return;
    const float w = 280, x = 24, top = 188, low = ink.H - 226;
    struct Row {
      std::string t;
      bool me, head;
    };
    std::vector<Row> r;
    for (auto &t : npcTalk.turns) {
      r.push_back({t.me ? "Ty" : p.name, t.me, true});
      for (auto &q : ink.wrap(FN_BODY, 16, t.pl.empty() ? t.text : t.pl, w - 24)) r.push_back({q, t.me, false});
    }
    const size_t fit = size_t((low - top - 16) / 20), n = std::min(fit, r.size());
    const float h = n * 20.f + 16;
    ink.plate(x, top, w, h, .74f, 8);
    for (size_t i = 0; i < n; i++) {
      const Row &q = r[r.size() - n + i];
      ink.text(q.head ? FN_CAPS : FN_BODY, q.head ? 14 : 16, x + 12, top + 18 + i * 20, q.head ? C(q.me ? 0x66eac5 : Ink::CAB) : C(0xffffff, .94f), q.t);
    }
#endif
  }
};
