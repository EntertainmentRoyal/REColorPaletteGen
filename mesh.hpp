#pragma once
#include "core.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
using namespace std;
using Byte = uint8_t;
using Image = vector<uint32_t>;
constexpr double PI = 3.14159265359;
struct V {
  double x = 0, y = 0, z = 0, u = 0, v = 0;
  V operator+(V a) const {
    return {x + a.x, y + a.y, z + a.z, u + a.u, v + a.v};
  }
  V operator-(V a) const {
    return {x - a.x, y - a.y, z - a.z, u - a.u, v - a.v};
  }
  V operator*(double k) const { return {x * k, y * k, z * k, u * k, v * k}; }
  double dot(V b) const { return x * b.x + y * b.y + z * b.z; }
  V unit() const { return *this * (1 / sqrt(max(1e-20, dot(*this)))); }
  V cross(V b) const {
    return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
  }
};
using Face = array<V, 4>;
using Mesh = vector<Face>;
inline V normal(const Face &q) {
  return (q[2] - q[0]).cross(q[3] - q[1]).unit();
}
inline Mesh primitive(int k, int n) {
  Mesh out;
  for (int side = 0; side < (k == 0 ? 6 : 1); side++) {
    V N = side == 0   ? V{0, 0, 1}
          : side == 1 ? V{0, 0, -1}
          : side == 2 ? V{1, 0, 0}
          : side == 3 ? V{-1, 0, 0}
          : side == 4 ? V{0, 1, 0}
                      : V{0, -1, 0};
    V U = (abs(N.y) > .9 ? V{0, 0, 1} : V{0, 1, 0}).cross(N), D = N.cross(U);
    int w = k == 1 ? n * 4 : n, h = k == 1 ? n * 2 : n;
    auto pt = [&](int i, int j) {
      double a = double(i) / w, b = double(j) / h;
      V v = (k == 2 ? V{} : N) + U * ((2 * a - 1) * (k == 2 ? 1.4 : 1)) +
            D * (2 * b - 1);
      if (k == 1) {
        double t = PI * (b - .5), s = 2 * PI * a;
        v = V{sin(s) * cos(t), sin(t), cos(s) * cos(t)} * 1.25;
      }
      v.u = a;
      v.v = 1 - b;
      return v;
    };
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++)
        out.push_back({pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1)});
  }
  return out;
}
inline bool stamp(Mesh &m, int id, int op, double width, double depth) {
  if (id < 0 || id >= int(m.size()) || m.size() + 12 > 32768)
    return false;
  auto q = m[id];
  V n = normal(q);
  if (n.dot(n) < .8)
    return false;
  double src[20], dst[260] = {};
  for (int i = 0; i < 4; i++) {
    auto &v = q[i];
    int a = 5 * i;
    src[a] = v.x;
    src[a + 1] = v.y;
    src[a + 2] = v.z;
    src[a + 3] = v.u;
    src[a + 4] = v.v;
  }
  auto count = quad_edit(src, 20, dst, 260, op, width, depth, n.x, n.y, n.z);
  if (count == 0 || count > 13)
    return false;
  for (unsigned f = 0; f < count; f++) {
    Face b;
    for (int j = 0; j < 4; j++) {
      auto a = dst + 20 * f + 5 * j;
      b[j] = {a[0], a[1], a[2], a[3], a[4]};
    }
    if (!f)
      m[id] = b;
    else
      m.push_back(b);
  }
  return true;
}
inline uint32_t rgba(int r, int g, int b, int a = 255) {
  return clamp(r, 0, 255) | (clamp(g, 0, 255) << 8) | (clamp(b, 0, 255) << 16) |
         (uint32_t(clamp(a, 0, 255)) << 24);
}
struct Viewer {
  float panX = 0, panY = 0;
  int w = 0, h = 0, material = 0, tool = 1, shape = 0, density = 3;
  float yaw = -.49, pitch = -.33, zoom = .264, light = -9, power = .85,
        fill = .41, rough = .52, width = .36, depth = .26;
  bool wire = true, tri = false;
  Image img;
  vector<float> z;
  vector<int> hits;
  Mesh m = primitive(0, 3), start;
  vector<Mesh> past, future;
  V spin(V p) const {
    double x = p.x * cos(yaw) + p.z * sin(yaw),
           d = p.z * cos(yaw) - p.x * sin(yaw);
    return {x, p.y * cos(pitch) + d * sin(pitch),
            d * cos(pitch) - p.y * sin(pitch)};
  }
  void save() {
    past.push_back(m);
    future.clear();
    size_t n = 0;
    for (int i = int(past.size()) - 1; i >= 0; i--) {
      n += past[i].size();
      if (i > 0 && (n > 300000 || past.size() - i >= 48)) {
        past.erase(past.begin(), past.begin() + i);
        break;
      }
    }
  }
  void undo(bool redo) {
    auto &a = redo ? future : past;
    auto &b = redo ? past : future;
    if (a.size()) {
      b.push_back(move(m));
      m = move(a.back());
      a.pop_back();
    }
  }
  void reset() {
    save();
    m = primitive(shape, density);
  }
  void divide() {
    if (m.size() > 8188)
      return;
    save();
    int size = m.size();
    for (int i = 0; i < size; i++)
      stamp(m, i, 0, 0, 0);
  }
  void draw(int W, int H, const Image &tex, int tw, int th, uint32_t solid,
            int active, bool overlays = true,
            uint32_t (*shader)(V, V, uint32_t) = nullptr) {
    w = W;
    h = H;
    img.resize(w * h);
    z.assign(w * h, -1e8);
    hits.assign(w * h, -1);
    for (int y = 0; y < h; y++) {
      int c = 48 - y * 17 / h;
      fill_n(img.data() + y * w, w, rgba(c, c, c + 2));
    }
    double scale = min(w, h) * zoom, az = light * PI / 180;
    V sun = V{sin(az), .8, cos(az)}.unit(), half = (sun + V{0, 0, 1}).unit();
    auto sample = [&](double u, double v) {
      if (u < 0 || u > 1)
        u -= floor(u);
      if (v < 0 || v > 1)
        v -= floor(v);
      return tex[clamp(int(v * th), 0, th - 1) * tw +
                 clamp(int(u * tw), 0, tw - 1)];
    };
    for (int id = 0; id < int(m.size()); id++) {
      auto &q = m[id];
      V N = normal(q), n = spin(N);
      if (n.z < .00001 && shape != 2)
        continue;
      if (n.z < 0)
        n = n * (-1);
      double br = fill + power * max(0., n.dot(sun)),
             spec = pow(max(0., n.dot(half)), 5 + (1 - rough) * 90) * 100 *
                    (1 - rough);
      V p[4];
      for (int i = 0; i < 4; i++) {
        p[i] = spin(q[i]) * scale;
        p[i].x = w * .5 + p[i].x + (overlays || shader ? panX : 0);
        p[i].y = h * .5 - p[i].y + (overlays || shader ? panY : 0);
      }
      for (int t = 1; t <= 2; t++) {
        auto a = p[0], b = p[t], c = p[t + 1];
        V e = b - a, f = c - a;
        double det = e.x * f.y - e.y * f.x;
        if (abs(det) < .001)
          continue;
        int x0 = max(0, (int)floor(min({a.x, b.x, c.x}))),
            x1 = min(w - 1, (int)ceil(max({a.x, b.x, c.x}))),
            y0 = max(0, (int)floor(min({a.y, b.y, c.y}))),
            y1 = min(h - 1, (int)ceil(max({a.y, b.y, c.y})));
        for (int y = y0; y <= y1; y++)
          for (int x = x0; x <= x1; x++) {
            double dx = x + .5 - a.x, dy = y + .5 - a.y,
                   u = (dx * f.y - dy * f.x) / det,
                   v = (dy * e.x - dx * e.y) / det;
            if (u < 0 || v < 0 || u + v > 1.0000001)
              continue;
            double d = a.z + u * e.z + v * f.z;
            int at = y * w + x;
            if (z[at] >= d)
              continue;
            hits[at] = id;
            z[at] = d;
            uint32_t color = material == 0 ? rgba(185, 65, 52) : solid;
            if (material == 1) {
              V r = q[0] * (1 - u - v) + q[t] * u + q[t + 1] * v;
              color = sample(r.u, r.v);
              if (tri) {
                double A = pow(N.x, 4), B = pow(N.y, 4), C = pow(N.z, 4);
                auto X = sample(r.z * .36 + .5, .5 - r.y * .36),
                     Y = sample(.5 + r.x * .36, r.z * .36 + .5),
                     Z = sample(.5 + r.x * .36, .5 - r.y * .36);
                auto mix = [&](int s) {
                  return int((((X >> s) & 255) * A + ((Y >> s) & 255) * B +
                              ((Z >> s) & 255) * C) /
                             (A + B + C + 1.e-9));
                };
                color = rgba(mix(0), mix(8), mix(16));
              }
            }
            if (shader) {
              V r = q[0] * (1 - u - v) + q[t] * u + q[t + 1] * v;
              img[at] = shader(shape == 1 && past.empty() ? spin(r.unit()) : n,
                               r, color);
              continue;
            }
            auto calc = [&](int shift, int hover) {
              double shade = br, gloss = spec;
              if (shape == 1 && past.empty()) {
                auto Np =
                    spin((q[0] * (1 - u - v) + q[t] * u + q[t + 1] * v).unit());
                shade = fill + power * max(0., Np.dot(sun));
                gloss = pow(max(0., Np.dot(half)), 25.) * 70 * (1 - rough);
              }
              double value = ((color >> shift) & 255) * shade + gloss;
              return int(id == active && overlays ? .55 * value + .45 * hover
                                                  : value);
            };
            img[at] = rgba(calc(0, 255), calc(8, 138), calc(16, 25));
          }
      }
    }
    if (overlays)
      for (int y = 1; y < h - 1; y++)
        for (int x = 1; x < w - 1; x++) {
          int i = y * w + x, k = hits[i];
          if (k < 0)
            continue;
          if (k != hits[i + 1] || k != hits[i + w] ||
              (k == active && (k != hits[i - 1] || k != hits[i - w]))) {
            if (k == active)
              img[i] = rgba(255, 168, 45);
            else if (wire)
              img[i] = rgba(55, 30, 27);
          }
        }
  }
};
