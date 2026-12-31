#define SDL_MAIN_HANDLED
#define IMGUI_DEFINE_MATH_OPERATORS
#include <functional>

#include "SDL.h"
#include "dialogs.h"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include "io.hpp"
#include <cassert>
#include <iostream>
namespace I = ImGui;
using P = ImVec2;
using C = ImVec4;
SDL_Renderer *renderer;
struct Texture {
  SDL_Texture *t = nullptr;
  int w = 0, h = 0;
  void update(const Image &a, int W, int H) {
    if (!t || W != w || H != h) {
      if (t)
        SDL_DestroyTexture(t);
      t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888,
                            SDL_TEXTUREACCESS_STREAMING, W, H);
      w = W;
      h = H;
      SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    }
    if (t)
      SDL_UpdateTexture(t, nullptr, a.data(), 4 * w);
  }
  ImTextureID id() { return (ImTextureID)(intptr_t)t; }
};
Texture atlasTex, viewTex, ball;
uint32_t amber = rgba(255, 163, 52), textCol = rgba(213, 212, 208);
Atlas A;
Viewer G;
Image atlas;
int W, H, iw, ih, anchor = 18, scope = 0, channel = 0, fmt = 0, held = -1;
char legacyPass[128] = {}, filePath[1024] = "Royal.png";
bool autosave = false;
int seconds = 90;
string recover;
bool is3 = false, redraw = true, wireGrid = true, floating = false,
     manual = false;
float mag = 1;
P pan;
string status = "Ready";
vector<Atlas> prior, later;
vector<int> selected;
Cell clipboard;
bool hasCopy = false;
const char *tools[] = {"Subdivide", "Extrude", "Bevel", "Inset", "Knife"};
const char *mods[] = {"Brightness",  "Contrast", "Saturation",
                      "Temperature", "Opacity",  "Exposure gain",
                      "Invert",      "Grayscale"};
