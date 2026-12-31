constexpr char version[] = "0.11.1";
int menuHeight = 24;
bool showNotes = false, hideNotes = false, gallery = false;
bool suppressed() {
  string v;
  ifstream f(fs::u8path(recover + ".notes"));
  getline(f, v);
  return v == version;
}
bool rememberNotes(bool hide) {
  if (recover.empty())
    return false;
  ofstream f(fs::u8path(recover + ".notes"));
  f << (hide ? version : "") << "\n";
  f.close();
  return bool(f);
}
void releaseWindows() {
  if (showNotes) {
    I::OpenPopup("Release notes");
    showNotes = false;
  }
  I::SetNextWindowPos({W * .5f, H * .5f}, ImGuiCond_Always, {.5f, .5f});
  if (I::BeginPopupModal("Release notes", nullptr,
                         ImGuiWindowFlags_AlwaysAutoResize)) {
    I::TextColored({1, .65, .22, 1},
                   "ROYAL ENTERTAINMENT     /     RE COLOR PALETTE GEN     %s",
                   version);
    I::Separator();
    I::Spacing();
    I::TextUnformatted("Palette Studio   /   Devgan Chroma");
    I::BulletText(
        "Open Palette Studio in Atlas. Drag the root and choose a harmony.");
    I::BulletText(
        "Pin colors, capture a row or build a five-tone Devgan Chroma ramp.");
    I::BulletText(
        "Fix the palette to constrain Randomize, Variations and seeded fills.");
    I::BulletText(
        "Save palettes in this project, the local library or this session.");
    I::BulletText("Find these notes again under Help > Release notes.");
    I::Spacing();
    I::Separator();
    static bool failed = false;
    if (I::Checkbox("Don't show again for this version", &hideNotes)) {
      failed = !rememberNotes(hideNotes);
      if (failed)
        hideNotes = !hideNotes;
    }
    if (failed)
      I::TextUnformatted("Could not write the preference.");
    if (I::Button("Close", {110, 30}) || I::IsKeyPressed(ImGuiKey_Escape))
      I::CloseCurrentPopup();
    I::EndPopup();
  }
  static Texture samples[6];
  static int seeds[6];
  static bool refreshSamples;
  if (gallery) {
    I::OpenPopup("Palette variations");
    gallery = false;
    refreshSamples = true;
  }
  I::SetNextWindowPos({W * .5f, H * .5f}, ImGuiCond_Always, {.5f, .5f});
  if (I::BeginPopupModal("Palette variations", nullptr,
                         ImGuiWindowFlags_AlwaysAutoResize)) {
    I::TextColored(
        {1, .65, .22, 1},
        "Choose a palette to apply it. Locked colors stay unchanged.");
    static uint32_t nonce = 0;
    for (int i = 0; i < 6; i++) {
      if (refreshSamples) {
        Atlas t = A;
        seeds[i] = t.seed = random01(uint32_t(A.seed) + ++nonce);
        t.randomize();
        samples[i].update(t.render(240, 120), 240, 120);
      }
      if (i % 3)
        same();
      I::PushID(i);
      I::BeginGroup();
      I::Image(samples[i].id(), {240, 120});
      bool pick = I::IsItemClicked();
      if (I::Button(("Apply " + to_string(i + 1)).c_str(), {240, 26}) || pick) {
        record();
        A.seed = seeds[i];
        A.randomize();
        redraw = true;
        I::CloseCurrentPopup();
      }
      I::EndGroup();
      I::PopID();
    }
    refreshSamples = I::Button("Six more", {120, 30});
    same();
    if (I::Button("Cancel", {120, 30}) || I::IsKeyPressed(ImGuiKey_Escape))
      I::CloseCurrentPopup();
    I::EndPopup();
  }
}
