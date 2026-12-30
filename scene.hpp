#pragma once
struct Lamp {
  bool enabled;
  float az, el, power;
  float tint[3];
  V dir, half;
  int kind = 0;
  float pos[3] = {1.5, 1.5, 1.5}, range = 12, angle = 55, feather = .35,
        radius = .1, diffuse = 1, specular = 1;
  void prepare() {
    double a = az * PI / 180, b = el * PI / 180;
    dir = {sin(a) * cos(b), sin(b), cos(a) * cos(b)};
    half = (dir + V{0, 0, 1}).unit();
  }
};
struct Dome {
  int w = 0, h = 0;
  string name = "Studio gradient";
  vector<float> data;
  void load(string path) {
    int x, y, c;
    auto raw = readTexture(path, x, y, true);
    auto p = stbi_loadf_from_memory(raw.data(), raw.size(), &x, &y, &c, 3);
    if (!p)
      throw runtime_error("HDR decode failed");
    data.assign(p, p + size_t(x) * y * 3);
    stbi_image_free(p);
    for (float &v : data)
      v = isfinite(v) ? clamp(v, 0.f, 1e5f) : 0;
    w = x;
    h = y;
    name = fs::u8path(path).filename().u8string();
  }
  V lookup(V v, float rotation) const {
    if (!w)
      return V{.15, .18, .23} * (1.1 + .85 * v.y);
    double u = atan2(v.x, v.z) / (2 * PI) + .5 + rotation / 360.;
    int x = clamp(int((u - floor(u)) * w), 0, w - 1),
        y = clamp(int(acos(clamp(v.y, -1., 1.)) * h / PI), 0, h - 1);
    auto p = data.data() + (x + y * w) * 3;
    return {p[0], p[1], p[2]};
  }
} dome;
struct Camera {
  float yaw = -.49, pitch = -.33, fov = 45, distance = 5.2, x = 0, y = 0;
};
struct Stage {
  Camera camera;
  bool fixed = false, inset = true, handles = true;
  float fov = 45, distance = 5.2;
  vector<Lamp> lights = {{true, -42, 38, 1.2, {1, .89, .76}},
                         {true, 55, 14, .54, {.65, .8, 1}},
                         {true, 150, 25, 1.6, {1, .65, .38}}};
  int active = 0, bg = 0, w = 1920, h = 1080, format = 0;
  float exposure = 0, strength = .74, turn = 0, back[3] = {.115, .117, .135};
  float shiftX = 0, shiftY = 0;
  bool shadows = true;
  Image base, mask;
  int tw = 0, th = 0, last = -1;
  double gain = 1;
  int tone(double v) const {
    v = max(0., v * gain);
    return int(255 * sqrt(v / (1 + v)) + .5);
  }
} stage;
struct Basis {
  V eye, right, up, forward;
  double cx, cy, focal;
  Basis(Camera c, int w, int h) {
    double a = c.yaw, b = c.pitch;
    right = {cos(a), 0, sin(a)};
    up = {-sin(a) * sin(b), cos(b), cos(a) * sin(b)};
    forward = up.cross(right);
    eye = forward * (-c.distance);
    cx = w * (.5 + c.x);
    cy = h * (.5 + c.y);
    focal = h * .5 / tan(c.fov * PI / 360);
  }
  double depth(V p) const { return (p - eye).dot(forward); }
  P screen(V p) const {
    V v = p - eye;
    double f = focal / max(.01, depth(p));
    return P(cx + v.dot(right) * f, cy - v.dot(up) * f);
  }
};
Texture cameraThumb;
Camera captureCamera() {
  return {G.yaw,          G.pitch,      stage.fov,
          stage.distance, stage.shiftX, stage.shiftY};
}
void restoreCamera(Camera c) {
  G.yaw = c.yaw;
  G.pitch = c.pitch;
  stage.fov = c.fov;
  stage.distance = c.distance;
  stage.shiftX = c.x;
  stage.shiftY = c.y;
}
V position(const Lamp &l) { return {l.pos[0], l.pos[1], l.pos[2]}; }
void frameStage(int w, int h, bool full, bool thumbnail = false) {
  auto &s = stage;
  auto camera = (thumbnail || s.fixed) ? s.camera : captureCamera();
  Basis basis(camera, w, h);
  auto &b = basis;
  s.gain = exp2(s.exposure);
  int tw = full ? A.w : iw, th = full ? A.h : ih;
  if (s.last != revision || tw != s.tw || th != s.th) {
    s.base = A.render(tw, th);
    s.mask = A.render(tw, th, 5);
    s.last = revision;
    s.tw = tw;
    s.th = th;
  }
  vector<double> triangles, lights;
  auto put = [](vector<double> &a, V p) { a.insert(a.end(), {p.x, p.y, p.z}); };
  vector<double> params;
  for (auto v : {b.eye, b.right, b.up, b.forward})
    put(params, v);
  params.insert(params.end(),
                {b.cx, b.cy, b.focal, double(dome.w), double(dome.h),
                 double(s.turn), double(s.strength), s.gain,
                 double(G.shape == 1 && G.past.empty())});
  for (auto &l : s.lights)
    if (l.enabled) {
      l.prepare();
      lights.push_back(l.kind);
      put(lights, position(l));
      put(lights, l.dir);
      for (float x : l.tint)
        lights.push_back(x * l.power);
      lights.insert(lights.end(),
                    {double(l.range), cos(l.angle * (1 - l.feather) * PI / 360),
                     cos(l.angle * PI / 360), double(l.radius),
                     double(l.diffuse), double(l.specular)});
    }
  double ground = 0;
  for (auto &q : G.m) {
    auto n = normal(q);
    for (auto v : q)
      if (b.depth(v) > .01)
        ground = max(ground, double(b.screen(v).y));
    for (int j = 1; j <= 2; j++) {
      V points[] = {q[0], q[j], q[j + 1]}, poly[6];
      int count = 0;
      for (int k = 0; k < 3; k++) {
        V a = points[k], d = points[(k + 1) % 3];
        double da = b.depth(a) - .01, db = b.depth(d) - .01;
        if (da >= 0)
          poly[count++] = a;
        if ((da >= 0) != (db >= 0))
          poly[count++] = a + (d - a) * (da / (da - db));
      }
      for (int k = 2; k < count; k++) {
        for (auto v : {poly[0], poly[k - 1], poly[k]}) {
          put(triangles, v);
          triangles.insert(triangles.end(), {v.u, v.v});
        }
        put(triangles, n);
      }
    }
  }
  size_t len = w * h;
  vector<uint32_t> ids(len);
  vector<float> depth(len), weights(2 * len);
  G.img.assign(len, 0);
  raster(triangles.data(), triangles.size(), params.data(), params.size(),
         depth.data(), len, ids.data(), len, weights.data(), weights.size(), w,
         h);
  if (blood_last_trap_code())
    throw runtime_error(blood_last_trap_msg());
  shade(triangles.data(), triangles.size(), params.data(), params.size(),
        lights.data(), lights.size(), dome.data.data(), dome.data.size(),
        ids.data(), len, weights.data(), weights.size(), (Byte *)s.base.data(),
        s.base.size() * 4, (Byte *)s.mask.data(), s.mask.size() * 4,
        (Byte *)G.img.data(), len * 4, tw, th);
  if (blood_last_trap_code())
    throw runtime_error(blood_last_trap_msg());
  double radius = max(1., b.focal / camera.distance);
  for (int i = 0; i < w * h; i++) {
    auto &pixel = G.img[i];
    if (s.bg == 2 || (pixel >> 24) == 255)
      continue;
    double y = (i / w - h * .5) / h;
    V ray = b.forward + b.right * ((i % w - b.cx) / b.focal) +
            b.up * ((b.cy - i / w) / b.focal);
    V v = s.bg == 1 ? dome.lookup(ray.unit(), s.turn) * s.strength
                    : V{s.back[0] * s.back[0], s.back[1] * s.back[1],
                        s.back[2] * s.back[2]} *
                          (1.12 - y);
    if (s.shadows && !s.bg) {
      double a = (i % w - b.cx) / radius, z = (i / w - ground) / radius;
      v = v * (1 - .78 * exp(-a * a * .8 - z * z * 38));
    }
    double alpha = (pixel >> 24) / 255.;
    auto mix = [&](int k, double f) {
      return int(s.tone(f) * (1 - alpha) + alpha * ((pixel >> k) & 255));
    };
    pixel = rgba(mix(0, v.x), mix(8, v.y), mix(16, v.z));
  }
}
void saveStage(string path) {
  auto &s = stage;
  if (s.w < 16 || s.h < 16 || s.w > 8192 || s.h > 8192 ||
      int64_t(s.w) * s.h > 16777216)
    throw runtime_error(
        "Render size must be 16 to 8192 per side and at most 16 MP");
  if (s.bg == 2 && s.format == 2)
    throw runtime_error("Transparent output requires PNG or TGA");
  if (path.empty())
    return;
  if (fs::u8path(path).extension().empty())
    path += suffix[s.format];
  frameStage(s.w, s.h, true);
  imageFile(path, s.format, G.img, s.w, s.h);
  status = "Rendered " + path;
}
string encodeRig() {
  ostringstream f;
  f << setprecision(9) << stage.lights.size() << " " << stage.camera.yaw << " "
    << stage.camera.pitch << " " << stage.camera.fov << " "
    << stage.camera.distance << " " << stage.camera.x << " " << stage.camera.y
    << "\n";
  for (auto &l : stage.lights)
    f << l.enabled << " " << l.az << " " << l.el << " " << l.power << " "
      << l.tint[0] << " " << l.tint[1] << " " << l.tint[2] << " " << l.kind
      << " " << l.pos[0] << " " << l.pos[1] << " " << l.pos[2] << " " << l.range
      << " " << l.angle << " " << l.feather << " " << l.radius << " "
      << l.diffuse << " " << l.specular << "\n";
  f << stage.exposure << " " << stage.strength << " " << stage.turn << " "
    << stage.bg << " " << stage.shadows << " " << stage.back[0] << " "
    << stage.back[1] << " " << stage.back[2];
  return f.str();
}
void decodeRig(const string &data) {
  istringstream f(data);
  Stage t;
  auto number = [&](auto &x, double lo, double hi) {
    if (!(f >> x) || !isfinite(double(x)) || x < lo || x > hi)
      throw runtime_error("Save a valid rig first");
  };
  int n;
  number(n, 0, 64);
  t.lights.resize(n);
  number(t.camera.yaw, -1e6, 1e6);
  number(t.camera.pitch, -1e6, 1e6);
  number(t.camera.fov, 15, 110);
  number(t.camera.distance, .09, 300);
  number(t.camera.x, -1e4, 1e4);
  number(t.camera.y, -1e4, 1e4);
  for (auto &l : t.lights) {
    number(l.enabled, 0, 1);
    number(l.az, -180, 180);
    number(l.el, -90, 90);
    number(l.power, 0, 20);
    for (float &x : l.tint)
      number(x, 0, 1);
    number(l.kind, 0, 2);
    for (auto &v : l.pos)
      number(v, -500, 500);
    number(l.range, .09, 100);
    number(l.angle, 1, 175);
    number(l.feather, 0, 1);
    number(l.radius, 0, 3);
    number(l.diffuse, 0, 2);
    number(l.specular, 0, 2);
  }
  number(t.exposure, -6, 6);
  number(t.strength, 0, 5);
  number(t.turn, -180, 180);
  number(t.bg, 0, 2);
  number(t.shadows, 0, 1);
  for (float &x : t.back)
    number(x, 0, 1);
  f >> ws;
  if (!f.eof())
    throw runtime_error("Invalid rig");
  stage.lights = t.lights;
  stage.active = 0;
  stage.camera = t.camera;
  copy_n(t.back, 3, stage.back);
  stage.exposure = t.exposure;
  stage.strength = t.strength;
  stage.turn = t.turn;
  stage.shadows = t.shadows;
  stage.bg = t.bg;
}
void rigProfile(bool save) {
  auto p = fs::u8path(recover + ".rig05");
  if (save) {
    ofstream f(p);
    f << encodeRig();
    f.close();
    if (!f)
      throw runtime_error("Could not save rig");
    status = "Saved lighting setup";
    return;
  }
  ifstream input(p);
  if (!input)
    throw runtime_error("Save a rig first");
  decodeRig(string(istreambuf_iterator<char>(input), {}));
  status = "Rig loaded. HDRI file remains unchanged.";
}
void lightIcon(ImDrawList *d, P p, const Lamp &l, bool selected, float r) {
  auto tint = I::ColorConvertFloat4ToU32(
      C(l.tint[0], l.tint[1], l.tint[2], l.enabled ? 1.f : .35f));
  auto line = selected ? amber : rgba(190, 190, 194);
  auto center = p - P(0, r * .33f);
  d->AddCircleFilled(center, r + 1, rgba(23, 23, 26), 24);
  d->AddCircleFilled(center, r - 1, tint, 24);
  d->AddCircle(center, r, line, 24, 1.5f);
  d->AddRectFilled(p + P(-r * .48f, r * .27f), p + P(r * .48f, r * .87f), tint,
                   2);
  d->AddLine(p + P(-r * .5f, r), p + P(r * .5f, r), line, 2);
  d->AddLine(p + P(-r * .25f, r * 1.34f), p + P(r * .25f, r * 1.34f), line,
             1.5f);
  if (l.enabled) {
    d->AddCircleFilled(center - P(r * .35f, r * .32f), r * .19f,
                       rgba(255, 255, 255, 190));
    for (int i = 0; i < 5; i++) {
      float a = i * PI / 4;
      P v(cos(a), -sin(a));
      d->AddLine(center + v * (r + 2), center + v * (r + 4), tint, 1.6);
    }
  } else
    d->AddLine(p + P(-r, r), p + P(r, -r), line, 2);
}
void renderShelf() {
  I::SeparatorText("Scene");
  if (button("Load OBJ", false, -1))
    objFile(false);
  if (button("Load HDRI", false, -1)) {
    auto paths =
        pfd::open_file("Environment", "", {"Radiance HDR", "*.hdr"}).result();
    if (!paths.empty())
      dome.load(paths[0]);
  }
  if (button("Clear HDRI", false, -1))
    dome = Dome{};
  I::TextWrapped("%s", dome.name.c_str());
  I::SeparatorText("Camera");
  if (button("Fixed camera", stage.fixed, -1))
    stage.fixed = !stage.fixed;
  if (button("Capture view", false, -1)) {
    stage.camera = captureCamera();
    status = "Camera updated";
  }
  if (button("Match camera", false, -1)) {
    restoreCamera(stage.camera);
    stage.fixed = false;
  }
  checkBox("Inset view", &stage.inset);
  I::SeparatorText("Lighting");
  if (button("Add light", false, -1) && stage.lights.size() < 64) {
    Lamp light{true, 0, 0, 1, {1, 1, 1}};
    light.kind = 1;
    stage.lights.push_back(light);
    stage.active = stage.lights.size() - 1;
  }
  if (button("Duplicate light", false, -1) && !stage.lights.empty() &&
      stage.lights.size() < 64) {
    auto copy = stage.lights[stage.active];
    stage.lights.push_back(copy);
    stage.active = stage.lights.size() - 1;
  }
  if (button("Delete light", false, -1) && !stage.lights.empty()) {
    stage.lights.erase(stage.lights.begin() + stage.active);
    stage.active = max(0, stage.active - 1);
  }
  const char *labels[] = {"Light", "Point", "Spot"};
  for (int i = 0; i < int(stage.lights.size()); i++) {
    auto &l = stage.lights[i];
    string text =
        to_string(i + 1) + "   " + labels[l.kind] + (l.enabled ? "" : "  off");
    P pos = I::GetCursorScreenPos();
    if (I::Selectable(("          " + text).c_str(), stage.active == i, 0,
                      P(0, 27)))
      stage.active = i;
    lightIcon(I::GetWindowDrawList(), pos + P(11, 13), l, stage.active == i, 6);
  }
  checkBox("Show handles", &stage.handles);
  if (button("Save rig", false, -1))
    rigProfile(true);
  if (button("Load rig", false, -1))
    rigProfile(false);
  if (button("Reset rig", false, -1)) {
    stage.lights = Stage{}.lights;
    stage.active = 0;
  }
  I::SeparatorText("Free views");
  if (button("Front", false, -1))
    G.pitch = G.yaw = 0;
  if (button("Side", false, -1)) {
    G.pitch = 0;
    G.yaw = -PI / 2;
  }
  if (button("Top view", false, -1)) {
    G.pitch = -PI / 2;
    G.yaw = 0;
  }
  if (button("Three quarter", false, -1)) {
    G.pitch = -.33;
    G.yaw = -.49;
  }
  I::TextWrapped("Orbit with Alt + MMB. Drag MMB to frame. Scroll to zoom.");
}
void renderPanel() {
  auto &s = stage;

  I::PushItemWidth(-92);
  if (fold("Environment", false)) {
    slideF("Rotation HDR", &s.turn, -180.f, 180.f);
    slideF("Intensity", &s.strength, 0.f, 5.f);
    slideF("Exposure", &s.exposure, -6.f, 6.f);
    combo("Backdrop", &s.bg, "Studio\0Environment\0Transparent\0");
    if (!s.bg) {
      colorEdit("Studio tint", s.back);
      checkBox("Soft ground shadow", &s.shadows);
    }
  }
  if (!s.lights.empty() && fold("Selected light")) {
    auto &l = s.lights[s.active];
    checkBox("Light on", &l.enabled);
    combo("Type", &l.kind, "Directional\0Point\0Spot\0");
    colorEdit("Light color", l.tint);
    slideF("Power", &l.power, 0.f, 20.f);
    if (l.kind) {
      I::DragFloat3("Position", l.pos, .03f, -500.f, 500.f, "%.2f");
      slideF("Range", &l.range, .1f, 100.f);
      if (button("Place at eye")) {
        Basis b(s.fixed ? s.camera : captureCamera(), 100, 100);
        l.pos[0] = b.eye.x;
        l.pos[1] = b.eye.y;
        l.pos[2] = b.eye.z;
      }
      same();
      if (button("Aim at origin")) {
        V dir = position(l).unit();
        l.az = atan2(dir.x, dir.z) * 180 / PI;
        l.el = asin(dir.y) * 180 / PI;
      }
    }
    if (l.kind != 1) {
      slideF("Azimuth", &l.az, -180.f, 180.f);
      slideF("Elevation", &l.el, -90.f, 90.f);
    }
    if (l.kind == 2) {
      slideF("Cone", &l.angle, 1.f, 175.f);
      slideF("Feather", &l.feather, 0.f, 1.f);
    }
    slideF("Size", &l.radius, 0.f, 3.f);
    slideF("Diffuse", &l.diffuse, 0.f, 2.f);
    slideF("Specular", &l.specular, 0.f, 2.f);
  }
  if (fold("Camera lens")) {
    slideF("FOV", s.fixed ? &s.camera.fov : &s.fov, 15.f, 110.f);
    slideF("Distance", s.fixed ? &s.camera.distance : &s.distance, .1f, 300.f);
    I::TextWrapped(
        s.fixed
            ? "Locked camera. Navigation disabled."
            : "Adjust free view, then Capture view to set the fixed camera.");
  }
  if (fold("Render output")) {
    field("Frame width", &s.w, 0, 0);
    field("Frame height", &s.h, 0, 0);
    if (button("1080p")) {
      s.w = 1920;
      s.h = 1080;
    }
    same();
    if (button("4K")) {
      s.w = 3840;
      s.h = 2160;
    }
    same();
    if (button("Square"))
      s.w = s.h = 2048;
    combo("Image type", &s.format, formats, 3);
    if (button("Save render", true, -1, 36))
      try {
        saveStage(pfd::save_file(
                      "Save render", string("Royal_Render") + suffix[s.format],
                      {formats[s.format], string("*") + suffix[s.format]})
                      .result());
      } catch (exception &e) {
        status = e.what();
      }
  }
  I::PopItemWidth();
}
void renderCanvas() {
  auto &s = stage;
  auto &io = I::GetIO();
  I::Text("%s    /    %d x %d   /   %.1f deg",
          s.fixed ? "FIXED CAMERA" : "PERSPECTIVE", s.w, s.h,
          s.fixed ? s.camera.fov : s.fov);
  auto area = I::GetContentRegionAvail();
  float ratio = clamp(s.w, 16, 8192) / float(clamp(s.h, 16, 8192));
  int w = max(1, int(min(area.x, area.y * ratio))),
      h = max(1, int(min(area.y, area.x / ratio)));
  P p = I::GetCursorScreenPos() + (area - P(w, h)) * .5f;
  I::SetCursorScreenPos(p);
  I::InvisibleButton("camera", P(w, h),
                     ImGuiButtonFlags_MouseButtonMiddle |
                         ImGuiButtonFlags_MouseButtonLeft);
  bool over = I::IsItemHovered();
  if (!s.fixed) {
    if (over)
      s.distance = clamp(s.distance * powf(.88f, io.MouseWheel), .1f, 300.f);
    if (I::IsItemActive() && io.MouseDown[2]) {
      if (io.KeyAlt && io.KeyCtrl)
        s.distance =
            clamp(s.distance * expf(io.MouseDelta.y * .012f), .1f, 300.f);
      else if (io.KeyAlt) {
        G.yaw -= io.MouseDelta.x * .009f;
        G.pitch -= io.MouseDelta.y * .009f;
      } else {
        s.shiftX -= io.MouseDelta.x / w;
        s.shiftY -= io.MouseDelta.y / h;
      }
    }
  }
  Basis b(s.fixed ? s.camera : captureCamera(), w, h);
  auto d = I::GetWindowDrawList();
  frameStage(w, h, false);
  specialTex.update(G.img, w, h);
  if (s.bg == 2)
    for (int y = 0; y < h; y += 16)
      for (int x = 0; x < w; x += 16)
        d->AddRectFilled(p + P(x, y), p + P(min(w, x + 16), min(h, y + 16)),
                         ((x + y) / 16) % 2 ? rgba(74, 74, 75)
                                            : rgba(56, 56, 57));
  d->AddImage(specialTex.id(), p, p + P(w, h));
  d->AddRect(p, p + P(w, h), rgba(109, 102, 94));
  static int drag = -1;
  if (!io.MouseDown[0])
    drag = -1;
  d->PushClipRect(p, p + P(w, h), true);
  if (s.handles)
    for (int i = 0; i < int(s.lights.size()); i++) {
      auto &l = s.lights[i];
      V world = l.kind ? position(l) : l.dir * 1.7;
      if (b.depth(world) < .01)
        continue;
      P pt = b.screen(world);
      pt.x = clamp(pt.x, 19.f, max(19.f, w - 19.f));
      pt.y = clamp(pt.y, 19.f, max(19.f, h - 19.f));
      pt += p;
      if (over && I::IsMouseClicked(0) && dist2(io.MousePos, pt) < 324) {
        s.active = i;
        drag = i;
      }
      if (drag == i && I::IsItemActive() && I::IsMouseDragging(0)) {
        if (!l.kind) {
          l.az = remainder(l.az - io.MouseDelta.x, 360.f);
          l.el = clamp(l.el + io.MouseDelta.y, -90.f, 90.f);
        } else {
          V q = world - (io.KeyShift ? b.forward * io.MouseDelta.y
                                     : b.right * io.MouseDelta.x -
                                           b.up * io.MouseDelta.y) *
                            (b.depth(world) / b.focal);
          l.pos[0] = clamp(q.x, -500., 500.);
          l.pos[1] = clamp(q.y, -500., 500.);
          l.pos[2] = clamp(q.z, -500., 500.);
        }
      }
      auto color = i == s.active ? amber
                   : l.enabled   ? textCol
                                 : rgba(108, 108, 108);
      if (l.kind != 1 && b.depth(world - l.dir * .8) > .01)
        d->AddLine(pt, p + b.screen(world - l.dir * .8), color, 1.5);
      d->AddCircleFilled(pt, 17, rgba(23, 23, 24, 208));
      if (i == s.active)
        d->AddCircle(pt, 17, amber, 32, 2);
      lightIcon(d, pt, l, i == s.active, 9);
      P tag = pt + P(pt.x > p.x + w - 40 ? -35 : 17, -8);
      d->AddText(tag, color, to_string(i + 1).c_str());
    }
  d->PopClipRect();
  if (!s.fixed && s.inset) {
    int ww = max(1, int(min(w * .30f, h * .32f * ratio))),
        hh = max(1, int(ww / ratio));
    frameStage(ww, hh, false, true);
    cameraThumb.update(G.img, ww, hh);
    P a = p + P(w - ww - 12, h - hh - 12);
    d->AddRectFilled(a - P(2, 22), a + P(ww + 2, hh + 2), rgba(19, 19, 21));
    d->AddText(a - P(-4, 21), amber, "CAM 01");
    d->AddImage(cameraThumb.id(), a, a + P(ww, hh));
    d->AddRect(a, a + P(ww, hh), amber);
    if (over && I::IsMouseDoubleClicked(0) && io.MousePos.x > a.x &&
        io.MousePos.y > a.y)
      s.fixed = true;
  }
}