const char *formats[] = {"PNG", "TGA", "JPEG", "YAML", "Project"};
const char *suffix[] = {".png", ".tga", ".jpg", ".yaml", ".recolor"};
void same() { I::SameLine(); }
void choose(int k, bool add = false, bool range = false) {
  if (!add)
    selected.clear();
  int i = k / A.r, j = k % A.r;
  for (int n = 0; n < A.n * A.r; n++) {
    int x = n / A.r, y = n % A.r;
    bool column = range ? (x - i) * (x - anchor / A.r) <= 0 : x == i,
         row = range ? (y - j) * (y - anchor % A.r) <= 0 : y == j;
    if ((scope == 0 && column) || (scope == 1 && row) ||
        (scope == 2 && column && row) || scope == 3) {
      auto it = find(selected.begin(), selected.end(), n);
      if (it == selected.end())
        selected.push_back(n);
      else if (add)
        selected.erase(it);
    }
  }
  if (selected.empty())
    selected.push_back(k);
  anchor = find(selected.begin(), selected.end(), k) == selected.end()
               ? selected[0]
               : k;
}
void record() {
  later.clear();
  prior.push_back(A);
  if (prior.size() > min<size_t>(60, 150000 / A.cells.size()))
    prior.erase(prior.begin());
  redraw = true;
}
bool mapUndo(bool);
void undo(bool redo = false) {
  if (mapUndo(redo))
    return;
  if (is3) {
    G.undo(redo);
    held = -1;
    return;
  }
  auto &x = redo ? later : prior;
  auto &y = redo ? prior : later;
  if (x.empty())
    return;
  y.push_back(A);
  A = move(x.back());
  x.pop_back();
  choose(0);
  redraw = true;
}
template <class F> void edit(F f, bool step = true) {
  if (step)
    record();
  redraw = true;
  int skipped = 0;
  for (int k : selected)
    if (!A.locked(k))
      f(A.cells[k]);
    else
      skipped++;
  status = skipped ? to_string(skipped) + " locked cells skipped"
                   : "Changes applied";
}
void locks() {
  record();
  if (scope == 0) {
    bool state = !A.cols[anchor / A.r];
    for (int k : selected)
      A.cols[k / A.r] = state;
  } else if (scope == 1) {
    bool state = !A.rows[anchor % A.r];
    for (int k : selected)
      A.rows[k % A.r] = state;
  } else {
    bool state = !A.cells[anchor].lock;
    for (int k : selected)
      A.cells[k].lock = state;
  }
  status = "Lock toggled";
}
int revision = 0;
void refresh() {
  ++revision;
  double s = min(1., 1800. / max(A.w, A.h));
  iw = max(A.n, int(A.w * s));
  ih = max(A.r, int(A.h * s));
  atlas = A.render(iw, ih, channel);
  atlasTex.update(atlas, iw, ih);
  redraw = false;
}
void style() {
  I::StyleColorsDark();
  auto &s = I::GetStyle();
  s.WindowPadding = {9, 8};
  s.ItemSpacing = {6, 6};
  s.FramePadding = {7, 5};
  s.FrameRounding = 3;
  s.WindowRounding = 4;
  s.FrameBorderSize = 1;
  s.ScrollbarSize = 11;
  s.GrabMinSize = 9;
  auto *c = s.Colors;
  c[ImGuiCol_WindowBg] = {.142, .142, .15, 1};
  c[ImGuiCol_Border] = {.078, .076, .075, 1};
  c[ImGuiCol_FrameBg] = {.096, .096, .101, 1};
  c[ImGuiCol_Button] = {.215, .211, .21, 1};
  c[ImGuiCol_Header] = {.216, .21, .20, 1};
  c[ImGuiCol_Text] = {.91, .90, .88, 1};
  c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrab] = {1, .56, .079, 1};
  c[ImGuiCol_TitleBgActive] = {.39, .21, .08, 1};
  for (auto k : {ImGuiCol_ButtonHovered, ImGuiCol_FrameBgHovered,
                 ImGuiCol_HeaderHovered})
    c[k] = {.44, .27, .11, 1};
  for (auto k : {ImGuiCol_ButtonActive, ImGuiCol_FrameBgActive,
                 ImGuiCol_SliderGrabActive, ImGuiCol_HeaderActive})
    c[k] = {.7, .33, .025, 1};
}
#include "geometry.hpp"
#include "icons.hpp"
#include "keys.hpp"
bool button(const char *s, bool on = false, float w = 0, float h = 0) {
  if (on) {
    I::PushStyleColor(ImGuiCol_Button, C(.55, .245, .035, 1));
    I::PushStyleColor(ImGuiCol_Border, C(1, .62, .1, 1));
  }
  int icon = w == 59 || (W < 1160 && I::GetWindowPos().y == 0) ? 0 : symbol(s);
  string text = icon ? string("        ") + s : s;
  if (icon && w > 0)
    w = max(w, I::CalcTextSize(text.c_str()).x + 16);
  bool ret = I::Button(text.c_str(), {w, h});
  if (icon) {
    auto p = (I::GetItemRectMin() + I::GetItemRectMax()) * .5f;
    mark(icon, p + P(-I::CalcTextSize(text.c_str()).x * .5f + 8, 0),
         on ? textCol : amber);
  }
  if (on)
    I::PopStyleColor(2);
  string id = s;
  if (id == "Atlas" && w == 59)
    id = "Atlas mapping";
  if (id == "Width" && is3)
    id = "Brush width";
  bool hot = hint(id);
  return hot || (ret && holding.empty() && editing.empty());
}
void box(const char *label, float x, float y, float w, float h) {
  I::SetNextWindowPos({x, y});
  I::SetNextWindowSize({w, h});
  I::Begin(label, nullptr,
           ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
               ImGuiWindowFlags_NoBringToFrontOnFocus |
               ImGuiWindowFlags_NoMove);
}
bool fold(const char *label, bool on = true) {
  auto id = I::GetID(label);
  auto *storage = I::GetStateStorage();
  bool active = storage->GetBool(id, on);
  auto p = I::GetCursorScreenPos();
  float w = I::GetContentRegionAvail().x;
  bool hit = I::InvisibleButton(label, {w, 30});
  bool hover = I::IsItemHovered();
  bool hot = hint(string("Panel: ") + label,
                  string("Expand or collapse ") + label + ".");
  if (hot || (hit && holding.empty())) {
    active = !active;
    storage->SetBool(id, active);
  }
  auto d = I::GetWindowDrawList();
  d->AddRectFilled(p, p + P(w, 30), hover ? rgba(69, 62, 52) : rgba(45, 45, 48),
                   4);
  d->AddRectFilled(p + P(0, 5), p + P(3, 25),
                   active ? amber : rgba(109, 109, 115), 1);
  d->AddText(p + P(12, 4), active ? textCol : rgba(162, 165, 169), label);
  float x = w - 17;
  d->AddLine(p + P(x - 5, 15), p + P(x + 5, 15), active ? amber : textCol, 1.6);
  if (!active)
    d->AddLine(p + P(x, 10), p + P(x, 20), textCol, 1.6);
  return active;
}
#include "assignment.hpp"
#include "release.hpp"
extern bool testing;
extern int frame;
// clang-format off
#include "sheets.hpp"
#include "palette_studio.hpp"
#include "workbench.hpp"
#include "uv_view.hpp"
#include "maps.hpp"
#include "scene.hpp"
#include "knife.hpp"
// clang-format on
extern bool run, testing;
extern int frame;
P testSlider, testFiles;
string currentPath, legacyPath;
bool askLegacy = false;
vector<string> recent;
void readRecent() {
  recent.clear();
  ifstream f(fs::u8path(recover + ".recent"));
  string p;
  while (recent.size() < 10 && f >> quoted(p))
    if (!p.empty())
      recent.push_back(p);
}
void storeRecent() {
  if (recover.empty() ||
      (testing && recover.find("test-recent") == string::npos))
    return;
  ofstream f(fs::u8path(recover + ".recent"));
  for (auto &p : recent)
    f << quoted(p) << "\n";
}
void rememberFile(string path) {
  recent.erase(remove(recent.begin(), recent.end(), path), recent.end());
  recent.insert(recent.begin(), path);
  if (recent.size() > 10)
    recent.resize(10);
  storeRecent();
}
bool file(bool save, int type, bool render = false, string path = "",
          const char *legacy = nullptr) {
  try {
    if (path.empty()) {
      if (!pfd::settings::available()) {
        manual = true;
        status = "File picker unavailable. Use Path in Output.";
        return false;
      }
      if (save)
        path = pfd::save_file(
                   "Save", string(render ? "Render" : "Royal") + suffix[type],
                   {formats[type], string("*") + suffix[type]})
                   .result();
      else {
        auto files =
            pfd::open_file("Open atlas, palette or project", "",
                           {"RE files",
                            "*.recolor *.yaml *.png *.jpg *.jpeg *.tga *.txt",
                            "All", "*"})
                .result();
        if (!files.empty())
          path = files.front();
      }
    }
    if (path.empty())
      return false;
    if (save) {
      if (fs::u8path(path).extension().empty())
        path += suffix[type];
      if (render) {
        G.draw(1440, 1080, atlas, iw, ih,
               I::ColorConvertFloat4ToU32({A.cells[anchor].base[0],
                                           A.cells[anchor].base[1],
                                           A.cells[anchor].base[2], 1}),
               -1, false);
        imageFile(path, 0, G.img, G.w, G.h);
      } else
        saveFile(path, type, A, G, channel);
      if (type == 4 && path != recover) {
        currentPath = path;
        rememberFile(path);
      }
    } else {
      ifstream input(fs::u8path(path), ios::binary);
      char sig[8] = {};
      input.read(sig, 8);
      input.close();
      bool old = memcmp(sig, "RENAT002", 8) == 0;
      if (old && !legacy) {
        legacyPath = path;
        askLegacy = true;
        return false;
      }
      openFile(path, A, G, legacy ? legacy : "");
      clashes.clear();
      tileNumber = 1001;
      heat = 0;
      currentPath =
          (path != recover && memcmp(sig, "RENAT003", 8) == 0) ? path : "";
      if (path != recover)
        rememberFile(path);
      blade.event(5);
      uv.clear();
      prior.clear();
      later.clear();
      choose(0);
      held = -1;
      redraw = true;
    }
    if (!testing && path != recover && (!save || type == 4)) {
      auto window = SDL_GetKeyboardFocus();
      if (window)
        SDL_SetWindowTitle(window, ("RE Color Palette Gen   /   " +
                                    fs::u8path(path).filename().u8string())
                                       .c_str());
    }
    status = (save ? "Saved  " : "Loaded  ") + path;
    return true;
  } catch (exception &e) {
    status = e.what();
    return false;
  }
}
void changeMode(bool m) {
  rendering = packing = false;
  isUV = false;
  blade.event(5);
  is3 = m;
  held = -1;
  status = m ? "Choose a face brush. Alt + MMB to orbit."
             : "Select a column, row or swatch.";
}
void top() {
  bool doOpen = fire == qualified("Open"),
       doSave = fire == qualified("Save project"),
       saveAs = fire == qualified("Save as");
  string target;

  if (I::BeginMainMenuBar()) {
    menuHeight = int(I::GetWindowHeight());
    bool opened = I::BeginMenu("Files");
    if (testing)
      testFiles = (I::GetItemRectMin() + I::GetItemRectMax()) * .5f;
    if (opened) {
      auto item = [](const char *label, string id) {
        auto code = keys[qualified(id)];
        bool pressed =
            I::MenuItem(label, code ? binding(code).c_str() : nullptr);
        hint(id);
        if (!requestKey.empty())
          I::CloseCurrentPopup();
        return pressed && holding.empty();
      };
      if (item("Open...", "Open"))
        doOpen = true;
      if (I::BeginMenu("Open Recent", !recent.empty())) {
        for (auto &path : recent) {
          I::PushID(path.c_str());
          if (I::MenuItem(fs::u8path(path).filename().u8string().c_str()))
            target = path;
          if (I::IsItemHovered())
            I::SetTooltip("%s", path.c_str());
          I::PopID();
        }
        I::Separator();
        if (I::MenuItem("Clear list")) {
          recent.clear();
          storeRecent();
        }
        I::EndMenu();
      }
      I::Separator();
      if (item("Save", "Save project"))
        doSave = true;
      if (item("Save As...", "Save as"))
        saveAs = true;
      I::Separator();
      if (I::MenuItem("Exit"))
        run = false;

      I::EndMenu();
    }
    auto command = [](const char *name) {
      auto id = qualified(name);
      auto code = keys[id];
      if (I::MenuItem(name, code ? binding(code).c_str() : nullptr))
        fire = id;
    };
    if (I::BeginMenu("Edit")) {
      command("Undo");
      command("Redo");
      I::EndMenu();
    }
    if (I::BeginMenu("View")) {
      for (auto name : {"Atlas", "3D Preview", "UV Editor", "Render", "Maps",
                        "Fit", "Float"})
        command(name);
      I::EndMenu();
    }
    if (I::BeginMenu("Palette", !is3 && !packing)) {
      if (I::MenuItem("Palette Studio..."))
        paletteUI::request = true;
      if (I::MenuItem("Variations"))
        gallery = true;
      command("Randomize");
      if (I::MenuItem("Export atlas..."))
        file(true, fmt);
      I::EndMenu();
    }
    if (I::BeginMenu("Mesh")) {
      if (I::MenuItem("Import OBJ, FBX or glTF..."))
        objFile(false);
      if (I::MenuItem("Save OBJ..."))
        objFile(true);
      I::EndMenu();
    }
    if (I::BeginMenu("Help")) {
      if (I::MenuItem("Release notes"))
        showNotes = true;
      if (I::MenuItem("Shortcuts"))
        listKeys = true;
      I::EndMenu();
    }
    I::SetCursorPosX(W - 151);
    I::TextColored({1, .65, .22, 1}, "RE ATLAS    %s", version);
    I::EndMainMenuBar();
  }
  box("top", 0, menuHeight, W, 48);
  auto d = I::GetWindowDrawList();
  P p = I::GetCursorScreenPos();
  p.y += 5;
  for (int i = 0; i < 3; i++)
    d->AddTriangleFilled(p + P(0, 4), p + P(24, 4),
                         p + P(12 * i, i == 1 ? -3 : 0), amber);
  d->AddRectFilled(p + P(2, 4), p + P(22, 13), amber);
  d->AddRectFilled(p + P(3, 15), p + P(21, 17), amber);
  I::Dummy({28, 27});
  same();
  I::AlignTextToFramePadding();
  if (W > 1380 || ((is3 || packing) && W > 1220)) {
    I::TextUnformatted("RE  Color Palette Gen");
    same();
  }
  if (doOpen || !target.empty())
    file(false, 0, false, target);
  if (doSave || saveAs)
    file(true, 4, false, saveAs ? "" : currentPath);
  if (askLegacy) {
    askLegacy = false;
    legacyPass[0] = 0;
    I::OpenPopup("Import older project");
  }
  if (I::BeginPopupModal("Import older project", nullptr,
                         ImGuiWindowFlags_AlwaysAutoResize)) {
    I::TextUnformatted("This older project needs its original password.");
    I::InputText("Password", legacyPass, sizeof legacyPass,
                 ImGuiInputTextFlags_Password);
    bool done = false;
    if (I::Button("Import"))
      done = file(false, 0, false, legacyPath, legacyPass);
    same();
    if (I::Button("Cancel") || done || I::IsKeyPressed(ImGuiKey_Escape)) {
      fill_n(legacyPass, sizeof legacyPass, 0);
      I::CloseCurrentPopup();
    }
    I::TextUnformatted(status.c_str());
    I::EndPopup();
  }
  if (button("Undo"))
    undo();
  same();
  if (button("Redo"))
    undo(true);
  same();
  if (button("Atlas", !is3 && !packing, 61))
    changeMode(false);
  same();
  if (button("3D Preview", is3 && !isUV && !rendering && !packing, 95))
    changeMode(true);
  same();
  if (button("UV Editor", isUV, 82)) {
    changeMode(true);
    isUV = true;
    uv.sync();
  }
  same();
  if (button("Render", rendering)) {
    changeMode(true);
    rendering = true;
    status = "Frame the model and adjust the light rig.";
  }
  same();
  if (button("Maps", packing)) {
    changeMode(false);
    packing = true;
    status = "Choose a template or edit the output channels.";
  }
  same();
  if (button("Fit")) {
    stage.shiftX = stage.shiftY = 0;
    stage.distance = 5.2;
    stage.fov = 45;
    G.panX = G.panY = 0;
    uv.offset = {};
    uv.zoom = 1;
    pan = {};
    mag = 1;
    G.zoom = .264;
    G.yaw = -.49;
    G.pitch = -.33;
  }
  same();
  if (button("Float", floating))
    floating = !floating;
  same();
  if (!is3 && !packing && W > 1170) {
    I::SetNextItemWidth(90);
    combo("##format", &fmt, formats, 4);
    same();
    if (button("Export", true))
      file(true, fmt);
    same();
  }
  if (button("Keys", listKeys))
    listKeys = true;
  releaseWindows();
  paletteUI::studio();
  I::End();
}
void brushIcon(int index, P p) {
  auto d = I::GetWindowDrawList();
  auto face = [&](P a, P b, P c, P f, uint32_t col) {
    d->AddQuadFilled(p + a, p + b, p + c, p + f, col);
    d->AddQuad(p + a, p + b, p + c, p + f, rgba(25, 24, 23), 1.3);
  };
  P a(0, 7), b(17, 0), c(33, 7), e(16, 15), f(0, 25), g(16, 33), h(33, 25);
  face(a, b, c, e, rgba(196, 193, 186));
  face(a, e, g, f, rgba(96, 96, 97));
  face(e, c, h, g, rgba(149, 145, 141));
  if (index == 4) {
    d->AddLine(p + P(0, 28), p + P(36, 4), rgba(26, 26, 26), 6);
    d->AddLine(p + P(0, 28), p + P(36, 4), amber, 2.5f);
  }
  if (index == 0) {
    d->AddLine(p + P(8, 11), p + P(8, 29), amber, 1.6);
    d->AddLine(p + P(0, 16), p + P(16, 24), amber, 1.6);
  }
  if (index == 1) {
    face(P(20, 16), P(30, 11), P(37, 15), P(27, 20), amber);
    face(P(27, 20), P(37, 15), P(37, 26), P(27, 31), rgba(236, 120, 25));
    face(P(20, 16), P(27, 20), P(27, 31), P(20, 27), rgba(159, 79, 10));
  }
  if (index == 2)
    face(P(12, 13), P(20, 13), P(20, 31), P(12, 31), amber);
  if (index == 3)
    face(P(19, 17), P(30, 12), P(30, 23), P(19, 28), amber);
}
void left() {
  if (isUV) {
    uvShelf();
    return;
  }
  auto c = A.cells[anchor].base;
  if (is3 && G.material == 0)
    I::Image(ball.id(), {122, 106});
  else {
    auto pos = I::GetCursorScreenPos();
    I::Dummy({122, 106});
    auto d = I::GetWindowDrawList();
    for (int y = 0; y < 106; y++)
      for (int x = 0; x < 122; x++) {
        double a = (x - 61.) / 49, b = (y - 53.) / 49, z = 1 - a * a - b * b;
        if (z < 0)
          continue;
        double q = max(.09, -.4 * a - .65 * b + .65 * sqrt(z)),
               shine =
                   80 * pow(max(0., -.28 * a - .43 * b + .858 * sqrt(z)), 25.);
        d->AddRectFilled(pos + P(x, y), pos + P(x + 1, y + 1),
                         rgba(10 + c[0] * 215 * q + shine,
                              10 + c[1] * 215 * q + shine,
                              10 + c[2] * 215 * q + shine));
      }
  }
  I::Separator();
  if (is3) {
    if (button("Clay", G.material == 0, 59))
      G.material = 0;
    same();
    if (button("Atlas", G.material == 1, 59))
      G.material = 1;
    if (button("Solid color", G.material == 2, -1))
      G.material = 2;
    I::SeparatorText("Brushes");
    for (int k : {4, 2, 1, 3, 0}) {
      auto p = I::GetCursorScreenPos();
      if (button((string("##") + tools[k]).c_str(), G.tool == k, -1, 48))
        G.tool = k;
      brushIcon(k, p + P(7, 7));
      I::GetWindowDrawList()->AddText(p + P(49, 14), textCol, tools[k]);
    }
    I::Separator();
    if (button("Divide all", false, -1))
      G.divide();
    if (button("Wireframe", G.wire, -1))
      G.wire = !G.wire;
    I::TextWrapped("Alt + MMB   Orbit\nWheel   Zoom\nAlt   Reverse");
  } else {
    const char *names[] = {"Column", "Row", "Cell", "All"};
    for (int i = 0; i < 4; i++)
      if (button(names[i], scope == i, -1)) {
        scope = i;
        choose(anchor);
      }
    if (button("Lock / Unlock", A.locked(anchor), -1))
      locks();
    I::Separator();
    I::SetNextItemWidth(120);
    if (wheel("##wheel", c.data(),
              ImGuiColorEditFlags_PickerHueWheel |
                  ImGuiColorEditFlags_NoInputs |
                  ImGuiColorEditFlags_NoSidePreview))
      edit([&](Cell &v) { v.base = c; },
           I::IsItemActivated() || !I::IsMouseDragging(0));
    if (button("Palette Studio", true, -1, 30))
      paletteUI::request = true;
    if (!A.palette.colors.empty()) {
      bool fix = A.palette.fixed;
      if (I::Checkbox("Fixed palette", &fix)) {
        record();
        A.palette.fixed = fix;
      }
    }
    if (button("Copy color", false, -1)) {
      clipboard = A.cells[anchor];
      hasCopy = true;
    }
    if (button("Paste color", false, -1) && hasCopy)
      edit([](Cell &v) { v.base = clipboard.base; });
    if (button("Randomize", true, -1, 34)) {
      record();
      A.seed = random01(uint32_t(A.seed) + 1);
      A.randomize();
    }
    if (button("Variations", false, -1))
      gallery = true;
    checkBox("Grid", &wireGrid);
  }
}
int levels = 1;
bool brushStamp(int face, float width, float depth) {
  Mesh next = G.m;
  if (!stamp(next, face, G.tool, width, depth))
    return false;
  if (G.tool == 0) {
    vector<int> ids{face};
    for (int k = G.m.size(); k < int(next.size()); k++)
      ids.push_back(k);
    for (int i = 1; i < levels; i++) {
      auto children = ids;
      int before = next.size();
      for (int k : children)
        if (!stamp(next, k, 0, width, depth))
          return false;
      for (int k = before; k < int(next.size()); k++)
        ids.push_back(k);
    }
  }
  G.m.swap(next);
  return true;
}
void properties() {
  I::PushItemWidth(-104);
  if (testing && frame <= 2) {
    I::GetStateStorage()->SetBool(I::GetID("Atlas sheets"), true);
    I::GetStateStorage()->SetBool(I::GetID("Gradient stops"), true);
    I::GetStateStorage()->SetBool(I::GetID("Color"), false);
    I::GetStateStorage()->SetBool(I::GetID("Color studio"), false);
  } else if (testing && frame == 3) {
    I::GetStateStorage()->SetBool(I::GetID("Atlas sheets"), false);
    I::GetStateStorage()->SetBool(I::GetID("Gradient stops"), false);
    I::GetStateStorage()->SetBool(I::GetID("Color"), true);
  }
  if (is3)
    partsUI();
  else
    sheetPanel();
  if (isUV)
    uvPanel();
  else if (is3) {
    if (fold("Geometry")) {
      const char *sh[] = {"Cube", "Sphere", "Plane"};
      for (int j = 0; j < 3; j++) {
        if (j)
          same();
        if (button(sh[j], G.shape == j, 79)) {
          G.shape = j;
          G.reset();
        }
      }
      slideI("Base grid", &G.density, 1, 12);
      if (button("Rebuild", false, 110))
        G.reset();
      same();
      if (button("Divide all", false, 116))
        G.divide();
      I::Text("%zu quads    |    %zu edits", G.m.size(), G.past.size());
    }
    if (fold("Brush settings")) {
      I::TextColored({1, .63, .23, 1}, "%s", tools[G.tool]);
      if (!G.tool)
        slideI("Levels", &levels, 1, 3);
      if (G.tool == 2 || G.tool == 3)
        slideF("Width", &G.width, .03, .94);
      if (G.tool == 1 || G.tool == 2)
        slideF("Depth", &G.depth, .015, .9);
      if (G.tool == 4) {
        checkBox("Cut through", &cutAll);
        slideF("Snap radius", &blade.radius, 2.f, 24.f);
        slideF("Angle step", &blade.step, 1.f, 90.f);
        I::TextWrapped("Click points or drag. Enter / Space applies. Esc "
                       "cancels. RMB ends a path. Double click closes. Ctrl+Z "
                       "undoes a point. Shift midpoint, Ctrl free, A angle, C "
                       "through, V X-ray snap, S measure, XYZ axis.");
      } else
        I::TextWrapped(
            "%s", G.tool == 0 ? "Click a highlighted face to make four quads."
                  : G.tool == 3
                      ? "Click to inset. Drag horizontally to change width."
                      : "Click to apply. Drag vertically for depth. Alt pushes "
                        "inward. Shift fine drag, Ctrl snaps to 0.05.");
      checkBox("Wire overlay", &G.wire);
    }
    if (fold("Material and lighting")) {
      if (G.material == 1)
        checkBox("Triplanar", &G.tri);
      slideF("Key power", &G.power, 0, 2);
      slideF("Azimuth", &G.light, -180, 180, "%.0f deg");
      slideF("Fill light", &G.fill, 0, 1);
      slideF("Roughness", &G.rough, .01, 1);
      if (button("Export clean render", false, -1))
        file(true, 0, true);
    }
  } else {
    Cell c = A.cells[anchor];
    if (fold("Color")) {
      I::Text("Col %02d   Row %02d    |   %zu selected", 1 + anchor / A.r,
              1 + anchor % A.r, selected.size());
      if (colorEdit("Base", c.base.data(), ImGuiColorEditFlags_DisplayHex))
        edit([&](Cell &v) { v.base = c.base; });
      if (colorEdit("Highlight", c.hi.data()))
        edit([&](Cell &v) { v.hi = c.hi; });
      if (colorEdit("Shadow", c.lo.data()))
        edit([&](Cell &v) { v.lo = c.lo; });
    }
    auto slider = [&](const char *name, float Cell::*key, float lo = 0,
                      float hi = 1) {
      float x = c.*key;
      if (slideF(name, &x, lo, hi, "%.2f"))
        edit([&](Cell &v) { v.*key = x; },
             !I::IsMouseDragging(0) || I::IsItemActivated());
    };
    colorLab(c);
    ramp(c);
    if (fold("Gradient")) {
      if (combo("Type", &c.mode,
                "Flat\0Smooth\0Stepped\0Toon\0Radial\0Per cell\0"))
        edit([&](Cell &v) { v.mode = c.mode; });
      if (c.mode == 2 || c.mode == 3)
        if (slideI("Levels", &c.steps, 2, 64))
          edit([&](Cell &v) { v.steps = c.steps; });
      slider("Top", &Cell::top);
      if (testing)
        testSlider = I::GetItemRectMin() + P(35, 12);
      slider("Center", &Cell::pivot, .01, .99);
      slider("Bottom", &Cell::bottom);
      slider("Angle", &Cell::angle, -180, 180);
      if (combo("Curve", &c.curve,
                "Linear\0Ease in\0Ease out\0Smoothstep\0Cubic\0"))
        edit([&](Cell &v) { v.curve = c.curve; });
      if (checkBox("Reverse", &c.reverse))
        edit([&](Cell &v) { v.reverse = c.reverse; });
      same();
      if (checkBox("Color stop", &c.extra))
        edit([&](Cell &v) { v.extra = c.extra; });
      if (c.extra) {
        slider("Position", &Cell::pos, .01, .99);
        if (colorEdit("Stop", c.stop.data()))
          edit([&](Cell &v) { v.stop = c.stop; });
      }
    }
    if (fold("Modifier stack")) {
      if (checkBox("Bypass stack", &c.bypass))
        edit([&](Cell &t) { t.bypass = c.bypass; });
      static vector<Mod> stack;
      if (button("Copy stack"))
        stack = c.mods;
      same();
      if (button("Paste stack") && !stack.empty())
        edit([&](Cell &t) { t.mods = stack; });
      same();
      if (button("Clear stack"))
        edit([](Cell &t) { t.mods.clear(); });
      static int mod = 2;
      combo("Modifier", &mod, mods, 8);
      if (button("+  Add to selection", false, -1))
        edit([](Cell &v) {
          if (v.mods.size() < 128)
            v.mods.push_back({mod, mod == 0 || mod == 3 ? .1f : 1.f, true});
        });
      for (int i = 0; i < int(c.mods.size()); i++) {
        I::PushID(i);
        auto m = c.mods[i];
        auto op = [&](int t) {
          edit([&](Cell &v) {
            auto &l = v.mods;
            if (i >= int(l.size()) || l[i].id != m.id)
              return;
            if (t == 0)
              l[i] = m;
            else if (t == 2)
              l.erase(l.begin() + i);
            else if (i + t >= 0 && i + t < int(l.size()))
              swap(l[i], l[i + t]);
          });
        };
        if (checkBox(mods[m.id], &m.enabled))
          op(0);
        same();
        if (button("Up"))
          op(-1);
        same();
        if (button("Dn"))
          op(1);
        same();
        if (button("X"))
          op(2);
        if (m.id < 6 &&
            slideF("Amount", &m.amount, m.id == 0 || m.id == 3 ? -1 : 0,
                   m.id == 0 || m.id == 3 || m.id == 4 ? 1 : 3))
          op(0);
        I::PopID();
      }
    }
    if (fold("Atlas layout")) {
      int w = A.w, h = A.h, n = A.n, r = A.r, pad = A.pad;
      static int sizes[][2] = {{0, 0},       {128, 128},   {256, 256},
                               {512, 512},   {1024, 1024}, {2048, 2048},
                               {4096, 4096}, {1024, 512},  {2048, 1024},
                               {4096, 2048}, {8192, 4096}};
      const char *res[] = {"Custom",      "128 x 128",   "256 x 256",
                           "512 x 512",   "1024 x 1024", "2048 x 2048",
                           "4096 x 4096", "1024 x 512",  "2048 x 1024",
                           "4096 x 2048", "8192 x 4096"};
      int idx = 0;
      for (int k = 1; k < 11; k++)
        if (w == sizes[k][0] && h == sizes[k][1])
          idx = k;
      bool preset = combo("Resolution", &idx, res, 11) && idx;
      if (preset) {
        w = sizes[idx][0];
        h = sizes[idx][1];
      }
      bool change = field("Width", &w, 0, 0) || preset;
      change |= field("Height", &h, 0, 0);
      change |= field("Columns", &n, 1);
      change |= field("Rows", &r, 1);
      change |= field("Inset px", &pad, 1);
      float x = A.width[anchor / A.r], y = A.height[anchor];
      bool wt = slideF("Col weight", &x, .1, 8);
      wt |= slideF("Cell height", &y, .1, 8);
      auto b = A.rects(A.w, A.h)[anchor];
      I::TextDisabled("Cell %d x %d px   %s", b.w, b.h,
                      A.locked(anchor) ? "LOCKED" : "");
      if (wt && A.any()) {
        Atlas next = A;
        if (next.reweight(anchor, x, y)) {
          record();
          A = move(next);
          status = "Protected rectangles unchanged";
        } else
          status =
              "Locked boundary. Select a free span with at least two cells.";
      } else if (wt || change) {
        if (A.any())
          status = "Unlock before changing dimensions";
        else if (n > 0 && r > 0 && n <= 128 && r <= 128 && r * n <= 8192 &&
                 w >= n && h >= r && w <= 16384 && h <= 16384 &&
                 int64_t(w) * h <= 33554432) {
          record();
          A.w = w;
          A.h = h;
          A.pad = clamp(pad, 0, 512);
          if (wt) {
            A.width[anchor / A.r] = x;
            A.height[anchor] = y;
          }
          if (n != A.n || r != A.r) {
            A.resize(n, r);
            choose(0);
          }
        } else
          status = "Invalid size: max 32 MP or 8192 cells";
      }
    }
    if (fold("Generator", false)) {
      bool restricted = A.palette.fixed && !A.palette.colors.empty();
      field("Seed", &A.seed);
      if (restricted)
        I::TextWrapped("Fixed to %s", A.palette.name.c_str());
      I::BeginDisabled(restricted);
      combo("Harmony", &A.style,
            "Random\0Analogous\0Complement\0Triad\0Spectrum\0Mono\0Square\0Spli"
            "t complement\0");
      slideF("Hue shift", &A.hueShift, 0.f, 360.f);
      slideF("Min sat", &A.minSat, 0.f, A.maxSat);
      slideF("Max sat", &A.maxSat, A.minSat, 1.f);
      slideF("Min value", &A.minVal, 0.f, A.maxVal);
      slideF("Max value", &A.maxVal, A.minVal, 1.f);
      I::EndDisabled();
      if (button("Generate from seed", false, -1)) {
        record();
        A.randomize();
      }
    }
    if (fold("Channels", false)) {
      slider("Opacity", &Cell::alpha);
      slider("Roughness", &Cell::rough);
      slider("Metallic", &Cell::metal);
      slider("Emission", &Cell::glow);
      if (combo("Output", &channel,
                "Base\0Roughness\0Metallic\0Emission\0Opacity\0Packed MREA\0"))
        redraw = true;
    }
  }
  if (fold("Output and project", manual)) {
    checkBox("Autosave", &autosave);
    if (autosave) {
      slideI("Seconds", &seconds, 30, 600);
      I::TextWrapped("Keep one local recovery snapshot.");
    }
    if (button("Recover snapshot", false, -1))
      file(false, 0, false, recover);

    textField("Path", filePath, 1024);
    if (button("Load path"))
      file(false, 0, false, filePath);
    same();
    if (button("Write path"))
      file(true, fs::u8path(filePath).extension() == ".recolor" ? 4 : fmt,
           false, filePath);
  }
  if (fold("Interface", false)) {
    if (button("Reset theme"))
      style();
    same();
    if (button("Reset shortcuts")) {
      keys = defaults;
      legacyKeys.clear();
      saveKeys();
    }
    auto *c = I::GetStyle().Colors;
    colorEdit("Panels", &c[ImGuiCol_WindowBg].x);
    colorEdit("Buttons", &c[ImGuiCol_Button].x);
    colorEdit("Sliders", &c[ImGuiCol_SliderGrab].x);
  }
  I::PopItemWidth();
}
void center() {
  if (isUV) {
    uvCanvas();
    return;
  }
  auto &io = I::GetIO();
  auto d = I::GetWindowDrawList();
  auto p = I::GetCursorScreenPos(), size = I::GetContentRegionAvail();
  if (is3 && G.material == 2)
    size.y -= 37;
  int w = max(8, int(size.x)), h = max(8, int(size.y));
  P mouse = io.MousePos - p;
  I::InvisibleButton("surface", {float(w), float(h)},
                     ImGuiButtonFlags_MouseButtonLeft |
                         ImGuiButtonFlags_MouseButtonRight |
                         ImGuiButtonFlags_MouseButtonMiddle);
  bool hover = I::IsItemHovered(), active = I::IsItemActive();
  d->PushClipRect(p, p + P(w, h), true);
  if (is3) {
    if (G.tool != 4 && cutting)
      blade.event(5);
    if (!cutting)
      navigate3(hover, active);
    auto solid = A.cells[anchor].base;
    auto color = I::ColorConvertFloat4ToU32({solid[0], solid[1], solid[2], 1});
    int id = -1;
    if (hover && G.w == w && G.h == h && mouse.x >= 0 && mouse.x < w &&
        mouse.y >= 0 && mouse.y < h)
      id = G.hits[int(mouse.y) * w + int(mouse.x)];
    if (id >= int(G.m.size()))
      id = -1;
    if (G.tool != 4 && hover && I::IsMouseClicked(0) && id >= 0) {
      held = id;
      G.start = G.m;
      G.save();
      if (G.tool == 0 || G.tool == 3)
        G.wire = true;
    }
    if (held >= 0) {
      if (I::IsKeyPressed(ImGuiKey_Escape)) {
        G.m = G.start;
        G.past.pop_back();
        held = -1;
        status = "Cancelled";
      } else {
        auto delta = I::GetMouseDragDelta(0, 0);
        if (io.KeyShift)
          delta = delta * .2f;
        G.m = G.start;
        float dep = clamp(G.depth - delta.y * .004f, -1.2f, 1.2f) *
                    (io.KeyAlt ? -1 : 1),
              width = clamp(G.width + delta.x * .004f, .02f, .95f);
        if (abs(dep) < .005f)
          dep = .005f;
        if (io.KeyCtrl) {
          dep = roundf(dep * 20) / 20;
          width = clamp(roundf(width * 20) / 20, .02f, .95f);
          if (dep == 0)
            dep = io.KeyAlt ? -.05f : .05f;
        }
        if (brushStamp(held, width, dep))
          status = string(tools[G.tool]) + "   /   " + to_string(G.m.size()) +
                   " faces";
        else
          status = "Face is degenerate or mesh limit reached";
        if (!io.MouseDown[0]) {
          held = -1;
          G.start.clear();
        }
      }
    }
    G.draw(w, h, atlas, iw, ih, color, held >= 0 ? held : id);
    viewTex.update(G.img, w, h);
    d->AddImage(viewTex.id(), p, p + P(w, h));
    if (G.tool == 4) {
      blade.input(mouse, hover, active);
      blade.draw(d, p, hover);
    }
    if (hover && id >= 0 && G.tool != 4) {
      d->AddCircle(io.MousePos, 21, amber, 36, 1.6);
      d->AddCircleFilled(io.MousePos, 2, amber);
    }
    d->AddText(p + P(12, 10), textCol, "3D PREVIEW    /    ORTHOGRAPHIC");
  } else {
    if (hover)
      mag = clamp(mag * powf(1.12f, io.MouseWheel), .1f, 16.f);
    if (active && io.MouseDown[2]) {
      if (io.KeyCtrl && io.KeyAlt)
        mag = clamp(mag * expf(-io.MouseDelta.y * .012f), .1f, 16.f);
      else
        pan += io.MouseDelta;
    }
    for (int y = 6; y < h; y += 12)
      for (int x = 6; x < w; x += 12)
        d->AddRectFilled(p + P(x, y), p + P(x + 1, y + 1), rgba(73, 73, 76));
    float scale = mag * min(float(w - 80) / A.w, float(h - 80) / A.h);
    P real(A.w * scale, A.h * scale), o = (P(w, h) - real) * .5f + pan;
    d->AddImage(atlasTex.id(), p + o, p + o + real);
    auto boxes = A.rects(A.w, A.h);
    vector<bool> on(boxes.size());
    for (int k : selected)
      on[k] = true;
    for (int i = 0; i < int(boxes.size()); i++) {
      auto b = boxes[i];
      auto l = o + P(b.x, b.y) * scale, r = l + P(b.w, b.h) * scale;
      if (hover && I::IsMouseClicked(0) && mouse.x >= l.x && mouse.x < r.x &&
          mouse.y >= l.y && mouse.y < r.y)
        choose(i, io.KeyCtrl, io.KeyShift);
      if (wireGrid)
        d->AddRect(p + l, p + r, rgba(0, 0, 0, 130));
      if (on[i])
        d->AddRect(p + l + P(1, 1), p + r - P(1, 1), amber, 0, 0, 2);
      if (A.locked(i)) {
        d->AddRectFilled(p + l + P(4, 7), p + l + P(13, 14), rgba(32, 32, 33));
        d->AddCircle(p + l + P(8, 7), 3, rgba(32, 32, 33), 12, 2);
      }
      if (i % A.r == 0 && r.x - l.x >= 17)
        d->AddText(p + P((r.x + l.x) / 2 - 6, l.y - 25),
                   on[i] ? amber : textCol, to_string(i / A.r + 1).c_str());
      if (i < A.r && r.y - l.y >= 17)
        d->AddText(p + P(l.x - 25, (l.y + r.y) / 2 - 9),
                   on[i] ? amber : textCol, to_string(i + 1).c_str());
    }
  }
  d->PopClipRect();
  if (is3 && G.material == 2) {
    for (int i = 0; i < A.n; i++) {
      I::PushID(i);
      auto c = A.cells[i * A.r].base;
      if (i)
        same();
      if (I::ColorButton("##swatch", {c[0], c[1], c[2], 1}, 0,
                         {max(10.f, min(46.f, float(w) / A.n - 7)), 26}))
        choose(i * A.r);
      I::PopID();
    }
  }
}
uint32_t beginWorkspace() {
  auto &io = I::GetIO();
  W = int(io.DisplaySize.x);
  H = int(io.DisplaySize.y);
  keyBegin();
  static Uint64 lastSave = SDL_GetTicks64();
  if (autosave && held < 0 &&
      SDL_GetTicks64() - lastSave > Uint64(seconds) * 1000) {
    file(true, 4, false, recover);
    lastSave = SDL_GetTicks64();
  }
  if (redraw)
    refresh();
  top();
  if (packing)
    mapBefore = {outputs, activeMap};
  if (isUV)
    uv.sync();
  return packing ? 4 : rendering ? 3 : isUV ? 2 : is3 ? 1 : 0;
}
void sideBar(uint32_t op) {
  box("shelf", 0, 50 + menuHeight, 147, H - 82 - menuHeight);
  try {
    if (op == 14)
      mapShelf();
    else if (op == 13)
      renderShelf();
    else
      left();
  } catch (exception &e) {
    status = e.what();
  }
  I::End();
}
void inspector(uint32_t op) {
  if (floating) {
    I::SetNextWindowSize({316, float(H - 150)}, ImGuiCond_Once);
    I::Begin("Tool properties", &floating);
  } else
    box("inspector", W - 315, 50 + menuHeight, 315, H - 82 - menuHeight);
  if (op == 24)
    mapPanel();
  else if (op == 23)
    renderPanel();
  else
    properties();
  I::End();
  if (redraw)
    refresh();
}
void viewport(uint32_t op) {
  box("viewport", 149, 50 + menuHeight, W - 151 - (floating ? 0 : 317),
      H - 82 - menuHeight);
  if (op == 34) {
    mapCanvas();
    mapCheckpoint();
  } else if (op == 33)
    renderCanvas();
  else
    center();
  I::End();
  keyEnd();
  box("status", 0, H - 30, W, 30);
  I::Text("%s    |    %d x %d     |    %s",
          packing ? "Texture export"
          : is3   ? "MMB: pan   Alt+MMB: orbit   Ctrl+Alt+MMB: zoom"
                  : "Ctrl: add     Shift: range     L: lock     MMB: pan",
          A.w, A.h, status.c_str());
  I::End();
}
void test() {
#define verify(b)                                                              \
  do {                                                                         \
    if (!(b))                                                                  \
      throw runtime_error(string("Failed: ") + #b);                            \
  } while (false)
  {
    auto dir = fs::temp_directory_path() /
               ("re-studio-" + to_string(random_device{}()));
    verify(fs::create_directory(dir));
    auto path = dir / "book.recolor";
    {
      Harmony p;
      for (int rule = 0; rule < int(size(Harmony::rules)); rule++)
        for (int n : {1, 2, 7, 128}) {
          p.rule = rule;
          p.count = n;
          p.generate();
          verify(p.colors.size() == n);
          for (auto c : p.colors)
            for (float x : c)
              verify(x >= 0 && x <= 1);
        }
      p.count = 5;
      p.rule = 3;
      p.generate();
      auto root = p.colors[0];
      p.pins[1] = 1;
      auto pin = p.colors[1];
      p.hue = .5;
      p.generate();
      verify(p.colors[0] != root && p.colors[1] == pin);
      auto ramp = p.ramp(pin);
      verify(ramp[0][0] > pin[0] && ramp[4][0] < pin[0]);
      Atlas temp;
      temp.palette = p;
      temp.cols[1] = 1;
      temp.rows[1] = 1;
      temp.cells[0].lock = true;
      auto before = temp;
      temp.mapPalette(false);
      temp.randomize();
      for (int k = 0; k < int(temp.cells.size()); k++) {
        if (temp.locked(k))
          verify(temp.cells[k].base == before.cells[k].base);
        else
          verify(find(p.colors.begin(), p.colors.end(), temp.cells[k].base) !=
                 p.colors.end());
      }
      auto lib = (dir / "Palettes.json").u8string();
      writePalettes(lib, {p});
      auto list = readPalettes(lib);
      verify(list.size() == 1 && list[0].colors == p.colors &&
             list[0].pins == p.pins);
      book.palettes = list;
      A.palette = p;
      saveFile(path.u8string(), 4, A, G, 0);
      book = Book{};
      A = Atlas{};
      openFile(path.u8string(), A, G, "");
      verify(A.palette.fixed && A.palette.colors == p.colors &&
             book.palettes.size() == 1);
      book = Book{};
      A = Atlas{};
    }
    auto orig = A;
    auto &cell = A.cells[0];
    cell.tile = true;
    cell.gutter = 2;
    cell.mode = 5;
    cell.stops = {{.1f, {1, 0, 0}}, {.8f, {0, 1, 0}}};
    book.library.push_back(cell);
    auto pixels = A.render(360, 180);
    verify(pixels[0] == pixels[29] && pixels[0] == pixels[29 * 360]);
    book.sheets.push_back(Atlas{});
    book.names.push_back("Second");
    switchSheet(1);
    A.seed = 123;
    A.style = 7;
    A.randomize();
    auto colors = A.render(120, 60);
    A.randomize();
    verify(colors == A.render(120, 60));
    book.parts.push_back({"Plane", primitive(2, 1), 1});
    selectPart(1);
    saveFile(path.u8string(), 4, A, G, 0);
    book = Book{};
    openFile(path.u8string(), A, G, "");
    verify(book.page == 1 && book.object == 1 && A.seed == 123 &&
           book.library.size() == 1 && G.m.size() == 1);
    switchSheet(0);
    verify(A.render(360, 180) == pixels);
    selectPart(0);
    verify(G.m.size() == 54);
    G.m = primitive(2, 2);
    scanUV();
    verify(clashes.empty());
    G.m.push_back(G.m[0]);
    scanUV();
    verify(clashes.size() == 2);
    G.m = primitive(2, 2);
    for (auto &v : G.m[1])
      v.u += 1;
    uv.clear();
    for (int k = 0; k < 8; k++)
      uv.sel.insert(k);
    verify(stitch());
    verify(abs(G.m[1][0].u - G.m[0][1].u) < 1e-6);
    uv.all();
    tileNumber = 1012;
    packTile();
    verify(G.m[0][0].u >= 1 && G.m[0][0].v <= 0);
    tileNumber = 1001;
    uv.clear();
    clashes.clear();
    G.m = primitive(2, 1);
    levels = 2;
    G.tool = 0;
    verify(brushStamp(0, .2, .2) && G.m.size() == 16);
    levels = 1;
    auto a = toLab({.23f, .52f, .71f});
    auto b = fromLab(a);
    verify(abs(b[0] - .23f) < .0001);
    float vertices[9] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    ofstream(dir / "triangle.bin", ios::binary)
        .write((char *)vertices, sizeof vertices);
    ofstream(dir / "sample.gltf")
        << R"({"asset":{"version":"2.0"},"buffers":[{"uri":"triangle.bin","byteLength":36}],"bufferViews":[{"buffer":0,"byteLength":36}],"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0]}],"meshes":[{"primitives":[{"attributes":{"POSITION":0}}]}],"nodes":[{"mesh":0},{"mesh":0,"translation":[2,0,0]}],"scenes":[{"nodes":[0,1]}],"scene":0})";
    auto parts = loadParts((dir / "sample.gltf").u8string());
    verify(parts.size() == 2 && parts[0].mesh.size() == 1 &&
           parts[1].mesh[0][0].x > 0);
    ofstream(dir / "sample.fbx") << R"(; FBX 7.4.0 project file
