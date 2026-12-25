#pragma once
#include "malla.h"
namespace magos {
constexpr int houseCount = 4;
struct House {
    const char *name, *value, *motto;
    Color main, dark, light;
};
// El orden es parte del guardado.
constexpr House houses[houseCount] = {
    {"Dragón", "Valentía", "Primero el paso, luego el miedo.", 0xd9304c, 0x7d1535, 0xff8d7a},
    {"Búho", "Saber", "Toda pregunta es una puerta.", 0x3b72ee, 0x1c3490, 0x8fc4ff},
    {"Zorro", "Ingenio", "Siempre hay otro camino.", 0xff8a1c, 0xa8480f, 0xffc56b},
    {"Ciervo", "Amistad", "Nadie se queda atrás.", 0x18a877, 0x0c5a4d, 0x86ecb8}};
constexpr Color gold = 0xffc531, night = 0x1b1440, plum = 0x4a2c8f, lilac = 0xb79cff, cream = 0xfff3d9,
                flame = 0xffb648, spark = 0x6ff5ff, wood = 0x8a5436, darkWood = 0x5c3530, stone = 0xa79fc4,
                paleStone = 0xc6bfdc, deepStone = 0x766d9c, slate = 0x45408a, teal = 0x25c4b4;

constexpr int skinCount = 6, hairCount = 6, toneCount = 8, extraCount = 4;
constexpr Color skins[skinCount] = {0xffd9b8, 0xffbf8c, 0xe39a63, 0xb8713f, 0x8a4f30, 0x5f3524};
constexpr Color tones[toneCount] = {0x2b1c26, 0x5a3220, 0xa8602c, 0xf0bb45, 0xd9482b, 0xe9e4f2, 0x2f7de0, 0xe85aa8};
constexpr const char* hairNames[hairCount] = {"Corto", "Rizos", "Melena", "Coleta", "Moños", "Puntas"};
constexpr const char* extraNames[extraCount] = {"Nada", "Gafas", "Sombrero", "Las dos"};
// Las siete primeras capas se ganan con cromos; el resto se compra en el carrito.
constexpr int cardCapes = 7, capeCount = 10, hatCount = 8, broomCount = 7, wandCount = 3;
constexpr Color capes[capeCount] = {0x2e2466, 0x7a2348, 0x1f5f6e, 0x3d6b2e, 0x8a5a1c, 0x3a3a48, 0xd8d2ee, 0xe0569a, 0x3fbf9a, 0xf0a020};
constexpr const char* capeNames[capeCount] = {"Noche", "Granate", "Laguna", "Bosque", "Ámbar", "Carbón", "Luna", "Chicle", "Menta", "Sol"};
constexpr const char* hatNames[hatCount] = {"De siempre", "Gorro de lana", "Corona de flores", "Birrete", "Corona de estrellas", "Orejas de gato", "Chistera", "Calabaza"};
constexpr const char* broomNames[broomCount] = {"Escoba escolar", "Cometa roja", "Brisa azul", "Rama viva", "Estela dorada", "Regaliz", "Nube de azúcar"};
constexpr Color broomTones[broomCount] = {0xc98d53, 0xd9304c, 0x3fa7ee, 0x3f9f5c, 0xffc531, 0x4a2038, 0xff9ad8};
constexpr int petCount = 5;
constexpr const char* petNames[petCount] = {"Sin mascota", "Bigotes", "Hipito", "Rana tenor", "Pelusín"};
constexpr const char* wandNames[wandCount] = {"Pluma de fénix", "Polvo de estrella", "Escarcha de luna"};
constexpr Color wandTones[wandCount] = {0xffb04a, 0xffe28a, 0x8fd8ff};
struct Look {
    int skin = 1, hair = 0, tone = 1, extra = 0;
    int house = -1; // Sin casa, la bufanda es violeta.
    // Profesorado: más alto, con túnica de otro color y barba opcional.
    bool adult = false;
    Color robe = 0x2e2466;
    int beard = 0;
    int cape = 0, hat = 0, broom = 0; // Ropa y escoba que se ganan con cromos.
    float head = 1;                   // Tamaño de la cabeza y color de la piel tras una poción.
    Color paint = 0;
};
struct Motion {
    float phase = 0, run = 0, time = 0;
    float air = 0;   // En el aire: brazos arriba.
    float sit = 0;   // Con las piernas dobladas.
    float cast = 0;  // Brazo de la varita extendido.
    float wave = 0;  // Saludo con la mano izquierda.
    bool talk = false, wand = false, lit = false, broom = false;
};
void person(Mesh& m, const Look& look, const Motion& a);
// Punta de la varita respecto a los pies, con el brazo extendido.
constexpr V3 wandTip{.36f, 1.33f, -1.16f};
// El Farol: una lámpara antigua con cara que propone la casa.
void lantern(Mesh& m, float time, Color glow, bool talk);
void broomstick(Mesh& m, Color c);
void boat(Mesh& m, float time);
// Criaturas: pelusa, zorrillo de musgo y erizo de cristal.
void beast(Mesh& m, int kind, float time, float run);
void pixie(Mesh& m, float time);
void golem(Mesh& m, float time, float awake);
void singingPlant(Mesh& m, int kind, float time, float sing);
void chest(Mesh& m, float open);
void pet(Mesh& m, int kind, float time, float run);
void ghost(Mesh& m, float time, bool talk);
// Objetos de los encargos: tarta, sombrero, calcetín, semilla, huella y gato.
void trinket(Mesh& m, int kind, int n, float time);
// Sombreros del carrito, ingredientes, lechuza, género y cosas de los retos.
void shopHat(Mesh& m, int hat);
void ingredientModel(Mesh& m, int kind, float time);
void owl(Mesh& m, float time, float flight, bool letter);
void treat(Mesh& m, int kind, float time);
void dareProp(Mesh& m, int dare);
void decorModel(Mesh& m, int slot, int kind, int house, float time);
void star(Mesh& m, float r, Color c, Material mat = Oro);
void card(Mesh& m, Color c, float size);

// Un emblema en el cuadrado de -1 a 1, con «y» hacia arriba, dibujado con triángulos.
template <class F> void emblem(int house, F tri) {
    constexpr Color ink = 0x1b1440;
    auto quad = [&](V a, V b, V c, V d, Color k) {
        tri(a, b, c, k);
        tri(a, c, d, k);
    };
    auto disk = [&](float x, float y, float rx, float ry, Color k, int n = 14) {
        for (int i = 0; i < n; i++) {
            float a = TAU * i / n, b = TAU * (i + 1) / n;
            tri(V{x, y}, V{x + rx * cosf(a), y + ry * sinf(a)}, V{x + rx * cosf(b), y + ry * sinf(b)}, k);
        }
    };
    auto line = [&](V a, V b, float w, Color k) {
        V s = (b - a).unit().right() * w;
        quad(a - s, b - s * .55f, b + s * .55f, a + s, k);
    };
    for (float s : {-1.f, 1.f}) {
        auto p = [&](float x, float y) { return V{x * s, y}; };
        if (house == 0) {
            tri(p(.30f, .40f), p(.86f, .98f), p(.60f, .22f), cream);
            tri(p(.58f, .22f), p(1, .10f), p(.56f, -.12f), 0xffa257);
            quad(p(0, .62f), p(.34f, .48f), p(.62f, .10f), p(.44f, -.34f), 0xffd257);
            quad(p(0, .62f), p(.44f, -.34f), p(.36f, -.80f), p(0, -.92f), 0xffb63a);
            tri(p(0, .62f), p(.13f, .30f), p(0, .02f), 0xff7a3a);
            tri(p(.13f, .14f), p(.46f, .30f), p(.38f, .02f), ink);
            disk(.17f * s, -.62f, .07f, .05f, ink, 8);
        } else if (house == 1) {
            tri(p(.12f, .62f), p(.72f, .98f), p(.70f, .34f), cream);
            disk(.30f * s, -.24f, .46f, .66f, 0xbcd9ff);
            disk(.36f * s, .28f, .43f, .43f, cream, 18);
            disk(.34f * s, .28f, .28f, .28f, gold, 16);
            disk(.32f * s, .28f, .15f, .15f, ink, 12);
            tri(p(0, .20f), p(.13f, .04f), p(0, -.24f), 0xff8a1c);
            for (int i = 0; i < 2; i++)
                tri(p(.10f + .24f * i, -.40f), p(.34f + .20f * i, -.40f), p(.22f + .22f * i, -.60f), 0x5c86e0);
        } else if (house == 2) {
            tri(p(.24f, .42f), p(.74f, 1), p(.90f, .20f), cream);
            tri(p(.42f, .42f), p(.70f, .76f), p(.76f, .28f), ink);
            quad(p(0, .42f), p(.40f, .46f), p(.92f, .10f), p(0, -.90f), 0xffe0a3);
            tri(p(0, .42f), p(.40f, .46f), p(0, -.74f), 0xff9a3a);
            tri(p(.16f, .06f), p(.50f, .16f), p(.38f, -.06f), ink);
            disk(0, -.80f, .15f, .12f, ink, 10);
        } else {
            line(p(.12f, .30f), p(.44f, .66f), .055f, cream);
            line(p(.44f, .66f), p(.36f, 1), .045f, cream);
            line(p(.40f, .60f), p(.86f, .92f), .045f, cream);
            line(p(.62f, .76f), p(.66f, 1), .035f, cream);
            tri(p(.24f, .24f), p(.84f, .26f), p(.32f, -.02f), 0xe0a566);
            quad(p(0, .36f), p(.30f, .28f), p(.30f, -.12f), p(0, -.30f), 0xf0bd7c);
            quad(p(0, -.20f), p(.30f, -.12f), p(.17f, -.82f), p(0, -.92f), 0xffdfae);
            disk(.19f * s, .03f, .07f, .09f, ink, 10);
            disk(0, -.78f, .12f, .09f, ink, 10);
        }
    }
}
} // namespace magos
