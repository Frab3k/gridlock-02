// ============================================================================
//  FILMS
//     What the video camera or the telephone sees, 1280 x 720 at 30 pictures a
//     second, as an AVI file of JPEG pictures in the folder Videos/Urban
//     Explorer. Read back a little later than drawn and packed on a thread of
//     its own, so that the game does not wait. There is no sound on it.
// ============================================================================
struct Jpeg {  // baseline, colour at half the resolution
  std::vector<unsigned char> o;
  uint32_t acc = 0;
  int fill = 0;
  struct Code {
    uint16_t c = 0, n = 0;
  };
  Code dc[2][12], ac[2][256];
  unsigned char q[2][64];
  float fq[2][64];
  static const unsigned char *zig() {
    static const unsigned char z[64] = {0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
                                        35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
    return z;
  }
  static const std::vector<unsigned char> &table(int k) {  // counts of each length, then the values: dc 0 and 1, ac 0 and 1
    static const std::vector<unsigned char> t[4] = {
        {0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
        {0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
        {0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d, 0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08,
         0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
         0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79,
         0x7a, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6,
         0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea,
         0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa},
        {0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77, 0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91,
         0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15, 0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x35, 0x36, 0x37, 0x38,
         0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78,
         0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4,
         0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9,
         0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa}};
    return t[k];
  }
  Jpeg() {
    static const unsigned char L[64] = {16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
                                        18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};
    static const unsigned char C4[16] = {17, 18, 24, 47, 18, 21, 26, 66, 24, 26, 56, 99, 47, 66, 99, 99};
    static const float A[8] = {1, 1.387039845f, 1.306562965f, 1.175875602f, 1, .785694958f, .541196100f, .275899379f};
    for (int i = 0; i < 64; i++) {
      const int x = i & 7, y = i >> 3, c = x < 4 && y < 4 ? C4[y * 4 + x] : 99;
      q[0][i] = (unsigned char)std::max(1, (L[i] * 36 + 50) / 100);
      q[1][i] = (unsigned char)std::max(1, (c * 36 + 50) / 100);
      for (int k = 0; k < 2; k++) fq[k][i] = 1 / (q[k][i] * A[x] * A[y] * 8);
    }
    for (int k = 0; k < 4; k++) {
      const auto &t = table(k);
      int code = 0, at = 16;
      for (int n = 1; n <= 16; n++, code <<= 1)
        for (int i = 0; i < t[n - 1]; i++) {
          Code &c = k < 2 ? dc[k][t[at]] : ac[k - 2][t[at]];
          c.c = (uint16_t)code++, c.n = (uint16_t)n;
          at++;
        }
    }
  }
  void bits(uint32_t v, int n) {
    acc = acc << n | (v & ((1u << n) - 1));
    fill += n;
    while (fill >= 8) {
      const unsigned char b = (unsigned char)(acc >> (fill - 8));
      o.push_back(b);
      if (b == 255) o.push_back(0);
      fill -= 8;
    }
  }
  static void turn(float *d, int s) {  // eight values, after Arai, Agui and Nakajima
    float a0 = d[0] + d[7 * s], a7 = d[0] - d[7 * s], a1 = d[s] + d[6 * s], a6 = d[s] - d[6 * s], a2 = d[2 * s] + d[5 * s], a5 = d[2 * s] - d[5 * s], a3 = d[3 * s] + d[4 * s], a4 = d[3 * s] - d[4 * s];
    float b0 = a0 + a3, b3 = a0 - a3, b1 = a1 + a2, b2 = a1 - a2;
    d[0] = b0 + b1, d[4 * s] = b0 - b1;
    float z1 = (b2 + b3) * .707106781f;
    d[2 * s] = b3 + z1, d[6 * s] = b3 - z1;
    b0 = a4 + a5, b1 = a5 + a6, b2 = a6 + a7;
    const float z5 = (b0 - b2) * .382683433f, z2 = .541196100f * b0 + z5, z4 = 1.306562965f * b2 + z5, z3 = b1 * .707106781f, p = a7 + z3, m = a7 - z3;
    d[5 * s] = m + z2, d[3 * s] = m - z2, d[s] = p + z4, d[7 * s] = p - z4;
  }
  static int size(int v) {
    int n = 0;
    for (v = abs(v); v; v >>= 1) n++;
    return n;
  }
  void block(float *d, int k, int &last) {
    for (int i = 0; i < 8; i++) turn(d + i * 8, 1);
    for (int i = 0; i < 8; i++) turn(d + i, 8);
    int v[64], end = 0;
    for (int i = 0; i < 64; i++) {
      const int z = zig()[i];
      v[i] = (int)lrintf(d[z] * fq[k][z]);
      if (v[i]) end = i;
    }
    const int df = v[0] - last, n = size(df);
    last = v[0];
    bits(dc[k][n].c, dc[k][n].n);
    if (n) bits((uint32_t)(df < 0 ? df - 1 : df), n);
    for (int i = 1, run = 0; i <= end; i++) {
      if (!v[i]) {
        run++;
        continue;
      }
      for (; run > 15; run -= 16) bits(ac[k][0xf0].c, ac[k][0xf0].n);
      const int s = size(v[i]);
      bits(ac[k][run << 4 | s].c, ac[k][run << 4 | s].n);
      bits((uint32_t)(v[i] < 0 ? v[i] - 1 : v[i]), s);
      run = 0;
    }
    if (end < 63) bits(ac[k][0].c, ac[k][0].n);
  }
  void head(int w, int h) {
    auto b = [&](std::initializer_list<int> l) {
      for (int v : l) o.push_back((unsigned char)v);
    };
    b({0xff, 0xd8, 0xff, 0xe0, 0, 16, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0});
    for (int k = 0; k < 2; k++) {
      b({0xff, 0xdb, 0, 67, k});
      for (int i = 0; i < 64; i++) o.push_back(q[k][zig()[i]]);
    }
    b({0xff, 0xc0, 0, 17, 8, h >> 8, h & 255, w >> 8, w & 255, 3, 1, 0x22, 0, 2, 0x11, 1, 3, 0x11, 1});
    for (int k = 0; k < 4; k++) {
      const auto &t = table(k);
      b({0xff, 0xc4, 0, 0, (k & 2) << 3 | (k & 1)});
      const int n = (int)t.size() + 3;
      o[o.size() - 3] = (unsigned char)(n >> 8), o[o.size() - 2] = (unsigned char)n;
      o.insert(o.end(), t.begin(), t.end());
    }
    b({0xff, 0xda, 0, 12, 3, 1, 0, 2, 0x11, 3, 0x11, 0, 63, 0});
  }
  // rgba, the lowest row first, as the graphics card gives it. Width and height are multiples of 16.
  void pack(const unsigned char *p, int w, int h) {
    o.clear();
    acc = 0, fill = 0;
    head(w, h);
    int last[3] = {};
    float Y[4][64], B[64], R[64];
    for (int my = 0; my < h; my += 16)
      for (int mx = 0; mx < w; mx += 16) {
        memset(B, 0, sizeof B), memset(R, 0, sizeof R);
        for (int y = 0; y < 16; y++) {
          const unsigned char *s = p + ((size_t)(h - 1 - my - y) * w + mx) * 4;
          for (int x = 0; x < 16; x++, s += 4) {
            const float r = s[0], g = s[1], b = s[2];
            Y[(y >> 3) * 2 + (x >> 3)][(y & 7) * 8 + (x & 7)] = .299f * r + .587f * g + .114f * b - 128;
            const int c = (y >> 1) * 8 + (x >> 1);
            B[c] += (-.168736f * r - .331264f * g + .5f * b) * .25f;
            R[c] += (.5f * r - .418688f * g - .081312f * b) * .25f;
          }
        }
        for (auto &q4 : Y) block(q4, 0, last[0]);
        block(B, 1, last[1]);
        block(R, 1, last[2]);
      }
    if (fill) bits(127, 8 - fill);
    o.push_back(0xff), o.push_back(0xd9);
  }
};
struct Avi {
  FILE *f = nullptr;
  std::vector<std::pair<uint32_t, uint32_t>> at;  // of every picture: place and length
  uint32_t end = 0, big = 0;
  int w = 0, h = 0;
  static void u(std::string &s, uint32_t v, int n = 4) {
    for (int i = 0; i < n; i++) s += (char)(v >> 8 * i & 255);
  }
  std::string head() const {
    const uint32_t n = (uint32_t)at.size();
    std::string s = "RIFF";
    u(s, end + 8 + n * 16 + 0 - 8), s += "AVI LIST", u(s, 192), s += "hdrlavih", u(s, 56);
    for (uint32_t v : {33333u, big * 30, 0u, 0x10u, n, 0u, 1u, big, (uint32_t)w, (uint32_t)h, 0u, 0u, 0u, 0u}) u(s, v);
    s += "LIST", u(s, 116), s += "strlstrh", u(s, 56), s += "vidsMJPG";
    for (uint32_t v : {0u, 0u, 0u, 1u, 30u, 0u, n, big, 0xffffffffu, 0u, 0u}) u(s, v);
    u(s, (uint32_t)w << 0 | (uint32_t)h << 16);
    s += "strf", u(s, 40), u(s, 40), u(s, w), u(s, h), u(s, 1, 2), u(s, 24, 2), s += "MJPG", u(s, w * h * 3);
    for (int i = 0; i < 4; i++) u(s, 0);
    s += "LIST", u(s, end - 220 + 4 - 4), s += "movi";
    return s;
  }
  bool open(const std::string &path, int W_, int H_) {
    w = W_, h = H_, big = 0;
    at.clear();
#ifdef _WIN32
    f = _wfopen(std::filesystem::u8path(path).c_str(), L"wb");
#else
    f = fopen(path.c_str(), "wb");
#endif
    if (!f) return false;
    end = (uint32_t)head().size();
    const std::string s = head();
    return fwrite(s.data(), 1, s.size(), f) == s.size();
  }
  bool add(const std::vector<unsigned char> &j) {
    std::string s = "00dc";
    u(s, (uint32_t)j.size());
    if (fwrite(s.data(), 1, 8, f) != 8 || fwrite(j.data(), 1, j.size(), f) != j.size()) return false;
    if (j.size() & 1) fputc(0, f);
    at.push_back({end, (uint32_t)j.size()});
    end += 8 + (uint32_t)j.size() + (j.size() & 1);
    big = std::max(big, (uint32_t)j.size());
    return true;
  }
  bool close() {
    std::string s = "idx1";
    u(s, (uint32_t)at.size() * 16);
    for (auto &q : at) s += "00dc", u(s, 16), u(s, q.first - movi()), u(s, q.second);
    bool ok = fwrite(s.data(), 1, s.size(), f) == s.size() && !fseek(f, 0, SEEK_SET);
    s = head();
    ok = ok && fwrite(s.data(), 1, s.size(), f) == s.size();
    ok = !fclose(f) && ok;
    f = nullptr;
    return ok;
  }
  uint32_t movi() const { return (uint32_t)head().size() - 4; }
};
struct Film {
  static constexpr int WI = 1280, HI = 720;
  bool on = false, ok = true;
  float secs = 0, due = 0, part = 1;
  GLuint tex = 0, fbo = 0, pbo[3] = {};
  int turn = 0, wait[3] = {};  // wait: how many pictures long the one in this buffer is to be shown; 0 empty
  struct Shot {
    std::vector<unsigned char> px;
    int times;
  };
  std::deque<Shot> line;
  std::mutex mu;
  std::condition_variable cv;
  std::thread pen;
  bool done = false;
  std::atomic<bool> bad{false}, full{false};
  Avi avi;
  ~Film() { finish(); }
  void toggle(float p) {
    if (on) return stop();
    part = p;
    std::string dir;
#ifdef _WIN32
    if (const char *v = SDL_GetUserFolder(SDL_FOLDER_VIDEOS)) dir = std::string(v) + "Urban Explorer";
    std::error_code ec;
    if (!dir.empty()) std::filesystem::create_directories(std::filesystem::u8path(dir), ec);
#endif
    const auto stamp = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if (dir.empty() || !avi.open(dir + "/film-" + std::to_string(stamp) + ".avi", WI, HI)) {
      if (avi.f) fclose(avi.f), avi.f = nullptr;
      gDash.hint("The film could not be started: no folder for it", 4);
      return;
    }
    secs = due = 0;
    done = false;
    bad = full = false;
    memset(wait, 0, sizeof wait);
    on = true;
    pen = std::thread([this] { work(); });
    snd.play(SX_CLICK, .5f, 0, 1.5f);
  }
  void work() {
    Jpeg j;
    for (;;) {
      Shot s;
      {
        std::unique_lock<std::mutex> l(mu);
        cv.wait(l, [&] { return done || !line.empty(); });
        if (line.empty()) return;
        s = std::move(line.front());
        line.pop_front();
      }
      if (bad || full) continue;
      j.pack(s.px.data(), WI, HI);
      for (int i = 0; i < s.times && !bad; i++)
        if (!avi.add(j.o)) bad = true;
      if (avi.end > 1700000000u) full = true;
    }
  }
  void finish() {
    if (!pen.joinable()) return;
    {
      std::lock_guard<std::mutex> l(mu);
      done = true;
    }
    cv.notify_all();
    pen.join();
    ok = avi.f && avi.close() && !bad;
    on = false;
  }
  void stop() {
    if (!on) return;
    const float t = secs;
    finish();
    snd.play(SX_CLICK, .5f, 0, .9f);
    gDash.hint(ok ? fmt("Film saved, %d s.  Folder: Videos / Urban Explorer", (int)t) : std::string("The film could not be saved"), 5);
  }
  // After a picture has been drawn, before the letters go on top.
  void frame(GLuint fb, int w, int h, float dt) {
    if (!on) return;
    if (bad || full) return stop();
    secs += dt;
    due += dt * 30;
    const int n = std::min(15, (int)due);
    if (n < 1) return;
    due -= n;
    if (!tex) {
      glGenTextures(1, &tex);
      Renderer::tex(TU_D, GL_TEXTURE_2D, tex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, WI, HI, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glGenFramebuffers(1, &fbo);
      glBindFramebuffer(GL_FRAMEBUFFER, fbo);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
      glGenBuffers(3, pbo);
      for (GLuint b : pbo) {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, b);
        glBufferData(GL_PIXEL_PACK_BUFFER, WI * HI * 4, nullptr, GL_STREAM_READ);
      }
    }
    glDisable(GL_SCISSOR_TEST);
    const int cw = (int)(std::min(w, h * 16 / 9) * part), ch = (int)(std::min(h, w * 9 / 16) * part), x = (w - cw) / 2, y = (h - ch) / 2;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
    glBlitFramebuffer(x, y, x + cw, y + ch, 0, 0, WI, HI, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo[turn]);
    if (wait[turn]) {  // three pictures old by now: it is ready
      if (void *p = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, WI * HI * 4, GL_MAP_READ_BIT)) {
        std::unique_lock<std::mutex> l(mu);
        if (line.size() < 8)
          line.push_back({std::vector<unsigned char>((unsigned char *)p, (unsigned char *)p + WI * HI * 4), wait[turn]});
        else
          line.back().times += wait[turn];  // too much at once: the last one stays a little longer
        l.unlock();
        cv.notify_one();
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
      }
    }
    glReadPixels(0, 0, WI, HI, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    wait[turn] = n;
    turn = (turn + 1) % 3;
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(0, 0, w, h);
  }
};
static Film film;
