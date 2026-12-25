#include "guardado.h"
#include "mundo.h"
namespace magos {
namespace {
constexpr Color warm = 0xffcf6b, dim = 0x6c62b8, path = 0xb3a8d0;
Color lawn() {
    constexpr Color tones[] = {0x6aa676, 0xe2e6f8, 0x5cc081, 0x4fae86};
    return tones[season];
}
}
void World::courtyard() {
    lo = {-82, -33.6f};
    hi = {128, 251};
    const Color grass = lawn();
    Random rnd{4021};
    // Césped, caminos y plaza de la fuente.
    {
        Mesh& m = scene.piece({0, 10}, 62);
        for (int i = -5; i < 5; i++)
            for (int j = -4; j < 6; j++)
                m.ground({i * 9.2f + 4.6f, 0, j * 10.f + 5}, 9.2f, 10, tint(grass, 1 + .05f * ((i + j) & 1)), Hierba);
        m.ground({0, .02f, 19}, 7, 74, path, Piedra);
        m.ground({14, .022f, 18}, 27, 4.4f, path, Piedra);
        m.ground({-16, .022f, 12}, 30, 4.4f, path, Piedra);
        m.ground({30, .024f, 23}, 5, 14, path, Piedra);
        m.ground({28, .024f, 32}, 4, 16, path, Piedra);
        m.rod({0, 0, 12}, {0, .035f, 12}, 9.4f, 9.3f, paleStone, 28, Piedra);
        m.rod({0, .03f, 12}, {0, .05f, 12}, 6.4f, 6.4f, 0x8f83bd, 28, Piedra);
    }
    // Fuente con un farol de cristal en lo alto.
    {
        Mesh& m = scene.piece({0, 12}, 6);
        m.rod({0, 0, 12}, {0, .75f, 12}, 3.5f, 3.35f, paleStone, 16, Piedra);
        m.rod({0, .7f, 12}, {0, .86f, 12}, 3.6f, 3.6f, stone, 16);
        m.rod({0, .84f, 12}, {0, .88f, 12}, 3.1f, 3.1f, 0x3fd0e8, 16, Cristal);
        m.rod({0, .7f, 12}, {0, 2.2f, 12}, .55f, .36f, paleStone, 10);
        m.rod({0, 2.1f, 12}, {0, 2.4f, 12}, .5f, 1.45f, paleStone, 14);
        m.rod({0, 2.38f, 12}, {0, 2.42f, 12}, 1.32f, 1.32f, 0x6fe4ee, 14, Cristal);
        m.rod({0, 2.3f, 12}, {0, 3.2f, 12}, .28f, .2f, stone, 8);
        for (int i = 0; i < 6; i++) {
            m.pose = Pose{{0, 3.1f, 12}}.yaw(i * TAU / 6).pitch(.5f);
            crystal(m, {}, i % 2 ? 1.2f : .8f, i % 2 ? 0xb48cff : 0x6ff5ff);
        }
        m.pose = {};
        crystal(m, {0, 3, 12}, 1.9f, 0xffe08a);
        post({0, 12}, 3.6f, 0, .9f);
        post({0, 12}, .7f, 0, 4.4f);
        glows.push_back({{0, 4, 12}, 2.6f, 0x9d7bff});
        lamps.push_back({{0, 4.3f, 12}, 13, 0xb79cff, .55f});
    }
    // Castillo: cuerpo principal, terraza y escalinata.
    {
        Mesh& m = scene.piece({0, -40}, 48);
        const Color c = stone;
        m.box({0, 7.5f, -40}, {68, 15, 12}, c, Piedra, .85f, false);
        merlons(m, {-34, 15, -34.4f}, {34, 15, -34.4f}, paleStone);
        m.box({0, 14.6f, -33.9f}, {68, .5f, .5f}, paleStone);
        m.box({0, 13, -52}, {30, 26, 13}, tint(c, .95f), Piedra, 1, false);
        gable(m, {-15, 26, -58.5f}, {15, 26, -45.5f}, 9, true, slate);
        for (int i = -2; i <= 2; i++)
            window(m, {i * 5.4f, 17, -45.4f}, 0, 1.7f, 5.4f, i % 2 ? dim : warm);
        gable(m, {-33, 15, -45.5f}, {-15, 15, -35}, 5, true, slate);
        gable(m, {15, 15, -45.5f}, {33, 15, -35}, 5, true, slate);
        // Portada adelantada entre dos torres.
        m.box({0, 8.5f, -34.4f}, {13, 17, 1.4f}, paleStone, Piedra, 1, false);
        gable(m, {-6.5f, 17, -37}, {6.5f, 17, -34}, 5.5f, false, slate);
        m.pose = Pose{{0, 0, -33.62f}};
        doorway(m, {0, 1.8f, 0}, 4.2f, 5.6f, 0x7a4632, flame);
        // Puerta del vestíbulo, a la izquierda de la terraza.
        doorway(m, {-12.5f, 1.8f, -.3f}, 2.6f, 4, 0x4a6f9c, spark);
        // Rosetón con las cuatro casas.
        m.rod({0, 12.2f, -.05f}, {0, 12.2f, .12f}, 2.75f, 2.7f, gold, 24, Oro);
        for (int i = 0; i < 4; i++) {
            const V o = V{0, 12.2f};
            for (int k = 0; k < 6; k++) {
                V a = fwd((i + k / 6.f) * PI * .5f) * 2.45f, b = fwd((i + (k + 1) / 6.f) * PI * .5f) * 2.45f;
                m.tri({0, o.z, .14f}, {a.x, o.z - a.z, .14f}, {b.x, o.z - b.z, .14f}, houses[i].main, Luz);
            }
            V e = fwd((i + .5f) * PI * .5f) * 1.45f;
            emblem3(m, {e.x, o.z - e.z, .16f}, .62f, i);
        }
        m.pose = {};
        for (float s : {-1.f, 1.f}) {
            for (int i = 0; i < 4; i++) {
                const float x = s * (12.5f + i * 5.3f);
                if (i == 0 && s < 0)
                    continue;
                window(m, {x, 7.2f, -33.95f}, 0, 1.7f, 4.4f, (i + (s > 0)) % 3 ? warm : dim);
                window(m, {x, 2.2f, -33.95f}, 0, 1.3f, 2.8f, i % 2 ? dim : warm);
                m.box({x + s * 2.65f, 6, -33.7f}, {.8f, 12, 1.1f}, paleStone, Piedra);
            }
            banner(m, {s * 4.9f, 11.5f, -33.55f}, 1.8f, 4, s < 0 ? 0 : 1);
        }
        solids.push_back({{0, -40}, {34, 6.1f}, 0, 16});
        solids.push_back({{0, -52}, {15, 6.5f}, 0, 34});
        wall({-6.5f, -35}, {6.5f, -33.1f}, 0, 17);
        // Terraza.
        m.box({0, .9f, -28.8f}, {32, 1.8f, 9.6f}, paleStone, Piedra, .8f, false);
        steps(m, {-7, -24}, {7, -18}, 1.8f, true, paleStone, 9);
        floor({-16, -33.7f}, {16, -24}, 1.8f, 1.8f);
        floor({-7, -24}, {7, -18}, 1.8f, 0);
        for (float s : {-1.f, 1.f}) {
            balustrade(m, {s * 7.4f, 1.8f, -24.2f}, {s * 15.8f, 1.8f, -24.2f}, paleStone);
            balustrade(m, {s * 15.8f, 1.8f, -24.2f}, {s * 15.8f, 1.8f, -33}, paleStone);
            wall(s < 0 ? V{-16, -24.4f} : V{7.2f, -24.4f}, s < 0 ? V{-7.2f, -24} : V{16, -24}, 1.8f, 2.9f, false);
            wall({s * 15.8f - .2f, -33.7f}, {s * 15.8f + .2f, -24}, 1.8f, 2.9f, false);
            m.box({s * 7.35f, 1.1f, -21}, {.7f, 2.2f, 6.2f}, stone, Piedra);
            wall({s * 7.35f - .35f, -24.2f}, {s * 7.35f + .35f, -17.9f}, 0, 2.6f, false);
            crystal(m, {s * 7.35f, 2.2f, -18.3f}, 1.3f, s < 0 ? 0xb48cff : 0x6ff5ff);
            glows.push_back({{s * 7.35f, 2.9f, -18.3f}, 1.2f, Color(s < 0 ? 0xa26bff : 0x3fcfff)});
        }
        glows.push_back({{0, 7.8f, -33}, 1.9f, flame});
        lamps.push_back({{0, 6.4f, -30.5f}, 12, flame, .75f});
    }
    // Torres. La del reloj de estrellas sobresale tras el tejado.
    {
        Mesh& m = scene.piece({0, -44}, 50);
        for (float s : {-1.f, 1.f}) {
            tower(m, {s * 8.6f, 0, -34.6f}, 2.5f, 20, stone, slate, 8.5f, 5, 11 + int(s));
            tower(m, {s * 34, 0, -35}, 6, 24, stone, plum, 13, 8, 27 + int(s));
            post({s * 8.6f, -34.6f}, 2.8f, 0, 20, true);
            post({s * 34, -35}, 6.6f, 0, 37, true);
        }
        post({11, -60}, 5, 0, 54, true);
        post({-21, -56}, 4.4f, 0, 43, true);
        post({24, -57}, 3.4f, 0, 36, true);
        tower(m, {11, 0, -60}, 4.6f, 40, tint(stone, .95f), plum, 14, 9, 51);
        tower(m, {-21, 0, -56}, 4, 32, tint(stone, .95f), 0x2f7d86, 11, 7, 73);
        tower(m, {24, 0, -57}, 3, 27, tint(stone, .95f), 0x2f7d86, 9, 6, 92);
        // Puente en lo alto entre dos torres.
        m.box({-5, 28.5f, -58}, {30, 1, 2.6f}, paleStone, Piedra);
        for (int i = 0; i < 5; i++)
            arch(m, {-15.f + i * 5.2f, 23.6f, -58}, 3.8f, 4.6f, 1.6f, stone, Mate, 6);
    }
    // Ala este con la galería que sube al aula de Encantamientos.
    {
        Mesh& m = scene.piece({38, -2}, 36);
        m.box({40, 5.5f, -1}, {12, 11, 62}, tint(stone, .97f), Piedra, .85f, false);
        gable(m, {34, 11, -32}, {46, 11, 30}, 5.5f, false, slate);
        solids.push_back({{40, -1}, {6, 31}, 0, 14});
        m.box({30.5f, 1.6f, -4}, {7, 3.2f, 20}, paleStone, Piedra, .8f, false);
        floor({27, -14}, {34, 6}, 3.2f, 3.2f);
        steps(m, {28, 6}, {33, 16}, 3.2f, true, paleStone, 16);
        floor({28, 6}, {33, 16}, 3.2f, 0);
        m.pose = Pose{{26.95f, 0, 0}}.yaw(PI * .5f);
        for (int i = 0; i < 4; i++) {
            const float x = -11.4f + i * 4.9f;
            arch(m, {x, 0, 0}, 3, 2.8f, .5f, stone, Piedra, 6);
            m.face({x, 1.1f, .04f}, 2.9f, 2.2f, 0x3b2f66);
        }
        m.pose = {};
        balustrade(m, {27.2f, 3.2f, -13.8f}, {27.2f, 3.2f, 5.8f}, paleStone);
        balustrade(m, {27.2f, 3.2f, -13.8f}, {34, 3.2f, -13.8f}, paleStone);
        wall({27, -14}, {27.4f, 6}, 3.2f, 4.3f, false);
        wall({27, -14}, {34, -13.6f}, 3.2f, 4.3f, false);
        wall({27, 5.7f}, {27.9f, 6.1f}, 3.2f, 4.3f, false);
        for (float x : {27.75f, 33.25f}) {
            m.quad({x - .25f, 0, 16.2f}, {x + .25f, 0, 16.2f}, {x + .25f, 4.1f, 6}, {x - .25f, 4.1f, 6}, stone);
            for (float s : {-1.f, 1.f})
                m.quad({x + s * .25f, 0, 16.2f}, {x + s * .25f, 4.1f, 6}, {x + s * .25f, 0, 6}, {x + s * .25f, 0, 6},
                       tint(stone, .93f));
            wall({x - .25f, 6}, {x + .25f, 16.2f}, 0, 4.1f, false);
        }
        m.pose = Pose{{33.96f, 3.2f, -4}}.yaw(PI * .5f);
        doorway(m, {}, 2.6f, 4, 0x3f6f9c, spark);
        m.roundBox({0, 5, .2f}, {5, .9f, .2f}, .2f, night, Mate, 1, true);
        m.label({0, 5, .34f}, "Encantamientos", .56f, 4.6f, 0xffe9a8);
        m.pose = {};
        for (float z : {-22.f, 11.f, 20.f, 26.f})
            window(m, {33.95f, 4.6f, z}, PI * .5f, 1.6f, 4, z > 15 ? warm : dim);
        for (float z : {-9.8f, 1.8f})
            window(m, {33.95f, 5, z}, PI * .5f, 1.5f, 3.6f, warm);
        glows.push_back({{33.3f, 7.4f, -4}, 1.6f, spark});
        lamps.push_back({{31.5f, 6.6f, -4}, 10, 0x9fdcff, .7f});
    }
    // Muralla sur con la puerta por la que se llega.
    {
        Mesh& m = scene.piece({0, 57}, 46);
        for (float s : {-1.f, 1.f}) {
            m.box({s * 23.5f, 3.5f, 57}, {35, 7, 2.4f}, stone, Piedra, .85f, false);
            merlons(m, {s * 6, 7, 56}, {s * 41, 7, 56}, paleStone);
            tower(m, {s * 5.6f, 0, 56.6f}, 2.4f, 11, stone, plum, 6.5f, 0, 5);
            post({s * 5.6f, 56.6f}, 2.7f, 0, 11, true);
        }
        m.box({0, 8.2f, 57}, {8, 2.6f, 2}, stone, Piedra);
        arch(m, {0, 0, 56.4f}, 5.4f, 6.4f, 1.6f, paleStone);
        // La reja está subida: solo asoman las puntas.
        for (int i = -4; i <= 4; i++)
            m.rod({i * .62f, 5, 56.6f}, {i * .62f, 6.4f, 56.6f}, .03f, .08f, 0x3c3066, 5);
        m.pose = Pose{{0, 8.3f, 55.95f}}.yaw(PI);
        m.label({0, 0, 0}, "TORREALBA", 1.1f, 7, gold);
        m.pose = {};
        wall({-41.4f, 55.8f}, {-2.8f, 58.2f}, 0, 9);
        wall({2.8f, 55.8f}, {41.4f, 58.2f}, 0, 9);
        wall({-2.8f, 55.8f}, {2.8f, 58.2f}, 6.4f, 9.6f);
        // Muro bajo al este, junto al invernadero.
        m.box({40.6f, 2.4f, 43}, {1.6f, 4.8f, 27}, stone, Piedra, .85f, false);
        merlons(m, {40.6f, 4.8f, 30}, {40.6f, 4.8f, 56}, paleStone);
        wall({39.8f, 30}, {41.4f, 56}, 0, 6);
    }
    // Invernadero: se ve desde fuera y abre en primavera.
    {
        Mesh& m = scene.piece({27, 45}, 12);
        const Color glass = 0x8fe6d2;
        m.box({27, .5f, 46}, {12, 1, 9}, paleStone, Piedra);
        m.box({27, 2.3f, 46}, {11.6f, 2.8f, 8.6f}, glass, Cristal);
        gable(m, {21.6f, 3.7f, 42.2f}, {32.4f, 3.7f, 49.8f}, 2.6f, true, 0xa8f0dc);
        for (int i = 0; i <= 6; i++)
            m.box({21.2f + i * 1.94f, 2.3f, 41.7f}, {.14f, 2.9f, .14f}, cream);
        for (int i = 0; i < 5; i++)
            m.ball({22.8f + i * 2.1f, 1.7f, 41.55f}, {.7f, .8f, .2f}, i % 2 ? 0x2f9a68 : 0x57c078, 8, 5);
        m.pose = Pose{{27, 0, 41.5f}}.yaw(PI);
        m.box({0, 1.4f, .1f}, {1.7f, 2.8f, .2f}, 0x3c8f7f, Madera);
        m.box({0, 3.25f, .25f}, {4.6f, .66f, .14f}, darkWood);
        m.label({0, 3.25f, .34f}, when.step >= stepOf(Stage::Plants) ? "Invernadero" : "Abre en primavera", .42f, 4.2f, cream);
        m.pose = {};
        wall({21, 41.5f}, {33, 50.5f}, 0, 5);
        for (int i = 0; i < 4; i++)
            flowers(m, {21.f + i * 4, 0, 39.9f}, 1, 200 + i);
    }
    // Parapeto del oeste, abierto al lago.
    {
        Mesh& m = scene.piece({-41, 10}, 48);
        m.box({-40.6f, -2.5f, 11}, {1.6f, 7, 92}, stone, Piedra, .85f, false);
        balustrade(m, {-40.4f, .95f, -30}, {-40.4f, .95f, 55}, paleStone);
        wall({-41.4f, -34}, {-39.8f, 56}, 0, 2.2f, false);
        for (int i = 0; i < 4; i++) {
            const float z = -12 + i * 18.f;
            m.cylinder({-40.4f, 1.6f, z}, .7f, 1.3f, stone, 8, Piedra);
            crystal(m, {-40.4f, 2.2f, z}, 1.5f, i % 2 ? 0x6ff5ff : 0xff93d8);
            glows.push_back({{-40.4f, 2.9f, z}, 1.4f, Color(i % 2 ? 0x3fcfff : 0xff6bc4)});
        }
    }
    // Jardín del oeste.
    {
        Mesh& m = scene.piece({-25, 14}, 34);
        struct Tree {
            float x, z, h;
            int kind;
        };
        constexpr Tree trees[] = {{-33, 2, 8, 0},   {-22, 24, 9, 0}, {-34, 38, 8, 2},  {-15, 34, 7.5f, 1},
                                  {-26, -14, 8, 2}, {-14, -8, 7, 3}, {-24, 46, 8.5f, 0}, {-35, -26, 7, 1}};
        for (const auto& t : trees) {
            tree(m, {t.x, 0, t.z}, t.h, t.kind);
            post({t.x, t.z}, .5f, 0, 4);
        }
        for (float x : {-31.f, -25.f, -19.f, -13.5f})
            for (float z : {8.6f, 15.4f}) {
                shrub(m, {x, 0, z}, {4.4f, 1, 1.1f}, 0x2d8f74);
                wall({x - 2.2f, z - .55f}, {x + 2.2f, z + .55f}, 0, 1, false);
            }
        for (int i = 0; i < 12; i++)
            flowers(m, {rnd.range(-37, -11), 0, rnd.range(18, 50)}, 1.3f, 300 + i);
        bench(m, {-28, 0, 18}, 0);
        bench(m, {-17, 0, 18}, 0);
        bench(m, {-37.6f, 0, 12}, PI * .5f);
        wall({-29.1f, 17.6f}, {-26.9f, 18.4f}, 0, .6f, false);
        wall({-18.1f, 17.6f}, {-15.9f, 18.4f}, 0, .6f, false);
        // Seto en espiral que esconde un cromo.
        for (int i = 0; i < 13; i++) {
            const float a = i * .42f;
            const V p = V{-34, 27} + fwd(a) * 2.6f;
            shrub(m, at(p), {1.2f, 1.5f, 1.2f}, i % 2 ? 0x2d8f74 : 0x35a283);
            post(p, .6f, 0, 1.5f);
        }
    }
    // Jardín del este, cipreses del paseo y estandartes.
    {
        Mesh& m = scene.piece({14, 22}, 34);
        for (int i = 0; i < 5; i++)
            for (float s : {-1.f, 1.f}) {
                const float z = 28 + i * 6.f;
                if (i % 2) {
                    pole(m, {s * 5.2f, 0, z}, (i / 2) * 2 + (s > 0));
                    post({s * 5.2f, z}, .5f, 0, 5);
                } else {
                    cypress(m, {s * 5.6f, 0, z}, 7);
                    post({s * 5.6f, z}, .6f, 0, 5);
                }
            }
        for (float s : {-1.f, 1.f}) {
            cypress(m, {s * 12, 0, -14}, 8.5f);
            post({s * 12, -14}, .6f, 0, 5);
        }
        tree(m, {17, 0, 2}, 8.5f, 0);
        tree(m, {13, 0, 31}, 8, 1);
        tree(m, {22, 0, -20}, 8, 2);
        tree(m, {36, 0, 40}, 6.5f, 3);
        tree(m, {15, 0, 48}, 8, 0);
        for (V p : {V{17, 2}, V{13, 31}, V{22, -20}, V{36, 40}, V{15, 48}})
            post(p, .5f, 0, 4);
        bench(m, {17, 0, 13}, PI);
        bench(m, {17, 0, 23}, 0);
        wall({15.9f, 12.6f}, {18.1f, 13.4f}, 0, .6f, false);
        wall({15.9f, 22.6f}, {18.1f, 23.4f}, 0, .6f, false);
        for (int i = 0; i < 10; i++)
            flowers(m, {rnd.range(10, 25), 0, i < 5 ? rnd.range(-10, 9) : rnd.range(25, 52)}, 1.2f, 400 + i);
        for (float z : {25.f, 37.f, 49.f})
            for (float s : {-1.f, 1.f}) {
                streetLamp(m, {s * 4, 0, z}, flame);
                post({s * 4, z}, .3f, 0, 3.4f);
                glows.push_back({{s * 4, 3.05f, z}, 1.5f, flame});
                if (s > 0)
                    lamps.push_back({{0, 3.6f, z}, 11, flame, .6f});
            }
    }
    // Faroles apagados de la misión de la luz. La llama la pone el juego.
    constexpr V3 torches[torchCount] = {{-9.5f, 0, 5}, {9.5f, 0, 19}, {-29, 0, 12}, {24, 0, 12}, {-13, 1.8f, -26.5f}};
    {
        Mesh& m = scene.piece({0, 0}, 40);
        for (int i = 0; i < torchCount; i++) {
            const V3 p = torches[i];
            m.cylinder(p + Y * .12f, .7f, .24f, deepStone, 8, Piedra);
            m.rod(p, p + Y * 1.25f, .28f, .2f, 0x3c3066, 8);
            m.rod(p + Y * 1.2f, p + Y * 1.65f, .26f, .62f, 0x584a8c, 8, Cromo);
            m.rod(p + Y * 1.6f, p + Y * 1.72f, .68f, .68f, gold, 8, Oro);
            post(p.flat(), .6f, p.y, p.y + 1.8f);
            spots.push_back({Kind::Torch, p, 0, 2.9f, i});
            glows.push_back({p + Y * 2.1f, 2.6f, flame, i});
            lamps.push_back({p + Y * 2.6f, 11, flame, 0});
        }
    }
    // Lago, montañas, islas flotantes y nubes.
    {
        Mesh& m = scene.piece();
        m.ground({-20, lakeLevel, 60}, 660, 660, 0x3a76c4, Mar);
        for (int i = 0; i < 26; i++) {
            const float a = i * TAU / 26 + rnd.range(-.05f, .05f), d = rnd.range(215, 290);
            const float h = rnd.range(26, 74) * (a > PI * .85f && a < PI * 1.3f ? .6f : 1);
            const V p = V{10, 70} + fwd(a) * (d + 45);
            m.rod(at(p, -10), at(p, h), rnd.range(34, 62), 0, i % 2 ? 0x6f66b4 : 0x5b5aa6, 5 + i % 3, Lejano);
            if (h > 34)
                m.rod(at(p, h * .72f), at(p, h + .4f), 13, 0, season == Winter ? 0xf2f4ff : 0xb9b2e6, 7, Lejano);
        }
        // Tierra alrededor del castillo.
        m.rod({30, -12, -8}, {30, -.3f, -8}, 100, 78, tint(grass, .86f), 30, Hierba);
        for (int i = 0; i < 46; i++) {
            const float a = rnd.range(-.35f, PI + .2f);
            const V p = V{20, -4} + fwd(a) * rnd.range(66, 84);
            if (p.x < -34 || p.z > 40 || (p.x < 49 && p.x > -40 && p.z > -66 && p.z < 62))
                continue;
            const float h = rnd.range(8, 15);
            pine(m, at(p, -.5f), h);
        }
    }
    {
        Mesh& m = scene.piece();
        struct Isle {
            V3 p;
            float r;
        };
        for (auto [p, r] : {Isle{{-85, 34, -70}, 9}, Isle{{-120, 48, -20}, 6}, Isle{{95, 52, -95}, 8}}) {
            m.rod(p, p - Y * (r * 1.3f), r, r * .1f, 0x7d6ba8, 9, Mate);
            m.rod(p, p + Y * .8f, r * 1.04f, r * .95f, grass, 9, Mate);
            tree(m, p + V3{r * .3f, .6f, 0}, r * .9f, 2);
            tower(m, p + V3{-r * .3f, .4f, 0}, r * .2f, r * .9f, stone, plum, r * .6f, 0, 3);
        }
        for (int i = 0; i < 9; i++) {
            const V p = fwd(i * TAU / 9 + .3f) * rnd.range(150, 210);
            const float y = rnd.range(52, 86), k = rnd.range(9, 15);
            for (int j = -1; j <= 1; j++)
                m.ball(at(p, y - abs(j) * k * .16f) + at(p.unit().right() * (j * k * .95f)),
                       V3{1.1f, .42f, .8f} * (k * (j ? .75f : 1)), 0xffffff, 9, 5, Nube);
        }
    }
    spots.push_back({Kind::Door, {0, 1.8f, -32.6f}, 0, 2.7f, int(Place::Hall), {0, 0, 18.5f}, 0});
    spots.push_back({Kind::Door, {-12.5f, 1.8f, -32.6f}, 0, 2.2f, int(Place::Lobby), {0, 0, 7.4f}, 0});
    spots.push_back({Kind::Door, {27, 0, 40.6f}, PI, 2.4f, int(Place::Greenhouse), {0, 0, 3.4f}, 0});
    spots.push_back({Kind::Board, {7.6f, 0, 17}, 0, 2.9f, 0});
    post({7.6f, 17}, .7f, 0, 2.4f);
    glows.push_back({{-12.5f, 7, -33}, 1.4f, spark});
    spots.push_back({Kind::Door, {33, 3.2f, -4}, PI * .5f, 2.4f, int(Place::Classroom), {-6.6f, 0, 5.6f}, 0});
    spots.push_back({Kind::Person, {-1.6f, 0, 20.4f}, PI, 3, Brezo});
    spots.push_back({Kind::Person, {8.5f, 0, 8}, -PI * .6f, 2.4f, Nora});
    spots.push_back({Kind::Person, {-16, 0, 11.2f}, PI * .5f, 2.4f, Leo, {}, 0, {-14, 0}});
    spots.push_back({Kind::Person, {24, 0, 37.5f}, PI * .8f, 2.4f, Pilar});
    spots.push_back({Kind::Person, {2.4f, 0, 0}, 0, 2.4f, Bruno, {}, 0, {0, -14}});
}
// Al sur de la muralla: camino, embarcadero, bosque con cabaña y estadio.
void World::grounds() {
    const Color grass = lawn();
    Random rnd{8123};
    {
        Mesh& m = scene.piece({28, 150}, 110);
        m.rod({28, -14, 150}, {28, -.04f, 150}, 122, 107, grass, 48, Hierba);
        m.rod({28, -14, 150}, {28, -.5f, 150}, 126, 111, season == Winter ? 0xcfd6ee : 0xe6cf9f, 48, Arena);
    }
    {
        Mesh& m = scene.piece({0, 90}, 60);
        m.ground({0, .02f, 79}, 6, 44, path, Piedra);
        m.ground({-28, .022f, 104}, 62, 5, path, Piedra);
        m.ground({17, .022f, 104}, 28, 5, path, Piedra);
        m.ground({31, .024f, 127}, 5, 51, path, Piedra);
        m.ground({-24, .024f, 116}, 4.4f, 22, path, Piedra);
        // Embarcadero.
        m.box({-68.8f, -.1f, 104}, {26, .22f, 4}, 0xa9764f, Madera);
        for (int i = 0; i < 6; i++)
            for (float s : {-1.f, 1.f}) {
                m.rod({-80.f + i * 4.6f, -3, 104 + s * 1.9f}, {-80.f + i * 4.6f, .7f, 104 + s * 1.9f}, .16f, .15f, darkWood, 7);
            }
        for (float z : {102.4f, 105.6f}) {
            streetLamp(m, {-60, 0, z}, flame);
            glows.push_back({{-60, 3.05f, z}, 1.5f, flame});
        }
        lamps.push_back({{-60, 3.8f, 104}, 13, flame, .8f});
        for (float x : {-44.f, -14.f, 14.f}) {
            streetLamp(m, {x, 0, 100.6f}, flame);
            post({x, 100.6f}, .3f, 0, 3.4f);
            glows.push_back({{x, 3.05f, 100.6f}, 1.5f, flame});
            lamps.push_back({{x, 3.6f, 101.4f}, 11, flame, .6f});
        }
        // Señales del cruce.
        m.rod({3.8f, 0, 100}, {3.8f, 3, 100}, .12f, .1f, darkWood, 7);
        post({3.8f, 100}, .3f, 0, 3);
        const char* signs[] = {"Lago", "Bosque", "Estadio"};
        for (int i = 0; i < 3; i++) {
            m.pose = Pose{{3.8f, 2.7f - i * .55f, 100}}.yaw(i < 2 ? .18f : -.2f);
            m.box({i < 2 ? -.5f : .5f, 0, .12f}, {2, .46f, .1f}, wood, Madera);
            m.label({i < 2 ? -.5f : .5f, 0, .19f}, signs[i], .34f, 1.8f, cream);
        }
        m.pose = {};
        cypress(m, {-8, 0, 66}, 8);
        cypress(m, {8, 0, 66}, 8);
        post({-8, 66}, .6f, 0, 5);
        post({8, 66}, .6f, 0, 5);
        for (int i = 0; i < 9; i++)
            flowers(m, {rnd.range(-26, 26), 0, rnd.range(64, 96)}, 1.5f, 700 + i);
        // Setos que cierran las esquinas de la muralla.
        for (int i = 0; i < 2; i++)
            shrub(m, {i ? 46.f : -44.f, 0, 60}, {8, 2, 3}, 0x2d8f74);
    }
    // Bosque: árboles grandes, pinos, setas de luz y un claro con el Árbol Anciano.
    vector<V> taken;
    // Libre a lo largo del sendero que marcan los fuegos fatuos.
    auto trail = [](V p) {
        V a{-24, 118};
        for (int i = 0; i < 6; i++) {
            const V b = wispPlace(i).flat(), d = b - a;
            if ((p - a - d * sat(dot(p - a, d) / std::max(d.len2(), .01f))).len() < 4.4f)
                return true;
            a = b;
        }
        return false;
    };
    auto open = [&](V p, float r) {
        if (trail(p))
            return false;
        if (p.x > 14 || p.z < 112 || (p - V{28, 150}).len() > 97 || (p - V{-24, 124}).len() < 13 || (p - V{-41, 205}).len() < 15 ||
            (p - V{-46, 150}).len() < 15 || (fabsf(p.x + 24) < 4 && p.z < 130))
            return false;
        for (V q : taken)
            if ((q - p).len() < r)
                return false;
        for (const auto& c : cardSpots)
            if (c.place == Place::Courtyard && (c.p.flat() - p).len() < 2.4f)
                return false;
        return true;
    };
    for (int part = 0; part < 6; part++) {
        const V corner{-64.f + 39 * (part % 2), 112.f + 40 * (part / 2)};
        Mesh& m = scene.piece(corner + V{19.5f, 20}, 32);
        for (int i = 0; i < 90; i++) {
            const V p = corner + V{rnd.range(0, 39), rnd.range(0, 40)};
            if (!open(p, 5.4f))
                continue;
            taken.push_back(p);
            if (i % 3)
                pine(m, at(p), rnd.range(8, 14));
            else
                tree(m, at(p), rnd.range(8, 11), rnd.pick(4));
            post(p, .55f, 0, 6);
        }
        for (int i = 0; i < 16; i++) {
            const V p = corner + V{rnd.range(0, 39), rnd.range(0, 40)};
            if (!open(p, 1.6f))
                continue;
            constexpr Color caps[] = {0x6ff5ff, 0xff93d8, 0xb79cff};
            mushroom(m, at(p), rnd.range(.5f, 1.1f), caps[i % 3]);
            if (i % 4 == 0)
                glows.push_back({at(p, .7f), 1.5f, caps[i % 3]});
        }
    }
    {
        Mesh& m = scene.piece({-41, 205}, 14);
        const V3 o{-41, 0, 205};
        m.rod(o, o + Y * 7, 2.2f, 1.3f, 0x5f4a72, 11, Madera, false, .8f);
        for (int i = 0; i < 6; i++) {
            const V d = fwd(i * TAU / 6);
            m.rod(o + at(d * 1.4f, .8f), o + at(d * 4.2f, -.1f), .55f, .15f, 0x5f4a72, 6, Mate, false);
            m.rod(o + at(d * .8f, 6), o + at(d * 4.4f, 9.4f), .6f, .25f, 0x5f4a72, 6, Mate, false);
            m.ball(o + at(d * 4.4f, 10.4f), {3, 2.4f, 3}, i % 2 ? 0x3fb8c4 : 0x6a7cf0, 9, 6, Mate, .75f);
            crystal(m, o + at(d * 6.4f), 1.3f, i % 2 ? spark : 0xff93d8);
            glows.push_back({o + at(d * 6.4f, .9f), 1.4f, Color(i % 2 ? 0x3fcfff : 0xff6bc4)});
        }
        m.ball(o + Y * 12.4f, {3.4f, 2.4f, 3.4f}, 0x59d4d0, 10, 6, Mate, .8f);
        // La cara dormida del árbol.
        for (float s : {-1.f, 1.f}) {
            const float a = PI + s * .3f;
            m.ball(o + at(fwd(a) * -1.9f, 2.9f), {.22f, .1f, .22f}, ink, 7, 4);
        }
        post({-41, 205}, 2.4f, 0, 8, true);
        lamps.push_back({{-41, 5, 211}, 16, 0x7fdcff, .85f});
    }
    // Cabaña del guardabosques con su cercado de criaturas.
    {
        Mesh& m = scene.piece({-24, 124}, 16);
        const V3 o{-30, 0, 122};
        m.box(o + Y * 1.7f, {7, 3.4f, 6}, 0x9c6a4c, Madera, .85f, false);
        gable(m, o + V3{-3.5f, 3.4f, -3}, o + V3{3.5f, 3.4f, 3}, 2.8f, true, 0x7a4a86);
        m.box(o + V3{2.2f, 5.6f, -1.4f}, {1, 3, 1}, stone, Piedra);
        m.pose = Pose{o + V3{3.5f, 0, 0}}.yaw(-PI * .5f);
        doorway(m, {}, 1.8f, 2.8f, 0x5a3b66, flame);
        m.pose = {};
        window(m, o + V3{-1, 1.2f, -3.02f}, PI, 1.2f, 1.5f, warm);
        window(m, o + V3{1.5f, 1.2f, 3.02f}, 0, 1.2f, 1.5f, warm);
        solids.push_back({{-30, 122}, {3.5f, 3}, 0, 6});
        glows.push_back({o + V3{4, 3.4f, 0}, 1.5f, flame});
        lamps.push_back({o + V3{5, 3.4f, 0}, 11, flame, .75f});
        for (int i = 0; i < 4; i++) {
            m.pose = Pose{o + V3{-1 + i * .6f, 0, 4.3f}}.pitch(PI * .5f);
            m.rod({0, 0, -.3f}, {0, 0, -.31f}, .01f, .01f, wood, 4);
            m.pose = {};
            m.rod(o + V3{-2.6f + i * .8f, .3f, 3.4f}, o + V3{-2.6f + i * .8f, .3f, 4.6f}, .3f, .3f, 0x9c6a4c, 7, Madera);
        }
        // Valla baja alrededor del claro.
        for (int i = 0; i < 26; i++) {
            const float a = i * TAU / 26;
            const V p = V{-46, 150} + fwd(a) * 9.4f;
            if (i > 1 && i < 8)
                continue;
            m.rod(at(p), at(p, 1), .12f, .1f, darkWood, 5);
            const V q = V{-46, 150} + fwd(a + TAU / 26) * 9.4f;
            if (i != 1)
                m.rod(at(p, .7f), at(q, .7f), .07f, .07f, wood, 5);
        }
        for (int i = 0; i < 6; i++)
            flowers(m, {-46.f + rnd.range(-6, 6), 0, 150.f + rnd.range(-6, 6)}, 1.2f, 900 + i);
    }
    // Estadio de escobalón.
    {
        const V3 c = arena;
        Mesh& m = scene.piece(c.flat(), 52);
        for (int i = -5; i < 5; i++)
            m.ground(c + V3{0, .012f, i * 7.4f + 3.7f}, 42, 7.4f, tint(grass, i & 1 ? 1.12f : 1.02f), Hierba);
        m.rod(c + Y * .01f, c + Y * .03f, 6, 6, 0xf2ecff, 30);
        m.rod(c + Y * .02f, c + Y * .04f, 5.6f, 5.6f, tint(grass, 1.1f), 30, Hierba);
        for (float s : {-1.f, 1.f}) {
            m.ground(c + V3{0, .03f, s * arenaHalf.z}, 42, .3f, 0xf2ecff);
            m.ground(c + V3{s * arenaHalf.x, .03f, 0}, .3f, arenaHalf.z * 2, 0xf2ecff);
        }
        m.ground(c + V3{0, .03f, 0}, 42, .3f, 0xf2ecff);
        for (int north = 0; north < 2; north++)
            for (int i = 0; i < 3; i++) {
                const V3 h = hoop(north, i);
                m.rod({h.x, 0, h.z}, {h.x, h.y - hoopRadius, h.z}, .2f, .14f, 0x584a8c, 8, Cromo);
                V3 prev{};
                for (int k = 0; k <= 18; k++) {
                    const V3 q = h + V3{hoopRadius * cosf(k * TAU / 18), hoopRadius * sinf(k * TAU / 18), 0};
                    if (k)
                        m.rod(prev, q, .16f, .16f, gold, 6, Oro, false);
                    prev = q;
                }
                glows.push_back({h, 2.2f, 0xffc870});
            }
    }
    for (float s : {-1.f, 1.f}) {
        // Gradas con público y torres de las casas. Al oeste queda el paso de entrada.
        Mesh& m = scene.piece(arena.flat() + V{s * 27, 0}, 40);
        for (int half = 0; half < 2; half++) {
            const float z0 = half ? 5 : -36, z1 = half ? 36 : -5;
            for (int j = 0; j < 4; j++)
                m.box(arena + V3{s * (24.6f + j * 1.7f), .8f + j * .8f, (z0 + z1) * .5f}, {1.7f, 1.6f + j * 1.6f, z1 - z0},
                      j % 2 ? 0x7a5aa8 : 0x8a69b8, Madera, .85f, false);
            wall({arena.x + s * 27.2f - 3.5f, arena.z + z0}, {arena.x + s * 27.2f + 3.5f, arena.z + z1}, 0, 6.6f);
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 10; i++) {
                    if (rnd.pick(4) == 0)
                        continue;
                    const V3 q = arena + V3{s * (24.6f + j * 1.7f), 1.6f + j * 1.6f, mix(z0 + 1.5f, z1 - 1.5f, i / 9.f) + rnd.range(-.5f, .5f)};
                    const int h = rnd.pick(4);
                    m.rod(q, q + Y * .85f, .36f, .24f, h == 0 ? houses[0].main : h == 1 ? houses[1].main : h == 2 ? houses[2].main : houses[3].main, 6, Mate, false);
                    m.ball(q + Y * 1.12f, {.3f, .3f, .3f}, skins[rnd.pick(skinCount)], 7, 4);
                    m.ball(q + V3{0, 1.24f, 0} + X * (s * .06f), {.32f, .26f, .32f}, tones[rnd.pick(6)], 6, 4);
                }
        }
        for (int k = 0; k < 3; k++) {
            const V3 q = arena + V3{s * 31, 0, (k - 1) * 37.f};
            if (k == 1 && s < 0)
                continue;
            const int h = (k + (s > 0 ? 1 : 0) * 2) % 4;
            m.rod(q, q + Y * 12, 1.9f, 1.7f, 0x8a69b8, 8, Madera, false);
            m.rod(q + Y * 12, q + Y * 16.5f, 2.6f, 0, roofTone(houses[h].dark), 8);
            m.pose = Pose{q + V3{-s * 1.95f, 10.6f, 0}}.yaw(s > 0 ? PI * .5f : -PI * .5f);
            banner(m, {0, 0, .1f}, 2.4f, 5, h);
            m.pose = {};
            post(q.flat(), 2.1f, 0, 16, true);
        }
    }
    {
        Mesh& m = scene.piece({80, 200}, 60);
        for (int i = 0; i < 60; i++) {
            const V p{rnd.range(-6, 124), rnd.range(66, 246)};
            const V d = p - arena.flat();
            if ((p - V{28, 150}).len() > 96 || (fabsf(d.x) < 38 && fabsf(d.z) < 44) || (p.x < 16 && p.z > 108 && p.z < 116) || p.z < 74 || fabsf(p.x - 31) < 5 ||
                (p.x < 34 && fabsf(p.z - 104) < 5) || fabsf(p.x) < 5)
                continue;
            bool near = false;
            for (V q : taken)
                near = near || (q - p).len() < 6;
            for (const auto& k : cardSpots)
                near = near || (k.place == Place::Courtyard && (k.p.flat() - p).len() < 2.4f);
            if (near)
                continue;
            taken.push_back(p);
            if (i % 2)
                tree(m, at(p), rnd.range(7, 10), rnd.pick(4));
            else
                pine(m, at(p), rnd.range(8, 13));
            post(p, .55f, 0, 6);
        }
        for (int i = 0; i < 12; i++) {
            const V p = V{28, 150} + fwd(i * .52f + .2f) * 101;
            if (p.x > -50)
                rock(m, at(p, -.6f), rnd.range(1.4f, 2.6f), 50 + i);
        }
    }
    // Tablón de retos, junto a la fuente.
    {
        Mesh& m = scene.piece({7.6f, 17}, 4);
        for (float s : {-1.f, 1.f})
            m.rod({7.6f + s * 1.2f, 0, 17}, {7.6f + s * 1.2f, 2.5f, 17}, .1f, .1f, darkWood, 7);
        m.box({7.6f, 1.6f, 17}, {2.5f, 1.5f, .14f}, wood, Madera);
        gable(m, {6.7f, 2.5f, 16.9f}, {8.5f, 2.5f, 17.1f}, .5f, true, 0x7a4a86);
        constexpr Color notes[] = {cream, 0xffd1e4, 0xd3f5ea, 0xfff0b0};
        for (int back = 0; back < 2; back++) {
            m.pose = Pose{{7.6f, 0, back ? 17.08f : 16.92f}}.yaw(back ? 0 : PI);
            for (int i = 0; i < 4; i++)
                m.box({-.85f + i * .56f, 1.45f + .1f * (i % 2), .02f}, {.44f, .55f, .02f}, notes[(i + back) % 4]);
            m.label({0, 2.1f, .03f}, "RETOS", .34f, 2, 0xffe9a8);
        }
        m.pose = {};
    }
    // Marcador gigante de la liga, en la espalda de la grada.
    {
        Mesh& m = scene.piece(leagueBoard.flat(), 6);
        m.pose = Pose{leagueBoard + Y * 3.5f}.yaw(PI * .5f);
        m.box({0, 0, 0}, {8.6f, 5.2f, .16f}, gold, Oro);
        m.box({0, 0, .04f}, {8.2f, 4.8f, .14f}, 0x2a1f66);
        m.pose = {};
        for (float s : {-1.f, 1.f})
            glows.push_back({leagueBoard + V3{-.7f, 6.3f, s * 4}, 1.6f, flame});
        lamps.push_back({leagueBoard + V3{-3, 4, 0}, 11, 0xffd08a, .7f});
        spots.push_back({Kind::League, leagueBoard + X * -.4f, 0, 2.6f, 0});
    }
    // Escuela de trucos, en el centro del cercado.
    {
        Mesh& m = scene.piece(petYard.flat(), 3);
        m.cylinder(petYard + Y * .12f, .8f, .24f, 0xd94f8a, 14);
        m.cylinder(petYard + Y * .26f, .66f, .06f, cream, 14);
        m.pose = Pose{petYard + Y * .4f}.pitch(-PI * .5f);
        star(m, .45f, gold, Mate);
        m.pose = {};
        for (float s : {-1.f, 1.f})
            m.rod(petYard + V3{s * 1.2f, 0, 0}, petYard + V3{s * 1.2f, 1.5f, 0}, .06f, .05f, wood, 6);
        for (int i = 0; i < 6; i++)
            m.tri(petYard + V3{-1.2f + i * .4f, 1.5f, 0}, petYard + V3{-.8f + i * .4f, 1.5f, 0}, petYard + V3{-1 + i * .4f, 1.15f, 0}, i % 2 ? 0x6fd8ff : 0xffc531);
        post(petYard.flat(), .8f, 0, .5f);
        spots.push_back({Kind::Trick, petYard, 0, 2.2f, 0});
    }
    // Percha de la lechuza del correo.
    {
        Mesh& m = scene.piece(perch.flat(), 3);
        m.rod(perch, perch + Y * 1.7f, .13f, .1f, darkWood, 7);
        m.rod(perch + V3{-.5f, 1.7f, 0}, perch + V3{.5f, 1.7f, 0}, .06f, .06f, wood, 6);
        m.box(perch + V3{0, 1.05f, .14f}, {.66f, .5f, .3f}, 0x5744b8);
        m.box(perch + V3{0, 1.16f, .3f}, {.44f, .06f, .02f}, 0x1b1440);
        m.label(perch + V3{0, .97f, .3f}, "CORREO", .15f, .6f, 0xffe9a8);
        post(perch.flat(), .35f, 0, 1.8f);
        spots.push_back({Kind::Mail, perch, 0, 2.4f, 0});
    }
    // Carrito ambulante: toldo a rayas, farolillos y mostrador al sur.
    if (when.step >= stepOf(Stage::Bell)) {
        const V3 c = cartPlace(when.day);
        Mesh& m = scene.piece(c.flat(), 6);
        m.box(c + Y * .72f, {4.8f, .5f, 1.5f}, 0x7a3f8f, Madera);
        m.box(c + Y * 1, {5.1f, .08f, 1.8f}, wood, Madera);
        for (float s : {-1.f, 1.f}) {
            m.rod(c + V3{s * 1.7f - .07f, .45f, .86f}, c + V3{s * 1.7f + .07f, .45f, .86f}, .01f, .01f, gold, 4);
            for (float z : {-.85f, .85f}) {
                m.rod(c + V3{s * 1.6f, .45f, z - .06f}, c + V3{s * 1.6f, .45f, z + .06f}, .45f, .45f, darkWood, 14, Madera);
                m.rod(c + V3{s * 1.6f, .45f, z - .08f}, c + V3{s * 1.6f, .45f, z + .08f}, .13f, .13f, gold, 8, Oro);
                m.rod(c + V3{s * 2.4f, 1, z * .85f}, c + V3{s * 2.4f, 3, z * .85f}, .06f, .06f, gold, 6, Oro);
            }
            glows.push_back({c + V3{s * 2.4f, 2.7f, 1.1f}, 1.1f, s > 0 ? 0xff7ab8 : flame});
            m.ball(c + V3{s * 2.4f, 2.7f, 1.1f}, {.16f, .2f, .16f}, s > 0 ? 0xffa0c8 : 0xffc26b, 8, 6, Luz);
        }
        for (int i = 0; i < 10; i++) {
            const float x0 = -2.6f + i * .52f, x1 = x0 + .52f;
            const Color k = i % 2 ? cream : 0xd94f8a;
            m.quad(c + V3{x0, 3, 1.35f}, c + V3{x1, 3, 1.35f}, c + V3{x1, 3.6f, 0}, c + V3{x0, 3.6f, 0}, k);
            m.quad(c + V3{x0, 3.6f, 0}, c + V3{x1, 3.6f, 0}, c + V3{x1, 3, -1.35f}, c + V3{x0, 3, -1.35f}, k);
            m.quad(c + V3{x0, 2.96f, 1.35f}, c + V3{x0, 3, 0}, c + V3{x1, 3, 0}, c + V3{x1, 2.96f, 1.35f}, tint(k, .75f));
            m.tri(c + V3{x0, 3, 1.35f}, c + V3{(x0 + x1) * .5f, 2.72f, 1.37f}, c + V3{x1, 3, 1.35f}, k);
        }
        wall({c.x - 2.55f, c.z - .9f}, {c.x + 2.55f, c.z + .9f}, 0, 1.4f, false);
        lamps.push_back({c + V3{0, 2.8f, 2}, 10, 0xffa070, .75f});
        for (int i = 0; i < cartSlots; i++)
            spots.push_back({Kind::Cart, cartSlot(when.day, i), 0, 1.7f, i});
        spots.push_back({Kind::Person, c + V3{3.3f, 0, .6f}, PI, 2, Canela});
    }
    const int s = when.step;
    spots.push_back({Kind::Person, {-23, 0, 121}, PI * .5f, 2.6f, Roble});
    spots.push_back({Kind::Person, {36.6f, 0, 150}, PI * 1.5f, 2.8f, Rayo});
    // De noche, Candil espera junto al Árbol Anciano.
    if (s == stepOf(Stage::Forest) || s == stepOf(Stage::Shield))
        spots.push_back({Kind::Person, {-37.5f, 0, 197}, 0, 2.6f, Candil});
    if (s == stepOf(Stage::Beasts))
        for (int i = 0; i < beastCount; i++)
            spots.push_back({Kind::Beast, at(V{-46, 150} + fwd(i * TAU / 3) * 4.5f), 0, 2.7f, i});
    for (const auto& q : spots)
        if (q.kind == Kind::Person && q.walk.len2() == 0)
            post(q.p.flat(), .4f, 0, 1.8f);
}
} // namespace magos
