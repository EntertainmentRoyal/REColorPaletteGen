#pragma once
struct Harmony {
  string name = "Royal dusk";
  int rule = 2, count = 6;
  float hue = 0.982f, saturation = .68f, value = .80f, spread = 30;
  bool fixed = true, devgan = true;
  float light = 25, dark = 25, peak = 48, deep = 52;
  vector<RGB> colors;
  vector<int> pins;
  static inline const char *rules[] = {"Adjacent / analogous",
                                       "Complementary",
                                       "Triadic",
                                       "Split complementary",
                                       "Square",
                                       "Rectangle / tetradic",
                                       "Double split",
                                       "Accented analogous",
                                       "Compound",
                                       "Monochromatic",
                                       "Tints",
                                       "Shades",
                                       "Tones",
                                       "Warm arc",
                                       "Cool arc",
                                       "Equidistant",
                                       "Golden angle",
                                       "Pentadic",
                                       "Hexadic",
                                       "Wide analogous",
                                       "Near complement",
                                       "Achromatic",
                                       "Custom arc",
                                       "Double analogous"};
  static RGB hsv(float h, float s, float v) {
    RGB c;
    ImGui::ColorConvertHSVtoRGB(h - floorf(h), clamp(s, 0.f, 1.f),
                                clamp(v, 0.f, 1.f), c[0], c[1], c[2]);
    return c;
  }
  void root(RGB c) {
    float h;
    ImGui::ColorConvertRGBtoHSV(c[0], c[1], c[2], h, saturation, value);
    if (saturation > .00001f)
      hue = h;
  }
  static RGB tone(RGB c, float pct) {
    for (auto &x : c)
      x += pct * .01f * (pct >= 0 ? 1 - x : x);
    return c;
  }
  array<RGB, 5> ramp(RGB c) const {
    return {tone(c, peak), tone(c, light), c, tone(c, -dark), tone(c, -deep)};
  }
  void generate() {
    count = clamp(count, 1, 128);
    colors.resize(count);
    pins.resize(count, 0);
    pins[0] = 0;
    auto base = hsv(hue, saturation, value);
    for (int i = 0; i < count; i++) {
      if (pins[i])
        continue;
      if (!i) {
        colors[i] = base;
        continue;
      }
      float f = float(i) / (count - 1), delta = 0;
      int repeat = 0;
      auto group = [&](initializer_list<float> a) {
        int n = a.size();
        delta = a.begin()[i % n];
        repeat = i / n;
      };
      float side = i % 2 ? 1.f : -1.f;
      float arc = side * ((i + 1) / 2) / float(count / 2);
      switch (rule) {
      case 0:
        delta = arc * 30;
        break;
      case 1:
        group({0, 180});
        break;
      case 2:
        group({0, 120, 240});
        break;
      case 3:
        group({0, 150, 210});
        break;
      case 4:
        group({0, 90, 180, 270});
        break;
      case 5:
        group({0, 60, 180, 240});
        break;
      case 6:
        group({0, 30, 150, 210, 330});
        break;
      case 7:
        group({0, 180, 30, 330});
        break;
      case 8:
        group({0, 30, 160, 190});
        break;
      case 9:
        colors[i] = tone(base, side * 85 * ((i + 1) / 2) / float(count / 2));
        continue;
      case 10:
        colors[i] = tone(base, 95 * f);
        continue;
      case 11:
        colors[i] = tone(base, -95 * f);
        continue;
      case 12:
        colors[i] = base;
        for (auto &x : colors[i])
          x += (.5f - x) * f;
        continue;
      case 13:
      case 14:
        delta = (rule == 13 ? -45 : 135) + 120.f * (i - 1) / max(1, count - 2) -
                hue * 360;
        break;
      case 15:
        delta = 360.f * i / count;
        break;
      case 16:
        delta = i * 137.507764f;
        break;
      case 17:
        group({0, 72, 144, 216, 288});
        break;
      case 18:
        group({0, 60, 120, 180, 240, 300});
        break;
      case 19:
        delta = arc * 65;
        break;
      case 20:
        group({0, 165, 195});
        break;
      case 21:
        colors[i] = {f, f, f};
        continue;
      case 22:
        delta = arc * spread;
        break;
      case 23:
        group({0, 30, 60, 180, 210, 240});
        break;
      }
      RGB c = hsv(hue + delta / 360, saturation, value);
      if (repeat) {
        int k = (repeat + 1) / 2;
        float pct = 90.f * k / (k + 2);
        c = tone(c, repeat % 2 ? pct : -pct);
      }
      colors[i] = c;
    }
  }
  void apply(Cell &c, RGB base) const {
    c.base = base;
    c.mode = devgan ? 1 : 0;
    c.extra = false;
    c.stops.clear();
    c.tile = false;
    c.reverse = false;
    c.curve = 0;
    c.pivot = .5;
    c.angle = 90;
    c.bypass = true;
    if (devgan) {
      auto tones = ramp(base);
      c.hi = tones[0];
      c.lo = tones[4];
      c.top = c.bottom = 1;
      c.stops = {{.25f, tones[1]}, {.75f, tones[3]}};
    }
  }
};
