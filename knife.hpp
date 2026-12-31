#pragma once
// Screen-space cutting is kept in the orthographic modeling workspace.
// Relate each inserted point to its source surface for UV interpolation.
bool insertPoint(Viewer &v, P p, bool through) {
  Mesh next;
  bool changed = false;
  int sample = (p.x >= 0 && p.x < v.w && p.y >= 0 && p.y < v.h)
                   ? v.hits[int(p.y) * v.w + int(p.x)]
                   : -1;
  for (int i = 0; i < int(v.m.size()); i++) {
    auto &q = v.m[i];
    int n = (q[2] - q[3]).dot(q[2] - q[3]) < 1e-18 ? 3 : 4;
    bool found = false;
    V center;
    if (through || i == sample) {
      for (int j = 1; j < n - 1; j++) {
        P a = projected(v, q[0]), b = projected(v, q[j]),
          c = projected(v, q[j + 1]);
        if (!inside(p, a, b, c))
          continue;
        float det = cross2(b - a, c - a);
        auto u = cross2(p - a, c - a) / det, z = cross2(b - a, p - a) / det;
        center = q[0] * (1 - u - z) + q[j] * u + q[j + 1] * z;
        found = true;
        break;
      }
      for (int j = 0; j < n && found; j++)
        if (edgeDist(p, projected(v, q[j]), projected(v, q[(j + 1) % n])) < .04)
          found = false;
    }
    if (!found) {
      next.push_back(q);
      continue;
    }
    for (int j = 0; j < n; j++)
      next.push_back({q[j], q[(j + 1) % n], center, center});
    changed = true;
  }
  if (!changed || next.size() > 32768)
    return false;
  v.m = move(next);
  return true;
}
struct KnifePath {
  float step = 15, radius = 10;
  array<double, 768> data{};
  unsigned count = 0;
  bool angle = false, measure = false, xray = false;
  int axis = 0;
  P cursor;
  P at(int i) const { return P(data[3 * i], data[3 * i + 1]); }
  bool stopped(int i) const { return data[3 * i + 2] != 0; }
  void event(int op, P p = {}) {
    count = knife_event(data.data(), data.size(), count, op, p.x, p.y);
    cutting = count > 0;
  }
  P snap(P p) {
    auto &io = I::GetIO();
    P best = p;
    float score = radius * radius;
    if (!io.KeyCtrl) {
      for (auto &q : G.m)
        for (int j = 0; j < 4; j++) {
          V v = q[j], w = q[(j + 1) % 4];
          P a = projected(G, v), b = projected(G, w);
          P d = b - a;
          if (dot2(d, d) < .01)
            continue;
          float u = clamp(dot2(p - a, d) / dot2(d, d), 0.f, 1.f);
          if (io.KeyShift) {
            if (dist2(p, a + d * u) > radius * radius)
              continue;
            u = .5f;
          } else if (dist2(a, p) < .64 * radius * radius)
            u = 0;
          else if (dist2(b, p) < .64 * radius * radius)
            u = 1;
          auto h = a + d * u;
          float cost = io.KeyShift
                           ? dist2(p, a + d * clamp(dot2(p - a, d) / dot2(d, d),
                                                    0.f, 1.f))
                           : dist2(h, p) * ((u == 0 || u == 1) ? .04f : 1.f);
          if (cost >= score)
            continue;
          if (!cutAll && !xray && h.x >= 0 && h.x < G.w && h.y >= 0 &&
              h.y < G.h &&
              G.z[int(h.y) * G.w + int(h.x)] >
                  G.spin(v + (w - v) * u).z * min(G.w, G.h) * G.zoom + 2)
            continue;
          best = h;
          score = cost;
        }
    }
    if (count && !stopped(count - 1) && (angle || axis)) {
      P a = at(count - 1), d = best - a;
      if (axis) {
        V n =
            G.spin(V{double(axis == 1), double(axis == 2), double(axis == 3)});
        P e(n.x, -n.y);
        best = a + e * (dot2(d, e) / max(.00001f, dot2(e, e)));
      } else {
        float t = round(atan2(d.y, d.x) * 180 / (PI * step)) * PI * step / 180;
        best = a + P(cos(t), sin(t)) * sqrt(dot2(d, d));
      }
    }
    return best;
  }
  void commit() {
    Viewer temp;
    temp.m = G.m;
    temp.shape = G.shape;
    temp.yaw = G.yaw;
    temp.pitch = G.pitch;
    temp.panX = G.panX;
    temp.panY = G.panY;
    temp.zoom = G.zoom;
    temp.wire = false;
    // Overlay coordinates include pan. Disable wire only, keeping projection.
    auto rebuild = [&]() { temp.draw(G.w, G.h, atlas, iw, ih, 0, -1, true); };
    int edits = 0;
    for (unsigned k = 1; k < count; k++) {
      if (stopped(k - 1) || dist2(at(k - 1), at(k)) < 1)
        continue;
      rebuild();
      bool inserted = insertPoint(temp, at(k - 1), cutAll);
      if (inserted)
        rebuild();
      bool last = insertPoint(temp, at(k), cutAll);
      if (last)
        rebuild();
      int splits = knife(temp, at(k - 1), at(k), cutAll);
      if (splits || inserted || last)
        edits++;
      temp.past.clear();
    }
    if (edits) {
      G.save();
      G.m = move(temp.m);
      G.wire = true;
      uv.clear();
    }
    status = edits ? to_string(edits) + " knife segments applied"
                   : "No surface crossed";
    event(5);
  }
  void input(P p, bool hover, bool active) {
    auto &io = I::GetIO();
    if (io.WantTextInput || !editing.empty() || listKeys ||
        I::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId))
      return;
    if (!cutting && !hover)
      return;
    if (I::IsKeyPressed(ImGuiKey_Escape)) {
      event(5);
      status = "Knife cancelled";
      return;
    }
    if (io.KeyCtrl && I::IsKeyPressed(ImGuiKey_Z) && cutting)
      event(2);
    if (!io.KeyCtrl) {
      if (I::IsKeyPressed(ImGuiKey_C, false))
        cutAll = !cutAll;
      if (I::IsKeyPressed(ImGuiKey_A, false)) {
        angle = !angle;
        axis = 0;
      }
      if (I::IsKeyPressed(ImGuiKey_S, false))
        measure = !measure;
      if (I::IsKeyPressed(ImGuiKey_V, false))
        xray = !xray;
      for (int i = 1; i <= 3; i++)
        if (I::IsKeyPressed(ImGuiKey(ImGuiKey_X + i - 1), false)) {
          axis = axis == i ? 0 : i;
          angle = false;
        }
    }
    cursor = snap(p);
    if (hover && I::IsMouseClicked(0)) {
      event(1, cursor);
      if (I::IsMouseDoubleClicked(0))
        event(4);
    }
    if (cutting && I::IsMouseReleased(0) &&
        I::GetMouseDragDelta(0, 0).x * I::GetMouseDragDelta(0, 0).x +
                I::GetMouseDragDelta(0, 0).y * I::GetMouseDragDelta(0, 0).y >
            36 &&
        hover)
      event(1, cursor);
    if (hover && I::IsMouseClicked(1))
      event(3);
    if (cutting && (I::IsKeyPressed(ImGuiKey_Enter) ||
                    I::IsKeyPressed(ImGuiKey_KeypadEnter) ||
                    I::IsKeyPressed(ImGuiKey_Space)))
      commit();
  }
  void draw(ImDrawList *d, P p, bool hover) {
    for (unsigned i = 0; i < count; i++) {
      if (i && !stopped(i - 1))
        d->AddLine(p + at(i - 1), p + at(i), amber, 2);
      d->AddCircleFilled(p + at(i), 4, amber);
    }
    if (hover) {
      if (count && !stopped(count - 1)) {
        P a = at(count - 1);
        d->AddLine(p + a, p + cursor, amber, 1.7);
        if (measure) {
          char buf[96];
          snprintf(buf, sizeof buf, "%.1f px   %.1f deg",
                   sqrt(dist2(cursor, a)),
                   atan2(a.y - cursor.y, cursor.x - a.x) * 180 / PI);
          d->AddText(p + cursor + P(12, 8), textCol, buf);
        }
      }
      d->AddCircle(p + cursor, 6, rgba(115, 255, 168), 16, 2);
    }
    if (count) {
      string note = string("Enter  Apply     Esc  Cancel     RMB  New path") +
                    (cutAll ? "    THROUGH" : "") +
                    (angle ? "    Angle snap" : "") +
                    (axis ? string("    ") + char('X' + axis - 1) : "") +
                    (xray ? "    X-RAY SNAP" : "");
      d->AddText(p + P(12, G.h - 33), amber, note.c_str());
    }
  }
} blade;
