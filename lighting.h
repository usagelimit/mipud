#pragma once
namespace forge {
// Rasterize orthographic depth from the sky and sun, once per preview.
struct Depth {
    static constexpr int N = 1024;
    V axis, x, y;
    vector<float> z;
    explicit Depth(V light)
        : axis(light.unit()), x(axis.cross(up).unit()), y(x.cross(axis)), z(N * N, -2.f) {}
    V project(V p) const {
        return {(p.dot(x) + 1) * .5 * (N - 1), (p.dot(y) + 1) * .5 * (N - 1), p.dot(axis)};
    }
    void add(V a, V b, V c) {
        a = project(a);
        b = project(b);
        c = project(c);
        V u = b - a, v = c - a;
        double det = u.x * v.y - u.y * v.x;
        if (abs(det) < 1e-10)
            return;
        int x0 = max(0, int(min({a.x, b.x, c.x}))), x1 = min(N - 1, int(max({a.x, b.x, c.x})));
        int y0 = max(0, int(min({a.y, b.y, c.y}))), y1 = min(N - 1, int(max({a.y, b.y, c.y})));
        for (int j = y0; j <= y1; j++)
            for (int i = x0; i <= x1; i++) {
                double s = ((i - a.x) * v.y - (j - a.y) * v.x) / det,
                       t = ((j - a.y) * u.x - (i - a.x) * u.y) / det;
                if (s >= 0 && t >= 0 && s + t <= 1)
                    z[j * N + i] = max(z[j * N + i], float(a.z + s * u.z + t * v.z));
            }
    }
    double light(V p) const {
        auto q = project(p);
        int i = clamp(int(round(q.x)), 0, N - 1), j = clamp(int(round(q.y)), 0, N - 1);
        return q.z + .003 >= z[j * N + i] ? 1. : 0.;
    }
};
void shade(Mesh &m) {
    vector<double> k(m.faces.size(), .37);
    for (V l : {V{-.45, .72, .82}, V{.8, .5, -.4}, V{.12, 1, .01}, V{-.41, .4, -.77}, V{.8, .35, .5}}) {
        Depth d(l);
        for (auto &f : m.faces)
            d.add(f.a, f.b, f.c);
        size_t i = 0;
        for (auto &f : m.faces) {
            auto normal = (f.b - f.a).cross(f.c - f.a).unit();
            V p = (f.a + f.b + f.c) * (1. / 3.);
            double factor = max(0., normal.dot(d.axis));
            double lit = d.light(p) * .4;
            for (auto v : {f.a, f.b, f.c})
                lit += .2 * d.light(p * .3 + v * .7);
            k[i++] += (l.z == .82 ? .63 : .18) * factor * (.18 + .82 * lit);
        }
    }
    for (size_t i = 0; i < k.size(); i++) {
        auto &f = m.faces[i];
        if ((f.color >> 16) > 225 && (f.color & 255) < 102 && ((f.color >> 8) & 255) > 170)
            continue;
        f.color = tint(f.color, k[i]);
    }
}
} // namespace forge
