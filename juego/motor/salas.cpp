#include "guardado.h"
#include "mundo.h"
namespace magos {
namespace {
Look classmate(int i, int house) {
    return {i * 5 % skinCount, (i * 7 + house) % hairCount, (i * 3 + house * 2) % 6, i % 4 == 1 ? 1 : 0, house};
}
} // namespace
void World::hall() {
    inside = true;
    lo = {-13, -24};
    hi = {13, 24};
    ceiling = 15;
    const float top = 12;
    {
        Mesh& m = scene.piece();
        m.ground({0, 0, 0}, 26, 48, 0x8c80b8, Baldosa);
        room(m, lo, hi, top, 0x9489bd, 0x6a4258);
        // Alfombra central y estrado con dos escalones.
        m.box({0, .01f, 3}, {3, .05f, 41}, 0x6b2f9c);
        for (float s : {-1.f, 1.f})
            m.box({s * 1.4f, .03f, 3}, {.18f, .05f, 41}, gold, Oro);
        m.box({0, .4f, -20.5f}, {26, .8f, 7}, 0xa98a6a, Madera, .85f, false);
        steps(m, {-4, -17}, {4, -15.6f}, .8f, true, 0xb79a7c, 3);
        floor({-13, -24}, {13, -17}, .8f, .8f);
        floor({-4, -17}, {4, -15.6f}, .8f, 0);
        // Mesa del profesorado.
        table(m, {-7.4f, .8f, -21.4f}, 8, 1.3f, 0x8a5436, gold);
        table(m, {7.4f, .8f, -21.4f}, 8, 1.3f, 0x8a5436, gold);
        for (float s : {-1.f, 1.f})
            wall({s * 7.4f - 4, -22.1f}, {s * 7.4f + 4, -20.7f}, .8f, 1.9f, false);
    }
    {
        // Columnas, ventanales de colores y estandartes. El techo es de cristal y deja ver el cielo.
        Mesh& m = scene.piece();
        for (int i = 0; i < 7; i++) {
            const float z = -21 + i * 7.f;
            for (float s : {-1.f, 1.f}) {
                m.rod({s * 12.4f, 0, z}, {s * 12.4f, top, z}, .5f, .42f, paleStone, 9, Mate, false);
                m.rod({s * 12.4f, 0, z}, {s * 12.4f, .7f, z}, .75f, .6f, deepStone, 9);
                m.rod({s * 12.4f, 9, z}, {s * 12.4f, 9.4f, z}, .7f, .7f, gold, 9, Oro);
                post({s * 12.5f, z}, .62f, 0, 12);
                // Nervios de la bóveda.
                V3 prev{s * 12.4f, top, z};
                for (int k = 1; k <= 7; k++) {
                    const float a = k / 7.f * PI * .5f;
                    V3 p{s * 12.4f * cosf(a), top + 6 * sinf(a), z};
                    m.rod(prev, p, .24f, .22f, 0x7a63b5, 6, Mate, false);
                    prev = p;
                }
                if (i < 6 && !(s < 0 && i == 0) && !(s < 0 && i == 1)) {
                    constexpr Color glass[] = {0xff9a5a, 0x7f9bff, 0xffcf6b, 0x5fe0c0, 0xc78bff, 0xff8fc0};
                    window(m, {s * 12.88f, 3.4f, z + 3.5f}, s > 0 ? PI * .5f : PI * 1.5f, 2.6f, 6.6f,
                           glass[(i + (s > 0) * 3) % 6]);
                }
            }
        }
        m.rod({0, top + 6, -24}, {0, top + 6, 24}, .3f, .3f, gold, 6, Oro);
        for (float s : {-1.f, 1.f})
            m.rod({s * 8.8f, top + 4.2f, -24}, {s * 8.8f, top + 4.2f, 24}, .14f, .14f, 0x7a63b5, 5);
        // Testero: vidriera de luna y banderas de las cuatro casas.
        m.pose = Pose{{0, 0, -23.95f}};
        gothic(m, {0, 3.6f, 0}, 5, 8, 0x8a6cf0, gold, 4);
        m.ball({0, 8.2f, .3f}, {1.25f, 1.25f, .16f}, 0xfff0c0, 18, 9, Luz);
        for (int i = 0; i < 4; i++)
            banner(m, {(i < 2 ? -1 : 1) * (i % 2 ? 5.2f : 9.2f), 10.4f, .1f}, 2.4f, 5, i);
        m.pose = Pose{{0, 0, 23.95f}}.yaw(PI);
        doorway(m, {}, 4, 5.4f, 0x7a4632, flame);
    }
    {
        // Constelaciones de las casas, muy por encima del techo.
        Mesh& m = scene.piece();
        constexpr V shapes[4][9] = {
            {{-6, 0}, {-3, 2}, {0, 1}, {2, 3}, {5, 2}, {7, 4}, {4, -1}, {0, 1}, {-2, -3}},
            {{-4, 4}, {-3, 1}, {0, 2}, {3, 1}, {4, 4}, {3, -2}, {0, -4}, {-3, -2}, {-4, 4}},
            {{-5, 3}, {-3, 0}, {0, 1}, {3, 0}, {5, 3}, {3, -2}, {0, -5}, {-3, -2}, {-5, 3}},
            {{-5, 5}, {-2, 2}, {-1, 5}, {-2, 2}, {0, -1}, {2, 2}, {1, 5}, {2, 2}, {5, 5}}};
        for (int i = 0; i < 4; i++) {
            const V3 o{i % 2 ? 13.f : -13.f, 40, i < 2 ? -22.f : 4.f};
            V3 prev{};
            for (int k = 0; k < 9; k++) {
                const V3 p = o + V3{shapes[i][k].x, 0, -shapes[i][k].z} * 1.5f;
                if (k)
                    m.rod(prev, p, .07f, .07f, houses[i].light, 4, Luz, false);
                m.ball(p, {.42f, .42f, .42f}, white, 7, 4, Luz);
                prev = p;
            }
        }
    }
    // Cuatro mesas largas, una por casa, con compañeros sentados.
    for (int h = 0; h < houseCount; h++) {
        const float x = (h < 2 ? -1 : 1) * (h % 2 ? 4.4f : 8.9f);
        Mesh& m = scene.piece({x, 1}, 15);
        table(m, {x, 0, 1}, 1.6f, 25, 0x8a5436, houses[h].main);
        wall({x - .8f, -11.5f}, {x + .8f, 13.5f}, 0, 1.1f, false);
        for (float s : {-1.f, 1.f}) {
            m.box({x + s * 1.35f, .47f, 1}, {.5f, .12f, 25}, 0x9c6240, Madera);
            for (float z = -11; z <= 13; z += 4)
                m.box({x + s * 1.35f, .22f, z}, {.4f, .44f, .2f}, darkWood);
            wall({x + s * 1.35f - .25f, -11.5f}, {x + s * 1.35f + .25f, 13.5f}, 0, .6f, false);
        }
        Random rnd{unsigned(97 + h * 31)};
        for (int i = 0; i < 11; i++) {
            const float z = -10.4f + i * 2.3f;
            constexpr Color food[] = {0xffb648, 0xff7aa8, 0x8bd450, 0xd9534c, 0xffe28a};
            for (float s : {-1.f, 1.f}) {
                m.cylinder({x + s * .5f, 1.02f, z}, .2f, .04f, cream, 9);
                m.ball({x + s * .5f, 1.1f, z}, {.13f, .1f, .13f}, food[rnd.pick(5)], 7, 4);
                m.rod({x + s * .36f, 1, z + .42f}, {x + s * .36f, 1.24f, z + .42f}, .06f, .08f, gold, 7, Oro);
            }
            if (i % 3 == 1) {
                m.rod({x, 1, z + 1}, {x, 1.5f, z + 1}, .05f, .05f, gold, 6, Oro);
                m.ball({x, 1.62f, z + 1}, {.07f, .13f, .07f}, 0xffe28a, 7, 5, Luz);
                glows.push_back({{x, 1.62f, z + 1}, .6f, flame});
            }
        }
        // El sitio libre del jugador queda en el centro del lado interior.
        const float in = h < 2 ? 1.f : -1.f;
        for (int i = 0; i < 6; i++) {
            const float s = i % 2 ? in : -in, z = -8.5f + i * 3.9f + (i % 2 ? 1.4f : 0);
            if (s == in && fabsf(z - 1) < 1.9f)
                continue;
            m.pose = Pose{{x + s * 1.35f, 0, z}}.yaw(s > 0 ? -PI * .5f : PI * .5f);
            m.reduced = true;
            Motion a;
            a.sit = 1;
            a.time = 1.3f + i;
            person(m, classmate(i + h, h), a);
            m.reduced = false;
            m.pose = {};
        }
        spots.push_back({Kind::Seat, {x + in * 2.1f, 0, 1}, in > 0 ? -PI * .5f : PI * .5f, 2.2f, h});
        spots.back().arrive = {x + in * 1.35f, 0, 1};
    }
    // Tarima del club de duelos, en el pasillo central.
    if (when.step > stepOf(Stage::Shield)) {
        Mesh& m = scene.piece({0, -5}, 6);
        m.box({0, .15f, -5}, {4, .3f, 6.8f}, 0x3a2f8a, Madera);
        m.box({0, .305f, -5}, {3.6f, .02f, 6.4f}, 0x5744b8);
        for (float s : {-1.f, 1.f})
            m.box({0, .31f, -5 + s * 2.2f}, {2.6f, .025f, .16f}, gold, Oro);
        for (int i = 0; i < 4; i++) {
            const V3 q{i % 2 ? 1.85f : -1.85f, .3f, i < 2 ? -8.2f : -1.8f};
            m.rod(q, q + Y * .8f, .09f, .07f, gold, 6, Oro);
            m.ball(q + Y * .95f, {.14f, .16f, .14f}, spark, 7, 5, Luz);
            glows.push_back({q + Y * .95f, .8f, spark});
        }
        floor({-2, -8.4f}, {2, -1.6f}, .3f, .3f);
        spots.push_back({Kind::Duel, duelPlace, PI, 3, 0});
        post(duelPlace.flat(), .45f, 0, 2);
    }
    for (int i = 0; i < 40; i++) {
        const float t = i * .618034f;
        floating.push_back({-10.5f + 21 * (t - floorf(t)), 6.4f + 3.4f * fmodf(i * .37f, 1), -20 + i * 1.02f});
    }
    lamps = {{{0, 8, -19}, 17, 0xffc06a, .95f},
             {{-6, 7.5f, 0}, 17, 0xffb45a, .75f},
             {{6, 7.5f, 2}, 17, 0xffb45a, .75f},
             {{0, 7.5f, 17}, 16, 0xff9fd0, .6f}};
    spots.push_back({Kind::Farol, {0, .8f, -19.2f}, PI, 3.6f, TheFarol});
    post({0, -19.2f}, .9f, 0, 3);
    spots.push_back({Kind::Person, {-3.4f, .8f, -19}, PI, 2.6f, Brezo});
    post({-3.4f, -19}, .45f, 0, 2.6f);
    spots.push_back({Kind::Person, {4.6f, 0, 18}, PI * .75f, 2.4f, Iria});
    post({4.6f, 18}, .4f, 0, 1.8f);
    {
        Mesh& m = scene.piece();
        m.pose = Pose{{-12.9f, 0, -14}}.yaw(PI * 1.5f);
        doorway(m, {}, 2.6f, 4, 0x4a6f9c, spark);
        m.pose = {};
    }
    glows.push_back({{-12.2f, 4.4f, -14}, 1.2f, spark});
    spots.push_back({Kind::Door, {-12, 0, -14}, PI * 1.5f, 2.4f, int(Place::Lobby), {9.6f, 0, 0}, PI * 1.5f});
    spots.push_back({Kind::Door, {0, 0, 22.6f}, PI, 2.6f, int(Place::Courtyard), {0, 1.8f, -30.4f}, PI});
}
void World::classroom() {
    inside = true;
    lo = {-10, -8.5f};
    hi = {10, 8.5f};
    ceiling = 6.6f;
    {
        Mesh& m = scene.piece();
        m.ground({0, 0, 0}, 20, 17, 0x9c6a52, Madera);
        room(m, lo, hi, 7, 0x7fa0c4, 0x5a3b66);
        m.quad({-10, 7, -8.5f}, {10, 7, -8.5f}, {10, 7, 8.5f}, {-10, 7, 8.5f}, 0x4a3478, Madera);
        for (int i = 0; i < 5; i++)
            m.box({0, 6.75f, -7 + i * 3.5f}, {20, .5f, .45f}, darkWood, Madera);
        m.box({0, .25f, -6.6f}, {20, .5f, 3.8f}, 0xa9764f, Madera, .85f, false);
        floor({-10, -8.5f}, {10, -4.7f}, .5f, .5f);
        // Alfombra redonda con una estrella.
        m.rod({0, 0, -1.9f}, {0, .035f, -1.9f}, 2.3f, 2.3f, 0x3a2f8a, 26);
        m.rod({0, .03f, -1.9f}, {0, .045f, -1.9f}, 2, 2, 0x5744b8, 26);
        m.pose = Pose{{0, .02f, -1.9f}}.pitch(-PI * .5f);
        star(m, 1.5f, gold, Mate);
        m.pose = {};
    }
    {
        Mesh& m = scene.piece();
        // Pizarra con el dibujo del hechizo.
        m.pose = Pose{{0, 0, -8.4f}};
        m.box({0, 3.2f, .06f}, {7.4f, 3.4f, .16f}, wood, Madera);
        m.box({0, 3.2f, .1f}, {7, 3, .16f}, 0x1f4a52);
        V prev{};
        for (int i = 0; i <= 5; i++) {
            V p = fwd(i * 2 * TAU / 5) * .95f;
            if (i)
                m.rod({prev.x - 1.9f, 3.2f - prev.z, .22f}, {p.x - 1.9f, 3.2f - p.z, .22f}, .045f, .045f, 0xffe9a8, 5, Luz);
            prev = p;
        }
        m.label({1.5f, 3.75f, .2f}, "CANDELA", .72f, 3.6f, 0xffe9a8);
        m.label({1.5f, 3.05f, .2f}, "sin levantar el dedo", .34f, 3.4f, 0xd6f3ee);
        m.label({1.5f, 2.6f, .2f}, "y sin prisa", .34f, 3.4f, 0xd6f3ee);
        for (float s : {-1.f, 1.f}) {
            shelf(m, {s * 7.2f, .5f, .5f}, 0, 4, 4.6f, 31 + int(s));
        }
        m.pose = {};
        wall({-9.3f, -8.5f}, {-5.1f, -7.4f}, .5f, 5);
        wall({5.1f, -8.5f}, {9.3f, -7.4f}, .5f, 5);
        for (float z : {-1.8f, 1.8f}) {
            window(m, {9.9f, 2.2f, z * 1.6f}, PI * .5f, 1.8f, 3.6f, 0xffe0a0);
            window(m, {-9.9f, 2.2f, z * 1.6f - 1.6f}, PI * 1.5f, 1.8f, 3.6f, 0xbfe0ff);
        }
        shelf(m, {9.6f, 0, 6.4f}, PI * .5f, 3.2f, 3.4f, 77);
        wall({9.2f, 4.7f}, {10, 8.1f}, 0, 3.4f);
        m.pose = Pose{{-6.6f, 0, 8.45f}}.yaw(PI);
        doorway(m, {}, 2.6f, 4, 0x3f6f9c, spark);
        m.pose = Pose{{1, 0, 8.4f}}.yaw(PI);
        for (int i = 0; i < 4; i++)
            banner(m, {(i - 1.5f) * 2.2f, 5.9f, .1f}, 1.3f, 2, i);
        m.pose = {};
        // Globo celeste y calderilla mágica sobre la mesa.
        table(m, {4.4f, .5f, -6}, 2.6f, 1.1f, 0x8a5436, 0x5744b8);
        wall({3.1f, -6.6f}, {5.7f, -5.4f}, .5f, 1.6f, false);
        m.rod({5, 1.5f, -6}, {5, 1.75f, -6}, .16f, .05f, gold, 8, Oro);
        m.ball({5, 2.05f, -6}, {.34f, .34f, .34f}, 0x4b6fe0, 12, 8, Pintura);
        crystal(m, {3.8f, 1.5f, -6}, .7f, 0xff93d8);
        glows.push_back({{3.8f, 1.9f, -6}, .7f, 0xff6bc4});
    }
    {
        Mesh& m = scene.piece();
        int n = 0;
        for (int j = 0; j < 2; j++)
            for (int i = 0; i < 4; i++, n++) {
                const float x = -6.3f + i * 4.2f, z = .7f + j * 2.75f;
                table(m, {x, 0, z}, 2.2f, .9f, 0x9c6240, 0x5744b8);
                wall({x - 1.1f, z - .45f}, {x + 1.1f, z + .45f}, 0, 1.05f, false);
                m.box({x, .45f, z + .95f}, {1.7f, .12f, .45f}, 0x8a5436, Madera);
                m.box({x + .5f, 1.06f, z}, {.5f, .08f, .36f}, houses[n % 4].main);
                m.rod({x - .6f, 1, z}, {x - .6f, 1.22f, z}, .07f, .06f, cream, 7);
                m.ball({x - .6f, 1.3f, z}, {.05f, .09f, .05f}, 0xffe28a, 6, 4, Luz);
                glows.push_back({{x - .6f, 1.3f, z}, .5f, flame});
                if (n == 2 || n == 4)
                    continue;
                wall({x - .4f, z + .7f}, {x + .4f, z + 1.2f}, 0, 1.4f, false);
                m.pose = Pose{{x, 0, z + .95f}};
                m.reduced = true;
                Motion a;
                a.sit = 1;
                a.time = 2 + n;
                person(m, classmate(n * 3 + 1, n % 4), a);
                m.reduced = false;
                m.pose = {};
            }
    }
    for (int i = 0; i < 12; i++)
        floating.push_back({-8 + 16 * fmodf(i * .618f, 1), 4.8f + .8f * fmodf(i * .41f, 1), -5 + i * 1.05f});
    lamps = {{{0, 5, -4}, 14, 0xffd08a, .85f}, {{-6, 4.6f, 4}, 11, 0xffb45a, .6f}, {{6, 4.6f, 4}, 11, 0xffb45a, .6f}};
    spots.push_back({Kind::Person, {0, .5f, -5.6f}, PI, 3.4f, Candil});
    post({0, -5.6f}, .5f, 0, 2.6f);
    spots.push_back({Kind::Door, {-6.6f, 0, 7.4f}, PI, 2.1f, int(Place::Courtyard), {31.4f, 3.2f, -4}, PI * 1.5f});
}
} // namespace magos
