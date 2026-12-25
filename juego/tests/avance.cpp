// Fotogramas del avance animado de la portada del repositorio (juego/tools/guia.sh).
#include "juego.h"
#include "egl.h"
#include <memory>
using namespace magos;
static void settle(Game& g, float seconds) {
    for (float t = 0; t < seconds; t += 1.f / 30)
        g.step(1.f / 30);
}
int main() {
    const int w = 960, h = 540;
    DisplayTest display(w, h);
    if (system("rm -rf build/avance && mkdir -p build/avance"))
        return 1;
    Render r;
    auto g = std::make_unique<Game>();
    g->init({});
    Screen s;
    s.size(w, h, 0);
    g->resize(s);
    if (!g->initGraphics(r))
        return 1;
    int n = 0;
    // Graba unos segundos a 15 imágenes por segundo mientras se avanza.
    auto film = [&](float seconds, bool walk = true, float turn = 0) {
        for (float t = 0; t < seconds; t += 1.f / 15) {
            if (walk)
                g->key(Key::Up, true);
            for (int k = 0; k < 4; k++)
                g->step(1.f / 60);
            g->camYaw += turn / 15;
            g->camHold = 9;
            g->title = g->noticeTime = 0;
            display.bind();
            g->frame(r);
            char name[64];
            snprintf(name, sizeof name, "build/avance/%03d.png", n++);
            display.capture(name);
        }
        g->key(Key::Up, false);
    };
    auto stage = [&](Stage st, Place place, V3 p, float yaw, float tilt = .24f) {
        g->talk.clear();
        g->talkAt = 0;
        g->save.started = true;
        g->save.stage = st;
        g->save.who.look.house = stepOf(st) > stepOf(Stage::Farol) ? 2 : -1;
        g->save.light = stepOf(st) > stepOf(Stage::Lesson);
        g->ride = Ride::None;
        g->travel = {};
        g->fade = 0;
        g->show(Page::Play);
        g->enter(place, p, yaw);
        g->camTilt = tilt;
        g->camHold = 9;
        g->dusk = g->duskNow();
        g->title = g->noticeTime = 0;
        settle(*g, .6f);
        g->title = g->noticeTime = 0;
    };
    auto fly = [&](V3 p, float yaw, float tilt = .24f) {
        g->mount(true);
        g->p = p;
        g->vel = at(fwd(yaw) * 9);
        g->yaw = g->camYaw = yaw;
        g->camTilt = tilt;
        g->camHold = 9;
        settle(*g, .5f);
        g->title = g->noticeTime = 0;
    };
    g->perform(Act::New, 0);
    g->perform(Act::Hair, 2);
    g->perform(Act::Extra, 3);
    g->perform(Act::Tone, 2);
    g->save.points = {41, 62, 88, 37};
    stage(Stage::Boat, Place::Courtyard, {0, 0, 24}, 0);
    g->p = {-120, lakeLevel, 108};
    settle(*g, .5f);
    film(2.2f);
    stage(Stage::Farol, Place::Hall, {0, 0, 14}, 0, .1f);
    film(2.2f);
    stage(Stage::Lesson, Place::Classroom, {0, 0, -2.6f}, 0);
    g->openTrace(starShape, Why::Lesson);
    settle(*g, .4f);
    for (int i = 0; i < 26; i++) {
        g->trace.done = i * 4;
        film(.05f, false);
    }
    stage(Stage::Rest, Place::Courtyard, {0, 0, 24}, 0);
    g->save.stage = Stage::Shots;
    fly({0, 26, 95}, 0, .3f);
    film(2.6f, true, .12f);
    stage(Stage::Match1, Place::Courtyard, {31, 0, 136}, 0);
    g->startMatch();
    settle(*g, 3);
    film(2.6f);
    g->flight = {};
    stage(Stage::Dance, Place::Courtyard, {0, 0, 34}, 0, .1f);
    film(2.2f);
    stage(Stage::Shield, Place::Courtyard, {-29, 0, 182}, 3.7f, .05f);
    g->wandLight = true;
    settle(*g, .3f);
    film(2.2f);
    printf("%d fotogramas\n", n);
    return 0;
}
