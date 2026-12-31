void switchSheet(int k) {
  if (k == book.page)
    return;
  book.sheets.at(book.page) = move(A);
  book.page = k;
  A = move(book.sheets.at(k));
  prior.clear();
  later.clear();
  choose(0);
  redraw = true;
  status = book.names[k] + "  /  Active atlas";
}
void sheetPanel() {
  if (!fold("Atlas sheets", false))
    return;
  if (I::BeginCombo("Sheet", book.names[book.page].c_str())) {
    for (int i = 0; i < int(book.names.size()); i++) {
      I::PushID(i);
      if (I::Selectable(book.names[i].c_str(), i == book.page))
        switchSheet(i);
      I::PopID();
    }
    I::EndCombo();
  }
  char title[80];
  snprintf(title, sizeof title, "%s", book.names[book.page].c_str());
  if (I::InputText("Name", title, sizeof title))
    book.names[book.page] = title;
  I::BeginDisabled(book.sheets.size() >= 32);
  bool add = button("+ New");
  same();
  bool dup = button("Duplicate");
  if (add || dup) {
    book.sheets.push_back(add ? Atlas{} : A);
    book.names.push_back("Sheet " + to_string(book.sheets.size()));
    switchSheet(book.sheets.size() - 1);
  }
  I::EndDisabled();
  same();
  if (button("Delete") && book.sheets.size() > 1)
    I::OpenPopup("Delete sheet?");
  if (I::BeginPopup("Delete sheet?")) {
    I::TextUnformatted("Delete active sheet permanently?");
    if (I::Button("Delete sheet")) {
      int k = book.page;
      switchSheet(k ? k - 1 : 1);
      book.names.erase(book.names.begin() + k);
      book.sheets.erase(book.sheets.begin() + k);
      if (book.page > k)
        --book.page;
      I::CloseCurrentPopup();
    }
    same();
    if (I::Button("Cancel"))
      I::CloseCurrentPopup();
    I::EndPopup();
  }
  if (button("Export sheets as UDIM PNG", false, -1)) {
    try {
      auto path =
          pfd::select_folder(
              "Choose destination for Royal.1001.png and following tiles")
              .result();
      if (!path.empty()) {
        auto name = [&](int k) {
          return fs::u8path(path) / ("Royal." + to_string(1001 + k) + ".png");
        };
        for (int i = 0; i < int(book.sheets.size()); i++)
          if (fs::exists(name(i)))
            throw runtime_error("Existing tiles found. Choose another folder.");
        for (int i = 0; i < int(book.sheets.size()); i++)
          saveFile(name(i).u8string(), 0, i == book.page ? A : book.sheets[i],
                   G, 0);
        status = to_string(book.sheets.size()) + " tiles written";
      }
    } catch (exception &e) {
      status = e.what();
    }
  }
  I::TextWrapped("Projects store all sheets. Maps and image export use the "
                 "active sheet. Changing sheets clears atlas undo.");
}
RGB toLab(RGB c) {
  for (auto &x : c)
    x = x <= .04045 ? x / 12.92 : pow((x + .055) / 1.055, 2.4);
  auto [r, g, b] = c;
  float l = cbrtf(.41222147 * r + .53633254 * g + .05144599 * b),
        m = cbrtf(.2119035 * r + .68069955 * g + .10739696 * b),
        s = cbrtf(.08830246 * r + .28171884 * g + .6299787 * b);
  float a = 1.9779985 * l - 2.4285922 * m + .4505937 * s,
        y = .025904 * l + .7827718 * m - .8086758 * s;
  return {.2104543f * l + .7936178f * m - .004072f * s, hypotf(a, y),
          fmodf(atan2f(y, a) * 180 / PI + 360, 360)};
}
RGB fromLab(RGB c) {
  auto [L, C, h] = c;
  float a = C * cos(h * PI / 180), b = C * sin(h * PI / 180);
  auto cube = [](float x) { return x * x * x; };
  float l = cube(L + .39633778 * a + .21580376 * b),
        m = cube(L - .10556135 * a - .06385417 * b),
        s = cube(L - .08948418 * a - 1.29148555 * b);
  RGB out = {4.0767417f * l - 3.3077116f * m + .23096993f * s,
             -1.268438f * l + 2.6097574f * m - .3413194f * s,
             -.004196f * l - .7034186f * m + 1.7076147f * s};
  for (auto &x : out)
    x = clamp(x <= .0031308f ? 12.92f * x : 1.055f * powf(x, 1 / 2.4f) - .055f,
              0.f, 1.f);
  return out;
}
void colorLab(Cell c) {
  if (!fold("Color studio", false))
    return;
  static int space = 0;
  combo("Space", &space, "HSV\0HSL\0OKLCH\0");
  float h, s, v;
  auto a = c.base;
  I::ColorConvertRGBtoHSV(a[0], a[1], a[2], h, s, v);
  h *= 360;
  if (space == 1) {
    float L = v * (1 - s * .5f);
    s = L <= 0 || L >= 1 ? 0 : (v - L) / min(L, 1 - L);
    v = L;
  }
  if (space == 2) {
    auto t = toLab(a);
    v = t[0];
    s = t[1];
    h = t[2];
  }
  bool change = slideF("Hue", &h, 0.f, 360.f);
  change |= slideF(space == 2 ? "Chroma" : "Saturation", &s, 0.f,
                   space == 2 ? .4f : 1.f);
  change |= slideF(space ? "Lightness" : "Value", &v, 0.f, 1.f);
  if (change) {
    if (space == 2)
      a = fromLab({v, s, h});
    else {
      if (space == 1) {
        float L = v;
        v = L + s * min(L, 1 - L);
        s = v == 0 ? 0 : 2 * (1 - L / v);
      }
      I::ColorConvertHSVtoRGB(h / 360, s, v, a[0], a[1], a[2]);
    }
    edit([&](Cell &t) { t.base = a; });
  }
  if (button("Save cell preset") && book.library.size() < 128)
    book.library.push_back(c);
  I::TextWrapped("Project presets include the gradient and modifiers. "
                 "Right-click to remove.");
  int drop = -1;
  for (int i = 0; i < int(book.library.size()); i++) {
    auto v = book.library[i].base;
    if (i % 8)
      same();
    I::PushID(i);
    if (I::ColorButton("##swatch", {v[0], v[1], v[2], 1}, 0, {24, 24}))
      edit([&](Cell &t) {
        t = book.library[i];
        t.lock = false;
      });
    if (I::IsItemClicked(1))
      drop = i;
    I::PopID();
  }
  if (drop >= 0)
    book.library.erase(book.library.begin() + drop);
}
void ramp(Cell c) {
  if (!fold("Gradient stops", false))
    return;
  static int focus = 0;
  int count = c.stops.size();
  focus = clamp(focus, 0, max(count - 1, 0));
  Atlas bar;
  bar.resize(1, 1);
  bar.cells[0] = c;
  auto &p = bar.cells[0];
  p.mode = 5;
  p.angle = 0;
  p.reverse = p.tile = false;
  p.gutter = 0;
  p.curve = 0;
  auto img = bar.render(240, 1);
  auto pos = I::GetCursorScreenPos();
  auto d = I::GetWindowDrawList();
  I::InvisibleButton("##ramp", {240, 38});
  for (int x = 0; x < 240; x++)
    d->AddLine(pos + P(x, 0), pos + P(x, 23), img[x] | 0xff000000);
  float t = clamp((I::GetIO().MousePos.x - pos.x) / 239.f, .001f, .999f);
  if (I::IsItemActivated() && count)
    for (int i = 0; i < count; i++)
      if (abs(c.stops[i].at - t) < abs(c.stops[focus].at - t))
        focus = i;
  if (I::IsItemActive() && count)
    edit(
        [&](Cell &v) {
          if (focus < int(v.stops.size()))
            v.stops[focus].at = t;
        },
        I::IsItemActivated());
  for (int i = 0; i < count; i++) {
    P at = pos + P(239 * c.stops[i].at, 28);
    d->AddCircleFilled(at, 6, i == focus ? amber : textCol);
    auto col = c.stops[i].rgb;
    d->AddCircleFilled(at, 4,
                       I::ColorConvertFloat4ToU32({col[0], col[1], col[2], 1}));
  }
  if (button("+ Stop") && count < 16) {
    float at = .25;
    for (int i = 0; i < count; i++)
      at = fmodf(at + .381966f, 1.f);
    edit([&](Cell &v) {
      if (v.stops.size() < 16)
        v.stops.push_back({at, v.hi});
      if (!v.mode)
        v.mode = 5;
    });
    focus = count;
    return;
  }
  same();
  if (button("Remove") && count) {
    edit([&](Cell &v) {
      if (focus < int(v.stops.size()))
        v.stops.erase(v.stops.begin() + focus);
    });
    return;
  }
  same();
  I::Text("%d / 16", count);
  if (count) {
    auto x = c.stops[focus];
    bool changed = colorEdit("Stop tint", x.rgb.data());
    changed |= slideF("Stop at", &x.at, .001f, .999f);
    if (changed)
      edit([&](Cell &v) {
        if (focus < int(v.stops.size()))
          v.stops[focus] = x;
      });
  }
  I::TextWrapped(
      "Drag handles to reposition. Strip shows the linear ramp before tiling.");
  if (checkBox("Mirror tile", &c.tile))
    edit([&](Cell &v) { v.tile = c.tile; });
  if (slideI("Cell gutter", &c.gutter, -1, 512))
    edit([&](Cell &v) { v.gutter = c.gutter; });
  I::TextDisabled("-1 inherits atlas padding");
}
