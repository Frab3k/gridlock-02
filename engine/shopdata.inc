// Shops: what they sell and what one of them consists of. The rooms are fitted out in worlds/shops.inc, buying and stealing are in shopping.inc.
// All names are invented.
enum ShopType { SH_GROCER, SH_CLOTHES, SH_SHOES, SH_TECH, SH_BOOKS, SH_CHEMIST, SH_BAKER, SH_SPORT, SH_TOYS, SH_FLOWERS, SH_GYM, SH_N };
enum GoodShape { GS_BOX, GS_CAN, GS_BOTTLE, GS_FRUIT, GS_LOAF, GS_FOLD, GS_HANG, GS_SHOE, GS_BOOK, GS_PHONE, GS_LAPTOP, GS_BALL, GS_BEAR, GS_FLOWER, GS_CAP, GS_PACK, GS_HEADSET, GS_CAMERA, GS_TOWER, GS_BOARD, GS_GAME, GS_HOOK };
struct Good {
  int shop;
  const char *name;
  int price;
  GoodShape shape;
  vec3 h;           // half size: depth, height, width
  unsigned col[4];
  float heal;       // how much it heals, fills or quenches: see Things in satchel.inc
};
static const Good GOODS[] = {
    {SH_GROCER, "Bread", 3, GS_LOAF, {.07f, .055f, .14f}, {0xb9793a, 0xa8672c, 0xc68a4a, 0x8a5426}, .10f},
    {SH_GROCER, "Milk", 2, GS_BOX, {.036f, .10f, .036f}, {0xf2f4f4, 0xe6eef6, 0xf4f2e8, 0xdfe9ee}, .08f},
    {SH_GROCER, "Tin of beans", 2, GS_CAN, {.037f, .052f, .037f}, {0xb8322a, 0x2f6a3c, 0xd8a53a, 0x2a4f80}, .06f},
    {SH_GROCER, "Mineral water", 1, GS_BOTTLE, {.040f, .15f, .040f}, {0x9cc7dc, 0x8fbfd8, 0xa9d4e4, 0x86b6cc}, .05f},
    {SH_GROCER, "Orange juice", 3, GS_BOX, {.036f, .115f, .045f}, {0xf08a1e, 0xf6b02a, 0xe2562a, 0x8fb83a}, .08f},
    {SH_GROCER, "Pasta", 2, GS_BOX, {.030f, .105f, .060f}, {0x1f4f8f, 0xd43a2c, 0x2f7a52, 0xe0b43c}, .05f},
    {SH_GROCER, "Cereal", 4, GS_BOX, {.032f, .145f, .095f}, {0xe8a21e, 0xc9302c, 0x3a62b0, 0x5a9a3c}, .06f},
    {SH_GROCER, "Crisps", 2, GS_BOX, {.035f, .11f, .080f}, {0xd8262a, 0x3f8f3a, 0xe8b820, 0x7a3a96}, .04f},
    {SH_GROCER, "Apple", 1, GS_FRUIT, {.040f, .040f, .040f}, {0xc22a24, 0x8fb33a, 0xd9a02c, 0xb8322e}, .06f},
    {SH_CLOTHES, "T-shirt", 15, GS_FOLD, {.13f, .014f, .11f}, {0xe9e7e2, 0x26282c, 0x7a2f35, 0x4a6a80}, 0},
    {SH_CLOTHES, "Jeans", 45, GS_FOLD, {.14f, .020f, .12f}, {0x2f4666, 0x24344c, 0x5b7391, 0x1d232c}, 0},
    {SH_CLOTHES, "Jacket", 90, GS_HANG, {.25f, .38f, .030f}, {0x23262b, 0x5a4633, 0x3d4a3a, 0x6d2f2c}, 0},
    {SH_CLOTHES, "Dress", 60, GS_HANG, {.20f, .48f, .018f}, {0xa83248, 0x2f4a6d, 0xd9c7a4, 0x5b7a5a}, 0},
    {SH_CLOTHES, "Shirt", 30, GS_HANG, {.23f, .36f, .016f}, {0xe6ebf0, 0x9db4cc, 0xd7b9b4, 0x59697a}, 0},
    {SH_SHOES, "Trainers", 70, GS_SHOE, {.14f, .055f, .048f}, {0xeeeeea, 0x2a2c30, 0xc23a30, 0x3a6aa8}, 0},
    {SH_SHOES, "Leather shoes", 95, GS_SHOE, {.145f, .050f, .046f}, {0x3a2418, 0x1a1613, 0x6b4327, 0x2a1b14}, 0},
    {SH_SHOES, "Winter boots", 110, GS_SHOE, {.14f, .105f, .050f}, {0x7a5230, 0x26221f, 0x8f6a42, 0x4a3a2c}, 0},
    {SH_SHOES, "Sandals", 35, GS_SHOE, {.13f, .030f, .046f}, {0x9a6a40, 0xc9a070, 0x4a3626, 0xb8483c}, 0},
    {SH_TECH, "Mobile phone", 180, GS_PHONE, {.010f, .070f, .034f}, {0x16181b, 0xb9bdc2, 0x2a3a52, 0x4a2f4a}, 0},
    {SH_TECH, "Laptop", 450, GS_LAPTOP, {.12f, .11f, .165f}, {0xa9adb2, 0x2a2c30, 0x8e9398, 0xc3c6c9}, 0},
    {SH_TECH, "Headphones", 60, GS_BOX, {.050f, .11f, .090f}, {0x1e2126, 0xe8e8e6, 0xb8302c, 0x2f5a9a}, 0},
    {SH_TECH, "Camera", 150, GS_BOX, {.060f, .075f, .085f}, {0x202226, 0xd8a82c, 0x3a3e44, 0x7a7e84}, 0},
    {SH_TECH, "Video game", 40, GS_BOX, {.010f, .095f, .068f}, {0x2f8a4a, 0x2a5ab0, 0xa82a3a, 0x3a3a44}, 0},
    {SH_BOOKS, "Detective story", 12, GS_BOOK, {.065f, .100f, .016f}, {0x7a1f24, 0x1f3a52, 0x26262a, 0xb98a2f}, 0},
    {SH_BOOKS, "Novel", 14, GS_BOOK, {.070f, .110f, .020f}, {0x3f6b5a, 0xd9cdb0, 0x8f4a3a, 0x4a4f7a}, 0},
    {SH_BOOKS, "City guide", 15, GS_BOOK, {.065f, .095f, .013f}, {0xe2b13a, 0x2f7f9f, 0xc8452e, 0x5a8a3c}, 0},
    {SH_BOOKS, "Picture book of Warsaw", 40, GS_BOOK, {.110f, .135f, .024f}, {0xe8e4da, 0x31343a, 0x9c2c2c, 0x37566e}, 0},
    {SH_CHEMIST, "Plasters", 4, GS_BOX, {.018f, .045f, .060f}, {0xf0ece2, 0xd9a27a, 0x4a9ac0, 0xe8e6df}, .15f},
    {SH_CHEMIST, "Painkillers", 6, GS_BOX, {.016f, .035f, .055f}, {0xf4f4f2, 0xd8302c, 0x2f6ab0, 0x3f9a6a}, .30f},
    {SH_CHEMIST, "Vitamins", 9, GS_CAN, {.030f, .055f, .030f}, {0xf08a1e, 0xf2f2ee, 0x4a9a3c, 0xe8c22a}, .20f},
    {SH_CHEMIST, "Cough syrup", 8, GS_BOTTLE, {.028f, .080f, .028f}, {0x5a2f1c, 0x7a3a22, 0x4a2a1a, 0x6a3420}, .20f},
    {SH_CHEMIST, "Shampoo", 6, GS_BOTTLE, {.032f, .100f, .032f}, {0xe8e4ee, 0x7ab8a8, 0xd98fae, 0x4a7ab8}, 0},
    {SH_CHEMIST, "Toothpaste", 3, GS_BOX, {.020f, .022f, .095f}, {0xf2f4f6, 0xd8302c, 0x2f8ac0, 0x3fa08a}, 0},
    {SH_BAKER, "Bread roll", 1, GS_LOAF, {.045f, .035f, .055f}, {0xd29a55, 0xc4853f, 0xdcae6c, 0xb8783a}, .06f},
    {SH_BAKER, "Rye bread", 4, GS_LOAF, {.080f, .060f, .150f}, {0x7a4a26, 0x8f5a30, 0x6a3e20, 0x9a6436}, .12f},
    {SH_BAKER, "Doughnut", 2, GS_FRUIT, {.050f, .032f, .050f}, {0xb8743a, 0xc98a52, 0xe0a8b4, 0x5a3420}, .10f},
    {SH_BAKER, "Cheesecake", 5, GS_BOX, {.060f, .035f, .050f}, {0xe8c878, 0xf0dca4, 0xd9b05c, 0xc9883c}, .15f},
    {SH_SPORT, "Football", 30, GS_BALL, {.11f, .11f, .11f}, {0xf0f0ec, 0xe8e8e4, 0xd42a30, 0xf4f4f0}, 0},
    {SH_SPORT, "Fan scarf", 20, GS_FOLD, {.12f, .022f, .09f}, {0xd4202c, 0xf2f0ec, 0xd4202c, 0xf2f0ec}, 0},
    {SH_SPORT, "Fan shirt", 60, GS_HANG, {.24f, .36f, .018f}, {0xf2f0ec, 0xd4202c, 0xf2f0ec, 0x2a2c30}, 0},
    {SH_SPORT, "Cap", 18, GS_CAP, {.095f, .055f, .080f}, {0xd4202c, 0xf2f0ec, 0x22252a, 0x2f4a7a}, 0},
    {SH_TOYS, "Teddy bear", 22, GS_BEAR, {.085f, .130f, .085f}, {0xa8713e, 0xd9b98a, 0x6a4428, 0xe6dccb}, 0},
    {SH_TOYS, "Building blocks", 35, GS_BOX, {.045f, .120f, .160f}, {0xd8302c, 0x2a62b8, 0xf0b81e, 0x3a9a4a}, 0},
    {SH_TOYS, "Board game", 28, GS_BOX, {.030f, .140f, .140f}, {0x3a7a6a, 0x8a3a7a, 0xd87a2c, 0x2f4f8a}, 0},
    {SH_TOYS, "Beach ball", 8, GS_BALL, {.095f, .095f, .095f}, {0xf0b81e, 0x2a8ac8, 0xe0482f, 0x5ab04a}, 0},
    {SH_FLOWERS, "Tulips", 10, GS_FLOWER, {.070f, .200f, .070f}, {0xd8303c, 0xf0c02a, 0xe88ab0, 0x9a4ab0}, 0},
    {SH_FLOWERS, "Roses", 18, GS_FLOWER, {.070f, .230f, .070f}, {0xa81a2a, 0xf0e6dc, 0xe07a8a, 0xc22a34}, 0},
    {SH_FLOWERS, "Sunflowers", 14, GS_FLOWER, {.080f, .260f, .080f}, {0xf0b01e, 0xe8a018, 0xf4c02c, 0xe09a14}, 0},
    {SH_SPORT, "Backpack", 45, GS_PACK, {.090f, .230f, .155f}, {0x2f6a3f, 0xc8402c, 0x26303c, 0xe0962a}, 0},
    {SH_CLOTHES, "City backpack", 55, GS_PACK, {.085f, .220f, .150f}, {0x26282c, 0x7a2f35, 0x9a7a52, 0x3a5a80}, 0},
    {SH_CHEMIST, "Bandage", 5, GS_CAN, {.034f, .034f, .034f}, {0xf6f6f2, 0xf2f0ea, 0xf6f6f2, 0xf4f4f0}, .50f},
    // what comes out of the boxes; not for sale
    {SH_N, "Headphones, unpacked", 60, GS_HEADSET, {.045f, .095f, .085f}, {0x1e2126, 0xe8e8e6, 0xb8302c, 0x2f5a9a}, 0},
    {SH_N, "Camera, unpacked", 150, GS_CAMERA, {.045f, .045f, .065f}, {0x202226, 0xb08a2c, 0x3a3e44, 0x7a7e84}, 0},
    {SH_N, "Game cartridge", 40, GS_GAME, {.008f, .050f, .045f}, {0x2f8a4a, 0x2a5ab0, 0xa82a3a, 0x3a3a44}, 0},
    {SH_N, "Something built of blocks", 35, GS_TOWER, {.060f, .130f, .060f}, {0xd8302c, 0x2a62b8, 0xf0b81e, 0x3a9a4a}, 0},
    {SH_N, "Board game, unpacked", 28, GS_BOARD, {.110f, .020f, .110f}, {0x3a7a6a, 0x8a3a7a, 0xd87a2c, 0x2f4f8a}, 0},
    {SH_TECH, "Video camera", 220, GS_CAMERA, {.075f, .055f, .050f}, {0x26282c, 0x9a9ea4, 0x3a3e44, 0x5a2a30}, 0},
    {SH_SPORT, "Grapple hook", 30, GS_HOOK, {.105f, .075f, .105f}, {0xb9742c, 0x2f6a9a, 0x9a2f2f, 0x4a7a3a}, 0},  // last, so that saved games keep their numbers
};
static const int GOOD_N = int(sizeof GOODS / sizeof GOODS[0]);
// Only what is of some use is still on the shelves. The others keep their numbers, for saved games.
static bool forSale(int g) {
  static const std::vector<bool> ok = [] {
    std::vector<bool> v;
    for (auto &q : GOODS) {
      bool b = q.shop < SH_N;
      for (const char *n : {"Pasta", "Cereal", "Dress", "Leather shoes", "Sandals", "Novel", "Picture book of Warsaw", "Vitamins", "Cough syrup", "Shampoo", "Toothpaste", "Cheesecake", "Fan scarf", "Sunflowers"}) b &= strcmp(q.name, n) != 0;
      v.push_back(b);
    }
    return v;
  }();
  return ok[g];
}
struct ShopName {
  const char *name, *sub;
  unsigned bg, fg;
};
static const ShopName SHOP_NAME[SH_N][4] = {
    {{"ZIELONY KOSZYK", "SPO\u017bYWCZY", 0x2f7a3c, 0xffffff}, {"SPI\u017bARNIA U BASI", "ARTYKU\u0141Y SPO\u017bYWCZE", 0xf2c12e, 0x2a2a2a}, {"POD KASZTANEM", "DELIKATESY", 0x7a1f2a, 0xf4e6c4}, {"NA ROGU", "SKLEP CA\u0141ODOBOWY", 0x1f3f7a, 0xffffff}},
    {{"NITKA I GUZIK", "ODZIE\u017b", 0x1c1d20, 0xffffff}, {"PLOTKA MODY", "DAMSKA I M\u0118SKA", 0xf1ede6, 0x1c1d20}, {"SZPULKA", "MODA", 0xb9a184, 0x1f1a16}, {"\u0141ATA", "UBRANIA", 0x37506a, 0xf2efe8}},
    {{"SZNUR\u00d3WKA", "OBUWIE", 0xc8402c, 0xffffff}, {"LEWY I PRAWY", "BUTY", 0x2b2d31, 0xf0c33a}, {"DOBRY KROK", "OBUWIE", 0xefe9dd, 0x5a3a22}, {"PANTOFELEK", "SALON OBUWIA", 0x5a2f45, 0xf4e4ea}},
    {{"KABELEK", "ELEKTRONIKA", 0xf0c419, 0x1c1c1e}, {"WOLT I SYN", "RTV - AGD - GSM", 0x14306a, 0xffffff}, {"PIKSELOWNIA", "KOMPUTERY I TELEFONY", 0x1e2024, 0x5ad0e0}, {"BEZPIECZNIK", "ELEKTRONIKA", 0xb5282a, 0xffffff}},
    {{"ZAK\u0141ADKA", "KSI\u0118GARNIA", 0x1f4a3f, 0xf0e2b8}, {"TOM I TOMIK", "KSI\u0118GARNIA", 0x6a2a22, 0xf4e8d0}, {"O\u015aLE USZY", "KSI\u0104\u017bKI - PRASA", 0xe6dcc4, 0x2a3a4a}, {"ROZDZIA\u0141 PIERWSZY", "KSI\u0118GARNIA", 0x2a2f55, 0xffffff}},
    {{"RUMIANEK", "APTEKA", 0x1f8a55, 0xffffff}, {"POD D\u0118BEM", "APTEKA", 0xf4f6f4, 0x1f7a4a}, {"MYDLARNIA", "DROGERIA", 0x3a8fb0, 0xffffff}, {"PIANKA", "DROGERIA", 0xd86a92, 0xffffff}},
    {{"Z\u0141OTY K\u0141OS", "PIEKARNIA", 0x7a4a22, 0xf8dfa8}, {"U M\u0141YNARZA", "PIEKARNIA - KAWA", 0xefe0c2, 0x5a3418}, {"DRO\u017bD\u017bOWKA", "CUKIERNIA", 0xc7607a, 0xfff4e8}, {"CHRUPKA", "PIEKARNIA", 0x2f2a26, 0xf0b860}},
    {{"DWUNASTY ZAWODNIK", "SKLEP KIBICA", 0xd01f2c, 0xffffff}, {"ROZGRZEWKA", "SPORT", 0x1a1c20, 0xe8402c}, {"POPRZECZKA", "SPORT I TURYSTYKA", 0x2f6a3f, 0xffffff}, {"OSTATNI GWIZDEK", "SKLEP SPORTOWY", 0xf2f0ec, 0xd01f2c}},
    {{"B\u0104CZEK", "ZABAWKI", 0xf0801e, 0xffffff}, {"MI\u015a I SP\u00d3\u0141KA", "ZABAWKI", 0x3a7ac0, 0xfff0b0}, {"KLOCEK", "ZABAWKI", 0xd8302c, 0xffe04a}, {"KOLEJKOWO MA\u0141E", "ZABAWKI I GRY", 0x4a8a3a, 0xffffff}},
    {{"STOKROTKA U EWY", "KWIACIARNIA", 0x4a7a4a, 0xfff4dc}, {"P\u0104CZEK", "KWIATY", 0xf4dfe4, 0x8a2a4a}, {"KONEWKA", "KWIATY I DONICZKI", 0x2f5f6a, 0xffffff}, {"BUKIET", "KWIACIARNIA", 0x6a2f4a, 0xffe4ec}},
    {{"\u017bELAZNY POWI\u015aLAK", "SI\u0141OWNIA", 0x17181c, 0xf2c12e}, {"SZTANGA", "SI\u0141OWNIA - BIE\u017bNIE", 0xb8282c, 0xffffff}, {"POT I \u0141ZY", "SI\u0141OWNIA CA\u0141ODOBOWA", 0x1f3f5a, 0xffffff}, {"SETKA", "KLUB SPORTOWY", 0xf0ede6, 0xb8282c}},
};
static const char *shopTitle(int type, int i) { return SHOP_NAME[type][i].name; }
struct ShopSigns {
  inline static vec4 front[SH_N][4], mall, pay, sale;
  static void paint() {
    static const char *font[] = {F_FUTURA, F_HELV, F_ROCK, F_COPPER};
    for (int t = 0; t < SH_N; t++)
      for (int i = 0; i < 4; i++)
        front[t][i] = gAtlas.add(640, 104, [&](Paint &p) {
          const ShopName &n = SHOP_NAME[t][i];
          p.all(n.bg);
          p.text(n.name, font[(t + i) % 4], 56, 320, 46, n.fg, 600);
          p.text(n.sub, F_HELV, 19, 320, 11, n.fg, 560);
        });
    mall = gAtlas.add(1200, 170, [](Paint &p) {
      p.all(0xf4f2ee);
      p.fill(0xd01f2c, 0, 0, 1200, 46);
      p.text("GALERIA STADION", F_FUTURA, 104, 600, 66, 0xd01f2c, 1140);
      p.text("SKLEPY - KAWIARNIE - BOISKO", F_HELV, 27, 600, 13, 0xffffff, 1100);
    });
    pay = gAtlas.add(240, 80, [](Paint &p) {
      p.all(0x1f6a3a);
      p.text("KASA", F_HELV, 56, 120, 20, 0xffffff, 220);
    });
    sale = gAtlas.add(240, 240, [](Paint &p) {
      p.all(0xd01f2c);
      p.text("-50%", F_FUTURA, 104, 120, 96, 0xffffff, 220);
      p.text("WYPRZEDA\u017b", F_HELV, 32, 120, 44, 0xffffff, 220);
    });
  }
};
struct ShopItem {
  vec3 p;        // the middle of its underside
  float yaw;     // the way it faces
  uint8_t good, var;
  bool gone = false;
};
struct ShopPlace {
  vec3 c, n, s;                // middle of the floor, the way to the door, and to the right hand of that
  float X = 3, Z = 3, H = 3;   // half depth, half width and height of the room
  float doorX = 3, doorZ = 0, doorW = 1;
  int type = 0, name = 0, side = 1, alarmed = 0;
  bool mall = false;
  vec3 till, clerk;
  std::vector<ShopItem> item;
  struct Station {
    vec3 p;
    float yaw;
    int kind;
  };
  std::vector<Station> station;  // in a gym. kind: 0 treadmill, 1 barbell
  // The goods are kept in lots of LOT, so that taking one thing does not mean modelling the whole shop again. state: 0 to be made, 1 as it is, 2 in full.
  static constexpr size_t LOT = 80;
  std::vector<std::shared_ptr<GpuMesh>> goods;
  std::vector<uint8_t> state;
  void touch(size_t i) {
    if (i / LOT < state.size()) state[i / LOT] = 0;
  }
  void pack() {
    for (auto &q : goods)
      if (q) q->free();
    goods.clear();
    state.clear();
  }
  bool solid = false, fine = false;  // solid: its walls are partitions in a larger room
  float alarm = 0;
  vec3 at(float x, float z, float y = 0) const { return c + n * x + s * z + vec3{0, y, 0}; }
  vec2 in(vec3 p) const { return {dot(p - c, n), dot(p - c, s)}; }
  vec3 door() const { return at(doorX, doorZ); }
  bool inside(vec3 p) const {
    const vec2 q = in(p);
    return q.x > -X - 1.5f && q.x < doorX - .05f && fabsf(q.y) < Z + 2.5f && fabsf(p.y - c.y - .5f) < 1.8f;
  }
  const char *title() const { return shopTitle(type, name); }
};
// The printing on boxes, tins, bottles and book covers. All brands are invented.
struct PackArt {
  inline static std::vector<vec4> art[4];  // by colour, then by good; w 0: none
  static bool has(int good) { return good < int(art[0].size()) && art[0][good].z != 0; }
  struct Print {
    const char *good, *top, *sub;
    int pic;
    unsigned ink;
  };
  static void picture(Paint &p, int pic, float x, float y, float r, unsigned c, unsigned dark) {
    const unsigned W_ = 0xfdfaf0;
    auto oval = [&](unsigned k, float ax, float ay, float rx, float ry) { p.disc(k, x + ax * r, y + ay * r, rx * r, ry * r); };
    auto bar = [&](unsigned k, float ax, float ay, float w, float h) { p.fill(k, x + ax * r, y + ay * r, w * r, h * r); };
    auto line = [&](unsigned k, float a, float b, float d, float e, float w) { p.line(k, x + a * r, y + b * r, x + d * r, y + e * r, w * r); };
    switch (pic) {
      case 0: oval(W_, 0, -.05f, .95f, .75f); oval(0x2a2a2a, -.35f, .1f, .3f, .22f); oval(0x2a2a2a, .45f, -.2f, .26f, .3f); break;                                       // cow spots: milk
      case 1: oval(0xf08a1e, 0, 0, .85f, .85f); oval(0xffc25a, 0, 0, .7f, .7f); for (int i = 0; i < 8; i++) line(0xf08a1e, 0, 0, cosf(i * TAU / 8) * .68f, sinf(i * TAU / 8) * .68f, .07f); break;  // orange
      case 2: for (int i = 0; i < 9; i++) line(0xf2c95a, -.8f + i * .2f, -.8f, -.5f + i * .13f, .85f, .08f); break;                                                    // spaghetti
      case 3: oval(W_, 0, -.35f, .95f, .55f); for (int i = 0; i < 14; i++) oval(i % 3 ? 0xe0a040 : 0xc87a2a, sinf(i * 2.4f) * .65f, -.25f + cosf(i * 1.7f) * .3f, .15f, .11f); break;  // a bowl of flakes
      case 4: for (int i = 0; i < 6; i++) oval(i & 1 ? 0xf6d06a : 0xe8b840, -.6f + i * .25f, sinf(i * 2.f) * .4f, .42f, .26f); break;                                    // crisps
      case 5: for (int i = 0; i < 9; i++) oval(i & 1 ? 0xc8562a : 0xa8401c, sinf(i * 2.4f) * .6f, cosf(i * 2.4f) * .45f, .24f, .15f); break;                             // beans
      case 6: p.poly(0x4aa0d8, {{x, y + r}, {x + .62f * r, y - .1f * r}, {x - .62f * r, y - .1f * r}}); oval(0x4aa0d8, 0, -.25f, .65f, .6f); oval(W_, -.25f, -.3f, .13f, .2f); break;  // a drop
      case 7:  // headphones
        for (int i = 0; i < 22; i++) {
          const float a = PI * i / 22, b = PI * (i + 1) / 22;
          line(dark, cosf(a) * .72f, sinf(a) * .8f - .05f, cosf(b) * .72f, sinf(b) * .8f - .05f, .15f);
        }
        for (float s : {-1.f, 1.f}) {
          oval(dark, s * .70f, -.28f, .27f, .42f);
          oval(c, s * .74f, -.28f, .15f, .28f);
          oval(0x9aa0a6, s * .50f, -.28f, .08f, .34f);
        }
        break;
      case 8: bar(dark, -.9f, -.5f, 1.8f, 1.05f); bar(dark, -.4f, .5f, .7f, .25f); oval(0xb8bcc0, 0, 0, .46f, .46f); oval(0x14181e, 0, 0, .36f, .36f); oval(0x4a6ab0, -.08f, .1f, .14f, .14f); bar(0xf0e8c0, .5f, .22f, .26f, .18f); break;  // camera
      case 9: oval(dark, -.45f, 0, .5f, .45f); oval(dark, .45f, 0, .5f, .45f); bar(dark, -.45f, -.35f, .9f, .75f); bar(W_, -.62f, -.06f, .36f, .12f); bar(W_, -.50f, -.18f, .12f, .36f); oval(0xe23a30, .36f, -.08f, .1f, .1f); oval(0xf0c02a, .58f, .1f, .1f, .1f); break;  // game pad
      case 10: for (int i = -1; i <= 1; i++) line(0xe0b088, -.7f, i * .42f - .2f, .7f, i * .42f + .2f, .28f); break;                                                    // plasters
      case 11: oval(W_, -.3f, .1f, .42f, .42f); line(dark, -.62f, .1f, .02f, .1f, .05f); oval(0xe8483c, .42f, -.25f, .36f, .36f); break;                                // pills
      case 12: line(0xe8f4fa, -.8f, .1f, .8f, .1f, .42f); line(0x3aa0c8, -.8f, .1f, .8f, .1f, .12f); break;                                                             // a stripe of paste
      case 13: { static const unsigned k[] = {0xd8302c, 0x2a62b8, 0xf0b81e, 0x3a9a4a}; for (int j = 0; j < 4; j++) for (int i = 0; i < 4 - j; i++) { bar(k[(i + j * 2) & 3], -.8f + j * .2f + i * .4f, -.7f + j * .36f, .38f, .32f); bar(k[(i + j * 2) & 3], -.70f + j * .2f + i * .4f, -.40f + j * .36f, .16f, .09f); } break; }  // blocks
      case 14: for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) bar((i + j) & 1 ? W_ : dark, -.7f + i * .35f, -.7f + j * .35f, .35f, .35f); oval(0xe23a30, -.15f, .35f, .16f, .2f); oval(0xf0c02a, .4f, -.2f, .16f, .2f); break;  // a board
      case 15: for (int i = 0; i < 3; i++) line(0xf4f4f0, -.75f, -.3f + i * .3f, .75f, -.3f + i * .3f, .2f); line(0xd8302c, -.25f, 0, .25f, 0, .13f); line(0xd8302c, 0, -.25f, 0, .25f, .13f); break;  // bandage, with a cross
      case 16: bar(0x14181e, -.9f, -.6f, 1.8f, .5f); for (int i = 0; i < 6; i++) bar(0x14181e, -.85f + i * .3f, -.2f, .24f, .3f + .5f * fabsf(sinf(i * 2.1f + 1))); oval(0xf0d890, .45f, .75f, .2f, .2f); break;  // roofs at night
      case 17: for (int i = 0; i < 4; i++) line(0x9ac8e0, -.9f, -.6f + i * .2f, .9f, -.6f + i * .2f + .06f, .07f); line(dark, -.9f, .1f, .9f, .1f, .08f); line(dark, .2f, .1f, .3f, .95f, .08f); for (int i = 0; i < 5; i++) line(dark, .3f, .9f, -.8f + i * .3f, .1f, .025f); break;  // bridge over the river
      case 18: oval(0x9a4ab0, -.3f, -.2f, .3f, .3f); oval(0x7a3a96, .1f, -.3f, .3f, .3f); oval(0xb06ac8, -.05f, .1f, .3f, .3f); line(0x3f8f3a, 0, .3f, .1f, .8f, .08f); break;  // berries
      default: break;
    }
  }
  static void paint() {
    static const Print P[] = {{"Milk", "MLEKO", "prosto z \u0142\u0105ki", 0, 0x1f4f8f},          {"Orange juice", "SOK", "POMARA\u0143CZOWY", 1, 0xffffff},
                              {"Pasta", "MAKARON", "NITKI  500 g", 2, 0xffffff},        {"Cereal", "MIODUSIE", "p\u0142atki \u015bniadaniowe", 3, 0xffffff},
                              {"Crisps", "CHRUPACZE", "SOLONE", 4, 0xffffff},           {"Tin of beans", "FASOLA", "w sosie", 5, 0xffffff},
                              {"Mineral water", "\u0179R\u00d3DLANKA", "woda", 6, 0x1f4f8f},      {"Headphones", "S\u0141UCHAWKI", "czysty d\u017awi\u0119k  *  30 godzin", 7, 0xffffff},
                              {"Camera", "APARAT", "FOTOGRAFICZNY", 8, 0xffffff},       {"Video game", "SKARPA 3D", "GRA WIDEO", 9, 0xffffff},
                              {"Plasters", "PLASTRY", "20 sztuk", 10, 0x1f6a8a},        {"Painkillers", "NIEBOLIN", "tabletki", 11, 0x26303c},
                              {"Vitamins", "WITAMINY", "z malin", 18, 0x26303c},        {"Cough syrup", "SYROP", "na kaszel", 18, 0xffffff},
                              {"Shampoo", "PIANKA", "szampon", 6, 0x26303c},            {"Toothpaste", "BIA\u0141Y Z\u0104B", "PASTA", 12, 0x1f6a8a},
                              {"Building blocks", "KLOCKI", "500 ELEMENT\u00d3W", 13, 0xffffff}, {"Board game", "WY\u015aCIG PRZEZ WIS\u0141\u0118", "gra planszowa", 14, 0xffffff},
                              {"Bandage", "BANDA\u017b", "5 m", 15, 0xc02a2a},               {"Detective story", "TRUP NA SOLCU", "krymina\u0142", 16, 0xf0d890},
                              {"Novel", "MG\u0141A NAD WIS\u0141\u0104", "powie\u015b\u0107", 17, 0xf6f0e0},     {"City guide", "WARSZAWA", "przewodnik", 17, 0x26262a},
                              {"Picture book of Warsaw", "WARSZAWA", "album", 16, 0x9c2c2c}};
    for (int v = 0; v < 4; v++) {
      art[v].assign(GOOD_N, vec4{0, 0, 0, 0});
      for (int g = 0; g < GOOD_N; g++)
        for (auto &q : P) {
          if (strcmp(q.good, GOODS[g].name)) continue;
          const Good &o = GOODS[g];
          const bool round = o.shape == GS_CAN || o.shape == GS_BOTTLE, book = o.shape == GS_BOOK;
          const float aw = round ? 2.2f * o.h.x : book ? 2 * o.h.x : 2 * o.h.z, ah = round ? (o.shape == GS_CAN ? 1.6f : .9f) * o.h.y : 2 * o.h.y;
          const int W = aw > ah ? 256 : std::max(96, int(256 * aw / ah)), H = aw > ah ? std::max(56, int(256 * ah / aw)) : 256;
          art[v][g] = gAtlas.add(W, H, [&](Paint &p) {
            const unsigned c = o.col[v];
            const vec3 k = rgb(c);
            const bool lightBg = k.x * .3f + k.y * .6f + k.z * .1f > .42f;
            const unsigned ink = lightBg && q.ink == 0xffffff ? 0x26262a : !lightBg && q.ink != 0xffffff && !book ? 0xffffff : book ? (lightBg ? 0x2a2622 : 0xf4e8c8) : q.ink, dark = lightBg ? 0x26282c : q.pic >= 7 && q.pic <= 9 ? 0xd4d8de : 0x101216;
            p.all(c);
            if (W > H * 2.2f) {  // long and flat: the picture beside the name
              picture(p, q.pic, W * .16f, H * .5f, H * .36f, c, dark);
              p.text(q.top, F_FUTURA, H * .46f, W * .62f, H * .62f, ink, W * .66f);
              p.text(q.sub, F_HELV, H * .20f, W * .62f, H * .22f, ink, W * .6f);
              return;
            }
            const float band = book ? 0 : H * .10f;
            if (band > 0) p.fill(lightBg ? 0x2a4a7a : 0xf4f0e4, 0, 0, (float)W, band, .85f);
            p.fill(lightBg ? 0xffffff : 0x000000, 0, H * .24f, (float)W, H * .46f, .16f);
            picture(p, q.pic, W * .5f, H * .47f, std::min(W * .36f, H * .23f), c, dark);
            p.text(q.top, book ? F_ROCK : F_FUTURA, std::min(H * .17f, W * .26f), W * .5f, H * .85f, ink, W * .90f);
            p.text(q.sub, F_HELV, std::min(H * .07f, W * .11f), W * .5f, H * .17f, ink, W * .88f);
            if (!book && !round) p.frame(lightBg ? 0x2a4a7a : 0xf4f0e4, 3, 3);
          });
        }
    }
  }
};
// What is in a box: the good that is left after unpacking, or -1.
static int unpacked(int good) {
  static const char *k[][2] = {{"Headphones", "Headphones, unpacked"}, {"Camera", "Camera, unpacked"}, {"Video game", "Game cartridge"},
                               {"Building blocks", "Something built of blocks"}, {"Board game", "Board game, unpacked"}};
  for (auto &q : k)
    if (!strcmp(GOODS[good].name, q[0]))
      for (int i = 0; i < GOOD_N; i++)
        if (!strcmp(GOODS[i].name, q[1])) return i;
  return -1;
}
// One piece of merchandise. x points at the customer, y up, z along the shelf. fine: 0 across the shop, 1 on the shelf in front of him, 2 in his hand.
static void drawGood(MB &m, int good, int var, vec3 p, float yaw, float k = 1, int fine = 2) {
  const Good &g = GOODS[good];
  const vec3 h = g.h * k, c = rgb(g.col[var & 3]), pale = c * .25f + vec3{.70f, .69f, .66f};
  const int R = fine > 1 ? 36 : fine ? 18 : 8, Q = fine > 1 ? 22 : fine ? 11 : 5;  // sides of round things, and rings of balls
  const bool art = fine && PackArt::has(good);
  const vec4 uv = art ? PackArt::art[var & 3][good] : vec4{};
  m.X = mAt(p, yaw);
  m.st = S(c, M_PLAIN, .5f);
  auto print = [&](vec3 a, vec3 r, vec3 u) {
    m.st = S(vec3{1, 1, 1}, M_SIGN, .75f);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  };
  auto label = [&](float r, float y0, float y1, float turn) {  // round the front of a tin or a bottle, printed from edge to edge
    const int n = fine > 1 ? 20 : 10;
    m.st = S(vec3{1, 1, 1}, M_SIGN, .75f);
    for (int i = 0; i < n; i++) {
      const float a = (.5f - (float)i / n) * turn, b = (.5f - (float)(i + 1) / n) * turn, u0 = lerp(uv.x, uv.z, (float)i / n), u1 = lerp(uv.x, uv.z, (float)(i + 1) / n);
      m.quadUV({cosf(a) * r, y0, sinf(a) * r}, {cosf(b) * r, y0, sinf(b) * r}, {cosf(b) * r, y1, sinf(b) * r}, {cosf(a) * r, y1, sinf(a) * r}, {u0, uv.y, u1, uv.w});
    }
  };
  auto turned = [&](std::initializer_list<vec2> prof) {  // a body of revolution: radius and height
    const vec2 *q = prof.begin();
    for (size_t i = 0; i + 1 < prof.size(); i++) m.cyl({0, q[i].y, 0}, {0, q[i + 1].y, 0}, q[i].x, q[i + 1].x, R, false);
  };
  switch (g.shape) {
    case GS_BOX: {
      const float e = std::min(h.x, std::min(h.y, h.z)) * (fine > 1 ? .06f : .04f);
      if (fine)
        m.roundBox({0, h.y, 0}, h, e);
      else
        m.box({0, h.y, 0}, h, 4);
      if (!art) {
        m.st = S(pale, M_PLAIN, .5f);
        m.box({h.x + .0008f, h.y * 1.25f, 0}, {.0008f, h.y * .28f, h.z * .8f}, 1);
        break;
      }
      print({h.x + .0007f, e, h.z - e}, {0, 0, -2 * (h.z - e)}, {0, 2 * (h.y - e), 0});
      if (fine > 1) {
        print({-h.x - .0007f, e, -h.z + e}, {0, 0, 2 * (h.z - e)}, {0, 2 * (h.y - e), 0});
        m.st = S(pale, M_PLAIN, .6f);  // the flap, and a bar code on the side
        m.box({0, 2 * h.y + .0003f, 0}, {h.x * .92f, .0005f, .0009f}, 0);
        m.st = S(0xf4f4f0, M_PLAIN, .6f);
        m.box({0, h.y * .45f, h.z + .0004f}, {h.x * .7f, h.y * .22f, .0004f}, 0);
        m.st = S(0x18181a, M_PLAIN, .6f);
        for (int i = 0; i < 11; i++) m.box({h.x * (-.58f + i * .116f), h.y * .47f, h.z + .0009f}, {h.x * (i % 3 ? .018f : .036f), h.y * .16f, .0003f}, 0);
      }
      break;
    }
    case GS_CAN: {
      m.st = S(art && g.shop != SH_CHEMIST ? vec3{.62f, .64f, .66f} : c, art && g.shop != SH_CHEMIST ? M_METAL : M_PLAIN, .35f, 0, .8f);
      if (fine) {
        turned({{h.x * .94f, 0}, {h.x, .003f * k}, {h.x, 2 * h.y - .003f * k}, {h.x * .94f, 2 * h.y}});
        m.cyl({0, 2 * h.y - .004f * k, 0}, {0, 2 * h.y - .002f * k, 0}, h.x * .93f, h.x * .93f, R, true);
      } else
        m.cyl({0, 0, 0}, {0, 2 * h.y, 0}, h.x, h.x, R, true);
      if (art) {
        m.st = S(c, M_PLAIN, .5f);
        m.cyl({0, h.y * .2f, 0}, {0, h.y * 1.8f, 0}, h.x + .0006f, h.x + .0006f, R, false);
        label(h.x + .0012f, h.y * .2f, h.y * 1.8f, 2.2f);
      } else {
        m.st = S(pale, M_PLAIN, .5f);
        m.cyl({0, h.y * .55f, 0}, {0, h.y * 1.2f, 0}, h.x + .001f, h.x + .001f, R, false);
      }
      if (fine > 1 && !strcmp(g.name, "Bandage"))
        for (int i = 0; i < 4; i++) m.cyl({0, 2 * h.y + .0002f * i, 0}, {0, 2 * h.y + .0002f * (i + 1), 0}, h.x * (.85f - i * .2f), h.x * (.78f - i * .2f), R, false);
      break;
    }
    case GS_BOTTLE:
      m.st = S(c, M_PLAIN, .15f);
      if (fine)
        turned({{h.x * .86f, 0}, {h.x, h.y * .05f}, {h.x, h.y * .42f}, {h.x * .93f, h.y * .47f}, {h.x * .93f, h.y * 1.02f}, {h.x, h.y * 1.07f}, {h.x, h.y * 1.30f}, {h.x * .88f, h.y * 1.45f}, {h.x * .60f, h.y * 1.62f}, {h.x * .36f, h.y * 1.74f}, {h.x * .34f, h.y * 1.80f}});
      else {
        m.cyl({0, 0, 0}, {0, h.y * 1.35f, 0}, h.x, h.x, 8, false);
        m.cyl({0, h.y * 1.35f, 0}, {0, h.y * 1.75f, 0}, h.x, h.x * .34f, 8, false);
      }
      if (art)
        label(h.x * .955f, h.y * .50f, h.y * 1.0f, 2.4f);
      else {
        m.st = S(pale, M_PLAIN, .5f);
        m.cyl({0, h.y * .45f, 0}, {0, h.y * 1.0f, 0}, h.x + .001f, h.x + .001f, R, false);
      }
      m.st = S(art && g.shop == SH_GROCER ? vec3{.12f, .35f, .62f} : pale, M_PLAIN, .5f);
      m.cyl({0, h.y * 1.77f, 0}, {0, h.y * 2.f, 0}, h.x * .40f, h.x * .39f, R, true);
      if (fine > 1)
        for (int i = 0; i < 18; i++) m.box({cosf(i * TAU / 18) * h.x * .40f, h.y * 1.88f, sinf(i * TAU / 18) * h.x * .40f}, {.0008f, h.y * .09f, .0008f}, 0);
      break;
    case GS_FRUIT:
      if (g.shop == SH_BAKER) {  // a ring with icing
        const int n = fine ? R : 12;
        const float a0 = h.x * .62f, b0 = h.x * .38f;
        for (int pass = 0; pass < (fine ? 2 : 1); pass++) {
          m.st = pass ? S(0xf0b8c4, M_PLAIN, .35f) : S(c, M_PLAIN, .8f);
          for (int i = 0; i < n; i++) {
            const float a = TAU * i / n, b = TAU * (i + 1) / n, w = pass ? b0 * .93f : b0, y = h.y + (pass ? b0 * .16f : 0);
            m.cyl({cosf(a) * a0, y, sinf(a) * a0}, {cosf(b) * a0, y, sinf(b) * a0}, w, w, fine > 1 ? 16 : fine ? 10 : 6, false);
          }
        }
        if (fine) {
          Rng r(good * 7 + var);
          static const unsigned bits[] = {0xf4f0e0, 0x4aa0d8, 0xf0c02a, 0x5ab04a};
          for (int i = 0; i < (fine > 1 ? 40 : 12); i++) {
            const float a = r.f() * TAU, q = r.r(-.7f, .7f), rr = a0 + q * b0, y = h.y + b0 * .16f + sqrtf(1 - q * q) * b0 * .94f;
            m.st = S(bits[i & 3], M_PLAIN, .5f);
            m.box({cosf(a) * rr, y, sinf(a) * rr}, {.0032f * k, .0010f * k, .0011f * k}, 0);
          }
        }
        break;
      }
      m.st = S(c, M_PLAIN, .32f);
      m.ball({0, h.y, 0}, h, R, Q);
      if (fine) {
        m.st = S(0x4a3420, M_PLAIN, .8f);
        m.cyl({0, h.y * 1.86f, 0}, {h.x * .12f, h.y * 2.3f, 0}, .0018f * k, .0014f * k, 6, true);
        m.st = S(0x4a7a2c, M_PLAIN, .6f);
        m.ball({h.x * .32f, h.y * 2.15f, h.z * .1f}, {h.x * .28f, h.y * .04f, h.z * .13f}, 10, 6);
      }
      break;
    case GS_LOAF:
      m.st = S(c, M_CLOTH, .9f);
      m.ball({0, h.y * .85f, 0}, h, fine ? R : 9, fine ? Q : 5);
      if (fine) {  // cuts in the crust
        m.st = S(vec3{.90f, .78f, .56f}, M_CLOTH, .95f);
        const int n = std::max(2, int(h.z / k / .035f));
        for (int i = 0; i < n; i++) {
          const float z = h.z * (-.62f + 1.24f * (i + .5f) / n), t = z / h.z, y = h.y * .85f + h.y * sqrtf(std::max(0.f, 1 - t * t)) * .985f;
          m.ball({0, y, z}, {h.x * .50f * sqrtf(1 - t * t), h.y * .05f, h.z * .055f}, fine > 1 ? 16 : 8, fine > 1 ? 8 : 5);
        }
      }
      break;
    case GS_FOLD: {
      m.st = S(c, M_CLOTH, .95f);
      if (!fine) {
        m.box({0, h.y, 0}, h, 4);
      } else {  // three layers with soft edges
        const int n = 3;
        for (int i = 0; i < n; i++) m.roundBox({-h.x * .02f * i, h.y * (2 * i + 1) / n, 0}, {h.x * (1 - .025f * i), h.y / n * .98f, h.z * (1 - .02f * i)}, h.y / n * .6f);
      }
      if (g.shop == SH_SPORT) {
        m.st = S(rgb(g.col[(var + 1) & 3]), M_CLOTH, .95f);
        m.box({0, h.y, 0}, {h.x + .001f, h.y + .001f, h.z * .33f}, 4);
        if (fine)  // the fringe
          for (int i = 0; i < 22; i++) m.st = S(i & 1 ? c : rgb(g.col[(var + 1) & 3]), M_CLOTH, .95f), m.cyl({h.x, h.y * .9f, h.z * (-.95f + i * .0905f)}, {h.x + .02f * k, h.y * .25f, h.z * (-.95f + i * .0905f)}, .0016f * k, .0012f * k, 5, false);
      } else if (fine && !strcmp(g.name, "T-shirt")) {  // the collar
        m.st = S(c * .75f, M_CLOTH, .95f);
        for (int i = 0; i < 12; i++) {
          const float a = PI * i / 12, b = PI * (i + 1) / 12, r = h.z * .34f;
          m.cyl({-h.x * .75f + sinf(a) * r * .6f, 2 * h.y + .001f, cosf(a) * r}, {-h.x * .75f + sinf(b) * r * .6f, 2 * h.y + .001f, cosf(b) * r}, .003f, .003f, 6, false);
        }
      } else if (fine && !strcmp(g.name, "Jeans")) {  // pocket with its stitching
        m.st = S(0xc89a4a, M_CLOTH, .9f);
        for (float e : {-1.f, 1.f}) m.box({h.x * .3f, 2 * h.y + .0006f, e * h.z * .28f}, {h.x * .34f, .0006f, .0012f}, 4);
        m.box({-h.x * .04f, 2 * h.y + .0006f, 0}, {.0012f, .0006f, h.z * .28f}, 4);
      }
      break;
    }
    case GS_HANG: {  // hangs from p.y + 2 h.y; flat across the rail
      m.st = S(c, M_CLOTH, .95f);
      const bool dress = h.y > .45f * k, coat = !strcmp(g.name, "Jacket");
      if (!fine) {
        m.box({0, h.y, 0}, {h.x * (dress ? .62f : .70f), h.y, h.z}, 0);
        m.box({0, 2 * h.y - .10f * k, 0}, {h.x, .10f * k, h.z * .8f}, 0);
        if (dress) m.box({0, h.y * .5f, 0}, {h.x, h.y * .5f, h.z * .9f}, 0);
      } else {  // cloth hanging in folds from the shoulders: a sheet in front and one behind
        const int nx = fine > 1 ? 26 : 12, ny = fine > 1 ? 16 : 7;
        auto wide = [&](float t) { return h.x * (dress ? lerp(1.f, .52f, smooth(0.f, .55f, t)) * (t > .75f ? lerp(1.f, 1.12f, (t - .75f) * 4) : 1.f) : .70f); };  // t: 0 the hem, 1 the shoulder
        auto at = [&](int i, int j, float side) {
          const float t = (float)j / ny, u = 2.f * i / nx - 1, fold = sinf(u * 9 + side * 1.3f + var) * (1 - t) * h.z * (dress ? .9f : .35f), drop = t > .93f ? .02f * k * u * u : 0;
          return vec3{u * wide(t), 2 * h.y * t - drop, side * h.z * (1 - .55f * u * u) + fold};
        };
        for (float side : {-1.f, 1.f})
          for (int j = 0; j < ny; j++)
            for (int i = 0; i < nx; i++) {
              if (side > 0)
                m.quad(at(i, j, side), at(i + 1, j, side), at(i + 1, j + 1, side), at(i, j + 1, side));
              else
                m.quad(at(i + 1, j, side), at(i, j, side), at(i, j + 1, side), at(i + 1, j + 1, side));
            }
        for (float e : {-1.f, 1.f}) {  // sleeves
          if (dress) continue;
          const vec3 a{e * h.x * .66f, 2 * h.y - .035f * k, 0}, b{e * h.x * .92f, 2 * h.y - .16f * k, 0}, d{e * h.x * .96f, h.y * (coat || !strcmp(g.name, "Shirt") ? .55f : 1.35f), 0};
          m.cyl(a, b, .055f * k, .048f * k, fine > 1 ? 18 : 9, false);
          m.ball(b, {.048f * k, .048f * k, .048f * k}, fine > 1 ? 16 : 8, fine > 1 ? 10 : 5);
          m.cyl(b, d, .048f * k, .036f * k, fine > 1 ? 18 : 9, true);
        }
        m.st = S(c * .72f, M_CLOTH, .95f);  // collar, and buttons or a zip
        for (int i = 0; i < 10; i++) {
          const float a = TAU * i / 10, b = TAU * (i + 1) / 10;
          m.cyl({cosf(a) * .065f * k, 2 * h.y - .006f, sinf(a) * h.z * .9f}, {cosf(b) * .065f * k, 2 * h.y - .006f, sinf(b) * h.z * .9f}, .008f * k, .008f * k, 6, false);
        }
        if (coat || !strcmp(g.name, "Shirt"))
          for (int i = 0; i < 7; i++) {
            m.st = coat ? S(0xb8bcc0, M_METAL, .3f, 0, .9f) : S(0xf2eee4, M_PLAIN, .4f);
            const float y = 2 * h.y * (.12f + .125f * i);
            for (float side : {-1.f, 1.f}) m.ball({0, y, side * (h.z + .004f)}, {.005f * k, .005f * k, .002f}, 8, 5);
          }
      }
      m.st = S(0x8d9296, M_METAL, .3f);
      m.box({0, 2 * h.y + .04f * k, 0}, {.004f * k, .05f * k, .004f * k}, 0);
      break;
    }
    case GS_PACK:  // the front pocket towards the customer
      m.st = S(c, M_CLOTH, .9f);
      m.roundBox({0, h.y, 0}, {h.x * .72f, h.y, h.z}, h.x * .5f);
      if (fine) m.ball({0, 2 * h.y - h.x * .35f, 0}, {h.x * .72f, h.x * .55f, h.z * .92f}, R, Q);
      m.st = S(c * .8f, M_CLOTH, .9f);
      m.roundBox({h.x * .72f, h.y * .62f, 0}, {h.x * .28f, h.y * .42f, h.z * .78f}, h.x * .2f);
      if (fine) {
        for (float e : {-1.f, 1.f}) {  // side pockets and shoulder straps
          m.roundBox({0, h.y * .5f, e * h.z * 1.02f}, {h.x * .45f, h.y * .3f, h.z * .10f}, h.z * .08f);
          for (int i = 0; i < 8; i++) {
            auto q = [&](int j) { const float t = j / 8.f; return vec3{-h.x * (.72f + .5f * sinf(PI * t)), h.y * (.25f + 1.55f * t), e * h.z * (.62f - .18f * t)}; };
            m.cyl(q(i), q(i + 1), .009f * k, .009f * k, 8, false);
          }
        }
      }
      m.st = S(0xd8d4c8, M_METAL, .4f);
      m.box({h.x * .74f, h.y * 1.32f, 0}, {.003f, .005f, h.z * .7f}, 0);
      if (fine) m.box({h.x * 1.01f, h.y * .95f, 0}, {.002f, .004f, h.z * .6f}, 0), m.ball({h.x * 1.02f, h.y * .93f, h.z * .55f}, {.004f, .010f, .004f}, 8, 6);
      m.st = S(c * .55f, M_CLOTH, .9f);
      if (fine)
        for (int i = 0; i < 8; i++) {
          const float a = PI * i / 8, b = PI * (i + 1) / 8;
          m.cyl({0, 2 * h.y + sinf(a) * .05f * k, cosf(a) * .035f * k}, {0, 2 * h.y + sinf(b) * .05f * k, cosf(b) * .035f * k}, .006f * k, .006f * k, 8, false);
        }
      else
        m.box({0, 2 * h.y + .025f, 0}, {.012f, .03f, .035f}, 0);
      break;
    case GS_SHOE: {
      const bool boot = !strcmp(g.name, "Winter boots"), smart = !strcmp(g.name, "Leather shoes"), open = !strcmp(g.name, "Sandals");
      m.st = S(c, smart ? M_PLAIN : M_CLOTH, smart ? .28f : .6f);
      if (!fine) {
        m.box({-h.x * .45f, h.y + .012f, 0}, {h.x * .5f, h.y, h.z * .9f}, 4);
        m.box({h.x * .40f, h.y * .55f + .012f, 0}, {h.x * .55f, h.y * .55f, h.z}, 4);
      } else if (open) {
        for (float x : {-.55f, .1f, .5f})
          for (int i = 0; i < 10; i++) {
            const float a = PI * i / 10, b = PI * (i + 1) / 10, y = h.y * (x < 0 ? 2.2f : 1.5f);
            m.cyl({h.x * x, .014f + sinf(a) * y, cosf(a) * h.z * .92f}, {h.x * x, .014f + sinf(b) * y, cosf(b) * h.z * .92f}, .0065f * k, .0065f * k, 8, false);
          }
      } else {  // the upper, lofted from heel to toe
        const int nx = fine > 1 ? 24 : 12, na = fine > 1 ? 18 : 10;
        const float top = boot ? 1.9f * h.y : 1.5f * h.y;
        auto at = [&](int i, int j) {
          const float t = (float)i / nx, a = PI * j / na, x = lerp(-h.x * .97f, h.x * .97f, t), tall = lerp(top, h.y * (boot ? .75f : .95f), smooth(.38f, .62f, t)) * (1 - .45f * smooth(.80f, 1.f, t)),
                      wide_ = h.z * (.72f + .28f * sinf(PI * clampf(t * 1.15f - .15f, 0, 1))) * sqrtf(std::max(.04f, 1 - powf(fabsf(2 * t - 1), 5)));
          return vec3{x, .012f + powf(sinf(a), .45f) * tall, cosf(a) * wide_ * (1 - .22f * sinf(a))};
        };
        for (int i = 0; i < nx; i++)
          for (int j = 0; j < na; j++) m.quad(at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j));
        if (!smart || fine > 1) {
          m.st = S(smart ? c * .6f : boot ? vec3{.75f, .55f, .3f} : vec3{.92f, .92f, .90f}, M_CLOTH, .9f);
          for (int i = 0; i < 5; i++) {
            const float x = h.x * (.02f + .085f * i), y = .014f + lerp(top, h.y * .95f, smooth(.38f, .62f, .5f + (.02f + .085f * i) * .5f));
            m.cyl({x, y, -h.z * .38f}, {x + .008f * k, y + .002f, h.z * .38f}, .0028f * k, .0028f * k, 6, true);
          }
        }
        m.st = S(0x1a1a1c, M_CLOTH, .95f);  // the opening
        m.ball({-h.x * .52f, .012f + top * .985f, 0}, {h.x * .34f, .006f, h.z * .52f}, fine > 1 ? 20 : 10, 6);
      }
      m.st = S(smart ? 0x1a1614u : boot ? 0x3a2a1cu : 0xe8e6e0u, M_RUBBER, .8f);
      if (fine) {  // the sole follows the shape of the foot
        const int nx = fine > 1 ? 28 : 14;
        const float y1 = smart ? .012f * k : .019f * k;
        auto half = [&](float t) { return h.z * 1.04f * (.70f + .30f * sinf(PI * clampf(t * 1.15f - .15f, 0, 1))) * sqrtf(std::max(.02f, 1 - powf(fabsf(2 * t - 1), 6))); };
        for (int i = 0; i < nx; i++) {
          const float a = (float)i / nx, b = (float)(i + 1) / nx, x0 = lerp(-h.x, h.x, a), x1 = lerp(-h.x, h.x, b), w0 = half(a), w1 = half(b);
          m.quad({x0, y1, -w0}, {x0, y1, w0}, {x1, y1, w1}, {x1, y1, -w1});
          m.quad({x0, 0, w0}, {x0, 0, -w0}, {x1, 0, -w1}, {x1, 0, w1});
          for (float e : {-1.f, 1.f}) m.quad({x0, 0, e * w0}, {x1, 0, e * w1}, {x1, y1, e * w1}, {x0, y1, e * w0});
        }
      } else
        m.box({0, .007f, 0}, {h.x, .007f, h.z * 1.04f}, 4);
      break;
    }
    case GS_BOOK: {
      if (!fine) {
        m.box({0, h.y, 0}, h, 4);
      } else {  // two boards, a rounded spine and the pages between them
        const float t = std::max(.0012f, h.z * .10f);
        for (float e : {-1.f, 1.f}) m.box({0, h.y, e * (h.z - t)}, {h.x, h.y, t}, 0);
        m.cyl({h.x * .98f, 0, 0}, {h.x * .98f, 2 * h.y, 0}, h.z, h.z, fine > 1 ? 20 : 10, true);
        m.st = S(0xece6d4, M_PLAIN, .9f);
        m.box({-h.x * .03f, h.y, 0}, {h.x * .95f, h.y * .97f, h.z - 2 * t}, 0);
        if (fine > 1)
          for (int i = 0; i < 9; i++) m.st = S(0xd8d0ba, M_PLAIN, .9f), m.box({-h.x * .985f, h.y, (h.z - 2 * t) * (-.8f + .2f * i)}, {.0004f, h.y * .965f, .0003f}, 0);
      }
      if (art) {
        print({h.x * .96f, 0, -h.z - .0005f}, {-h.x * 1.92f, 0, 0}, {0, 2 * h.y, 0});
      }
      m.st = S(pale, M_PLAIN, .5f);
      m.box({h.x + (fine ? h.z * .98f : .0006f), h.y * 1.4f, 0}, {.0006f, h.y * .16f, h.z * .55f}, 1);
      break;
    }
    case GS_PHONE:
      m.st = S(0xd9dadb, M_PLAIN, .4f);
      if (fine < 2) m.box({-.012f, .025f, 0}, {.02f, .025f, .02f}, 4);
      m.st = S(c, M_METAL, .3f);
      if (fine)
        m.roundBox({.010f, h.y + .02f, 0}, h, .006f * k);
      else
        m.box({.010f, h.y + .02f, 0}, h, 0);
      m.st = S(0x7fb6e0, M_GLOW, .4f, .35f);
      m.box({.010f + h.x + .0006f, h.y * 1.32f + .02f, 0}, {.0006f, h.y * .46f, h.z * .82f}, 1);
      if (fine) {  // keys, ear piece, lens
        m.st = S(vec3{.82f, .84f, .86f}, M_PLAIN, .4f);
        for (int i = 0; i < 4; i++)
          for (int j = 0; j < 3; j++) m.roundBox({.010f + h.x + .0008f, .02f + h.y * (.14f + .17f * i), h.z * (-.55f + .55f * j)}, {.0012f, h.y * .055f, h.z * .19f}, .0008f);
        m.st = S(0x101214, M_PLAIN, .3f);
        m.box({.010f + h.x + .0006f, h.y * 1.88f + .02f, 0}, {.0006f, .0012f, h.z * .3f}, 1);
        m.cyl({.010f - h.x - .0015f, h.y * 1.75f + .02f, h.z * .4f}, {.010f - h.x, h.y * 1.75f + .02f, h.z * .4f}, .005f * k, .005f * k, 16, true);
      }
      break;
    case GS_LAPTOP:
      m.st = S(c, M_METAL, .35f);
      if (fine) {
        m.roundBox({0, .009f, 0}, {h.x, .009f, h.z}, .005f);
        m.roundBox({-h.x - .005f, h.y, 0}, {.006f, h.y, h.z}, .005f);
        for (float e : {-1.f, 1.f}) m.cyl({-h.x - .002f, .018f, e * h.z * .7f - .015f}, {-h.x - .002f, .018f, e * h.z * .7f + .015f}, .006f, .006f, 14, true);
      } else {
        m.box({0, .009f, 0}, {h.x, .009f, h.z}, 4);
        m.box({-h.x - .005f, h.y, 0}, {.006f, h.y, h.z}, 0);
      }
      m.st = S(0x6fa4d8, M_GLOW, .4f, .40f);
      m.box({-h.x + .002f, h.y + .006f, 0}, {.0008f, h.y * .86f, h.z * .92f}, 1);
      m.st = S(0x1c1d20, M_PLAIN, .7f);
      if (fine) {
        for (int i = 0; i < 5; i++)
          for (int j = 0; j < 12; j++) m.box({-h.x * .62f + i * h.x * .20f, .0195f, h.z * (-.80f + .1455f * j)}, {h.x * .082f, .0015f, h.z * .060f}, 4);
        m.st = S(c * .8f, M_METAL, .4f);
        m.box({h.x * .62f, .0185f, 0}, {h.x * .24f, .0006f, h.z * .24f}, 4);
      } else
        m.box({-.02f, .0188f, 0}, {h.x * .5f, .001f, h.z * .86f}, 4);
      break;
    case GS_BALL: {
      if (g.shop != SH_SPORT) {  // a beach ball: six gores of two colours
        const int n = fine > 1 ? 7 : fine ? 4 : 2, q = fine > 1 ? 20 : fine ? 10 : 6;
        for (int s = 0; s < 6; s++) {
          m.st = S(s & 1 ? vec3{.94f, .94f, .92f} : c, M_PLAIN, .25f);
          for (int i = 0; i < n; i++)
            for (int j = 0; j < q; j++) {
              auto at = [&](int a, int b) {
                const float t = TAU * (s + (float)a / n) / 6, f = PI * b / q - PI / 2;
                return vec3{cosf(f) * cosf(t) * h.x, h.y + sinf(f) * h.y, cosf(f) * sinf(t) * h.z};
              };
              m.quad(at(i, j + 1), at(i + 1, j + 1), at(i + 1, j), at(i, j));
            }
        }
        break;
      }
      m.ball({0, h.y, 0}, h, fine ? R : 12, fine ? Q : 8);
      m.st = S(0x1d1f23, M_PLAIN, .5f);
      static const float G = 1.618034f;
      const vec3 ico[12] = {{0, 1, G}, {0, -1, G}, {0, 1, -G}, {0, -1, -G}, {1, G, 0}, {-1, G, 0}, {1, -G, 0}, {-1, -G, 0}, {G, 0, 1}, {-G, 0, 1}, {G, 0, -1}, {-G, 0, -1}};
      for (auto &v : ico) {  // twelve black pentagons, and the seams that join them
        const vec3 d = norm(v), o{0, h.y, 0};
        vec3 u = norm(cross(d, fabsf(d.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0}));
        const vec3 w0 = cross(d, u);
        for (auto &z : ico)
          if (dot(norm(z), d) > .4f && dot(norm(z), d) < .5f) {  // point a corner towards a neighbour
            u = norm(norm(z) - d * dot(norm(z), d));
            break;
          }
        const vec3 w = cross(d, u);
        (void)w0;
        const int cut = fine > 1 ? 4 : fine ? 2 : 1;
        for (int i = 0; i < 5; i++) {
          auto on = [&](float a, float r) { return o + norm(d + (u * cosf(a) + w * sinf(a)) * r) * (h.x * 1.003f); };
          const float a = TAU * i / 5, b = TAU * (i + 1) / 5;
          for (int q = 0; q < cut; q++)  // it follows the curve of the ball, from the middle outwards
            for (int s = 0; s < cut; s++) {
              auto mid = [&](float t, float f) {
                const vec3 e = lerp(u * cosf(a) + w * sinf(a), u * cosf(b) + w * sinf(b), t);
                return o + norm(d + e * (.36f * f)) * (h.x * (cut > 1 ? 1.004f : 1.03f));
              };
              m.quad(mid((float)q / cut, (float)s / cut), mid((float)(q + 1) / cut, (float)s / cut), mid((float)(q + 1) / cut, (float)(s + 1) / cut), mid((float)q / cut, (float)(s + 1) / cut));
            }
          if (fine) {
            const vec3 s0 = on(a, .36f), s1 = on(a, .74f);
            m.cyl(s0, s1, .0012f * k, .0012f * k, 5, false);
          }
        }
      }
      break;
    }
    case GS_BEAR: {
      m.st = S(c, M_CLOTH, .98f);
      const float r = h.x;
      const int a = fine ? R : 9, b = fine ? Q : 6, a1 = fine > 1 ? 22 : fine ? 12 : 6, b1 = fine > 1 ? 14 : fine ? 8 : 4;
      m.ball({0, r * .85f, 0}, {r * .72f, r * .85f, r * .78f}, a, b);
      m.ball({r * .08f, r * 2.05f, 0}, {r * .60f, r * .56f, r * .62f}, a, b);
      for (float z : {-1.f, 1.f}) {
        m.ball({0, r * 2.55f, z * r * .46f}, {r * .16f, r * .22f, r * .22f}, a1, b1);
        m.ball({r * .62f, r * .24f, z * r * .48f}, {r * .42f, r * .24f, r * .24f}, a1, b1);
        m.ball({r * .25f, r * 1.15f, z * r * .80f}, {r * .34f, r * .24f, r * .22f}, a1, b1);
      }
      if (fine) {  // muzzle, belly, soles and the insides of the ears
        m.st = S(lerp(c, vec3{.95f, .88f, .76f}, .6f), M_CLOTH, .98f);
        m.ball({r * .56f, r * 1.92f, 0}, {r * .24f, r * .20f, r * .26f}, a1, b1);
        m.ball({r * .30f, r * .85f, 0}, {r * .46f, r * .60f, r * .52f}, a1, b1);
        for (float z : {-1.f, 1.f}) {
          m.ball({r * 1.00f, r * .25f, z * r * .48f}, {r * .06f, r * .16f, r * .16f}, a1, b1);
          m.ball({r * .10f, r * 2.55f, z * r * .46f}, {r * .10f, r * .14f, r * .14f}, a1, b1);
        }
        m.st = S(0xb02a2a, M_CLOTH, .7f);  // a bow
        for (float z : {-1.f, 1.f}) m.ball({r * .55f, r * 1.52f, z * r * .20f}, {r * .08f, r * .13f, r * .18f}, a1, b1);
        m.ball({r * .60f, r * 1.52f, 0}, {r * .07f, r * .07f, r * .07f}, a1, b1);
      }
      m.st = S(0x1a1513, M_PLAIN, .2f);
      m.ball({r * (fine ? .80f : .68f), r * 2.02f, 0}, {r * .06f, r * .07f, r * .10f}, fine ? 12 : 5, fine ? 8 : 4);
      for (float z : {-1.f, 1.f}) m.ball({r * .60f, r * 2.24f, z * r * .24f}, {r * .06f, r * .07f, r * .07f}, fine ? 12 : 5, fine ? 8 : 4);
      break;
    }
    case GS_FLOWER: {
      const bool rose = !strcmp(g.name, "Roses"), sun = !strcmp(g.name, "Sunflowers");
      for (int i = 0; i < 6; i++) {
        const float a = i * TAU / 6 + var, r = h.x * (i ? .85f : 0);
        m.st = S(0x4a7a34, M_PLAIN, .8f);
        const vec3 t{cosf(a) * r, h.y * (1.7f + .25f * ((i * 3 + var) % 3)), sinf(a) * r};
        m.cyl({t.x * .25f, 0, t.z * .25f}, t, .004f * k, .003f * k, fine ? 8 : 3, false);
        if (!fine) {
          m.st = S(c, M_CLOTH, .8f);
          m.ball(t, {.030f * k, .026f * k, .030f * k}, 6, 4);
          continue;
        }
        for (int l = 0; l < 2; l++) {  // leaves
          const vec3 q = lerp(vec3{t.x * .25f, 0, t.z * .25f}, t, .45f + .22f * l);
          const float b = a + l * 2.4f;
          m.ball(q + vec3{cosf(b) * .022f, .012f, sinf(b) * .022f} * k, {.022f * k, .004f * k, .010f * k}, 10, 6);
        }
        const float s = .030f * k;
        if (sun) {
          m.st = S(c, M_CLOTH, .8f);
          for (int j = 0; j < 14; j++) {
            const float b = TAU * j / 14;
            m.ball(t + vec3{cosf(b) * s * 1.05f, .004f * k, sinf(b) * s * 1.05f}, {s * .42f, s * .10f, s * .42f}, 8, 5);
          }
          m.st = S(0x4a2f1a, M_CLOTH, .95f);
          m.ball(t + vec3{0, .004f * k, 0}, {s * .75f, s * .28f, s * .75f}, fine > 1 ? 20 : 12, 8);
        } else {
          for (int ring = 0; ring < 3; ring++) {  // petals, closing towards the middle
            m.st = S(c * (1 - .12f * ring), M_CLOTH, .75f);
            const int n = rose ? 5 : 3;
            for (int j = 0; j < n; j++) {
              const float b = TAU * (j + ring * .5f) / n, q = s * (rose ? .62f - .2f * ring : .42f - .1f * ring);
              m.ball(t + vec3{cosf(b) * q, s * (.10f * ring), sinf(b) * q}, {s * (rose ? .42f : .40f), s * (rose ? .55f : .85f), s * (rose ? .42f : .40f)}, fine > 1 ? 12 : 8, fine > 1 ? 8 : 5);
            }
          }
        }
      }
      if (fine) {  // the paper round the stems
        m.st = S(0xe8dcc4, M_PLAIN, .9f);
        m.cyl({0, h.y * .12f, 0}, {0, h.y * 1.15f, 0}, h.x * .30f, h.x * .80f, R, false);
      }
      break;
    }
    case GS_CAP:
      m.st = S(c, M_CLOTH, .95f);
      m.ball({-h.x * .15f, h.y * .5f, 0}, {h.x * .82f, h.y * 1.3f, h.z}, fine ? R : 9, fine ? Q : 5);
      if (fine) {
        const int n = 14;
        for (int i = 0; i < n; i++) {  // the peak, curved down at its sides
          auto q = [&](int j, float o) { const float z = -.85f + 1.7f * j / n; return vec3{h.x * (.30f + o * (.85f - .45f * z * z)), h.y * (.52f - .35f * z * z * o) - .004f * o, h.z * z}; };
          m.quad(q(i, 0), q(i + 1, 0), q(i + 1, 1), q(i, 1));
          m.quad(q(i, 1), q(i + 1, 1), q(i + 1, 0), q(i, 0));
        }
        m.st = S(c * .7f, M_CLOTH, .95f);
        m.ball({-h.x * .15f, h.y * 1.82f, 0}, {.006f, .004f, .006f}, 12, 8);
      } else
        m.box({h.x * .75f, h.y * .5f, 0}, {h.x * .42f, .006f, h.z * .8f}, 0);
      break;
    case GS_HEADSET: {  // stands on its cups
      const float y0 = h.y * .62f, r = h.z * .92f;
      const int n = fine ? 28 : 10;
      auto arc = [&](float t, float q) { const float a = PI * t; return vec3{0, y0 + sinf(a) * (2 * h.y - y0 - .006f * k) * q, cosf(a) * r * q}; };
      for (int i = 0; i < n; i++) {
        m.st = S(c, M_PLAIN, .35f);
        m.cyl(arc((float)i / n, 1), arc((float)(i + 1) / n, 1), .0055f * k, .0055f * k, fine ? 12 : 6, false);
        const float t = (i + .5f) / n;
        if (t > .2f && t < .8f) {
          m.st = S(0x2a2a2e, M_CLOTH, .9f);
          m.cyl(arc((float)i / n, .93f), arc((float)(i + 1) / n, .93f), .0095f * k, .0095f * k, fine ? 12 : 6, false);
        }
      }
      for (float e : {-1.f, 1.f}) {
        const vec3 q{0, y0 * .92f, e * r};
        m.st = S(0xb8bcc0, M_METAL, .25f, 0, .9f);
        m.cyl(q + vec3{0, .02f * k, 0}, q + vec3{0, .05f * k, 0}, .0035f * k, .0035f * k, 10, true);
        m.st = S(c, M_PLAIN, .30f);
        m.cyl(q + vec3{0, 0, -e * .004f * k}, q + vec3{0, 0, e * .016f * k}, .036f * k, .030f * k, R, true);
        m.st = S(0xb8bcc0, M_METAL, .25f, 0, .9f);
        m.cyl(q + vec3{0, 0, e * .016f * k}, q + vec3{0, 0, e * .0175f * k}, .022f * k, .021f * k, R, true);
        m.st = S(0x1c1c20, M_CLOTH, .95f);  // the cushion
        const int nn = fine ? 24 : 10;
        for (int i = 0; i < nn; i++) {
          const float a = TAU * i / nn, b = TAU * (i + 1) / nn, s = .028f * k;
          m.cyl(q + vec3{cosf(a) * s, sinf(a) * s, -e * .011f * k}, q + vec3{cosf(b) * s, sinf(b) * s, -e * .011f * k}, .009f * k, .009f * k, fine ? 12 : 6, false);
        }
      }
      break;
    }
    case GS_CAMERA: {
      m.st = S(0x1c1d20, M_CLOTH, .8f);
      m.roundBox({-h.x * .35f, h.y, 0}, {h.x * .45f, h.y * .82f, h.z}, .008f * k);
      m.st = S(c, M_METAL, .3f, 0, .5f);
      m.roundBox({-h.x * .35f, h.y * 1.86f, 0}, {h.x * .44f, h.y * .16f, h.z * .98f}, .004f * k);
      m.roundBox({-h.x * .3f, h.y * 2.1f, 0}, {h.x * .32f, h.y * .2f, h.z * .26f}, .004f * k);
      m.st = S(0xb8bcc0, M_METAL, .25f, 0, .9f);
      for (float z : {-.62f, .62f, .84f}) m.cyl({-h.x * .35f, h.y * 1.98f, h.z * z}, {-h.x * .35f, h.y * 2.14f, h.z * z}, .008f * k, .0075f * k, R, true);
      m.st = S(0x141518, M_PLAIN, .3f);
      m.cyl({h.x * .08f, h.y * .95f, 0}, {h.x * .60f, h.y * .95f, 0}, h.y * .72f, h.y * .68f, R, true);
      m.st = S(0x8a8e94, M_METAL, .3f, 0, .9f);
      m.cyl({h.x * .60f, h.y * .95f, 0}, {h.x * .92f, h.y * .95f, 0}, h.y * .60f, h.y * .56f, R, false);
      m.st = S(0x2a3a78, M_PLAIN, .04f);
      m.ball({h.x * .80f, h.y * .95f, 0}, {h.x * .10f, h.y * .52f, h.y * .52f}, R, Q);
      if (fine)
        for (int i = 0; i < 28; i++) {  // the ribs of the focusing ring
          const float a = TAU * i / 28;
          m.st = S(0x0c0d10, M_RUBBER, .8f);
          m.box({h.x * .34f, h.y * (.95f + .72f * cosf(a)), h.y * .72f * sinf(a)}, {h.x * .14f, .0012f * k, .0012f * k}, 0);
        }
      break;
    }
    case GS_GAME:
      m.st = S(0x8a8c92, M_PLAIN, .5f);
      m.roundBox({0, h.y, 0}, h, .003f * k);
      m.st = S(c, M_PLAIN, .4f);
      m.box({h.x + .0005f, h.y * 1.15f, 0}, {.0005f, h.y * .62f, h.z * .80f}, 1);
      m.st = S(0xf0c02a, M_PLAIN, .5f);
      for (int i = 0; i < 4; i++) m.box({h.x + .0011f, h.y * (.75f + .2f * i), h.z * (-.45f + .22f * i)}, {.0004f, h.y * .08f, h.z * .14f}, 1);
      m.st = S(0xc8a03a, M_METAL, .3f, 0, .9f);
      for (int i = 0; i < 9; i++) m.box({0, .002f, h.z * (-.7f + .175f * i)}, {h.x * .4f, .004f, h.z * .05f}, 0);
      break;
    case GS_TOWER: {  // the same bricks, put together differently every time
      static const unsigned col[] = {0xd8302c, 0x2a62b8, 0xf0b81e, 0x3a9a4a, 0xf2f0ea};
      Rng r(var * 31 + 5);
      const float u = h.x / 2, v = h.y / 4.5f;
      for (int y = 0; y < 8; y++) {
        const int n = var == 1 ? 4 : var == 2 ? (y < 5 ? 3 : 1) : var == 3 ? (y & 1 ? 2 : 4) : std::max(1, 4 - y / 2);
        for (int x = 0; x < n; x++)
          for (int z = 0; z < n; z++) {
            if (var == 1 && y > 0 && y < 7 && x > 0 && x < 3 && z > 0 && z < 3) continue;
            if (var == 1 && y == 7 && ((x + z) & 1)) continue;
            const vec3 q{(x - (n - 1) * .5f) * u, v * (y + .5f), (z - (n - 1) * .5f) * u};
            m.st = S(col[r.i(5)], M_PLAIN, .22f);
            m.roundBox(q, {u * .49f, v * .49f, u * .49f}, .0012f * k);
            m.cyl(q + vec3{0, v * .49f, 0}, q + vec3{0, v * .68f, 0}, u * .29f, u * .29f, fine ? 14 : 6, true);
          }
      }
      break;
    }
    case GS_HOOK: {  // a coil of line with the hook on top
      m.st = S(c, M_CLOTH, .9f);
      for (int i = 0; i < 4; i++) {
        const float rr = h.x * (.92f - .05f * (i & 1)), y = h.y * (.22f + .30f * i);
        const int n = fine ? 22 : 10;
        for (int j = 0; j < n; j++) {
          const float a = TAU * j / n, b = TAU * (j + 1) / n;
          m.cyl({cosf(a) * rr, y, sinf(a) * rr}, {cosf(b) * rr, y, sinf(b) * rr}, h.y * .16f, h.y * .16f, 6, false);
        }
      }
      m.st = S(0x7d8388, M_METAL, .3f, 0, .85f);
      const float t = h.y * 1.35f;
      m.cyl({-h.x * .75f, t, 0}, {h.x * .55f, t, 0}, h.y * .10f, h.y * .10f, 8, true);
      for (int i = 0; i < 3; i++) {
        const float a = TAU * i / 3 + .5f, s = h.x * .42f;
        const vec3 p{h.x * .55f, t, 0}, q = p + vec3{h.x * .12f, sinf(a) * s, cosf(a) * s}, e = q + vec3{-h.x * .34f, sinf(a) * s * .35f, cosf(a) * s * .35f};
        m.cyl(p, q, h.y * .09f, h.y * .08f, 6, true);
        m.cyl(q, e, h.y * .08f, h.y * .02f, 6, true);
      }
      break;
    }
    case GS_BOARD: {
      m.st = S(0x3a2a1c, M_PLAIN, .6f);
      m.roundBox({0, .004f * k, 0}, {h.x, .004f * k, h.z}, .002f * k);
      for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++) {
          const bool river = i == 3 || i == 4;
          m.st = S(river ? ((i + j) & 1 ? vec3{.35f, .62f, .80f} : vec3{.28f, .52f, .72f}) : (i + j) & 1 ? vec3{.93f, .88f, .76f} : c, M_PLAIN, .5f);
          m.box({h.x * (-.82f + .234f * i), .0084f * k, h.z * (-.82f + .234f * j)}, {h.x * .112f, .0006f * k, h.z * .112f}, 4);
        }
      static const unsigned pawn[] = {0xe23a30, 0xf0c02a, 0x2a62b8, 0x3a9a4a};
      for (int i = 0; i < 8; i++) {
        const vec3 q{h.x * (-.82f + .234f * ((i * 3 + var) % 8)), .009f * k, h.z * (-.82f + .234f * ((i * 5 + 2) % 8))};
        m.st = S(pawn[i & 3], M_PLAIN, .3f);
        m.cyl(q, q + vec3{0, .018f, 0} * k, .0075f * k, .003f * k, fine ? 18 : 6, true);
        m.ball(q + vec3{0, .021f, 0} * k, vec3{.0055f, .0055f, .0055f} * k, fine ? 16 : 6, fine ? 10 : 4);
      }
      m.st = S(0xf6f4ee, M_PLAIN, .4f);
      m.roundBox({h.x * .7f, .017f * k, h.z * .75f}, vec3{.008f, .008f, .008f} * k, .0018f * k);
      break;
    }
  }
}
