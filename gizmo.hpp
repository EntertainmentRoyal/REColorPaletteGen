struct UVControls {
  bool angles = false, vertices = false;
  float increment = 15;
  int source = -1, handle = -1;
  float totalAngle = 0, previous = 0;
  float degrees(float angle) const {
    return angles ? round(angle / increment) * increment : angle;
  }
  int pick(P mouse, P pivot, bool hover, ImDrawList *d) {
    P v = mouse - pivot;
    float r = sqrt(dot2(v, v));
    int hot = -1;
    auto edge = rgba(17, 18, 21, 235);
    if (uv.tool == 1) {
      if (hover && abs(r - 52) < 11)
        hot = 3;
      d->AddCircle(pivot, 52, edge, 96, 7);
      d->AddCircle(pivot, 52,
                   hot == 3 || uv.dragging ? amber : rgba(250, 202, 83), 96,
                   3.5);
      float interval = angles ? increment : 30;
      for (float a = 0; a < 359.99f; a += max(5.f, interval)) {
        P n(cos(a * PI / 180), sin(a * PI / 180));
        d->AddLine(pivot + n * 46, pivot + n * 53, edge, 3);
        d->AddLine(pivot + n * 46, pivot + n * 53, textCol, 1.5);
      }
      if (uv.dragging) {
        P a = uv.start - pivot;
        d->AddLine(pivot, uv.start, textCol, 1.5);
        d->AddLine(pivot, mouse, amber, 2);
      } else if (hot == 3)
        d->AddCircleFilled(mouse, 5, amber);
    } else {
      if (hover && abs(v.x) <= 12 && abs(v.y) <= 12)
        hot = 0;
      for (int a = 1; a <= 2; a++) {
        P dir = a == 1 ? P(1, 0) : P(0, -1), tip = pivot + dir * 67,
          side = P(dir.y, -dir.x) * 7;
        if (hover && hot != 0 && edgeDist(mouse, pivot + dir * 14, tip) < 115)
          hot = a;
        auto col = hot == a || axisUV == a ? amber
                   : a == 1                ? rgba(255, 84, 73)
                                           : rgba(97, 238, 148);
        d->AddLine(pivot, tip, edge, 7);
        d->AddLine(pivot, tip, col, 3.5);
        if (uv.tool == 2) {
          d->AddRectFilled(tip - P(8, 8), tip + P(8, 8), edge, 2);
          d->AddRectFilled(tip - P(6, 6), tip + P(6, 6), col, 1);
        } else {
          d->AddTriangleFilled(tip + dir * 10, tip - dir * 6 + side,
                               tip - dir * 6 - side, edge);
          d->AddTriangleFilled(tip + dir * 7, tip - dir * 5 + side * .8f,
                               tip - dir * 5 - side * .8f, col);
        }
        d->AddText(tip + (a == 1 ? P(-5, -28) : P(11, -10)), col,
                   a == 1 ? "U" : "V");
      }
    }
    d->AddRectFilled(pivot - P(9, 9), pivot + P(9, 9), edge, 3);
    d->AddRect(pivot - P(7, 7), pivot + P(7, 7), hot == 0 ? amber : textCol, 2,
               0, 2);
    d->AddCircleFilled(pivot, 3, amber);
    if (hot >= 0)
      I::SetMouseCursor(hot == 1   ? ImGuiMouseCursor_ResizeEW
                        : hot == 2 ? ImGuiMouseCursor_ResizeNS
                                   : ImGuiMouseCursor_ResizeAll);
    return hot;
  }
  void start(P mouse, P base, P dims, int hot) {
    handle = hot;
    source = -1;
    totalAngle = 0;
    P pivot = base + uv.origin * dims;
    previous = atan2(mouse.y - pivot.y, mouse.x - pivot.x);
    float best = 1e30;
    for (int k : uv.sel) {
      auto v = corner(G.m, k);
      float ds = dist2(mouse, base + P(v.u, v.v) * dims);
      if (ds < best) {
        source = k;
        best = ds;
      }
    }
  }
  bool align(P &delta, int axis, P dims, P &target) {
    if (!vertices || source < 0 || uv.tool != 0)
      return false;
    auto v = corner(uv.original, source);
    P src = P(v.u, v.v) * dims;
    float best = 12 * 12;
    bool found = false;
    for (int k = 0; k < int(G.m.size() * 4); k++)
      if (!uv.sel.count(k)) {
        auto t = corner(G.m, k);
        P end = P(t.u, t.v) * dims;
        float ds = dist2(end, src + delta);
        if (ds < best) {
          target = end;
          found = true;
          best = ds;
        }
      }
    if (found) {
      delta = target - src;
      if (axis == 1)
        delta.y = 0;
      if (axis == 2)
        delta.x = 0;
    }
    return found;
  }
  void drag(P mouse, P base, P dims, ImDrawList *d) {
    P delta = mouse - uv.start;
    int axis = uv.tool == 1 ? 0 : axisUV;
    if (!axis && I::GetIO().KeyShift && uv.tool != 1)
      axis = abs(delta.x) > abs(delta.y) ? 1 : 2;
    if (axis == 1)
      delta.y = 0;
    if (axis == 2)
      delta.x = 0;
    float scale = 1, rotation = 0;
    P pivot = base + uv.origin * dims;
    char label[100];
    P target;
    bool snapped = align(delta, axis, dims, target);
    if (uv.tool == 1) {
      P dir = mouse - pivot;
      float angle = atan2(dir.y, dir.x);
      if (dot2(uv.start - pivot, uv.start - pivot) < 36)
        totalAngle = delta.x * .6;
      else if (dot2(dir, dir) > 4)
        totalAngle -= remainder(angle - previous, 2 * PI) * 180 / PI;
      previous = angle;
      rotation = degrees(totalAngle);
      snprintf(label, sizeof label, "%.2f deg%s", rotation,
               angles ? "   SNAP" : "");
    } else if (uv.tool == 2) {
      float distance = axis == 1 ? delta.x : -delta.y;
      if (handle == 1 || handle == 2)
        scale = clamp(1 + distance / 67.f, .005f, 100.f);
      else
        scale = clamp(expf(distance * .01f), .005f, 100.f);
      snprintf(label, sizeof label, "%.2f %%", scale * 100);
    } else {
      snprintf(label, sizeof label, "U %.1f   V %.1f px%s",
               delta.x * A.w / dims.x, -delta.y * A.h / dims.y,
               snapped ? "   SNAP" : "");
      if (snapped) {
        d->AddCircle(base + target, 10, rgba(79, 255, 232), 24, 3);
        d->AddCircleFilled(base + target, 4, textCol);
      }
    }
    bool old = uv.snap;
    if (snapped)
      uv.snap = false;
    uv.transform(uv.original, uv.tool == 0 ? delta / dims : P(),
                 axis == 2 ? 1 : scale, axis == 1 ? 1 : scale, rotation);
    uv.snap = old;
    if (axis)
      for (auto k : uv.sel) {
        auto &v = corner(G.m, k);
        auto o = corner(uv.original, k);
        if (axis == 1)
          v.v = o.v;
        else
          v.u = o.u;
      }
    P t = mouse + P(15, 14);
    d->AddRectFilled(t - P(5, 3), t + I::CalcTextSize(label) + P(5, 3),
                     rgba(15, 15, 17, 238), 3);
    d->AddText(t, amber, label);
  }
} controls;
