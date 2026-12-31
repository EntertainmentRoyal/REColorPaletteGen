#pragma once
#include "atlas.hpp"
#include "stb_image.h"
#include "stb_image_write.h"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
namespace fs = std::filesystem;
void saveFile(string path, int format, const Atlas &, const Viewer &,
              int channel);
string encodeRig();
void decodeRig(const string &data);
void openFile(string path, Atlas &, Viewer &, const char *password);
void imageFile(string path, int format, const Image &, int w, int h);
struct Part {
  string name;
  Mesh mesh;
  int material = 1;
};
struct Book {
  vector<Atlas> sheets{Atlas{}};
  vector<string> names{"Sheet 1"};
  vector<Part> parts{{"Object 1", {}, 0}};
  int page = 0, object = 0;
  vector<Cell> library;
  vector<Harmony> palettes;
};
inline Book book;
vector<Part> loadParts(string path);

vector<Harmony> readPalettes(string path);
void writePalettes(string path, const vector<Harmony> &items);
