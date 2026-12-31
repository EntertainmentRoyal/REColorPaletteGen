#include "io.hpp"
#include "ufbx.h"
#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#include <map>
#include <memory>
using namespace std;
static void requireMesh(bool valid) {
  if (!valid)
    throw runtime_error("Invalid mesh or import limit exceeded");
}
vector<Part> loadParts(string path) {
  vector<Part> parts;
  size_t count = 0;
  auto append = [&](int id, Face q) {
    requireMesh(++count <= 32768 && parts.size() <= 128);
    for (auto p : q)
      requireMesh(abs(p.x) < 1e10 && abs(p.y) < 1e10 && abs(p.z) < 1e10 &&
                  abs(p.u) < 11 && abs(p.v) < 11);
    parts.at(id).mesh.push_back(q);
  };
  auto file = fs::u8path(path);
  requireMesh(fs::file_size(file) <= 128 * 1024 * 1024);
  string ext = file.extension().string();
  for (auto &c : ext)
    c = tolower((unsigned char)c);
  if (ext == ".fbx") {
    ufbx_load_opts opts = {};
    opts.temp_allocator.memory_limit = 256 << 20;
    opts.result_allocator.memory_limit = 256 << 20;
    opts.ignore_animation = true;
    opts.ignore_embedded = true;
    ufbx_error error = {};
    unique_ptr<ufbx_scene, decltype(&ufbx_free_scene)> scene(
        ufbx_load_file(path.c_str(), &opts, &error), ufbx_free_scene);
    if (!scene)
      throw runtime_error("Could not read FBX");
    for (auto node : scene->nodes) {
      auto m = node->mesh;
      if (!m)
        continue;
      map<unsigned, int> slots;
      for (size_t f = 0; f < m->faces.count; f++) {
        auto face = m->faces[f];
        if (face.num_indices < 3)
          continue;
        requireMesh(face.num_indices < 65536);
        unsigned slot = m->face_material.count ? m->face_material[f] : 0;
        if (!slots.count(slot)) {
          slots[slot] = parts.size();
          string mat = slot < node->materials.count
                           ? node->materials[slot]->name.data
                           : to_string(slot + 1);
          parts.push_back({string(node->name.data) + " / " + mat, {}});
        }
        auto vertex = [&](unsigned idx) {
          auto p = ufbx_transform_position(
              &node->geometry_to_world,
              ufbx_get_vertex_vec3(&m->vertex_position, idx));
          auto t = m->vertex_uv.exists
                       ? ufbx_get_vertex_vec2(&m->vertex_uv, idx)
                       : ufbx_vec2{};
          return V{p.x, p.y, p.z, t.x, 1 - t.y};
        };
        auto b = face.index_begin;
        if (face.num_indices == 4)
          append(slots[slot],
                 {vertex(b), vertex(b + 1), vertex(b + 2), vertex(b + 3)});
        else {
          vector<uint32_t> ids(3 * (face.num_indices - 2));
          auto n = ufbx_triangulate_face(ids.data(), ids.size(), m, face);
          for (unsigned j = 0; j < n * 3; j += 3) {
            auto c = vertex(ids[j + 2]);
            append(slots[slot], {vertex(ids[j]), vertex(ids[j + 1]), c, c});
          }
        }
      }
    }
  } else {
    cgltf_options opt = {};
    cgltf_data *raw = nullptr;
    requireMesh(cgltf_parse_file(&opt, path.c_str(), &raw) ==
                cgltf_result_success);
    unique_ptr<cgltf_data, decltype(&cgltf_free)> doc(raw, cgltf_free);
    size_t total = 0;
    for (size_t i = 0; i < raw->buffers_count; i++) {
      auto &b = raw->buffers[i];
      requireMesh(b.size <= 128 * 1024 * 1024 &&
                  (total += b.size) <= 256 * 1024 * 1024);
      if (b.uri && strncmp(b.uri, "data:", 5) != 0) {
        string u = b.uri;
        requireMesh(u.find_first_of("\\:%") == string::npos &&
                    !fs::u8path(u).is_absolute());
        auto rel =
            fs::weakly_canonical(file.parent_path() / fs::u8path(u))
                .lexically_relative(fs::weakly_canonical(file.parent_path()));
        requireMesh(!rel.empty() && *rel.begin() != "..");
      }
    }
    requireMesh(cgltf_load_buffers(&opt, raw, path.c_str()) ==
                    cgltf_result_success &&
                cgltf_validate(raw) == cgltf_result_success);
    for (size_t n = 0; n < raw->nodes_count; n++) {
      auto node = raw->nodes + n;
      if (!node->mesh)
        continue;
      float m[16];
      cgltf_node_transform_world(node, m);
      for (size_t i = 0; i < node->mesh->primitives_count; i++) {
        auto &p = node->mesh->primitives[i];
        if (p.type != cgltf_primitive_type_triangles)
          continue;
        auto xyz = cgltf_find_accessor(&p, cgltf_attribute_type_position, 0),
             uv = cgltf_find_accessor(&p, cgltf_attribute_type_texcoord, 0);
        requireMesh(xyz && xyz->type == cgltf_type_vec3 &&
                    (!uv || uv->type == cgltf_type_vec2));
        string name = node->name ? node->name : "Mesh";
        name += " / ";
        name += p.material && p.material->name ? p.material->name
                                               : to_string(i + 1);
        int id = parts.size();
        parts.push_back({name, {}});
        size_t num = p.indices ? p.indices->count : xyz->count;
        requireMesh(num % 3 == 0 && num > 0);
        auto v = [&](size_t j) {
          size_t k = p.indices ? cgltf_accessor_read_index(p.indices, j) : j;
          float a[3] = {}, t[2] = {};
          requireMesh(k < xyz->count &&
                      cgltf_accessor_read_float(xyz, k, a, 3) &&
                      (!uv || (k < uv->count &&
                               cgltf_accessor_read_float(uv, k, t, 2))));
          auto pos = [&](int x) {
            return m[x] * a[0] + m[x + 4] * a[1] + m[x + 8] * a[2] + m[x + 12];
          };
          return V{pos(0), pos(1), pos(2), t[0], t[1]};
        };
        for (size_t j = 0; j < num; j += 3) {
          auto c = v(j + 2);
          append(id, {v(j), v(j + 1), c, c});
        }
      }
    }
  }
  requireMesh(count > 0);
  V lo{1e11, 1e11, 1e11}, hi = lo * (-1);
  for (auto &part : parts)
    for (auto &q : part.mesh)
      for (auto v : q) {
        lo = {min(lo.x, v.x), min(lo.y, v.y), min(lo.z, v.z)};
        hi = {max(hi.x, v.x), max(hi.y, v.y), max(hi.z, v.z)};
      }
  auto d = hi - lo;
  double scale = 2 / max({d.x, d.y, d.z, 1e-10});
  for (auto &part : parts)
    for (auto &q : part.mesh)
      for (auto &v : q) {
        auto t = (v - (lo + hi) * .5) * scale;
        v.x = t.x;
        v.y = t.y;
        v.z = t.z;
      }
  return parts;
}
