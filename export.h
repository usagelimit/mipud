#pragma once
#include <unordered_map>
namespace forge {
// GLB uses indexed positions and linear vertex colors. Flat normals are implicit.
struct Vertex {
    float x, y, z;
    array<uint16_t, 4> color;
    bool operator==(const Vertex &) const = default;
};
struct Hash {
    size_t operator()(Vertex v) const {
        hash<float> h;
        return h(v.x) ^ (h(v.y) * 31) ^ (h(v.z) * 997) ^
               (v.color[0] * 719u + v.color[1] * 31u + v.color[2]);
    }
};
void glb(const Mesh &m, ostream &out) {
    vector<Vertex> points;
    vector<unsigned char> indices;
    ostringstream nodes, meshes, access, roots;
    access << setprecision(9);
    int group = 0;
    for (auto it = m.parts.begin(); it != m.parts.end(); ++it, ++group) {
        auto end = next(it) == m.parts.end() ? m.faces.size() : next(it)->first;
        unordered_map<Vertex, uint32_t, Hash> seen;
        array<float, 3> lo{1e20f, 1e20f, 1e20f}, hi{-1e20f, -1e20f, -1e20f};
        auto start = points.size();
        vector<uint32_t> local;
        for (auto index = it->first; index < end; index++) {
            auto &f = m.faces[index];
            auto linear = [&](int s) {
                double c = ((f.color >> s) & 255) / 255.;
                return uint16_t(round(65535 * (c < .04045 ? c / 12.92 : pow((c + .055) / 1.055, 2.4))));
            };
            array<uint16_t, 4> col{linear(16), linear(8), linear(0), 65535};
            for (auto p : {f.a, f.b, f.c}) {
                Vertex v{float(p.x), float(p.y), float(p.z), col};
                auto [it, added] = seen.emplace(v, uint32_t(points.size() - start));
                if (added) {
                    points.push_back(v);
                    int j = 0;
                    for (float x : {v.x, v.y, v.z}) {
                        lo[j] = min(lo[j], x);
                        hi[j] = max(hi[j], x);
                        ++j;
                    }
                }
                local.push_back(it->second);
            }
        }
        size_t count = points.size() - start;
        if (!count)
            throw runtime_error("empty mesh part");
        bool shortIndex = count < 65535;
        size_t offset = indices.size();
        for (uint32_t i : local)
            for (int j = 0; j < (shortIndex ? 2 : 4); j++)
                indices.push_back((i >> (8 * j)) & 255);
        while (indices.size() % 4)
            indices.push_back(0);
        if (group) {
            nodes << ",";
            roots << ",";
            meshes << ",";
            access << ",";
        }
        roots << group;
        nodes << R"({"name":")" << it->second << R"(","mesh":)" << group << "}";
        meshes << R"({"primitives":[{"attributes":{"POSITION":)" << group * 3 << R"(,"COLOR_0":)"
               << group * 3 + 1 << R"(},"indices":)" << group * 3 + 2 << R"(,"material":0}]})";
        access << R"({"bufferView":0,"byteOffset":)" << 20 * start
               << R"(,"componentType":5126,"type":"VEC3","count":)" << count << R"(,"min":[)" << lo[0]
               << "," << lo[1] << "," << lo[2] << R"(],"max":[)" << hi[0] << "," << hi[1] << "," << hi[2]
               << R"(]},{"bufferView":0,"byteOffset":)" << 20 * start + 12
               << R"(,"componentType":5123,"normalized":true,"type":"VEC4","count":)" << count
               << R"(},{"bufferView":1,"byteOffset":)" << offset << R"(,"componentType":)"
               << (shortIndex ? 5123 : 5125) << R"(,"type":"SCALAR","count":)" << local.size() << "}";
    }
    static_assert(sizeof(Vertex) == 20);
    unsigned vb = unsigned(points.size() * 20), ib = unsigned(indices.size());
    ostringstream js;
    js << R"({"asset":{"version":"2.0","generator":"MIPUD"},"scene":0,"scenes":[{"nodes":[)"
       << roots.str() << R"(]}],"nodes":[)" << nodes.str() << R"(],"meshes":[)" << meshes.str()
       << R"(],"materials":[{"doubleSided":true,"pbrMetallicRoughness":{"metallicFactor":0,"roughnessFactor":0.82}}],"buffers":[{"byteLength":)"
       << vb + ib << R"(}],"bufferViews":[{"buffer":0,"byteStride":20,"target":34962,"byteLength":)"
       << vb << R"(},{"buffer":0,"target":34963,"byteOffset":)" << vb << R"(,"byteLength":)" << ib
       << R"(}],"accessors":[)" << access.str() << "]}";
    string json = js.str();
    while (json.size() % 4)
        json += ' ';
    auto word = [&](uint32_t n) { out.write(reinterpret_cast<char *>(&n), 4); };
    word(0x46546c67);
    word(2);
    word(28 + uint32_t(json.size()) + vb + ib);
    word(uint32_t(json.size()));
    word(0x4e4f534a);
    out << json;
    word(vb + ib);
    word(0x004e4942);
    out.write(reinterpret_cast<char *>(points.data()), vb);
    out.write(reinterpret_cast<char *>(indices.data()), ib);
}
void obj(const Mesh &m, ostream &out) {
    int i = 1;
    for (auto &f : m.faces) {
        for (auto p : {f.a, f.b, f.c})
            out << "v " << p.x << " " << p.y << " " << p.z << "\n";
        out << "f " << i << " " << i + 1 << " " << i + 2 << "\n";
        i += 3;
    }
}
} // namespace forge
