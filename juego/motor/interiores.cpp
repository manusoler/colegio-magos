#include "guardado.h"
#include "mundo.h"
namespace magos {
// Salas que se abren a lo largo del curso. Todas miran al norte: se entra por el sur.
namespace {
// Barandilla con su tope invisible para los pies.
void rail(World& w, Mesh& m, V a, V b, float y, Color c) {
    balustrade(m, at(a, y), at(b, y), c);
    const V lo{std::min(a.x, b.x) - .15f, std::min(a.z, b.z) - .15f}, hi{std::max(a.x, b.x) + .15f, std::max(a.z, b.z) + .15f};
    w.wall(lo, hi, y, y + 1.1f, false);
}
void exitDoor(Mesh& m, V3 p, float yaw, Color leaf, Color accent) {
    m.pose = Pose{p}.yaw(yaw);
    doorway(m, {}, 2.6f, 4, leaf, accent);
    m.pose = {};
}
void sign(Mesh& m, V3 p, float yaw, const char* text, float w) {
    m.pose = Pose{p}.yaw(yaw);
    m.roundBox({0, 0, .12f}, {w, .8f, .2f}, .15f, night, Mate, 1, true);
    m.label({0, 0, .25f}, text, .5f, w - .4f, 0xffe9a8);
    m.pose = {};
}
void candle(World& w, Mesh& m, V3 p) {
    m.rod(p, p + Y * .22f, .07f, .06f, cream, 6);
    m.ball(p + Y * .3f, {.05f, .09f, .05f}, 0xffe28a, 6, 4, Luz);
    w.glows.push_back({p + Y * .3f, .6f, flame});
}
} // namespace
void World::lobby() {
    inside = true;
    lo = {-12, -12};
    hi = {12, 12};
    ceiling = 18;
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 24, 24, 0x9a8cc6, Baldosa);
    room(m, lo, hi, 18, 0x8d83ba, 0x59407c);
    m.quad({-12, 18, -12}, {12, 18, -12}, {12, 18, 12}, {-12, 18, 12}, 0x33246c);
    // Balcón norte a cuatro metros y balcón sur a ocho.
    m.box({0, 3.8f, -9.5f}, {24, .4f, 5}, paleStone, Piedra);
    m.box({0, 7.8f, 9.5f}, {24, .4f, 5}, paleStone, Piedra);
    floors.push_back({{-12, -12}, {12, -7}, 4, 4, 3.4f});
    floors.push_back({{-12, 7}, {12, 12}, 8, 8, 7.4f});
    for (float x : {-11.f, 11.f}) {
        m.rod({x, 0, -7.4f}, {x, 3.7f, -7.4f}, .4f, .34f, paleStone, 9);
        m.rod({x, 0, 7.4f}, {x, 7.7f, 7.4f}, .45f, .36f, paleStone, 9);
        post({x, -7.4f}, .45f, 0, 3.4f);
        post({x, 7.4f}, .5f, 0, 7.4f);
    }
    // Las escaleras se deslizan: la primera por la izquierda y la segunda por la derecha.
    floors.push_back({{-1.5f, -7}, {1.5f, 5}, 4, 0, 0});
    movers.push_back({2, -7, -1.5f, 4, 0});
    floors.push_back({{-1.5f, -7}, {1.5f, 7}, 4, 8, 4});
    movers.push_back({3, 2, 7.5f, 4, .3f});
    rail(*this, m, {9.3f, -7.1f}, {11.8f, -7.1f}, 4, paleStone);
    rail(*this, m, {-11.8f, -7.1f}, {-9, -7.1f}, 4, paleStone);
    rail(*this, m, {-11.8f, 7.1f}, {.2f, 7.1f}, 8, paleStone);
    // Retratos por todas partes. Algunos parecen mirar.
    Random rnd{333};
    for (int i = 0; i < 26; i++) {
        const int side = i % 2;
        const float y = 5.6f + rnd.range(0, 9), z = -5.4f + rnd.range(0, 11.5f), w = rnd.range(.9f, 1.5f), h = w * rnd.range(1.1f, 1.4f);
        m.pose = Pose{{side ? 11.95f : -11.95f, y, z}}.yaw(side ? PI * .5f : PI * 1.5f);
        m.box({0, 0, .03f + .01f * (i % 5)}, {w + .25f, h + .25f, .1f}, gold, Oro);
        constexpr Color cloth[] = {0x2f5a6e, 0x6e2f5a, 0x3a4a8c, 0x5a6e2f, 0x7a4a2f};
        m.box({0, 0, .06f + .01f * (i % 5)}, {w, h, .1f}, cloth[i % 5]);
        m.ball({0, h * .06f, .13f + .01f * (i % 5)}, {w * .2f, w * .23f, .06f}, skins[rnd.pick(skinCount)], 9, 6);
        m.ball({0, -h * .34f, .12f + .01f * (i % 5)}, {w * .34f, h * .18f, .05f}, houses[rnd.pick(4)].main, 9, 5);
        for (float s : {-1.f, 1.f})
            m.ball({s * w * .08f, h * .09f, .19f + .01f * (i % 5)}, {.03f, .045f, .02f}, ink, 5, 3);
    }
    m.pose = {};
    // Doña Urraca, que habla.
    m.pose = Pose{{-11.9f, 2.3f, 6}}.yaw(PI * 1.5f);
    m.box({0, 0, .05f}, {2.1f, 2.7f, .14f}, gold, Oro);
    m.box({0, 0, .09f}, {1.8f, 2.4f, .14f}, 0x4a2c6e);
    m.pose = {};
    for (int i = 0; i < 3; i++)
        for (float s : {-1.f, 1.f})
            window(m, {s * 5.5f, 10.4f, -11.9f}, 0, 2, 5, i % 2 ? 0x7f9bff : 0xc78bff);
    window(m, {0, 9.8f, -11.9f}, 0, 2.8f, 6.4f, 0xffcf6b);
    // Un reloj de estrellas enorme entre los balcones.
    m.rod({0, 13.6f, 11.8f}, {0, 13.6f, 11.6f}, 2.2f, 2.2f, gold, 24, Oro);
    m.rod({0, 13.6f, 11.62f}, {0, 13.6f, 11.5f}, 1.9f, 1.9f, 0x1f1a55, 24);
    for (int i = 0; i < 12; i++) {
        const V d = fwd(i * TAU / 12) * 1.55f;
        m.ball({d.x, 13.6f - d.z, 11.46f}, {.12f, .12f, .05f}, i % 3 ? cream : gold, 7, 4, Luz);
    }
    // Puertas. Abajo: salón, patio y mazmorra. Arriba: biblioteca, sala común, torre y cuadro.
    exitDoor(m, {11.95f, 0, 0}, PI * .5f, 0x7a4632, flame);
    exitDoor(m, {0, 0, 11.95f}, PI, 0x7a4632, flame);
    exitDoor(m, {-11.95f, 0, 0}, PI * 1.5f, 0x2f7a5c, 0x7dffb0);
    exitDoor(m, {-11.95f, 4, -9.5f}, PI * 1.5f, 0x8a5436, flame);
    const int h = std::max(0, when.house);
    exitDoor(m, {11.95f, 4, -9.5f}, PI * .5f, houses[h].main, houses[h].light);
    exitDoor(m, {-11.95f, 8, 9.5f}, PI * 1.5f, 0x3a2f8a, spark);
    sign(m, {11.9f, 5.1f, 0}, PI * .5f, "Gran Salón", 3.4f);
    sign(m, {0, 5.1f, 11.9f}, PI, "Patio", 2.4f);
    sign(m, {-11.9f, 5.1f, 0}, PI * 1.5f, "Pociones", 3);
    sign(m, {-11.9f, 9.1f, -9.5f}, PI * 1.5f, "Biblioteca", 3.4f);
    sign(m, {11.9f, 9.1f, -9.5f}, PI * .5f, "Sala común", 3.6f);
    sign(m, {-11.9f, 13.1f, 9.5f}, PI * 1.5f, "Torre", 2.4f);
    // El cuadro que esconde el pasadizo.
    m.pose = Pose{{11.9f, 10, 9.5f}}.yaw(PI * .5f);
    m.box({0, 0, .05f}, {3, 3.8f, .2f}, gold, Oro);
    m.box({0, 0, .1f}, {2.6f, 3.4f, .2f}, 0x2a3f7a);
    m.ball({.5f, .9f, .2f}, {.45f, .45f, .05f}, 0xfff0c0, 14, 7, Luz);
    m.tri({-1.3f, -1.7f, .22f}, {1.3f, -1.7f, .22f}, {-.3f, .3f, .22f}, 0x4a5fae);
    m.tri({-.2f, -1.7f, .23f}, {1.3f, -1.7f, .23f}, {.7f, -.2f, .23f}, 0x5f74c4);
    m.pose = {};
    for (V3 p : {V3{-10.8f, 0, -5}, V3{10.8f, 0, -5}, V3{10.8f, 0, 5.4f}}) {
        m.rod(p, p + Y * 1.9f, .1f, .08f, gold, 7, Oro);
        candle(*this, m, p + Y * 1.9f);
        post(p.flat(), .25f, 0, 2.2f);
    }
    // Mesa de las varitas de Maese Sauce.
    table(m, {5.4f, 0, 8.6f}, 3.4f, 1.2f, 0x8a5436, 0x5744b8);
    wall({3.7f, 8}, {7.1f, 9.2f}, 0, 1.1f, false);
    for (int i = 0; i < wandCount; i++) {
        m.box({4.3f + i * 1.1f, 1.08f, 8.6f}, {.34f, .08f, .9f}, 0x3b2f66);
        m.rod({4.3f + i * 1.1f, 1.16f, 8.95f}, {4.3f + i * 1.1f, 1.16f, 8.25f}, .035f, .02f, wandTones[i], 6, Luz);
        glows.push_back({{4.3f + i * 1.1f, 1.2f, 8.5f}, .7f, wandTones[i]});
    }
    for (int i = 0; i < 16; i++)
        floating.push_back({-9 + 18 * fmodf(i * .618f, 1), 11 + 4 * fmodf(i * .37f, 1), -6 + i * .75f});
    lamps = {{{0, 5, 4}, 16, 0xffc06a, .8f}, {{0, 8, -8}, 15, 0xffb0e0, .75f}, {{0, 11.5f, 8}, 14, 0x9fc4ff, .8f}, {{-9, 3, 2}, 10, 0x8dffb8, .4f}};
    spots.push_back({Kind::Person, {5.4f, 0, 10}, 0, 3.1f, Sauce});
    post({5.4f, 10}, .4f, 0, 2.4f);
    spots.push_back({Kind::Person, {-11.2f, 0, 6}, PI * .5f, 2.8f, Portrait});
    spots.push_back({Kind::Door, {11, 0, 0}, PI * .5f, 2.3f, int(Place::Hall), {-10.6f, 0, -14}, PI * .5f});
    spots.push_back({Kind::Door, {0, 0, 11}, PI, 2.3f, int(Place::Courtyard), {-12.5f, 1.8f, -30.8f}, PI});
    spots.push_back({Kind::Door, {-11, 0, 0}, PI * 1.5f, 2.3f, int(Place::Dungeon), {4.6f, 0, 0}, PI * 1.5f});
    spots.push_back({Kind::Door, {-11, 4, -9.5f}, PI * 1.5f, 2.3f, int(Place::Library), {0, 0, 9.6f}, 0});
    spots.push_back({Kind::Door, {11, 4, -9.5f}, PI * .5f, 2.3f, int(Place::Common), {0, 0, 3.6f}, 0});
    spots.push_back({Kind::Door, {-11, 8, 9.5f}, PI * 1.5f, 2.3f, int(Place::Tower), {0, 0, 5.2f}, 0});
    spots.push_back({Kind::Door, {11, 8, 9.5f}, PI * .5f, 2.3f, int(Place::Passage), {0, 0, 14.4f}, 0});
}
void World::dungeon() {
    inside = true;
    lo = {-9, -7};
    hi = {9, 7};
    ceiling = 5.8f;
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 18, 14, 0x6c7a94, Piedra);
    room(m, lo, hi, 6, 0x6f86a0, 0x3a4a5c);
    m.quad({-9, 6, -7}, {9, 6, -7}, {9, 6, 7}, {-9, 6, 7}, 0x33405c, Piedra);
    for (int i = 0; i < 3; i++)
        arch(m, {0, 0, -5.f + i * 5}, 16.4f, 5.7f, .5f, 0x8496ae, Mate, 10);
    exitDoor(m, {8.95f, 0, 0}, PI * .5f, 0x7a4632, flame);
    for (float x : {-6.f, -2.2f, 2.2f, 6.f})
        shelf(m, {x, 0, -6.6f}, 0, 3.4f, 1.6f, unsigned(500 + x * 3));
    Random rnd{71};
    constexpr Color liquids[] = {0x7dffb0, 0xff93d8, 0x6ff5ff, 0xffc86b, 0xb79cff, 0xff7a6b};
    for (int i = 0; i < 22; i++)
        jar(m, {-7.4f + i * .7f, 1.65f, -6.5f + rnd.range(-.1f, .1f)}, rnd.range(.45f, .85f), liquids[rnd.pick(6)]);
    wall({-9, -7}, {9, -6.1f}, 0, 2.6f, false);
    // Caldero de la profesora y cuatro puestos.
    cauldron(m, {0, 0, -3.2f}, 1.05f, 0x7dffb0);
    post({0, -3.2f}, 1.1f, 0, 1.6f);
    glows.push_back({{0, 1.8f, -3.2f}, 2.6f, 0x6bffa8});
    for (int i = 0; i < 4; i++) {
        const V3 p{-6.2f + (i % 2) * 5.f, 0, i < 2 ? .8f : 4.2f};
        table(m, p, 2.4f, 1, 0x7a5a4c, 0x3f8f7a);
        wall({p.x - 1.2f, p.z - .5f}, {p.x + 1.2f, p.z + .5f}, 0, 1.1f, false);
        cauldron(m, p + V3{-.5f, 1, 0}, .42f, liquids[i]);
        glows.push_back({p + V3{-.5f, 1.7f, 0}, 1, liquids[i]});
        jar(m, p + V3{.6f, 1, .1f}, .5f, liquids[(i + 2) % 6]);
        candle(*this, m, p + V3{.95f, 1, -.2f});
        if (i == 1)
            continue;
        m.pose = Pose{p + V3{0, 0, 1}};
        m.reduced = true;
        Motion a;
        a.time = 3 + i;
        person(m, {i * 2 % skinCount, (i + 3) % hairCount, i + 1, i % 2, i}, a);
        m.reduced = false;
        m.pose = {};
        post(p.flat() + V{0, 1}, .4f, 0, 1.7f);
    }
    // Rincón de las pociones libres: un caldero viejo y seis tarros en la pared del sur.
    m.pose = Pose{{4.4f, 0, 6.7f}}.yaw(PI);
    m.box({0, 1.02f, .1f}, {7.6f, .1f, .8f}, wood, Madera);
    m.box({0, .5f, .1f}, {7.4f, 1, .6f}, darkWood, Madera);
    m.label({0, 2.85f, -.27f}, "SÍRVETE Y MEZCLA", .34f, 5, 0xffe9a8);
    for (int i = 0; i < 6; i++) {
        const float x = 3.1f - i * 1.24f;
        jar(m, {x, 1.07f, .05f}, .78f, brewShelf[i]);
        const Pose keep = m.pose;
        m.pose = keep.moved({x, 2.2f, -.05f}).scaled(.8f);
        ingredientModel(m, i, 0);
        m.pose = keep;
        m.label({x, .7f, .42f}, brewShelfNames[i], .22f, 1.1f, cream);
        spots.push_back({Kind::Shelf, {4.4f - x, 0, 5.8f}, 0, 1.25f, i});
    }
    m.pose = {};
    wall({.6f, 6.2f}, {8.2f, 7}, 0, 1.5f, false);
    post(oldPot.flat(), .95f, 0, 1.4f);
    spots.push_back({Kind::Cauldron, oldPot, 0, 2, 0});
    for (int i = 0; i < 7; i++) {
        const V3 p{-8.4f + i * 2.6f, 5.2f, 6.6f};
        m.rod(p, p - Y * rnd.range(.6f, 1.3f), .03f, .16f, i % 2 ? 0x4f9a68 : 0xa86bb8, 5);
    }
    lamps = {{{0, 3, -3}, 11, 0x8dffb8, .95f}, {{-5, 3.6f, 3}, 11, 0xffc070, .7f}, {{6, 3.6f, 1}, 10, 0xffb060, .7f}};
    spots.push_back({Kind::Person, {1.9f, 0, -4.4f}, PI * .9f, 3, Zarza});
    post({1.9f, -4.4f}, .45f, 0, 2.4f);
    spots.push_back({Kind::Door, {8, 0, 0}, PI * .5f, 2.3f, int(Place::Lobby), {-9.4f, 0, 0}, PI * .5f});
}
void World::library() {
    inside = true;
    lo = {-12, -14.5f};
    hi = {12, 14.5f};
    ceiling = 8.6f;
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 24, 29, 0x8a5a4c, Madera);
    room(m, lo, hi, 9, 0x9a86b4, 0x5a3b4c);
    m.quad({-12, 9, -14.5f}, {12, 9, -14.5f}, {12, 9, 14.5f}, {-12, 9, 14.5f}, 0x3f2f6a, Madera);
    for (int i = 0; i < 7; i++)
        m.box({0, 8.7f, -12.f + i * 4}, {24, .5f, .4f}, darkWood, Madera);
    m.box({0, .012f, 0}, {2.8f, .03f, 25}, 0x2f7a8a);
    exitDoor(m, {0, 0, 14.45f}, PI, 0x8a5436, flame);
    for (int j = 0; j < 4; j++)
        for (float s : {-1.f, 1.f}) {
            const float z = -9 + j * 5.f;
            Mesh& k = scene.piece({s * 6, z}, 6);
            shelf(k, {s * 6, 0, z + .35f}, 0, 6.6f, 3.6f, unsigned(600 + j * 9 + s));
            shelf(k, {s * 6, 0, z - .35f}, PI, 6.6f, 3.6f, unsigned(700 + j * 9 + s));
            wall({s * 6 - 3.4f, z - .7f}, {s * 6 + 3.4f, z + .7f}, 0, 3.7f);
        }
    for (float s : {-1.f, 1.f})
        for (int i = 0; i < 3; i++)
            window(m, {s * 11.9f, 4.2f, -8.f + i * 8}, s > 0 ? PI * .5f : PI * 1.5f, 1.8f, 3.4f, i % 2 ? 0xffd08a : 0x9fb8ff);
    window(m, {0, 3.6f, -14.4f}, 0, 3.4f, 4.6f, 0xc78bff);
    // Atril del libro que susurra.
    m.rod({0, 0, -11.4f}, {0, 1.1f, -11.4f}, .5f, .3f, wood, 8, Madera);
    m.pose = Pose{{0, 1.25f, -11.4f}}.pitch(.5f);
    m.box({-.36f, 0, 0}, {.7f, .1f, .95f}, cream);
    m.box({.36f, 0, 0}, {.7f, .1f, .95f}, 0xfff8e6);
    m.box({0, -.06f, 0}, {1.55f, .06f, 1.05f}, 0x6e2f8a);
    m.pose = {};
    post({0, -11.4f}, .6f, 0, 1.6f);
    glows.push_back({{0, 1.6f, -11.3f}, 2, 0xb48cff});
    table(m, {8.6f, 0, 11.6f}, 3.4f, 1.3f, 0x8a5436, 0x2f7a8a);
    wall({6.9f, 10.9f}, {10.3f, 12.3f}, 0, 1.1f, false);
    candle(*this, m, {7.4f, 1, 11.6f});
    for (int i = 0; i < 5; i++)
        m.box({9.4f, 1.06f + i * .13f, 11.6f}, {.7f, .12f, .5f}, houses[i % 4].main);
    for (int i = 0; i < 12; i++)
        floating.push_back({-9 + 18 * fmodf(i * .618f, 1), 6 + fmodf(i * .43f, 1), -11 + i * 2.f});
    lamps = {{{0, 5, -10}, 13, 0xc79cff, .8f}, {{0, 5.6f, 0}, 14, 0xffc070, .85f}, {{6, 5, 10}, 12, 0xffb060, .8f}, {{-7, 5, 8}, 11, 0xffb060, .6f}};
    spots.push_back({Kind::Person, {8.4f, 0, 13}, 0, 3, Tomo});
    post({8.4f, 13}, .45f, 0, 2.4f);
    if (when.step >= stepOf(Stage::Pixies))
        spots.push_back({Kind::Person, {-9.4f, 0, 11.4f}, PI * .8f, 2.6f, Ghost});
    if (when.step == stepOf(Stage::Pixies))
        for (int i = 0; i < pixieCount; i++)
            spots.push_back({Kind::Pixie, {-9.f + 3.6f * i, 0, i % 2 ? -6.5f : 3.6f}, 0, 2.7f, i});
    spots.push_back({Kind::Book, {0, 0, -11.2f}, 0, 2.4f, 0});
    spots.push_back({Kind::Door, {0, 0, 13.5f}, PI, 2.3f, int(Place::Lobby), {-9.4f, 4, -9.5f}, PI * .5f});
}
void World::common() {
    inside = true;
    lo = {-9, -8};
    hi = {9, 8};
    ceiling = 5.8f;
    const int h = std::max(0, when.house);
    const auto& k = houses[h];
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 18, 16, 0x9c6a52, Madera);
    room(m, lo, hi, 6, blend(k.main, 0xb0a4d0, .62f), blend(k.dark, 0x3a2a4c, .4f));
    m.quad({-9, 6, -8}, {9, 6, -8}, {9, 6, 8}, {-9, 6, 8}, blend(k.dark, 0x2a1f55, .5f), Madera);
    for (int i = 0; i < 4; i++)
        m.box({0, 5.8f, -6.f + i * 4}, {18, .45f, .4f}, darkWood, Madera);
    m.rod({0, 0, -1.6f}, {0, .04f, -1.6f}, 3.6f, 3.6f, k.dark, 28);
    m.rod({0, .03f, -1.6f}, {0, .05f, -1.6f}, 3.2f, 3.2f, k.main, 28);
    fireplace(m, {0, 0, -7.7f}, 0);
    glows.push_back({{0, .9f, -7}, 2.4f, 0xff9a40});
    wall({-1.9f, -8}, {1.9f, -6.6f}, 0, 6, false);
    m.pose = Pose{{0, 4.3f, -7.1f}};
    m.rod({0, 0, 0}, {0, 0, .1f}, .95f, .95f, gold, 20, Oro);
    m.rod({0, 0, .08f}, {0, 0, .14f}, .84f, .84f, k.dark, 20);
    emblem3(m, {0, 0, .16f}, .62f, h);
    m.pose = {};
    for (float s : {-1.f, 1.f}) {
        banner(m, {s * 3.6f, 5.3f, -7.85f}, 1.5f, 2.6f, h);
        sofa(m, {s * 3, 0, -2.2f}, s * -PI * .5f, 2.4f, tint(k.main, .85f));
        wall({s * 3 - .6f, -3.5f}, {s * 3 + .6f, -.9f}, 0, 1.2f, false);
        shelf(m, {s * 6.6f, 0, -7.5f}, 0, 3.2f, 3.6f, unsigned(800 + h + s));
        wall({s * 6.6f - 1.7f, -8}, {s * 6.6f + 1.7f, -7.1f}, 0, 3.7f, false);
        window(m, {s * 8.9f, 2, -4.2f}, s > 0 ? PI * .5f : PI * 1.5f, 1.6f, 2.8f, k.light);
    }
    // Rincón propio de cada casa.
    if (h == 0)
        for (int i = 0; i < 3; i++)
            crystal(m, {-8.2f + i * .5f, 0, -1.6f + i * .4f}, 1.2f + .4f * i, 0xff8d7a);
    else if (h == 1) {
        m.rod({-7.8f, 0, -1}, {-7.8f, 1.4f, -1}, .1f, .1f, gold, 6, Oro);
        m.rod({-7.8f, 1.4f, -1}, {-7, 2.2f, -1.6f}, .16f, .26f, 0x4b6fe0, 9, Pintura);
    } else if (h == 2)
        for (int i = 0; i < 4; i++)
            m.box({-8, .3f + .55f * i, -1.2f}, {.9f - .15f * i, .5f, .9f - .15f * i}, i % 2 ? gold : 0xb5651f, Madera);
    else
        tree(m, {-7.8f, 0, -1.2f}, 3.6f, 3);
    post({-7.8f, -1.2f}, .6f, 0, 2.4f);
    for (int i = 0; i < 2; i++) {
        bed(m, {-7.6f, 0, 2.6f + i * 2.9f}, -PI * .5f, k.main);
        wall({-9, 1.6f + i * 2.9f}, {-6, 3.6f + i * 2.9f}, 0, 1.1f, false);
    }
    // Armario con espejo.
    m.box({8.3f, 1.6f, 3}, {1.1f, 3.2f, 2.4f}, wood, Madera);
    m.box({7.7f, 1.7f, 3}, {.1f, 2.6f, 1.5f}, 0xbfe6ff, Cromo);
    m.ball({7.7f, 3.4f, 3}, {.2f, .3f, .3f}, gold, 8, 5, Oro);
    wall({7.6f, 1.7f}, {9, 4.3f}, 0, 3.2f, false);
    exitDoor(m, {0, 0, 7.95f}, PI, k.main, k.light);
    m.pose = Pose{{-3.6f, 0, 7.95f}}.yaw(PI);
    doorway(m, {}, 1.7f, 3.2f, 0x5744b8, spark);
    m.label({0, 3.75f, .25f}, "TU CUARTO", .3f, 1.8f, 0xffe9a8);
    m.pose = {};
    spots.push_back({Kind::Door, {-3.6f, 0, 7.1f}, PI, 1.8f, int(Place::Room), {0, 0, 1.2f}, 0});
    m.pose = Pose{{5, 2.6f, 7.9f}}.yaw(PI);
    m.box({0, 0, .06f}, {2, 1.6f, .12f}, gold, Oro);
    m.box({0, 0, .1f}, {1.7f, 1.3f, .12f}, 0x3f7f9c);
    for (int i = 0; i < 4; i++)
        m.ball({-.5f + i * .33f, -.1f + .2f * (i % 2), .18f}, {.13f, .13f, .03f}, houses[i].main, 9, 5, Luz);
    m.pose = {};
    candle(*this, m, {-1.4f, 2.66f, -7.2f});
    candle(*this, m, {1.4f, 2.66f, -7.2f});
    lamps = {{{0, 2.2f, -5.6f}, 11, 0xff9a40, 1}, {{-5, 4.4f, 3.6f}, 10, k.light, .55f}, {{5, 4.4f, 3}, 10, 0xffc070, .6f}};
    spots.push_back({Kind::Bed, {-5.4f, 0, 2.6f}, PI * 1.5f, 1.9f, 0});
    spots.push_back({Kind::Wardrobe, {7, 0, 3}, PI * .5f, 2.2f, 0});
    spots.push_back({Kind::Frame, {5, 0, 7.2f}, PI, 1.9f, 0});
    spots.push_back({Kind::Door, {0, 0, 7.1f}, PI, 2.2f, int(Place::Lobby), {9.4f, 4, -9.5f}, PI * 1.5f});
}
void World::observatory() {
    inside = true;
    lo = {-9, -9};
    hi = {9, 9};
    ceiling = 14;
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 19, 19, 0x7c70b0, Baldosa);
    // Sala redonda abierta al cielo.
    constexpr int n = 16;
    for (int i = 0; i < n; i++) {
        const V a = fwd(i * TAU / n) * 9, b = fwd((i + 1) * TAU / n) * 9;
        m.quad(at(b), at(a), at(a, 5), at(b, 5), 0x8d83ba, Piedra);
        m.rod(at(a), at(a, 6), .4f, .34f, paleStone, 8);
        m.rod(at(a, 5), at(b, 5), .3f, .3f, gold, 6, Oro);
        const V mid = (a + b) * .5f;
        if (i % 2 == 0)
            solids.push_back({mid * 1.08f, {1.9f, 1.9f}, 0, 6, true, false});
        else
            solids.push_back({mid * 1.08f, {1.9f, 1.9f}, 0, 6, true, false});
        if (i % 2 && i != 7 && i != 8)
            window(m, at(mid * .985f, 1.6f), mid.dir() + PI, 1.6f, 2.8f, i % 4 == 1 ? 0x7f9bff : 0xffcf6b);
        m.rod(at(a, 6), at(a * .55f, 10.5f), .16f, .12f, 0x7a63b5, 6, Mate, false);
    }
    for (int i = 0; i < 20; i++) {
        const V a = fwd(i * TAU / 20) * 4.95f, b = fwd((i + 1) * TAU / 20) * 4.95f;
        m.rod(at(a, 10.5f), at(b, 10.5f), .16f, .16f, gold, 6, Oro, false);
    }
    // Mapa del cielo en el suelo, con los tres huecos del corazón del castillo.
    m.rod({0, 0, 0}, {0, .04f, 0}, 5, 5, 0x2a2468, 30);
    for (int i = 0; i < 12; i++) {
        const V d = fwd(i * TAU / 12) * 4.4f;
        m.rod(at(d, .03f), at(d, .06f), i % 3 ? .1f : .22f, i % 3 ? .1f : .22f, i % 3 ? cream : gold, 8, Luz);
        if (i % 3 == 0)
            m.rod(at(d, .05f), at(d * .2f, .05f), .03f, .03f, lilac, 4, Luz);
    }
    m.cylinder({0, .5f, -4.6f}, .9f, 1, deepStone, 10, Piedra);
    m.cylinder({0, 1.02f, -4.6f}, 1, .1f, gold, 10, Oro);
    post({0, -4.6f}, 1, 0, 1.4f);
    const bool lit = when.step >= stepOf(Stage::Cup);
    crystal(m, {0, 1.1f, -4.6f}, 1.7f, lit ? 0xffd76b : 0x5a4a94);
    if (lit)
        glows.push_back({{0, 2, -4.6f}, 3.4f, 0xffb648});
    // Telescopio.
    m.rod({5.4f, 0, 1.6f}, {5.4f, 1.6f, 1.6f}, .14f, .1f, gold, 7, Oro);
    m.rod({5, 1.3f, 1.8f}, {6.3f, 2.8f, .9f}, .2f, .34f, 0x4b6fe0, 10, Pintura);
    m.rod({6.25f, 2.75f, .95f}, {6.4f, 2.9f, .85f}, .38f, .38f, gold, 10, Oro);
    post({5.5f, 1.5f}, .7f, 0, 2.4f);
    exitDoor(m, {0, 0, 8.75f}, PI, 0x3a2f8a, spark);
    lamps = {{{0, 5, -4}, 14, Color(lit ? 0xffc86b : 0x9f8cff), .95f}, {{0, 5, 5}, 13, 0x8fb4ff, .7f}};
    spots.push_back({Kind::Person, {0, 0, -1.2f}, PI, 3.8f, Guardian});
    post({0, -1.2f}, 1.3f, 0, 3.4f);
    spots.push_back({Kind::Scope, {5, 0, 2.4f}, 0, 2.2f, 0});
    spots.push_back({Kind::Door, {0, 0, 7.6f}, PI, 2, int(Place::Lobby), {-9.4f, 8, 9.5f}, PI * .5f});
}
void World::passage() {
    inside = true;
    lo = {-6, -20};
    hi = {6, 20};
    ceiling = 8.6f;
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 12, 40, 0x6a5f96, Piedra);
    room(m, lo, hi, 9, 0x6f649c, 0x3b2f5c);
    m.quad({-6, 9, -20}, {6, 9, -20}, {6, 9, 20}, {-6, 9, 20}, 0x2a2154, Piedra);
    for (int i = 0; i < 6; i++)
        arch(m, {0, 0, 17.f - i * 7}, 10.6f, 8.6f, .5f, 0x8a7fb8, Mate, 9);
    // Un escalón de tres metros corta el paso: hay que levitar los bloques.
    m.box({0, 1.5f, -11.4f}, {12, 3, 17.2f}, 0x857ab2, Piedra, .8f, false);
    floor({-6, -20}, {6, -2.8f}, 3, 3);
    m.box({0, 3.02f, -11.5f}, {2.6f, .04f, 17}, 0x5b2f8c);
    Random rnd{19};
    for (int i = 0; i < 14; i++) {
        const float z = -18 + i * 2.8f, s = i % 2 ? 1.f : -1.f;
        const V3 p{s * 5.4f, z < -2.8f ? 3.f : 0.f, z};
        const Color c = i % 3 ? (i % 3 == 1 ? spark : 0xff93d8) : 0xb48cff;
        crystal(m, p, rnd.range(.8f, 1.9f), c);
        glows.push_back({p + Y * .8f, 1.5f, c});
        post(p.flat(), .35f, p.y, p.y + 1.4f);
    }
    for (float s : {-1.f, 1.f})
        for (int i = 0; i < 3; i++)
            m.box({s * 5.7f, 4.6f, 12.f - i * 4}, {.3f, .9f, .5f}, 0x3c3066);
    exitDoor(m, {0, 0, 19.95f}, PI, 0x7a4632, flame);
    lamps = {{{0, 5, 14}, 13, 0x9f8cff, .8f}, {{0, 5, 3}, 13, 0x6fd8ff, .8f}, {{0, 7, -9}, 13, 0xff9fd8, .75f}, {{0, 6.4f, -16}, 11, 0xffc86b, .9f}};
    for (int i = 0; i < blockCount; i++)
        spots.push_back({Kind::Block, {-3.6f + i * 3.6f, 0, 7.4f + (i % 2) * 1.6f}, 0, 2.7f, i});
    spots.push_back({Kind::Chest, {0, 3, -17.6f}, PI, 2.4f, 0});
    post({0, -17.8f}, .8f, 3, 4.2f);
    spots.push_back({Kind::Door, {0, 0, 19}, PI, 2.2f, int(Place::Lobby), {9.4f, 8, 9.5f}, PI * 1.5f});
}
// La habitación propia. Los muebles los dibuja el juego según lo que se haya elegido.
void World::room_() {
    inside = true;
    lo = {-5, -4.5f};
    hi = {5, 4.5f};
    ceiling = 5;
    const auto& k = houses[std::max(0, when.house)];
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 10, 9, 0xa8744f, Madera);
    room(m, lo, hi, 5.2f, blend(k.main, 0xb8acd8, .72f), blend(k.dark, 0x3a2a4c, .4f));
    m.quad({-5, 5.2f, -4.5f}, {5, 5.2f, -4.5f}, {5, 5.2f, 4.5f}, {-5, 5.2f, 4.5f}, blend(k.dark, 0x2a1f55, .5f), Madera);
    for (float z : {-2.2f, 2.2f})
        m.box({0, 5, z}, {10, .4f, .35f}, darkWood, Madera);
    window(m, {4.9f, 1.5f, -.2f}, PI * .5f, 1.6f, 2.4f, 0xbfd8ff);
    glows.push_back({{4.6f, 2.8f, -.2f}, 1.6f, 0x9fc4ff});
    // Estantería de trofeos.
    m.box({-4.65f, 1.65f, .6f}, {.6f, 3.3f, .1f}, darkWood, Madera);
    m.box({-4.94f, 1.65f, .6f}, {.08f, 3.3f, 2.5f}, wood, Madera);
    for (float s : {-1.25f, 1.25f})
        m.box({-4.65f, 1.65f, .6f + s}, {.6f, 3.3f, .1f}, darkWood, Madera);
    for (float y : {.35f, 1.08f, 1.78f, 2.48f, 3.3f})
        m.box({-4.65f, y, .6f}, {.6f, .1f, 2.6f}, wood, Madera);
    wall({-5, -.7f}, {-4.3f, 1.9f}, 0, 3.4f, false);
    wall({-4.7f, -4.5f}, {-2.6f, -.9f}, 0, 1.1f, false);
    wall({2.6f, -4.5f}, {4.7f, -2}, 0, 1.6f, false);
    post(decorPlaces[4].flat(), .45f, 0, 1.6f);
    post(decorPlaces[5].flat(), .45f, 0, 1.6f);
    exitDoor(m, {0, 0, 4.45f}, PI, k.main, k.light);
    lamps = {{{0, 3.6f, 0}, 10, 0xffd08a, .9f}, {{4, 1.8f, 2.4f}, 7, 0xffb04a, .7f}};
    constexpr float reaches[] = {1.95f, 1.2f, 2, 1.5f, 1.7f, 1.7f};
    for (int i = 0; i < decorSlots; i++)
        spots.push_back({Kind::Slot, decorPlaces[i], 0, reaches[i], i});
    spots.push_back({Kind::Trophies, shelfPlace, 0, 1.7f, 0});
    spots.push_back({Kind::Door, {0, 0, 3.7f}, PI, 1.7f, int(Place::Common), {-3.4f, 0, 5.8f}, 0});
}
void World::greenhouse() {
    inside = true;
    lo = {-10, -7};
    hi = {10, 7};
    ceiling = 7;
    Mesh& m = scene.piece();
    m.ground({0, 0, 0}, 20, 14, 0x8a9a6e, Piedra);
    const V3 corners[] = {{-10, 0, -7}, {10, 0, -7}, {10, 0, 7}, {-10, 0, 7}, {-10, 0, -7}};
    for (int i = 0; i < 4; i++) {
        const V3 a = corners[i], b = corners[i + 1];
        m.quad(a, b, b + Y * 1.2f, a + Y * 1.2f, paleStone, Piedra);
        m.quad(a + Y * 1.2f, b + Y * 1.2f, b + Y * 4.6f, a + Y * 4.6f, 0xa8e8dc, Cristal);
        const int n = i % 2 ? 7 : 10;
        for (int k = 0; k <= n; k++) {
            const V3 p = mix(a, b, float(k) / n);
            m.rod(p + Y * 1.2f, p + Y * 4.6f, .08f, .08f, cream, 5);
        }
        m.rod(a + Y * 4.6f, b + Y * 4.6f, .14f, .14f, cream, 5);
        m.rod(a + Y * 1.2f, b + Y * 1.2f, .12f, .12f, cream, 5);
    }
    for (int k = 0; k <= 10; k++)
        for (float s : {-1.f, 1.f})
            m.rod({-10.f + 2 * k, 4.6f, s * 7}, {-10.f + 2 * k, 7.4f, 0}, .08f, .08f, cream, 5);
    m.rod({-10, 7.4f, 0}, {10, 7.4f, 0}, .16f, .16f, gold, 6, Oro);
    Random rnd{88};
    for (float s : {-1.f, 1.f}) {
        m.box({s * 6.6f, .4f, 1}, {4.4f, .8f, 1.6f}, wood, Madera);
        m.box({s * 6.6f, .82f, 1}, {4, .06f, 1.3f}, 0x5a3b2c);
        wall({s * 6.6f - 2.2f, .2f}, {s * 6.6f + 2.2f, 1.8f}, 0, 1.4f, false);
        for (int i = 0; i < 7; i++) {
            const V3 p{s * 6.6f - 1.7f + i * .56f, .84f, 1 + rnd.range(-.35f, .35f)};
            m.ball(p + Y * .25f, {.24f, .3f, .24f}, i % 2 ? 0x57c078 : 0x3fa86a, 7, 4);
            m.ball(p + Y * .62f, {.15f, .13f, .15f}, i % 3 ? 0xff93d8 : gold, 7, 4);
        }
        tree(m, {s * 8.6f, 0, -5.6f}, 4.4f, s > 0 ? 2 : 3);
        post({s * 8.6f, -5.6f}, .4f, 0, 3);
        for (int i = 0; i < 4; i++)
            mushroom(m, {s * (5.2f + i * .8f), 0, 5.8f}, .5f + .2f * (i % 3), i % 2 ? spark : 0xff93d8);
    }
    exitDoor(m, {0, 0, 6.95f}, PI, 0x3c8f7f, flame);
    lamps = {{{0, 5, -3}, 14, 0xfff0c0, .95f}, {{-6, 4.6f, 3}, 11, 0xffe0b0, .8f}, {{6, 4.6f, 3}, 11, 0xc8ffe0, .8f}};
    // Las cuatro plantas cantoras las dibuja el juego.
    for (int i = 0; i < 4; i++) {
        m.cylinder({-3.3f + i * 2.2f, .35f, -4.6f}, .55f, .7f, 0xb5653f, 10);
        post({-3.3f + i * 2.2f, -4.6f}, .6f, 0, 2);
    }
    for (int i = 0; i < berryCount; i++) {
        m.cylinder(berryPlaces[i] + Y * .4f, .5f, .8f, 0x8a5fb0, 10);
        post(berryPlaces[i].flat(), .55f, 0, 1.5f);
        spots.push_back({Kind::Berry, berryPlaces[i], 0, 1.7f, i});
    }
    spots.push_back({Kind::Plants, {0, 0, -3.4f}, 0, 2, 0});
    spots.push_back({Kind::Person, {4.4f, 0, -2.4f}, PI * 1.2f, 2.4f, Pilar});
    post({4.4f, -2.4f}, .4f, 0, 2.2f);
    spots.push_back({Kind::Door, {0, 0, 6}, PI, 2.2f, int(Place::Courtyard), {27, 0, 38.8f}, 0});
}
} // namespace magos
