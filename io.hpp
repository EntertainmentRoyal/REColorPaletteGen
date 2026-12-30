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
