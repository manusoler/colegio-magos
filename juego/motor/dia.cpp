#include "juego.h"
#include <ctime>
namespace magos {
// El día a día en Torrealba: pociones libres, la carta de la lechuza, el carrito y las señales.
const Potion potions[Save::potionCount] = {
    {"Cabeza de globo", "Te pesan las ideas. Todas a la vez.", "Qué ideas más grandes tienes hoy."},
    {"Cabeza de guisante", "Sigues pensando igual, pero en pequeñito.", "¿Dónde tienes la...? Ah, ahí. Hola."},
    {"Voz de rana", "Has intentado decir «hola». Ha sonado «croac».", "¿Has dicho croac? Yo también te aprecio."},
    {"Pies de nube", "El suelo se ha quedado ahí abajo. Tú, no.", "Baja, que me duele el cuello de mirarte."},
    {"Farolillo andante", "Brillas tanto que te siguen las polillas.", "¡Apaga eso, que me bronceo!"},
    {"Tamaño bolsillo", "Las hormigas te saludan por tu nombre.", "¡Uy! Casi te guardo en el bolsillo."},
    {"Estirón gigante", "Ahora ves quién no limpia encima de los armarios.", "¿Qué tiempo hace por ahí arriba?"},
    {"Botas de muelle", "¡Boing! Prueba a saltar.", "Te oigo venir. Boing, boing, boing."},
    {"Piernas de viento", "Tus pies han salido antes que tú.", "¿Eras tú? Solo he visto una bufanda."},
    {"Sopa de burbujas", "Cada pensamiento te sale en una pompa.", "¡Plop! Perdona, he explotado una de tus ideas."},
    {"Estela arcoíris", "Vas dejando colores por donde pisas.", "Precioso. ¿Y quién friega eso?"},
    {"Piel de arándano", "Azul. Muy azul. Y un poco dulce.", "Ese azul te favorece. Mucho. Todo."},
    {"Medio fantasma", "La otra mitad vuelve en un ratito.", "¡Ah! Digo... hola. ¿Eres tú?"},
    {"Guardián de bolsillo", "Pesas como una estatua y tienes sus cosquillas.", "Qué cara más dura tienes hoy."},
    {"Miau", "Miau. Miau, miau. Y cuatro patas.", "¡Ay, qué monada! ¿Quieres un pescadito?"},
    {"Croac", "Tienes pajarita. Al menos es elegante.", "No pienso darte un beso, te aviso."},
    {"Mundo del revés", "O te has girado tú, o se ha girado todo.", "¿No se te caen las cosas de los bolsillos?"},
    {"Pelo de fiesta", "Tu pelo ha decidido celebrar algo.", "Tu pelo me está mareando. Me encanta."},
    {"Hipo saltarín", "¡Hip! Va para rato. ¡Hip!", "¿Un susto? ¡Buuu! ¿Nada? Vaya."},
    {"Nube privada", "Llueve, pero solo sobre ti. Qué exclusivo.", "Te ha salido una nube. Tenla alejada de los libros."}};
const Task tasks[taskKinds] = {
    {"Bébete una poción del caldero viejo", 1, Stage::Broom, 6},
    {"Haz reír a tres personas con una poción", 3, Stage::Broom, 6},
    {"Charla con cuatro personas", 4, Stage::ToClass, -1},
    {"Da veinte saltos, porque sí", 20, Stage::ToClass, -1},
    {"Gana una medalla en cualquier reto", 1, Stage::Shots, 4},
    {"Cruza doce aros en escoba", 12, Stage::Match1, 0},
    {"Marca tres goles", 3, Stage::Dance, 1},
    {"Encuentra a Tito, que se ha escondido", 1, Stage::Bell, 10},
    {"Visita tres lugares del castillo", 3, Stage::ToClass, -1},
    {"Canta en el invernadero", 1, Stage::Match2, 5},
    {"Baila junto a la gramola del Gran Salón", 1, Stage::Book, 2},
    {"Recoge las seis plumas de la lechuza", 6, Stage::ToClass, 11},
    {"Mima tres veces a tu mascota", 3, Stage::ToClass, -1},
    {"Gana un duelo en el Gran Salón", 1, Stage::Match2, 13},
    {"Juega una jornada de la liga", 1, Stage::Dance, 12}};
const Good goods[goodCount] = {{Act::Cape, 7, 40}, {Act::Hat, 5, 45}, {Act::Broom, 5, 60}, {Act::Cape, 8, 40}, {Act::Hat, 6, 55}, {Act::Cape, 9, 50},
                               {Act::Broom, 6, 80}, {Act::Hat, 7, 60}, {Act::None, 0, 8}, {Act::None, 1, 6}, {Act::None, 2, 12}, {Act::None, 3, 10}};
namespace {
constexpr int wearCount = 8, treatCount = 4;
constexpr const char* treatNames[treatCount] = {"Caramelo sorpresa", "Bengala de colores", "Mapa de un cromo", "Cinco bayas brillantes"};
// Escondites de Tito, con su pista. Están al lado de sitios que siempre se pueden pisar.
struct Hide {
    Place place;
    V3 p;
    const char* clue;
};
constexpr Hide hides[] = {{Place::Courtyard, {33.5f, 0, 33}, "Pista: huele a flores y se ve el invernadero"}, {Place::Hall, {-11.2f, 0, 19.6f}, "Pista: se oye a la gente cenar"},
                          {Place::Lobby, {-10.4f, 0, 9.8f}, "Pista: las escaleras le marean"},                {Place::Library, {-11, 0, -12.6f}, "Pista: a su lado, los libros bostezan"},
                          {Place::Courtyard, {-9, 0, 45}, "Pista: está cerca de la muralla"},                 {Place::Classroom, {-8.4f, 0, 6.6f}, "Pista: huele a tiza y a estornudo"}};
constexpr V3 feathers[] = {{-10, .5f, 20.5f}, {10, .5f, 39}, {-3, .5f, 27}, {21, .5f, 9}, {-12, .5f, -3}, {9, .5f, -7}, {-20, .5f, 40}, {25, .5f, 20}, {2, .5f, 45}};
constexpr int featherCount = sizeof(feathers) / sizeof(V3);
} // namespace
int Game::calendar() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    return int(timegm(&local) / 86400);
}
// ---- Señales: los carteles y la carta marcan el camino ----
bool Game::lead(Place place, Kind kind, int id, V3& where) const {
    const Spot* s = world.place != place ? world.find(Kind::Door, int(hop(world.place, place))) : world.find(kind, id);
    if (s)
        where = s->p;
    return s != nullptr;
}
bool Game::guideGoal(V3& where) const {
    const int g = save.guide;
    if (g < 0)
        return false;
    if (g < dareSpots)
        return lead(darePlaces[g].place, Kind::Dare, g, where);
    if (g == 6)
        return lead(Place::Dungeon, Kind::Cauldron, 0, where);
    if (g == 7)
        return lead(Place::Courtyard, Kind::Cart, 1, where);
    if (g == 8)
        return lead(Place::Courtyard, Kind::Mail, 0, where);
    if (g == 9) {
        // El cromo que falta más cercano; los de las alturas, solo cuando ya se vuela.
        float best = 1e9f;
        int far = -1;
        for (int i = 0; i < cardCount; i++) {
            const auto& c = cardSpots[i];
            if (save.cards >> i & 1 || (c.high && !past(Stage::Broom)) || locked(c.place))
                continue;
            if (c.place != world.place)
                far = far < 0 ? i : far;
            else if ((c.p - p).len2() < best) {
                best = (c.p - p).len2();
                where = c.p;
            }
        }
        return best < 1e8f || (far >= 0 && lead(cardSpots[far].place, Kind::Door, -1, where));
    }
    if (g == 10) {
        const auto& h = hides[save.day % 6];
        if (world.place != h.place)
            return lead(h.place, Kind::Door, -1, where);
        // Dentro del lugar hay que buscar.
        return false;
    }
    if (g == 12)
        return lead(Place::Courtyard, Kind::League, 0, where);
    if (g == 13)
        return lead(Place::Hall, Kind::Duel, 0, where);
    if (g == 14)
        return lead(Place::Courtyard, Kind::Trick, 0, where);
    if (world.place != Place::Courtyard)
        return lead(Place::Courtyard, Kind::Door, -1, where);
    float best = 1e9f;
    for (const auto& it : items)
        if (it.kind == 6 && (it.p - p).len2() < best) {
            best = (it.p - p).len2();
            where = it.p;
        }
    return best < 1e8f;
}
bool Game::errand(V3& where) const {
    return save.guide >= 0 ? guideGoal(where) : sideGoal(save.follow, where);
}
string Game::guideText() const {
    static const char* const names[] = {"El caldero viejo", "El carrito de Canela", "La lechuza del correo", "Un cromo escondido", "", "Plumas de lechuza", "El marcador de la liga", "La tarima de duelos", "La escuela de trucos"};
    const int g = save.guide;
    if (g < 0)
        return "";
    return g < dareSpots ? dares[g].title : g == 10 ? hides[save.day % 6].clue : names[g - dareSpots];
}
void Game::guideTo(int g) {
    save.guide = save.guide == g ? -1 : g;
    if (save.guide >= 0)
        announce(guideText(), "Sigue la flecha lila", lilac, 3.5f);
    dirty = true;
}
// ---- Monedas y tareas del día ----
void Game::coin(int n) {
    save.coins = std::clamp(save.coins + n, 0, 99999);
    coinGain = n;
    coinTime = 3.5f;
    dirty = true;
}
bool Game::letterWaiting() const {
    return since(Stage::ToClass) && save.day != uint32_t(today);
}
bool Game::doing(TaskKind k) const {
    if (!save.day)
        return false;
    for (int i = 0; i < Save::taskCount; i++)
        if (save.task[i] == uint8_t(k) && !(save.paid >> i & 1))
            return true;
    return false;
}
int Game::taskDone(int i) const {
    // Lugares y personas se guardan como marcas; lo demás, como cuenta.
    const auto k = TaskKind(save.task[i]);
    const int n = k == TaskKind::Talk || k == TaskKind::Places || k == TaskKind::Laugh ? __builtin_popcount(save.did[i]) : int(save.did[i]);
    return std::min(n, tasks[save.task[i] % taskKinds].count);
}
void Game::openLetter() {
    if (letterWaiting()) {
        vector<int> pool;
        for (int i = 0; i < taskKinds; i++)
            if (since(tasks[i].from) && (TaskKind(i) != TaskKind::Pet || save.pet))
                pool.push_back(i);
        Random dice{unsigned(today) * 2654435761u + 17};
        save.day = uint32_t(today);
        save.paid = 0;
        save.did = {};
        for (int i = 0; i < Save::taskCount; i++) {
            const int k = dice.pick(int(pool.size()));
            save.task[i] = uint8_t(pool[k]);
            pool.erase(pool.begin() + k);
        }
        if (save.guide >= 8)
            save.guide = -1;
        sideItems();
        sound(Sound::Good);
        spawn(perch + Y * 2, 40, 0xfff0c8, 3, .1f);
        remember();
    }
    parent = Page::Play;
    show(Page::Letter);
}
void Game::daily(TaskKind k, int bit) {
    if (!doing(k))
        return;
    for (int i = 0; i < Save::taskCount; i++) {
        if (save.task[i] != uint8_t(k) || save.paid >> i & 1)
            continue;
        const int before = taskDone(i), all = tasks[int(k)].count;
        if (bit >= 0)
            save.did[i] |= 1u << (bit & 31);
        else
            save.did[i]++;
        const int now = taskDone(i);
        if (now == before)
            return;
        dirty = true;
        if (now < all) {
            if (k != TaskKind::Jump || now % 5 == 0)
                announce(tasks[int(k)].text, std::to_string(now) + " de " + std::to_string(all), 0xffe1a0, 2.2f);
            return;
        }
        save.paid |= 1u << i;
        if (save.guide == tasks[int(k)].guide)
            save.guide = -1;
        const bool full = save.paid == 7;
        coin(full ? 25 : 10);
        sound(full ? Sound::Fanfare : Sound::Good);
        spawn(p + Y * 2, 40, gold, 4, .11f);
        announce(full ? "¡Carta completa!" : "Tarea del día hecha", full ? "25 monedas. Mañana la lechuza traerá otra" : "10 monedas para tu bolsa", gold, 4.5f);
        remember();
        return;
    }
}
void Game::dailyItems() {
    if (doing(TaskKind::Feathers) && world.place == Place::Courtyard)
        for (int i = 0; i < Save::taskCount; i++)
            if (save.task[i] == uint8_t(TaskKind::Feathers))
                for (int k = int(save.did[i]); k < 6; k++) {
                    Item it;
                    it.p = it.home = feathers[(save.day + uint32_t(k)) % featherCount];
                    it.phase = k * 1.1f;
                    it.kind = 6;
                    it.side = -1;
                    it.n = k;
                    items.push_back(it);
                }
    const auto& h = hides[save.day % 6];
    if (doing(TaskKind::Hide) && world.place == h.place) {
        Item it;
        it.p = it.home = h.p;
        it.kind = 7;
        it.side = -1;
        items.push_back(it);
    }
}
void Game::dailyFound(const Item& it) {
    if (it.kind == 7) {
        static const char* const words[] = {"«¡Jo! ¿Cómo me has visto? Si tenía los ojos cerrados.»", "«¡No vale! Me ha delatado la barriga.»", "«Llevo aquí desde el desayuno. ¿Hay merienda?»"};
        say({{Nobody, words[save.day % 3]}, {Nobody, "Tito, el hermano pequeño de Leo, sale corriendo a buscar otro escondite para mañana."}}, [this] { daily(TaskKind::Hide); });
    } else {
        sound(Sound::Card);
        daily(TaskKind::Feathers);
    }
}
// ---- Pociones libres ----
// Las 56 mezclas de tres ingredientes, sin contar el orden, se reparten entre las veinte pociones.
int Game::mixIndex(int a, int b, int c) {
    int v[] = {a, b, c}, n = 0;
    std::sort(v, v + 3);
    for (int i = 0; i < 6; i++)
        for (int j = i; j < 6; j++)
            for (int k = j; k < 6; k++, n++)
                if (i == v[0] && j == v[1] && k == v[2])
                    return n;
    return 0;
}
array<int, 3> Game::mixParts(int index) {
    int n = 0;
    for (int i = 0; i < 6; i++)
        for (int j = i; j < 6; j++)
            for (int k = j; k < 6; k++, n++)
                if (n == index)
                    return {i, j, k};
    return {0, 0, 0};
}
int Game::potionsKnown() const {
    int n = 0;
    for (auto v : save.mix)
        n += v > 0;
    return n;
}
void Game::takePart(int i) {
    if (!past(Stage::Potion)) {
        say({{Zarza, "Eso, después de clase. Primero se aprende y luego se explota."}});
        return;
    }
    if (pot.size() + carried.size() >= 3) {
        announce(pot.size() >= 3 ? "El caldero está lleno" : "Ya llevas bastante", pot.size() >= 3 ? "¡A beber!" : "Échalo todo en el caldero viejo", lilac, 2.2f);
        return;
    }
    carried.push_back(i);
    sound(Sound::Card, .7f);
    spawn(p + Y * 2.2f, 12, brewShelf[i], 2, .08f);
    if (pot.size() + carried.size() == 3)
        announce("Tres ingredientes", "Échalos en el caldero viejo", 0x9dffb8, 2.6f);
}
void Game::usePot() {
    if (save.guide == 6)
        save.guide = -1;
    if (!past(Stage::Potion)) {
        say({{Nobody, "Un caldero viejísimo. Hace «blup» y espera que lo saludes."}});
        return;
    }
    if (potBoil > 0)
        return;
    if (!carried.empty()) {
        for (int i : carried) {
            pot.push_back(i);
            spawn(oldPot + Y * 1.4f, 16, brewShelf[i], 3, .1f);
        }
        carried.clear();
        sound(Sound::Bubble, 1, int(pot.size()));
        if (pot.size() >= 3) {
            potBoil = 1.3f;
            sound(Sound::Boom, .4f);
            spawn(oldPot + Y * 1.5f, 50, 0xc79cff, 4, .16f);
        }
    } else if (pot.size() >= 3) {
        const int mix = mixIndex(pot[0], pot[1], pot[2]);
        pot.clear();
        drink(mix * 7 % Save::potionCount, mix);
    } else
        say({{Nobody, "El caldero viejo tiene hambre. Coge tres ingredientes de los tarros de la pared y échalos aquí."},
             {Nobody, "Valen repetidos. Lo que salga, saldrá: nadie ha encontrado aún las instrucciones."}});
}
void Game::drink(int which, int mix) {
    potion = which;
    potionLeft = potionTime = 100;
    laughed = 0;
    hiccup = 1;
    cast = 1;
    sound(Sound::Bubble, 1, 4);
    sound(Sound::Light);
    spawn(p + Y * 1.2f, 70, brewTones[which % 6], 5, .14f);
    const bool fresh = mix >= 0 && !save.mix[which];
    if (fresh) {
        save.mix[which] = uint8_t(mix + 1);
        coin(3);
    }
    if (mix >= 0)
        daily(TaskKind::Potion);
    announce(fresh ? "¡Poción nueva! " + string(potions[which].name) : potions[which].name, potions[which].text, brewTones[which % 6], 5);
    if (fresh && potionsKnown() == Save::potionCount) {
        coin(50);
        sound(Sound::Fanfare);
        announce("¡Las veinte pociones!", "Zarza te ha hecho un hueco en la vitrina: 50 monedas", gold, 6);
    }
    remember();
}
void Game::potionStep(float dt) {
    if (potBoil > 0) {
        potBoil -= dt;
        if (rng.pick(3) == 0 && world.place == Place::Dungeon)
            spawn(oldPot + Y * 1.3f, 2, brewTones[rng.pick(6)], 2, .12f, -1);
        if (potBoil <= 0)
            sound(Sound::Good);
    }
    // Quien se cruza contigo tras una poción se ríe.
    if (potionLeft > 0 && page == Page::Play && !dialog() && !travel.on) {
        for (auto& n : npcs)
            if (!(laughed >> n.who & 1) && (n.p - p).len() < 4.4f) {
                laughed |= 1u << n.who;
                n.wave = 1.6f;
                spawn(n.p + Y * 2.6f, 16, 0xffe15a, 2.4f, .1f);
                sound(Sound::Talk, .8f);
                if (!doing(TaskKind::Laugh))
                    announce(string("¡Ja, ja! ") + whoNames[n.who], potions[potion].remark, 0xffe15a, 3);
                daily(TaskKind::Laugh, n.who);
            }
    }
    if (potionLeft <= 0)
        return;
    potionLeft = std::max(0.f, potionLeft - dt);
    if (potionLeft <= 0) {
        spawn(p + Y * 1.2f, 40, lilac, 3, .12f);
        sound(Sound::Bubble, .8f);
        announce("¡Puf!", "Vuelves a ser tú. Más o menos", lilac, 2.4f);
        return;
    }
    const float beat = potionTime - potionLeft;
    auto every = [&](float s) { return int(beat / s) != int((beat - dt) / s); };
    auto add = [&](V3 at, V3 v, Color c, float life, float size, float fall) {
        if (particles.size() < 380)
            particles.push_back({at, v, c, life, life, size, fall});
    };
    const V3 low = p + V3{rng.range(-.3f, .3f), .15f, rng.range(-.3f, .3f)};
    if (potion == 9 && every(.14f))
        add(p + Y * 1.7f + at(fwd(yaw) * .4f), {rng.range(-.5f, .5f), rng.range(.6f, 1.4f), rng.range(-.5f, .5f)}, 0xbff4ff, 1.8f, rng.range(.06f, .17f), -.3f);
    if (potion == 10 && run > .1f && every(.04f)) {
        constexpr Color bow[] = {0xff5f6d, 0xffa23a, 0xffe15a, 0x7dffb0, 0x6fd8ff, 0xc79cff};
        const int k = int(beat * 25) % 6;
        add(p + Y * (.25f + k * .16f), {}, bow[k], 1.5f, .13f, 0);
    }
    if (potion == 19 && every(.06f))
        add(p + V3{rng.range(-.55f, .55f), 2.5f, rng.range(-.55f, .55f)}, {0, -3, 0}, 0x9fd8ff, .7f, .05f, 4);
    if (potion == 8 && run > .3f && every(.05f))
        add(low, {0, .4f, 0}, white, .5f, .1f, 0);
    if ((potion == 2 || potion == 15) && every(2.4f))
        sound(Sound::Hiccup, .8f);
    if (potion == 18 && (hiccup -= dt) <= 0) {
        hiccup = rng.range(1.8f, 3.4f);
        sound(Sound::Hiccup);
        if (grounded && control() && ride == Ride::None && sitting <= 0) {
            vy = 4.2f;
            grounded = false;
        }
    }
}
// ---- Carrito ----
int Game::stock(int slot) const {
    return slot < 2 ? (today * 2 + slot) % wearCount : wearCount + (today + slot) % treatCount;
}
string Game::goodName(int g) const {
    const auto& q = goods[g];
    switch (q.what) {
        case Act::Cape:
            return string("Capa ") + capeNames[q.id];
        case Act::Hat:
            return hatNames[q.id];
        case Act::Broom:
            return string("Escoba ") + broomNames[q.id];
        default:
            return treatNames[q.id];
    }
}
bool Game::sold(int g) const {
    return g < wearCount && save.bought >> g & 1;
}
void Game::buy(int slot) {
    if (save.guide == 7)
        save.guide = -1;
    const int g = stock(slot);
    const auto& q = goods[g];
    if (sold(g)) {
        say({{Canela, "Eso ya te lo llevaste. Mañana traigo otras cosas, si el carrito quiere."}});
        return;
    }
    if (g == wearCount + 2 && __builtin_popcountll(save.cards) == cardCount) {
        say({{Canela, "¿Un mapa? ¡Si ya los tienes todos! Guárdate las monedas."}});
        return;
    }
    if (save.coins < q.price) {
        say({{Canela, goodName(g) + ": " + std::to_string(q.price) + " monedas. Te faltan " + std::to_string(q.price - save.coins) + "."},
             {Canela, "La lechuza paga bien sus recados. Y las pociones nuevas también dan alguna moneda."}});
        return;
    }
    coin(-q.price);
    sound(Sound::Card);
    sound(Sound::Good);
    spawn(world.find(Kind::Cart, slot) ? world.find(Kind::Cart, slot)->p + Y * 1.5f : p + Y * 2, 40, gold, 3, .1f);
    if (g < wearCount) {
        save.bought |= 1u << g;
        auto& k = save.who.look;
        (q.what == Act::Cape ? k.cape : q.what == Act::Hat ? k.hat : k.broom) = q.id;
        announce("¡" + goodName(g) + "!", q.what == Act::Broom && !past(Stage::Broom) ? "La estrenarás cuando aprendas a volar" : "Ya puesto. Lo demás sigue en tu armario", gold, 4.5f);
    } else if (q.id == 0)
        drink(rng.pick(Save::potionCount));
    else if (q.id == 1) {
        fireworks = 6;
        announce("¡Mira arriba!", "Canela aplaude cada una", 0xff9ad8, 3);
    } else if (q.id == 3) {
        save.snacks = std::min(99, save.snacks + 5);
        announce("Cinco bayas brillantes", save.pet ? "Dáselas a tu mascota" : "Guárdalas para cuando tengas mascota", 0xffd1e4, 4);
    } else {
        save.guide = 9;
        announce("Mapa de un cromo", "Sigue la flecha lila hasta encontrarlo", lilac, 4);
    }
    remember();
}
// Lo que se cuenta por los pasillos: así se sabe qué hay hoy y dónde.
bool Game::gossip(int who) {
    if (who == Guardian || who == Portrait || who == Ghost || who == TheFarol || rng.pick(5) > 1)
        return false;
    vector<const char*> lines;
    if (letterWaiting())
        lines.push_back("Hay una lechuza dando vueltas sobre la fuente. Creo que busca a alguien. A ti, diría yo.");
    if (past(Stage::Potion) && who != Zarza)
        lines.push_back("¿Has visto lo que burbujea en la mazmorra? El caldero viejo acepta cualquier mezcla. ¡Cualquiera!");
    if (since(Stage::Bell) && who != Canela)
        lines.push_back("Hoy ha venido Canela con el carrito. Nunca para dos días en el mismo sitio.");
    if (past(Stage::Shots))
        lines.push_back("Junto al estadio hay un aro dorado que brilla. Dicen que cronometra a quien se atreve.");
    if (past(Stage::Match1) && who != Rayo)
        lines.push_back("Han repintado el marcador del estadio. La liga está que arde, y no por el dragón.");
    if (past(Stage::Shield))
        lines.push_back("En el Gran Salón han puesto una tarima. Allí se baten en duelo, y se ríen aún más.");
    if (save.pet)
        lines.push_back("Las bayas del invernadero vuelven a crecer cada día. A tu mascota le brillan los ojos.");
    if (past(Stage::Rest))
        lines.push_back("¿Ya has decorado tu cuarto? El mío tiene una silla. Bueno, media.");
    if (lines.empty())
        return false;
    say({{who, lines[size_t(rng.pick(int(lines.size())))]}});
    return true;
}
void Game::askDare(int i) {
    if (save.guide == i)
        save.guide = -1;
    constexpr int hosts[] = {Rayo, Rayo, Iria, Candil, Zarza, Pilar};
    static const char* const calls[] = {"¡Doce aros contra el reloj! Yo silbo y tú vuelas.", "Un minuto, una bola y todos los goles que puedas. ¡Dentro silbato!",
                                        "¡Suena la gramola! Pisa cada flecha cuando llegue a su círculo.", "Cuatro hechizos seguidos. La arena ya está cayendo. ¡Corre!",
                                        "Una poción, a toda prisa. Si explota, que sea rápido.", "Empiezan con dos notas y cada vez añaden otra. ¿Hasta dónde llegas?"};
    if (!since(dares[i].from)) {
        say({{Nobody, "Aquí se juega un reto, pero aún duerme. Se despertará al avanzar el curso."}});
        return;
    }
    say({{hosts[i], calls[i]}}, [this, i] { startDare(i); });
}
// ---- Dibujo de todo lo anterior ----
void Game::dailyThings(float t, const std::function<void(V3, float, Color)>& glow, const std::function<void(V3, float)>& shadow) {
    Mesh& m = mobile;
    constexpr Color medals[] = {0x8f7ad8, 0xd98a4e, 0xd5dcef, 0xffcf3f};
    for (int i = 0; i < dareSpots; i++)
        if (darePlaces[i].place == world.place && since(dares[i].from) && (darePlaces[i].p - camera.p).len2() < sq(60)) {
            const V3 q = darePlaces[i].p + Y * (2.55f + .07f * sinf(t * 2.2f + i));
            m.pose = Pose{q}.yaw(t * 1.3f);
            star(m, .25f, medals[save.medals[size_t(i)]], Luz);
            m.pose = {};
            glow(q, .8f, medals[save.medals[size_t(i)]]);
        }
    if (world.place == Place::Dungeon) {
        const bool ready = pot.size() >= 3;
        const Color c = potBoil > 0 ? brewTones[int(t * 9) % 6] : ready ? brewTones[mixIndex(pot[0], pot[1], pot[2]) * 7 % Save::potionCount % 6] : pot.empty() ? 0x9b7bff : brewShelf[pot.back()];
        cauldron(m, oldPot, .85f, c);
        glow(oldPot + Y * 1.5f, 2 + .3f * sinf(t * 5), c);
        for (int i = 0; i < 5; i++) {
            const float u = fmodf(t * (ready ? .8f : .4f) + i * .21f, 1);
            m.ball(oldPot + V3{.4f * sinf(i * 2.1f), 1.25f + u * 1.3f, .4f * cosf(i * 2.1f)}, V3{1, 1, 1} * (.11f * (1 - u)), tint(c, 1.2f), 6, 4, Luz);
        }
        for (size_t i = 0; i < pot.size(); i++) {
            m.pose = Pose{oldPot + at(fwd(t + i * TAU / 3) * .5f, 1.75f + .1f * sinf(t * 3 + i))}.yaw(t * 2).scaled(.7f);
            ingredientModel(m, pot[i], t);
            m.pose = {};
        }
    }
    if (page == Page::Play)
        for (size_t i = 0; i < carried.size(); i++) {
            const V3 q = p + at(fwd(t * 1.6f + i * TAU / 3) * .75f, 1.9f + .08f * sinf(t * 3 + i));
            m.pose = Pose{q}.yaw(t * 2);
            ingredientModel(m, carried[i], t);
            m.pose = {};
            glow(q, .55f, brewShelf[carried[i]]);
        }
    // Un humo de colores se escapa por la puerta de la mazmorra.
    if (world.place == Place::Lobby && past(Stage::Potion) && active() && rng.pick(9) == 0 && particles.size() < 200)
        if (const Spot* d = world.find(Kind::Door, int(Place::Dungeon)))
            particles.push_back({d->p + V3{rng.range(-.3f, .3f), .2f, rng.range(-1, 1)}, {rng.range(.1f, .5f), rng.range(.4f, .9f), 0}, brewTones[rng.pick(6)], 2.2f, 2.2f, .17f, -.1f});
    if (world.place != Place::Courtyard)
        return;
    // La lechuza: da vueltas con la carta, baja cuando te acercas y luego se echa una siesta.
    if (since(Stage::ToClass)) {
        const float k = letterWaiting() ? smooth(owlDown) : 1, a = t * .55f;
        const V3 high = V3{sinf(a) * 9, 8.5f + .8f * sinf(t * .7f), 14 - cosf(a) * 9}, q = mix(high, perch + Y * 1.74f, k);
        if ((q - camera.p).len2() < sq(90)) {
            m.pose = Pose{q}.yaw(k > .98f ? PI + .25f * sinf(t * .6f) : a + PI * .5f).scaled(1.15f);
            owl(m, t, 1 - smooth(sat((k - .85f) / .15f)), letterWaiting());
            m.pose = {};
            if (letterWaiting())
                glow(q + Y * .6f, 1.3f, 0xffe1a0);
        }
        if (letterWaiting() && k > .98f) {
            const V3 s = perch + Y * (3.5f + .1f * sinf(t * 3));
            m.pose = Pose{s}.yaw(t * 2);
            star(m, .26f, 0xffe1a0, Luz);
            m.pose = {};
        }
    }
    if (since(Stage::Bell) && (cartPlace(today) - camera.p).len2() < sq(50))
        for (int i = 0; i < cartSlots; i++) {
            const int g = stock(i);
            if (sold(g))
                continue;
            const auto& q = goods[g];
            const V3 at0 = cartSlot(today, i) + Y * 1.05f;
            m.pose = Pose{at0}.yaw(.4f * sinf(t * .9f + i));
            if (q.what == Act::Cape) {
                m.rod({0, 0, 0}, {0, .72f, 0}, .3f, .12f, capes[q.id], 10, Mate, true, .8f);
                m.cylinder({0, .74f, 0}, .14f, .06f, gold, 8, Oro);
            } else if (q.what == Act::Hat) {
                m.ball({0, .3f, 0}, {.24f, .26f, .24f}, wood, 9, 6, Madera);
                m.pose = m.pose.moved({0, .3f, 0}).scaled(.62f).yaw(PI);
                shopHat(m, q.id);
            } else if (q.what == Act::Broom) {
                m.pose = m.pose.moved({0, .55f, 0}).pitch(PI * .5f).scaled(.42f);
                broomstick(m, broomTones[q.id]);
            } else
                if (q.id == 3)
                    for (int k = 0; k < 5; k++)
                        m.ball(at(fwd(k * TAU / 5) * .14f, .16f + .12f * (k % 2)), {.1f, .1f, .1f}, 0xff4f8d, 7, 5, Luz);
                else
                    treat(m, q.id, t);
            m.pose = {};
            glow(at0 + Y * .4f, target >= 0 && target < int(world.spots.size()) && world.spots[size_t(target)].kind == Kind::Cart && world.spots[size_t(target)].id == i ? 1.3f : .6f, 0xffc070);
        }
    (void)shadow;
}
} // namespace magos
