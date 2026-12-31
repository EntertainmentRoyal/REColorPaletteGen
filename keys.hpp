#pragma once
#include "imgui_internal.h"
#include <map>
#include <iomanip>
#include <fstream>
using KeyCombo = ImGuiKeyChord;
using KeyMap = map<string, KeyCombo>;
const KeyMap previousDefaults = {
    {"Column", ImGuiKey_1},
    {"Row", ImGuiKey_2},
    {"Cell", ImGuiKey_3},
    {"All", ImGuiKey_4},
    {"Lock / Unlock", ImGuiKey_L},
    {"Open", ImGuiMod_Ctrl | ImGuiKey_O},
    {"Save project", ImGuiMod_Ctrl | ImGuiKey_S},
    {"Save as", ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S},
    {"Undo", ImGuiMod_Ctrl | ImGuiKey_Z},
    {"Redo", ImGuiMod_Ctrl | ImGuiKey_Y},
    {"Fit", ImGuiKey_Z},
    {"Atlas", ImGuiKey_F1},
    {"3D Preview", ImGuiKey_F2},
    {"UV Editor", ImGuiKey_F3},
    {"Knife", ImGuiKey_K},
    {"Extrude", ImGuiMod_Shift | ImGuiKey_E},
    {"Bevel", ImGuiKey_B},
    {"Inset", ImGuiKey_I},
    {"Subdivide", ImGuiKey_D},
    {"Wireframe", ImGuiKey_F4},
    {"Randomize", ImGuiMod_Shift | ImGuiKey_R},
    {"Move UV", ImGuiKey_W},
    {"Rotate UV", ImGuiKey_E},
    {"Scale UV", ImGuiKey_R},
    {"Render", ImGuiKey_F5},
    {"Maps", ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_E},
    {"Horizontal", ImGuiKey_F6},
    {"Vertical", ImGuiKey_F7},
    {"Free", ImGuiKey_F8},
    {"Save render", ImGuiKey_F9},
    {"Write maps", ImGuiKey_F10},
    {"Island", ImGuiKey_5},
    {"Checker", ImGuiKey_C},
    {"Pixel snap", ImGuiKey_S},
    {"Deselect", ImGuiMod_Ctrl | ImGuiKey_D},
    {"Grid", ImGuiKey_G},
    {"Pack islands", ImGuiMod_Ctrl | ImGuiKey_P},
    {"Keys", ImGuiMod_Ctrl | ImGuiKey_K},
    {"Float", ImGuiMod_Ctrl | ImGuiKey_F},
    {"Load HDRI", ImGuiMod_Ctrl | ImGuiKey_H},
    {"Select UVs", ImGuiMod_Ctrl | ImGuiKey_A}};
