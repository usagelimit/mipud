#pragma once
#include <map>
#include <numbers>
#include <cstdint>

namespace forge {
constexpr double pi = numbers::pi, tau = 2 * pi;
struct V {
    double x = 0, y = 0, z = 0;
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(double s) const { return {x * s, y * s, z * s}; }
    double dot(V b) const { return x * b.x + y * b.y + z * b.z; }
    V cross(V b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    V unit() const { return *this * (1 / sqrt(max(1e-30, dot(*this)))); }
};
constexpr V up{0, 1, 0};
V radial(double a, double r = 1, double y = 0) { return {sin(a) * r, y, cos(a) * r}; }
using Color = unsigned;
Color tint(Color c, double k) {
    auto ch = [&](int s) { return unsigned(min(255., ((c >> s) & 255) * k)) << s; };
    return ch(16) | ch(8) | ch(0);
}
struct Face {
    V a, b, c;
    Color color;
};
struct Mesh {
    vector<Face> faces;
    map<size_t, string> parts;
    void part(string name) { parts[faces.size()] = name; }
    uint32_t state = 42;
    double random() {
        state = state * 1664525u + 1013904223u;
        return state / 4294967296.;
    }
    Color vary(Color c, double d = .12) { return tint(c, 1 + (2 * random() - 1) * d); }
    void tri(V a, V b, V c, Color col) {
        V n = (b - a).cross(c - a);
        if (n.dot(n) > 1e-28)
            faces.push_back({a, b, c, col});
        if (faces.size() > 1200000)
            throw runtime_error("mesh exceeds 1.2M triangles");
    }
    void quad(V a, V b, V c, V d, Color col) {
        tri(a, b, c, col);
        tri(a, c, d, col);
    }
    // Eight corners in binary XYZ order. Chamfer all twelve edges.
    void block(array<V, 8> p, Color col, double bevel = 0) {
        constexpr int sides[][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4},
                                    {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}};
        auto inset = [&](int i, int normal) {
            V v = p[i];
            for (int j : {1, 2, 4})
                if (j != normal) {
                    V d = p[i ^ j] - p[i];
                    v = v + d * min(.32, bevel / sqrt(max(1e-25, d.dot(d))));
                }
            return v;
        };
        for (auto &f : sides) {
            int n = 7 ^ (f[0] ^ f[2]);
            quad(inset(f[0], n), inset(f[1], n), inset(f[2], n), inset(f[3], n), col);
        }
        if (!bevel)
            return;
        for (int i = 0; i < 8; i++) {
            auto patch = [&](V a, V b, V c, V outward) {
                if ((b - a).cross(c - a).dot(outward) < 0)
                    swap(b, c);
                tri(a, b, c, col);
            };
            patch(inset(i, 1), inset(i, 2), inset(i, 4), p[i] - p[7 ^ i]);
            for (int bit : {1, 2, 4})
                if (!(i & bit)) {
                    int u = bit == 1 ? 2 : 1, w = 7 ^ bit ^ u;
                    V a = inset(i, u), b = inset(i, w), c = inset(i | bit, w), d = inset(i | bit, u);
                    V out = p[i] - p[i ^ u ^ w];
                    patch(a, b, c, out);
                    patch(a, c, d, out);
                }
        }
    }
    void box(V p, V size, Color col, double angle = 0, double bevel = 0) {
        array<V, 8> v;
        for (int i = 0; i < 8; i++)
            v[i] = p + radial(angle + pi / 2, (i & 1 ? .5 : -.5) * size.x) +
                   radial(angle, (i & 4 ? .5 : -.5) * size.z, (i & 2 ? .5 : -.5) * size.y);
        block(v, col, bevel);
    }
    void wedge(double a, double b, double y, double h, double r, double top, double depth, Color col,
               double bevel = 0) {
        array<V, 8> v;
        for (int i = 0; i < 8; i++)
            v[i] = radial(i & 1 ? b : a, (i & 2 ? top : r) - (i & 4 ? 0 : depth), y + (i & 2 ? h : 0));
        block(v, col, bevel);
    }
    void rod(V a, V b, double r, double s, Color col, int count = 10, bool bottom = true,
             bool cap = true) {
        V axis = (b - a).unit(), x = axis.cross(abs(axis.y) < .9 ? up : V{1, 0, 0}).unit(),
          z = x.cross(axis);
        auto dir = [&](int i) { return x * sin(tau * i / count) + z * cos(tau * i / count); };
        for (int i = 0; i < count; i++) {
            V u = dir(i), v = dir(i + 1);
            quad(a + u * r, a + v * r, b + v * s, b + u * s, col);
            if (bottom)
                tri(a, a + v * r, a + u * r, col);
            if (cap)
                tri(b, b + u * s, b + v * s, col);
        }
    }
    void lathe(double y, double h, double r, double s, Color col, int n = 80, bool bottom = true,
               bool cap = true) {
        rod(up * y, up * (y + h), r, s, col, n, bottom, cap);
    }
};
} // namespace forge
