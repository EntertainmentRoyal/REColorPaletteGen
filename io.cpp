#include "io.hpp"
#include "json.hpp"
#include "monocypher.h"
using J = nlohmann::json;
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Mod, id, amount, enabled)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Stop, at, rgb)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Cell, stops, gutter, tile,
                                                bypass, base, hi, lo, stop, top,
                                                bottom, pivot, angle, alpha,
                                                pos, rough, metal, glow, mode,
                                                curve, steps, lock, reverse,
                                                extra, mods)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Harmony, name, rule, count, hue, saturation,
                                   value, spread, fixed, devgan, light, dark,
                                   peak, deep, colors, pins)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Atlas, palette, minSat, maxSat,
                                                minVal, maxVal, hueShift, w, h,
                                                n, r, pad, seed, style, cells,
                                                rows, cols, width, height)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(V, x, y, z, u, v)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Viewer, m, material, shape, density, yaw,
                                   pitch, zoom, light, power, fill, rough,
                                   width, depth, wire, tri)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Part, name, mesh, material)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Book, palettes, sheets, names,
                                                parts, page, object, library)
void check(bool ok) {
  if (!ok)
    throw runtime_error("Invalid file or damaged project");
}
using Bytes = vector<Byte>;
void writeData(string path, const Bytes &data) {
  auto f = fs::u8path(path), tmp = f;
  tmp += ".part";
  ofstream out(tmp, ios::binary);
  out.write((const char *)data.data(), data.size());
  out.close();
  if (!out)
    throw runtime_error("Cannot write output");
  fs::rename(tmp, f);
}
void validatePalette(const Harmony &p, bool allowEmpty = false) {
  check(p.name.size() <= 80 && p.rule >= 0 &&
        p.rule < int(size(Harmony::rules)) && p.count >= 1 && p.count <= 128 &&
        p.hue >= 0 && p.hue <= 1 && p.value >= 0 && p.value <= 1 &&
        p.saturation >= 0 && p.saturation <= 1 && p.spread >= 1 &&
        p.spread <= 180 && p.light >= 0 && p.peak >= p.light && p.peak <= 100 &&
        p.dark >= 0 && p.deep >= p.dark && p.deep <= 100);
  check((p.colors.size() == p.count || (allowEmpty && p.colors.empty())) &&
        p.pins.size() == p.colors.size());
  for (auto c : p.colors)
    for (auto x : c)
      check(x >= 0 && x <= 1);
}
void validateBank(const vector<Harmony> &items) {
  check(items.size() <= 256);
  for (auto &p : items)
    validatePalette(p);
}
vector<Harmony> readPalettes(string path) {
  auto f = fs::u8path(path);
  if (!fs::exists(f))
    return {};
  check(fs::file_size(f) < 8388608);
  ifstream stream(f);
  auto items = J::parse(stream).get<vector<Harmony>>();
  validateBank(items);
  return items;
}
void writePalettes(string path, const vector<Harmony> &items) {
  validateBank(items);
  auto data = J(items).dump();
  writeData(path, Bytes(data.begin(), data.end()));
}
void imageFile(string path, int format, const Image &img, int w, int h) {
  Bytes bytes;
  auto cb = [](void *ctx, void *data, int n) {
    auto &b = *(Bytes *)ctx;
    b.insert(b.end(), (Byte *)data, (Byte *)data + n);
  };
  int done = format == 0 ? stbi_write_png_to_func(cb, &bytes, w, h, 4,
                                                  img.data(), w * 4)
             : format == 1
                 ? stbi_write_tga_to_func(cb, &bytes, w, h, 4, img.data())
                 : stbi_write_jpg_to_func(cb, &bytes, w, h, 4, img.data(), 96);
  check(done);
  writeData(path, bytes);
}
void keygen(Byte *key, const Byte *salt, const char *pass) {
  vector<Byte> work(65536 * 1024);
  crypto_argon2(key, 32, work.data(), {CRYPTO_ARGON2_ID, 65536, 3, 1},
                {(const Byte *)pass, salt, (uint32_t)strlen(pass), 16}, {});
}
void saveFile(string path, int format, const Atlas &a, const Viewer &v,
              int channel) {
  if (format < 3) {
    imageFile(path, format, a.render(a.w, a.h, channel), a.w, a.h);
    return;
  }
  if (format == 3) {
    J j = {{"atlas", a}, {"uv_origin", "lower left"}};
    for (auto b : a.rects(a.w, a.h))
      j["centers"].push_back(
          {(b.x + .5 * b.w) / a.w, 1 - (b.y + .5 * b.h) / a.h});
    auto text = j.dump(2);
    writeData(path, Bytes(text.begin(), text.end()));
    return;
  }
  Bytes out = {'R', 'E', 'N', 'A', 'T', '0', '0', '3'};
  Book other = book;
  other.sheets.at(other.page) = Atlas{};
  other.parts.at(other.object).mesh.clear();
  auto data = J::to_cbor(
      J{{"book", other}, {"atlas", a}, {"preview", v}, {"rig", encodeRig()}});
  out.insert(out.end(), data.begin(), data.end());
  check(out.size() < 67108864);
  writeData(path, out);
}
void openFile(string path, Atlas &a, Viewer &v, const char *pass) {
  ifstream in(fs::u8path(path), ios::binary | ios::ate);
  auto length = in.tellg();
  check(length > 0 && length < 67108864);
  in.seekg(0);
  Bytes b((size_t)length);
  in.read((char *)b.data(), length);
  check(bool(in));
  J obj;
  bool plain = b.size() > 8 && memcmp(b.data(), "RENAT003", 8) == 0;
  bool project = b.size() >= 64 && memcmp(b.data(), "RENAT002", 8) == 0;
  if (plain) {
    project = true;
    obj = J::from_cbor(b.begin() + 8, b.end());
  } else if (project) {
    Bytes data(b.size() - 64);
    Byte key[32];
    keygen(key, b.data() + 8, pass);
    int res = crypto_aead_unlock(data.data(), b.data() + 48, key, b.data() + 24,
                                 b.data(), 48, b.data() + 64, data.size());
    crypto_wipe(key, 32);
    if (res != 0)
      throw runtime_error("Incorrect legacy password or damaged file");
    obj = J::from_cbor(data);
  } else if (fs::u8path(path).extension() == ".txt" || b[0] == '#') {
    vector<array<float, 3>> values;
    istringstream stream(string(b.begin(), b.end()));
    string token;
    while (stream >> token) {
      if (token.front() == '#')
        token.erase(0, 1);
      check(token.size() == 6 &&
            token.find_first_not_of("0123456789abcdefABCDEF") == string::npos &&
            values.size() < 128);
      auto n = stoul(token, nullptr, 16);
      values.push_back({((n >> 16) & 255) / 255.f, ((n >> 8) & 255) / 255.f,
                        (n & 255) / 255.f});
    }
    check(!values.empty() && !a.any() && values.size() <= a.w &&
          values.size() * a.r <= 8192);
    a.n = values.size();
    a.init();
    for (int i = 0; i < a.n; i++)
      for (int j = 0; j < a.r; j++)
        a.cells[i * a.r + j].base = values[i];
    return;
  } else if (b[0] == '{')
    obj = J::parse(b);
  else {
    int w, h, ch;
    check(stbi_info_from_memory(b.data(), b.size(), &w, &h, &ch) && w > 0 &&
          h > 0 && int64_t(w) * h < 50000000);
    Byte *img = stbi_load_from_memory(b.data(), b.size(), &w, &h, &ch, 4);
    check(img);
    for (int i = 0; i < a.n; i++)
      for (int j = 0; j < a.r; j++) {
        int k = i * a.r + j;
        if (a.locked(k))
          continue;
        int x = int((i + .5) * w / a.n), y = int((j + .5) * h / a.r);
        auto p = img + 4 * (y * w + x);
        auto &c = a.cells[k];
        c = Cell();
        c.mode = 0;
        for (int d = 0; d < 3; d++)
          c.base[d] = p[d] / 255.f;
        c.alpha = p[3] / 255.f;
      }
    stbi_image_free(img);
    return;
  }
  auto t = obj.at("atlas").get<Atlas>();
  auto validate = [](const Atlas &t) {
    validatePalette(t.palette, true);
    check(t.n >= 1 && t.n <= 128 && t.r >= 1 && t.r <= 128 &&
          t.n * t.r <= 8192 && t.w >= t.n && t.h >= t.r && t.w <= 16384 &&
          t.h <= 16384 && int64_t(t.w) * t.h <= 33554432 && t.style >= 0 &&
          t.style <= 7 && t.cells.size() == t.n * t.r && t.cols.size() == t.n &&
          t.rows.size() == t.r && t.width.size() == t.n &&
          t.height.size() == t.n * t.r && t.pad >= 0 && t.pad <= 512);
    for (auto &vec : {t.width, t.height})
      for (auto x : vec)
        check(x >= .1 && x <= 50);
    check(t.minSat >= 0 && t.minSat <= t.maxSat && t.maxSat <= 1 &&
          t.minVal >= 0 && t.minVal <= t.maxVal && t.maxVal <= 1 &&
          t.hueShift >= 0 && t.hueShift <= 360);
    for (auto &c : t.cells) {
      check(c.gutter >= -1 && c.gutter <= 512 && c.stops.size() <= 16);
      for (auto &st : c.stops) {
        check(st.at >= 0 && st.at <= 1);
        for (auto f : st.rgb)
          check(f >= 0 && f <= 1);
      }
      check(c.mode >= 0 && c.mode <= 5 && c.steps >= 2 && c.steps <= 16384 &&
            c.mods.size() <= 128 && c.curve >= 0 && c.curve < 5 &&
            abs(c.angle) <= 360);
      for (auto z :
           {c.top, c.bottom, c.pivot, c.alpha, c.pos, c.rough, c.metal, c.glow})
        check(z >= 0 && z <= 1);
      for (auto colors : {c.base, c.hi, c.lo, c.stop})
        for (auto z : colors)
          check(z >= 0 && z <= 1);
      for (auto &mod : c.mods)
        check(mod.id >= 0 && mod.id < 8 && abs(mod.amount) <= 10);
    }
  };
  validate(t);
  if (project) {
    Viewer g = obj.at("preview").get<Viewer>();
    check(g.m.size() <= 32768 && g.shape >= 0 && g.shape < 3 &&
          g.material >= 0 && g.material < 3 && g.density > 0 &&
          g.density <= 16 && g.zoom >= .02 && g.zoom <= 2);
    for (auto &q : g.m)
      for (auto &p : q)
        check(abs(p.x) < 100 && abs(p.y) < 100 && abs(p.z) < 100 &&
              abs(p.u) <= 10 && abs(p.v) <= 10);
    Book next;
    if (obj.contains("book"))
      next = obj.at("book").get<Book>();
    check(next.sheets.size() <= 32 && next.page >= 0 &&
          next.page < next.sheets.size() &&
          next.names.size() == next.sheets.size() && next.parts.size() <= 128 &&
          next.object >= 0 && next.object < next.parts.size() &&
          next.library.size() <= 128);
    validateBank(next.palettes);
    for (auto &s : next.sheets)
      validate(s);
    for (auto &c : next.library) {
      Atlas sample;
      sample.cells[0] = c;
      validate(sample);
    }
    for (auto &part : next.parts) {
      check(part.material >= 0 && part.material < 3 &&
            part.mesh.size() <= 32768);
      for (auto &q : part.mesh)
        for (auto &p : q)
          check(abs(p.x) < 100 && abs(p.y) < 100 && abs(p.z) < 100 &&
                abs(p.u) <= 10 && abs(p.v) <= 10);
    }
    if (plain)
      decodeRig(obj.at("rig").get<string>());
    book = move(next);
    v = move(g);
  }
  a = move(t);
}