extern bool rendering, packing;
string workspace() {
  return packing     ? "Maps"
         : rendering ? "Render"
         : isUV      ? "UV Editor"
         : is3       ? "3D Preview"
                     : "Atlas";
}
bool sharedCommand(const string &id) {
  static const set<string> common = {
      "Open", "Save as", "Save project", "Undo",      "Redo",
      "Fit",  "Atlas",   "3D Preview",   "UV Editor", "Render",
      "Maps", "Keys",    "Float"};
  return common.count(id);
}
string qualified(const string &id) {
  return (sharedCommand(id) ? string("Global") : workspace()) + " / " + id;
}
string contextOf(const string &name) {
  return name.substr(0, name.find(" / "));
}
string actionOf(const string &name) {
  return name.substr(name.find(" / ") + 3);
}
bool inContext(const string &name) {
  auto area = contextOf(name);
  return area == "Global" || area == workspace();
}
const KeyMap defaults = [] {
  KeyMap m;
  for (auto &[id, combo] : previousDefaults) {
    static const set<string> atlas = {
        "Column", "Row", "Cell", "All", "Lock / Unlock", "Randomize", "Grid"};
    static const set<string> preview = {"Knife", "Extrude",   "Bevel",
                                        "Inset", "Subdivide", "Wireframe"};
    string area = sharedCommand(id)                          ? "Global"
                  : atlas.count(id)                          ? "Atlas"
                  : preview.count(id)                        ? "3D Preview"
                  : id == "Load HDRI" || id == "Save render" ? "Render"
                  : id == "Write maps"                       ? "Maps"
                                                             : "UV Editor";
    m[area + " / " + id] = combo;
  }
  auto numbers = [&](string area, initializer_list<string> labels) {
    int code = ImGuiKey_1;
    for (auto &label : labels)
      m[area + " / " + label] = code++;
  };
  numbers("UV Editor", {"Vertex", "Edge", "Face", "Island"});
  numbers("3D Preview", {"Clay", "Atlas mapping", "Solid color"});
  numbers("Render", {"Front", "Side", "Top view", "Three quarter"});
  numbers("Maps", {"R", "G", "B", "A"});
  m["Maps / RGB"] = ImGuiKey_0;
  m["UV Editor / Angle snap"] = ImGuiKey_A;
  m["UV Editor / Vertex snap"] = ImGuiKey_V;
  m["Render / Fixed camera"] = ImGuiKey_Keypad0;
  m["Render / Capture view"] = ImGuiMod_Ctrl | ImGuiKey_Keypad0;
  m["UV Editor / Fit cell"] = ImGuiMod_Alt | ImGuiKey_1;
  m["UV Editor / Fit column"] = ImGuiMod_Alt | ImGuiKey_2;
  m["Atlas / Variations"] = ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_R;
  return m;
}();
KeyMap keys = defaults, legacyKeys;
string hoverKey;
ImVec2 applyCenter;
string keyPath, requestKey, editing, fire, holding;
int pending = -1;
bool listen = false, listKeys = false;
map<string, string> help = {
    {"Render", "Light the current mesh and export a clean camera frame."},
    {"Maps",
     "Route material channels into texture files and preview the result."},
    {"Write maps", "Write all enabled textures at atlas resolution."},
    {"Load HDRI", "Choose an equirectangular Radiance .hdr environment."},
    {"Horizontal", "Constrain UV movement and scaling to U."},
    {"Vertical", "Constrain UV movement and scaling to V."},
    {"Atlas",
     "Create a color sheet. Choose a row, column or cell, then edit its ramp."},
    {"3D Preview",
     "Test the sheet on a mesh. Alt + middle drag orbits the view."},
    {"UV Editor", "Edit texture coordinates on the left and inspect the result "
                  "on the right."},
    {"Knife", "Click a path. Enter commits all segments. Esc cancels."},
    {"Cut through", "Include hidden faces along the cut."},
    {"Extrude", "Pull a face along its normal. Alt reverses depth."},
    {"Inset", "Drag sideways to shrink the inner quad."},
    {"Bevel", "Drag vertically for height and horizontally for rim width."},
    {"Subdivide", "Split one face into four flat quads."},
    {"Divide all", "Split every face into four without smoothing."},
    {"Rebuild", "Replace the edited mesh with a fresh primitive."},
    {"Column", "Click to select the entire vertical strip."},
    {"Row", "Click to select a horizontal band."},
    {"Cell", "Click a single swatch. Ctrl adds and Shift selects a range."},
    {"All", "Select every swatch. Locked areas stay protected."},
    {"Lock / Unlock",
     "Freeze selected colors and layout boundaries. Repeat to unlock."},
    {"Seed", "Enter a number to reproduce a palette."},
    {"Randomize", "Cycle the seed and recolor unlocked cells."},
    {"Col weight",
     "Allocate horizontal space relative to nearby unlocked columns."},
    {"Cell height", "Allocate vertical space between locked boundaries."},
    {"Resolution", "Choose a texture size. Changes require unlocked geometry."},
    {"Inset px",
     "Repeat edge colors inside each swatch to reduce texture bleed."},
    {"Reset theme", "Restore the original graphite and amber colors."},
    {"Reset shortcuts", "Restore all factory key bindings."},
    {"Keys", "Inspect or edit commands and detect duplicate keys."},
    {"Fit", "Frame the active workspace and reset its view."},
    {"Undo", "Revert the last edit in this workspace."},
    {"Redo", "Reapply the edit just undone."},
    {"Export", "Write the selected output channel at full resolution."},
    {"Atlas mapping", "Wrap the generated atlas over the preview mesh."},
    {"Wireframe", "Show face boundaries over the shaded model."},
    {"Move UV", "Drag selected UV points. Hold Ctrl to add, Alt to remove."},
    {"Scale UV", "Drag upward to expand the selection about its center."},
    {"Rotate UV", "Drag sideways to rotate around the selection center."},
    {"Apply density",
     "Scale complete selected faces to the specified pixels per meter."},
    {"Measure", "Copy the measured density into the target field."},
    {"Pack islands", "Fit selected islands in separate tiles inside 0 to 1."},
    {"Weld", "Average selected UVs on matching mesh vertices."},
    {"Relax", "Smooth interior UV points while preserving boundaries."},
    {"Auto seams",
     "Project faces on their dominant axis and pack the resulting islands."},
    {"Load OBJ",
     "Replace the preview mesh using OBJ vertices and texture coordinates."},
    {"Save OBJ", "Export the mesh with edited texture coordinates."},
    {"Top", "Mix the base toward the highlight color."},
    {"Bottom", "Mix the base toward the shadow color."},
    {"Center", "Set the height at which the ramp reaches the base color."},
    {"Key power", "Adjust the main directional light."},
    {"Roughness", "Increase roughness to broaden and soften highlights."},
    {"Triplanar", "Blend three projections according to face orientation."},
    {"Grid", "Overlay cell boundaries without changing the output."}};
