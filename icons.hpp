#pragma once
int symbol(string id) {
  static map<string, int> icons = {{"Load rig", 6},
                                   {"Save rig", 7},
                                   {"Load Custom", 6},
                                   {"Load AO", 6},
                                   {"Load Height", 6},
                                   {"Load Normal", 6},
                                   {"Move selection", 10},
                                   {"Rotate selection", 11},
                                   {"Scale selection", 12},
                                   {"Atlas", 1},
                                   {"Maps", 2},
                                   {"Render", 3},
                                   {"UV Editor", 4},
                                   {"3D Preview", 5},
                                   {"Open", 6},
                                   {"Save project", 7},
                                   {"Undo", 8},
                                   {"Redo", 9},
                                   {"Move UV", 10},
                                   {"Rotate UV", 11},
                                   {"Scale UV", 12},
                                   {"Vertex", 13},
                                   {"Edge", 14},
                                   {"Face", 15},
                                   {"Island", 4},
                                   {"Horizontal", 16},
                                   {"Vertical", 17},
                                   {"Free", 10},
                                   {"Column", 18},
                                   {"Row", 19},
                                   {"Cell", 20},
                                   {"All", 1},
                                   {"Randomize", 21},
                                   {"Load mesh", 6},
                                   {"Save OBJ", 7},
                                   {"Save render", 3},
                                   {"Load HDRI", 22},
                                   {"Key light", 22},
                                   {"Fill light", 22},
                                   {"Rim light", 22},
                                   {"Write maps", 7},
                                   {"Add map", 23},
                                   {"Duplicate", 2},
                                   {"Remove map", 24},
                                   {"Lock / Unlock", 25},
                                   {"Copy color", 2},
                                   {"Paste color", 7},
                                   {"Browse folder", 6},
                                   {"Wireframe", 5},
                                   {"Divide all", 1},
                                   {"Select UVs", 4},
                                   {"Deselect", 24},
                                   {"Save preset", 7},
                                   {"My preset", 6},
                                   {"Export", 7}};
  auto it = icons.find(id);
  return it == icons.end() ? 0 : it->second;
}
void mark(int k, P p, ImU32 c) {
  auto d = I::GetWindowDrawList();
  auto line = [&](float a, float b, float x, float y) {
    d->AddLine(p + P(a, b), p + P(x, y), c, 1.6);
  };
  auto rect = [&](int a, int b, int x, int y) {
    d->AddRect(p + P(a, b), p + P(x, y), c, 1, 0, 1.5);
  };
  if (k == 1 || k >= 18 && k <= 20) {
    rect(-7, -7, 7, 7);
    line(-7, 0, 7, 0);
    line(0, -7, 0, 7);
    if (k != 1)
      d->AddRectFilled(p - P(6, 6), p + P(k == 19 ? 6 : 0, k == 18 ? 6 : 0), c);
  } else if (k == 2) {
    rect(-7, -7, 3, 3);
    rect(-3, -3, 7, 7);
  } else if (k == 3) {
    rect(-8, -5, 8, 6);
    d->AddCircle(p, 3, c);
    line(-4, -7, 2, -7);
  } else if (k == 4 || k == 15 || k == 13 || k == 14) {
    rect(-6, -6, 6, 6);
    if (k == 4)
      line(-6, 6, 6, -6);
    if (k == 13 || k == 4)
      for (int j : {-6, 6})
        for (int i : {-6, 6})
          d->AddCircleFilled(p + P(j, i), 2, c);
    if (k == 15)
      d->AddRectFilled(p - P(4, 4), p + P(4, 4), c);
    if (k == 14)
      line(-6, -5, 6, -5);
  } else if (k == 5) {
    for (int a : {-1, 1}) {
      line(0, -8, 7 * a, -4);
      line(7 * a, -4, 7 * a, 4);
      line(7 * a, 4, 0, 8);
      line(7 * a, -4, 0, 0);
    }
    line(0, 0, 0, 8);
  } else if (k == 6) {
    rect(-7, -4, 7, 6);
    line(-6, -6, -1, -6);
  } else if (k == 7) {
    rect(-7, -7, 7, 7);
    rect(-4, 1, 4, 7);
    line(-3, -4, 3, -4);
  } else if (k == 8 || k == 9 || k == 11) {
    float f = k == 9 ? -1 : 1;
    line(-7 * f, 0, 6 * f, 0);
    line(6 * f, 0, 6 * f, 6);
    line(-7 * f, 0, -3 * f, -4);
    line(-7 * f, 0, -3 * f, 4);
    if (k == 11)
      d->AddCircle(p, 7, c);
  } else if (k == 10 || k == 16 || k == 17 || k == 23) {
    if (k != 17)
      line(-7, 0, 7, 0);
    if (k != 16)
      line(0, -7, 0, 7);
    if (k != 23)
      for (int i : {-1, 1}) {
        if (k != 17)
          line(7, 0, 4, 3 * i);
        if (k != 16)
          line(0, -7, 3 * i, -4);
      }
  } else if (k == 12) {
    rect(-7, 0, 0, 7);
    line(-1, 1, 7, -7);
    line(7, -7, 7, 0);
    line(7, -7, 0, -7);
  } else if (k == 21) {
    rect(-7, -7, 7, 7);
    for (int i : {-4, 0, 4})
      d->AddCircleFilled(p + P(i, i), 1.5, c);
  } else if (k == 22) {
    d->AddCircle(p, 4, c);
    for (int i = 0; i < 8; i++) {
      P v(cos(i * PI / 4), sin(i * PI / 4));
      d->AddLine(p + v * 6, p + v * 8, c, 1.5);
    }
  } else if (k == 24) {
    line(-5, -5, 5, 5);
    line(-5, 5, 5, -5);
  } else if (k == 25) {
    rect(-6, -1, 6, 7);
    rect(-4, -7, 4, -1);
  }
}
