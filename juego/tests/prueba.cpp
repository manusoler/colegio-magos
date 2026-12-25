// Pruebas del motor sin dibujar. Sin argumentos se ejecutan todas; con un nombre, solo esa parte:
// mundo, guardado, curso, derrotas, extras, diario, azar, pantallas, sonido.
#include "audio.h"
#include <memory>
#include <queue>
#include <tuple>
#include <unordered_map>
#include <zlib.h>
using namespace magos;
static int checks = 0;
#define CHECK(ok, ...)                                                                                       \
    do {                                                                                                     \
        checks++;                                                                                            \
        if (!(ok)) {                                                                                         \
            fprintf(stderr, "FALLO %s:%d ", __FILE__, __LINE__);                                             \
            fprintf(stderr, __VA_ARGS__);                                                                    \
            fprintf(stderr, "\n");                                                                           \
            exit(1);                                                                                         \
        }                                                                                                    \
    } while (0)
// Mapa de lo que se puede pisar desde un punto, con pasos de medio metro y altura.
struct Reach {
    static constexpr float cell = .5f;
    struct Node {
        V3 p;
        int from;
    };
    vector<Node> nodes;
    // Con destino, busca solo el camino hasta él; sin destino, todo lo alcanzable.
    int end = -1;
    Reach(const World& w, V3 start, const V3* goal = nullptr, float reach = 0, float climb = 0) {
        auto id = [&](V3 p) { return std::tuple<int, int, int>(lroundf(p.x / cell), lroundf(p.z / cell), lroundf(p.y / .4f)); };
        struct Open {
            float cost;
            int node;
            bool operator<(const Open& o) const { return cost > o.cost; }
        };
        std::priority_queue<Open> open;
        vector<float> walked{0};
        nodes.push_back({start, -1});
        open.push({0, 0});
        std::unordered_map<long, bool> used;
        auto key = [&](V3 p) {
            auto [a, b, c] = id(p);
            return long(a + 1000) * 4000000 + long(b + 1000) * 1000 + c;
        };
        used[key(start)] = true;
        while (!open.empty()) {
            const int i = open.top().node;
            open.pop();
            if (goal && (nodes[i].p - *goal).flat().len() < reach && fabsf(nodes[i].p.y - goal->y) < 1.5f) {
                end = i;
                return;
            }
            for (int k = 0; k < (climb > 0 ? 16 : 8); k++) {
                // Con saltos se salva también el hueco hasta un bloque.
                const float far = (k % 2 ? cell * 1.41421f : cell) * (k > 7 ? 2 : 1);
                V3 q = nodes[i].p + at(fwd(k * PI * .25f) * far);
                q.y = w.ground(q.flat(), nodes[i].p.y + climb);
                if ((climb <= 0 && nodes[i].p.y - q.y > stepHeight) || used[key(q)] || !w.free(q, bodyRadius + .04f))
                    continue;
                used[key(q)] = true;
                nodes.push_back({q, i});
                walked.push_back(walked[i] + far);
                open.push({walked.back() + (goal ? (q - *goal).flat().len() + 2 * fabsf(q.y - goal->y) : 0), int(nodes.size()) - 1});
            }
        }
    }
    int near(V3 to, float reach, float up = 1.5f) const {
        int best = -1;
        float d = reach;
        for (size_t i = 0; i < nodes.size(); i++) {
            const V3 v = nodes[i].p - to;
            if (fabsf(v.y) < up && v.flat().len() < d) {
                d = v.flat().len();
                best = int(i);
            }
        }
        return best;
    }
    vector<V3> path(int to) const {
        vector<V3> out;
        for (int i = to; i >= 0; i = nodes[i].from)
            out.push_back(nodes[i].p);
        std::reverse(out.begin(), out.end());
        return out;
    }
};
static void worldTests() {
    // El carrito cambia de sitio cada día; los otros lugares no dependen de él.
    for (int k = 0; k < int(Place::Count) + 2; k++) {
        const int place = k < int(Place::Count) ? k : 0, day = k < int(Place::Count) ? 0 : k - int(Place::Count) + 1;
        World w;
        w.create(Place(place), {1, place % 4, stepOf(place == 5 ? Stage::Pixies : Stage::Beasts), day});
        // El pasadizo se recorre con los bloques ya levitados.
        if (Place(place) == Place::Passage)
            for (const V3& b : blockTops)
                w.floor({b.x - 1.7f, b.z - .9f}, {b.x + 1.7f, b.z + .9f}, b.y, b.y);
        const V3 start = entries[place].p;
        CHECK(w.free(start, bodyRadius), "la entrada de %d está ocupada", place);
        const Reach r(w, start, nullptr, 0, Place(place) == Place::Passage ? .6f : 0);
        for (const auto& s : w.spots) {
            CHECK(r.near(s.p, s.reach - .15f) >= 0, "zona %d: no se llega a %d/%d", place, int(s.kind), s.id);
            if (s.kind == Kind::Door) {
                World to;
                to.create(Place(s.id), {1, 0, stepOf(Stage::End)});
                CHECK(to.free(s.arrive, bodyRadius), "puerta %d->%d: llegada ocupada", place, s.id);
                CHECK(fabsf(to.ground(s.arrive.flat(), s.arrive.y) - s.arrive.y) < .05f, "llegada en el aire");
            }
        }
        for (int i = 0; i < cardCount; i++)
            if (int(cardSpots[i].place) == place && !cardSpots[i].high)
                CHECK(r.near(cardSpots[i].p - Y, 1, .9f) >= 0, "no se llega al cromo %d", i);
        size_t vertices = 0, indices = 0;
        for (auto& s : w.scene.pieces) {
            vertices += s.mesh.vertices.size();
            indices += s.mesh.indices.size();
            for (auto& v : s.mesh.vertices)
                CHECK(std::isfinite(v.p.len2()), "vértice no válido");
        }
        printf("%s: %zu puntos pisables, %zu triángulos\n", placeNames[place], r.nodes.size(), indices / 3);
        CHECK(indices / 3 < 420000, "demasiados triángulos");
    }
    // Un escalón alto detiene; la escalera sube; desde la terraza no se cae a través de la barandilla.
    World w;
    w.create(Place::Courtyard, {});
    V3 p{12, 0, -23.8f};
    w.separate(p, bodyRadius);
    CHECK(p.z > -23.7f, "la terraza no frena");
    CHECK(w.ground({0, -30}, 1.8f) == 1.8f && w.ground({0, -30}, 0) == 0, "alturas de la terraza");
}
// Partidas hechas con la versión 0.1.0: se abren y siguen donde estaban.
static void oldSaves() {
    for (auto name : {"0.1-faroles", "0.1-final"}) {
        FILE* f = fopen((string("juego/tests/partidas/") + name).c_str(), "rb");
        CHECK(f, "falta la partida %s", name);
        vector<uint8_t> data(4096);
        data.resize(fread(data.data(), 1, data.size(), f));
        fclose(f);
        Save s;
        CHECK(s.unpack(data), "no se abre %s", name);
        CHECK(s.started && s.who.name == "Begoña" && s.light && s.who.look.house == 2 && s.points[2] == 90 && s.cards == 0x2a5, "%s cambia al abrirse", name);
        CHECK(s.stage == (string(name) == "0.1-final" ? Stage::Rest : Stage::Torches), "etapa de %s", name);
    }
}
static void saveTests() {
    Save s;
    s.started = true;
    s.who = {"Begoña", {3, 4, 5, 3, 2}};
    s.stage = Stage::Torches;
    s.points = {10, 200, 3000, 4};
    s.cards = 0x82a5000003;
    s.progress = 5;
    s.wand = 2;
    s.help = 1;
    s.goals = 31;
    s.wins = 4;
    s.race = 712;
    s.taken = 0xfff;
    s.sided = 0x0f1;
    s.sideBits[3] = 0x2a;
    s.medals = {3, 2, 1, 0, 1, 2};
    s.pet = 3;
    s.follow = 9;
    s.who.look.cape = 4;
    s.who.look.hat = 2;
    s.who.look.broom = 3;
    s.coins = 345;
    s.day = 20812;
    s.guide = 9;
    s.paid = 5;
    s.task = {1, 6, 11};
    s.did = {3, 70000, 2};
    s.bought = 0x41;
    s.mix[7] = 56;
    s.torches = 0x15;
    s.light = true;
    s.music = false;
    s.invert = true;
    s.turn = 2;
    s.place = 1;
    s.p = {-12.34f, .8f, 20.5f};
    s.yaw = -2.5f;
    const auto data = s.pack();
    Save o;
    CHECK(o.unpack(data), "no se lee lo guardado");
    CHECK(o.who.name == "Begoña" && o.who.look.house == 2 && o.who.look.extra == 3 && o.points == s.points &&
              o.cards == s.cards && o.torches == s.torches && o.light && !o.music && o.sound && o.invert && o.turn == 2 &&
              o.place == 1 && (o.p - s.p).len() < .02f && fabsf(o.yaw - s.yaw) < .01f && o.stage == s.stage,
          "el guardado cambia");
    CHECK(o.pack() == data, "el guardado no es estable");
    CHECK(o.progress == 5 && o.wand == 2 && o.help == 1 && o.goals == 31 && o.wins == 4 && o.race == 712 && o.taken == s.taken && o.sided == s.sided &&
              o.sideBits == s.sideBits && o.medals == s.medals && o.pet == 3 && o.follow == 9 && o.who.look.cape == 4 && o.who.look.hat == 2 && o.who.look.broom == 3,
          "se pierde lo del curso completo");
    CHECK(o.coins == 345 && o.day == 20812 && o.guide == 9 && o.paid == 5 && o.task == s.task && o.did == s.did && o.bought == 0x41 && o.mix == s.mix, "se pierde el día a día");
    oldSaves();
    // Una partida de la 1.0, sin el bloque del día a día, recibe monedas por lo que ya había hecho.
    {
        auto old = vector<uint8_t>(data.begin(), data.end() - 4);
        for (size_t i = 4; i < old.size();) {
            const size_t size = 3 + old[i + 1] + 256 * size_t(old[i + 2]);
            if (old[i] >= 10)
                old.erase(old.begin() + long(i), old.begin() + long(i + size));
            else
                i += size;
        }
        const uint32_t sum = uint32_t(crc32(0, old.data(), uInt(old.size())));
        for (int i = 0; i < 4; i++)
            old.push_back(uint8_t(sum >> (8 * i)));
        Save x;
        CHECK(x.unpack(old) && x.sided == s.sided && x.coins == 10 * 5 + 5 * 9 && !x.day && x.guide < 0, "partida de la 1.0: %d monedas", x.coins);
    }
    for (size_t i = 0; i < data.size(); i++) {
        auto bad = data;
        bad[i] ^= 1 << (i % 8);
        Save x;
        CHECK(!x.unpack(bad), "acepta un byte dañado en %zu", i);
        CHECK(!x.unpack({data.begin(), data.begin() + i}), "acepta un guardado cortado");
        CHECK(x.pack() == Save().pack(), "un guardado malo deja restos");
    }
    // Un bloque desconocido, de una versión posterior, se salta.
    auto later = vector<uint8_t>(data.begin(), data.end() - 4);
    later.insert(later.end(), {99, 3, 0, 1, 2, 3});
    const uint32_t crc = uint32_t(crc32(0, later.data(), uInt(later.size())));
    for (int i = 0; i < 4; i++)
        later.push_back(uint8_t(crc >> (8 * i)));
    CHECK(o.unpack(later) && o.points == s.points, "no salta bloques nuevos");
    Random rnd;
    for (int k = 0; k < 20000; k++) {
        vector<uint8_t> noise(rnd.pick(90));
        for (auto& b : noise)
            b = uint8_t(rnd.next());
        Save x;
        x.unpack(noise);
    }
}
// Alguien que juega solo con toques.
struct Player {
    std::unique_ptr<Game> g = std::make_unique<Game>();
    float dt;
    float played = 0;
    bool reopening = false;
    int reopened = 0;
    explicit Player(float d, const vector<uint8_t>& state = {}) : dt(d) {
        g->fixedDay = true;
        g->today = 20811;
        g->init(state);
        g->rebuild();
    }
    void tick() {
        g->step(dt);
        g->interface();
        g->sounds.clear();
        played += dt;
        CHECK(std::isfinite(g->p.len2()) && g->p.y > (g->ride == Ride::Boat ? -1.1f : -.01f), "posición no válida");
        if (g->page == Page::Play && !g->travel.on && g->ride == Ride::None) {
            const V3 c = g->camera.p;
            for (const auto& s : g->world.solids)
                if (s.opaque && c.y > s.lo && c.y < s.hi)
                    CHECK(s.push(c.flat(), .05f).len2() == 0 || g->camDist < .7f, "cámara dentro de una pared en %.1f %.1f %.1f", c.x, c.y, c.z);
        }
    }
    void wait(float s) {
        for (float t = 0; t < s; t += dt)
            tick();
    }
    const Button* button(Act a, int arg = 0) const {
        for (auto& b : g->buttons)
            if (b.act == a && b.arg == arg)
                return &b;
        return nullptr;
    }
    void tap(Act a, int arg = 0, bool now = false) {
        if (!now)
            tick();
        const Button* b = button(a, arg);
        CHECK(b, "no está el botón %d/%d en la página %d (etapa %d, viaje %d, diálogo %d, montura %d, objetivo %d, minuto %.1f)", int(a), arg, int(g->page), int(g->save.stage), g->travel.on, g->dialog(), int(g->ride), g->target, played / 60);
        const V p = b->p;
        g->touch(0, 1, p.x, p.z);
        tick();
        g->touch(1, 1, p.x, p.z);
        tick();
    }
    // Mantiene pulsado un botón mientras «on».
    void hold(Act a, int id, bool on) {
        bool held = false;
        for (auto& f : g->fingers)
            held = held || f.id == id;
        if (on && !held) {
            if (const Button* b = button(a))
                g->touch(0, id, b->p.x, b->p.z);
        } else if (!on && held)
            g->touch(1, id, 0, 0);
    }
    // Lleva la palanca hacia una dirección del mundo.
    void steer(V dir, float power = 1) {
        const V thumb{g->screen.L + 160, g->screen.B - 150};
        bool held = false;
        for (auto& f : g->fingers)
            held = held || (f.id == 7 && f.which == Act::Move);
        if (!held) {
            g->touch(1, 7, 0, 0);
            g->touch(0, 7, thumb.x, thumb.z);
        }
        for (auto& f : g->fingers)
            if (f.id == 7)
                f.origin = thumb;
        const V f = fwd(g->camYaw), d = dir.unit() * power, q = thumb + V{dot(d, f.right()), -dot(d, f)} * 80;
        g->touch(2, 7, q.x, q.z);
    }
    void release() {
        for (int id : {5, 6, 7})
            g->touch(1, id, 0, 0);
    }
    void talk() {
        for (int i = 0; i < 90 && g->dialog(); i++) {
            wait(.1f);
            if (g->dialog())
                tap(Act::Next);
        }
        CHECK(!g->dialog(), "un diálogo no termina");
    }
    void arrive() {
        for (int i = 0; i < 2000 && g->travel.on; i++)
            tick();
        CHECK(!g->travel.on, "el viaje no termina");
        wait(.2f);
        talk();
    }
    void walk(V3 to, float reach, float power = 1) {
        vector<V3> path;
        size_t at = 0;
        float spent = 0, plan = 0;
        const bool stairs = !g->world.movers.empty();
        while ((g->p - to).flat().len() > reach || fabsf(g->p.y - to.y) > 1.5f) {
            if (path.empty() || at >= path.size() || (stairs && plan > .4f) || plan > 12) {
                const Reach r(g->world, g->p, &to, reach, g->world.place == Place::Passage ? .6f : 0);
                // Entre dos descansillos la escalera puede no llegar: se espera a que pare.
                CHECK(r.end >= 0 || (stairs && spent < 60), "sin camino a %.1f %.1f %.1f desde %.1f %.1f %.1f en %d", to.x, to.y, to.z, g->p.x, g->p.y, g->p.z, int(g->world.place));
                if (r.end < 0) {
                    release();
                    tick();
                    spent += dt;
                    continue;
                }
                path = r.path(r.end);
                at = 0;
                plan = 0;
            }
            while (at < path.size() && (path[at] - g->p).flat().len() < .5f && path[at].y < g->p.y + .55f)
                at++;
            if (at < path.size() && g->grounded && path[at].y - g->p.y > 1.15f) {
                path.clear(); // Se ha caído de un bloque.
                tick();
                spent += dt;
                continue;
            }
            if (at >= path.size()) {
                if ((g->p - to).flat().len() > reach + .6f)
                    path.clear();
                else {
                    steer((to - g->p).flat(), power);
                    tick();
                    spent += dt;
                }
            } else {
                // Se salta desde parado y, en el aire, no se va a por el bloque siguiente.
                const bool rise = path[at].y > g->p.y + .55f;
                steer((path[at] - g->p).flat(), rise && !g->grounded && g->vy < 0 ? .01f : power);
                hold(Act::Jump, 5, path[at].y > g->p.y + .55f && g->grounded && (path[at] - g->p).flat().len() < 1.5f);
                tick();
            }
            spent += dt;
            plan += dt;
            CHECK(spent < 200, "atasco en %.1f %.1f %.1f yendo a %.1f %.1f %.1f, zona %d", g->p.x, g->p.y, g->p.z, to.x, to.y, to.z, int(g->world.place));
            if (g->dialog() || g->page != Page::Play || g->travel.on)
                break;
        }
        release();
        for (float t = 0; t < .25f && g->page == Page::Play; t += dt)
            tick();
    }
    // Se acerca a un sitio y pulsa el botón de acción.
    void act(Kind k, int id, float power = 1) {
        for (int tries = 0; tries < 60; tries++) {
            const Spot* s = g->world.find(k, id);
            CHECK(s, "falta el sitio %d/%d en la zona %d", int(k), id, int(g->world.place));
            const Spot spot = *s;
            // Los duendes solo se dejan coger cuando se paran.
            if (k == Kind::Pixie) {
                bool still = false;
                for (auto& c : g->critters)
                    still = still || (c.id == id && c.to.len2() == 0 && c.rest > .8f);
                if (!still) {
                    wait(.2f);
                    tries -= played < 1e5f;
                    continue;
                }
            }
            walk(spot.p, spot.reach - .3f, power);
            if (g->dialog() || g->page != Page::Play)
                return;
            for (int i = 0; i < 30 && g->target >= 0 && (g->world.spots[g->target].kind != k || g->world.spots[g->target].id != id); i++) {
                g->yaw = (spot.p - g->p).flat().dir();
                tick();
            }
            if (g->target >= 0 && g->world.spots[g->target].id == id && g->world.spots[g->target].kind == k) {
                tick();
                if (!button(Act::Use))
                    continue;
                tap(Act::Use, 0, true);
                return;
            }
        }
        const Spot* s = g->world.find(k, id);
        CHECK(false, "no aparece el botón de acción para %d/%d en %.1f %.1f %.1f (alcance %.1f); estoy en %.1f %.1f %.1f, objetivo %d, firme %d", int(k), id, s->p.x, s->p.y, s->p.z, s->reach,
              g->p.x, g->p.y, g->p.z, g->target, g->grounded);
    }
    void draw(float wobble, float stride) {
        CHECK(g->page == Page::Trace, "no se abre el dibujo");
        wait(.1f);
        auto path = g->trace.path;
        Random rnd{99};
        bool first = true;
        V last;
        for (float i = 0; i < path.size() - 1 + stride; i += stride) {
            V p = Game::tracePoint(path[std::min(size_t(i), path.size() - 1)], g->screen);
            p += V{rnd.range(-wobble, wobble), rnd.range(-wobble, wobble)};
            g->touch(first ? 0 : 2, 3, p.x, p.z);
            first = false;
            last = p;
            tick();
        }
        g->touch(1, 3, last.x, last.z);
        CHECK(g->trace.won > 0, "un buen dibujo no vale (figura %d): %s, %.0f de %zu", g->trace.shape, g->trace.word.c_str(), g->trace.done, path.size());
        while (g->page == Page::Trace && g->trace.won > 0)
            tick();
    }
    void brew() {
        const auto& r = recipes[g->brew.recipe];
        wait(.2f);
        for (int part : r.parts)
            tap(Act::Ingredient, part);
        CHECK(g->brew.step == 1 && g->brew.misses == 0, "los ingredientes no valen");
        const V c{(g->screen.L + g->screen.R) * .5f, (g->screen.T + g->screen.B) * .5f + 60};
        float a = 0;
        for (int i = 0; i < 4000 && g->brew.step == 1; i++) {
            const V q = c + fwd(a) * 90;
            g->touch(i ? 2 : 0, 2, q.x, q.z);
            a += dt * 8;
            tick();
        }
        g->touch(1, 2, c.x, c.z);
        CHECK(g->brew.step == 2, "no se termina de remover");
        for (int i = 0; i < 4000 && g->page == Page::Brew && g->brew.done <= 0; i++) {
            const float x = g->brew.needle < 1 ? g->brew.needle : 2 - g->brew.needle;
            if (fabsf(x - (r.color + .5f) / 6) < .04f && g->brew.shake <= 0)
                tap(Act::StopColor);
            else
                tick();
        }
        CHECK(g->brew.done > 0, "la poción no sale");
        while (g->page == Page::Brew)
            tick();
    }
    void dancing() {
        while (g->page == Page::Dance) {
            const int n = g->dance.next;
            int due = -1;
            for (int i = n; i < Game::danceNotes && i < n + 3; i++)
                if (!g->dance.state[size_t(i)] && fabsf(Game::danceTime(i) - g->dance.clock - dt) < dt * 1.5f + .01f)
                    due = i;
            if (due >= 0)
                tap(Act::Pad, Game::danceLane(due));
            else
                tick();
        }
        CHECK(g->dance.hits >= 26, "el baile no reconoce los pasos: %d", g->dance.hits);
    }
    void singing(int most) {
        while (g->page == Page::Simon) {
            if (!g->simon.listening || g->simon.done > 0) {
                tick();
                continue;
            }
            const auto tune = g->simon.tune;
            // En el reto se falla a propósito al llegar lejos.
            const bool fail = int(tune.size()) > most;
            for (int n : tune) {
                tap(Act::Pad, fail ? (n + 1) % 4 : n);
                wait(.05f);
                if (fail)
                    break;
            }
        }
    }
    void fly(V3 to, float near) {
        for (float spent = 0; (g->p + Y - to).len() > near; spent += dt) {
            CHECK(spent < 90, "no llega volando a %.1f %.1f %.1f, está en %.1f %.1f %.1f", to.x, to.y, to.z, g->p.x, g->p.y, g->p.z);
            const V3 d = to - g->p - Y;
            const float flat = d.flat().len();
            if (flat > .4f)
                steer(d.flat(), std::min(1.f, flat / 5));
            else
                steer(V{0, 1}, .01f);
            hold(Act::Jump, 5, d.y > .7f);
            hold(Act::Dive, 6, d.y < -.7f);
            tick();
            if (g->ride != Ride::Broom)
                break;
        }
        release();
    }
    // Partido, tiros y aros con los mismos botones que en pantalla.
    void sport() {
        const Sport kind = g->flight.sport;
        float since = 0;
        for (float spent = 0; g->flight.sport == kind && g->page == Page::Play && !g->dialog(); spent += dt) {
            CHECK(spent < 400, "el juego %d no termina", int(kind));
            auto& f = g->flight;
            since += dt;
            V3 to = f.ball;
            if (kind == Sport::Rings)
                to = f.rings[size_t(f.ring)].p;
            else if (f.holder == 0) {
                to = hoop(true, 1) + V3{0, -2, 7};
                if ((g->p + Y - hoop(true, 1)).flat().len() < 12 && since > .6f) {
                    since = 0;
                    release();
                    if (button(Act::Use))
                        tap(Act::Use, 0, true);
                    continue;
                }
            } else if (f.holder > 0) {
                const auto& h = f.crew[size_t(f.holder)];
                if (h.team == 1 && (h.p - g->p).len() < 3.4f && since > .6f && button(Act::Use)) {
                    since = 0;
                    release();
                    tap(Act::Use, 0, true);
                    continue;
                }
                if (h.team == 0)
                    to = arena + V3{7, 7, -22};
            }
            if (f.spark && f.holder != 0)
                to = f.sparkAt;
            const V3 d = to - g->p - Y;
            if (d.flat().len() > .3f)
                steer(d.flat(), std::min(1.f, std::max(.3f, d.flat().len() / 6)));
            hold(Act::Jump, 5, d.y > 1.6f);
            hold(Act::Dive, 6, d.y < -1.6f);
            tick();
        }
        release();
    }
    void leaveTo(Place to) {
        for (int i = 0; i < 4 && g->world.place != to; i++) {
            act(Kind::Door, int(hop(g->world.place, to)));
            arrive();
        }
        CHECK(g->world.place == to, "no se llega a la zona %d", int(to));
    }
    // Atiende lo que haya en pantalla. Falso si toca caminar.
    bool screen(int most = 99) {
        if (g->travel.on) {
            arrive();
            return true;
        }
        if (g->dialog()) {
            talk();
            return true;
        }
        switch (g->page) {
            case Page::Quiz:
                tap(Act::Answer, g->question % 3);
                return true;
            case Page::Wands:
                tap(Act::Wand, 1);
                return true;
            case Page::Trace:
                draw(10, 1.7f);
                return true;
            case Page::Brew:
                brew();
                return true;
            case Page::Dance:
                dancing();
                return true;
            case Page::Simon:
                singing(most);
                return true;
            case Page::Jokes:
                for (int i = 0; i < 3; i++)
                    if (strstr(Game::punchText(g->joke, i), "¡")) {
                        tap(Act::Joke, i);
                        break;
                    }
                return true;
            case Page::Ending:
                tap(Act::Back);
                return true;
            default:
                break;
        }
        if (g->flight.sport != Sport::None) {
            sport();
            return true;
        }
        return false;
    }
    // Guardar y volver a abrir en otro proceso.
    void reopen() {
        g->pause();
        const auto data = g->save.pack();
        const Stage stage = g->save.stage;
        const V3 p = g->p;
        const Screen s = g->screen;
        const int day = g->today;
        g = std::make_unique<Game>();
        g->fixedDay = true;
        g->today = day;
        g->init(data);
        g->resize(s);
        CHECK(!g->unreadable && g->save.stage == stage, "se pierde la etapa");
        wait(.2f);
        tap(Act::Continue);
        arrive();
        reopened++;
        CHECK((g->p - p).flat().len() < 1.5f, "se pierde la posición: %.1f %.1f %.1f en vez de %.1f %.1f %.1f", g->p.x, g->p.y, g->p.z, p.x, p.y, p.z);
    }
    // Sigue la flecha de la misión hasta el final del curso.
    void follow(Stage last, int house) {
        Stage before = Stage::Count;
        int same = 0;
        while (g->save.stage != last || g->dialog() || g->travel.on || g->page != Page::Play) {
            CHECK(++same < 60, "la etapa %d no avanza", int(g->save.stage));
            if (g->page == Page::Houses) {
                wait(.5f);
                if (g->chosen != house)
                    tap(Act::PickHouse, house);
                tap(Act::PickHouse, house);
                continue;
            }
            if (screen())
                continue;
            CHECK(g->page == Page::Play, "página inesperada %d", int(g->page));
            if (g->save.stage != before) {
                same = 0;
                before = g->save.stage;
                if (reopening && g->ride == Ride::None)
                    reopen();
                if (screen())
                    continue;
            }
            if (g->ride == Ride::Boat) {
                steer((dock - g->p).flat(), house % 2 ? 1 : .02f);
                for (float spent = 0; !g->travel.on; spent += dt) {
                    CHECK(spent < 90, "la barca no llega: %.1f %.1f", g->p.x, g->p.z);
                    if (house % 2)
                        steer((dock - g->p).flat());
                    tick();
                }
                release();
                continue;
            }
            if (g->save.stage == Stage::Forest && !g->wandLight) {
                tap(Act::Spell);
                continue;
            }
            V3 to;
            CHECK(g->goal(to), "la etapa %d no tiene guía en la zona %d", int(g->save.stage), int(g->world.place));
            if (g->save.stage == Stage::Forest && g->world.place == Place::Courtyard) {
                walk({to.x, 0, to.z}, 3.2f);
                same -= same > 0;
                continue;
            }
            const Spot* best = nullptr;
            for (const auto& s : g->world.spots)
                if (!best || (s.p - to).len2() < (best->p - to).len2())
                    best = &s;
            const Spot spot = *best;
            const bool shy = spot.kind == Kind::Beast;
            act(spot.kind, spot.id, shy ? .5f : 1);
        }
    }
};
static void course(float dt, int house, bool reopening) {
    Player a(dt);
    a.reopening = reopening;
    a.g->resize({});
    a.wait(.3f);
    a.tap(Act::New);
    a.tap(Act::Rename);
    for (int i = 0; i < 4; i++)
        a.tap(Act::Erase);
    for (char c : string("BEGO"))
        a.tap(Act::Letter, c);
    a.tap(Act::Letter, 'N' + 256);
    a.tap(Act::Letter, 'A');
    a.tap(Act::Accept);
    CHECK(a.g->save.who.name == "Begoña", "nombre: %s", a.g->save.who.name.c_str());
    a.tap(Act::Hair, 1);
    a.tap(Act::Skin, -1);
    a.tap(Act::Begin);
    a.arrive();
    a.follow(Stage::ToHall, house);
    // Las puertas cerradas lo cuentan y no dejan pasar.
    a.act(Kind::Door, int(Place::Lobby));
    a.talk();
    CHECK(a.g->world.place == Place::Courtyard, "entra antes de tiempo");
    a.follow(Stage::End, house);
    CHECK(a.g->save.who.look.house == house && a.g->save.light, "casa o hechizo perdidos");
    CHECK(!reopening || a.reopened > 25, "solo se ha reabierto %d veces", a.reopened);
    const auto& q = a.g->save.points;
    printf("Curso completo a %.0f imágenes/s con la casa del %s en %.1f minutos. Puntos: %d %d %d %d. Partidos ganados: %d\n", 1 / dt, houses[house].name,
           a.played / 60, q[0], q[1], q[2], q[3], a.g->save.wins);
}
// Perder no corta el curso: se repite con más ayuda y, a la segunda, la historia sigue.
static void defeats() {
    for (Stage s : {Stage::Match1, Stage::Match2, Stage::Match3}) {
        Player a(1.f / 60);
        a.g->resize({});
        auto& g = *a.g;
        g.save.started = true;
        g.save.light = true;
        g.save.stage = s;
        g.save.who.look.house = 0;
        g.save.p = {31, 0, 140};
        a.tick();
        a.tap(Act::Continue);
        a.arrive();
        for (int i = 0; i < 3; i++) {
            CHECK(g.save.stage == s && g.save.help == i, "derrota %d en la etapa %d", i, int(s));
            a.act(Kind::Person, Rayo);
            a.talk();
            CHECK(g.flight.sport == Sport::Match, "no empieza el partido");
            a.wait(1);
            g.flight.score[0] = 0;
            g.flight.score[1] = 500;
            g.flight.left = .1f;
            a.wait(.3f);
            a.talk();
            a.arrive();
        }
        CHECK(stepOf(g.save.stage) == stepOf(s) + 1 && g.save.help == 0, "tras perder no sigue la historia");
    }
    // Quien no toca nada tampoco sufre una goleada absurda.
    int lost = 0;
    for (int i = 0; i < 9; i++) {
        Player a(1.f / 60);
        a.g->resize({});
        auto& g = *a.g;
        g.rng = Random{unsigned(i * 911 + 5)};
        g.save.started = true;
        g.save.stage = i < 3 ? Stage::Match1 : i < 6 ? Stage::Match2 : Stage::Match3;
        g.save.who.look.house = 0;
        g.show(Page::Play);
        g.enter(Place::Courtyard, {31, 0, 140}, 0);
        g.startMatch();
        int mine = 0, other = 0;
        while (g.flight.sport == Sport::Match) {
            mine = g.flight.score[0];
            other = g.flight.score[1];
            a.tick();
        }
        printf("Sin tocar nada: %d a %d\n", mine, other);
        lost += other - mine > 130;
    }
    CHECK(lost == 0, "goleada");
}
// Todo lo de fuera de la historia: encargos, retos, premios y cromos.
static void extras() {
    Player a(1.f / 60);
    a.g->resize({});
    a.g->save.started = true;
    a.g->save.light = true;
    a.g->save.stage = Stage::End;
    a.g->save.who.look.house = 1;
    a.g->save.p = {0, 0, 24};
    a.wait(.2f);
    a.tap(Act::Continue);
    a.arrive();
    auto& g = a.g;
    constexpr Place homes[] = {Place::Courtyard, Place::Hall, Place::Classroom, Place::Courtyard, Place::Lobby, Place::Lobby,
                               Place::Library, Place::Courtyard, Place::Dungeon, Place::Greenhouse, Place::Courtyard, Place::Tower};
    auto settle = [&] {
        while (a.screen())
            ;
    };
    for (int i = 0; i < Save::sideCount; i++) {
        a.leaveTo(homes[i]);
        for (int k = 0; k < 40 && !(g->save.sided >> i & 1); k++) {
            settle();
            if (!g->sideOpen(i)) {
                CHECK(g->sideOffered(i), "el encargo %d no se ofrece", i);
                a.act(Kind::Person, sides[i].giver);
                settle();
                continue;
            }
            CHECK(g->save.follow == i, "la guía no señala el encargo %d", i);
            V3 to;
            CHECK(g->sideGoal(i, to), "el encargo %d no tiene guía en la zona %d", i, int(g->world.place));
            const Spot* near = nullptr;
            for (const auto& s : g->world.spots)
                if ((s.kind == Kind::Person || s.kind == Kind::Door) && (s.p - to).len() < .1f)
                    near = &s;
            if (near) {
                const Spot s = *near;
                a.act(s.kind, s.id);
            } else if (to.y > 4) {
                a.tap(Act::Ride);
                a.fly({g->p.x, to.y, g->p.z}, 1.5f);
                a.fly(to, 1.6f);
                a.fly({0, 12, 30}, 1.5f);
                a.fly({0, 1.8f, 30}, 1);
                a.tap(Act::Ride);
                CHECK(g->ride == Ride::None, "no se puede bajar de la escoba");
                a.wait(1);
            } else
                a.walk({to.x, 0, to.z}, 1.2f);
            a.wait(.1f);
            settle();
        }
        CHECK(g->save.sided >> i & 1, "el encargo %d (%s) no termina", i, sides[i].title);
        settle();
        if (i == 4)
            a.reopen();
    }
    CHECK(g->save.pet && g->save.who.look.hat == 4 && g->save.who.look.broom == 3, "faltan premios");
    // Los retos del tablón.
    for (int i = 0; i < Save::dareCount; i++) {
        // El cartel marca el camino y el reto empieza en su sitio.
        a.leaveTo(Place::Courtyard);
        a.act(Kind::Board, 0);
        CHECK(g->page == Page::Board, "no se abre el cartel");
        a.tap(Act::Guide, i);
        CHECK(g->page == Page::Play && g->save.guide == i, "el cartel no marca el camino");
        a.leaveTo(darePlaces[i].place);
        V3 there;
        CHECK(g->errand(there) && (there - darePlaces[i].p).len() < .1f, "la flecha no lleva al reto %d", i);
        a.act(Kind::Dare, i);
        a.talk();
        CHECK(g->save.guide < 0, "la señal sigue puesta");
        while (g->page != Page::Result)
            CHECK(a.screen(6), "el reto %d se para en la página %d", i, int(g->page));
        printf("Reto «%s»: %s, medalla %d\n", dares[i].title, g->resultText.c_str(), g->resultMedal);
        CHECK(g->resultMedal > 0, "un buen intento no da medalla en el reto %d", i);
        a.tap(Act::Back);
    }
    // Los cuarenta cromos, los últimos en escoba.
    for (int place : {0, 1, 3, 5, 6, 7, 8, 4, 2, 9}) {
        a.leaveTo(Place(place));
        for (int i = 0; i < cardCount; i++)
            if (int(cardSpots[i].place) == place && !(g->save.cards >> i & 1)) {
                const V3 c = cardSpots[i].p;
                if (cardSpots[i].high) {
                    if (g->ride == Ride::None)
                        a.tap(Act::Ride);
                    a.fly({g->p.x, 52, g->p.z}, 1.5f);
                    a.fly({c.x, 52, c.z}, 1.5f);
                    a.fly(c, 1.9f);
                } else
                    a.walk(c - Y, 1);
                a.wait(.3f);
                CHECK(g->save.cards >> i & 1, "cromo %d", i);
            }
        if (g->ride == Ride::Broom) {
            a.fly({g->p.x, 52, g->p.z}, 1.5f);
            a.fly({0, 52, 30}, 1.5f);
            a.fly({0, 1.8f, 30}, 1);
            a.tap(Act::Ride);
            a.wait(1);
        }
    }
    CHECK(__builtin_popcountll(g->save.cards) == cardCount, "faltan cromos");
    // Armario con todo ganado y visita a las otras salas.
    a.leaveTo(Place::Common);
    a.act(Kind::Wardrobe, 0);
    CHECK(g->page == Page::Wardrobe, "no se abre el armario");
    for (Act k : {Act::Cape, Act::Hat, Act::Broom, Act::Pet})
        for (int i = 0; i < 8; i++)
            a.tap(k, 1);
    a.tap(Act::Back);
    for (int i = 0; i < 4; i++) {
        a.act(Kind::Frame, 0);
        a.arrive();
    }
    CHECK(g->guest < 0, "no se vuelve a la sala propia");
    a.reopen();
    printf("Encargos, retos y cromos completos en %.1f minutos\n", a.played / 60);
}
// Pociones libres, carta de la lechuza y carrito, siempre yendo al sitio.
// Mascota, habitación, duelos y liga, jugados con toques en su sitio.
static void hobbyTests() {
    Save s;
    s.started = true;
    s.stage = Stage::End;
    s.light = true;
    s.who.look.house = 1;
    s.pet = 1;
    s.paid = 7;
    s.day = 20811;
    s.place = 0;
    s.coins = 60;
    Player a(1.f / 60, s.pack());
    auto& g = a.g;
    a.wait(.2f);
    a.tap(Act::Continue);
    a.arrive();
    auto quiet = [&] { // Sin recados que paguen monedas a mitad de una cuenta.
        g->save.day = uint32_t(g->today);
        g->save.paid = 7;
    };
    quiet();
    // Bayas: dos por maceta y día.
    a.leaveTo(Place::Greenhouse);
    for (int i = 0; i < berryCount; i++) {
        a.act(Kind::Berry, i);
        CHECK(g->save.snacks == 2 * i + 2, "la maceta %d no da bayas: %d", i, g->save.snacks);
    }
    a.act(Kind::Berry, 0);
    CHECK(g->save.snacks == 6, "una maceta da bayas dos veces el mismo día");
    g->today++;
    CHECK(g->berryReady(0), "las bayas no vuelven a crecer");
    quiet();
    // Caricias, crecimiento y trucos.
    const float small = g->petSize();
    a.leaveTo(Place::Courtyard);
    a.walk({6, 0, 40}, 1);
    for (int i = 0; i < 2; i++) {
        a.wait(2);
        a.act(Kind::Pet, 1);
    }
    CHECK(g->save.love[1] == 8 && g->save.snacks == 4 && g->petSize() > small, "la mascota no crece: %d, %d", g->save.love[1], g->save.snacks);
    for (int k = 0; k < 3; k++) {
        a.act(Kind::Trick, 0);
        a.talk();
        if (k)
            CHECK(g->page == Page::Play && !g->knowsTrick(k), "aprende el truco %d sin cariño", k);
        g->save.love[1] = 40;
        if (g->page != Page::Trace) {
            a.act(Kind::Trick, 0);
            a.talk();
        }
        a.draw(8, 1.7f);
        a.wait(.3f);
        CHECK(g->knowsTrick(k), "no aprende el truco %d", k);
        g->save.love[1] = k == 0 ? 8 : 20;
    }
    // Habitación: probar no cuesta, poner sí, y lo que falta no se fía.
    a.leaveTo(Place::Common);
    a.leaveTo(Place::Room);
    for (int i = 0; i < decorSlots; i++) {
        g->save.coins = 20;
        quiet();
        a.act(Kind::Slot, i);
        CHECK(g->page == Page::Decor && g->decorSlot == i, "no se abre el hueco %d", i);
        a.tap(Act::Style, 1);
        CHECK(g->save.coins == 20 && !g->save.decor[size_t(i)], "probar cambia la habitación");
        a.tap(Act::PlaceDecor);
        CHECK(g->page == Page::Play && !g->save.coins && g->save.decor[size_t(i)] == 1 && g->ownsDecor(i, 1), "no se coloca el hueco %d", i);
        a.act(Kind::Slot, i);
        a.tap(Act::Style, 1);
        g->perform(Act::PlaceDecor, 0);
        CHECK(g->page == Page::Decor && g->save.decor[size_t(i)] == 1 && !g->ownsDecor(i, 2), "se compra sin monedas");
        a.tap(Act::Back);
    }
    a.act(Kind::Trophies, 0);
    CHECK(g->dialog(), "la estantería no dice nada");
    a.talk();
    a.reopen();
    CHECK(g->world.place == Place::Room && g->save.decor[0] == 1 && g->save.tricks == 7 && g->save.love[1] == 20, "se pierde la afición al reabrir");
    // Torneo de duelos: los seis rivales, y una derrota sin castigo.
    a.leaveTo(Place::Hall);
    quiet();
    const int coins = g->save.coins;
    a.act(Kind::Duel, 0);
    a.talk();
    CHECK(g->page == Page::Trace && g->trace.why == Why::Club, "no empieza el duelo");
    for (float t = 0; g->page == Page::Trace; t += a.dt) {
        CHECK(t < 120, "un duelo sin tocar nada no termina");
        a.tick();
    }
    a.talk();
    CHECK(g->save.duel == 0 && g->save.coins == coins + 3 && g->potionLeft > 0, "perder un duelo no sale como debe");
    for (int i = 0; i < duelRanks + 1; i++) {
        a.act(Kind::Duel, 0);
        a.talk();
        while (g->page == Page::Trace)
            a.draw(8, 1.7f);
        a.talk();
        CHECK(g->save.duelWins == i + 1 && g->save.duel == std::min(i + 1, duelRanks), "duelo %d mal contado: %d, %d", i, g->save.duelWins, g->save.duel);
    }
    // Una temporada y el comienzo de otra. Contra cada casa se juega dos veces.
    a.leaveTo(Place::Courtyard);
    array<int, houseCount> met{};
    for (int i = 0; i < leagueRounds; i++) {
        quiet();
        a.act(Kind::League, 0);
        a.talk();
        CHECK(g->flight.sport == Sport::Match && g->flight.league >= 0 && g->flight.league != 1, "no empieza la jornada %d", i);
        met[size_t(g->flight.league)]++;
        a.sport();
        const int mine = g->flight.score[0], other = g->flight.score[1];
        a.talk();
        CHECK(g->save.round == i + 1, "la jornada %d no cuenta (%d a %d)", i, mine, other);
        int sum = 0, diff = 0;
        for (int k = 0; k < houseCount; k++) {
            sum += g->save.leaguePoints[size_t(k)];
            diff += g->save.leagueDiff[size_t(k)];
        }
        CHECK(sum >= 4 * (i + 1) && sum <= 6 * (i + 1) && !diff, "la clasificación no cuadra: %d puntos, %d", sum, diff);
    }
    CHECK(met[0] == 2 && met[2] == 2 && met[3] == 2, "calendario desigual");
    printf("Liga: %d %d %d %d puntos, %d copas\n", g->save.leaguePoints[0], g->save.leaguePoints[1], g->save.leaguePoints[2], g->save.leaguePoints[3], g->save.cups);
    CHECK(g->save.cups == (g->table_()[0] == 1), "la copa no va a quien gana");
    a.reopen();
    a.act(Kind::League, 0);
    a.talk();
    CHECK(g->save.season == 1 && g->save.round == 0 && g->flight.league >= 0, "no empieza otra temporada");
    printf("Mascota, habitación, duelos y liga en %.1f minutos\n", a.played / 60);
}
static void dailyTests() {
    // Todas las mezclas dan algo y las veinte pociones se pueden descubrir.
    uint32_t all = 0;
    for (int i = 0; i < 56; i++) {
        const auto q = Game::mixParts(i);
        CHECK(Game::mixIndex(q[2], q[0], q[1]) == i, "mezcla %d", i);
        all |= 1u << (i * 7 % Save::potionCount);
    }
    CHECK(all == (1u << Save::potionCount) - 1, "hay pociones imposibles");
    Player a(1.f / 60);
    a.g->resize({});
    a.g->save.started = true;
    a.g->save.light = true;
    a.g->save.stage = Stage::End;
    a.g->save.who.look.house = 1;
    a.g->save.p = {0, 0, 24};
    a.wait(.2f);
    a.tap(Act::Continue);
    a.arrive();
    auto& g = a.g;
    auto settle = [&] {
        while (a.screen(5))
            ;
    };
    a.leaveTo(Place::Dungeon);
    for (int which = 0; which < Save::potionCount; which++) {
        int mix = 0;
        while (mix * 7 % Save::potionCount != which)
            mix++;
        for (int part : Game::mixParts(mix)) {
            a.act(Kind::Shelf, part);
            settle();
        }
        CHECK(g->carried.size() == 3, "no se cogen los ingredientes");
        a.act(Kind::Cauldron, 0);
        a.wait(1.5f);
        a.act(Kind::Cauldron, 0);
        CHECK(g->potion == which && g->potionLeft > 90 && g->save.mix[size_t(which)] == mix + 1, "la poción %d no hace efecto", which);
        a.wait(2);
        settle();
    }
    CHECK(g->potionsKnown() == Save::potionCount && g->save.coins >= 60 + 50, "monedas de las pociones: %d", g->save.coins);
    a.leaveTo(Place::Lobby); // Se sale con el efecto puesto.
    CHECK(g->potionLeft > 0, "la poción se pasa al salir");
    g->save.pet = 1;
    // Un mes de cartas: cada tarea se puede cumplir yendo a su sitio.
    uint32_t seen = 0;
    for (int day = 0; day < 30 && seen != (1u << taskKinds) - 1; day++) {
        g->today = 20811 + day;
        a.leaveTo(Place::Lobby);
        a.leaveTo(Place::Courtyard);
        CHECK(g->letterWaiting(), "no hay carta nueva");
        a.act(Kind::Mail, 0);
        CHECK(g->page == Page::Letter && !g->letterWaiting(), "no se abre la carta");
        a.tap(Act::Back);
        for (int i = 0; i < Save::taskCount; i++) {
            const int k = g->save.task[size_t(i)];
            if (seen >> k & 1 || g->save.paid >> i & 1)
                continue;
            seen |= 1u << k;
            const int before = g->save.coins;
            if (tasks[k].guide >= 0) {
                a.leaveTo(Place::Courtyard);
                a.act(Kind::Mail, 0);
                a.tap(Act::Guide, tasks[k].guide);
                CHECK(g->save.guide == tasks[k].guide, "la carta no marca el camino");
            }
            for (int tries = 0; tries < 60 && !(g->save.paid >> i & 1); tries++) {
                settle();
                if (g->page == Page::Result) {
                    a.tap(Act::Back);
                    continue;
                }
                const auto kind = TaskKind(k);
                V3 to;
                if (kind == TaskKind::Potion || (kind == TaskKind::Laugh && g->potionLeft <= 0)) {
                    a.leaveTo(Place::Dungeon);
                    for (int n = 0; n < 3; n++) {
                        a.act(Kind::Shelf, n);
                        settle();
                    }
                    a.act(Kind::Cauldron, 0);
                    a.wait(1.5f);
                    a.act(Kind::Cauldron, 0);
                } else if (kind == TaskKind::Talk || kind == TaskKind::Laugh) {
                    a.leaveTo(Place::Courtyard);
                    constexpr int who[] = {Brezo, Nora, Bruno, Pilar, Leo};
                    a.act(Kind::Person, who[tries % 5]);
                } else if (kind == TaskKind::Jump) {
                    a.tap(Act::Jump);
                    a.wait(1);
                } else if (kind == TaskKind::Hide) {
                    // Se busca a pie por donde dice la pista.
                    if (g->errand(to)) {
                        const Spot* best = nullptr;
                        for (const auto& s : g->world.spots)
                            if (s.kind == Kind::Door && (s.p - to).len() < .1f)
                                best = &s;
                        CHECK(best, "la pista no lleva a una puerta");
                        a.act(Kind::Door, best->id);
                    } else
                        for (const auto& it : vector<Item>(g->items))
                            if (it.kind == 7)
                                a.walk(it.p, 1.2f);
                } else if (kind == TaskKind::Places) {
                    constexpr Place there[] = {Place::Hall, Place::Lobby, Place::Library};
                    a.leaveTo(there[tries % 3]);
                } else if (kind == TaskKind::Feathers) {
                    a.leaveTo(Place::Courtyard);
                    CHECK(g->errand(to), "no hay flecha a las plumas");
                    a.walk({to.x, 0, to.z}, 1.2f);
                    a.wait(.1f);
                } else if (kind == TaskKind::Pet) {
                    a.leaveTo(Place::Courtyard);
                    a.walk({6, 0, 40}, 1);
                    a.wait(2);
                    a.act(Kind::Pet, 1);
                } else if (kind == TaskKind::Duel) {
                    a.leaveTo(Place::Hall);
                    a.act(Kind::Duel, 0);
                } else if (kind == TaskKind::League) {
                    a.leaveTo(Place::Courtyard);
                    a.act(Kind::League, 0);
                } else {
                    a.leaveTo(darePlaces[tasks[k].guide].place);
                    a.act(Kind::Dare, tasks[k].guide);
                }
            }
            CHECK(g->save.paid >> i & 1 && g->save.coins > before, "la tarea %d (%s) no se cobra", k, tasks[k].text);
            settle();
            if (g->page == Page::Result)
                a.tap(Act::Back);
        }
    }
    CHECK(seen == (1u << taskKinds) - 1, "hay tareas que no salen en un mes: %x", seen);
    a.reopen();
    // El carrito: en cuatro días enseña toda la ropa; sin monedas no se compra nada.
    g->save.coins = 0;
    g->save.paid = 7;
    for (int day = 0; day < 6; day++) {
        g->today = 21000 + day;
        a.leaveTo(Place::Lobby);
        a.leaveTo(Place::Courtyard);
        for (int slot = 0; slot < cartSlots; slot++) {
            const int good = g->stock(slot);
            if (day == 0) {
                const uint32_t before = g->save.bought;
                a.act(Kind::Cart, slot);
                a.talk();
                CHECK(g->save.coins == 0 && g->save.bought == before, "compra sin monedas");
            }
            g->save.coins = 100;
            const bool had = g->sold(good);
            a.act(Kind::Cart, slot);
            a.wait(.1f);
            CHECK(g->save.coins == (had ? 100 : 100 - goods[good].price) || g->dialog(), "precio de %s", g->goodName(good).c_str());
            settle();
            g->save.coins = 0;
            g->save.guide = -1;
        }
        a.act(Kind::Person, Canela);
        settle();
    }
    CHECK(g->save.bought == 0xff, "no se puede comprar todo: %x", g->save.bought);
    CHECK(g->unlocked(Act::Hat, 7) && g->unlocked(Act::Cape, 9) && g->unlocked(Act::Broom, 6), "lo comprado no llega al armario");
    printf("Día a día: pociones, cartas y carrito en %.1f minutos\n", a.played / 60);
}
static void traceTests() {
    Player a(1.f / 60);
    a.g->resize({});
    a.g->show(Page::Play);
    auto point = [&](int i) { return Game::tracePoint(a.g->trace.path[i], a.g->screen); };
    // Levantar el dedo o salirse no vale; empezar lejos no cuenta como fallo.
    a.g->openTrace(starShape, Why::Torch, 0);
    a.g->touch(0, 1, 5, 5);
    a.g->touch(1, 1, 5, 5);
    CHECK(a.g->trace.misses == 0 && !a.g->trace.drawing, "empezar lejos");
    a.g->touch(0, 1, point(0).x, point(0).z);
    for (int i = 0; i < 30; i++)
        a.g->touch(2, 1, point(i).x, point(i).z);
    a.g->touch(1, 1, point(30).x, point(30).z);
    CHECK(a.g->trace.misses == 1 && a.g->trace.won == 0, "levantar el dedo");
    a.g->touch(0, 1, point(0).x, point(0).z);
    for (int i = 0; i < 20; i++)
        a.g->touch(2, 1, point(i).x, point(i).z);
    a.g->touch(2, 1, point(20).x - 400, point(20).z);
    CHECK(a.g->trace.misses == 2, "salirse");
    a.g->touch(3, 0, 0, 0);
    // Ir directo al final, que en la estrella coincide con el principio, tampoco.
    a.g->touch(0, 1, point(0).x, point(0).z);
    a.g->touch(1, 1, point(0).x, point(0).z);
    CHECK(a.g->trace.won == 0, "un toque no es una estrella");
    a.g->back();
    CHECK(a.g->page == Page::Play, "un farol se puede dejar");
    a.g->openTrace(0, Why::Practice);
    a.g->key(Key::Accept, true);
    a.wait(5);
    CHECK(a.g->page == Page::Play, "dibujar con teclado");
}
static void monkey(unsigned seed, float minutes) {
    Player a(1.f / 40);
    a.g->resize({});
    Random rnd{seed};
    auto& g = *a.g;
    g.save.started = true;
    g.save.light = true;
    g.save.stage = Stage(rnd.pick(int(Stage::Count)));
    g.save.who.look.house = rnd.pick(4);
    g.save.place = rnd.pick(int(Place::Count));
    g.save.p = entries[g.save.place].p;
    g.perform(Act::Continue, 0);
    for (int i = 0; i < int(minutes * 60 * 40); i++) {
        if (rnd.pick(6) == 0) {
            const int id = rnd.pick(4), what = rnd.pick(12);
            const float x = rnd.range(0, g.screen.w), y = rnd.range(0, g.screen.h);
            g.touch(what < 4 ? 0 : what < 6 ? 1 : what < 11 ? 2 : 3 + rnd.pick(2), id, x, y);
        }
        if (rnd.pick(9) == 0)
            g.key(Key(rnd.pick(int(Key::Count))), rnd.pick(2));
        if (rnd.pick(900) == 0)
            g.pause();
        a.tick();
        if (g.page == Page::Home)
            g.perform(Act::Continue, 0);
        if (!g.travel.on && g.page == Page::Play && g.ride == Ride::None) {
            CHECK(g.p.x >= g.world.lo.x - .01f && g.p.x <= g.world.hi.x + .01f && g.p.z >= g.world.lo.z - .01f && g.p.z <= g.world.hi.z + .01f, "fuera del mundo");
            CHECK(g.p.y < 60, "demasiado alto: %.1f", g.p.y);
        }
        if (i % 400 == 0) {
            Save s;
            g.remember();
            CHECK(s.unpack(g.save.pack()), "guardado no válido");
        }
    }
}
static void screenTests() {
    struct Size {
        int w, h, l, r;
    };
    for (Size z : {Size{1280, 720, 0, 0}, {2400, 1080, 90, 0}, {2400, 1080, 90, 90}, {1024, 768, 0, 0}, {1600, 1200, 0, 0}, {800, 480, 0, 0}, {2160, 1080, 0, 60}}) {
        Player a(1.f / 60);
        auto& g = *a.g;
        Screen s;
        s.size(z.w, z.h, z.l, z.r);
        g.resize(s);
        g.save.started = true;
        g.save.light = true;
        g.save.cards = (uint64_t(1) << cardCount) - 1;
        g.save.taken = 0xfff;
        g.save.who = {"Wwwwwwwwwwww", {0, 0, 0, 0, 1}};
        g.save.stage = Stage::Banquet;
        g.save.task = {1, 5, 11};
        g.save.mix.fill(20);
        g.target = 0;
        auto check = [&](int page) {
            for (size_t i = 0; i < g.buttons.size(); i++) {
                const auto& b = g.buttons[i];
                CHECK(b.p.x - b.half.x > s.L - 1 && b.p.x + b.half.x < s.R + 1 && b.p.z - b.half.z > s.T - 1 && b.p.z + b.half.z < s.B + 1,
                      "%dx%d página %d: botón %d/%d fuera", z.w, z.h, page, int(b.act), b.arg);
                CHECK(std::min(b.half.x, b.half.z) * 2 >= 54, "página %d: botón %d pequeño", page, int(b.act));
                for (size_t j = 0; j < i; j++) {
                    const auto& c = g.buttons[j];
                    CHECK(fabsf(b.p.x - c.p.x) >= b.half.x + c.half.x - 2 || fabsf(b.p.z - c.p.z) >= b.half.z + c.half.z - 2,
                          "%dx%d página %d: se pisan %d/%d y %d/%d", z.w, z.h, page, int(b.act), b.arg, int(c.act), c.arg);
                }
            }
        };
        for (int page = 0; page <= int(Page::Result); page++) {
            if (Page(page) == Page::Trace)
                g.openTrace(2, Why::Duel, 1, 16);
            g.resultTitle = dares[1].title;
            g.page = Page(page);
            g.interface();
            CHECK(g.buttons.size() > 0, "página %d sin botones", page);
            check(page);
        }
        // Variantes con otros botones: pociones, diario, vuelo y partido.
        g.page = Page::Diary;
        for (g.sheet = 0; g.sheet <= chapterCount + 1; g.sheet++) {
            g.interface();
            check(100 + g.sheet);
        }
        g.sheet = 3;
        g.page = Page::Album;
        g.interface();
        check(110);
        g.save.stage = Stage::End;
        g.openBrew(1, true);
        for (g.brew.step = 0; g.brew.step < 3; g.brew.step++) {
            g.interface();
            check(120 + g.brew.step);
        }
        g.page = Page::Play;
        g.world.place = Place::Courtyard;
        g.target = 0;
        g.interface();
        check(130);
        g.mount(true);
        g.interface();
        check(131);
        g.startMatch(true);
        g.flight.holder = 0;
        g.interface();
        check(132);
        g.startShots(true);
        g.flight.holder = 0;
        g.interface();
        check(133);
        g.startRings(true);
        g.interface();
        check(134);
    }
}

