#pragma once
#include <set>
#include <map>
#include <numeric>
#include <limits>
using UVSet = set<int>;
using PointKey = array<long long, 5>;
PointKey identity(V v, bool uv = true) {
  return {llround(v.x * 1e6), llround(v.y * 1e6), llround(v.z * 1e6),
          uv ? llround(v.u * 1e6) : 0, uv ? llround(v.v * 1e6) : 0};
}
V &corner(Mesh &m, int i) { return m.at(i / 4)[i % 4]; }
struct Islands {
  vector<int> parent;
  int root(int v) { return parent[v] == v ? v : parent[v] = root(parent[v]); }
  Islands(const Mesh &m) {
    parent.resize(m.size());
    iota(parent.begin(), parent.end(), 0);
    map<pair<PointKey, PointKey>, int> seen;
    for (int f = 0; f < (int)m.size(); f++)
      for (int i = 0; i < 4; i++) {
        auto a = identity(m[f][i]), b = identity(m[f][(i + 1) % 4]);
        if (a == b)
          continue;
        if (b < a)
          swap(a, b);
        auto [it, ok] = seen.emplace(make_pair(a, b), f);
        if (!ok)
          parent[root(f)] = root(it->second);
      }
  }
};
double surface(const Face &q, bool uv) {
  double area = 0;
  for (int t = 1; t < 3; t++) {
    V a = q[t] - q[0], b = q[t + 1] - q[0], n = a.cross(b);
    area += uv ? abs(a.u * b.v - a.v * b.u) * .5 : sqrt(n.dot(n)) * .5;
  }
  return area;
}
struct UVModel {
  int mode = 3, tool = 0;
  float units = 1, target = 512, padding = 4, scale = 1, angle = 90, zoom = 1;
  P offset;
  UVSet sel;
  Mesh original;
  bool dragging = false, marquee = false, snap = false, checker = false;
  P start, origin, screen;
  double ratio = 1;
  int size = -1;
  void sync() {
    if (size != (int)G.m.size()) {
      clear();
      size = G.m.size();
    }
  }
  void clear() {
    sel.clear();
    dragging = marquee = false;
    original.clear();
  }
  void all() {
    sel.clear();
    for (int k = 0; k < int(G.m.size() * 4); k++)
      sel.insert(k);
  }
  UVSet faces(bool fallback = true) const {
    UVSet fs;
    for (int id : sel)
      if (id >= 0 && id < int(G.m.size() * 4))
        fs.insert(id / 4);
    if (fallback && fs.empty())
      for (int i = 0; i < (int)G.m.size(); i++)
        fs.insert(i);
    return fs;
  }
  void expand(bool island) {
    auto fs = faces(false);
    if (island) {
      Islands s(G.m);
      set<int> parts;
      for (int f : fs)
        parts.insert(s.root(f));
      for (int f = 0; f < int(G.m.size()); f++)
        if (parts.count(s.root(f)))
          fs.insert(f);
    }
    for (int f : fs)
      for (int i = 0; i < 4; i++)
        sel.insert(4 * f + i);
  }
  void pick(int id, bool add, bool remove = false) {
    if (!add && !remove)
      sel.clear();
    if (id < 0 || id >= int(G.m.size() * 4))
      return;
    UVSet chosen;
    if (mode >= 2) {
      int face = id / 4;
      if (mode == 3) {
        Islands s(G.m);
        for (int i = 0; i < int(G.m.size()); i++)
          if (s.root(i) == s.root(face))
            for (int k = 0; k < 4; k++)
              chosen.insert(4 * i + k);
      } else
        for (int k = 0; k < 4; k++)
          chosen.insert(4 * face + k);
    } else {
      auto a = identity(corner(G.m, id)),
           b = identity(corner(G.m, id / 4 * 4 + (id + 1) % 4));
      for (int i = 0; i < int(G.m.size() * 4); i++) {
        auto q = identity(corner(G.m, i));
        if (q == a || (mode == 1 && q == b))
          chosen.insert(i);
      }
    }
    for (int i : chosen)
      if (remove)
        sel.erase(i);
      else
        sel.insert(i);
  }
  double density() const {
    double u = 0, w = 0;
    for (int f : faces()) {
      u += surface(G.m[f], true);
      w += surface(G.m[f], false);
    }
    return w > 1e-15 ? sqrt(u * A.w * A.h / w) / units : 0;
  }
  P center() const {
    P c;
    for (int i : sel) {
      V &p = corner(G.m, i);
      c += P(p.u, p.v);
    }
    return c * (1.f / max(1, int(sel.size())));
  }
  void transform(const Mesh &src, P shift, double sx, double sy,
                 double degrees) {
    double a = degrees * PI / 180;
    for (int id : sel) {
      auto p = src[id / 4][id % 4];
      auto &v = corner(G.m, id);
      double x = (p.u - origin.x) * A.w * sx, y = (p.v - origin.y) * A.h * sy;
      v.u =
          clamp(origin.x + shift.x + (x * cos(a) + y * sin(a)) / A.w, -9., 9.);
      v.v =
          clamp(origin.y + shift.y + (y * cos(a) - x * sin(a)) / A.h, -9., 9.);
      if (snap) {
        v.u = round(v.u * A.w) / A.w;
        v.v = round(v.v * A.h) / A.h;
      }
    }
  }
  void apply(double sx, double sy, double degrees) {
    if (sel.empty())
      all();
    G.save();
    origin = center();
    transform(G.past.back(), {}, sx, sy, degrees);
  }
  bool setDensity() {
    if (sel.empty())
      all();
    expand(false);
    double t = density();
    if (t < 1e-8)
      return false;
    double s = target / t;
    bool old = snap;
    snap = false;
    apply(s, s, 0);
    snap = old;
    return abs(density() - target) < .05;
  }
  void pack() {
    if (sel.empty())
      all();
    expand(true);
    Islands islands(G.m);
    map<int, UVSet> groups;
    for (int k : sel)
      groups[islands.root(k / 4)].insert(k);
    int n = groups.size(),
        cols = clamp((int)ceil(sqrt(double(n) * A.w / A.h)), 1, n),
        rows = (n + cols - 1) / cols, i = 0;
    G.save();
    double cw = double(A.w) / cols, ch = double(A.h) / rows,
           pad = min<double>(padding, .4 * min(cw, ch));
    for (auto &[key, points] : groups) {
      double l = 99, t = 99, r = -99, b = -99;
      for (int k : points) {
        auto &v = corner(G.m, k);
        l = min(l, v.u);
        r = max(r, v.u);
        b = max(b, v.v);
        t = min(t, v.v);
      }
      double s = min((cw - 2 * pad) / max(1.e-7, (r - l) * A.w),
                     (ch - 2 * pad) / max(1.e-7, (b - t) * A.h));
      for (int k : points) {
        auto &v = corner(G.m, k);
        v.u = (i % cols + .5) / cols + (v.u - (l + r) * .5) * s;
        v.v = (i / cols + .5) / rows + (v.v - (b + t) * .5) * s;
      }
      i++;
    }
  }
  void project(int axis) {
    if (sel.empty())
      all();
    expand(false);
    G.save();
    if (axis >= 4) {
      auto fs = faces();
      V lo{1e10, 1e10, 1e10}, hi{-1e10, -1e10, -1e10};
      auto pos = [&](V v) { return axis == 7 ? G.spin(v) : v; };
      for (int f : fs)
        for (auto v : G.m[f]) {
          auto a = pos(v);
          lo.x = min(lo.x, a.x);
          lo.y = min(lo.y, a.y);
          lo.z = min(lo.z, a.z);
          hi.x = max(hi.x, a.x);
          hi.y = max(hi.y, a.y);
          hi.z = max(hi.z, a.z);
        }
      auto center = (lo + hi) * .5, half = (hi - lo) * .5;
      vector<double> src, out(fs.size() * 8);
      for (int f : fs)
        for (auto v : G.m[f]) {
          auto a = pos(v) - center;
          src.insert(src.end(), {a.x, a.y, a.z});
        }
      if (axis == 7) {
        double scale = max(half.x / A.w, half.y / A.h);
        half.x = scale * A.w;
        half.y = scale * A.h;
      }
      project_uv(src.data(), src.size(), out.data(), out.size(), axis, half.x,
                 half.y, half.z);
      if (blood_last_trap_code()) {
        status = blood_last_trap_msg();
        return;
      }
      int idx = 0;
      for (int f : fs)
        for (auto &v : G.m[f]) {
          v.u = out[idx++];
          v.v = out[idx++];
        }
      status = "UV projection applied";
      return;
    }
    for (int f : faces()) {
      V n = normal(G.m[f]);
      int k = axis;
      if (k == 3)
        k = abs(n.x) > abs(n.y) && abs(n.x) > abs(n.z) ? 2
            : abs(n.y) > abs(n.z)                      ? 1
                                                       : 0;
      for (auto &v : G.m[f]) {
        v.u = .5 + (k == 2 ? v.z : v.x) * .33;
        v.v = .5 - (k == 1 ? v.z : v.y) * .33;
      }
    }
  }
  void weld() {
    if (sel.empty())
      return;
    G.save();
    map<PointKey, V> sum;
    for (int k : sel) {
      auto &v = corner(G.m, k);
      auto &c = sum[identity(v, false)];
      c.u += v.u;
      c.v += v.v;
      c.z++;
    }
    for (int k : sel) {
      auto &v = corner(G.m, k);
      auto c = sum[identity(v, false)];
      v.u = c.u / c.z;
      v.v = c.v / c.z;
    }
  }
  void relax() {
    if (sel.empty())
      all();
    G.save();
    for (int iteration = 0; iteration < 5; iteration++) {
      map<PointKey, vector<int>> buckets;
      for (int k : sel)
        buckets[identity(corner(G.m, k))].push_back(k);
      auto copy = G.m;
      for (auto &[key, items] : buckets) {
        if (items.size() < 4)
          continue;
        V avg;
        for (int k : items) {
          auto &q = copy[k / 4];
          avg = avg + q[(k + 1) % 4] + q[(k + 3) % 4];
        }
        avg = avg * (.5 / items.size());
        for (int k : items) {
          auto &v = corner(G.m, k);
          v.u = (v.u + avg.u) * .5;
          v.v = (v.v + avg.v) * .5;
        }
      }
    }
  }
};
UVModel uv;
bool isUV = false;
float cross2(P a, P b) { return a.x * b.y - a.y * b.x; }
float dot2(P a, P b) { return a.x * b.x + a.y * b.y; }
float dist2(P a, P b) { return dot2(a - b, a - b); }
float edgeDist(P p, P a, P b) {
  P e = b - a;
  return dist2(
      p, a + e * clamp(dot2(p - a, e) / max(.00001f, dot2(e, e)), 0.f, 1.f));
}
bool inside(P p, P a, P b, P c) {
  float z = cross2(b - a, c - a);
  if (abs(z) < .0001)
    return false;
  float u = cross2(p - a, c - a) / z, v = cross2(b - a, p - a) / z;
  return u >= 0 && v >= 0 && u + v <= 1;
}
P projected(const Viewer &v, V p) {
  auto q = v.spin(p) * (min(v.w, v.h) * v.zoom);
  return {float(v.w * .5 + q.x + v.panX), float(v.h * .5 - q.y + v.panY)};
}
bool cutAll = false, cutting = false;
int knife(Viewer &v, P start, P end, bool through) {
  P line = end - start;
  float length = dot2(line, line);
  if (length < 1)
    return 0;
  Mesh out;
  int changes = 0;
  for (int i = 0; i < int(v.m.size()); i++) {
    auto &q = v.m[i];
    int corners = (q[2] - q[3]).dot(q[2] - q[3]) < 1e-18 ? 3 : 4;
    vector<V> sides[2];
    vector<P> intersections;
    for (int k = 0; k < corners; k++) {
      V a = q[k], b = q[(k + 1) % corners];
      P x = projected(v, a), y = projected(v, b);
      double da = cross2(line, x - start), db = cross2(line, y - start);
      if (abs(da) < sqrt(length) * .002)
        da = 0;
      if (abs(db) < sqrt(length) * .002)
        db = 0;
      if (da <= 0)
        sides[0].push_back(a);
      if (da >= 0)
        sides[1].push_back(a);
      if (da == 0)
        intersections.push_back(x);
      if (da * db < 0) {
        double f = da / (da - db);
        auto vtx = a + (b - a) * f;
        for (auto &s : sides)
          s.push_back(vtx);
        intersections.push_back(x + (y - x) * float(f));
      }
    }
    bool ok = intersections.size() == 2 && sides[0].size() >= 3 &&
              sides[1].size() >= 3;
    if (ok) {
      auto a = intersections[0], b = intersections[1];
      float x = dot2(a - start, line) / length,
            y = dot2(b - start, line) / length;
      ok = min(x, y) >= -.0001 && max(x, y) <= 1.0001 && dist2(a, b) > .5;
      if (ok && !through) {
        P mid = (a + b) * .5f;
        int px = int(mid.x), py = int(mid.y);
        ok = px >= 0 && px < v.w && py >= 0 && py < v.h &&
             v.hits[py * v.w + px] == i;
      }
    }
    if (!ok) {
      out.push_back(q);
      continue;
    }
    changes++;
    for (auto &s : sides) {
      if (s.size() == 4)
        out.push_back({s[0], s[1], s[2], s[3]});
      else
        for (int k = 2; k < int(s.size()); k++)
          out.push_back({s[0], s[k - 1], s[k], s[k]});
    }
  }
  if (!changes || out.size() > 32768)
    return 0;
  v.save();
  v.m = move(out);
  v.wire = true;
  return changes;
}
