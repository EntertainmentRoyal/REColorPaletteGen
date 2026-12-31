#pragma once
namespace paletteUI {
bool request = false, fit = false;
Harmony draft;
vector<Harmony> sessionBank, localBank;
int scope = 0, swatch = 0, chosen = -1;
string notice;
bool readable = true;
P wheelCenter;
string path() {
  return (fs::u8path(recover).parent_path() / "Palettes.json").u8string();
}
vector<Harmony> &bank() {
  return scope == 0 ? book.palettes : scope == 1 ? localBank : sessionBank;
}
void loadLibrary() {
  if (recover.empty()) {
    readable = false;
    return;
  }
  try {
    localBank = readPalettes(path());
    readable = true;
  } catch (exception &) {
    readable = false;
  }
}
void changeBank(bool remove) {
  auto items = bank();
  if (remove) {
    if (chosen < 0 || chosen >= int(items.size()))
      return;
    items.erase(items.begin() + chosen);
  } else {
    if (draft.name.find_first_not_of(" \t") == string::npos) {
      notice = "Enter a palette name";
      return;
    }
    if (items.size() >= 256) {
      notice = "This collection is full";
      return;
    }
    for (auto &item : items)
      if (item.name == draft.name) {
        notice = "Name already used. Rename to save a copy.";
        return;
      }
    items.push_back(draft);
  }
  try {
    if (scope == 1) {
      if (!readable)
        throw runtime_error("Library unavailable");
      writePalettes(path(), items);
    }
    bank() = move(items);
    chosen = remove ? -1 : int(bank().size()) - 1;
    notice = remove       ? "Removed"
             : scope == 0 ? "Added to project. Save your project to keep it."
             : scope == 1 ? "Saved to local library"
                          : "Saved until the app closes";
  } catch (exception &) {
    notice = "Could not write the library. Original files preserved.";
  }
}
uint32_t color(RGB c) {
  return I::ColorConvertFloat4ToU32({c[0], c[1], c[2], 1});
}
void wheelPanel() {
  auto &p = draft;
  I::SeparatorText("01   /   ROOT COLOR");
  static Texture disk;
  constexpr int size = 274;
  constexpr float radius = 126;
  if (!disk.t) {
    Image img(size * size, 0);
    for (int j = 0; j < size; j++)
      for (int i = 0; i < size; i++) {
        float x = i - size / 2, y = j - size / 2, r = hypotf(x, y);
        if (r <= radius)
          img[j * size + i] =
              color(Harmony::hsv(atan2f(y, x) / (2 * PI), r / radius, 1));
        else if (r >= radius + 4 && r <= radius + 7)
          img[j * size + i] =
              color(Harmony::hsv(atan2f(y, x) / (2 * PI), 1, 1));
      }
    disk.update(img, size, size);
  }
  I::SetCursorPosX(12);
  auto pos = I::GetCursorScreenPos();
  wheelCenter = pos + P(size / 2, size / 2);
  I::InvisibleButton("##harmony wheel", {size, size});
  if (I::IsItemActive()) {
    auto d = I::GetIO().MousePos - wheelCenter;
    p.hue = fmodf(1 + atan2f(d.y, d.x) / (2 * PI), 1);
    p.saturation = clamp(hypotf(d.x, d.y) / radius, 0.f, 1.f);
    if (p.value == 0)
      p.value = .85f;
    swatch = 0;
    p.generate();
  }
  auto draw = I::GetWindowDrawList();
  float v = max(.18f, p.value);
  draw->AddImage(disk.id(), pos, pos + P(size, size), {0, 0}, {1, 1},
                 I::ColorConvertFloat4ToU32({v, v, v, 1}));
  for (float r : {.33f, .66f, .99f})
    draw->AddCircle(wheelCenter, r * radius, rgba(255, 255, 255, 70), 96);
  vector<P> pts;
  for (int i = 0; i < p.count; i++) {
    auto c = p.colors[i];
    float h, s, b;
    I::ColorConvertRGBtoHSV(c[0], c[1], c[2], h, s, b);
    float a = h * 2 * PI;
    pts.push_back(wheelCenter + P(cosf(a), sinf(a)) * (s * radius));
    if (i && i < 24) {
      draw->AddLine(pts[0], pts[i], rgba(23, 19, 20, 170), 3);
      draw->AddLine(pts[0], pts[i], rgba(255, 255, 255, 230), 1);
    }
  }
  for (int i = p.count - 1; i >= 0; i--) {
    float r = i == 0 ? 9 : i == swatch ? 7 : p.count > 32 ? 3 : 5;
    draw->AddCircleFilled(pts[i], r + 2, rgba(22, 21, 25));
    draw->AddCircleFilled(pts[i], r, p.pins[i] ? amber : rgba(255, 255, 255));
    draw->AddCircleFilled(pts[i], r - 2, color(p.colors[i]));
  }
  I::PushItemWidth(195);
  bool change = I::SliderFloat("Value", &p.value, 0, 1, "%.3f",
                               ImGuiSliderFlags_AlwaysClamp);
  RGB root = Harmony::hsv(p.hue, p.saturation, p.value);
  if (I::ColorEdit3("Base", root.data(), ImGuiColorEditFlags_DisplayHex)) {
    p.root(root);
    change = true;
  }
  if (I::Button("From cell", {125, 26})) {
    p.root(A.cells[anchor].base);
    change = true;
  }
  same();
  if (I::Button("Capture row", {-1, 26})) {
    p.count = A.n;
    p.root(A.cells[anchor % A.r].base);
    p.generate();
    for (int i = 1; i < A.n; i++) {
      p.pins[i] = 1;
      p.colors[i] = A.cells[i * A.r + anchor % A.r].base;
    }
    p.fixed = true;
    notice = "Captured base colors from the active row.";
    swatch = 0;
  }

  I::SeparatorText("HARMONY");
  I::SetNextItemWidth(-1);
  change |= I::Combo("##rule", &p.rule, Harmony::rules,
                     int(std::size(Harmony::rules)), 10);
  if (I::InputInt("Colors", &p.count, 1, 8)) {
    p.count = clamp(p.count, 1, 128);
    change = true;
  }
  if (p.rule == 22)
    change |= I::SliderFloat("Arc", &p.spread, 1, 180, "%.0f deg",
                             ImGuiSliderFlags_AlwaysClamp);
  if (change)
    p.generate();
  I::PopItemWidth();
  if (I::Button("Unpin all", {-1, 25})) {
    p.pins.assign(p.count, 0);
    p.generate();
  }
}
void swatches() {
  auto &p = draft;
  swatch = clamp(swatch, 0, p.count - 1);
  I::SeparatorText("02   /   LIVE PALETTE");
  I::BeginChild("##rampGrid", {0, 154});
  auto d = I::GetWindowDrawList();
  int cols = min(p.count, 10);
  float w = floorf((I::GetContentRegionAvail().x - 3 * (cols - 1)) / cols);
  for (int i = 0; i < p.count; i++) {
    if (i % cols)
      I::SameLine(0, 3);
    auto pt = I::GetCursorScreenPos();
    I::PushID(i);
    if (I::InvisibleButton("##swatch", {w, 133}))
      swatch = i;
    if (I::IsItemHovered())
      I::SetTooltip("Color %d%s", i + 1, p.pins[i] ? "  /  pinned" : "");
    auto series = p.ramp(p.colors[i]);
    float heights[] = {21, 21, 47, 21, 21};
    float y = 0;
    for (int j = 0; j < 5; j++) {
      d->AddRectFilled(pt + P(0, y), pt + P(w, y + heights[j]),
                       color(p.devgan ? series[j] : p.colors[i]));
      y += heights[j];
    }
    if (swatch == i)
      d->AddRect(pt, pt + P(w, 131), rgba(255, 255, 255), 0, 0, 2);
    if (p.pins[i])
      d->AddCircleFilled(pt + P(w / 2, 9), 4, amber);
    I::PopID();
  }
  I::EndChild();
  I::PushItemWidth(180);
  auto c = p.colors[swatch];
  if (I::ColorEdit3("##picked", c.data(), ImGuiColorEditFlags_DisplayHex)) {
    if (!swatch)
      p.root(c);
    else {
      p.colors[swatch] = c;
      p.pins[swatch] = 1;
    }
    p.generate();
  }
  same();
  if (!swatch)
    I::TextDisabled("01   /   Root");
  else {
    bool pin = p.pins[swatch];
    if (I::Checkbox("Pin swatch", &pin)) {
      p.pins[swatch] = pin;
      p.generate();
    }
  }
  I::TextDisabled("Edit a secondary color to pin it.");
  I::Spacing();
  I::SeparatorText("JAYANSH DEVGAN");
  I::Checkbox("Devgan Chroma", &p.devgan);
  if (p.devgan) {
    I::TextWrapped("Same hue, five tones. Highlights mix with white and "
                   "shadows mix with black.");
    auto percent = [](const char *label, float &v, float low, float high) {
      I::SliderFloat(label, &v, low, high, "%.0f%%",
                     ImGuiSliderFlags_AlwaysClamp);
    };
    percent("Bright highlight", p.peak, p.light, 100);
    percent("Highlight", p.light, 0, p.peak);
    percent("Shadow", p.dark, 0, p.deep);
    percent("Deep shadow", p.deep, p.dark, 100);
  } else
    I::TextWrapped("Swatches apply as flat colors.");
  I::PopItemWidth();
  I::Separator();
  I::Checkbox("Fix palette for Randomize", &p.fixed);
  I::TextDisabled("Also constrains Variations and seeded fills.");
}
void resources() {
  auto &p = draft;
  I::SeparatorText("03   /   RESOURCES");
  const char *scopes[] = {"Project", "Library", "Session"};
  I::SetNextItemWidth(-1);
  if (I::Combo("##storage", &scope, scopes, 3)) {
    chosen = -1;
    notice.clear();
  }
  I::TextWrapped("%s", scope == 0 ? "Saved inside this project."
                       : scope == 1
                           ? "Available across projects on this device."
                           : "Temporary until the app closes.");
  char name[81] = {};
  snprintf(name, sizeof name, "%s", p.name.c_str());
  I::SetNextItemWidth(-1);
  if (I::InputTextWithHint("##name", "Palette name", name, sizeof name))
    p.name = name;
  if (I::Button("Save palette", {-1, 28}))
    changeBank(false);
  I::BeginChild("##resources", {0, 239}, true);
  if (bank().empty())
    I::TextDisabled("%s", scope == 1 && !readable ? "Library unavailable"
                                                  : "No saved palettes yet");
  for (int i = 0; i < int(bank().size()); i++) {
    auto &item = bank()[i];
    I::PushID(i);
    auto pt = I::GetCursorScreenPos();
    float width = I::GetContentRegionAvail().x;
    if (I::Selectable("##entry", chosen == i, 0, {width, 50})) {
      chosen = i;
      p = item;
      swatch = 0;
      notice = "Palette loaded into preview";
    }
    auto d = I::GetWindowDrawList();
    d->AddText(pt, textCol, item.name.c_str());
    for (int k = 0; k < item.count; k++)
      d->AddRectFilled(pt + P(width * k / item.count, 23),
                       pt + P(width * (k + 1) / item.count, 45),
                       color(item.colors[k]));
    I::PopID();
  }
  I::EndChild();
  I::BeginDisabled(chosen < 0 || chosen >= int(bank().size()));
  if (I::Button("Remove selected", {-1, 26}))
    I::OpenPopup("Remove saved palette?");
  I::EndDisabled();
  if (I::BeginPopup("Remove saved palette?")) {
    if (I::Button("Confirm removal")) {
      changeBank(true);
      I::CloseCurrentPopup();
    }
    same();
    if (I::Button("Cancel"))
      I::CloseCurrentPopup();
    I::EndPopup();
  }
  I::PushStyleColor(ImGuiCol_Text, amber);
  I::TextWrapped("%s", notice.c_str());
  I::PopStyleColor();
}
void studio() {
  if (request) {
    request = false;
    draft = A.palette;
    if (draft.colors.empty()) {
      draft.root(A.cells[anchor].base);
      draft.generate();
    }
    chosen = -1;
    swatch = 0;
    fit = false;
    notice.clear();
    I::OpenPopup("Palette Studio");
  }
  I::SetNextWindowPos({W * .5f, H * .5f}, ImGuiCond_Always, {.5f, .5f});
  I::SetNextWindowSize({1000, min(696.f, H - 18.f)});
  if (!I::BeginPopupModal("Palette Studio", nullptr,
                          ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
    return;
  I::TextColored({1, .62f, .2f, 1}, "RE   /   PALETTE STUDIO");
  same();
  I::TextDisabled("      %s    /    %d columns", book.names[book.page].c_str(),
                  A.n);
  float h = I::GetContentRegionAvail().y - 80;
  I::BeginChild("Root", {316, h}, true);
  wheelPanel();
  I::EndChild();
  same();
  I::BeginChild("Tones", {364, h}, true);
  swatches();
  I::EndChild();
  same();
  I::BeginChild("Presets", {0, h}, true);
  resources();
  I::EndChild();
  bool canFit = !A.any() && draft.count <= A.w && draft.count * A.r <= 8192;
  if (!canFit)
    fit = false;
  I::BeginDisabled(!canFit);
  I::Checkbox("Match columns to color count", &fit);
  I::EndDisabled();
  same();
  I::TextDisabled("%s", !canFit ? "Size locked or grid limit reached."
                        : fit   ? "Rebuilds column sizes."
                                : "Colors repeat across existing columns.");
  I::TextDisabled(
      "Replaces gradients and bypasses modifiers on unlocked cells.");
  I::SameLine(652);
  if (I::Button("Cancel", {106, 32}) || I::IsKeyPressed(ImGuiKey_Escape))
    I::CloseCurrentPopup();
  same();
  I::PushStyleColor(ImGuiCol_Button, C(.59, .26, .04, 1));
  if (I::Button("Apply to sheet", {197, 32})) {
    record();
    if (fit && A.n != draft.count) {
      A.resize(draft.count, A.r);
      choose(0);
    }
    A.palette = draft;
    A.mapPalette(false);
    redraw = true;
    status = draft.name + " applied to unlocked cells";
    I::CloseCurrentPopup();
  }
  I::PopStyleColor();
  I::EndPopup();
}
} // namespace paletteUI
