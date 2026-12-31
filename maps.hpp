#pragma once
bool rendering = false, packing = false;
Texture specialTex;
vector<unsigned char> readTexture(const string &name, int &w, int &h,
                                  bool hdr) {
  ifstream f(fs::u8path(name), ios::binary | ios::ate);
  if (!f || f.tellg() <= 0 || f.tellg() > 512 * 1024 * 1024)
    throw runtime_error("Invalid file or larger than 512 MB");
  vector<unsigned char> bytes((size_t)f.tellg());
  f.seekg(0);
  f.read((char *)bytes.data(), bytes.size());
  int c;
  if (!f || !stbi_info_from_memory(bytes.data(), bytes.size(), &w, &h, &c) ||
      int64_t(w) * h > 33554432 || w < 1 || h < 1 ||
      hdr != bool(stbi_is_hdr_from_memory(bytes.data(), bytes.size())))
    throw runtime_error("Check image format and size (32 MP maximum)");
  return bytes;
}
struct InputMap {
  int w = 0, h = 0;
  Image data;
  string name;
  void load(string path) {
    int x, y, c;
    auto raw = readTexture(path, x, y, false);
    auto p = stbi_load_from_memory(raw.data(), raw.size(), &x, &y, &c, 4);
    if (!p)
      throw runtime_error("Could not decode map");
    data.resize(x * y);
    memcpy(data.data(), p, data.size() * 4);
    stbi_image_free(p);
    w = x;
    h = y;
    name = fs::u8path(path).filename().u8string();
  }
  uint32_t sample(int x, int y, int W, int H, uint32_t fallback) const {
    return data.empty() ? fallback
                        : data[(int64_t(y) * h / H) * w + int64_t(x) * w / W];
  }
} inputs[4];
const char *sources[] = {"Base R",     "Base G",     "Base B",     "Opacity",
                         "Roughness",  "Metallic",   "Emission",   "Smoothness",
                         "AO",         "Height",     "Normal R",   "Normal G",
                         "Normal B",   "Black",      "White",      "Base luma",
                         "Emissive R", "Emissive G", "Emissive B", "Custom R",
                         "Custom G",   "Custom B",   "Custom A"};
struct Output {
  char name[64] = "";
  int ch[4] = {};
  bool inv[4] = {};
  bool enabled = true, marked = false;
  int format = 0;
  Output(string n = "Mask", int r = 8, int g = 4, int b = 5, int a = 14)
      : ch{r, g, b, a} {
    snprintf(name, sizeof name, "%s", n.c_str());
  }
  uint32_t pack(uint32_t base, uint32_t mask, int ao, int height,
                uint32_t normal, uint32_t custom = 0) const {
    uint32_t src[] = {base,   mask,  uint32_t(ao), uint32_t(height),
                      normal, custom},
             out = 0;
    auto r = routing();
    route_maps((Byte *)src, 24, r.data(), 8, (Byte *)&out, 4);
    return out;
  }
  array<Byte, 8> routing() const {
    array<Byte, 8> r;
    for (int j = 0; j < 4; j++) {
      r[j] = ch[j];
      r[4 + j] = inv[j];
    }
    return r;
  }
};
Image compose(const Output &o, const Image &base, const Image &mask, int w,
              int h) {
  Image result(w * h);
  auto r = o.routing();
  vector<uint32_t> line(6 * w);
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      auto p = &line[x * 6];
      p[0] = base[x + y * w];
      p[1] = mask[x + y * w];
      p[2] = inputs[0].sample(x, y, w, h, 255);
      p[3] = inputs[1].sample(x, y, w, h, 0);
      p[4] = inputs[2].sample(x, y, w, h, rgba(128, 128, 255));
      p[5] = inputs[3].sample(x, y, w, h, 0);
    }
    route_maps((Byte *)line.data(), w * 24, r.data(), 8,
               (Byte *)(result.data() + y * w), w * 4);
  }
  return result;
}
vector<Output> outputs;
int activeMap = 0, solo = 0;
char prefixName[80] = "Royal", folder[1024] = "";
bool replaceMaps = false;

