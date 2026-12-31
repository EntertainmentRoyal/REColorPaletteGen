bool fitSelection(int index, bool column, bool uniform, int gap) {
  auto faces = uv.faces(false);
  if (faces.empty()) {
    status = "Select faces or an island first.";
    return false;
  }
  auto b = A.rects(A.w, A.h).at(index);
  if (column) {
    b.y = 0;
    b.h = A.h;
  }
  double bounds[] = {double(A.w), double(A.h), double(b.x), double(b.y),
                     double(b.w), double(b.h), double(gap), double(uniform)};
  vector<double> coords;
  for (int f : faces)
    for (auto &v : G.m[f]) {
      coords.push_back(v.u);
      coords.push_back(v.v);
    }
  if (!fit_region(coords.data(), coords.size(), bounds, 8)) {
    status = "Reduce the inset or choose a larger region.";
    return false;
  }
  G.save();
  size_t i = 0;
  for (int f : faces)
    for (auto &v : G.m[f]) {
      v.u = coords[i++];
      v.v = coords[i++];
    }
  uv.expand(false);
  status = "Fitted " + to_string(faces.size()) + " faces to column " +
           to_string(index / A.r + 1) +
           (column ? "" : ", row " + to_string(index % A.r + 1));
  return true;
}
void assignment() {
  static int col = 1, row = 1, gap = 1;
  static bool uniform = true;
  if (fold("Atlas assignment")) {
    if (button("Use atlas selection")) {
      col = anchor / A.r + 1;
      row = anchor % A.r + 1;
    }
    I::InputInt("Column##target", &col);
    I::InputInt("Row##target", &row);
    col = clamp(col, 1, A.n);
    row = clamp(row, 1, A.r);
    int idx = (col - 1) * A.r + row - 1;
    auto b = A.rects(A.w, A.h)[idx];
    I::Image(atlasTex.id(), {74, 36}, {float(b.x) / A.w, float(b.y) / A.h},
             {float(b.x + b.w) / A.w, float(b.y + b.h) / A.h});
    same();
    I::Text("%d x %d px\n%zu faces", b.w, b.h, uv.faces(false).size());
    I::InputInt("Inset (px)", &gap);
    gap = clamp(gap, 0, 4096);
    checkBox("Keep proportions", &uniform);
    if (button("Fit cell", true))
      fitSelection(idx, false, uniform, gap);
    same();
    if (button("Fit column"))
      fitSelection(idx, true, uniform, gap);
  } else {
    int idx = (clamp(col, 1, A.n) - 1) * A.r + clamp(row, 1, A.r) - 1;
    if (fire == qualified("Fit cell"))
      fitSelection(idx, false, uniform, gap);
    if (fire == qualified("Fit column"))
      fitSelection(idx, true, uniform, gap);
  }
}