string owner(int code, const string &except = "") {
  if (code > 0)
    for (auto &[id, c] : keys)
      if (id != except && c == code &&
          (contextOf(except) == "Global" || contextOf(id) == "Global" ||
           contextOf(except) == contextOf(id)))
        return id;
  return "";
}
string binding(int c) { return c > 0 ? I::GetKeyChordName(c) : "Unassigned"; }
void saveKeys() {
  if (keyPath.empty())
    return;
  ofstream out(fs::u8path(keyPath));
  for (auto &[id, c] : legacyKeys)
    out << quoted("Legacy / " + id) << " " << c << "\n";
  for (auto &[id, c] : keys)
    out << quoted(id) << " " << c << "\n";
  if (!out)
    status = "Cannot save shortcut preferences";
}
void readKeys() {
  bool legacy = !fs::exists(fs::u8path(keyPath));
  ifstream f(fs::u8path(legacy ? recover + ".keys04" : keyPath));
  KeyMap temp;
  string id;
  int c;
  while (f >> quoted(id) >> c) {
    int key = c & 0xfff;
    if (c == 0 || (c > 0 && c <= 65535 && key >= ImGuiKey_Tab &&
                   key < ImGuiKey_GamepadStart))
      temp[id] = c;
  }
  if (!legacy) {
    // Respect existing custom keys when introducing new defaults.
    for (auto &[name, code] : temp)
      if (code && !legacy && name.find(" / ") != string::npos) {
        auto conflict = owner(code, name);
        while (!conflict.empty() && !temp.count(conflict)) {
          keys[conflict] = 0;
          conflict = owner(code, name);
        }
      }
    for (auto &[name, code] : temp)
      if (name.find(" / ") != string::npos) {
        if (contextOf(name) == "Legacy")
          legacyKeys[actionOf(name)] = code;
        else
          keys[name] = code;
      }
    return;
  }
  // Move old custom bindings into the command's workspace. Old preferences
  // also recorded unassigned widgets, including newly numbered tools.
  for (auto &[id, code] : temp) {
    auto prior = previousDefaults.find(id);
    if (prior == previousDefaults.end() ? !code : prior->second == code)
      continue;
    bool known = false;
    for (auto &[name, initial] : defaults)
      if (actionOf(name) == id) {
        known = true;
        auto collision = owner(code, name);
        while (!collision.empty()) {
          keys[collision] = 0;
          collision = owner(code, name);
        }
        keys[name] = code;
      }
    if (!known)
      legacyKeys[id] = code;
  }
}
void showcase(string id) {
  auto d = I::GetWindowDrawList();
  P a = I::GetCursorScreenPos();
  float t = (1 - cos(I::GetTime() * 3.5)) * .5;
  I::Dummy({238, 52});
  d->AddRectFilled(a, a + P(238, 52), rgba(27, 28, 31), 4);
  auto rect = [&](float x, float y, float w, float h, ImU32 c) {
    d->AddRectFilled(a + P(x, y), a + P(x + w, y + h), c, 2);
  };
  if (id == "Knife" || id == "Bevel" || id == "Extrude" || id == "Subdivide" ||
      id == "Inset") {
    rect(90, 8, 59, 36, rgba(156, 68, 45));
    if (id == "Knife") {
      d->AddLine(a + P(77, 42), a + P(77 + 86 * t, 42 - 32 * t), amber, 2);
    } else if (id == "Subdivide") {
      rect(119, 8, 2, 36 * t, amber);
      rect(90, 25, 59 * t, 2, amber);
    } else {
      float k = id == "Extrude" ? 0 : t * 10;
      P l = a + P(90 + k, 8 + k), r = a + P(149 - k, 44 - k);
      if (id != "Inset") {
        l += P(17, -7) * t;
        r += P(17, -7) * t;
      }
      d->AddRect(l, r, amber, 2, 0, 2);
      d->AddLine(a + P(90, 44), P(l.x, r.y), amber);
      d->AddLine(a + P(149, 8), P(r.x, l.y), amber);
    }
  } else if (id.find("UV") != string::npos ||
             id.find("density") != string::npos || id == "Pack islands") {
    float x = id == "Move UV" ? 50 * t : 0;
    d->AddRect(a + P(70 + x, 11), a + P(136 + x, 42), textCol);
    P mid = a + P(103 + x, 26);
    float angle = id == "Rotate UV" ? t : 0;
    P corner[4];
    for (int i = 0; i < 4; i++) {
      float theta = angle + PI * .5 * i + .7854;
      corner[i] = mid + P(cos(theta), sin(theta)) *
                            (id == "Scale UV" ? 9 + 16 * t : 18);
    }
    d->AddQuad(corner[0], corner[1], corner[2], corner[3], amber, 2);
  } else if (id == "Column" || id == "Row" || id == "Cell" || id == "All" ||
             id == "Randomize") {
    for (int i = 0; i < 8; i++)
      for (int j = 0; j < 3; j++)
        rect(9 + 28 * i, 6 + 14 * j, 25, 12,
             (id == "Column" ? i == int(t * 7)
              : id == "Row"  ? j == 1
                             : id == "All" || i == 3 && j == 1)
                 ? amber
                 : rgba(70 + i * 12, 70 + j * 16, 90));
  } else {
    rect(17, 21, 204, 9, rgba(77, 77, 80));
    rect(17, 21, 204 * t, 9, amber);
    d->AddCircleFilled(a + P(17 + 204 * t, 25), 6, textCol);
  }
}
const set<string> important = {
    "Knife",       "Bevel",      "Extrude",       "Inset",         "Subdivide",
    "Cut through", "Divide all", "Lock / Unlock", "Apply density", "Move UV",
    "Scale UV",    "Rotate UV",  "Pack islands",  "Weld",          "Auto seams",
    "Relax",       "Maps",       "Render",        "Horizontal",    "Vertical",
    "Write maps",  "Load HDRI"};
