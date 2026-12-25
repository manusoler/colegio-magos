#include "piezas.h"
namespace magos {
void star(Mesh& m, float r, Color c, Material mat) {
    for (float side : {-1.f, 1.f})
        for (int i = 0; i < 10; i++) {
            auto point = [&](int k) {
                float a = TAU * k / 10, d = k % 2 ? r * .5f : r;
                return V3{sinf(a) * d, cosf(a) * d, 0};
            };
            m.tri(point(i), point(i + 1), Z * (side * r * .28f), i % 2 ? c : tint(c, .86f), mat);
        }
}
void card(Mesh& m, Color c, float size) {
    Pose keep = m.pose;
    m.pose = keep.scaled(size);
    m.box({}, {.62f, .86f, .05f}, gold, Oro);
    m.box({}, {.52f, .76f, .07f}, c, Luz);
    for (float s : {-1.f, 1.f}) {
        m.pose = keep.scaled(size).moved({0, 0, s * .06f});
        star(m, .2f, cream, Luz);
    }
    m.pose = keep;
}
namespace {
void hairdo(Mesh& m, const Look& k, float swing) {
    const Color c = tones[k.tone], dark = tint(c, .8f);
    m.ball({0, .1f, .07f}, {.49f, .435f, .46f}, c, 14, 8);
    for (float s : {-1.f, 1.f})
        m.ball({s * .405f, .06f, -.14f}, {.085f, .19f, .12f}, c, 7, 5);
    if (k.hair != 4)
        m.ball({.13f, .3f, -.31f}, {.29f, .13f, .16f}, dark, 9, 5);
    switch (k.hair) {
        case 1:
            for (int j = 0; j < 11; j++) {
                V d = fwd(j * TAU / 11);
                m.ball(at(d * .36f, .27f + (j % 2) * .07f) + Z * .04f, {.17f, .16f, .17f}, j % 2 ? c : dark, 7, 5);
            }
            m.ball({0, .46f, .04f}, {.27f, .16f, .26f}, c, 9, 5);
            break;
        case 2:
            m.ball({0, -.16f, .22f}, {.47f, .46f, .27f}, c, 12, 7);
            for (float s : {-1.f, 1.f})
                m.ball({s * .4f, -.2f, .02f}, {.12f, .37f, .2f}, dark, 8, 6);
            break;
        case 3:
            m.ball({0, .26f, .49f}, {.14f, .14f, .13f}, gold, 8, 5);
            m.ball({swing * .1f, .02f, .63f}, {.17f, .33f, .17f}, c, 9, 6);
            m.ball({swing * .18f, -.25f, .67f}, {.1f, .2f, .11f}, dark, 7, 5);
            break;
        case 4:
            for (float s : {-1.f, 1.f}) {
                m.ball({s * .4f, .42f, .1f}, {.21f, .21f, .21f}, c, 10, 7);
                m.ball({s * .34f, .33f, .09f}, {.13f, .1f, .14f}, gold, 8, 4);
            }
            m.ball({0, .3f, -.3f}, {.36f, .11f, .16f}, dark, 9, 5);
            break;
        case 5:
            for (int j = 0; j < 9; j++) {
                float a = (j - 4) * .33f;
                m.rod({sinf(a) * .3f, .3f, .02f + .1f * (j % 2)},
                      {sinf(a) * .62f, .32f + cosf(a) * .38f, .06f + .16f * (j % 2)}, .15f, 0, j % 2 ? c : dark, 6);
            }
            break;
        default:
            break;
    }
}
void pointedHat(Mesh& m, Color c, Color band) {
    const Pose keep = m.pose;
    m.pose = keep.moved({0, .28f, .06f}).pitch(.1f).roll(-.07f);
    m.cylinder({}, .74f, .06f, c, 18);
    m.rod({}, {-.05f, .46f, .05f}, .47f, .25f, c, 12);
    m.rod({-.05f, .45f, .05f}, {.1f, .74f, .2f}, .255f, .1f, tint(c, 1.12f), 10);
    m.rod({.1f, .73f, .2f}, {.27f, .8f, .33f}, .105f, .01f, tint(c, 1.2f), 7);
    m.rod({0, .04f, 0}, {-.015f, .15f, .01f}, .485f, .425f, band, 12);
    m.pose = m.pose.moved({0, .13f, -.47f});
    star(m, .12f, gold);
    m.pose = keep;
}
} // namespace
void person(Mesh& m, const Look& k, const Motion& a) {
    const Pose root = m.pose;
    const Pose base = k.adult ? root.scaled(1.24f) : root;
    const Color trim = k.house >= 0 ? houses[k.house].main : 0x9a6cf0,
                trim2 = k.house >= 0 ? gold : 0xd9c6ff, robe = k.adult || !k.cape ? k.robe : capes[k.cape], inner = tint(trim, .8f);
    const float stride = sinf(a.phase) * a.run, hop = fabsf(stride) * .1f;
    const float breathe = sinf(a.time * 2.6f) * .014f * (1 - a.run);
    const float drop = -.3f * a.sit;
    const Pose body = base.moved({0, hop + breathe + drop, -.05f * a.run}).pitch(-.12f * a.run).roll(.05f * stride);
    // Piernas y zapatos.
    for (float s : {-1.f, 1.f}) {
        m.pose = base.moved({.135f * s, .56f + hop + drop, 0}).pitch(s * .8f * stride + a.sit * 1.45f + a.air * .35f * s);
        m.rod({0, -.4f, 0}, {0, .03f, 0}, .105f, .125f, 0x2a2348, 7);
        m.pose = m.pose.moved({0, -.43f, 0}).pitch(-a.sit * 1.3f);
        m.roundBox({0, -.045f, -.06f}, {.23f, .17f, .37f}, .07f, 0x4b2f35, Mate, .8f, true);
    }
    // Túnica acampanada, con forro del color de la casa.
    m.pose = body;
    const float hem = a.sit > .5f ? .44f : .3f;
    m.rod({0, hem, 0}, {0, 1.08f, 0}, .39f - .05f * a.sit, .235f, robe, 12, Mate, true, .74f);
    m.rod({0, hem - .02f, 0}, {0, hem + .06f, 0}, .405f - .05f * a.sit, .385f - .05f * a.sit, trim, 12);
    m.quad({-.1f, 1.05f, -.25f}, {.1f, 1.05f, -.25f}, {.05f, .55f, -.345f}, {-.05f, .55f, -.345f}, cream);
    m.rod({0, .645f, 0}, {0, .705f, 0}, .325f, .315f, trim, 12);
    m.box({0, .675f, -.325f}, {.11f, .1f, .04f}, gold, Oro);
    // Capa que se abre al correr.
    const float lift = .16f + .3f * a.run + .35f * a.air + .035f * sinf(a.time * 2.1f + a.phase);
    for (int i = -2; i < 2; i++) {
        const float x0 = i * .5f, x1 = (i + 1) * .5f;
        auto top = [&](float x) { return V3{x * .3f, 1.07f, .2f - .1f * fabsf(x)}; };
        auto low = [&](float x) {
            return V3{x * .5f, hem + .03f + .3f * lift, .36f - .13f * fabsf(x) + lift * .9f + .03f * sinf(a.phase + x * 3)};
        };
        const V3 off = Z * -.03f;
        m.quad(top(x0), top(x1), low(x1), low(x0), i % 2 ? robe : tint(robe, 1.13f));
        m.quad(top(x0) + off, top(x1) + off, low(x1) + off, low(x0) + off, inner);
    }
    // Bufanda a rayas.
    m.cylinder({0, 1.11f, 0}, .275f, .1f, trim, 10);
    m.cylinder({0, 1.17f, 0}, .262f, .05f, trim2, 10);
    for (int i = 0; i < 4; i++)
        m.box({-.17f, 1.02f - i * .085f, -.285f - i * .014f}, {.13f, .087f, .06f}, i % 2 ? trim2 : trim);
    // Brazos.
    const Color skin = k.paint ? k.paint : skins[k.skin];
    for (float s : {-1.f, 1.f}) {
        const bool right = s > 0;
        const float cast = right ? smooth(a.cast) : 0, wave = right ? 0 : smooth(a.wave);
        const float idle = a.talk ? .35f + .25f * sinf(a.time * 5 + s) : 0;
        const float swing = -s * .8f * stride + idle + a.sit * .9f;
        m.pose = body.moved({.27f * s, 1.02f, 0})
                     .roll(s * (.2f + .16f * a.run + a.air * 1.2f) * (1 - cast) + s * wave * 2.2f)
                     .pitch(mix(swing * (1 - wave), 1.72f, cast));
        m.rod({0, -.25f, 0}, {0, .03f, 0}, .135f, .12f, robe, 8);
        m.pose = m.pose.moved({0, -.22f, 0})
                     .roll(s * wave * (.35f + .4f * sinf(a.time * 9)))
                     .pitch(mix(.3f + .5f * a.run + .4f * a.sit, 0, cast));
        m.rod({0, -.25f, 0}, {0, .01f, 0}, .165f, .125f, robe, 8);
        m.rod({0, -.262f, 0}, {0, -.225f, 0}, .172f, .17f, trim, 8);
        m.ball({0, -.31f, 0}, {.1f, .11f, .1f}, skin, 8, 5);
        if (right && a.wand) {
            m.pose = m.pose.moved({0, -.34f, -.03f}).pitch(mix(.9f, .18f, cast));
            m.rod({0, .12f, 0}, {0, -.08f, 0}, .036f, .042f, darkWood, 6);
            m.rod({0, -.08f, 0}, {0, -.5f, 0}, .032f, .016f, 0xc98d53, 6);
            if (a.lit)
                m.ball({0, -.54f, 0}, {.07f, .07f, .07f}, 0xfff8c9, 8, 5, Luz);
        }
    }
    // Cabeza.
    m.pose = body.moved({0, 1.56f + .4f * (k.head - 1), 0})
                 .yaw(.1f * stride + .11f * sinf(a.time * .9f) * (1 - a.run))
                 .pitch(a.talk ? .05f * sinf(a.time * 6) : 0);
    m.pose = m.pose.scaled(k.head);
    const Pose head = m.pose;
    m.ball({0, 0, 0}, {.455f, .43f, .43f}, skin, 14, 9, Mate, .86f);
    for (float s : {-1.f, 1.f})
        m.ball({s * .43f, -.05f, -.02f}, {.08f, .11f, .08f}, skin, 7, 5);
    hairdo(m, k, sinf(a.phase) * a.run + .3f * sinf(a.time * 1.3f));
    const float blink = fmodf(a.time + k.skin * .7f + k.tone * 1.3f, 3.7f) < .1f ? .15f : 1;
    for (float s : {-1.f, 1.f}) {
        m.ball({s * .17f, -.02f, -.4f}, {.068f, .092f * blink, .045f}, 0x241a3a, 9, 6);
        if (blink == 1)
            m.ball({s * .17f - .02f, .015f, -.44f}, {.025f, .028f, .014f}, white, 6, 4, Luz);
        m.ball({s * .28f, -.14f, -.33f}, {.065f, .035f, .04f}, blend(skin, 0xff5e6e, .45f), 7, 4);
        m.rod({s * .1f, .115f, -.415f}, {s * .245f, .125f, -.375f}, .02f, .016f, tint(tones[k.tone], .8f), 5);
    }
    m.ball({0, -.08f, -.44f}, {.04f, .035f, .035f}, tint(skin, .93f), 6, 4);
    if (a.talk)
        m.ball({0, -.2f, -.385f}, {.065f, .018f + .042f * fabsf(sinf(a.time * 9)), .035f}, 0x6b2035, 8, 5);
    else
        for (float s : {-1.f, 1.f})
            m.rod({0, -.205f, -.395f}, {s * .075f, -.18f, -.385f}, .015f, .011f, 0x74263a, 5);
    if (k.extra & 1) {
        for (float s : {-1.f, 1.f}) {
            V3 prev{};
            for (int i = 0; i <= 10; i++) {
                V3 p = V3{s * .175f + .125f * cosf(TAU * i / 10), -.015f + .125f * sinf(TAU * i / 10), -.445f};
                if (i)
                    m.rod(prev, p, .016f, .016f, 0x33254f, 4, Mate, false);
                prev = p;
            }
            m.rod({s * .3f, 0, -.44f}, {s * .43f, .02f, -.1f}, .014f, .014f, 0x33254f, 4);
        }
        m.rod({-.05f, 0, -.455f}, {.05f, 0, -.455f}, .016f, .016f, 0x33254f, 4);
    }
    if (k.beard) {
        const Color c = tones[k.tone];
        m.ball({0, -.33f, -.22f}, {.33f, .24f, .24f}, c, 11, 7);
        m.rod({0, -.4f, -.24f}, {0, k.beard > 1 ? -1.02f : -.72f, -.3f}, .25f, .03f, c, 9);
        for (float s : {-1.f, 1.f})
            m.ball({s * .1f, -.17f, -.42f}, {.13f, .05f, .05f}, c, 8, 4);
    }
    m.pose = head;
    if (k.hat == 1) {
        m.rod({0, .16f, .03f}, {0, .34f, .03f}, .475f, .45f, trim, 12);
        m.ball({0, .34f, .03f}, {.45f, .24f, .45f}, tint(trim, 1.12f), 12, 6);
        m.ball({0, .63f, .03f}, {.13f, .13f, .13f}, trim2, 8, 5);
    } else if (k.hat == 2 || k.hat == 4)
        for (int i = 0; i < 9; i++) {
            m.pose = head.moved(at(fwd(i * TAU / 9) * .45f, .27f)).yaw(PI - i * TAU / 9);
            if (k.hat == 4)
                star(m, i % 2 ? .1f : .15f, gold, Luz);
            else {
                constexpr Color petals[] = {0xff78c4, 0xffd257, 0x9b7bff};
                m.ball({}, {.13f, .1f, .1f}, petals[i % 3], 7, 4);
                m.ball({0, 0, .08f}, {.05f, .05f, .04f}, cream, 5, 3);
            }
        }
    else if (k.hat == 3) {
        m.rod({0, .2f, .02f}, {0, .42f, .02f}, .44f, .42f, 0x2a2348, 12);
        m.pose = head.moved({0, .45f, .02f}).yaw(.3f);
        m.box({}, {.95f, .06f, .95f}, 0x2a2348);
        m.rod({0, .03f, 0}, {.4f, .03f, .4f}, .02f, .02f, gold, 4);
        m.rod({.4f, .03f, .4f}, {.42f, -.28f, .42f}, .03f, .05f, gold, 5);
    } else if (k.hat >= 5)
        shopHat(m, k.hat);
    else if (k.extra & 2)
        pointedHat(m, k.adult ? tint(robe, 1.15f) : tint(robe, 1.2f), k.house >= 0 ? trim : gold);
    m.pose = root;
}
void shopHat(Mesh& m, int hat) {
    const Pose head = m.pose;
    if (hat == 5)
        for (float s : {-1.f, 1.f}) {
            m.pose = head.moved({s * .27f, .33f, 0}).roll(-s * .3f);
            m.rod({}, {0, .3f, 0}, .16f, .01f, 0x2b1c26, 6);
            m.rod({0, .02f, -.07f}, {0, .22f, -.05f}, .09f, .01f, 0xff9ac8, 5);
        }
    else if (hat == 6) {
        m.cylinder({0, .27f, .02f}, .62f, .06f, 0x3a2a6a, 16);
        m.rod({0, .28f, .02f}, {0, .85f, .02f}, .38f, .43f, 0x3a2a6a, 14);
        m.rod({0, .3f, .02f}, {0, .42f, .02f}, .4f, .41f, gold, 14);
    } else {
        for (int i = 0; i < 7; i++)
            m.ball(at(fwd(i * TAU / 7) * .22f, .38f), {.27f, .28f, .27f}, i % 2 ? 0xff8a1c : 0xf27410, 8, 5);
        m.rod({0, .58f, 0}, {.05f, .8f, 0}, .06f, .04f, 0x3f9a58, 6);
        for (float s : {-1.f, 1.f})
            m.tri({s * .08f, .36f, -.5f}, {s * .25f, .36f, -.47f}, {s * .16f, .52f, -.47f}, 0x5a2408);
    }
    m.pose = head;
}
void ingredientModel(Mesh& m, int kind, float t) {
    const Pose keep = m.pose;
    if (kind == 0)
        star(m, .26f, gold, Luz);
    else if (kind == 1) {
        m.ball({0, 0, 0}, {.12f, .24f, .05f}, 0x5fd06a, 8, 5);
        m.rod({0, -.34f, 0}, {0, .2f, .04f}, .02f, .015f, 0x3f9a58, 4);
    } else if (kind == 2)
        for (int i = 0; i < 9; i++) {
            const float a = PI * (i / 8.f) - PI * .5f;
            m.ball({-cosf(a) * .2f, sinf(a) * .2f, 0}, V3{1, 1, 1} * (.03f + .065f * cosf(a)), 0xe8ecff, 7, 5, Luz);
        }
    else if (kind == 3)
        mushroom(m, {0, -.2f, 0}, .42f, 0xff5f6d);
    else if (kind == 4)
        crystal(m, {0, -.22f, 0}, .46f, 0x7fdcff);
    else {
        m.pose = keep.roll(.4f + .1f * sinf(t * 3));
        m.ball({}, {.07f, .28f, .02f}, 0xc79cff, 8, 6);
        m.rod({0, -.36f, 0}, {0, .24f, .02f}, .014f, .01f, white, 4);
    }
    m.pose = keep;
}
void owl(Mesh& m, float t, float flight, bool letter) {
    const Pose keep = m.pose;
    m.ball({0, .38f, 0}, {.27f, .36f, .25f}, 0x9a7458, 10, 7, Mate, .85f);
    m.ball({0, .34f, -.1f}, {.19f, .27f, .18f}, 0xf0dcc0, 8, 6);
    m.ball({0, .78f, -.02f}, {.27f, .23f, .23f}, 0xb08a68, 10, 7);
    const float blink = fmodf(t, 3.9f) < .14f ? .1f : 1;
    for (float s : {-1.f, 1.f}) {
        m.ball({s * .11f, .8f, -.19f}, {.11f, .11f, .05f}, cream, 9, 5);
        m.ball({s * .11f, .8f, -.235f}, {.05f, .065f * blink, .03f}, 0x241a3a, 7, 5);
        m.rod({s * .15f, .93f, 0}, {s * .24f, 1.12f, 0}, .06f, .01f, 0x9a7458, 5);
        // Alas plegadas en la percha y batiendo en el aire.
        m.pose = keep.moved({s * .22f, .55f, .02f}).roll(s * flight * (1.35f + .6f * sinf(t * 9)));
        m.ball({s * .05f, -.2f, .03f}, {.07f, .33f, .19f}, 0x7a5a48, 8, 5);
        m.pose = keep;
        m.rod({s * .09f, .08f, 0}, {s * .09f, 0, -.05f}, .035f, .045f, 0xffb040, 5);
    }
    m.rod({0, .75f, -.24f}, {0, .67f, -.31f}, .04f, .005f, 0xffb040, 5);
    if (letter) {
        m.box({0, .6f, -.36f}, {.36f, .24f, .025f}, cream);
        m.ball({0, .6f, -.38f}, {.05f, .05f, .02f}, 0xd9304c, 7, 4);
    }
    m.pose = keep;
}
void treat(Mesh& m, int kind, float t) {
    if (kind == 0) {
        m.ball({0, .3f, 0}, {.17f, .17f, .17f}, 0xff7ab8, 9, 6, Pintura);
        for (float s : {-1.f, 1.f})
            m.rod({s * .15f, .3f, 0}, {s * .34f, .3f + .02f * sinf(t * 4), 0}, .03f, .13f, 0x9dffb8, 6);
    } else if (kind == 1) {
        m.rod({0, 0, 0}, {0, .3f, 0}, .02f, .02f, wood, 5);
        m.rod({0, .28f, 0}, {0, .62f, 0}, .1f, .1f, 0xd9304c, 8, Pintura);
        m.rod({0, .62f, 0}, {0, .8f, 0}, .13f, 0, gold, 8);
    } else {
        m.rod({-.24f, .24f, 0}, {.24f, .24f, 0}, .1f, .1f, cream, 9);
        m.rod({-.04f, .24f, 0}, {.04f, .24f, 0}, .115f, .115f, 0xd9304c, 9);
    }
}
void dareProp(Mesh& m, int dare) {
    const Pose keep = m.pose;
    if (dare != 4) {
        m.cylinder({0, .08f, 0}, .55f, .16f, deepStone, 10);
        m.cylinder({0, .19f, 0}, .46f, .06f, gold, 10, Oro);
    }
    if (dare == 0) {
        m.rod({0, .2f, 0}, {0, 1, 0}, .07f, .06f, 0x584a8c, 7);
        V3 prev{};
        for (int k = 0; k <= 16; k++) {
            const V3 q{.5f * cosf(k * TAU / 16), 1.5f + .5f * sinf(k * TAU / 16), 0};
            if (k)
                m.rod(prev, q, .07f, .07f, gold, 6, Oro, false);
            prev = q;
        }
    } else if (dare == 1) {
        m.rod({0, .2f, 0}, {0, .8f, 0}, .34f, .5f, wood, 10, Madera);
        for (int i = 0; i < 4; i++)
            m.ball(at(fwd(i * TAU / 4) * .22f, .9f), {.22f, .22f, .22f}, i % 2 ? 0xff8a3a : 0xffb060, 9, 6, Pintura);
        m.ball({0, 1.14f, 0}, {.22f, .22f, .22f}, 0xff8a3a, 9, 6, Pintura);
    } else if (dare == 2) {
        // Gramola con la bocina abierta.
        m.box({0, .6f, 0}, {.8f, .76f, .7f}, wood, Madera);
        m.cylinder({0, 1.01f, 0}, .32f, .04f, 0x2b1c26, 14);
        m.cylinder({0, 1.04f, 0}, .1f, .02f, 0xd9304c, 10);
        m.rod({.25f, 1, .2f}, {.2f, 1.5f, .1f}, .05f, .07f, gold, 7, Oro);
        m.rod({.2f, 1.5f, .1f}, {-.12f, 1.95f, -.45f}, .08f, .48f, gold, 12, Oro, false);
    } else if (dare == 3) {
        // Reloj de arena.
        for (float y : {.3f, 1.5f})
            m.cylinder({0, y, 0}, .42f, .1f, wood, 12, Madera);
        m.rod({0, .35f, 0}, {0, .9f, 0}, .32f, .05f, 0xbfe6ff, 10, Pintura);
        m.rod({0, .9f, 0}, {0, 1.45f, 0}, .05f, .32f, 0xbfe6ff, 10, Pintura);
        m.rod({0, .36f, 0}, {0, .62f, 0}, .27f, .02f, gold, 9, Luz);
        for (int i = 0; i < 3; i++)
            m.rod(at(fwd(i * TAU / 3) * .37f, .3f), at(fwd(i * TAU / 3) * .37f, 1.5f), .04f, .04f, gold, 5, Oro);
    } else if (dare == 4) {
        cauldron(m, {0, 0, 0}, .55f, 0xffb648);
        m.pose = keep.moved({0, 1.75f, 0});
        m.rod({0, 0, -.06f}, {0, 0, .06f}, .3f, .3f, cream, 14);
        m.rod({0, 0, .07f}, {0, .2f, .07f}, .02f, .02f, 0x241a3a, 4);
        m.rod({0, 0, .07f}, {.13f, -.05f, .07f}, .02f, .02f, 0xd9304c, 4);
        m.pose = keep;
        m.rod({0, .9f, -.3f}, {0, 1.5f, 0}, .03f, .03f, gold, 5, Oro);
    } else {
        // Atril con partitura.
        m.rod({0, .2f, 0}, {0, 1.1f, 0}, .05f, .05f, gold, 6, Oro);
        m.pose = keep.moved({0, 1.35f, 0}).pitch(-.35f);
        m.box({0, 0, 0}, {.95f, .65f, .05f}, wood, Madera);
        m.box({0, 0, .035f}, {.84f, .55f, .02f}, cream);
        for (int i = 0; i < 4; i++) {
            m.box({0, -.18f + i * .12f, .05f}, {.72f, .012f, .01f}, 0x7a6a8a);
            m.ball({-.27f + i * .18f, -.12f + .09f * ((i * 2) % 3), .055f}, {.05f, .04f, .01f}, 0x241a3a, 6, 4);
        }
    }
    m.pose = keep;
}
void broomstick(Mesh& m, Color c) {
    m.rod({0, 0, -1.25f}, {0, .02f, .55f}, .05f, .06f, 0x9c6240, 7, Madera);
    m.rod({0, .02f, .5f}, {0, .02f, .68f}, .1f, .15f, gold, 8, Oro);
    m.rod({0, .02f, .66f}, {0, .02f, 1.1f}, .15f, .3f, c, 9, Mate, false);
    m.rod({0, .02f, 1.1f}, {0, .02f, 1.6f}, .3f, .06f, tint(c, .85f), 9);
}
void boat(Mesh& m, float t) {
    const Pose keep = m.pose;
    m.pose = keep.moved(Y * (.06f * sinf(t * 1.6f))).roll(.04f * sinf(t * 1.1f));
    constexpr float half[] = {.12f, .85f, 1.05f, .95f, .5f};
    for (int i = 0; i < 4; i++) {
        const float z0 = -2.6f + i * 1.3f, z1 = z0 + 1.3f, a = half[i], b = half[i + 1], ya = i == 0 ? 1.1f : .7f, yb = i == 3 ? .85f : .7f;
        for (float s : {-1.f, 1.f}) {
            const V3 p{s * a, ya, z0}, q{s * b, yb, z1}, r{s * b * .55f, 0, z1}, u{s * a * .55f, 0, z0};
            m.quad(u, r, q, p, i % 2 ? 0x8a4f6a : 0x9a5a78, Madera);
            m.rod(p, q, .07f, .07f, gold, 5, Oro);
        }
        m.quad({-a * .7f, .12f, z0}, {a * .7f, .12f, z0}, {b * .7f, .12f, z1}, {-b * .7f, .12f, z1}, 0x6e3f56, Madera);
    }
    for (float z : {-.9f, .5f, 1.6f})
        m.box({0, .46f, z}, {1.7f, .1f, .5f}, 0xb9774b, Madera);
    m.rod({0, .9f, -2.55f}, {0, 2.3f, -2.75f}, .06f, .05f, darkWood, 6);
    m.rod({0, 1.75f, -2.95f}, {0, 2.2f, -2.95f}, .16f, .22f, flame, 6, Luz);
    m.rod({0, 2.2f, -2.95f}, {0, 2.45f, -2.95f}, .28f, .03f, 0x3c3066, 6);
    m.pose = keep;
}
namespace {
void eyes(Mesh& m, V3 p, float gap, float r, float time) {
    const float blink = fmodf(time, 3.3f) < .1f ? .15f : 1;
    for (float s : {-1.f, 1.f}) {
        m.ball(p + X * (s * gap), {r, r * 1.3f * blink, r * .6f}, 0x241a3a, 7, 5);
        if (blink == 1)
            m.ball(p + V3{s * gap - r * .3f, r * .5f, -r * .5f}, {r * .35f, r * .4f, r * .25f}, white, 5, 3, Luz);
    }
}
} // namespace
void beast(Mesh& m, int kind, float t, float run) {
    const Pose keep = m.pose;
    const float hop = fabsf(sinf(t * 9)) * .25f * run + .02f * sinf(t * 3);
    m.pose = keep.moved(Y * hop);
    if (kind == 0) {
        // Pelusa: una bola de pelo con orejas.
        m.ball({0, .55f, 0}, {.56f, .52f, .54f}, 0xff9ac8, 11, 7, Mate, .8f);
        m.ball({0, .45f, .5f}, {.2f, .2f, .2f}, white, 7, 5);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .22f, .95f, 0}, {s * .34f, 1.5f + .06f * sinf(t * 4), .1f}, .13f, .06f, 0xff9ac8, 7);
            m.ball({s * .25f, .08f, -.25f}, {.14f, .1f, .2f}, 0xe87ab0, 6, 4);
        }
        eyes(m, {0, .62f, -.5f}, .18f, .08f, t);
        m.ball({0, .5f, -.55f}, {.06f, .04f, .04f}, 0xc94f8a, 6, 4);
    } else if (kind == 1) {
        // Zorrillo de musgo con una flor en la cola.
        m.ball({0, .5f, .05f}, {.34f, .32f, .55f}, 0x5cb86a, 9, 6, Mate, .8f);
        m.ball({0, .82f, -.5f}, {.33f, .29f, .32f}, 0x74d07c, 9, 6);
        m.rod({0, .74f, -.72f}, {0, .7f, -.98f}, .15f, .06f, cream, 7);
        m.ball({0, .72f, -1}, {.05f, .05f, .05f}, 0x241a3a, 5, 3);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .2f, 1, -.45f}, {s * .3f, 1.36f, -.42f}, .13f, 0, 0x3f9a58, 5);
            for (float z : {-.25f, .35f})
                m.rod({s * .18f, .3f, z}, {s * .18f, 0, z + .12f * run * sinf(t * 14 + z * 9 + s)}, .08f, .07f, 0x3f9a58, 6);
        }
        m.rod({0, .6f, .5f}, {0, 1.1f, 1}, .13f, .2f, 0x74d07c, 7);
        for (int i = 0; i < 5; i++)
            m.ball(V3{0, 1.2f, 1.05f} + V3{.15f * cosf(i * TAU / 5), .15f * sinf(i * TAU / 5), 0}, {.1f, .1f, .06f}, 0xffd257, 6, 4);
        eyes(m, {0, .88f, -.76f}, .14f, .06f, t);
    } else {
        // Erizo de cristal.
        m.ball({0, .42f, 0}, {.42f, .38f, .5f}, 0x8d7ae0, 9, 6, Mate, .8f);
        for (int i = 0; i < 9; i++) {
            m.pose = keep.moved({0, hop + .5f, .1f}).yaw((i % 3 - 1) * .8f).pitch(-.2f - (i / 3) * .6f);
            crystal(m, {0, .28f, 0}, .5f, i % 2 ? spark : 0xb79cff);
        }
        m.pose = keep.moved(Y * hop);
        m.ball({0, .4f, -.45f}, {.25f, .22f, .22f}, 0xf6dcc4, 8, 5);
        m.ball({0, .4f, -.68f}, {.06f, .05f, .05f}, 0x241a3a, 5, 3);
        eyes(m, {0, .48f, -.62f}, .12f, .05f, t);
    }
    m.pose = keep;
}
void pixie(Mesh& m, float t) {
    const Pose keep = m.pose;
    m.pose = keep.moved(Y * (.1f * sinf(t * 5)));
    m.ball({0, .35f, 0}, {.24f, .26f, .22f}, 0x6fe0ff, 9, 6);
    m.rod({0, -.05f, 0}, {0, .2f, 0}, .05f, .16f, 0x3fa7d8, 7);
    for (float s : {-1.f, 1.f}) {
        m.rod({s * .2f, .4f, 0}, {s * .42f, .52f, .03f}, .07f, .01f, 0x6fe0ff, 5);
        const float flap = .5f * sinf(t * 30);
        m.tri({0, .15f, .12f}, {s * .55f, .55f + flap * .3f, .3f + flap * .2f}, {s * .5f, .05f + flap * .2f, .3f}, 0xe8fbff, Luz);
        m.ball({s * .09f, .38f, -.2f}, {.05f, .07f, .03f}, 0x241a3a, 6, 4);
    }
    m.rod({-.05f, .27f, -.21f}, {.07f, .29f, -.21f}, .015f, .015f, 0x241a3a, 4);
    m.rod({0, .56f, 0}, {.1f, .8f, 0}, .04f, .01f, 0xffd257, 5);
    m.ball({.1f, .82f, 0}, {.06f, .06f, .06f}, 0xffe28a, 6, 4, Luz);
    m.pose = keep;
}
void golem(Mesh& m, float t, float awake) {
    const Pose keep = m.pose;
    const Color body = 0x9a92bf, dark = 0x6d6494, glow = awake > .5f ? 0xffd76b : 0x7f74d8;
    m.pose = keep.moved(Y * (.05f * sinf(t * 1.4f) * awake));
    for (float s : {-1.f, 1.f})
        m.roundBox({s * .6f, .45f, 0}, {.8f, .9f, 1}, .18f, dark, Piedra, .8f, true);
    m.roundBox({0, 1.8f, 0}, {2.3f, 2, 1.5f}, .35f, body, Piedra, .85f, true);
    m.rod({0, 1.9f, -.74f}, {0, 1.9f, -.86f}, .45f, .4f, glow, 6, Luz);
    m.roundBox({0, 3.35f, -.05f}, {1.5f, 1.15f, 1.2f}, .28f, body, Piedra, 1, true);
    for (float s : {-1.f, 1.f}) {
        m.ball({s * .34f, 3.42f, -.64f}, {.17f, .2f * mix(.25f, 1, awake), .08f}, glow, 9, 6, Luz);
        m.box({s * .36f, 3.75f, -.66f}, {.5f, .12f, .14f}, dark);
        m.pose = keep.moved({s * 1.35f, 2.55f, 0}).roll(s * (.2f + .08f * sinf(t * 1.7f)));
        m.roundBox({0, -.4f, 0}, {.65f, 1.1f, .75f}, .18f, body, Piedra, 1, true);
        m.roundBox({0, -1.3f, -.05f}, {.8f, .85f, .85f}, .2f, dark, Piedra, 1, true);
        m.pose = keep.moved(Y * (.05f * sinf(t * 1.4f) * awake));
        m.ball({s * .8f, 2.85f, .1f}, {.5f, .22f, .5f}, 0x5cb86a, 8, 5);
    }
    m.rod({-.25f, 3.05f, -.66f}, {.25f, 3.05f, -.66f}, .045f, .045f, dark, 5);
    // Una margarita en la cabeza: lleva mil años ahí.
    m.rod({.3f, 3.9f, 0}, {.35f, 4.3f, 0}, .03f, .03f, 0x3f9a58, 4);
    m.ball({.35f, 4.35f, 0}, {.16f, .08f, .16f}, white, 7, 4);
    m.ball({.35f, 4.41f, 0}, {.07f, .05f, .07f}, gold, 6, 4);
    m.pose = keep;
}
void singingPlant(Mesh& m, int kind, float t, float sing) {
    constexpr Color heads[] = {0xff6f91, 0xffc531, 0x4fc3ff, 0xb07cf0};
    const Pose keep = m.pose;
    const float sway = .08f * sinf(t * 1.8f + kind) + .12f * sing * sinf(t * 16);
    m.rod({0, .3f, 0}, {sway, 1.25f, 0}, .09f, .07f, 0x3f9a58, 7);
    for (float s : {-1.f, 1.f})
        m.ball({s * .32f, .65f, 0}, {.3f, .07f, .14f}, 0x5cc06a, 7, 4);
    m.pose = keep.moved({sway, 1.5f, 0}).scaled(1 + .25f * sing);
    for (int i = 0; i < 8; i++)
        m.ball({.42f * cosf(i * TAU / 8), .42f * sinf(i * TAU / 8), .06f}, {.2f, .2f, .09f}, sing > .3f ? tint(heads[kind], 1.25f) : heads[kind], 7, 4, sing > .3f ? Luz : Mate);
    m.ball({}, {.34f, .34f, .2f}, 0xfff0c0, 10, 6);
    for (float s : {-1.f, 1.f})
        m.ball({s * .12f, .08f, .19f}, {.045f, .06f, .03f}, 0x241a3a, 6, 4);
    m.ball({0, -.1f, .19f}, {.07f, .03f + .1f * sing, .03f}, 0x6b2035, 8, 5);
    m.pose = keep;
}
void chest(Mesh& m, float open) {
    const Pose keep = m.pose;
    m.box({0, .35f, 0}, {1.5f, .7f, .95f}, 0x8a4f3a, Madera);
    for (float x : {-.6f, 0.f, .6f})
        m.box({x, .36f, 0}, {.12f, .74f, 1}, gold, Oro);
    m.pose = keep.moved({0, .7f, .47f}).pitch(1.7f * open);
    m.box({0, .17f, -.47f}, {1.5f, .34f, .95f}, 0x9c5a42, Madera);
    m.box({0, .1f, -.96f}, {.26f, .3f, .08f}, gold, Oro);
    m.pose = keep;
}
void ghost(Mesh& m, float t, bool talk) {
    const Pose keep = m.pose;
    // De vez en cuando, un hipo.
    const float hic = fmodf(t, 2.8f) < .18f ? .22f : 0;
    m.pose = keep.moved(Y * (.45f + .1f * sinf(t * 1.6f) + hic));
    const Color c = 0xe6ecff;
    m.rod({0, 0, 0}, {0, .9f, 0}, .5f, .4f, c, 11, Mate, true, .85f);
    m.ball({0, .95f, 0}, {.43f, .46f, .41f}, c, 12, 8);
    for (int i = 0; i < 6; i++) {
        const V d = fwd(i * TAU / 6 + t * .4f) * .38f;
        m.rod(at(d, .05f), at(d, -.24f - .06f * sinf(t * 4 + i)), .15f, .02f, c, 6);
    }
    for (float s : {-1.f, 1.f}) {
        m.ball({s * .15f, 1.02f, -.37f}, {.07f, .1f, .05f}, 0x3a3570, 7, 5);
        m.ball({s * .27f, .88f, -.32f}, {.07f, .04f, .04f}, 0xffb3c8, 6, 4);
        m.rod({s * .4f, .7f, -.05f}, {s * .66f, .62f + .1f * sinf(t * 3 + s), -.2f}, .13f, .06f, c, 7);
    }
    m.ball({0, .82f, -.39f}, {.06f, talk || hic > 0 ? .08f : .025f, .04f}, 0x3a3570, 7, 5);
    m.rod({0, 1.36f, 0}, {.03f, 1.75f, .05f}, .2f, .19f, 0x3a3570, 10);
    m.cylinder({0, 1.37f, 0}, .33f, .05f, 0x3a3570, 12);
    m.pose = keep;
}
void pet(Mesh& m, int kind, float t, float run) {
    const Pose keep = m.pose;
    if (kind == 1) {
        // Bigotes, un gato gordo.
        m.pose = keep.moved(Y * (.04f * fabsf(sinf(t * 10)) * run));
        const Color c = 0xf0944a;
        m.ball({0, .32f, .1f}, {.24f, .22f, .36f}, c, 9, 6, Mate, .8f);
        m.ball({0, .56f, -.26f}, {.23f, .2f, .2f}, c, 9, 6);
        for (float s : {-1.f, 1.f}) {
            m.rod({s * .13f, .7f, -.25f}, {s * .17f, .9f, -.25f}, .08f, 0, c, 5);
            for (float z : {-.12f, .3f})
                m.rod({s * .12f, .2f, z}, {s * .12f, 0, z + .1f * run * sinf(t * 13 + z * 8 + s)}, .06f, .06f, cream, 5);
            m.rod({s * .08f, .5f, -.45f}, {s * .3f, .54f, -.42f}, .01f, .005f, white, 3);
        }
        m.rod({0, .4f, .42f}, {.12f * sinf(t * 2), .85f, .6f}, .06f, .05f, c, 6);
        m.ball({0, .5f, -.45f}, {.09f, .06f, .05f}, cream, 6, 4);
        eyes(m, {0, .6f, -.43f}, .09f, .04f, t);
    } else if (kind == 2) {
        m.pose = keep.moved(Y * .5f).scaled(.42f);
        ghost(m, t, false);
    } else if (kind == 3) {
        const float hop = fabsf(sinf(t * 6)) * .3f * run;
        m.pose = keep.moved(Y * hop);
        m.ball({0, .2f, 0}, {.26f, .2f, .28f}, 0x5cc06a, 9, 6);
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .13f, .4f, -.12f}, {.09f, .09f, .09f}, 0x74d880, 7, 5);
            m.ball({s * .13f, .42f, -.2f}, {.045f, .05f, .03f}, 0x241a3a, 6, 4);
            m.ball({s * .24f, .08f, .06f}, {.1f, .08f, .18f}, 0x4aa858, 6, 4);
        }
        m.box({0, .13f, -.28f}, {.2f, .08f, .04f}, 0xd9304c);
    } else if (kind == 4) {
        m.pose = keep.scaled(.6f);
        beast(m, 0, t, run);
    }
    m.pose = keep;
}
void trinket(Mesh& m, int kind, int n, float t) {
    const Pose keep = m.pose;
    if (kind == 0) {
        m.tri({-.35f, .4f, .1f}, {.35f, .4f, .1f}, {0, .4f, -.6f}, 0xfff3f8);
        m.quad({-.35f, 0, .1f}, {.35f, 0, .1f}, {.35f, .4f, .1f}, {-.35f, .4f, .1f}, 0xffc4de);
        m.quad({.35f, 0, .1f}, {0, 0, -.6f}, {0, .4f, -.6f}, {.35f, .4f, .1f}, 0xfff0d0);
        m.quad({0, 0, -.6f}, {-.35f, 0, .1f}, {-.35f, .4f, .1f}, {0, .4f, -.6f}, 0xfff0d0);
        m.ball({0, .48f, -.1f}, {.1f, .1f, .1f}, 0xd9304c, 7, 5);
        for (float s : {-1.f, 1.f})
            m.ball({s * .45f, .3f, 0}, {.25f, .12f, .16f}, white, 7, 4);
    } else if (kind == 1) {
        m.cylinder({0, .05f, 0}, .5f, .05f, 0x2f5fa8, 14);
        m.rod({0, .05f, 0}, {.05f, .7f, .05f}, .32f, .02f, 0x3f74c4, 10);
        m.rod({0, .07f, 0}, {0, .18f, 0}, .335f, .3f, gold, 10);
    } else if (kind == 2) {
        constexpr Color wool[] = {0xd9304c, 0x3b72ee, 0x18a877, 0xff8a1c, 0xb07cf0, 0xffc531};
        const Color c = wool[n % 6];
        m.rod({0, .1f, .05f}, {0, .6f, .1f}, .14f, .15f, c, 8);
        m.rod({0, .5f, .09f}, {0, .62f, .1f}, .16f, .16f, white, 8);
        m.ball({0, .12f, -.08f}, {.14f, .12f, .24f}, c, 8, 5);
        m.ball({0, .12f, -.27f}, {.1f, .09f, .08f}, white, 6, 4);
        eyes(m, {0, .36f, -.1f}, .07f, .035f, t);
    } else if (kind == 3) {
        m.ball({0, .25f, 0}, {.17f, .25f, .17f}, 0xffc86b, 8, 6);
        m.rod({0, .48f, 0}, {.05f, .7f, 0}, .03f, .02f, 0x3f9a58, 4);
        m.ball({.12f, .7f, 0}, {.12f, .04f, .07f}, 0x74d07c, 6, 4);
        eyes(m, {0, .3f, -.15f}, .06f, .03f, t);
    } else if (kind == 4) {
        for (float s : {-1.f, 1.f}) {
            m.ball({s * .28f, .03f, s * .3f}, {.18f, .02f, .3f}, spark, 9, 4, Luz);
            for (int i = -1; i <= 1; i++)
                m.ball({s * .28f + i * .13f, .03f, s * .3f - .38f}, {.05f, .02f, .07f}, spark, 6, 4, Luz);
        }
    } else
        pet(m, 1, t, 0);
    m.pose = keep;
}
void lantern(Mesh& m, float time, Color glow, bool talk) {
    const Pose root = m.pose;
    m.pose = root.moved(Y * (.07f * sinf(time * 1.7f))).roll(.05f * sinf(time * 1.1f));
    const Pose base = m.pose;
    m.rod({0, -.86f, 0}, {0, -.7f, 0}, .62f, .72f, 0x8a5a1c, 8, Oro);
    m.rod({0, -.7f, 0}, {0, .62f, 0}, .6f, .7f, blend(glow, 0xfff3c0, .55f), 8, Luz);
    for (int i = 0; i < 8; i++) {
        const auto& t = Circles::of(8);
        V3 d{t.c[i], 0, t.s[i]};
        if (d.z < -.9f)
            continue;
        m.rod(d * .62f - Y * .72f, d * .72f + Y * .64f, .045f, .045f, gold, 5, Oro);
    }
    m.rod({0, .62f, 0}, {0, .74f, 0}, .82f, .8f, gold, 8, Oro);
    m.rod({0, .74f, 0}, {0, 1.18f, 0}, .74f, .26f, 0x5b3aa8, 8);
    m.rod({0, 1.18f, 0}, {0, 1.34f, 0}, .28f, .2f, gold, 8, Oro);
    for (int i = 0; i < 12; i++) {
        float a = TAU * i / 12, b = TAU * (i + 1) / 12;
        m.rod({sinf(a) * .2f, 1.53f - cosf(a) * .2f, 0}, {sinf(b) * .2f, 1.53f - cosf(b) * .2f, 0}, .04f, .04f, gold, 5,
              Oro, false);
    }
    // Cara: ojos rasgados, cejas pobladas y una boca que se abre al hablar.
    const float blink = fmodf(time, 4.1f) < .12f ? .12f : 1;
    for (float s : {-1.f, 1.f}) {
        m.ball({s * .24f, .12f, -.63f}, {.1f, .15f * blink, .06f}, 0x4a1e3c, 9, 6);
        if (blink == 1)
            m.ball({s * .24f - .03f, .18f, -.69f}, {.035f, .04f, .02f}, white, 6, 4, Luz);
        m.pose = base.moved({s * .25f, .36f + .03f * sinf(time * 2), -.67f}).roll(s * .1f);
        m.box({}, {.28f, .07f, .06f}, 0x7d3d20);
        m.pose = base;
        m.ball({s * .4f, -.12f, -.55f}, {.09f, .05f, .05f}, 0xff8d62, 7, 4, Luz);
    }
    if (talk)
        m.ball({0, -.26f, -.61f}, {.19f, .04f + .11f * fabsf(sinf(time * 8)), .06f}, 0x5b1f3c, 10, 6);
    else
        for (int i = 0; i < 6; i++) {
            auto at = [&](int k) { return V3{(k - 3) * .085f, -.33f + sq((k - 3) / 3.f) * .13f, -.64f + .02f * fabsf(k - 3.f)}; };
            m.rod(at(i), at(i + 1), .035f, .035f, 0x5b1f3c, 6);
        }
    m.pose = root;
}
} // namespace magos
