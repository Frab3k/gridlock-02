// ============================================================================
//  PICTURES OF THE GOODS
//     What lies in the pockets, the backpack and the shop on the screen is
//     shown as it is: the model of each thing, lit from the upper left and
//     drawn once on the processor into a sheet of small pictures.
// ============================================================================
struct GoodPics {
  static constexpr int N = 128, COLS = 16, SS = 2;
  GLuint tex = 0;
  bool have[COLS * COLS] = {};
  bool used = false;
  std::vector<std::pair<int, std::vector<unsigned char>>> fresh;
  std::vector<unsigned char> print;  // the printed labels, read back from the graphics card
  int pw = 0, ph = 0, layers = 0;
  vec3 ink_(vec2 uv, float &a) const {
    const int L = (int)floorf(uv.x), x = std::min(pw - 1, (int)((uv.x - floorf(uv.x)) * pw)), y = std::min(ph - 1, (int)(sat(uv.y) * ph));
    a = 1;
    if (L < 0 || L >= layers) return {.8f, .8f, .8f};
    const unsigned char *q = &print[(((size_t)L * ph + y) * pw + x) * 4];
    a = q[3] / 255.f;
    return {q[0] / 255.f, q[1] / 255.f, q[2] / 255.f};
  }
  void draw(int code) {
    static Mesh me;
    me.clear();
    MB m(&me);
    drawGood(m, code / 4, code & 3, {0, 0, 0}, 0, 1, 2);
    if (me.i.empty()) return;
    const float yaw = .62f, pitch = .38f;
    const vec3 eye{cosf(yaw) * cosf(pitch), sinf(pitch), sinf(yaw) * cosf(pitch)}, rt = norm(cross(eye * -1.f, vec3{0, 1, 0})), up = cross(rt, eye * -1.f);
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    std::vector<vec3> q(me.v.size());
    for (size_t i = 0; i < q.size(); i++) {
      q[i] = {dot(me.v[i].p, rt), dot(me.v[i].p, up), dot(me.v[i].p, eye)};
      x0 = std::min(x0, q[i].x), x1 = std::max(x1, q[i].x), y0 = std::min(y0, q[i].y), y1 = std::max(y1, q[i].y);
    }
    const int W_ = N * SS;
    const float k = (W_ - 10 * SS) / std::max(1e-4f, std::max(x1 - x0, y1 - y0)), ox = W_ * .5f - (x0 + x1) * .5f * k, oy = W_ * .5f + (y0 + y1) * .5f * k;
    for (auto &p : q) p = {ox + p.x * k, oy - p.y * k, p.z};
    std::vector<float> z(W_ * W_, -1e9f);
    std::vector<vec3> c(W_ * W_);
    const vec3 sun = norm(eye * .55f + up * .75f - rt * .55f), half = norm(sun + eye);
    for (size_t t = 0; t + 2 < me.i.size(); t += 3) {
      const uint32_t *f = &me.i[t];
      const vec3 a = q[f[0]], b = q[f[1]], d = q[f[2]];
      const float area = (b.x - a.x) * (d.y - a.y) - (d.x - a.x) * (b.y - a.y);
      if (fabsf(area) < 1e-5f) continue;
      const int xa = std::max(0, (int)floorf(std::min(a.x, std::min(b.x, d.x)))), xb = std::min(W_ - 1, (int)ceilf(std::max(a.x, std::max(b.x, d.x)))), ya = std::max(0, (int)floorf(std::min(a.y, std::min(b.y, d.y)))),
                yb = std::min(W_ - 1, (int)ceilf(std::max(a.y, std::max(b.y, d.y))));
      const Vtx &A = me.v[f[0]], &B = me.v[f[1]], &D = me.v[f[2]];
      for (int y = ya; y <= yb; y++)
        for (int x = xa; x <= xb; x++) {
          const float X = x + .5f, Y = y + .5f, w1 = ((X - a.x) * (d.y - a.y) - (d.x - a.x) * (Y - a.y)) / area, w2 = ((b.x - a.x) * (Y - a.y) - (X - a.x) * (b.y - a.y)) / area, w0 = 1 - w1 - w2;
          if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f) continue;
          const float dz = a.z * w0 + b.z * w1 + d.z * w2;
          if (dz <= z[y * W_ + x]) continue;
          vec3 al = (vec3{(float)A.c[0], (float)A.c[1], (float)A.c[2]} * w0 + vec3{(float)B.c[0], (float)B.c[1], (float)B.c[2]} * w1 + vec3{(float)D.c[0], (float)D.c[1], (float)D.c[2]} * w2) / 255.f;
          if (A.m[0] == M_SIGN) {
            float alpha;
            const vec3 p = ink_(vec2{A.uv.x * w0 + B.uv.x * w1 + D.uv.x * w2, A.uv.y * w0 + B.uv.y * w1 + D.uv.y * w2}, alpha);
            if (alpha < .35f) continue;
            al = al * p;
          }
          vec3 n = norm(A.n * w0 + B.n * w1 + D.n * w2);
          if (dot(n, eye) < 0) n = n * -1.f;
          const float rough = A.m[1] / 255.f, em = A.m[2] / 255.f, dif = std::max(0.f, dot(n, sun)), sp = powf(std::max(0.f, dot(n, half)), lerp(90, 8, rough)) * lerp(.55f, .05f, rough), rim = powf(1 - sat(dot(n, eye)), 3) * .18f;
          const float g = .46f + .10f * n.y + .72f * dif;
          z[y * W_ + x] = dz;
          c[y * W_ + x] = al * std::max(g, em) + vec3{1, 1, 1} * (sp + rim * (.3f + al.y));
        }
    }
    std::vector<unsigned char> o(N * N * 4);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        vec3 s;
        int n = 0;
        for (int j = 0; j < SS; j++)
          for (int i = 0; i < SS; i++)
            if (const int p = (y * SS + j) * W_ + x * SS + i; z[p] > -1e8f) s += c[p], n++;
        unsigned char *p = &o[(y * N + x) * 4];
        if (n) s = s / (float)n;
        p[0] = MB::b8(s.x), p[1] = MB::b8(s.y), p[2] = MB::b8(s.z), p[3] = (unsigned char)(255 * n / (SS * SS));
      }
    // a dark line round it, so that dark things show on a dark ground
    std::vector<unsigned char> e = o;
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        int m_ = 0;
        for (int j = -2; j <= 2; j++)
          for (int i = -2; i <= 2; i++)
            if (x + i >= 0 && y + j >= 0 && x + i < N && y + j < N && i * i + j * j < 6) m_ = std::max(m_, (int)o[((y + j) * N + x + i) * 4 + 3]);
        const int a = o[(y * N + x) * 4 + 3];
        unsigned char *p = &e[(y * N + x) * 4];
        if (m_ > a) {
          for (int k_ = 0; k_ < 3; k_++) p[k_] = (unsigned char)((p[k_] * a + 205 * (m_ - a)) / m_);
          p[3] = (unsigned char)m_;
        }
      }
    fresh.push_back({code, std::move(e)});
  }
  int cell(int good, int var) {  // asks for a picture while the page is laid out
    const int code = good * 4 + (var & 3);
    used = true;
    if (code >= COLS * COLS) return -1;
    if (!have[code]) {
      if (print.empty()) return -1;  // next time
      have[code] = true;
      draw(code);
    }
    return code;
  }
  void bind(GLuint atlas) {
    if (!used) return;
    if (print.empty() && atlas) {
      glActiveTexture(GL_TEXTURE0 + TU_ATLAS);
      glBindTexture(GL_TEXTURE_2D_ARRAY, atlas);
      GLint level = 0, full = 0;
      glGetTexLevelParameteriv(GL_TEXTURE_2D_ARRAY, 0, GL_TEXTURE_WIDTH, &full);
      if (full > 1024) level = 1;
      glGetTexLevelParameteriv(GL_TEXTURE_2D_ARRAY, level, GL_TEXTURE_WIDTH, &pw);
      glGetTexLevelParameteriv(GL_TEXTURE_2D_ARRAY, level, GL_TEXTURE_HEIGHT, &ph);
      glGetTexLevelParameteriv(GL_TEXTURE_2D_ARRAY, level, GL_TEXTURE_DEPTH, &layers);
      print.assign((size_t)std::max(1, pw) * std::max(1, ph) * std::max(1, layers) * 4, 200);
      if (pw > 0) glGetTexImage(GL_TEXTURE_2D_ARRAY, level, GL_RGBA, GL_UNSIGNED_BYTE, print.data());
    }
    Renderer::tex(TU_E, GL_TEXTURE_2D, tex);
    if (!tex) {
      glGenTextures(1, &tex);
      Renderer::tex(TU_E, GL_TEXTURE_2D, tex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, N * COLS, N * COLS, 0, GL_RGBA, GL_UNSIGNED_BYTE, std::vector<unsigned char>(N * COLS * N * COLS * 4).data());
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
      glGenerateMipmap(GL_TEXTURE_2D);
    }
    if (fresh.empty()) return;
    for (auto &f : fresh) glTexSubImage2D(GL_TEXTURE_2D, 0, f.first % COLS * N, f.first / COLS * N, N, N, GL_RGBA, GL_UNSIGNED_BYTE, f.second.data());
    fresh.clear();
    glGenerateMipmap(GL_TEXTURE_2D);
  }
};
static GoodPics goodPics;
