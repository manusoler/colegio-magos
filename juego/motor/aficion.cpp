#include "juego.h"
namespace magos {
// Mascota, habitación, liga de escobalón y club de duelos: lo que da motivos para volver.
namespace {
constexpr int loveMost = 60, trickNeeds[3] = {6, 18, 34};
constexpr const char* trickNames[3] = {"Voltereta", "Salto de rana", "Peonza"};
constexpr int fourSpells[] = {starShape, liftShape, keyShape, shieldShape};
struct Duelist {
    int who;
    float limit;
    const char *hello, *beaten;
};
constexpr Duelist duelists[duelRanks] = {
    {Leo, 15, "¿Un duelo? Aviso: todavía confundo la estrella con el rayo.", "¡Me has ganado! Pero con estilo. El mío."},
    {Bruno, 13.5f, "He entrenado con un espejo. Me ganó.", "Vale, el espejo dice que tú también le ganas."},
    {Iria, 12, "Prometo no hacerte cosquillas. Mucho.", "¡Qué rapidez! ¿Tienes un tercer brazo?"},
    {Nora, 11, "Me he leído las reglas del duelo. Son dos páginas y un dibujo.", "Esto no venía en el libro. Voy a escribirlo yo."},
    {Zarza, 10, "Regla uno: no se llora. Regla dos: si pierdo, no ha pasado.", "No ha pasado. ¿Verdad que no ha pasado?"},
    {Candil, 9, "¡Mi clase favorita! Intentaré no estornudar en mitad de un hechizo.", "¡Achís! Digo... ¡bravo! Ya no me queda nada que enseñarte."}};
struct Style {
    const char* name;
    float speed, resist, keeper, shoot, pass, miss;
};
constexpr Style plain{"", 1, .9f, 1, 13, .5f, .28f};
constexpr Style styles[houseCount] = {{"Dragón: vuelan rápido y quitan la bola", 1.07f, .75f, .92f, 12, .3f, .34f},
                                      {"Búho: su portera lo para casi todo", .97f, .95f, 1.2f, 12, .7f, .28f},
                                      {"Zorro: tiran desde muy lejos", 1.02f, .9f, 1, 19, .3f, .4f},
                                      {"Ciervo: se la pasan sin parar", 1, .95f, 1.05f, 13, 1.5f, .27f}};
} // namespace
const char* const slotNames[decorSlots] = {"La cama", "El suelo", "El rincón", "La pared", "La luz", "La planta"};
const char* const decorNames[decorSlots][decorKinds] = {{"Cama sencilla", "Cama de nube", "Cama barco", "Cama calabaza"},
                                                        {"Suelo de madera", "Alfombra estrella", "Alfombra de tu casa", "Alfombra arcoíris"},
                                                        {"Escritorio", "Mesa de pociones", "Piano de cola corta", "Tienda de mantas"},
                                                        {"Pared lisa", "Póster del castillo", "Póster de escobalón", "Cuadro de la luna"},
                                                        {"Una vela", "Farol flotante", "Setas de luz", "Globo de estrellas"},
                                                        {"Nada de nada", "Planta cantora", "Cactus abrazador", "Árbol de cristal"}};
// ---- Mascota ----
bool Game::knowsTrick(int k) const {
    return save.pet && save.tricks >> ((save.pet - 1) * 3 + k) & 1;
}
float Game::petSize() const {
    return .85f + .6f * save.love[size_t(save.pet)] / loveMost;
}
void Game::petStep(float dt) {
    int spot = -1;
    for (size_t i = 0; i < world.spots.size(); i++)
        if (world.spots[i].kind == Kind::Pet)
            spot = int(i);
    if (!save.pet) {
        if (spot >= 0) {
            world.spots.erase(world.spots.begin() + spot);
            target = -1;
        }
        return;
    }
    if (spot < 0) {
        spot = int(world.spots.size());
        world.spots.push_back({Kind::Pet, petAt, 0, 1.8f, save.pet});
    }
    petBusy = std::max(0.f, petBusy - dt);
    petRest = std::max(0.f, petRest - dt);
    if (petTrick >= 0 && (petTrickTime += dt) > 1.3f)
        petTrick = -1;
    // Con cariño suficiente, olfatea los cromos que quedan cerca y tira hacia ellos.
    sniff = std::max(0.f, sniff - dt);
    if ((sniffWait -= dt) <= 0 && control() && ride == Ride::None && save.love[size_t(save.pet)] >= 12) {
        sniffWait = 9;
        float best = sq(26);
        for (int i = 0; i < cardCount; i++) {
            const auto& c = cardSpots[i];
            const float d = (c.p - p).len2();
            if (c.place != world.place || c.high || save.cards >> i & 1 || d > best || d < 6 || fabsf(c.p.y - p.y) > 3)
                continue;
            best = d;
            sniffDir = (c.p - p).flat().unit();
            sniff = 3.2f;
        }
        if (sniff > 0 && noticeTime <= 0)
            announce(string(petNames[save.pet]) + " huele un cromo", "¡Mira hacia dónde va!", 0xffd1e4, 2.6f);
    }
    float speed = 0;
    V d;
    if (ride != Ride::None) {
        const V3 to = p - at(fwd(yaw) * 1.5f) + at(fwd(yaw).right() * .8f);
        d = (to - petAt).flat();
        if (d.len() > 7) {
            petAt = to;
            d = {};
        }
        speed = 14;
    } else {
        // Te sigue de cerca, pero si te paras y te acercas no se aparta.
        petIdle = run < .05f && control() ? petIdle + dt : 0;
        const bool front = petIdle > .9f && sniff <= 0;
        V to = p.flat();
        if (sniff > 0)
            to += sniffDir * 3.4f;
        else if (front) {
            // Quieto un momento: se pone delante para que se le pueda acariciar.
            V3 q = p + at(fwd(yaw) * 1.25f + fwd(yaw).right() * .55f);
            world.separate(q, .3f);
            to = q.flat();
        }
        const float stop = sniff > 0 || front ? .3f : 1.5f;
        d = to - petAt.flat();
        if (d.len() > 14) {
            petAt = p - at(fwd(yaw) * 1.5f);
            d = p.flat() - petAt.flat();
            spawn(petAt + Y * .4f, 14, 0xffd1e4, 2, .1f);
        }
        petGo = petGo ? d.len() > stop : d.len() > stop + (front ? .3f : .9f);
        speed = petGo && petTrick < 0 ? std::min(8.5f, (d.len() - stop + .5f) * 3) : 0;
        if (sniff > 0 && rng.pick(6) == 0)
            spawn(petAt + Y * .7f, 1, gold, 1.2f, .09f);
    }
    petRun = mix(petRun, sat(speed / 5), follow(8, dt));
    if (d.len() > .05f && speed > 0) {
        petAt += at(d.unit() * std::min(d.len(), speed * dt));
        petYaw = lerpAngle(petYaw, d.dir(), follow(8, dt));
    } else if (ride == Ride::None && (p - petAt).flat().len2() > .1f)
        petYaw = lerpAngle(petYaw, (p - petAt).flat().dir(), follow(3, dt));
    petAt.y = ride != Ride::None ? mix(petAt.y, p.y, follow(5, dt)) : world.ground(petAt.flat(), p.y);
    world.spots[size_t(spot)].p = petAt;
    world.spots[size_t(spot)].id = save.pet;
}
void Game::petTouch() {
    if (petBusy > 0 || !save.pet)
        return;
    petBusy = 1.5f;
    auto& love = save.love[size_t(save.pet)];
    const int before = love;
    const bool snack = save.snacks > 0 && love < loveMost;
    if (snack) {
        save.snacks--;
        love = uint8_t(std::min(loveMost, love + 4));
    } else if (petRest <= 0) {
        love = uint8_t(std::min(loveMost, love + 1));
        petRest = 12;
    }
    for (int k = 0, n = rng.pick(3); k < 3; k++)
        if (knowsTrick((n + k) % 3)) {
            petTrick = (n + k) % 3;
            petTrickTime = 0;
            break;
        }
    spawn(petAt + Y * .8f, snack ? 26 : 14, 0xff7ab8, 2, .12f, -.6f);
    sound(save.pet == 2 ? Sound::Hiccup : Sound::Note, .8f, save.pet == 3 ? 50 : 79);
    sound(Sound::Spark, .5f);
    int step = -1;
    for (int k = 0; k < 3; k++)
        if (before < trickNeeds[k] && love >= trickNeeds[k])
            step = k;
    static const char* const happy[] = {"", "Ronronea como una cafetera", "¡Hip! De felicidad", "Croa en do mayor", "Se hincha y suelta pelusa rosa"};
    if (step >= 0)
        announce(string("¡") + petNames[save.pet] + " ha crecido!", "Ya puede aprender un truco en el cercado de Roble", gold, 5);
    else if (before < 12 && love >= 12)
        announce(string(petNames[save.pet]) + " afina el olfato", "Ahora te avisará si huele un cromo", 0xffd1e4, 5);
    else if (before < loveMost && love == loveMost)
        announce("¡Amistad máxima!", string(petNames[save.pet]) + " no te cambiaría ni por una croqueta", gold, 5);
    else
        announce(happy[save.pet], snack ? "Le encantan las bayas. Te quedan " + std::to_string(save.snacks) : "", 0xffd1e4, 1.8f);
    daily(TaskKind::Pet);
    dirty = true;
}
bool Game::berryReady(int i) const {
    return save.berryDay != uint32_t(today) || !(save.berries >> i & 1);
}
void Game::takeBerry(int i) {
    if (!berryReady(i)) {
        announce("Aún está verde", "Mañana habrá bayas nuevas", 0x9dffb8, 2);
        return;
    }
    if (save.berryDay != uint32_t(today)) {
        save.berryDay = uint32_t(today);
        save.berries = 0;
    }
    save.berries |= 1u << i;
    save.snacks = std::min(99, save.snacks + 2);
    sound(Sound::Card);
    spawn(berryPlaces[i] + Y * 1.4f, 20, 0xff5f9d, 3, .1f);
    announce("Dos bayas brillantes", save.pet ? "Acércate a tu mascota y dáselas" : "A las mascotas les encantan. Guárdalas", 0xffd1e4, 3);
    dirty = true;
}
void Game::petSchool() {
    if (save.guide == 14)
        save.guide = -1;
    if (!save.pet) {
        say({{Roble, "Aquí enseño trucos a las mascotas. ¿No tienes? Ayuda a la gente: Nora ha perdido un gato, y Leo dirige un coro de ranas."}});
        return;
    }
    const char* name = petNames[save.pet];
    int next = 0;
    while (next < 3 && knowsTrick(next))
        next++;
    if (next == 3) {
        petTrick = rng.pick(3);
        petTrickTime = 0;
        petBusy = 1.5f;
        say({{Roble, string(name) + " ya sabe más trucos que yo. Yo solo sé uno, y es quedarme dormido de pie."}});
        return;
    }
    const int left = trickNeeds[next] - save.love[size_t(save.pet)];
    if (left > 0) {
        say({{Roble, string("Para aprender «") + trickNames[next] + "», " + name + " tiene que fiarse más de ti."},
             {Roble, "Caricias y bayas del invernadero. Acércate a tu mascota cuando estés quieto... o quieta, y ya verás."}});
        return;
    }
    say({{Roble, string("Hoy, «") + trickNames[next] + "». Dibújalo en el aire con la varita, y " + name + " lo copiará. Más o menos."}},
        [this, next] { openTrace(next == 0 ? 0 : next == 1 ? 1 : liftShape, Why::Trick, next); });
}
void Game::learnTrick(int k) {
    save.tricks |= uint16_t(1u << ((save.pet - 1) * 3 + k));
    petTrick = k;
    petTrickTime = 0;
    petBusy = 1.5f;
    coin(5);
    sound(Sound::Fanfare);
    announce(string("Truco nuevo: ") + trickNames[k], string(petNames[save.pet]) + " lo hará cuando le acaricies", gold, 4.5f);
    remember();
}
// ---- Habitación ----
bool Game::ownsDecor(int slot, int kind) const {
    return kind == 0 || save.owned >> (slot * decorKinds + kind) & 1;
}
int Game::decorPrice(int kind) {
    constexpr int prices[decorKinds] = {0, 20, 35, 50};
    return prices[kind];
}
int Game::decorShown(int slot) const {
    return page == Page::Decor && slot == decorSlot ? decorTry : save.decor[size_t(slot)];
}
void Game::placeDecor() {
    if (!ownsDecor(decorSlot, decorTry)) {
        const int price = decorPrice(decorTry);
        if (save.coins < price) {
            sound(Sound::Bad);
            return;
        }
        coin(-price);
        save.owned |= 1u << (decorSlot * decorKinds + decorTry);
        sound(Sound::Fanfare, .7f);
    } else
        sound(Sound::Good);
    save.decor[size_t(decorSlot)] = uint8_t(decorTry);
    show(Page::Play);
    spawn(decorPlaces[decorSlot] + Y * 1.2f, 40, gold, 3, .11f);
    remember();
}
void Game::readTrophies() {
    int medals = 0;
    for (int m : save.medals)
        medals += m > 0;
    if (!medals && !save.cups && !save.duelWins && !potionsKnown()) {
        say({{Nobody, "Una estantería vacía que te mira con esperanza. Lo que ganes por el castillo aparecerá aquí."}});
        return;
    }
    say({{Nobody, "Medallas de retos: " + std::to_string(medals) + " de 6. Copas de la liga: " + std::to_string(save.cups) + ". Duelos ganados: " + std::to_string(save.duelWins) + "."},
         {Nobody, "Cromos: " + std::to_string(__builtin_popcountll(save.cards)) + " de 40. Pociones: " + std::to_string(potionsKnown()) + " de 20. Alguien le ha quitado el polvo. Tú no has sido."}});
}
void decorModel(Mesh& m, int slot, int kind, int house, float t) {
    const Pose keep = m.pose;
    const auto& h = houses[house];
    if (slot == 0) {
        // La cabecera queda al norte.
        if (kind == 0) {
            m.box({0, .3f, 0}, {1.9f, .3f, 3.2f}, wood, Madera);
            m.box({0, .55f, .1f}, {1.7f, .25f, 2.9f}, h.main);
            m.box({0, .9f, -1.55f}, {1.9f, 1.2f, .15f}, darkWood, Madera);
        } else if (kind == 1)
            for (int i = 0; i < 12; i++)
                m.ball({.62f * sinf(i * 2.4f), .42f + .04f * sinf(t + i), -1.3f + i * .235f}, {.62f, .4f, .5f}, i % 2 ? 0xf2f4ff : 0xdfe6ff, 9, 6);
        else if (kind == 2) {
            m.pose = keep.moved({0, .35f, 0}).scaled(.62f);
            boat(m, t);
        } else {
            for (int i = 0; i < 9; i++)
                m.ball({(i % 3 - 1) * .55f, .42f, -.95f + (i / 3) * .95f}, {.45f, .42f, .62f}, i % 2 ? 0xff8a1c : 0xf27410, 9, 6);
            m.rod({0, .8f, -1.5f}, {.1f, 1.4f, -1.55f}, .12f, .07f, 0x3f9a58, 7);
        }
        m.pose = keep;
        if (kind == 1 || kind == 3)
            m.box({0, .84f, .25f}, {1.5f, .1f, 1.9f}, h.main);
        m.ball({0, kind == 2 ? .8f : .88f, -1.05f}, {.55f, .16f, .3f}, cream, 9, 5);
    } else if (slot == 1 && kind) {
        constexpr Color bow[] = {0xff5f6d, 0xffa23a, 0xffe15a, 0x7dffb0, 0x6fd8ff, 0xc79cff};
        const int n = kind == 3 ? 6 : 2;
        for (int i = 0; i < n; i++) {
            const float r = 1.7f - i * (kind == 3 ? .27f : .2f);
            m.rod(Y * (.006f * i), Y * (.03f + .006f * i), r, r, kind == 3 ? bow[i] : kind == 2 ? (i ? h.main : h.dark) : (i ? 0x5744b8 : gold), 26);
        }
        m.pose = keep.moved({0, .05f, 0}).pitch(-PI * .5f);
        if (kind == 1)
            star(m, 1.15f, gold, Mate);
        else if (kind == 2)
            emblem3(m, {0, 0, .02f}, .9f, house);
    } else if (slot == 2) {
        if (kind == 0) {
            table(m, {0, 0, -.2f}, 1.9f, 1, 0x8a5436, h.main);
            m.box({.3f, 1.06f, -.2f}, {.6f, .08f, .42f}, 0x3b72ee);
            m.rod({-.5f, 1, -.3f}, {-.5f, 1.25f, -.3f}, .08f, .06f, 0x241a3a, 7);
            m.rod({-.5f, 1.2f, -.3f}, {-.35f, 1.6f, -.3f}, .015f, .05f, white, 5);
        } else if (kind == 1) {
            table(m, {0, 0, -.2f}, 1.9f, 1, 0x7a5a4c, 0x3f8f7a);
            constexpr Color liquids[] = {0x7dffb0, 0xff93d8, 0x6ff5ff, 0xffc86b};
            for (int i = 0; i < 4; i++)
                jar(m, {-.65f + i * .43f, 1, -.35f}, .4f + .1f * (i % 2), liquids[i]);
            for (int i = 0; i < 4; i++) {
                const float u = fmodf(t * .5f + i * .25f, 1);
                m.ball({-.2f + .1f * sinf(i * 3.f), 1.6f + u * .9f, -.35f}, V3{1, 1, 1} * (.09f * (1 - u)), 0xff93d8, 6, 4, Luz);
            }
        } else if (kind == 2) {
            m.box({0, .85f, -.35f}, {1.9f, .7f, .7f}, 0x2a2348, Pintura);
            m.box({0, 1.5f, -.6f}, {1.9f, .7f, .2f}, 0x2a2348, Pintura);
            m.box({0, .95f, .12f}, {1.7f, .08f, .34f}, cream);
            for (int i = 0; i < 9; i++)
                m.box({-.72f + i * .18f, 1.01f, .06f}, {.07f, .06f, .2f}, 0x241a3a);
            for (float s : {-.8f, .8f})
                m.rod({s, 0, .15f}, {s, .8f, .15f}, .07f, .07f, 0x2a2348, 6);
            m.cylinder({0, .45f, .95f}, .32f, .14f, h.main, 10);
            m.rod({0, 0, .95f}, {0, .4f, .95f}, .08f, .06f, gold, 6, Oro);
        } else {
            for (int i = 0; i < 6; i++) {
                const float a = PI * .75f + i * TAU / 8, b = a + TAU / 8;
                m.tri(at(fwd(a) * 1.15f), at(fwd(b) * 1.15f), Y * 2.1f, i % 2 ? h.main : cream);
                m.tri(at(fwd(b) * 1.13f), at(fwd(a) * 1.13f), Y * 2.07f, tint(i % 2 ? h.main : cream, .7f));
            }
            m.rod(Y * 2, Y * 2.35f, .05f, .02f, gold, 5, Oro);
            m.ball({0, .16f, 0}, {.8f, .16f, .8f}, 0xffd1e4, 10, 5);
            m.ball({.2f, .45f, -.1f}, {.12f, .14f, .12f}, 0xffe28a, 7, 5, Luz);
        }
    } else if (slot == 3 && kind) {
        m.box({0, 0, .03f}, {2.3f, 1.6f, .08f}, gold, Oro);
        m.box({0, 0, .06f}, {2.1f, 1.4f, .08f}, kind == 1 ? 0xffa27a : kind == 2 ? 0x59b87c : 0x1b1f5c);
        if (kind == 1)
            for (int i = 0; i < 4; i++) {
                const float x = -.6f + i * .4f, y = i % 2 ? .25f : 0;
                m.box({x, -.35f + y * .5f, .12f}, {.3f, .7f + y, .04f}, 0x5b4f9c);
                m.tri({x - .2f, y, .15f}, {x + .2f, y, .15f}, {x, y + .4f, .15f}, 0x8a3f9c);
            }
        else if (kind == 2)
            for (int i = 0; i < 3; i++) {
                V3 prev{};
                for (int k = 0; k <= 12; k++) {
                    const V3 q{-.6f + i * .6f + .22f * cosf(k * TAU / 12), (i == 1 ? .25f : 0) + .22f * sinf(k * TAU / 12), .13f};
                    if (k)
                        m.rod(prev, q, .03f, .03f, gold, 4, Oro, false);
                    prev = q;
                }
                m.rod({-.6f + i * .6f, -.6f, .12f}, {-.6f + i * .6f, i == 1 ? .03f : -.22f, .12f}, .025f, .025f, white, 4);
            }
        else {
            m.ball({.35f, .15f, .12f}, {.38f, .38f, .05f}, 0xfff0c0, 14, 7, Luz);
            for (int i = 0; i < 6; i++)
                m.ball({-.85f + i * .3f, .5f - .23f * (i * 5 % 4), .12f}, {.03f, .03f, .02f}, white, 5, 3, Luz);
        }
    } else if (slot == 4) {
        if (kind == 2)
            for (int i = 0; i < 3; i++)
                mushroom(m, at(fwd(i * 2.1f) * .28f), .6f + .3f * i, i == 1 ? 0xff93d8 : spark);
        else {
            m.cylinder({0, .4f, 0}, .3f, .8f, wood, 9, Madera);
            if (kind == 0) {
                m.rod({0, .8f, 0}, {0, 1.1f, 0}, .08f, .07f, cream, 7);
                m.ball({0, 1.2f, 0}, {.05f, .1f + .01f * sinf(t * 9), .05f}, 0xffe28a, 7, 5, Luz);
            } else if (kind == 1) {
                const V3 q{0, 1.7f + .1f * sinf(t * 1.4f), 0};
                m.rod(q - Y * .26f, q, .13f, .26f, 0xffc26b, 7, Luz);
                m.rod(q, q + Y * .26f, .26f, .13f, 0xffc26b, 7, Luz);
            } else {
                m.ball({0, 1.25f, 0}, {.36f, .36f, .36f}, 0x2a2f8a, 14, 9, Pintura);
                for (int i = 0; i < 7; i++) {
                    const V d = fwd(i * 2.4f + t * .5f);
                    m.ball({d.x * .4f, 1.25f + .28f * sinf(i * 1.9f), d.z * .4f}, {.045f, .045f, .045f}, gold, 5, 4, Luz);
                }
            }
        }
    } else if (slot == 5 && kind) {
        m.cylinder({0, .3f, 0}, .4f, .6f, 0xb5653f, 10);
        if (kind == 1) {
            m.pose = keep.moved({0, .3f, 0}).yaw(-PI * .7f);
            singingPlant(m, house, t, .5f + .5f * sinf(t * 2.3f));
        } else if (kind == 2) {
            m.rod({0, .6f, 0}, {0, 1.6f, 0}, .28f, .26f, 0x4aa858, 9);
            m.ball({0, 1.6f, 0}, {.26f, .2f, .26f}, 0x4aa858, 9, 5);
            for (float s : {-1.f, 1.f}) {
                const float up = 1.35f + .12f * sinf(t * 2);
                m.rod({s * .2f, 1.1f, 0}, {s * .6f, 1.1f, 0}, .13f, .13f, 0x4aa858, 7);
                m.rod({s * .6f, 1.1f, 0}, {s * .62f, up + .2f, 0}, .13f, .11f, 0x4aa858, 7);
            }
            m.ball({.05f, 1.82f, 0}, {.12f, .1f, .12f}, 0xff78c4, 7, 4);
        } else
            for (int i = 0; i < 5; i++) {
                m.pose = keep.moved({0, .6f, 0}).yaw(i * TAU / 5).pitch(i ? -.45f : 0);
                crystal(m, {}, i ? .9f : 1.4f, i % 2 ? 0xff93d8 : spark);
            }
    }
    m.pose = keep;
}
// ---- Liga ----
array<int, houseCount> Game::table_() const {
    array<int, houseCount> order{0, 1, 2, 3};
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const size_t i = size_t(a), j = size_t(b);
        return save.leaguePoints[i] != save.leaguePoints[j] ? save.leaguePoints[i] > save.leaguePoints[j] :
               save.leagueDiff[i] != save.leagueDiff[j]     ? save.leagueDiff[i] > save.leagueDiff[j] :
                                                              a < b;
    });
    return order;
}
int Game::leagueRival() const {
    return (std::max(0, save.who.look.house) + 1 + save.round % 3) % houseCount;
}
void Game::askLeague() {
    if (save.guide == 12)
        save.guide = -1;
    if (!past(Stage::Match1)) {
        say({{Nobody, "Un marcador gigante, recién pintado y vacío. La liga empieza después del primer partido."}});
        return;
    }
    const int day = save.round >= leagueRounds ? 0 : save.round;
    const string rival = houses[(std::max(0, save.who.look.house) + 1 + day % 3) % houseCount].name;
    say({{Rayo, (day == 0 ? "¡Empieza la temporada " + std::to_string(save.season + (save.round >= leagueRounds ? 2 : 1)) + "! " : "") + "Jornada " + std::to_string(day + 1) + " de " +
                    std::to_string(leagueRounds) + ", contra la casa " + rival + "."},
         {Rayo, "Tres puntos por ganar y uno por empatar. ¡A la escoba!"}},
        [this] {
            if (save.round >= leagueRounds) {
                save.round = 0;
                save.season = std::min(save.season + 1, 999);
                save.leaguePoints = {};
                save.leagueDiff = {};
            }
            const int r = leagueRival();
            startMatch(false, r);
            announce("Jornada " + std::to_string(save.round + 1), styles[r].name, houses[r].light, 4.5f);
        });
}
float Game::rivalSkill() const {
    if (flight.league >= 0)
        return std::min(.98f, .76f + .04f * std::min(save.season, 5) + .008f * save.round);
    return flight.friendly ? .84f : save.stage == Stage::Match1 ? .8f : save.stage == Stage::Match2 ? .84f : .88f;
}
Game::Manner Game::rivalManner() const {
    const Style& s = flight.league >= 0 ? styles[flight.league] : plain;
    return {s.speed, s.resist, s.keeper, s.shoot, s.pass, s.miss};
}
void Game::leagueOver(int rival, int mine, int other) {
    const size_t me = size_t(std::max(0, save.who.look.house)), them = size_t(rival);
    auto play = [&](size_t a, size_t b, int x, int y) {
        save.leaguePoints[a] = uint8_t(save.leaguePoints[a] + (x > y ? 3 : x == y));
        save.leaguePoints[b] = uint8_t(save.leaguePoints[b] + (y > x ? 3 : x == y));
        save.leagueDiff[a] = int16_t(std::clamp(save.leagueDiff[a] + x - y, -9999, 9999));
        save.leagueDiff[b] = int16_t(std::clamp(save.leagueDiff[b] + y - x, -9999, 9999));
    };
    play(me, them, mine, other);
    // Las otras dos casas juegan a la vez.
    size_t rest[2]{};
    int n = 0;
    for (size_t i = 0; i < houseCount; i++)
        if (i != me && i != them)
            rest[n++] = i;
    const int x = 10 * (3 + rng.pick(12)), y = 10 * (3 + rng.pick(12));
    play(rest[0], rest[1], x, y);
    save.round++;
    const int prize = mine > other ? 12 : mine == other ? 6 : 4;
    coin(prize);
    earn(mine > other ? 10 : 5, "");
    if (mine > other) {
        save.wins++;
        sound(Sound::Fanfare);
    }
    daily(TaskKind::League);
    const string score = std::to_string(mine) + " a " + std::to_string(other);
    vector<Line> t{{Rayo, (mine > other ? "¡" + score + "! " : score + ". ") + (mine > other ? "Tres puntos y un abrazo de escobas." : mine == other ? "Empate. La bola tampoco sabe quién ha ganado." : "Hoy no ha salido. La merienda, en cambio, sí.")},
                   {Rayo, string("En el otro campo, ") + houses[rest[0]].name + " y " + houses[rest[1]].name + " han quedado " + std::to_string(x) + " a " + std::to_string(y) + ". Míralo en el marcador."}};
    if (save.round >= leagueRounds) {
        const auto order = table_();
        int place = 0;
        while (size_t(order[size_t(place)]) != me)
            place++;
        if (!place) {
            save.cups = std::min(save.cups + 1, 99);
            coin(40);
            fireworks = 10;
            t.push_back({Rayo, "¡Sois campeones de liga! La copa ya está en tu habitación. No me preguntes cómo ha subido las escaleras."});
        } else {
            coin(15);
            static const char* const ends[] = {"", "¡Segundo puesto! A un pelo de escoba de la copa.", "Terceros. El bronce combina con todo.", "Cuartos. ¡Pero primeros en deportividad!"};
            t.push_back({Rayo, string(ends[place]) + " Cuando quieras, empieza otra temporada."});
        }
    }
    remember();
    say(t);
}
// ---- Duelos ----
int Game::duelRival() const {
    return save.duel < duelRanks ? save.duel : save.duelWins % duelRanks;
}
void Game::askDuel() {
    if (save.guide == 13)
        save.guide = -1;
    const auto& d = duelists[duelRival()];
    say({{d.who, d.hello}, {Nobody, "Dibuja cada hechizo antes de que se agote la barra. Gana quien llegue a tres."}}, [this] {
        club = {0, 0};
        duelFx = -1;
        nextSpell();
    });
}
void Game::nextSpell() {
    const auto& d = duelists[duelRival()];
    const float limit = (save.duel < duelRanks ? d.limit : 8.5f) + 1.5f * std::min(clubHelp, 4);
    openTrace(fourSpells[rng.pick(4)], Why::Club, 0, limit);
    trace.word = "Tú " + std::to_string(club[0]) + " · " + whoNames[d.who] + " " + std::to_string(club[1]);
}
void Game::clubPoint(bool mine) {
    club[mine ? 0 : 1]++;
    if (mine) {
        // Cada punto deja al rival con una pinta distinta.
        constexpr int looks[] = {0, 11, 1, 2, 5, 17};
        duelFx = looks[rng.pick(6)];
        sound(Sound::Boom, .5f);
    } else {
        sound(Sound::Boom, .7f);
        spawn(p + Y * 1.5f, 40, 0xff9fb0, 4, .13f);
    }
    if (club[0] < 3 && club[1] < 3) {
        nextSpell();
        return;
    }
    const auto& d = duelists[duelRival()];
    show(Page::Play);
    if (club[0] >= 3) {
        const bool climb = save.duel < duelRanks;
        save.duelWins = std::min(save.duelWins + 1, 9999);
        clubHelp = 0;
        coin(climb ? 15 : 8);
        earn(climb ? 10 : 5, "");
        sound(Sound::Fanfare);
        vector<Line> t{{d.who, d.beaten}};
        if (climb && save.duel == duelRanks - 1)
            t.push_back({Nobody, "¡Has ganado el torneo del club! El trofeo te espera en tu habitación. El siguiente rival pide la revancha."});
        const bool champion = climb && save.duel == duelRanks - 1;
        daily(TaskKind::Duel);
        say(t, [this, climb, champion] {
            duelFx = -1;
            if (climb)
                save.duel++;
            if (champion) {
                coin(40);
                sound(Sound::Fanfare);
            }
            announce(champion ? "¡Torneo ganado!" : climb ? "Subes un puesto" : "¡Duelo ganado!", champion ? "40 monedas y un trofeo" : climb ? "Ya espera el siguiente rival" : "8 monedas", gold, 4);
            remember();
        });
        return;
    }
    clubHelp++;
    coin(3);
    drink(rng.pick(Save::potionCount));
    say({{d.who, "¡Gané! Uy, perdona. Lo tuyo se pasa en un ratito. ¿Otra vez? Iré más despacio."}});
}
// ---- Dibujo ----
void Game::hobbyThings(float t, const std::function<void(V3, float, Color)>& glow, const std::function<void(V3, float)>& shadow) {
    Mesh& m = mobile;
    if (world.place == Place::Greenhouse)
        for (int i = 0; i < berryCount; i++) {
            const V3 q = berryPlaces[i] + Y * .8f;
            m.rod(q, q + Y * .5f, .05f, .04f, 0x3f9a58, 5);
            m.ball(q + Y * .55f, {.34f, .26f, .3f}, 0x3f9a58, 8, 5);
            if (!berryReady(i))
                continue;
            for (int k = 0; k < 5; k++)
                m.ball(q + at(fwd(k * TAU / 5) * .29f, .55f + .1f * (k % 2)), {.09f, .1f, .09f}, 0xff4f8d, 7, 5, Luz);
            glow(q + Y * .6f, .9f, 0xff6bb4);
        }
    if (world.place == Place::Hall && past(Stage::Shield)) {
        const auto& d = duelists[duelRival()];
        Look k = lookOf(d.who);
        Motion a;
        a.time = t;
        a.wand = true;
        a.talk = dialog() && talk[talkAt].who == d.who;
        a.cast = page == Page::Trace && trace.why == Why::Club ? sat(trace.clock / std::max(1.f, trace.limit) * 1.5f) : 0;
        if (duelFx == 0)
            k.head = 2;
        if (duelFx == 1)
            k.head = .45f;
        if (duelFx == 11 || duelFx == 2)
            k.paint = duelFx == 2 ? 0x6fd06a : 0x3f6fe8;
        if (duelFx == 17)
            k.tone = int(t * 5) % toneCount;
        m.pose = Pose{duelPlace}.yaw(PI).scaled(duelFx == 5 ? .5f : 1);
        person(m, k, a);
        m.pose = {};
        shadow(duelPlace, .7f);
        if (page == Page::Play && !dialog()) {
            const V3 q = duelPlace + Y * (3 + .1f * sinf(t * 3));
            m.pose = Pose{q}.yaw(t * 1.6f);
            star(m, .25f, spark, Luz);
            m.pose = {};
            glow(q, .8f, spark);
        }
    }
    if (world.place == Place::Courtyard && past(Stage::Match1) && (leagueBoard - camera.p).flat().len2() < sq(60)) {
        // La clasificación, pintada en el marcador gigante.
        const auto order = table_();
        const int mine = save.who.look.house;
        m.pose = Pose{leagueBoard + V3{-.12f, 3.5f, 0}}.yaw(PI * .5f);
        m.label({0, 1.95f, .02f}, ("LIGA · TEMPORADA " + std::to_string(save.season + 1)).c_str(), .5f, 7.4f, 0xffe9a8);
        for (int i = 0; i < houseCount; i++) {
            const int h = order[size_t(i)];
            const float y = 1.15f - i * .78f;
            m.box({-3.4f, y, 0}, {.5f, .5f, .04f}, houses[h].main);
            m.label({-.8f, y, .03f}, houses[h].name, .5f, 3.4f, h == mine ? gold : cream);
            m.label({2.8f, y, .03f}, std::to_string(save.leaguePoints[size_t(h)]).c_str(), .56f, 1.4f, h == mine ? gold : cream);
        }
        m.label({0, -1.95f, .02f}, save.round >= leagueRounds ? "FIN DE TEMPORADA" : ("JORNADA " + std::to_string(save.round + 1) + " DE " + std::to_string(leagueRounds)).c_str(), .36f, 6, 0xd3f5ea);
        m.pose = {};
    }
    if (world.place != Place::Room)
        return;
    const int house = std::max(0, save.who.look.house);
    for (int i = 0; i < decorSlots; i++) {
        m.pose = Pose{decorPlaces[i] + Y * (i == 3 ? 2.7f : 0) + Z * (i == 3 ? -.78f : 0)};
        decorModel(m, i, decorShown(i), house, t);
        m.pose = {};
        if (i == 4)
            glow(decorPlaces[4] + Y * 1.3f, 2.2f, decorShown(4) == 2 ? spark : 0xffb04a);
    }
    // Estantería de trofeos: se llena sola.
    constexpr Color metals[] = {0x4a3a86, 0xd98a4e, 0xd5dcef, 0xffcf3f};
    auto cup = [&](V3 q, float k, Color c) {
        m.cylinder(q + Y * (.04f * k), .13f * k, .08f * k, darkWood, 8);
        m.rod(q + Y * (.08f * k), q + Y * (.2f * k), .03f * k, .03f * k, c, 6, Oro);
        m.rod(q + Y * (.2f * k), q + Y * (.42f * k), .07f * k, .16f * k, c, 10, Oro);
    };
    const V3 o = shelfPlace;
    for (int i = 0; i < Save::dareCount; i++)
        if (const int k = save.medals[size_t(i)])
            cup(o + V3{0, 1.13f, -.92f + i * .37f}, .8f, metals[k]);
    for (int i = 0; i < std::min(save.cups, 4); i++)
        cup(o + V3{0, 1.83f, -.8f + i * .42f}, 1.15f, gold);
    if (save.duel >= duelRanks) {
        m.pose = Pose{o + V3{0, 2.12f, .85f}}.yaw(-PI * .5f + .4f * sinf(t));
        star(m, .24f, spark, Luz);
        m.pose = {};
        glow(o + V3{0, 2.1f, .85f}, .7f, spark);
    }
    if (__builtin_popcountll(save.cards) == cardCount) {
        m.pose = Pose{o + V3{0, 2.78f, -.6f}}.yaw(-PI * .5f + .4f * sinf(t));
        card(m, 0x5744b8, .5f);
        m.pose = {};
    }
    for (int i = 0; i < potionsKnown() / 4; i++)
        jar(m, o + V3{0, 2.53f, -.1f + i * .24f}, .32f, brewTones[i]);
}
} // namespace magos
