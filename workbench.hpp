int tileNumber = 1001, heat = 0;
bool allParts = true;
UVSet clashes;
void resetPart() {
  G.past.clear();
  G.future.clear();
  G.start.clear();
  G.hits.clear();
  G.w = G.h = 0;
  uv.clear();
  clashes.clear();
  held = -1;
}
void selectPart(int k) {
  if (k == book.object)
    return;
  auto &old = book.parts.at(book.object);
  old.mesh = move(G.m);
  old.material = G.material;
  book.object = k;
  auto &next = book.parts.at(k);
  G.m = move(next.mesh);
  G.material = next.material;
  resetPart();
}
void partsUI() {
  if (!fold("Objects and slots", false))
    return;
  if (I::BeginCombo("Object", book.parts[book.object].name.c_str())) {
    for (int i = 0; i < int(book.parts.size()); i++) {
      I::PushID(i);
      if (I::Selectable(book.parts[i].name.c_str(), i == book.object))
        selectPart(i);
      I::PopID();
    }
    I::EndCombo();
  }
  combo("Preview", &G.material, "Clay\0Atlas\0Cell\0");
  I::BeginDisabled(book.parts.size() >= 128);
  bool add = button("Add cube");
  same();
  bool copy = button("Clone");
  if (add || copy) {
    book.parts.push_back({"Object " + to_string(book.parts.size() + 1),
                          add ? primitive(0, 1) : G.m, G.material});
    selectPart(book.parts.size() - 1);
  }
  I::EndDisabled();
  same();
  if (button("Remove") && book.parts.size() > 1)
    I::OpenPopup("Remove object?");
  if (I::BeginPopup("Remove object?")) {
    if (I::Button("Confirm removal")) {
      int k = book.object;
      selectPart(k ? k - 1 : 1);
      book.parts.erase(book.parts.begin() + k);
      if (book.object > k)
        --book.object;
      I::CloseCurrentPopup();
    }
    I::EndPopup();
  }
  I::Checkbox("Render all with active atlas", &allParts);
  I::TextWrapped("Each slot edits in isolation. Switching parts clears mesh "
                 "undo. Save OBJ exports the active part.");
}
bool overlap(const Face &a, const Face &b) {
  for (int i = 1; i <= 2; i++)
    for (int j = 1; j <= 2; j++) {
      V t[2][3] = {{a[0], a[i], a[i + 1]}, {b[0], b[j], b[j + 1]}};
      bool separate = false;
      for (auto &q : t) {
        auto d = q[1] - q[0], e = q[2] - q[0];
        if (abs(d.u * e.v - d.v * e.u) < 1e-13) {
          separate = true;
          break;
        }
        for (int k = 0; k < 3; k++) {
          auto n = q[(k + 1) % 3] - q[k];
          double lo[2] = {1e20, 1e20}, hi[2] = {-1e20, -1e20};
          for (int s = 0; s < 2; s++)
            for (auto p : t[s]) {
              double r = p.u * n.v - p.v * n.u;
              lo[s] = min(lo[s], r);
              hi[s] = max(hi[s], r);
            }
          if (min(hi[0], hi[1]) - max(lo[0], lo[1]) <= 1e-12) {
            separate = true;
            break;
          }
        }
        if (separate)
          break;
      }
      if (!separate)
        return true;
    }
  return false;
}
void scanUV() {
  clashes.clear();
  struct Box {
    double x = 100, y = 100, r = -100, b = -100;
    int id;
  };
  vector<Box> boxes;
  for (int i = 0; i < int(G.m.size()); i++) {
    Box b;
    b.id = i;
    for (auto v : G.m[i]) {
      b.x = min(b.x, v.u);
      b.y = min(b.y, v.v);
      b.r = max(b.r, v.u);
      b.b = max(b.b, v.v);
    }
    boxes.push_back(b);
  }
  sort(boxes.begin(), boxes.end(), [](auto &a, auto &b) { return a.x < b.x; });
  int budget = 4000000;
  for (int i = 0; i < int(boxes.size()); i++)
    for (int j = i + 1; j < int(boxes.size()) && boxes[j].x < boxes[i].r; j++) {
      if (--budget == 0) {
        status = "Partial overlap scan. Reduce mesh complexity.";
        return;
      }
      auto a = boxes[i], b = boxes[j];
      if (a.b > b.y && a.y < b.b &&
          (!clashes.count(a.id) || !clashes.count(b.id)) &&
          overlap(G.m[a.id], G.m[b.id])) {
        clashes.insert(a.id);
        clashes.insert(b.id);
      }
    }
  status = to_string(clashes.size()) + " overlapping faces";
}
bool stitch() {
  Islands islands(G.m);
  map<pair<PointKey, PointKey>, pair<int, int>> edges;
  for (int f : uv.faces(false))
    for (int j = 0; j < 4; j++) {
      int a = f * 4 + j, b = f * 4 + (j + 1) % 4;
      auto x = identity(corner(G.m, a), false),
           y = identity(corner(G.m, b), false);
      if (x == y)
        continue;
      if (x > y) {
        swap(x, y);
        swap(a, b);
      }
      auto [it, fresh] = edges.emplace(make_pair(x, y), make_pair(a, b));
      if (fresh || islands.root(f) == islands.root(it->second.first / 4))
        continue;
      auto p = corner(G.m, a), q = corner(G.m, b),
           r = corner(G.m, it->second.first),
           s = corner(G.m, it->second.second);
      auto d = q - p, e = s - r;
      double l = d.u * d.u + d.v * d.v;
      if (l < 1e-12 || e.u * e.u + e.v * e.v < 1e-12)
        continue;
      double c = (e.u * d.u + e.v * d.v) / l, h = (d.u * e.v - d.v * e.u) / l;
      auto m = G.m;
      for (int k = 0; k < int(m.size()); k++)
        if (islands.root(k) == islands.root(f))
          for (auto &v : m[k]) {
            auto z = v - p;
            v.u = r.u + z.u * c - z.v * h;
            v.v = r.v + z.u * h + z.v * c;
            if (abs(v.u) > 10 || abs(v.v) > 10)
              return false;
          }
      G.save();
      G.m = move(m);
      return true;
    }
  return false;
}
void packTile() {
  uv.pack();
  int k = tileNumber - 1001;
  for (int i : uv.sel) {
    auto &v = corner(G.m, i);
    v.u += k % 10;
    v.v -= k / 10;
  }
}
void inspectTools() {
  if (!fold("UV analysis", false))
    return;
  combo("Overlay", &heat, "None\0Overlap scan\0Density error\0Stretch\0");
  if (button("Scan overlaps")) {
    scanUV();
    heat = 1;
  }
  same();
  if (button("Select hits")) {
    uv.clear();
    for (int f : clashes)
      if (f < int(G.m.size()))
        for (int i = 0; i < 4; i++)
          uv.sel.insert(f * 4 + i);
  }
  if (heat == 1)
    I::TextWrapped("Red marks intersections. Rescan after editing.");
  if (heat == 2)
    I::TextWrapped("Blue below target, green on target, red above.");
  if (heat == 3)
    I::TextWrapped("Red indicates uneven edge scaling or collapsed UVs.");
  if (button("Stitch selected seams", false, -1)) {
    status =
        stitch() ? "Joined one seam" : "Select two islands sharing a mesh edge";
    clashes.clear();
  }
  slideI("UDIM", &tileNumber, 1001, 1100);
  if (button("Pack into tile"))
    packTile();
  same();
  if (button("Select tile")) {
    uv.clear();
    for (int i = 0; i < int(G.m.size()); i++) {
      V c;
      for (auto v : G.m[i])
        c = c + v * .25;
      if (floor(c.u) == (tileNumber - 1001) % 10 &&
          floor(1 - c.v) == (tileNumber - 1001) / 10)
        for (int j = 0; j < 4; j++)
          uv.sel.insert(4 * i + j);
    }
  }
  if (button("Frame tile", false, -1)) {
    uv.zoom = 1;
    uv.offset = {};
  }
}
uint32_t uvHeat(int i) {
  auto &q = G.m[i];
  if (!heat)
    return 0;
  if (heat == 1)
    return clashes.count(i) ? rgba(255, 45, 25, 180) : 0;
  double ratio =
      sqrt(surface(q, true) * A.w * A.h / max(1e-15, surface(q, false))) /
      uv.units / max(.01f, uv.target);
  if (heat == 3) {
    double lo = 1e30, hi = 0;
    for (int j = 0; j < 4; j++) {
      V v = q[j] - q[(j + 1) % 4];
      if (v.dot(v) < 1e-16)
        continue;
      double n = hypot(v.u * A.w, v.v * A.h) / sqrt(v.dot(v));
      lo = min(lo, n);
      hi = max(hi, n);
    }
    ratio = surface(q, true) < 1e-14 ? 4 : hi / max(lo, 1e-10);
  }
  double k = clamp(log2(max(ratio, 1e-10)), -1., 1.);
  return rgba(30 + 220 * max(0., k), 220 * (1 - abs(k)), 30 + 220 * max(0., -k),
              166);
}