struct MapState {
  vector<Output> rows;
  int focus;
};
MapState mapBefore;
vector<MapState> mapPast, mapFuture;
bool mapChanged(const vector<Output> &a, const vector<Output> &b) {
  if (a.size() != b.size())
    return true;
  for (size_t i = 0; i < a.size(); i++) {
    auto &l = a[i], &r = b[i];
    if (l.routing() != r.routing() || strcmp(l.name, r.name) ||
        l.enabled != r.enabled || l.format != r.format)
      return true;
  }
  return false;
}
void mapCheckpoint() {
  if (!mapBefore.rows.empty() && mapChanged(mapBefore.rows, outputs)) {
    if (mapPast.size() == 64)
      mapPast.erase(mapPast.begin());
    mapPast.push_back(mapBefore);
    mapFuture.clear();
  }
  mapBefore = {};
}
bool mapUndo(bool redo) {
  if (!packing)
    return false;
  auto &from = redo ? mapFuture : mapPast;
  auto &to = redo ? mapPast : mapFuture;
  if (!from.empty()) {
    to.push_back({outputs, activeMap});
    outputs = from.back().rows;
    activeMap = from.back().focus;
    from.pop_back();
    solo = 0;
    status = redo ? "Map edit restored" : "Map edit undone";
  } else
    status = "No more map history";
  return true;
}
void bulkEdit(int mode, int fmt, int slot, int src, bool inverse) {
  int count = 0;
  for (auto &o : outputs)
    if (o.marked) {
      ++count;
      switch (mode) {
      case 0:
        o.format = fmt;
        break;
      case 1:
        o.ch[slot] = src;
        o.inv[slot] = inverse;
        break;
      case 2:
        o.inv[slot] = !o.inv[slot];
        break;
      case 3:
        o.enabled = true;
        break;
      case 4:
        o.enabled = false;
        break;
      case 5:
        o.ch[3] = 14;
        o.inv[3] = false;
        break;
      }
    }
  status = "Updated " + to_string(count) + " outputs";
}
void batchTools() {
  int count = count_if(outputs.begin(), outputs.end(),
                       [](const Output &o) { return o.marked; });
  I::Text("Bulk selection    %d / %zu", count, outputs.size());
  if (I::Button("Select all"))
    for (auto &o : outputs)
      o.marked = true;
  same();
  if (I::Button("Clear"))
    for (auto &o : outputs)
      o.marked = false;
  same();
  if (I::Button("Reverse"))
    for (auto &o : outputs)
      o.marked = !o.marked;
  static int mode = 0, fmt = 0, slot = 0, src = 4;
  static bool inverse = false;
  const char *ops[] = {"Set format",    "Assign source",  "Toggle invert",
                       "Enable export", "Disable export", "White alpha"};
  I::Combo("Action", &mode, ops, 6);
  if (mode == 0)
    I::Combo("File type", &fmt, formats, 3);
  if (mode == 1 || mode == 2)
    I::Combo("Channel", &slot, "R\0G\0B\0A\0");
  if (mode == 1) {
    I::Combo("Source", &src, sources, int(size(sources)));
    I::Checkbox("Invert source", &inverse);
  }
  I::BeginDisabled(!count);
  if (I::Button("Apply to selected", {-1, 28}))
    bulkEdit(mode, fmt, slot, src, inverse);
  I::EndDisabled();
}
void presetMaps(int k) {
  activeMap = solo = 0;
  outputs = {{"BaseColor", 0, 1, 2, 3}};
  if (k == 0)
    outputs.emplace_back("ORM", 8, 4, 5);
  if (k == 1)
    outputs.emplace_back("MaskMap", 5, 8, 14, 7);
  if (k == 2)
    outputs.emplace_back("MetallicSmoothness", 5, 5, 5, 7);
  if (k == 3)
    outputs.insert(outputs.end(), {{"Roughness", 4, 4, 4},
                                   {"Metallic", 5, 5, 5},
                                   {"AO", 8, 8, 8},
                                   {"Height", 9, 9, 9},
                                   {"Opacity", 3, 3, 3}});
  if (k == 4) {
    outputs = {{"MREA", 5, 4, 6, 3}};
    return;
  }
  outputs.insert(outputs.end(),
                 {{"Normal", 10, 11, 12}, {"Emissive", 16, 17, 18}});
}
void profile(bool save) {
  auto path = fs::u8path(recover + ".packing");
  if (save) {
    ofstream f(path);
    for (auto &o : outputs) {
      f << quoted(string(o.name)) << " " << o.format << " " << o.enabled;
      for (int i = 0; i < 4; i++)
        f << " " << o.ch[i] << " " << o.inv[i];
      f << '\n';
    }
    f.close();
    if (!f)
      throw runtime_error("Cannot save preset");
    status = "Custom preset saved";
    return;
  }
  ifstream f(path);
  vector<Output> list;
  string n;
  while (f >> quoted(n)) {
    Output o(n);
    if (!(f >> o.format >> o.enabled) || o.format < 0 || o.format > 2 ||
        list.size() >= 32)
      throw runtime_error("Invalid preset");
    for (int j = 0; j < 4; j++)
      if (!(f >> o.ch[j] >> o.inv[j]) || o.ch[j] < 0 ||
          o.ch[j] >= int(size(sources)))
        throw runtime_error("Invalid routing");
    list.push_back(o);
  }
  if (list.empty())
    throw runtime_error("Save a custom preset first");
  outputs = move(list);
  activeMap = 0;
  status = "Custom preset loaded";
}
string outputName(const Output &o) {
  return string(prefixName) + "_" + o.name + suffix[o.format];
}
size_t checkMaps(bool disk) {
  if (disk && !fs::is_directory(fs::u8path(folder)))
    throw runtime_error("Choose an output directory");
  set<string> names;
  for (auto &o : outputs)
    if (o.enabled) {
      string n = outputName(o);
      if (!*o.name || n.find_first_of("/\\:*?\"<>|") != string::npos)
        throw runtime_error("Check file names");
      if (o.format == 2 && (o.ch[3] != 14 || o.inv[3]))
        throw runtime_error(n + " needs white alpha. Use Bulk edit or PNG.");
      if (disk && !replaceMaps &&
          fs::exists(fs::u8path(folder) / fs::u8path(n)))
        throw runtime_error("File exists. Change prefix or enable overwrite.");
      for (char &c : n)
        c = tolower((unsigned char)c);
      if (!names.insert(n).second)
        throw runtime_error("Duplicate output name - " + n);
    }
  if (names.empty())
    throw runtime_error("Enable at least one map");
  return names.size();
}
void writeMaps() {
  auto count = checkMaps(true);
  auto base = A.render(A.w, A.h), mask = A.render(A.w, A.h, 5);
  for (auto &o : outputs)
    if (o.enabled)
      imageFile((fs::u8path(folder) / fs::u8path(outputName(o))).u8string(),
                o.format, compose(o, base, mask, A.w, A.h), A.w, A.h);
  status = "Wrote " + to_string(count) + " maps to " + folder;
}
void mapShelf() {
  I::SeparatorText("Templates");
  const char *names[] = {"Unreal ORM", "HDRP Mask", "Metal + Gloss",
                         "Separate PBR", "RE MREA"};
  for (int i = 0; i < 5; i++)
    if (button(names[i], false, -1, 30))
      presetMaps(i);
  if (button("Save preset", false, -1))
    profile(true);
  if (button("My preset", false, -1))
    profile(false);
  I::SeparatorText("Source maps");
  const char *maps[] = {"AO", "Height", "Normal", "Custom"};
  for (int i = 0; i < 4; i++) {
    if (button((string("Load ") + maps[i]).c_str(), false, -1)) {
      auto files = pfd::open_file("Import map", "",
                                  {"Images", "*.png *.jpg *.jpeg *.tga"})
                       .result();
      if (!files.empty())
        inputs[i].load(files[0]);
    }
    if (inputs[i].data.empty())
      I::TextDisabled("%s", i == 0   ? "White"
                            : i == 1 ? "Black"
                            : i == 2 ? "Flat normal"
                                     : "Zero RGBA");
    else {
      I::TextWrapped("%s", inputs[i].name.c_str());
      if (button((string("Clear ") + maps[i]).c_str(), false, -1))
        inputs[i] = {};
    }
  }
  I::TextWrapped("AO and height read red. Maps stretch to atlas size.");
}
void mapPanel() {
  auto &o = outputs[activeMap];
  I::PushItemWidth(-76);
  if (fold("Output texture")) {
    textField("Suffix", o.name, sizeof o.name);
    combo("Format", &o.format, formats, 3);
    checkBox("Include in batch", &o.enabled);
    if (I::BeginTable("routing", 3, ImGuiTableFlags_SizingStretchProp)) {
      I::TableSetupColumn("Slot", ImGuiTableColumnFlags_WidthFixed, 34);
      I::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthStretch);
      I::TableSetupColumn("Invert", ImGuiTableColumnFlags_WidthFixed, 46);
      I::TableHeadersRow();
      for (int j = 0; j < 4; j++) {
        I::PushID(j);
        I::TableNextRow();
        I::TableNextColumn();
        I::AlignTextToFramePadding();
        I::Text("%c", "RGBA"[j]);
        I::TableNextColumn();
        I::SetNextItemWidth(-1);
        I::Combo("##source", &o.ch[j], sources, int(size(sources)));
        I::TableNextColumn();
        I::SetCursorPosX(I::GetCursorPosX() + 7);
        I::Checkbox("##invert", &o.inv[j]);
        I::PopID();
      }
      I::EndTable();
    }
    if (o.format == 2)
      I::TextWrapped("Lossy RGB only. Set Alpha to White.");
    I::TextWrapped("%s", outputName(o).c_str());
  }
  if (fold("Bulk edit"))
    batchTools();
  try {
    auto n = checkMaps(false);
    I::TextColored({.56f, .85f, .52f, 1}, "%zu ready for export", n);
  } catch (exception &e) {
    I::TextWrapped("%s", e.what());
  }
  if (fold("Destination")) {
    textField("Prefix", prefixName, sizeof prefixName);
    textField("Folder", folder, sizeof folder);
    if (button("Browse folder", false, -1)) {
      auto p = pfd::select_folder("Export textures", folder).result();
      if (!p.empty())
        snprintf(folder, sizeof folder, "%s", p.c_str());
    }
    checkBox("Overwrite existing files", &replaceMaps);
    I::Text("%d x %d   /   8 bits per channel", A.w, A.h);
    if (button("Write maps", true, -1, 35))
      try {
        writeMaps();
      } catch (exception &e) {
        status = e.what();
      }
  }
  I::PopItemWidth();
}
struct MapDrop {
  int src, count, inv;
};
bool assignChannels(Output &out, MapDrop drop, int dest) {
  auto r = out.routing();
  if (!assign_map(r.data(), 8, drop.src, drop.count > 1 ? 0 : dest, drop.count,
                  drop.inv))
    return false;
  for (int i = 0; i < 4; i++) {
    out.ch[i] = r[i];
    out.inv[i] = r[4 + i] != 0;
  }
  return true;
}
P dragStart, dragEnd;
void sendMap(MapDrop d, const char *label) {
  if (I::BeginDragDropSource()) {
    I::SetDragDropPayload("RE_CHANNEL", &d, sizeof d);
    I::Text("%s%s", d.inv ? "1 - " : "", label);
    I::EndDragDropSource();
  }
}
void mapCanvas() {
  I::SeparatorText("Texture set");
  if (button("Add map") && outputs.size() < 32) {
    outputs.emplace_back("Mask" + to_string(outputs.size() + 1));
    activeMap = outputs.size() - 1;
  }
  same();
  if (button("Duplicate") && outputs.size() < 32) {
    auto o = outputs[activeMap];
    snprintf(o.name, sizeof o.name, "Copy%d", int(outputs.size() + 1));
    outputs.push_back(o);
    activeMap = outputs.size() - 1;
  }
  same();
  if (button("Remove map") && outputs.size() > 1) {
    outputs.erase(outputs.begin() + activeMap);
    activeMap = 0;
  }

  same();
  if (I::Button("Up") && activeMap > 0) {
    swap(outputs[activeMap], outputs[activeMap - 1]);
    --activeMap;
  }
  same();
  if (I::Button("Down") && activeMap + 1 < int(outputs.size())) {
    swap(outputs[activeMap], outputs[activeMap + 1]);
    ++activeMap;
  }
  same();
  I::TextDisabled("%zu / 32", outputs.size());
  float area = I::GetContentRegionAvail().y;
  if (I::BeginTable("channels", 7,
                    ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                        ImGuiTableFlags_ScrollX | ImGuiTableFlags_BordersInnerV,
                    {0, max(150.f, area * .60f)},
                    max(620.f, I::GetContentRegionAvail().x - 15))) {
    I::TableSetupColumn("Edit", ImGuiTableColumnFlags_WidthFixed, 36);
    I::TableSetupColumn("Output", ImGuiTableColumnFlags_WidthStretch, 1.7f);
    for (auto t : {"R    Red", "G    Green", "B    Blue", "A    Alpha"})
      I::TableSetupColumn(t, ImGuiTableColumnFlags_WidthStretch, 1.15f);
    I::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 48);
    I::TableSetupScrollFreeze(0, 1);
    I::TableHeadersRow();
    const C tint[] = {{.49, .19, .17, 1},
                      {.14, .36, .24, 1},
                      {.15, .28, .48, 1},
                      {.31, .31, .34, 1}};
    for (int i = 0; i < int(outputs.size()); i++) {
      auto &o = outputs[i];
      I::PushID(i);
      I::TableNextRow();
      I::TableNextColumn();
      I::Checkbox("##bulk", &o.marked);
      I::TableNextColumn();
      I::Checkbox("##enabled", &o.enabled);
      same();
      if (I::Selectable(o.name, i == activeMap, 0, {0, 32}))
        activeMap = i;
      for (int j = 0; j < 4; j++) {
        I::TableNextColumn();
        I::PushID(j);
        I::PushStyleColor(ImGuiCol_Button, tint[j]);
        string label = string(o.inv[j] ? "~ " : "") + sources[o.ch[j]];
        if (I::Button(label.c_str(), {-1, 32})) {
          activeMap = i;
          solo = j + 1;
        }
        I::PopStyleColor();
        if (i == 0 && j == 1)
          dragEnd = (I::GetItemRectMin() + I::GetItemRectMax()) * .5f;
        sendMap({o.ch[j], 1, int(o.inv[j])}, sources[o.ch[j]]);
        if (I::BeginDragDropTarget()) {
          if (auto pl = I::AcceptDragDropPayload("RE_CHANNEL")) {
            auto d = *static_cast<const MapDrop *>(pl->Data);
            if (assignChannels(o, d, j)) {
              activeMap = i;
              solo = 0;
              status = "Updated " + outputName(o);
            }
          }
          I::EndDragDropTarget();
        }
        if (I::BeginPopupContextItem("slot")) {
          activeMap = i;
          if (I::MenuItem("Invert", nullptr, o.inv[j]))
            o.inv[j] = !o.inv[j];
          if (I::MenuItem("Reset"))
            assignChannels(o, {j == 3 ? 14 : 13, 1, 0}, j);
          I::Separator();
          for (int k = 0; k < int(size(sources)); k++)
            if (I::MenuItem(sources[k], nullptr, o.ch[j] == k))
              assignChannels(o, {k, 1, 0}, j);
          I::EndPopup();
        }
        I::PopID();
      }
      I::TableNextColumn();
      I::TextDisabled("%s", formats[o.format]);
      I::PopID();
    }
    I::EndTable();
  }
  float panel = I::GetContentRegionAvail().x;
  I::BeginChild("inputs", {max(180.f, panel * .67f), 0});
  I::SeparatorText("Drag a source onto a channel");
  int cols = max(2, int(I::GetContentRegionAvail().x / 98));
  float width =
      (I::GetContentRegionAvail().x + I::GetStyle().ItemSpacing.x) / cols -
      I::GetStyle().ItemSpacing.x;
  int item = 0;
  auto tile = [&](const char *text, int src, int n) {
    if (item++ % cols)
      same();
    if (n > 1)
      I::PushStyleColor(ImGuiCol_Button, C(.46, .255, .09, 1));
    I::Button(text, {width, 26});
    if (n > 1)
      I::PopStyleColor();
    if (src == 4)
      dragStart = (I::GetItemRectMin() + I::GetItemRectMax()) * .5f;
    sendMap({src, n, 0}, text);
  };
  tile("Base RGB", 0, 3);
  tile("Normal RGB", 10, 3);
  tile("Glow RGB", 16, 3);
  tile("Custom RGBA", 19, 4);
  for (int k : {4,  5,  8,  9,  7,  3,  6,  15, 0,  1,  2, 10,
                11, 12, 16, 17, 18, 19, 20, 21, 22, 13, 14})
    tile(sources[k], k, 1);
  I::EndChild();
  same();
  I::BeginChild("mini preview", {0, 0});
  I::SeparatorText(outputs[activeMap].name);
  const char *channels[] = {"RGB", "R", "G", "B", "A"};
  for (int i = 0; i < 5; i++) {
    if (i)
      same();
    if (button(channels[i], solo == i,
               max(18.f, (panel * .30f - 4 * I::GetStyle().ItemSpacing.x) / 5)))
      solo = i;
  }
  auto space = I::GetContentRegionAvail();
  float scale = min(space.x / A.w, space.y / A.h);
  int w = max(A.n, int(A.w * scale)), h = max(A.r, int(A.h * scale));
  static Image base, mask;
  static int lastW = 0, lastH = 0;
  extern int revision;
  static int last = -1;
  if (last != revision || lastW != w || lastH != h) {
    last = revision;
    lastW = w;
    lastH = h;
    base = A.render(w, h);
    mask = A.render(w, h, 5);
  }
  auto pixels = compose(outputs[activeMap], base, mask, w, h);
  for (auto &v : pixels)
    if (solo) {
      int c = (v >> ((solo - 1) * 8)) & 255;
      v = rgba(c, c, c);
    } else
      v |= 0xff000000;
  specialTex.update(pixels, w, h);
  I::SetCursorPosX(I::GetCursorPosX() + max(0.f, (space.x - w) * .5f));
  I::Image(specialTex.id(), P(w, h));
  I::EndChild();
}