static void soundTests() {
    auto g = std::make_unique<Game>();
    g->init({});
    auto mixer = std::make_unique<Mixer>();
    int16_t block[384];
    int loudest = 0;
    for (int e = 0; e <= int(Sound::Hiccup); e++) {
        g->sound(Sound(e), 1, Sound(e) == Sound::Note ? 72 : 0);
        mixer->sync(*g);
        int most = 0;
        for (int i = 0; i < 60; i++) {
            mixer->produce(block, 384);
            for (int v : block)
                most = std::max(most, abs(v));
        }
        CHECK(most > 300, "el sonido %d no suena", e);
        loudest = std::max(loudest, most);
    }
    CHECK(loudest < 31000, "satura: %d", loudest);
    g->save.music = false;
    mixer->sync(*g);
    for (int i = 0; i < 400; i++)
        mixer->produce(block, 384);
    CHECK(mixer->muted(), "no llega al silencio");
    for (int v : block)
        CHECK(abs(v) < 40, "queda ruido");
}
int main(int argc, char** argv) {
    const string only = argc > 1 ? argv[1] : "";
    auto on = [&](const char* name) { return only.empty() || only == name; };
    if (on("mundo"))
        worldTests();
    if (on("guardado"))
        saveTests();
    if (on("curso")) {
        // Cada casa por separado: «curso 2» juega solo con esa.
        const int one = argc > 2 ? atoi(argv[2]) : -1;
        if (one <= 0)
            traceTests();
        for (int house = 0; house < houseCount; house++)
            if (one < 0 || one == house)
                course(house == 1 ? 1.f / 24 : house == 3 ? 1.f / 120 : 1.f / 60, house, house == 2);
    }
    if (on("derrotas"))
        defeats();
    if (on("extras"))
        extras();
    if (on("diario"))
        dailyTests();
    if (on("aficion"))
        hobbyTests();
    if (on("azar"))
        for (unsigned i = 1; i <= 12; i++)
            monkey(i * 7919, 4);
    if (on("pantallas"))
        screenTests();
    if (on("sonido"))
        soundTests();
    printf("%d comprobaciones correctas%s%s\n", checks, only.empty() ? "" : ": ", only.c_str());
}
