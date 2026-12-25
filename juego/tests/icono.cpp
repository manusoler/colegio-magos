// Genera los iconos de la aplicación: el Farol con sombrero de noche estrellada.
#include "vista.h"
#include "modelos.h"
#include "egl.h"
using namespace magos;
int main(int argc, char**) {
    const bool adaptive = argc > 1;
    const int side = adaptive ? 432 : 192;
    DisplayTest display(side, side, 4);
    Scene stage;
    auto& m = stage.piece();
    m.face({0, 0, -4}, 40, 40, 0x4a2fa8, Luz);
    m.pose = Pose{{0, 0, -3}};
    m.rod({0, 0, 0}, {0, 0, .1f}, 2.5f, 2.5f, 0x7b52e0, 40, Luz);
    m.rod({0, 0, .1f}, {0, 0, .2f}, 2.05f, 2.05f, 0xffa9d6, 40, Luz);
    for (int i = 0; i < 9; i++) {
        m.pose = Pose{{sinf(i * 2.4f) * (1.5f + .12f * i), cosf(i * 2.4f) * (1.4f + .12f * i), -2.6f}};
        star(m, i % 3 ? .13f : .24f, cream, Luz);
    }
    m.pose = {};
    Render r;
    if (!r.init())
        return 1;
    r.reload(stage);
    r.inside = true;
    r.lamps[0] = {{1, 2, 4}, 12, 0xffd8a0, .9f};
    Mesh body, shade, glow;
    body.pose = Pose{{0, -.28f, 0}}.yaw(PI - .22f).scaled(.98f);
    lantern(body, 1.1f, 0xffb648, false);
    for (float s : {2.3f, 1.4f})
        glow.face({0, -.2f, -1.2f}, s * 2, s * 2, 0xffb648, Halo);
    Camera c;
    c.p = {0, .15f, 7};
    c.aim = {0, .05f, 0};
    c.fov = adaptive ? 38 : 25.5f;
    Screen s;
    s.size(side, side);
    display.bind();
    r.frame(c, s, body, shade, glow, {}, .6f);
    display.capture(adaptive ? "juego/android/res/drawable-nodpi/icono.png" : "juego/android/res/mipmap-xxxhdpi/farol.png");
}