FBXHeaderExtension:  {
 FBXVersion: 7400
}
Objects: {
 Geometry: 1, "Geometry::Triangle", "Mesh" {
  Vertices: *9 { a: 0,0,0,1,0,0,0,1,0 }
  PolygonVertexIndex: *3 { a: 0,1,-3 }
 }
 Model: 2, "Model::Triangle", "Mesh" { Version: 232 }
}
Connections: {
 C: "OO",1,2
 C: "OO",2,0
}
)";
    auto fbx = loadParts((dir / "sample.fbx").u8string());
    verify(fbx.size() == 1 && fbx[0].mesh.size() == 1);
    fs::remove_all(dir);
    book = Book{};
    A = orig;
    G = Viewer{};
    choose(18);
    prior.clear();
    later.clear();
    redraw = true;
  }
  refresh();
  verify((atlas[0] & 255) > (atlas.back() & 255));
  {
    for (auto &[id, key] : defaults)
      verify(owner(key, id).empty());
    verify(owner(ImGuiKey_K, "Atlas / Column").empty());
    verify(!owner(ImGuiKey_1, "Global / Open").empty());
    verify(owner(ImGuiKey_F1, "UV Editor / Vertex") == "Global / Atlas");
    verify(owner(ImGuiKey_3, "UV Editor / Edge") == "UV Editor / Face");
    verify(!important.count("Bottom") && !important.count("Grid") &&
           important.count("Knife"));
    auto dir = fs::temp_directory_path() /
               ("royal-light-" + to_string(random_device{}()));
    verify(fs::create_directory(dir));
    {
      keyPath = (dir / "scoped.keys").u8string();
      keys["UV Editor / Vertex"] = ImGuiKey_K;
      saveKeys();
      keys = defaults;
      readKeys();
      verify(keys.at("UV Editor / Vertex") == ImGuiKey_K &&
             keys.at("3D Preview / Knife") == ImGuiKey_K &&
             keys.at("Atlas / Column") == ImGuiKey_1);
      keys = defaults;
      keyPath.clear();
    }
    auto here = [&](string n) { return (dir / n).u8string(); };
    A.w = 96;
    A.h = 48;
    A.cells[0].metal = .8;
    A.cells[0].rough = .2;
    A.cells[0].glow = .4;
    A.cells[1].metal = .4;
    A.cells[1].rough = .8;
    snprintf(folder, sizeof folder, "%s", dir.u8string().c_str());
    imageFile(here("in.png"), 0, {rgba(17, 34, 51), rgba(81, 96, 134)}, 2, 1);
    Output custom("custom", 19, 20, 21, 22);
    verify(custom.pack(0, 0, 0, 0, 0, rgba(11, 32, 42, 12)) ==
           rgba(11, 32, 42, 12));
    inputs[0].load(here("in.png"));
    inputs[2].load(here("in.png"));
    presetMaps(0);
    outputs.push_back(Output("Test", 5, 4, 6, 8));
    outputs.back().inv[1] = true;
    outputs.back().format = 1;
    writeMaps();
    InputMap read;
    read.load(here("Royal_ORM.png"));
    verify(read.w == 96 && read.h == 48 && read.data[0] == rgba(17, 51, 204) &&
           read.data[96 * 9] == rgba(17, 204, 102));
    read.load(here("Royal_Test.tga"));
    verify(read.data[0] == rgba(204, 204, 102, 17));
    read.load(here("Royal_Normal.png"));
    verify(read.data.back() == rgba(81, 96, 134));
    bool blocked = false;
    try {
      writeMaps();
    } catch (exception &) {
      blocked = true;
    }
    verify(blocked);
    packing = true;
    mapBefore = {outputs, activeMap};
    outputs[0].marked = outputs[2].marked = true;
    bulkEdit(1, 0, 1, 9, true);
    mapCheckpoint();
    verify(outputs[0].ch[1] == 9 && outputs[2].inv[1] && outputs[1].ch[1] == 4);
    undo();
    verify(outputs[0].ch[1] == 1);
    undo(true);
    verify(outputs[0].ch[1] == 9);
    undo();
    mapPast.clear();
    mapFuture.clear();
    packing = false;
    Output demo("test", 0, 1, 2, 3);
    verify(assignChannels(demo, {10, 3, 0}, 2) && demo.ch[2] == 12 &&
           demo.ch[3] == 3);
    verify(assignChannels(demo, {4, 1, 1}, 0) && demo.inv[0] &&
           demo.ch[0] == 4);
    verify(!assignChannels(demo, {22, 3, 0}, 0) && demo.ch[0] == 4);
    verify(assignChannels(demo, {19, 4, 0}, 1) && demo.ch[3] == 22 &&
           !demo.inv[0]);
    auto old = recover;
    recover = here("prefs");
    verify(!suppressed() && rememberNotes(true) && suppressed() &&
           rememberNotes(false) && !suppressed());
    stage.lights[0].power = 3.25;
    rigProfile(true);
    stage.lights[0].power = 0;
    rigProfile(false);
    verify(stage.lights[0].power == 3.25f);
    profile(true);
    presetMaps(1);
    verify(outputs[1].pack(0, rgba(16, 42, 75), 80, 0, 0) ==
           rgba(16, 80, 255, 213));
    profile(false);
    verify(outputs.size() == 5 && outputs.back().inv[1]);
    recover = old;
    for (auto &i : inputs)
      i = {};
    presetMaps(0);
    folder[0] = 0;
    refresh();
    vector<float> fixture(16 * 8 * 3, .1);
    for (int i = 0; i < 128; i++)
      fixture[i * 3] = i % 16 < 8 ? 5 : .1;
    vector<unsigned char> bytes;
    auto cb = [](void *d, void *p, int n) {
      auto &v = *(vector<unsigned char> *)d;
      v.insert(v.end(), (Byte *)p, (Byte *)p + n);
    };
    verify(stbi_write_hdr_to_func(cb, &bytes, 16, 8, 3, fixture.data()));
    ofstream hdr(fs::u8path(here("test.hdr")), ios::binary);
    hdr.write((char *)bytes.data(), bytes.size());
    hdr.close();
    dome.load(here("test.hdr"));
    verify(dome.w == 16 && dome.lookup({-1, 0, 0}, 0).x > 4);
    stage.w = 240;
    stage.h = 120;
    stage.bg = 1;
    stage.shiftX = .125;
    frameStage(120, 60, false);
    auto orig = G.img;
    stage.turn = 180;
    frameStage(120, 60, false);
    verify(orig[0] != G.img[0]);
    stage.turn = 0;
    saveStage(here("shot.png"));
    read.load(here("shot.png"));
    verify(read.w == 240 && read.h == 120 && read.data == G.img);
    for (int i : {0, 15, 30, 60, 90, 105})
      verify((orig[120 * 30 + i] == orig[0]) ==
             (read.data[240 * 60 + 2 * i] == read.data[0]));
    stage.bg = 2;
    frameStage(120, 60, false);
    verify(G.img[0] == 0 && G.img[120 * 30 + 75] >> 24);
    stage.camera = captureCamera();
    stage.fixed = true;
    auto pinned = G.img;
    G.yaw += .8f;
    stage.shiftX = 0;
    frameStage(120, 60, false);
    verify(pinned == G.img);
    stage.fixed = false;
    frameStage(120, 60, false);
    verify(pinned != G.img);
    frameStage(120, 60, false, true);
    verify(pinned == G.img);
    restoreCamera(stage.camera);
    auto lit = G.img;
    for (auto &l : stage.lights)
      l.enabled = false;
    frameStage(120, 60, false);
    verify(lit != G.img);
    auto unlit = G.img;
    Lamp lamp{true, 0, 0, 5, {1, .8, .5}};
    lamp.kind = 1;
    lamp.pos[0] = 0;
    lamp.pos[1] = 0;
    lamp.pos[2] = 4;
    stage.lights = {lamp};
    frameStage(120, 60, false);
    verify(unlit != G.img);
    auto point = G.img;
    stage.lights[0].pos[0] = 3;
    frameStage(120, 60, false);
    verify(point != G.img);
    lamp.kind = 2;
    stage.lights = {lamp};
    frameStage(120, 60, false);
    verify(unlit != G.img);
    stage.lights[0].az = 180;
    frameStage(120, 60, false);
    verify(unlit == G.img);
    stage.lights.clear();
    frameStage(120, 60, false);
    verify(unlit == G.img);
    stage.lights.assign(6, lamp);
    auto savePath = recover;
    recover = here("test-scene");
    rigProfile(true);
    stage.lights.clear();
    rigProfile(false);
    verify(stage.lights.size() == 6 && stage.lights[5].kind == 2 &&
           stage.lights[5].pos[2] == 4);
    recover = savePath;
    Basis camera(Camera{}, 240, 120);
    auto origin = camera.screen({});
    verify(dist2(origin, camera.screen(camera.right - camera.forward)) >
           dist2(origin, camera.screen(camera.right + camera.forward)));

    uv.all();
    verify(fitSelection(0, false, true, 1));
    auto region = A.rects(A.w, A.h)[0];
    for (auto &q : G.m)
      for (auto &v : q)
        verify(v.u > 0 && v.v > 0 && v.u * A.w < region.w &&
               v.v * A.h < region.h);
    G.undo(false);
    verify(fitSelection(0, true, false, 1));
    G.undo(false);
    uv.clear();
    verify(!fitSelection(0, false, true, 1));
    uv.all();
    for (int kind : {4, 5, 6, 7}) {
      uv.project(kind);
      for (auto &q : G.m)
        for (auto v : q)
          verify(isfinite(v.u) && isfinite(v.v) && v.u >= -.51 && v.u <= 1.51 &&
                 v.v >= 0 && v.v <= 1);
      G.undo(false);
    }
    controls.angles = true;
    verify(controls.degrees(38) == 45 && controls.degrees(-31) == -30);
    controls.angles = false;
    uv.clear();
    uv.sel.insert(0);
    uv.original = G.m;
    controls.source = 0;
    controls.vertices = true;
    P dims(512, 512), target;
    auto a = corner(G.m, 0), b = corner(G.m, 1);
    P delta((b.u - a.u) * 512 + 2, (b.v - a.v) * 512 + 3);
    verify(controls.align(delta, 0, dims, target));
    verify(abs(delta.x - (b.u - a.u) * 512) < .001 &&
           abs(delta.y - (b.v - a.v) * 512) < .001);
    controls.vertices = false;
    uv.clear();
    uv.all();
    uv.snap = true;
    axisUV = 1;
    auto before = G.m;
    applyConstrained(P(.25, .5), 1);
    for (int k : uv.sel) {
      auto &v = corner(G.m, k);
      auto &old = corner(before, k);
      verify(v.v == old.v && abs(v.u - old.u - .25) < .006);
    }
    axisUV = 2;
    auto after = G.m;
    applyConstrained(P(.25, .5), 1);
    for (int k : uv.sel) {
      auto &v = corner(G.m, k);
      auto &old = corner(after, k);
      verify(v.u == old.u && abs(v.v - old.v - .5) < .011);
    }
    axisUV = 0;
    uv.snap = false;
    uv.clear();
    G = Viewer{};
    stage = Stage{};
    dome = Dome{};
    A = Atlas{};
    refresh();
    fs::remove_all(dir);
  }
  {
    Atlas grid;
    grid.cells[6 * 3 + 3].lock = true;
    auto b = grid.rects(grid.w, grid.h);
    verify(grid.reweight(0, 1.3, 1.2));
    auto a = grid.rects(grid.w, grid.h);
    verify(a[21].w == b[21].w && a[21].h == b[21].h && a[21].x == b[21].x &&
           a[21].y == b[21].y && a[0].w != b[0].w);
    verify(!grid.reweight(21, 2, 2));
    grid.rows[2] = 1;
    verify(grid.reweight(0, grid.width[0], 1.15));
    verify(grid.rects(grid.w, grid.h)[2].y == a[2].y);
    auto old = G.m;
    G.m = primitive(0, 1);
    uv.clear();
    uv.pick(0, false);
    verify(uv.faces().size() == 1);
    verify(abs(uv.density() - sqrt(2048. * 1024 / 4)) < .001);
    uv.target = 384;
    verify(uv.setDensity());
    verify(abs(uv.density() - 384) < .01);
    uv.all();
    uv.pack();
    for (auto q : G.m)
      for (auto p : q)
        verify(p.u >= 0 && p.v >= 0 && p.u <= 1 && p.v <= 1);
    uv.clear();
    G.m = old;
    G.past.clear();
    Viewer view;
    view.m = primitive(2, 1);
    view.shape = 2;
    view.pitch = view.yaw = 0;
    view.draw(512, 512, atlas, iw, ih, 0, -1);
    verify(knife(view, {260, 3}, {260, 508}, false) == 1 && view.m.size() == 2);
    verify(abs(surface(view.m[0], true) + surface(view.m[1], true) - 1) <
           .0001);
    view.undo(false);
    verify(view.m.size() == 1);
    blade.event(1, {15, 90});
    blade.event(1, {210, 200});
    blade.event(1, {300, 180});
    blade.event(4);
    verify(blade.count == 4 && blade.stopped(3));
    blade.event(2);
    verify(blade.count == 3);
    blade.event(3);
    verify(blade.stopped(2));
    blade.event(5);
    verify(!cutting);
    swap(view, G);
    blade.event(1, {30, 250});
    blade.event(1, {240, 240});
    blade.event(1, {460, 310});
    blade.commit();
    verify(G.m.size() > 1 && G.past.size() == 1);
    double total = 0;
    for (auto &q : G.m)
      total += surface(q, true);
    verify(abs(total - 1) < .001);
    G.undo(false);
    verify(G.m.size() == 1);
    swap(view, G);
    verify(owner(ImGuiKey_K, "3D Preview / Extrude") == "3D Preview / Knife");
    verify(owner(ImGuiKey_K, "3D Preview / Knife").empty());
  }
  for (int op = 0; op < 4; op++) {
    auto m = primitive(0, 1);
    verify(stamp(m, 0, op, .45, .32));
    int counts[] = {9, 10, 18, 10};
    verify(m.size() == counts[op]);
    if (op == 1 || op == 2)
      verify(m[0][0].z > 1.31);
    if (op == 2 || op == 3)
      verify(abs(m[0][0].x) < .9);
    if (op == 0)
      verify(abs(m[0][2].x) < .001);
  }
  for (int f = 0; f < 4; f++) {
    auto tmp = fs::temp_directory_path() /
               ("royaltmp-" + to_string(random_device{}()) + suffix[f]);
    saveFile(tmp.u8string(), f, A, G, 0);
    Atlas probe;
    Viewer vm;
    openFile(tmp.u8string(), probe, vm, "");
    if (f == 3)
      verify(probe.render(iw, ih) == atlas);
    else
      verify(probe.cells[0].base[0] > .6);
    fs::remove(tmp);
  }
  G.draw(300, 300, atlas, iw, ih, 0, -1);
  verify(G.hits[45150] >= 0);
  auto path = fs::temp_directory_path() /
              ("re-test-" + to_string(random_device{}()) + ".recolor");
  stage.camera.fov = 51;
  saveFile(path.u8string(), 4, A, G, 0);
  stage.camera.fov = 60;
  Atlas a;
  Viewer v;
  openFile(path.u8string(), a, v, "");
  verify(stage.camera.fov == 51);
  stage.camera.fov = 45;
  verify(a.render(iw, ih) == atlas && v.m.size() == 54);
  A.seed = 789;
  saveFile(path.u8string(), 4, A, G, 0);
  openFile(path.u8string(), a, v, "");
  verify(a.seed == 789);
  {
    ifstream stream(path, ios::binary);
    char sig[8];
    stream.read(sig, 8);
    verify(!memcmp(sig, "RENAT003", 8));
  }
  auto prev = recover;
  recover = path.u8string() + ".test-recent";
  rememberFile("a");
  rememberFile("b");
  rememberFile("a");
  recent.clear();
  readRecent();
  verify(recent.size() == 2 && recent[0] == "a");
  recent.clear();
  verify(file(false, 0, false, path.u8string()) &&
         currentPath == path.u8string());
  A.seed = 642;
  verify(file(true, 4, false, currentPath));
  A.seed = 0;
  verify(file(false, 0, false, recent.front()) && A.seed == 642);
  recent.clear();
  currentPath.clear();
  fs::remove(fs::u8path(recover + ".recent"));
  recover = prev;
  fs::remove(path);
  A.cols[1] = 1;
  auto c = A.cells[A.r].base;
  A.randomize();
  verify(c == A.cells[A.r].base);
  A = Atlas();
  redraw = true;
}

