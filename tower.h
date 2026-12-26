#pragma once
namespace forge {
constexpr Color stone = 0xc2ad8c, cream = 0xe6d3aa, oak = 0x804527, dark = 0x482d25, iron = 0x34313a,
                brass = 0xe5a344, glass = 0xffc451, mortar = 0x645951;

// Local facade coordinates follow the circumference of the shaft.
void portal(Mesh &m, double angle, double y, bool door) {
    double r = door ? .77 : .405, h = door ? 1.9 : 1.2, trim = door ? .28 : .17;
    auto p = [&](double x, double v, double z) {
        return radial(angle, z, v + y) + radial(angle + pi / 2, x);
    };
    auto box = [&](double x, double v, double z, V size, Color c, double bevel = .01) {
        m.box(p(x, v, z), size, c, angle, bevel);
    };
    // Splayed jambs, keystone and radial voussoirs.
    for (int side : {-1, 1})
        for (int i = 0; i < 5; i++)
            box(side * (r + trim / 2), h * (i + .5) / 5, 2.98, {trim, h / 5 - .008, .56}, m.vary(cream),
                .021);
    for (int j = 0; j < 13; j++) {
        array<V, 8> v;
        for (int i = 0; i < 8; i++) {
            double a = pi * ((j + (i & 1 ? .99 : .01)) / 13. - .5);
            double d = r + (i & 2 ? trim * (j == 6 ? 1.35 : 1) : 0);
            v[i] = p(sin(a) * d, h + cos(a) * d, i & 4 ? (j == 6 ? 3.34 : 3.26) : 2.69);
        }
        m.block(v, m.vary(cream), .012);
    }
    int n = door ? 14 : 16;
    for (int i = 0; i < n; i++) {
        double w = 2 * r / n, x = -r + w * (i + .5), ht = h + sqrt(r * r - x * x);
        box(x, ht / 2, 2.945, {w - .002, ht, .09}, door ? m.vary(oak, .2) : glass, .004);
    }
    box(0, -.045, 3.02, {2 * (r + trim) + .18, .15, .76}, cream, .025);
    if (!door) {
        for (double x : {-.2, 0., .2})
            box(x, .77, 3.012, {.035, 1.55, .05}, iron);
        for (double v : {.4, .8, 1.2})
            box(0, v, 3.02, {2 * r, .036, .07}, iron);
        return;
    }
    for (double v : {.36, 1.56})
        for (int sign : {-1, 1}) {
            box(sign * .41, v, 3.017, {.68, .115, .055}, iron);
            for (double x : {.16, .36, .64})
                m.rod(p(sign * x, v, 3.04), p(sign * x, v, 3.08), .031, .019, brass);
        }
    for (int j = 0; j < 20; j++) {
        auto ring = [&](int i) {
            return p(.2 + .1 * sin(i * tau / 20), .9 + .1 * cos(i * tau / 20), 3.09);
        };
        m.rod(ring(j), ring(j + 1), .018, .018, brass, 6);
    }
    for (int sign : {-1, 1}) {
        double x = sign * 1.34;
        box(x, 1.83, 3.13, {.08, .08, .69}, iron);
        box(x, 1.49, 3.42, {.24, .39, .24}, glass);
        for (double dx : {-.12, .12})
            for (double dz : {-.12, .12})
                box(x + dx, 1.49, 3.42 + dz, {.026, .43, .026}, iron);
        m.rod(p(x, 1.69, 3.42), p(x, 1.85, 3.42), .25, .05, iron, 6);
        box(x, 1.26, 3.42, {.33, .06, .33}, brass);
    }
}

void watchtower(Mesh &m, int levels, Color slate) {
    const double top = 4.2 + levels * 3.2;
    m.part("Foundation");
    m.lathe(-.26, .28, 5.25, 5.17, 0x514547);
    for (int ring = 0; ring < 5; ring++) {
        int n = 32 + ring * 4;
        double r = 3.52 + .32 * ring;
        for (int i = 0; i < n; i++) {
            double a = (i + ring * .37) * tau / n;
            m.wedge(a, a + tau / n - .002, .01, .075 + m.random() * .035, r, r, .313, m.vary(0x947c63),
                    .012);
        }
    }
    m.part("Limestone");
    m.lathe(.04, top, 2.89, 2.89, mortar);
    int rows = int(round(top / .325));
    double dy = top / rows;
    for (int j = 0; j < rows; j++) {
        if (j % 10 == 0)
            m.part("Masonry_" + to_string(1 + j / 10));
        int n = 26 + int(m.random() * 4);
        double y = j * dy, phase = m.random(), base = 3.05 + max(0., 1.1 - y) * .29;
        for (int i = 0; i < n; i++) {
            double a = (i + phase) * tau / n, b = a + tau / n;
            // Clip the ends of stones at the local arch profile.
            auto gap = [&](double axis, double low, double h, double width) {
                double v = y + dy * .5 - low;
                if (v < 0 || v >= h + width)
                    return;
                double half = (sqrt(max(0., width * width - pow(max(0., v - h), 2))) + .052) / 3.;
                double center = (a + b) * .5 - remainder((a + b) * .5 - axis, tau);
                if (b <= center - half || a >= center + half)
                    return;
                if ((a + b) * .5 < center)
                    b = min(b, center - half);
                else
                    a = max(a, center + half);
            };
            gap(0, .78, 1.9, .77);
            for (int k = 0; k < levels; k++)
                for (int w = 0; w < 6; w++)
                    gap(w * tau / 6, 4.8 + k * 3.2, 1.2, .405);
            if (b - a < .02)
                continue;
            double r = base + m.random() * .061;
            m.wedge(a + .0015, b - .0015, y, dy - .012, r, r - .009, r - 2.8, m.vary(stone, .16), .026);
        }
    }
    m.part("Steps");
    for (int i = 0; i < 5; i++)
        m.box({0, .085 * (i + 1), 4.25 - i * .26}, {2.34 - .06 * i, .17 * (i + 1), .48}, m.vary(cream),
              0, .028);
    m.part("Gate");
    portal(m, 0, .82, true);
    for (int k = 0; k < levels; k++) {
        m.part("Windows_" + to_string(k + 1));
        double y = 4.2 + k * 3.2;
        m.lathe(y - .17, .17, 3.09, 3.25, stone);
        m.lathe(y, .15, 3.26, 3.26, cream);
        for (int i = 0; i < 6; i++)
            portal(m, i * tau / 6, y + .6, false);
    }
    m.part("Banners");
    // Embroidered standards hanging in the bays between windows.
    for (int bay = 0; bay < 6; bay += 2) {
        double a = (bay + .5) * tau / 6;
        auto p = [&](double x, double y, double extra = 0.) {
            return radial(a, 3.29 + .055 * sin(13 * x + y) + extra,
                          top - .83 - y - max(0., y - 1.5) * (.95 - 2 * abs(x))) +
                   radial(a + pi / 2, x);
        };
        m.rod(p(-.59, 0), p(.59, 0), .042, .042, brass);
        for (int i = 0; i < 22; i++)
            for (int j = 0; j < 28; j++) {
                double x = (i - 11) * .04, y = j * .075;
                Color c = (i == 0 || i == 21 || j == 27 || j == 1) ? brass : 0x982634;
                m.quad(p(x, y), p(x, y + .075), p(x + .04, y + .075), p(x + .04, y), c);
            }
        for (int i = 0; i < 16; i++) {
            auto ray = [&](int k) {
                double t = tau * k / 16, r = k % 2 ? .094 : k % 4 ? .21 : .29;
                return p(r * sin(t), .84 + r * cos(t) * (k % 4 ? 1 : 1.9), .085);
            };
            m.tri(p(0, .84, .085), ray(i), ray(i + 1), brass);
        }
    }
    m.part("Ivy");
    // Ivy trails with a raised midrib on each leaf.
    for (int patch = 0; patch < 7; patch++) {
        double axis = patch == 6 ? -.62 : (patch + .5) * tau / 6;
        double start = patch == 6 ? 4.03 : top - 1.16;
        if (patch != 6 && patch % 2 == 0)
            continue;
        for (int branch = 0; branch < 10; branch++) {
            double a = axis + .45 * (m.random() - .5);
            int count = 6 + int(m.random() * 21);
            for (int i = 0; i < count; i++) {
                double y = start - .112 * i;
                a += .048 * (m.random() - .5);
                for (double sign : {-1., 1.}) {
                    double r = 3.13 + .07 * m.random() + max(0., 1.1 - y) * .31;
                    if (y > 4 && fmod(y - 4., 3.2) < .43)
                        r += .15;
                    V v = radial(a, r, y), u = radial(a + pi / 2, sign * (.08 + m.random() * .11), -.13);
                    V side = radial(a + pi / 2, .058, .069);
                    V mid = v + u * .42 + radial(a, .059);
                    Color c = m.vary(i < 10 ? 0x628142 : 0x859241, .31);
                    for (double k : {-1., 1.}) {
                        V corner = v + u * .4 + side * k;
                        V left = k < 0 ? v : v + u, right = k < 0 ? v + u : v;
                        m.tri(left, corner, mid, c);
                        m.tri(mid, corner, right, c);
                    }
                }
            }
        }
    }
    m.part("Gallery");
    // Braced timber lantern gallery.
    m.lathe(top - .23, .24, 3.14, 3.56, cream);
    m.lathe(top, .19, 3.72, 3.72, dark);
    m.lathe(top + .17, 2.06, 3.12, 3.12, 0x39252a);
    for (int i = 0; i < 24; i++) {
        double a = i * tau / 24, b = a + tau / 24;
        m.rod(radial(a, 3.02, top - 1.03), radial(a, 3.65, top), .123, .14, oak, 6);
        m.box(radial(a, 3.34, top + 1.26), {.18, 2.22, .25}, m.vary(oak), a, .021);
        m.wedge(a + .02, b - .02, top + .35, 1.65, 3.17, 3.17, .08, m.vary(glass, .08));
        for (int j = 1; j <= 3; j++) {
            double t = a + (b - a) * j / 4;
            m.box(radial(t, 3.2, top + 1.14), {.038, 1.83, .05}, dark, t);
        }
        for (double y : {.47, 1.24, 1.93})
            m.wedge(a + .0005, b - .0005, top + y, .058, 3.23, 3.23, .14, dark);
        m.rod(radial(a, 3.38, top + 1.62), radial(a + .11, 3.38, top + 2.13), .074, .074, oak, 5);
        m.box(radial(a, 3.65, top + .63), {.1, .94, .1}, oak, a);
        for (int d : {-1, 1})
            m.rod(radial(a, 3.65, top + .6 + d * .34), radial(b, 3.65, top + .6 - d * .34), .045, .045,
                  oak, 5);
    }
    for (double y : {.18, 1.04, 2.12})
        m.lathe(top + y, .095, 3.75, 3.75, oak);
    m.part("Roof");
    double e = top + 2.24;
    m.lathe(e, .18, 3.84, 4.17, dark);
    m.lathe(e + .17, .075, 4.19, 4.19, brass);
    double pitch = .232;
    auto radius = [](double t) { return .12 + 3.98 * pow(1. - t, 1.38); };
    for (int j = 0; j < 21; j++) {
        if (j % 5 == 0)
            m.part("Slate_" + to_string(j / 5 + 1));
        double r = radius(j / 21.), s = radius((j + 1) / 21.);
        int n = max(10, int(round(tau * r / .39)));
        double y = e + .25 + j * pitch;
        m.lathe(y, pitch, r - .045, s - .045, tint(slate, .56), 80, j == 0, j == 20);
        for (int i = 0; i < n; i++) {
            double a = (i + (j % 2) * .5) * tau / n;
            m.wedge(a, a + tau / n - .0015, y - .04, pitch + .045, r + .075, s, .095, m.vary(slate, .24),
                    .012);
        }
    }
    m.part("Finial");
    double peak = e + .25 + 21 * pitch;
    m.lathe(peak - .49, .62, .39, .09, brass);
    m.lathe(peak, 1.65, .048, .036, brass);
    for (int j = 0; j < 8; j++)
        m.lathe(peak + 1.54 + j * .035, .035, .14 * sin(pi * j / 8), .14 * sin(pi * (j + 1) / 8), brass,
                16, false, false);
    m.part("Pennant");
    for (int i = 0; i < 28; i++) {
        auto flag = [&](int j, double v) {
            double t = j / 28.;
            return V{2.54 * t, peak + 1.07 + .13 * sin(t * 6) + v * .4 * (1 - t), .29 * sin(8 * t)};
        };
        for (int band = 0; band < 3; band++) {
            double stops[] = {-1, -.72, .72, 1};
            double a = stops[band], b = stops[band + 1];
            m.quad(flag(i, a), flag(i + 1, a), flag(i + 1, b), flag(i, b), band == 1 ? 0xba2c31 : brass);
        }
    }
}
} // namespace forge
