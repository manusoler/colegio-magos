// Pruebas del motor sin dibujar. Sin argumentos se ejecutan todas; con un nombre, solo esa parte:
// mundo, guardado, curso, derrotas, extras, azar, pantallas, sonido.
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
    for (int place = 0; place < int(Place::Count); place++) {
        World w;
        w.create(Place(place), {1, place % 4, stepOf(place == 5 ? Stage::Pixies : Stage::Beasts)});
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
    oldSaves();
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
        g = std::make_unique<Game>();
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
        a.leaveTo(Place::Courtyard);
        a.act(Kind::Board, 0);
        CHECK(g->page == Page::Board, "no se abre el tablón");
        a.tap(Act::Dare, i);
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
        for (g.sheet = 0; g.sheet <= chapterCount; g.sheet++) {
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
    if (on("azar"))
        for (unsigned i = 1; i <= 12; i++)
            monkey(i * 7919, 4);
    if (on("pantallas"))
        screenTests();
    if (on("sonido"))
        soundTests();
    printf("%d comprobaciones correctas%s%s\n", checks, only.empty() ? "" : ": ", only.c_str());
}
