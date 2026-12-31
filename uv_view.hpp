int axisUV = 0;
#include "gizmo.hpp"
void applyConstrained(P offset, double scale) {
  if (uv.sel.empty())
    uv.all();
  G.save();
  uv.origin = uv.center();
  if (axisUV == 1)
    offset.y = 0;
  if (axisUV == 2)
    offset.x = 0;
  uv.transform(G.past.back(), offset, axisUV == 2 ? 1 : scale,
               axisUV == 1 ? 1 : scale, 0);
  for (int k : uv.sel) {
    auto &v = corner(G.m, k);
    auto &old = corner(G.past.back(), k);
    if (axisUV == 1)
      v.v = old.v;
    if (axisUV == 2)
      v.u = old.u;
  }
}

#pragma once
Texture checkerTexture;
void objFile(bool save, string path = {}) {
  try {
    if (!path.empty()) {
    } else if (save)
      path = pfd::save_file("Save mesh", "Royal.obj", {"Wavefront", "*.obj"})
                 .result();
    else {
      auto list = pfd::open_file("Import mesh", "",
                                 {"Static mesh", "*.obj *.fbx *.gltf *.glb"})
                      .result();
      if (!list.empty())
        path = list.front();
    }
    if (path.empty())
      return;
    auto ext = fs::u8path(path).extension().string();
    for (auto &c : ext)
      c = tolower((unsigned char)c);
    if (!save && ext != ".obj") {
      auto parts = loadParts(path);
      if (parts.size() + book.parts.size() > 128)
        throw runtime_error("Maximum 128 parts");
      int start = book.parts.size();
      book.parts.insert(book.parts.end(), make_move_iterator(parts.begin()),
                        make_move_iterator(parts.end()));
      selectPart(start);
      G.tri = false;
      allParts = false;
      status = "Imported " + to_string(parts.size()) +
               " slots. Open Objects and slots to switch.";
      return;
    }
    if (save) {
      ofstream o(fs::u8path(path));
      o << setprecision(11);
      map<PointKey, int> ps, ts;
      int i = 0, j = 0;
      for (auto &q : G.m)
        for (auto v : q) {
          if (ps.emplace(identity(v, false), i + 1).second) {
            o << "v " << v.x << " " << v.y << " " << v.z << "\n";
            i++;
          }
          if (ts.emplace(identity(v), j + 1).second) {
            o << "vt " << v.u << " " << 1 - v.v << "\n";
            j++;
          }
        }
      for (auto &q : G.m) {
        o << "f";
        for (int l = 0; l < 4; l++) {
          auto &v = q[l];
          if (l && identity(v) == identity(q[l - 1]))
            continue;
          o << " " << ps[identity(v, false)] << "/" << ts[identity(v)];
        }
        o << "\n";
      }
      o.close();
      if (!o)
        throw runtime_error("OBJ write failed");
      status = "OBJ saved";
      return;
    }
    if (fs::file_size(fs::u8path(path)) > 64000000)
      throw runtime_error("OBJ exceeds 64 MB");
    ifstream in(fs::u8path(path));
    string line;
    vector<V> pts, uvs;
    Mesh m;
    auto index = [](int a, int count) { return a < 0 ? count + a : a - 1; };
    while (getline(in, line)) {
      istringstream s(line);
      string kind;
      s >> kind;
      if (kind == "v") {
        V a;
        if (!(s >> a.x >> a.y >> a.z) ||
            max({abs(a.x), abs(a.y), abs(a.z)}) >= 100)
          throw runtime_error("OBJ positions must be within +/-100 units");
        pts.push_back(a);
      }
      if (kind == "vt") {
        V a;
        if (!(s >> a.u >> a.v) || abs(a.u) >= 10 || abs(1 - a.v) >= 10)
          throw runtime_error("Unsupported UV range");
        a.v = 1 - a.v;
        uvs.push_back(a);
      }
      if (kind == "f") {
        vector<V> f;
        string token;
        while (s >> token) {
          if (token[0] == '#')
            break;
          auto slash = token.find('/');
          V a = pts.at(index(stoi(token), pts.size()));
          if (slash != string::npos && slash + 1 < token.size() &&
              token[slash + 1] != '/') {
            auto t = uvs.at(index(stoi(token.substr(slash + 1)), uvs.size()));
            a.u = t.u;
            a.v = t.v;
          }
          f.push_back(a);
        }
        if (f.size() == 4)
          m.push_back({f[0], f[1], f[2], f[3]});
        else
          for (int i = 2; i < int(f.size()); i++)
            m.push_back({f[0], f[i - 1], f[i], f[i]});
        if (m.size() > 32768)
          throw runtime_error("OBJ exceeds 32,768 faces");
      }
    }
    if (m.empty())
      throw runtime_error("No OBJ faces");
    G.save();
    G.m = move(m);
    G.shape = 0;
    uv.clear();
    G.tri = false;
    status = "OBJ loaded. Use Auto seams if there are no UVs.";
  } catch (exception &e) {
    status = e.what();
  }
}
void uvShelf() {
  I::SeparatorText("Component");
  const char *types[] = {"Vertex", "Edge", "Face", "Island"};
  for (int k = 0; k < 4; k++)
    if (button(types[k], uv.mode == k, -1, 31)) {
      uv.mode = k;
      uv.clear();
    }
  I::SeparatorText("Transform");
  const char *names[] = {"Move UV", "Rotate UV", "Scale UV"};
  for (int i = 0; i < 3; i++)
    if (button(names[i], uv.tool == i, -1, 32))
      uv.tool = i;
  const char *axes[] = {"Free", "Horizontal", "Vertical"};
  for (int k = 0; k < 3; k++)
    if (button(axes[k], axisUV == k, -1, 24))
      axisUV = k;
  if (button("Select UVs", false, -1))
    uv.all();
  if (button("Deselect", false, -1))
    uv.clear();
  checkBox("Angle snap", &controls.angles);
  checkBox("Vertex snap", &controls.vertices);
  checkBox("Pixel snap", &uv.snap);
  checkBox("Checker", &uv.checker);
  I::Separator();
  if (button("Load mesh", false, -1))
    objFile(false);
  if (button("Save OBJ", false, -1))
    objFile(true);
  I::TextWrapped("Ctrl adds. Alt removes. Drag empty space for a box.");
}
void uvPanel() {
  I::PushItemWidth(-100);
  if (testing && frame == 37)
    I::GetStateStorage()->SetBool(I::GetID("UV analysis"), true);
  inspectTools();
  assignment();
  if (fold("Texel density")) {
    double td = uv.density();
    I::TextColored({1, .69, .22, 1}, "%.2f px/m   |   %.2f px/cm", td,
                   td * .01);
    I::Text("%d x %d   /   %zu faces", A.w, A.h, uv.faces().size());
    if (widget("Meters/unit", [] {
          return I::InputFloat("Meters/unit", &uv.units, 0, 0, "%.4f");
        }))
      uv.units = clamp(uv.units, .0001f, 1000.f);
    if (widget("Target px/m", [] {
          return I::InputFloat("Target px/m", &uv.target, 0, 0, "%.2f");
        }))
      uv.target = clamp(uv.target, .01f, 1.e6f);
    if (button("Measure"))
      uv.target = td;
    same();
    if (button("Apply density", true))
      status = uv.setDensity() ? "Target density applied"
                               : "UVs collapsed or target exceeds bounds";
    I::TextWrapped("Uses complete selected faces, or the entire mesh if none "
                   "are selected.");
  }
  if (fold("UV transform")) {
    static float deltaU = 0, deltaV = 0;
    I::InputFloat("U pixels", &deltaU, 0, 0, "%.2f");
    I::InputFloat("V pixels", &deltaV, 0, 0, "%.2f");
    if (button("Move selection", false, -1))
      applyConstrained({clamp(deltaU, -1.e6f, 1.e6f) / A.w,
                        -clamp(deltaV, -1.e6f, 1.e6f) / A.h},
                       1);
    slideF("Snap degrees", &controls.increment, 1.f, 90.f, "%.1f");
    slideF("Rotation", &uv.angle, -180.f, 180.f);
    if (button("Rotate selection", false, -1))
      uv.apply(1, 1, controls.degrees(uv.angle));
    slideF("Scale factor", &uv.scale, .05f, 5.f);
    if (button("Scale selection", false, -1))
      applyConstrained({}, uv.scale);
    if (button("Mirror U"))
      uv.apply(-1, 1, 0);
    same();
    if (button("Mirror V"))
      uv.apply(1, -1, 0);
    if (button("Weld"))
      uv.weld();
    same();
    if (button("Relax"))
      uv.relax();
  }
  if (fold("Unwrap and pack")) {
    if (button("Planar X"))
      uv.project(2);
    same();
    if (button("Planar Y"))
      uv.project(1);
    same();
    if (button("Planar Z"))
      uv.project(0);
    if (button("Cylindrical", false, 130))
      uv.project(4);
    same();
    if (button("Spherical", false, 130))
      uv.project(5);
    if (button("Box  3 x 2", false, 130))
      uv.project(6);
    same();
    if (button("From view", false, 130))
      uv.project(7);
    slideF("Gap px", &uv.padding, 0.f, 32.f);
    if (button("Auto seams")) {
      uv.project(3);
      uv.pack();
    }
    same();
    if (button("Pack islands"))
      uv.pack();
    I::TextWrapped("Auto seams uses dominant-axis box projection. Packing "
                   "changes texel density.");
  }
  if (fold("UV inspection")) {
    int count = 0;
    for (auto &q : G.m)
      for (auto v : q)
        if (v.u < 0 || v.u > 1 || v.v < 0 || v.v > 1)
          count++;
    I::Text("%d corners outside tile 0-1", count);
    if (button("Select outside", false, -1)) {
      uv.clear();
      for (int k = 0; k < int(G.m.size() * 4); k++) {
        auto &v = corner(G.m, k);
        if (v.u < 0 || v.v < 0 || v.u > 1 || v.v > 1)
          uv.sel.insert(k);
      }
    }
  }
  I::PopItemWidth();
}
void orbitWorld(P delta, bool slow) {
  float speed = slow ? .0018f : .009f;
  G.yaw = remainder(G.yaw + delta.x * speed, float(2 * PI));
  G.pitch = clamp(G.pitch + delta.y * speed, float(-PI * .5), float(PI * .5));
}
void navigate3(bool hover, bool active) {
  auto &io = I::GetIO();
  float fine = io.KeyShift ? .2f : 1.f;
  if (hover && I::IsMouseDoubleClicked(2)) {
    G.zoom = .264f;
    G.panX = G.panY = 0;
    return;
  }
  if (hover && io.MouseWheel != 0) {
    auto offset =
        io.MousePos - (I::GetItemRectMin() + I::GetItemRectMax()) * .5f;
    float old = G.zoom;
    G.zoom = clamp(G.zoom * powf(1.12f, io.MouseWheel * fine), .05f, 1.5f);
    G.panX = offset.x - (offset.x - G.panX) * G.zoom / old;
    G.panY = offset.y - (offset.y - G.panY) * G.zoom / old;
  }
  if (active && io.MouseDown[2]) {
    if (io.KeyAlt && io.KeyCtrl)
      G.zoom =
          clamp(G.zoom * expf(-io.MouseDelta.y * .012f * fine), .05f, 1.5f);
    else if (io.KeyAlt)
      orbitWorld(io.MouseDelta, io.KeyShift);
    else {
      G.panX -= io.MouseDelta.x * fine;
      G.panY -= io.MouseDelta.y * fine;
    }
  }
}
void uvCanvas() {
  auto d = I::GetWindowDrawList();
  auto &io = I::GetIO();
  auto pos = I::GetCursorScreenPos(), s = I::GetContentRegionAvail();
  float w = max(100.f, s.x * .64f), h = max(100.f, s.y),
        rw = max(50.f, s.x - w - 6);
  P point = io.MousePos;
  static Image checker;
  if (checker.empty()) {
    checker.resize(512 * 512);
    for (int y = 0; y < 512; y++)
      for (int x = 0; x < 512; x++)
        checker[y * 512 + x] =
            ((x / 32 + y / 32) % 2) ? rgba(195, 195, 191) : rgba(85, 84, 82);
    checkerTexture.update(checker, 512, 512);
  }
  I::InvisibleButton("UVs", {w, h},
                     ImGuiButtonFlags_MouseButtonLeft |
                         ImGuiButtonFlags_MouseButtonMiddle);
  bool hover = I::IsItemHovered();
  if (hover)
    uv.zoom = clamp(uv.zoom * powf(1.13f, io.MouseWheel), .06f, 128.f);
  if (I::IsItemActive() && io.MouseDown[2]) {
    if (io.KeyAlt && io.KeyCtrl)
      uv.zoom = clamp(uv.zoom * expf(-io.MouseDelta.y * .01f), .06f, 128.f);
    else
      uv.offset += io.MouseDelta;
  }
  float z = max(.00001f, min((w - 35) / A.w, (h - 48) / A.h) * uv.zoom);
  P dims = P(A.w, A.h) * z, base = pos + (P(w, h) - dims) * .5f + uv.offset;
  P tileShift((tileNumber - 1001) % 10, -((tileNumber - 1001) / 10));
  base -= tileShift * dims;
  auto xy = [&](V a) { return base + P(a.u, a.v) * dims; };
  d->PushClipRect(pos, pos + P(w, h), true);
  d->AddRectFilled(pos, pos + P(w, h), rgba(24, 24, 26));
  for (int i = -8; i <= 8; i++) {
    auto l = base + P(i * dims.x, i * dims.y);
    d->AddLine({l.x, pos.y}, {l.x, pos.y + h}, rgba(62, 62, 64));
    d->AddLine({pos.x, l.y}, {pos.x + w, l.y}, rgba(62, 62, 64));
  }
  auto originTile = base + tileShift * dims;
  d->AddImage(uv.checker ? checkerTexture.id() : atlasTex.id(), originTile,
              originTile + dims, {0, 0}, {1, 1}, rgba(182, 182, 190));
  d->AddRect(originTile, originTile + dims, textCol);
  d->AddText(originTile + P(4, 4), textCol, to_string(tileNumber).c_str());
  int hit = -1;
  float best = 100;
  for (int i = 0; i < int(G.m.size()); i++) {
    P pts[4];
    for (int k = 0; k < 4; k++)
      pts[k] = xy(G.m[i][k]);
    if (auto col = uvHeat(i)) {
      d->AddTriangleFilled(pts[0], pts[1], pts[2], col);
      d->AddTriangleFilled(pts[0], pts[2], pts[3], col);
    }
    if (uv.mode >= 2 && (inside(point, pts[0], pts[1], pts[2]) ||
                         inside(point, pts[0], pts[2], pts[3])))
      hit = i * 4;
    for (int j = 0; j < 4; j++) {
      P p = pts[j], q = pts[(j + 1) % 4];
      int k = i * 4 + j;
      bool sel = uv.sel.count(k);
      if (uv.mode < 2) {
        float ds = uv.mode == 0 ? dist2(p, point) : edgeDist(point, p, q);
        if (ds < best) {
          hit = k;
          best = ds;
        }
      }
      d->AddLine(p, q,
                 sel && uv.sel.count(i * 4 + (j + 1) % 4)
                     ? amber
                     : rgba(241, 243, 244, 195),
                 sel ? 2 : 1);
      if (uv.mode == 0 || sel)
        d->AddCircleFilled(p, sel ? 3 : 2, sel ? amber : textCol, 6);
    }
  }
  int hotHandle =
      uv.sel.empty()
          ? -1
          : controls.pick(point, base + uv.center() * dims, hover, d);
  if (hotHandle >= 0 && I::IsMouseClicked(0) && !io.KeyAlt && !io.KeyCtrl) {
    if (hotHandle <= 2)
      axisUV = hotHandle;
    hit = *uv.sel.begin();
  }
  if (hover && I::IsMouseClicked(0)) {
    uv.start = point;
    if (hit < 0) {
      uv.marquee = true;
      if (!io.KeyCtrl && !io.KeyAlt)
        uv.sel.clear();
    } else {
      if (!uv.sel.count(hit) || io.KeyAlt)
        uv.pick(hit, io.KeyCtrl, io.KeyAlt);
      if (!io.KeyAlt) {
        uv.dragging = true;
        uv.original = G.m;
        uv.origin = uv.center();
        controls.start(point, base, dims, hotHandle);
      }
    }
  }
  bool cancel = I::IsKeyPressed(ImGuiKey_Escape);
  if (uv.marquee) {
    d->AddRect(uv.start, point, amber);
    if (!io.MouseDown[0] && !cancel) {
      for (int k = 0; k < int(G.m.size() * 4); k++) {
        auto a = xy(corner(G.m, k));
        if ((a.x - point.x) * (a.x - uv.start.x) <= 0 &&
            (a.y - point.y) * (a.y - uv.start.y) <= 0) {
          if (io.KeyAlt)
            uv.sel.erase(k);
          else
            uv.sel.insert(k);
        }
      }
      if (uv.mode >= 2)
        uv.expand(uv.mode == 3);
      uv.marquee = false;
    }
  }
  if (uv.dragging) {
    controls.drag(point, base, dims, d);
    if (cancel || !io.MouseDown[0]) {
      if (cancel || dist2(point, uv.start) < 1)
        G.m = uv.original;
      else {
        swap(G.m, uv.original);
        G.save();
        swap(G.m, uv.original);
      }
      uv.original.clear();
      uv.dragging = false;
    }
  }
  if (cancel)
    uv.marquee = false;
  d->AddText(pos + P(9, 8), textCol, "EDIT UVs   /   TILE 1001");
  d->PopClipRect();
  same();
  P right = I::GetCursorScreenPos();
  I::InvisibleButton("Model", {rw, h},
                     ImGuiButtonFlags_MouseButtonLeft |
                         ImGuiButtonFlags_MouseButtonMiddle);
  bool hot = I::IsItemHovered();
  navigate3(hot, I::IsItemActive());
  int mat = G.material;
  bool tr = G.tri;
  G.material = 1;
  G.tri = false;
  G.draw(int(rw), int(h), uv.checker ? checker : atlas, uv.checker ? 512 : iw,
         uv.checker ? 512 : ih, 0, -1);
  G.material = mat;
  G.tri = tr;
  auto fs = uv.faces(false);
  for (int i = 0; i < int(G.img.size()); i++)
    if (fs.count(G.hits[i]))
      G.img[i] = ((G.img[i] >> 1) & 0x007f7f7f) + rgba(125, 72, 12);
  viewTex.update(G.img, G.w, G.h);
  d->AddImage(viewTex.id(), right, right + P(rw, h));
  d->AddText(right + P(8, 8), textCol, "LINKED MODEL");
  if (hot && I::IsMouseClicked(0)) {
    int k = clamp(int(point.y - right.y), 0, G.h - 1) * G.w +
            clamp(int(point.x - right.x), 0, G.w - 1);
    int face = G.hits[k];
    if (face >= 0)
      uv.pick(4 * face, io.KeyCtrl, io.KeyAlt);
  }
}