bool hint(string id, const string &detail = "") {
  if (id.rfind("##", 0) == 0)
    id = id.substr(2);
  if (id.empty())
    return false;
  if (id == "format")
    id = "File format";
  if (id == "wheel")
    id = "Hue wheel";
  auto &io = I::GetIO();
  const string name = qualified(id);
  bool clicked = fire == name;
  if (clicked)
    fire.clear();
  if (!keys.count(name)) {
    int saved = legacyKeys.count(id) ? legacyKeys.at(id) : 0;
    keys[name] = owner(saved, name).empty() ? saved : 0;
  }
  if (I::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled |
                       ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)) {
    if (io.KeyCtrl && io.MouseDown[0] && editing.empty() && !listKeys) {
      if (io.MouseDownDuration[0] > .02)
        holding = name;
      if (io.MouseDownDuration[0] >= 1.25)
        requestKey = name;
    }
    if ((I::GetCurrentContext()->HoveredIdTimer > 1.05 &&
         !I::IsAnyMouseDown() && important.count(id)) ||
        holding == name) {
      I::BeginTooltip();
      I::TextColored({1, .67, .25, 1}, "%s", id.c_str());
      I::SameLine();
      I::TextDisabled("%s", binding(keys[name]).c_str());
      showcase(id);
      I::PushTextWrapPos(I::GetCursorPosX() + 241);
      string msg = !detail.empty() ? detail
                   : help.count(id)
                       ? help[id]
                       : "Adjust " + id + " in the current workspace.";
      I::TextUnformatted(msg.c_str());
      I::PopTextWrapPos();
      if (holding == name)
        I::ProgressBar(min(1.f, io.MouseDownDuration[0] / 1.25f), {238, 5}, "");
      else
        I::TextDisabled("Ctrl + hold for 1.25 s to rebind");
      I::EndTooltip();
    } else if (keys[name] && !I::IsAnyMouseDown() && editing.empty()) {
      hoverKey = binding(keys[name]);
      I::BeginTooltip();
      I::TextColored({1, .72, .34, 1}, "%s", hoverKey.c_str());
      I::EndTooltip();
    }
  }
  return clicked;
}
void keyBegin() {
  hoverKey.clear();
  fire.clear();
  auto &io = I::GetIO();
  if (!io.MouseDown[0] && !I::IsMouseReleased(0))
    holding.clear();
  if (!editing.empty() || listKeys || io.WantTextInput || held >= 0 ||
      cutting || uv.dragging || uv.marquee || I::IsAnyItemActive() ||
      I::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId))
    return;
  for (auto &[n, c] : keys)
    if (c && inContext(n) && (c & 0xf000) == io.KeyMods &&
        I::IsKeyPressed((ImGuiKey)(c & 0xfff), false)) {
      fire = n;
      break;
    }
}
void keyEnd() {
  auto &io = I::GetIO();
  if (listKeys) {
    I::SetNextWindowSize({390, 465}, ImGuiCond_FirstUseEver);
    I::Begin("Keyboard shortcuts", &listKeys);
    if (I::Button("Reset shortcuts")) {
      keys = defaults;
      legacyKeys.clear();
      saveKeys();
    }
    I::TextDisabled("Global keys work in all workspaces.");
    I::Text("Active workspace    %s", workspace().c_str());
    static bool allModes = false;
    I::Checkbox("Show other workspaces", &allModes);
    string previous;
    for (auto &[id, c] : keys) {
      if (!allModes && !inContext(id))
        continue;
      if (previous != contextOf(id)) {
        previous = contextOf(id);
        I::SeparatorText(previous.c_str());
      }
      I::PushID(id.c_str());
      if (I::Selectable((actionOf(id) + "     " + binding(c)).c_str()))
        requestKey = id;
      I::PopID();
    }
    I::End();
  }
  if (requestKey.size() && editing.empty()) {
    editing = requestKey;
    requestKey.clear();
    pending = -1;
    listen = false;
    I::OpenPopup("Assign shortcut");
  }
  if (I::BeginPopupModal("Assign shortcut", nullptr,
                         ImGuiWindowFlags_AlwaysAutoResize)) {
    I::TextColored({1, .63, .12, 1}, "%s", editing.c_str());
    I::Text("Current: %s", binding(keys[editing]).c_str());
    if (!io.MouseDown[0] && !io.KeyMods)
      listen = true;
    if (listen)
      for (int k = ImGuiKey_Tab; k < ImGuiKey_GamepadStart; k++) {
        if (k >= ImGuiKey_LeftCtrl && k <= ImGuiKey_RightSuper)
          continue;
        if (k == ImGuiKey_Escape)
          continue;
        if (I::IsKeyPressed((ImGuiKey)k, false))
          pending = k | io.KeyMods;
      }
    auto label = !listen       ? string("Release Ctrl and mouse")
                 : pending < 0 ? string("Press a key or combination")
                               : binding(pending);
    I::SetNextItemWidth(320);
    I::InputText("##capture", label.data(), label.size() + 1,
                 ImGuiInputTextFlags_ReadOnly);
    string used = owner(pending, editing);
    if (used.size())
      I::TextColored({1, .4, .25, 1}, "In use by %s", used.c_str());
    else if (pending >= 0)
      I::TextColored({.42, 1, .65, 1},
                     pending ? "Available" : "Remove shortcut");
    else
      I::TextDisabled("Escape cancels");
    I::BeginDisabled(pending < 0 || !used.empty());
    bool done = I::Button("Apply", {100, 30});
    applyCenter = I::GetItemRectMin();
    applyCenter.x += 50;
    applyCenter.y += 15;
    I::EndDisabled();
    if (done) {
      keys[editing] = pending;
      saveKeys();
    }
    same();
    if (I::Button("Unbind", {90, 30}))
      pending = 0;
    same();
    if (I::Button("Cancel", {100, 30}) || done ||
        I::IsKeyPressed(ImGuiKey_Escape)) {
      editing.clear();
      holding.clear();
      I::CloseCurrentPopup();
    }
    I::EndPopup();
  }
}
template <class F> bool widget(const char *n, F draw, bool *toggle = nullptr) {
  string id = n;
  if (id == "Width" && is3 && !isUV)
    id = "Brush width";
  if (id == "##format")
    id = "File format";
  if (id == "##wheel")
    id = "Hue wheel";
  bool bind =
      I::GetIO().KeyCtrl && I::IsMouseDown(0) &&
      I::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
  if (fire == qualified(id) && !toggle)
    I::SetKeyboardFocusHere();
  if (bind)
    I::BeginDisabled();
  bool res = draw();
  if (bind)
    I::EndDisabled();
  bool key = hint(
      id, "" + (help.count(id)
                    ? help[id]
                    : string("Edit ") + id +
                          ". Use the field to change the active settings."));
  if (key && toggle) {
    *toggle = !*toggle;
    return true;
  }
  return res && !bind && holding != qualified(id);
}
template <typename... Args> bool slideF(const char *n, Args... a) {
  return widget(n, [&]() { return I::SliderFloat(n, a...); });
}
template <typename... Args> bool slideI(const char *n, Args... a) {
  return widget(n, [&]() { return I::SliderInt(n, a...); });
}
template <typename... Args> bool combo(const char *n, Args... a) {
  return widget(n, [&]() { return I::Combo(n, a...); });
}
template <typename... Args> bool field(const char *n, Args... a) {
  return widget(n, [&]() { return I::InputInt(n, a...); });
}
template <typename... Args> bool textField(const char *n, Args... a) {
  return widget(n, [&]() { return I::InputText(n, a...); });
}
template <typename... Args> bool colorEdit(const char *n, Args... a) {
  return widget(n, [&]() { return I::ColorEdit3(n, a...); });
}
template <typename... Args> bool wheel(const char *n, Args... a) {
  return widget(n, [&]() { return I::ColorPicker3(n, a...); });
}
bool checkBox(const char *n, bool *x) {
  return widget(n, [&]() { return I::Checkbox(n, x); }, x);
}
