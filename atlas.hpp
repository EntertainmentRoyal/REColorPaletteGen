#pragma once
#include "imgui.h"
#include "mesh.hpp"
#include <random>
#include <stdexcept>
#include <string>
struct Mod {
  int id = 0;
  float amount = 0;
  bool enabled = true;
};
using RGB = array<float, 3>;
struct Stop {
  float at = .5;
  RGB rgb{};
};
struct Cell {
  vector<Stop> stops;
  int gutter = -1;
  bool tile = false, bypass = false;
  array<float, 3> base = {1, .38, .1}, hi = {1, 1, 1}, lo = {0, 0, 0},
                  stop = {1, .6, .2};
  float top = .7, bottom = .75, pivot = .5, angle = 90, alpha = 1, pos = .25,
        rough = .5, metal = 0, glow = 0;
  int mode = 2, curve = 0, steps = 6;
  bool lock = false, reverse = false, extra = false;
  vector<Mod> mods;
};
#include "harmony.hpp"
struct Atlas {
  Harmony palette;
  int w = 2048, h = 1024, n = 12, r = 6, pad = 0, seed = 1988, style = 0;
  float minSat = .42, maxSat = .97, minVal = .55, maxVal = 1, hueShift = 0;
  vector<Cell> cells;
  vector<int> cols, rows;
  vector<float> width, height;
  Atlas() { init(); }
  void init() {
    cells.clear();
    width.assign(n, 1);
    height.assign(n * r, 1);
    rows.assign(r, 0);
    cols.assign(n, 0);
    for (int i = 0; i < n; i++) {
      Cell c;
      ImGui::ColorConvertHSVtoRGB(float(i) / n, .82, .89, c.base[0], c.base[1],
                                  c.base[2]);
      c.steps = max(2, r);
      for (int j = 0; j < r; j++)
        cells.push_back(c);
    }
  }
  bool locked(int k) const {
    return cells[k].lock || cols[k / r] || rows[k % r];
  }
  bool any() const {
    for (int k = 0; k < n * r; k++)
      if (locked(k))
        return true;
    return false;
  }
  void resize(int N, int R) {
    Atlas old = *this;
    n = N;
    r = R;
    init();
    for (int i = 0; i < min(n, old.n); i++)
      for (int j = 0; j < r; j++) {
        auto &c = cells[i * r + j];
        c = old.cells[i * old.r + min(j, old.r - 1)];
        if (c.steps == old.r)
          c.steps = max(2, r);
      }
  }
  void mapPalette(bool shuffle) {
    auto order = palette.colors;
    if (order.empty())
      return;
    uint32_t state = seed;
    for (int i = 0; i < n; i++) {
      int k = i % order.size();
      if (shuffle && !k)
        for (int j = int(order.size()) - 1; j > 0; j--) {
          state = random01(state);
          swap(order[j], order[state % (j + 1)]);
        }
      for (int j = 0; j < r; j++)
        if (!locked(i * r + j))
          palette.apply(cells[i * r + j], order[k]);
    }
  }
  void randomize() {
    if (palette.fixed && !palette.colors.empty()) {
      mapPalette(true);
      return;
    }
    uint32_t s = seed;
    auto next = [&]() {
      s = random01(s);
      return s / 2147483647.f;
    };
    float start = next();
    for (int i = 0; i < n; i++) {
      array<float, 3> v;
      float t = float(i) / n;
      float hue[] = {next(),
                     start + t * .24f,
                     start + .5f * (i % 2),
                     start + float(i % 3) / 3,
                     start + t,
                     start,
                     start + float(i % 4) / 4,
                     start + (i % 3 == 0   ? 0.f
                              : i % 3 == 1 ? .417f
                                           : .583f)};
      ImGui::ColorConvertHSVtoRGB(fmodf(hue[style] + hueShift / 360.f, 1),
                                  minSat + next() * (maxSat - minSat),
                                  minVal + next() * (maxVal - minVal), v[0],
                                  v[1], v[2]);
      for (int j = 0; j < r; j++)
        if (!locked(i * r + j))
          cells[i * r + j].base = v;
    }
  }
  struct Rect {
    int x, y, w, h;
  };
  vector<Rect> rects(int W, int H) const {
    auto split = [](int size, int count, const float *weights) {
      vector<int> b{0};
      double sum = 0, p = 0;
      for (int i = 0; i < count; i++)
        sum += weights[i];
      for (int i = 0; i < count; i++) {
        p += weights[i];
        b.push_back(i + 1 + int(round((size - count) * p / sum)));
      }
      return b;
    };
    auto x = split(W, n, width.data());
    vector<Rect> v;
    for (int i = 0; i < n; i++) {
      auto y = split(H, r, height.data() + i * r);
      for (int j = 0; j < r; j++)
        v.push_back({x[i], y[j], x[i + 1] - x[i], y[j + 1] - y[j]});
    }
    return v;
  }
  // weight editing
  // Keep the sum of every run bounded by a lock unchanged. This keeps
  // the endpoints in place. Reject if floating point rounding moves a pixel.
  bool reweight(int k, float x, float y) {
    int col = k / r;
    auto before = rects(w, h);
    auto oldW = width, oldH = height;
    auto adjustRun = [](float *weights, int count, int index, float value,
                        auto pinned) {
      if (value == weights[index])
        return true;
      if (pinned(index))
        return false;
      int l = index, b = index;
      while (l > 0 && !pinned(l - 1))
        l--;
      while (b + 1 < count && !pinned(b + 1))
        b++;
      if (l == b)
        return false;
      double total = 0;
      for (int j = l; j <= b; j++)
        total += weights[j];
      value = clamp(value, .1f, float(total - .1 * (b - l)));
      double scale = (total - value) / (total - weights[index]);
      for (int j = l; j <= b; j++)
        if (j != index) {
          weights[j] *= scale;
          if (weights[j] < .1f || weights[j] > 50)
            return false;
        }
      weights[index] = value;
      return true;
    };
    bool ok = adjustRun(width.data(), n, col, x,
                        [&](int i) {
                          for (int j = 0; j < r; j++)
                            if (locked(i * r + j))
                              return true;
                          return false;
                        }) &&
              adjustRun(height.data() + col * r, r, k % r, y,
                        [&](int j) { return locked(col * r + j); });
    auto after = rects(w, h);
    for (int i = 0; i < n * r; i++)
      if (locked(i)) {
        Rect a = before[i], b = after[i];
        if (a.x != b.x || a.y != b.y || a.w != b.w || a.h != b.h)
          ok = false;
      }
    if (!ok) {
      width = oldW;
      height = oldH;
    }
    return ok;
  }
  Image render(int W, int H, int channel = 0) const {
    Image out(W * H);
    auto boxes = rects(W, H);
    for (int k = 0; k < n * r; k++) {
      auto b = boxes[k];
      auto &c = cells[k];
      double a = c.angle * PI / 180, x = cos(a), y = sin(a),
             m = abs(x) + abs(y);
      bool local = c.mode >= 4;
      int padding = c.gutter < 0 ? pad : c.gutter;
      vector<double> p = {double(c.mode),
                          x / m,
                          y / m,
                          local ? 0. : double(b.y) / H,
                          local ? 1. : double(b.y + b.h) / H,
                          double(c.steps),
                          double(c.curve),
                          .25,
                          .75,
                          double(c.reverse),
                          min(.48, double(padding) * W / w / b.w),
                          min(.48, double(padding) * H / h / b.h),
                          3.};
      auto append = [&](float at, auto color, float t) {
        p.push_back(at);
        for (int l = 0; l < 3; l++)
          p.push_back(255 *
                      (c.base[l] + (color[l] - c.base[l]) * (c.mode ? t : 0)));
        p.push_back(c.alpha * 255);
      };
      append(0, c.hi, c.top);
      vector<Stop> list;
      if (c.mode) {
        list = c.stops;
        if (c.extra)
          list.push_back({c.pos, c.stop});
      }
      list.push_back({c.pivot, c.base});
      stable_sort(list.begin(), list.end(),
                  [](const Stop &a, const Stop &b) { return a.at < b.at; });
      for (auto &s : list)
        append(s.at, s.rgb, 1);
      append(1, c.lo, c.bottom);
      p[12] = list.size() + 2;
      Image tmp(b.w * b.h);
      auto dest = reinterpret_cast<Byte *>(tmp.data());
      paint(dest, tmp.size() * 4, p.data(), p.size(), b.w, b.h);
      if (c.tile) {
        Image src = tmp;
        auto mirror = [](int i, int n) { return min(i, n - 1 - i) * 2; };
        for (int j = 0; j < b.h; j++)
          for (int i = 0; i < b.w; i++)
            tmp[j * b.w + i] = src[mirror(j, b.h) * b.w + mirror(i, b.w)];
      }
      if (!c.bypass)
        for (auto &mod : c.mods)
          if (mod.enabled)
            adjust(dest, tmp.size() * 4, mod.id, mod.amount);
      if (channel)
        for (auto &pixel : tmp) {
          int q[] = {0,
                     int(255 * c.rough),
                     int(255 * c.metal),
                     int(255 * c.glow),
                     int(pixel >> 24),
                     0};
          int l = q[channel];
          pixel = channel == 5 ? rgba(q[2], q[1], q[3], q[4]) : rgba(l, l, l);
        }
      for (int j = 0; j < b.h; j++)
        copy_n(tmp.begin() + j * b.w, b.w, out.begin() + (b.y + j) * W + b.x);
    }
    return out;
  }
};
