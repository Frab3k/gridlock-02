// What he owns: seven pockets and, once he has bought one, a backpack with 21 places.
struct Satchel {
  enum { POCKETS = 7, ALL = 28, PHOTOS = 6 };
  enum { STACK = 10 };
  int num[ALL] = {};   // how many of it lie there; 0 counts as one
  int slot[ALL] = {};  // 0 empty, else 1 + goods * 4 + colour
  int pack = 0;        // 0 none, else 1 + colour
  bool sporty = true, open = false, map = false;
  float food = 1, water = 1;
  int sel = 0;       // the pocket that the mouse wheel has chosen
  int worn[5] = {};  // what he has on, as in slot: top, trousers, shoes, hat, headphones
  int mending = -1;                    // the medicine for which he is choosing a part of the body
  int screen = 0, app = 0, page = 0;  // looking at: 1 telephone, 2 laptop, 3 game console. See gadget.inc
  float shownT = 0;  // how long the name of the chosen thing stays
  vec2 cur;
  bool has(int code) const {
    for (int q : slot)
      if (q == code) return true;
    return false;
  }
  int places() const { return pack ? ALL : POCKETS; }
  int good(int i) const { return (slot[i] - 1) / 4; }
  int var(int i) const { return (slot[i] - 1) & 3; }
  static int packOf(int shop) {
    for (int i = 0; i < GOOD_N; i++)
      if (GOODS[i].shape == GS_PACK && GOODS[i].shop == shop) return i;
    return 0;
  }
  int packGood() const { return packOf(sporty ? SH_SPORT : SH_CLOTHES); }
  int count(int i) const { return slot[i] ? std::max(1, num[i]) : 0; }
  static bool same(int a, int b) {  // food is food, whatever the colour of its paper
    return a && b && (a == b || ((a - 1) / 4 == (b - 1) / 4 && GOODS[(a - 1) / 4].heal > 0));
  }
  int pileIn(int a, int b, int code) const {  // a pile of the same with room on it, else -1
    for (int i = a; i < b; i++)
      if (same(slot[i], code) && count(i) < STACK) return i;
    return -1;
  }
  void take(int i) {  // one of them is gone
    const int n = count(i) - 1;
    num[i] = n;
    if (n <= 0) slot[i] = num[i] = 0;
  }
  bool lay(int code) {
    int i = pileIn(0, places(), code);
    if (i >= 0) {
      num[i] = count(i) + 1;
      return true;
    }
    if ((i = freeIn(0, places())) < 0) return false;
    slot[i] = code;
    num[i] = 1;
    return true;
  }
  void move(int i, int a, int b) {  // the whole pile, on to others of its kind first
    while (slot[i]) {
      const int k = pileIn(a, b, slot[i]);
      if (k < 0) break;
      num[k] = count(k) + 1;
      take(i);
    }
    if (!slot[i]) return;
    const int k = freeIn(a, b);
    if (k < 0) return;
    slot[k] = slot[i], num[k] = count(i);
    slot[i] = num[i] = 0;
  }
  int freeIn(int a, int b) const {
    for (int i = a; i < b; i++)
      if (!slot[i]) return i;
    return -1;
  }
  int room(bool with) const {
    int n = 0;
    for (int i = 0; i < (with ? ALL : places()); i++) n += !slot[i];
    return n;
  }
  bool add(int g, int v) {
    if (GOODS[g].shape == GS_PACK && !pack) {  // straight onto his back
      pack = 1 + (v & 3);
      sporty = GOODS[g].shop == SH_SPORT;
      return true;
    }
    return lay(1 + g * 4 + (v & 3));
  }
};
static Satchel satchel;
