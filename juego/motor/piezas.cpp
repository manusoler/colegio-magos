#include "piezas.h"
namespace magos {
void arch(Mesh& m, V3 p, float w, float h, float depth, Color c, Material mat, int n) {
    // Marco apuntado: dos jambas y dos arcos que se juntan en la clave.
    const float t = .34f + w * .04f, r = w * .5f, spring = h - r * 1.25f;
    for (float s : {-1.f, 1.f}) {
        m.box(p + V3{s * (r + t * .5f), spring * .5f, 0}, {t, spring, depth}, c, mat);
        m.box(p + V3{s * (r + t * .5f), spring, 0}, {t * 1.35f, .22f, depth * 1.15f}, tint(c, 1.1f), Mate);
        V in{r, spring}, out{r + t, spring};
        for (int i = 1; i <= n; i++) {
            float u = float(i) / n;
            auto curve = [&](float half, float top) {
                return V{half * cosf(u * PI * .5f), spring + top * sinf(u * PI * .5f) * (1 - .12f * (1 - u))};
            };
            V a = curve(r, r * 1.25f), b = curve(r + t, r * 1.25f + t * 1.1f);
            auto q = [&](V v, float z) { return p + V3{v.x * s, v.z, z * depth * .5f}; };
            for (float z : {-1.f, 1.f})
                m.quad(q(in, z), q(out, z), q(b, z), q(a, z), i % 2 ? c : tint(c, 1.07f));
            m.quad(q(in, -1), q(in, 1), q(a, 1), q(a, -1), tint(c, .85f));
            m.quad(q(out, -1), q(out, 1), q(b, 1), q(b, -1), tint(c, 1.1f));
            in = a;
            out = b;
        }
    }
}
// Relleno del hueco de un arco, visto de frente.
static void fill(Mesh& m, V3 p, float w, float h, Color c, Material mat) {
    const float r = w * .5f, spring = h - r * 1.25f;
    m.quad(p + V3{-r, 0, 0}, p + V3{r, 0, 0}, p + V3{r, spring, 0}, p + V3{-r, spring, 0}, c, mat);
    for (float s : {-1.f, 1.f}) {
        V last{r, spring};
        for (int i = 1; i <= 8; i++) {
            float u = i / 8.f;
            V a{r * cosf(u * PI * .5f), spring + r * 1.25f * sinf(u * PI * .5f) * (1 - .12f * (1 - u))};
            m.tri(p + V3{0, spring, 0}, p + V3{last.x * s, last.z, 0}, p + V3{a.x * s, a.z, 0}, c, mat);
            last = a;
        }
    }
}
void doorway(Mesh& m, V3 p, float w, float h, Color leaf, Color accent) {
    arch(m, p, w, h, .9f, paleStone);
    fill(m, p + Z * .06f, w, h, leaf, Madera);
    m.box(p + V3{0, h * .42f, .1f}, {.08f, h * .84f, .1f}, darkWood);
    for (float s : {-1.f, 1.f}) {
        for (float y : {.2f, .55f})
            m.box(p + V3{s * w * .25f, h * y, .1f}, {w * .4f, .12f, .08f}, 0x4a3a66, Cromo);
        m.ball(p + V3{s * .22f, h * .38f, .2f}, {.1f, .1f, .1f}, gold, 8, 5, Oro);
    }
    m.ball(p + V3{0, h + .3f, .4f}, {.3f, .3f, .2f}, accent, 10, 6, Luz);
}
void gothic(Mesh& m, V3 p, float w, float h, Color glass, Color frame, int panes) {
    fill(m, p + Z * .03f, w, h, glass, Luz);
    const float spring = h - w * .625f;
    for (int i = 1; i < panes; i++)
        m.box(p + V3{-w * .5f + w * i / panes, h * .44f, .06f}, {.09f, h * .88f, .09f}, frame);
    for (float y = 1.1f; y < spring; y += 1.25f)
        m.box(p + V3{0, y, .06f}, {w, .07f, .08f}, frame);
    arch(m, p, w, h, .34f, frame, Mate, 6);
    m.box(p + V3{0, -.12f, .12f}, {w + .7f, .24f, .5f}, frame);
}
void window(Mesh& m, V3 p, float yaw, float w, float h, Color glass) {
    Pose keep = m.pose;
    m.pose = keep.moved(p).yaw(yaw);
    gothic(m, {}, w, h, glass, paleStone, w > 1.6f ? 2 : 1);
    m.pose = keep;
}
void tower(Mesh& m, V3 p, float r, float h, Color c, Color roof, float cone, int windows, uint32_t seed) {
    Random rnd{seed};
    m.rod(p, p + Y * (h * .12f), r * 1.12f, r * 1.02f, tint(c, .9f), 14, Piedra, false);
    m.rod(p + Y * (h * .12f), p + Y * h, r * 1.02f, r * .97f, c, 14, Piedra, false, .92f);
    m.rod(p + Y * (h * .55f), p + Y * (h * .55f + .4f), r * 1.07f, r * 1.07f, paleStone, 14);
    m.rod(p + Y * (h - 1.3f), p + Y * h, r * 1.0f, r * 1.2f, paleStone, 14, Mate, true);
    roof = roofTone(roof);
    m.rod(p + Y * h, p + Y * (h + cone * .22f), r * 1.34f, r * .92f, roof, 14, Mate, true);
    m.rod(p + Y * (h + cone * .22f), p + Y * (h + cone), r * .92f, 0, tint(roof, 1.13f), 14);
    m.rod(p + Y * (h + cone - .3f), p + Y * (h + cone + 1.4f), .1f, .05f, gold, 5, Oro);
    m.ball(p + Y * (h + cone + .5f), {.3f, .3f, .3f}, gold, 8, 5, Oro);
    const Pose keep = m.pose;
    for (int i = 0; i < windows; i++) {
        // Las ventanas suben en espiral por el lado que se ve desde el patio.
        const float a = PI + (i % 3 - 1) * .8f + rnd.range(-.12f, .12f), y = h * (.24f + .62f * i / std::max(1, windows - 1));
        m.pose = keep.moved(p + at(fwd(a) * (r * 1.0f), y)).yaw(a + PI);
        gothic(m, {}, .85f, 2, rnd.pick(4) ? 0xffcf6b : 0x6c62b8, paleStone, 1);
    }
    m.pose = keep;
}
void merlons(Mesh& m, V3 a, V3 b, Color c) {
    const V3 d = b - a;
    const float len = d.len();
    const int n = std::max(1, int(len / 1.9f));
    const bool alongX = fabsf(d.x) > fabsf(d.z);
    for (int i = 0; i < n; i++)
        m.box(a + d * ((i + .5f) / n) + Y * .5f, alongX ? V3{1.05f, 1, .7f} : V3{.7f, 1, 1.05f}, c);
}
void gable(Mesh& m, V3 lo, V3 hi, float rise, bool alongX, Color c) {
    // Tejado a dos aguas con vuelo sobre un rectángulo a la altura de lo.y.
    const float e = .7f;
    c = roofTone(c);
    lo = lo - V3{e, 0, e};
    hi = hi + V3{e, 0, e};
    const float y = lo.y, top = lo.y + rise;
    const V3 mid = (lo + hi) * .5f;
    if (alongX) {
        V3 r0{lo.x, top, mid.z}, r1{hi.x, top, mid.z};
        m.quad({lo.x, y, hi.z}, {hi.x, y, hi.z}, r1, r0, c);
        m.quad({hi.x, y, lo.z}, {lo.x, y, lo.z}, r0, r1, tint(c, .9f));
        m.tri({lo.x, y, lo.z}, {lo.x, y, hi.z}, r0, stone);
        m.tri({hi.x, y, lo.z}, {hi.x, y, hi.z}, r1, stone);
        m.rod(r0, r1, .2f, .2f, gold, 6, Oro);
    } else {
        V3 r0{mid.x, top, lo.z}, r1{mid.x, top, hi.z};
        m.quad({lo.x, y, lo.z}, {lo.x, y, hi.z}, r1, r0, c);
        m.quad({hi.x, y, hi.z}, {hi.x, y, lo.z}, r0, r1, tint(c, .9f));
        m.tri({lo.x, y, hi.z}, {hi.x, y, hi.z}, r1, stone);
        m.tri({lo.x, y, lo.z}, {hi.x, y, lo.z}, r0, stone);
        m.rod(r0, r1, .2f, .2f, gold, 6, Oro);
    }
}
void emblem3(Mesh& m, V3 p, float r, int house) {
    // Cada figura se pinta un poco por delante de la anterior.
    float z = 0;
    emblem(house, [&](V a, V b, V c, Color k) {
        z += .0006f;
        m.tri(p + V3{a.x * r, a.z * r, z}, p + V3{b.x * r, b.z * r, z}, p + V3{c.x * r, c.z * r, z}, k);
    });
}
void banner(Mesh& m, V3 p, float w, float h, int house) {
    const auto& k = houses[house];
    const float r = w * .5f;
    m.rod(p + V3{-r - .2f, .06f, .06f}, p + V3{r + .2f, .06f, .06f}, .07f, .07f, gold, 6, Oro);
    m.quad(p + V3{-r, -h, 0}, p + V3{0, -h - r * .7f, 0}, p + V3{0, 0, 0}, p + V3{-r, 0, 0}, k.main);
    m.quad(p + V3{0, -h - r * .7f, 0}, p + V3{r, -h, 0}, p + V3{r, 0, 0}, p + V3{0, 0, 0}, tint(k.main, .92f));
    for (float s : {-1.f, 1.f}) {
        m.quad(p + V3{s * r, -h, .02f}, p + V3{s * r * .84f, -h - r * .1f, .02f}, p + V3{s * r * .84f, 0, .02f},
               p + V3{s * r, 0, .02f}, gold, Oro);
        m.quad(p + V3{s * r, -h, .02f}, p + V3{0, -h - r * .7f, .02f}, p + V3{0, -h - r * .5f, .02f},
               p + V3{s * r, -h + r * .2f, .02f}, gold, Oro);
    }
    emblem3(m, p + V3{0, -h * .46f, .04f}, w * .34f, house);
}
void pole(Mesh& m, V3 p, int house) {
    m.cylinder(p + Y * .2f, .5f, .4f, deepStone, 8, Piedra);
    m.rod(p, p + Y * 6.2f, .11f, .08f, 0x4a3a66, 8);
    m.ball(p + Y * 6.35f, {.22f, .22f, .22f}, gold, 8, 6, Oro);
    // Tela por las dos caras.
    const Pose keep = m.pose;
    for (int i = 0; i < 2; i++) {
        m.pose = keep.moved(p + V3{0, 5.8f, 0}).yaw(i * PI);
        banner(m, {0, 0, .1f}, 1.7f, 2.7f, house);
    }
    m.pose = keep;
}
void tree(Mesh& m, V3 p, float h, int kind) {
    constexpr Color leaves[][2] = {{0x8c4fd6, 0xb67cf2}, {0x1c9c8e, 0x3fc9a6}, {0xe0609f, 0xff93bd}, {0x3f8f63, 0x74bf62}};
    // Otoño dorado, invierno nevado, primavera en flor y verano verde.
    constexpr Color fall[][2] = {{0x8c4fd6, 0xb67cf2}, {0xd9782c, 0xffb04a}, {0xe0609f, 0xff93bd}, {0xc9a22e, 0xf2d05a}};
    constexpr Color snow[][2] = {{0xc9cdee, 0xf4f5ff}, {0xb9d3e6, 0xeefaff}, {0xd6c6ea, 0xfaf0ff}, {0xbfd0e0, 0xf0f6ff}};
    constexpr Color bloom[][2] = {{0xb07cf0, 0xd9b4ff}, {0x37b585, 0x7fe0a6}, {0xff8fc0, 0xffc4de}, {0x5cb86a, 0xa4e07c}};
    const auto& c = (season == Autumn ? fall : season == Winter ? snow : season == Spring ? bloom : leaves)[kind % 4];
    m.rod(p, p + V3{.15f, h * .5f, 0}, .42f, .24f, 0x6d4450, 7, Mate, false, .8f);
    for (float s : {-1.f, 1.f})
        m.rod(p + Y * (h * .36f), p + V3{s * h * .2f, h * .6f, s * .4f}, .17f, .1f, 0x6d4450, 6, Mate, false);
    m.ball(p + V3{.1f, h * .78f, 0}, V3{.31f, .25f, .31f} * h, c[0], 10, 6, Mate, .72f);
    m.ball(p + V3{-h * .2f, h * .62f, .5f}, V3{.2f, .16f, .2f} * h, c[1], 8, 5, Mate, .75f);
    m.ball(p + V3{h * .22f, h * .66f, -.3f}, V3{.2f, .17f, .2f} * h, tint(c[1], .94f), 8, 5, Mate, .75f);
}
void cypress(Mesh& m, V3 p, float h) {
    m.rod(p, p + Y * (h * .2f), .2f, .18f, 0x6d4450, 6);
    m.rod(p + Y * (h * .12f), p + Y * (h * .42f), h * .06f, h * .115f, 0x1d6a72, 9, Mate, false, .8f);
    m.rod(p + Y * (h * .42f), p + Y * h, h * .115f, 0, 0x27827f, 9);
}
void bench(Mesh& m, V3 p, float yaw) {
    const Pose keep = m.pose;
    m.pose = keep.moved(p).yaw(yaw);
    for (float s : {-1.f, 1.f})
        m.box({s * .8f, .24f, 0}, {.24f, .48f, .6f}, deepStone);
    m.box({0, .53f, 0}, {2.2f, .13f, .7f}, 0xa76a43, Madera);
    m.box({0, .95f, -.33f}, {2.2f, .5f, .1f}, 0xb9774b, Madera);
    m.pose = keep;
}
void shrub(Mesh& m, V3 p, V3 s, Color c) {
    m.roundBox(p + Y * (s.y * .5f), s, std::min(s.x, s.z) * .22f, c, Mate, .72f);
}
void flowers(Mesh& m, V3 p, float r, uint32_t seed) {
    Random rnd{seed};
    constexpr Color petals[] = {0xff78c4, 0xffd257, 0x9b7bff, 0x6ff5ff, 0xfff3d9};
    for (int i = 0; i < 9; i++) {
        V3 q = p + at(fwd(rnd.range(0, TAU)) * (r * sqrtf(rnd.range())));
        const float h = rnd.range(.25f, .5f);
        if (season == Winter)
            continue;
        m.rod(q, q + Y * h, .025f, .02f, 0x2f9a68, 4, Mate, false);
        m.ball(q + Y * h, {.11f, .08f, .11f}, petals[rnd.pick(5)], 6, 4);
    }
}
void crystal(Mesh& m, V3 p, float h, Color c) {
    const float r = h * .24f;
    m.rod(p, p + Y * (h * .62f), r * .7f, r, c, 6, Cristal, false);
    m.rod(p + Y * (h * .62f), p + Y * h, r, 0, tint(c, 1.2f), 6, Cristal);
}
void streetLamp(Mesh& m, V3 p, Color c) {
    m.cylinder(p + Y * .15f, .32f, .3f, 0x3c3066, 8);
    m.rod(p, p + Y * 2.7f, .085f, .065f, 0x3c3066, 7);
    m.rod(p + Y * 2.7f, p + Y * 2.8f, .3f, .3f, gold, 6, Oro);
    m.rod(p + Y * 2.8f, p + Y * 3.3f, .2f, .27f, c, 6, Luz);
    m.rod(p + Y * 3.3f, p + Y * 3.62f, .38f, .03f, 0x3c3066, 6);
}
void balustrade(Mesh& m, V3 a, V3 b, Color c) {
    const V3 d = b - a;
    const float len = d.len();
    const int n = std::max(1, int(len / .8f));
    for (int i = 0; i <= n; i++) {
        const V3 p = a + d * (float(i) / n);
        const bool post = i % 5 == 0 || i == n;
        m.box(p + Y * .5f, post ? V3{.36f, 1.1f, .36f} : V3{.17f, .9f, .17f}, c);
        if (post)
            m.ball(p + Y * 1.18f, {.18f, .18f, .18f}, tint(c, 1.1f), 7, 5);
    }
    m.rod(a + Y * .97f, b + Y * .97f, .15f, .15f, tint(c, 1.08f), 6);
}
void steps(Mesh& m, V lo, V hi, float top, bool northUp, Color c, int n) {
    const float w = hi.x - lo.x, l = (hi.z - lo.z) / n;
    for (int i = 0; i < n; i++) {
        const float y = top * (i + 1) / n, z = northUp ? hi.z - l * (i + .5f) : lo.z + l * (i + .5f);
        m.box({(lo.x + hi.x) * .5f, y * .5f, z}, {w, y, l}, i % 2 ? c : tint(c, 1.06f), Mate, .85f, false);
    }
}
void table(Mesh& m, V3 p, float w, float l, Color top, Color runner) {
    m.box(p + Y * .92f, {w, .14f, l}, top, Madera);
    m.box(p + Y * 1.0f, {w * .42f, .03f, l * .98f}, runner);
    const int legs = l > 4 ? 5 : 2;
    const float inset = std::min(.6f, l * .2f);
    for (int i = 0; i < legs; i++)
        for (float s : {-1.f, 1.f})
            m.box(p + V3{s * w * .36f, .43f, mix(-l * .5f + inset, l * .5f - inset, float(i) / (legs - 1))},
                  {.2f, .86f, .24f}, darkWood);
}
void shelf(Mesh& m, V3 p, float yaw, float w, float h, uint32_t seed) {
    const Pose keep = m.pose;
    m.pose = keep.moved(p).yaw(yaw);
    Random rnd{seed};
    constexpr Color books[] = {0xd9304c, 0x3b72ee, 0xff8a1c, 0x18a877, 0x8c4fd6, 0xffd257, 0x25c4b4, 0xe0609f};
    m.box({0, h * .5f, -.25f}, {w, h, .1f}, darkWood, Madera);
    for (float s : {-1.f, 1.f})
        m.box({s * w * .5f, h * .5f, 0}, {.14f, h, .6f}, wood, Madera);
    const int rows = std::max(2, int(h / .8f));
    for (int j = 0; j <= rows; j++) {
        const float y = .08f + (h - .1f) * j / rows;
        m.box({0, y, 0}, {w, .09f, .6f}, wood, Madera);
        if (j == rows)
            break;
        for (float x = -w * .5f + .15f; x < w * .5f - .25f;) {
            const float t = rnd.range(.09f, .2f), k = rnd.range(.36f, .6f) * h / rows * 1.15f;
            if (rnd.pick(9))
                m.box({x + t * .5f, y + .05f + k * .5f, .02f}, {t * .92f, k, .4f}, books[rnd.pick(8)], Mate, .8f);
            x += t;
        }
    }
    m.pose = keep;
}
// Paredes de una sala rectangular con zócalo y cornisa. La cámara nunca sale de ella.
void room(Mesh& m, V lo, V hi, float h, Color c, Color base) {
    const V3 a{lo.x, 0, lo.z}, b{hi.x, 0, lo.z}, d{hi.x, 0, hi.z}, e{lo.x, 0, hi.z};
    const V3 corners[] = {a, b, d, e, a};
    for (int i = 0; i < 4; i++) {
        const V3 p = corners[i], q = corners[i + 1], n = cross(Y, (q - p).unit()) * -1.f;
        m.quad(p, q, q + Y * h, p + Y * h, c, Piedra);
        m.quad(p + n * .08f, q + n * .08f, q + n * .08f + Y * 1.2f, p + n * .08f + Y * 1.2f, base, Madera);
        m.rod(p + Y * 1.22f, q + Y * 1.22f, .1f, .1f, gold, 5, Oro);
        m.rod(p + Y * h, q + Y * h, .3f, .3f, paleStone, 6);
    }
}
Color roofTone(Color c) {
    return season == Winter ? blend(c, 0xeef2ff, .72f) : c;
}
void pine(Mesh& m, V3 p, float h) {
    const Color low = season == Winter ? 0x9fb6cf : 0x1f6a63, high = season == Winter ? 0xeef3ff : season == Spring ? 0x3f9f7c : 0x2c8374;
    m.rod(p, p + Y * (h * .25f), h * .035f, h * .03f, 0x5f3d48, 5, Mate, false);
    for (int i = 0; i < 3; i++)
        m.rod(p + Y * (h * (.16f + .24f * i)), p + Y * (h * (.56f + .22f * i)), h * (.22f - .055f * i), 0, blend(low, high, i * .5f), 7, Mate, true, .8f);
}
void rock(Mesh& m, V3 p, float r, uint32_t seed) {
    Random rnd{seed};
    m.ball(p + Y * (r * .3f), {r * rnd.range(.9f, 1.2f), r * rnd.range(.6f, .9f), r * rnd.range(.9f, 1.2f)}, season == Winter ? 0xd9dcf0 : 0x8b82ad, 6, 4, Mate, .75f);
}
void mushroom(Mesh& m, V3 p, float h, Color c) {
    m.rod(p, p + Y * (h * .7f), h * .13f, h * .1f, cream, 6, Mate, false);
    m.rod(p + Y * (h * .6f), p + Y * h, h * .42f, h * .1f, c, 8, Luz);
}
void sofa(Mesh& m, V3 p, float yaw, float w, Color c) {
    const Pose keep = m.pose;
    m.pose = keep.moved(p).yaw(yaw);
    m.roundBox({0, .35f, 0}, {w, .5f, 1.1f}, .14f, c, Mate, .8f);
    m.roundBox({0, .85f, -.45f}, {w, .9f, .35f}, .14f, tint(c, .9f), Mate, .9f);
    for (float s : {-1.f, 1.f})
        m.roundBox({s * w * .5f, .6f, 0}, {.32f, .7f, 1.15f}, .13f, tint(c, .82f), Mate, .8f);
    m.roundBox({-w * .22f, .78f, -.1f}, {.5f, .4f, .2f}, .1f, gold);
    m.pose = keep;
}
void bed(Mesh& m, V3 p, float yaw, Color c) {
    const Pose keep = m.pose;
    m.pose = keep.moved(p).yaw(yaw);
    m.box({0, .3f, 0}, {1.9f, .4f, 3}, wood, Madera);
    m.roundBox({0, .62f, .15f}, {1.75f, .35f, 2.6f}, .12f, c);
    m.roundBox({0, .75f, -1.05f}, {1.2f, .3f, .6f}, .12f, cream);
    m.quad({-.88f, .81f, -.55f}, {-.88f, .81f, -.15f}, {.88f, .81f, -.15f}, {.88f, .81f, -.55f}, cream);
    for (float x : {-.95f, .95f})
        for (float z : {-1.5f, 1.5f}) {
            m.rod({x, 0, z}, {x, 2.7f, z}, .08f, .07f, darkWood, 6);
            m.ball({x, 2.8f, z}, {.12f, .12f, .12f}, gold, 6, 4, Oro);
        }
    m.box({0, 2.65f, 0}, {2.1f, .12f, 3.2f}, tint(c, .75f));
    m.box({0, 1.3f, -1.5f}, {1.9f, 1.5f, .1f}, wood, Madera);
    m.pose = keep;
}
void fireplace(Mesh& m, V3 p, float yaw) {
    const Pose keep = m.pose;
    m.pose = keep.moved(p).yaw(yaw);
    for (float s : {-1.f, 1.f})
        m.box({s * 1.3f, 1.1f, .3f}, {.7f, 2.2f, 1}, paleStone, Piedra);
    m.box({0, 2.4f, .35f}, {3.6f, .5f, 1.2f}, paleStone, Piedra);
    m.box({0, 4, .1f}, {2.4f, 3, .7f}, stone, Piedra);
    m.face({0, 1.1f, .05f}, 1.9f, 2.2f, 0x2a1838);
    for (int i = -1; i <= 1; i++)
        m.rod({i * .35f - .3f, .2f, .35f}, {i * .35f + .3f, .3f, .45f}, .12f, .1f, darkWood, 6);
    for (int i = 0; i < 5; i++)
        m.rod({(i - 2) * .26f, .3f, .4f}, {(i - 2) * .22f, .9f + .35f * (i % 2), .4f}, .2f, 0, i % 2 ? 0xffe08a : 0xff8a30, 6, Luz);
    m.pose = keep;
}
void cauldron(Mesh& m, V3 p, float r, Color brew) {
    for (int i = 0; i < 3; i++) {
        const V d = fwd(i * TAU / 3) * (r * .6f);
        m.rod(p + at(d), p + at(d * .8f, r * .35f), r * .08f, r * .1f, 0x2c2748, 5);
    }
    m.rod(p + Y * (r * .25f), p + Y * (r * .7f), r * .7f, r, 0x3b3560, 12, Mate);
    m.rod(p + Y * (r * .7f), p + Y * (r * 1.3f), r, r * .84f, 0x3b3560, 12, Mate, false);
    m.rod(p + Y * (r * 1.27f), p + Y * (r * 1.4f), r * .96f, r * .96f, 0x57508a, 12);
    m.rod(p + Y * (r * 1.39f), p + Y * (r * 1.42f), r * .82f, r * .82f, brew, 12, Luz);
}
void jar(Mesh& m, V3 p, float h, Color c) {
    m.rod(p, p + Y * (h * .7f), h * .28f, h * .3f, c, 7, Cristal);
    m.rod(p + Y * (h * .7f), p + Y * (h * .85f), h * .3f, h * .14f, c, 7, Cristal);
    m.rod(p + Y * (h * .85f), p + Y * h, h * .15f, h * .15f, 0xb98a5a, 6);
}
} // namespace magos
