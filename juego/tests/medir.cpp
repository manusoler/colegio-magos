// Mide lo que cuesta cada lugar: milisegundos de CPU, triángulos, llamadas de dibujo y tiempo de carga.
#include "juego.h"
#include "egl.h"
#include <algorithm>
#include <chrono>
#include <memory>
using namespace magos;
static double now() {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
int main() {
    DisplayTest display(1280, 720);
    Render r;
    auto g = std::make_unique<Game>();
    g->init({});
    Screen s;
    s.size(1280, 720, 0);
    g->resize(s);
    if (!g->initGraphics(r))
        return 1;
    struct Case {
        const char* name;
        Stage stage;
        Place place;
        V3 p;
        float yaw;
        int mode; // 1 escoba, 2 partido.
    };
    const Case cases[] = {{"patio, castillo", Stage::ToClass, Place::Courtyard, {0, 0, 30}, 0, 0},
                          {"patio, hacia el sur", Stage::ToClass, Place::Courtyard, {0, 0, -8}, PI, 0},
                          {"bosque", Stage::Beasts, Place::Courtyard, {-24, 0, 130}, 3.6f, 0},
                          {"invierno", Stage::Dance, Place::Courtyard, {0, 0, 80}, 0, 0},
                          {"volando", Stage::Beasts, Place::Courtyard, {0, 35, 95}, 0, 1},
                          {"partido", Stage::Match1, Place::Courtyard, {31, 0, 136}, 0, 2},
                          {"Gran Salón", Stage::Banquet, Place::Hall, {0, 0, 16}, 0, 0},
                          {"vestíbulo", Stage::Wand, Place::Lobby, {0, 0, 7}, 0, 0},
                          {"biblioteca", Stage::Pixies, Place::Library, {0, 0, 9}, 0, 0}};
    printf("%-22s %8s %8s %8s %8s %9s %9s %7s\n", "lugar", "crear", "paso", "dibujo", "interfaz", "tri.fijos", "tri.móv.", "llam.");
    double total = 0;
    for (const auto& c : cases) {
        g->show(Page::Play);
        g->save.started = true;
        g->save.stage = c.stage;
        g->save.who.look.house = 2;
        g->talk.clear();
        g->talkAt = 0;
        const double t0 = now();
        g->enter(c.place, c.p, c.yaw);
        const double create = now() - t0;
        if (c.mode == 2)
            g->startMatch();
        if (c.mode == 1) {
            g->mount(true);
            g->p = c.p;
        }
        for (int i = 0; i < 30; i++)
            g->step(1.f / 60);
        display.bind();
        g->frame(r);
        vector<double> a, b, d;
        for (int i = 0; i < 150; i++) {
            double t = now();
            g->step(1.f / 60);
            a.push_back(now() - t);
            t = now();
            g->draw(g->time);
            b.push_back(now() - t);
            t = now();
            g->interface();
            d.push_back(now() - t);
        }
        display.bind();
        g->frame(r);
        // Tiempo de imagen con un dibujante por software: sirve para comparar el coste por píxel.
        vector<double> e;
        for (int i = 0; i < 9; i++) {
            const double t = now();
            r.frame(g->camera, g->screen, g->mobile, g->shadows, g->glows, g->ui, g->time);
            glFinish();
            e.push_back(now() - t);
        }
        auto mid = [](vector<double>& v) {
            std::sort(v.begin(), v.end());
            return v[v.size() / 2];
        };
        printf("%-22s %8.1f %8.3f %8.3f %8.3f %9d %9zu %7d %7.1f ms\n", c.name, create, mid(a), mid(b), mid(d), r.drawnTriangles, (g->mobile.indices.size() + g->glows.indices.size()) / 3, r.drawnParts, mid(e));
        total += mid(e);
    }
    printf("Suma de las imágenes: %.1f ms\n", total);
}