#undef verify
bool testing = false, run = true;
int frame = 0;
exception_ptr failure;
SDL_Window *win = nullptr;
uint32_t initializeStudio();
uint32_t closeStudio();
uint32_t nativePort(uint32_t op) noexcept {
  try {
    if (op == 3)
      return initializeStudio();
    if (op == 4)
      return closeStudio();
    auto &io = I::GetIO();
    if (failure)
      return 0;
    if (op == 0) {
      if (!run)
        return 0;
      SDL_Event e;
      while (SDL_PollEvent(&e)) {
        ImGui_ImplSDL2_ProcessEvent(&e);
        if (e.type == SDL_QUIT || (e.type == SDL_WINDOWEVENT &&
                                   e.window.event == SDL_WINDOWEVENT_CLOSE))
          run = false;
        if (e.type == SDL_DROPFILE) {
          auto ext = fs::u8path(e.drop.file).extension().string();
          for (auto &c : ext)
            c = tolower((unsigned char)c);
          if (ext == ".obj" || ext == ".fbx" || ext == ".gltf" ||
              ext == ".glb") {
            changeMode(true);
            objFile(false, e.drop.file);
          } else if (ext == ".hdr" || ext == ".HDR") {
            try {
              dome.load(e.drop.file);
              changeMode(true);
              rendering = true;
            } catch (exception &err) {
              status = err.what();
            }
          } else
            file(false, 0, false, e.drop.file);
          SDL_free(e.drop.file);
        }
      }
      if (testing && frame == 1) {
        A.cells[anchor].stops = {{.18f, {1, .85f, .1f}},
                                 {.72f, {.1f, .48f, .21f}}};
        redraw = true;
      }
      if (testing && frame == 3) {
        A.cells[anchor].stops.clear();
        redraw = true;
        changeMode(true);
      }
      ImGui_ImplSDLRenderer2_NewFrame();
      ImGui_ImplSDL2_NewFrame();
      // Inject pointer events through Dear ImGui, exercising the same hit
      // buffer and click/drag handlers as the native SDL event loop.
      if (testing && frame >= 6 && frame <= 29) {
        int step = (frame - 6) % 6, op = (frame - 6) / 6;
        if (step == 0) {
          G.tool = op;
          G.m = primitive(0, 3);
          G.past.clear();
          G.future.clear();
        }
        io.AddMousePosEvent(485 + (step >= 3 && op == 3 ? 30 : 0),
                            392 - (step >= 3 ? 32 : 0));
        if (step == 2)
          io.AddMouseButtonEvent(0, true);
        if (step == 4)
          io.AddMouseButtonEvent(0, false);
        if (step == 5) {
          int counts[] = {57, 58, 66, 58};
          if (G.m.size() != counts[op] || G.past.size() != 1)
            throw runtime_error("Pointer brush failed " + to_string(op));
          if (op == 1) {
            bool dragged = false;
            for (int i = 0; i < 54; i++)
              for (auto v : G.m[i])
                if (v.z > 1.35)
                  dragged = true;
            if (!dragged)
              throw runtime_error("Drag depth not applied");
          }
          G.undo(false);
          if (G.m.size() != 54)
            throw runtime_error("Undo failure");
          G.undo(true);
          if (G.m.size() != counts[op])
            throw runtime_error("Redo failure");
        }
      }
      if (testing && frame >= 30) {
        if (frame == 160 || frame == 161)
          io.AddKeyEvent(ImGuiKey_Escape, frame == 160);
        if (frame == 163) {
          changeMode(false);
          packing = true;
          presetMaps(0);
        }
        if (frame == 165)
          io.AddMousePosEvent(dragStart.x, dragStart.y);
        if (frame == 166)
          io.AddMouseButtonEvent(0, true);
        if (frame == 167)
          io.AddMousePosEvent(dragStart.x + 14, dragStart.y);
        if (frame == 168)
          io.AddMousePosEvent(dragEnd.x, dragEnd.y);
        if (frame == 170)
          io.AddMouseButtonEvent(0, false);
        if (frame == 172 && outputs[0].ch[1] != 4)
          throw runtime_error("Drag and drop packing failed");
        if (frame == 172) {
          undo();
          if (outputs[0].ch[1] != 1)
            throw runtime_error("Undo drop failed");
          undo(true);
          if (outputs[0].ch[1] != 4)
            throw runtime_error("Redo drop failed");
        }
        static P gizmoStart;
        if (frame == 174) {
          changeMode(true);
          rendering = true;
          stage = Stage{};
          restoreCamera(Camera{});
          stage.lights[0].kind = 1;
          stage.lights[0].pos[0] = -.9;
          stage.lights[0].pos[1] = .8;
          stage.lights[0].pos[2] = 1.5;
          stage.guides = true;
        }
        if (frame == 176) {
          gizmoStart = lightTestPoint;
          io.AddMousePosEvent(gizmoStart.x, gizmoStart.y);
        }
        if (frame == 177)
          io.AddMouseButtonEvent(0, true);
        if (frame == 178)
          io.AddMousePosEvent(gizmoStart.x + 28, gizmoStart.y);
        if (frame == 180)
          io.AddMouseButtonEvent(0, false);
        if (frame == 181) {
          auto &l = stage.lights[0];
          if (l.pos[0] <= -.89f || l.pos[1] != .8f || l.pos[2] != 1.5f)
            throw runtime_error("X handle failed");
          float yaw = G.yaw;
          orbitWorld({100, 900}, true);
          if (abs(G.yaw - yaw - .18f) > .001 || G.pitch > 1.571f)
            throw runtime_error("Precision orbit failed");
        }
        if (frame == 77) {
          keys = defaults;
          io.AddMousePosEvent(10, 10);
        }
        if (frame >= 78 && frame < 128) {
          int section = (frame - 78) / 10, t = (frame - 78) % 10;
          ImGuiKey tabs[] = {ImGuiKey_None, ImGuiKey_F5, ImGuiKey_F3,
                             ImGuiKey_F2, ImGuiKey_F1};
          if (t < 2) {
            if (section)
              io.AddKeyEvent(tabs[section], !t);
          } else {
            int i = (t - 2) / 2;
            auto key = ImGuiKey(ImGuiKey_1 + i);
            io.AddKeyEvent(key, !(t % 2));
            if (t % 2) {
              float yaw[] = {0, -float(PI) / 2, 0, -.49f},
                    pitch[] = {0, 0, -float(PI) / 2, -.33f};
              bool ok =
                  section == 0   ? packing && solo == i + 1
                  : section == 1 ? rendering && abs(G.yaw - yaw[i]) < .001 &&
                                       abs(G.pitch - pitch[i]) < .001
                  : section == 2 ? isUV && uv.mode == i
                  : section == 3
                      ? workspace() == "3D Preview" && G.material == min(i, 2)
                      : workspace() == "Atlas" && scope == i;
              if (!ok)
                throw runtime_error("Context mismatch at frame " +
                                    to_string(frame) + " in " + workspace());
            }
          }
        }
        if (frame >= 133 && frame < 150)
          io.DeltaTime = .025f;
        if (frame == 133)
          io.AddMousePosEvent(testSlider.x, testSlider.y);
        if (frame == 134 || frame == 136)
          io.AddMouseButtonEvent(0, true);
        if (frame == 135 || frame == 137)
          io.AddMouseButtonEvent(0, false);
        if (frame == 138) {
          if (!I::GetCurrentContext()->TempInputId)
            throw runtime_error("Double click did not activate input");
          io.AddInputCharactersUTF8("0.375");
        }
        if (frame == 139)
          io.AddKeyEvent(ImGuiKey_Enter, true);
        if (frame == 140)
          io.AddKeyEvent(ImGuiKey_Enter, false);
        if (frame == 141) {
          if (abs(A.cells[anchor].top - .375f) > .00001f)
            throw runtime_error("Exact slider value " +
                                to_string(A.cells[anchor].top));
          io.AddMousePosEvent(testFiles.x, testFiles.y);
        }
        if (frame == 146 || frame == 153)
          io.AddKeyEvent(ImGuiKey_Escape, true);
        if (frame == 147 || frame == 154)
          io.AddKeyEvent(ImGuiKey_Escape, false);
        if (frame == 149)
          showNotes = true;
        if (frame == 156)
          gallery = true;
        if ((frame == 152 || frame == 159) &&
            I::GetCurrentContext()->OpenPopupStack.empty())
          throw runtime_error("Missing dialog");
        if (frame == 142)
          io.AddMouseButtonEvent(0, true);
        if (frame == 143)
          io.AddMouseButtonEvent(0, false);
        if (frame == 145 && I::GetCurrentContext()->OpenPopupStack.empty())
          throw runtime_error("Files menu failed");
        if (frame == 128)
          io.AddMousePosEvent(44, 188 + menuHeight);
        if (frame == 130 && hoverKey != binding(ImGuiKey_1))
          throw runtime_error("Missing hover shortcut");
        if (frame == 131)
          io.AddKeyEvent(ImGuiKey_K, true);
        if (frame == 132) {
          io.AddKeyEvent(ImGuiKey_K, false);
          if (is3 || packing)
            throw runtime_error("Inactive brush switched tabs");
        }
        if (frame == 70)
          io.AddKeyEvent(ImGuiKey_F5, true);
        if (frame == 71) {
          io.AddKeyEvent(ImGuiKey_F5, false);
          if (!rendering)
            throw runtime_error("Render shortcut");
        }
        if (frame == 73) {
          io.AddKeyEvent(ImGuiMod_Ctrl, true);
          io.AddKeyEvent(ImGuiMod_Shift, true);
          io.AddKeyEvent(ImGuiKey_E, true);
        }
        if (frame == 74) {
          for (int i = 0; i < int(A.cells.size()); i++) {
            A.cells[i].rough = .15 + .8 * (i % 6) / 5.;
            A.cells[i].metal = .1 + .9 * (i / 6) / 11.;
          }
          redraw = true;
          if (!packing)
            throw runtime_error("Maps shortcut");
          io.AddKeyEvent(ImGuiKey_E, false);
          io.AddKeyEvent(ImGuiMod_Ctrl, false);
          io.AddKeyEvent(ImGuiMod_Shift, false);
          activeMap = 1;
        }
        if (frame == 30) {
          G.m = primitive(0, 3);
          G.past.clear();
          G.future.clear();
          G.tool = 4;
          G.wire = true;
        }
        if (frame == 31)
          io.AddMousePosEvent(470, 100);
        if (frame == 32)
          io.AddMouseButtonEvent(0, true);
        if (frame == 33)
          io.AddMousePosEvent(620, 700);
        if (frame == 34) {
          io.AddMouseButtonEvent(0, false);
        }
        if (frame == 35) {
          io.AddKeyEvent(ImGuiKey_Enter, true);
        }
        if (frame == 36) {
          io.AddKeyEvent(ImGuiKey_Enter, false);
          if (G.m.size() <= 54)
            throw runtime_error("Knife gesture " + status + " " +
                                to_string(blade.count) + " " +
                                to_string(blade.cursor.x));
          G.undo(false);
          io.AddKeyEvent(ImGuiKey_F3, true);
        }
        if (frame == 37) {
          io.AddKeyEvent(ImGuiKey_F3, false);
          if (!isUV)
            throw runtime_error("UV shortcut");
          uv.all();
          uv.pack();
          uv.clear();
          uv.pick(0, false);
        }
        if (frame == 39)
          io.AddKeyEvent(ImGuiKey_2, true);
        if (frame == 40) {
          io.AddKeyEvent(ImGuiKey_2, false);
          if (!isUV || uv.mode != 1)
            throw runtime_error("UV edge shortcut");
          changeMode(false);
          scope = 1;
          io.AddMousePosEvent(44, 188 + menuHeight);
        }
        if (frame == 41) {
          io.AddKeyEvent(ImGuiMod_Ctrl, true);
          io.AddMouseButtonEvent(0, true);
        }
        if (frame >= 41 && frame <= 58)
          io.DeltaTime = .1;
        if (frame == 58) {
          if (editing != "Atlas / Column")
            throw runtime_error("Long press: " + editing);
          io.AddMouseButtonEvent(0, false);
          io.AddKeyEvent(ImGuiMod_Ctrl, false);
        }
        if (frame == 60)
          io.AddKeyEvent(ImGuiKey_2, true);
        if (frame == 61) {
          if (pending != ImGuiKey_2 || owner(pending, editing) != "Atlas / Row")
            throw runtime_error("Conflict test");
          io.AddKeyEvent(ImGuiKey_2, false);
        }
        if (frame == 62)
          io.AddKeyEvent(ImGuiKey_F11, true);
        if (frame == 63)
          io.AddKeyEvent(ImGuiKey_F11, false);
        if (frame == 65)
          io.AddMousePosEvent(applyCenter.x, applyCenter.y);
        if (frame == 66)
          io.AddMouseButtonEvent(0, true);
        if (frame == 67)
          io.AddMouseButtonEvent(0, false);
        if (frame == 68) {
          if (keys["Atlas / Column"] != ImGuiKey_F11 || !editing.empty())
            throw runtime_error("Apply binding");
          io.AddKeyEvent(ImGuiKey_F11, true);
        }
        if (frame == 69) {
          io.AddKeyEvent(ImGuiKey_F11, false);
          if (scope != 0)
            throw runtime_error("Rebound Column");
        }
      }
      if (testing) {
        if (frame == 182) {
          changeMode(false);
          paletteUI::request = true;
          io.AddMousePosEvent(5, 5);
        }
        if (frame == 183) {
          paletteUI::draft = Harmony{};
          paletteUI::draft.generate();
          io.AddMousePosEvent(paletteUI::wheelCenter.x + 88,
                              paletteUI::wheelCenter.y);
        }
        if (frame == 184)
          io.AddMouseButtonEvent(0, true);
        if (frame == 185)
          io.AddMousePosEvent(paletteUI::wheelCenter.x + 92,
                              paletteUI::wheelCenter.y - 32);
        if (frame == 186)
          io.AddMouseButtonEvent(0, false);
        if (frame == 187) {
          if (abs(paletteUI::draft.hue - .947f) > .01f)
            throw runtime_error("Palette drag failed");
          for (int i = 0; i < 3; i++) {
            paletteUI::scope = i;
            paletteUI::draft.rule = i + 1;
            paletteUI::draft.name = i == 0   ? "Royal dusk"
                                    : i == 1 ? "Crown gold"
                                             : "Studio rose";
            paletteUI::draft.generate();
            book.palettes.push_back(paletteUI::draft);
          }
          paletteUI::scope = 0;
          paletteUI::draft.rule = 2;
          paletteUI::draft.name = "Crimson garden";
          paletteUI::draft.generate();
        }
      }
      I::NewFrame();

      return 1;
    }
    if (op == 1)
      return beginWorkspace();
    if (op >= 30)
      viewport(op);
    else if (op >= 20)
      inspector(op);
    else if (op >= 10)
      sideBar(op);
    else if (op == 2) {
      I::Render();
      SDL_SetRenderDrawColor(renderer, 14, 14, 16, 255);
      SDL_RenderClear(renderer);
      ImGui_ImplSDLRenderer2_RenderDrawData(I::GetDrawData(), renderer);
      if (testing &&
          (frame == 2 || frame == 5 || frame == 22 || frame == 33 ||
           frame == 38 || frame == 53 || frame == 61 || frame == 72 ||
           frame == 189 || frame == 175 || frame == 76 || frame == 129 ||
           frame == 151 || frame == 158 || frame == 145 || frame == 64)) {
        Image im(W * H);
        SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ABGR8888,
                             im.data(), W * 4);
        imageFile(frame == 189   ? "Harmony.png"
                  : frame == 175 ? "Light.png"
                  : frame == 151 ? "Notes.png"
                  : frame == 158 ? "Variations.png"
                  : frame == 145 ? "Files.png"
                  : frame == 129 ? "Hover.png"
                  : frame == 72  ? "Render.png"
                  : frame == 76  ? "Maps.png"
                  : frame == 33  ? "Knife.png"
                  : frame == 38  ? "UV.png"
                  : frame == 53  ? "Holding.png"
                  : frame == 61  ? "Conflict.png"
                  : frame == 64  ? "Shortcut.png"
                  : frame == 22  ? "Bevel.png"
                  : is3          ? "Preview.png"
                                 : "Atlas.png",
                  0, im, W, H);
      }
      SDL_RenderPresent(renderer);
      if (testing && ++frame > 189)
        run = false;
      SDL_Delay(5);
    }
    return 1;
  } catch (...) {
    failure = current_exception();
    return 0;
  }
}
uint32_t initializeStudio() {
  SDL_SetMainReady();
  if (testing)
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER))
    return 1;
  win = SDL_CreateWindow(
      "RE Color Palette Gen    /    Royal Entertainment",
      SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1360, 790,
      SDL_WINDOW_RESIZABLE | (testing ? SDL_WINDOW_HIDDEN : 0));
  if (!win)
    return 2;
  SDL_SetWindowMinimumSize(win, 1050, 650);
  renderer = SDL_CreateRenderer(win, -1,
                                testing ? SDL_RENDERER_SOFTWARE
                                        : SDL_RENDERER_ACCELERATED |
                                              SDL_RENDERER_PRESENTVSYNC);
  if (!renderer)
    renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
  if (!renderer)
    return 3;
  if (auto path = SDL_GetPrefPath("Royal Entertainment", "RE Atlas")) {
    recover = string(path) + "Backup.recolor";
    SDL_free(path);
  }
  I::CreateContext();
  auto &io = I::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  for (auto f : {"C:/Windows/Fonts/segoeui.ttf",
                 "/System/Library/Fonts/Supplemental/Arial.ttf",
                 "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
                 "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"})
    if (ifstream(f).good()) {
      io.Fonts->AddFontFromFileTTF(f, 15);
      break;
    }
  style();
  if (!testing) {
    keyPath = recover + ".keys05";
    readKeys();
    readRecent();
    paletteUI::loadLibrary();
    hideNotes = suppressed();
    showNotes = !hideNotes;
  }
  ImGui_ImplSDL2_InitForSDLRenderer(win, renderer);
  ImGui_ImplSDLRenderer2_Init(renderer);
  Image sphere(122 * 106);
  for (int y = 0; y < 106; y++)
    for (int x = 0; x < 122; x++) {
      double dx = (x - 61.) / 49, dy = (y - 53.) / 49,
             z = 1 - dx * dx - dy * dy;
      if (z < 0)
        continue;
      double v = max(.09, -.4 * dx - .65 * dy + .65 * sqrt(z)),
             shine =
                 90 * pow(max(0., -.28 * dx - .43 * dy + .858 * sqrt(z)), 26.);
      sphere[y * 122 + x] =
          rgba(42 + 160 * v + shine, 16 + 54 * v + shine, 13 + 39 * v + shine);
    }
  ball.update(sphere, 122, 106);
  presetMaps(0);
  choose(18);
  if (testing)
    test();

  return 0;
}
uint32_t closeStudio() {
  ImGui_ImplSDLRenderer2_Shutdown();
  ImGui_ImplSDL2_Shutdown();
  I::DestroyContext();
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(win);
  SDL_Quit();
  return 0;
}

int main(int argc, char **argv) {
  testing = argc > 1 && string(argv[1]) == "--test";
  auto result = atlas_run(reinterpret_cast<uintptr_t>(&nativePort));
  if (failure)
    rethrow_exception(failure);
  if (blood_last_trap_code())
    throw runtime_error(blood_last_trap_msg());
  return int(result);
}
