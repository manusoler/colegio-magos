#include "juego.h"
namespace magos {
namespace {
constexpr Color deep = 0x1d1445, panelTop = 0x3b2a80, panelLow = 0x271b5c, rim = 0x8f78e6, soft = 0xcfc2ff, dimText = 0xa99be0;
class Paint {
    Game& g;
    Canvas& out;
    Screen s;
    float cx, cy;

  public:
    Paint(Game& a) : g(a), out(a.ui), s(a.screen), cx((s.L + s.R) * .5f), cy((s.T + s.B) * .5f) {}
#include "pincel.inc"
    void label(float x, float y, const string& t, float size, Color c, float max = 2000, float align = .5f, int alpha = 255) {
        text(x, y, t.c_str(), size, c, max, alpha, align);
    }
    // Rótulo con sombra, legible sobre la escena.
    void bold(float x, float y, const string& t, float size, Color c, float max = 2000, float align = .5f, int alpha = 255) {
        text(x, y + size * .07f, t.c_str(), size, deep, max, alpha * 4 / 5, align);
        text(x, y, t.c_str(), size, c, max, alpha, align);
    }
    bool pressed(Act a, int v) const {
        for (const auto& f : g.fingers)
            if (f.id >= 0 && f.which == a && f.arg == v)
                return true;
        return false;
    }
    bool hot(Act a, float x, float y, float w, float h, int v = 0) {
        g.buttons.push_back({a, v, {x, y}, {w * .5f, h * .5f}});
        return g.focus == int(g.buttons.size()) - 1;
    }
    void panel(float x, float y, float w, float h, float r = 30, int alpha = 238) {
        round(x, y + 6, w, h, r, deep, alpha * 2 / 5);
        round(x, y, w, h, r, rim, alpha);
        round(x, y, w - 6, h - 6, r - 3, panelTop, alpha, panelLow);
    }
    void button(Act a, float x, float y, float w, float h, const string& name, bool main = false, int v = 0, float size = 32) {
        const bool lit = hot(a, x, y, w, h, v), in = pressed(a, v);
        const float r = std::min(h * .5f, 30.f);
        if (lit)
            round(x, y, w + 14, h + 14, r + 7, white, 230);
        round(x, y + 6, w, h, r, deep, 190);
        y += in ? 4 : 0;
        round(x, y, w, h, r, main ? 0xffe9a0 : rim);
        round(x, y, w - 6, h - 6, r - 3, main ? 0xffd45a : 0x5d46b8, 255, main ? 0xff9f2e : 0x43309a);
        label(x, y, name, size, main ? 0x4a2410 : white, w - 34);
    }
    void circle(Act a, float x, float y, float r, Color c, int v = 0) {
        const bool in = pressed(a, v), lit = hot(a, x, y, r * 2, r * 2, v);
        if (lit)
            disk(x, y, r + 7, white, 230);
        disk(x, y + 4, r, deep, 130);
        disk(x, y, r, rim, 235);
        disk(x, y, r - 4, in ? tint(c, 1.25f) : c, 225);
    }
    void starIcon(float x, float y, float r, Color c) { star2(x, y, r, c); }
    void crest(float x, float y, float r, int house) {
        const auto& h = houses[house];
        round(x, y, r * 2.1f, r * 2.1f, r * .5f, gold);
        round(x, y, r * 1.92f, r * 1.92f, r * .43f, h.main, 255, h.dark);
        emblem(house, [&](V a, V b, V c, Color k) {
            auto q = [&](V v) { return V{x + v.x * r * .74f, y - v.z * r * .74f}; };
            tri(q(a), q(b), q(c), k);
        });
    }
    // Reparte un texto en líneas. Con «shown» solo aparecen los primeros caracteres.
    float wrapped(float x, float y, const string& t, float size, Color c, float w, float step, size_t shown = 9999, float align = 0) {
        string line;
        size_t used = 0;
        auto flush = [&] {
            const size_t start = used;
            used += line.size();
            string part = line;
            if (used > shown) {
                size_t n = shown > start ? shown - start : 0;
                while (n > 0 && n < part.size() && (uint8_t(part[n]) & 0xc0) == 0x80)
                    n--;
                part.resize(n);
            }
            // Con la frase a medias se conserva el sitio de la línea entera.
            const float full = width(line.c_str(), size);
            text(x - full * align, y, part.c_str(), size, c, 2000, 255, 0);
            y += step;
            line.clear();
        };
        size_t i = 0;
        while (i < t.size()) {
            size_t e = t.find(' ', i);
            if (e == string::npos)
                e = t.size();
            const string word = t.substr(i, e - i), next = line.empty() ? word : line + ' ' + word;
            if (!line.empty() && width(next.c_str(), size) > w)
                flush();
            line = line.empty() ? word : line + ' ' + word;
            i = e + 1;
        }
        if (!line.empty())
            flush();
        return y;
    }
    void shade(int alpha) { rect(s.w * .5f, s.h * .5f, s.w, s.h, deep, alpha); }

    void home() {
        gradient(s.w * .5f, s.h * .5f, s.w, s.h, deep, 40, 150);
        gradient((s.L + 680) * .5f, s.h * .5f, s.L + 680, s.h, deep, 150, 0, true); // Desde el borde, también con muesca.
        // Rótulo del juego.
        const float k = std::min(1.f, (s.R - s.L) / 1280) * .62f;
        const float x = s.L + 64, y = s.T + 74;
        const Glyph &edge = title[0], &fill = title[1];
        sprite(edge, x, y + 8, edge.w * k, edge.h * k, deep, deep, 200, 12);
        sprite(edge, x, y, edge.w * k, edge.h * k, 0x5a35b8, 0x34207e, 255, 12);
        const float dx = (edge.w - fill.w) * .5f * k, dy = (edge.h - fill.h) * .5f * k;
        sprite(fill, x + dx, y + dy, fill.w * k, fill.h * k, 0xfff3b8, 0xffa62e, 255, 12);
        star2(x + edge.w * k + 22, y + 12, 26, gold, .2f + .1f * sinf(g.time * 2));
        bold(x + 14, y + edge.h * k + 34, "Tu primer año en el colegio de magia", 33, soft, 760, 0);
        const float bx = s.L + 254, w = 380;
        float by = s.B - 262;
        if (g.save.started) {
            button(Act::New, bx, by + 96, w, 74, "Nueva partida", false, 0, 29);
            button(Act::Options, bx, by + 184, w, 74, "Ajustes", false, 0, 29);
            button(Act::Continue, bx, by, w, 92, "Continuar", true, 0, 38);
            if (g.save.who.look.house >= 0)
                crest(bx + w * .5f + 66, by, 38, g.save.who.look.house);
            bold(bx + w * .5f + (g.save.who.look.house >= 0 ? 122 : 26), by, g.save.who.name, 34, white, 320, 0);
        } else {
            button(Act::Options, bx, by + 172, w, 74, "Ajustes", false, 0, 29);
            button(Act::New, bx, by + 66, w, 98, "Empezar el curso", true, 0, 36);
        }
    }
    void arrows(Act a, float x, float y, float w, const string& name, const string& value, Color swatch, bool color) {
        label(x - w * .5f + 6, y - 40, name, 24, dimText, 300, 0);
        round(x, y + 6, w, 62, 24, deep, 150);
        if (color) {
            round(x, y + 6, w - 170, 40, 16, white, 230);
            round(x, y + 6, w - 178, 32, 13, swatch);
        } else
            label(x, y + 6, value, 28, white, w - 170);
        for (int d : {-1, 1}) {
            const float bx = x + d * (w * .5f - 38);
            const bool lit = hot(a, bx, y + 6, 84, 70, d);
            if (lit)
                round(bx, y + 6, 78, 66, 24, white, 230);
            round(bx, y + 6, 66, 54, 20, pressed(a, d) ? 0x8a70f0 : 0x6a51cc);
            arrow(bx + d * 5, y + 6, d * PI * .5f, 26, white, .3f);
        }
    }
    void create() {
        const auto& k = g.save.who.look;
        const float w = 470, x = s.R - 48 - w * .5f, top = cy - 320;
        panel(x, cy, w + 50, 662, 36);
        label(x, top + 38, "¿Cómo eres?", 36, gold, w);
        label(x - w * .5f + 6, top + 78, "Nombre", 24, dimText, 300, 0);
        button(Act::Rename, x, top + 121, w, 56, g.save.who.name.empty() ? "Escribe tu nombre" : g.save.who.name, false, 0, 32);
        arrows(Act::Skin, x, top + 213, w, "Piel", "", skins[k.skin], true);
        arrows(Act::Hair, x, top + 313, w, "Peinado", hairNames[k.hair], 0, false);
        arrows(Act::Tone, x, top + 413, w, "Color de pelo", "", tones[k.tone], true);
        arrows(Act::Extra, x, top + 513, w, "Complementos", extraNames[k.extra], 0, false);
        button(Act::Begin, x, top + 607, w, 70, "¡Al castillo!", true, 0, 32);
        circle(Act::Back, s.L + 58, s.T + 58, 36, 0x43309a);
        arrow(s.L + 53, s.T + 58, -PI * .5f, 30, white, .3f);
    }
    void name() {
        shade(120);
        const float w = std::min(1120.f, s.R - s.L - 40);
        panel(cx, cy, w, 600, 36);
        label(cx, cy - 250, "¿Cómo te llamas?", 38, gold, w - 60);
        round(cx, cy - 170, 560, 78, 26, deep, 220);
        const string& n = g.save.who.name;
        label(cx, cy - 170, n.empty() ? "Tu nombre" : n + (fmodf(g.time, 1) < .5f ? "|" : " "), 42, n.empty() ? dimText : white, 520);
        const char* rows[] = {"QWERTYUIOP", "ASDFGHJKL+", "ZXCVBNM"};
        const float cell = std::min(98.f, (w - 70) / 10);
        for (int j = 0; j < 3; j++) {
            const int count = int(strlen(rows[j]));
            for (int i = 0; i < count; i++) {
                const float x = cx + (i - (count - 1) * .5f - (j == 2 ? .9f : 0)) * cell, y = cy - 72 + j * 88;
                const char c = rows[j][i];
                button(Act::Letter, x, y, cell - 12, 74, c == '+' ? "Ñ" : string(1, c), false, c == '+' ? 'N' + 256 : c, 34);
            }
        }
        button(Act::Erase, cx + 3.72f * cell, cy + 104, cell * 1.8f, 74, "Borrar", false, 0, 28);
        button(Act::Accept, cx, cy + 226, 380, 82, "Listo", true, 0, 36);
    }
    void actionIcon(const Spot& t, float x, float y) {
        const Color c = 0x4a2410;
        if (t.kind == Kind::Door) {
            round(x, y, 36, 52, 15, c);
            disk(x + 9, y + 4, 4, 0xffd45a);
        } else if (t.kind == Kind::Torch) {
            disk(x, y + 8, 17, c);
            tri({x - 16, y + 3}, {x + 16, y + 3}, {x + 2, y - 28}, c);
            disk(x, y + 12, 8, 0xffd45a);
        } else if (t.kind == Kind::Seat) {
            round(x, y + 4, 44, 12, 4, c);
            rect(x - 16, y + 16, 7, 18, c);
            rect(x + 16, y + 16, 7, 18, c);
            rect(x - 18, y - 12, 7, 26, c);
        } else if (t.kind != Kind::Person && t.kind != Kind::Farol)
            star2(x, y, 25, c);
        else {
            round(x, y - 4, 54, 36, 16, c);
            tri({x - 14, y + 10}, {x + 2, y + 10}, {x - 15, y + 27}, c);
            for (int i = -1; i <= 1; i++)
                disk(x + i * 13, y - 4, 4, 0xffd45a);
        }
    }
    void objective() {
        const string what = g.objective();
        const float size = 27, w = std::min(560.f, width(what.c_str(), size) + 96), x = s.L + 24 + w * .5f, y = s.T + 50;
        panel(x, y, w, 58, 26, 215);
        star2(x - w * .5f + 34, y, 17, gold, .15f * sinf(g.time * 2));
        label(x - w * .5f + 62, y, what, size, white, w - 84, 0);
        V3 to;
        if (!g.goal(to))
            return;
        const V d = (to - g.p).flat();
        const float px = x + w * .5f + 44;
        const string far = std::to_string(int(d.len())) + " m";
        const float room = width(far.c_str(), 24) + 56;
        round(px + room * .5f, y, room, 40, 20, panelLow, 190);
        disk(px, y, 29, rim, 215);
        disk(px, y, 25, panelLow, 225);
        navigation(px, y, wrap(d.dir() - g.camYaw), 17, gold);
        bold(px + 38, y, far, 24, white, 100, 0);
    }
    void purse(float right, float y) {
        const string n = std::to_string(g.save.coins);
        const float w = 72 + width(n.c_str(), 28);
        round(right - w * .5f, y, w, 46, 22, panelLow, 215);
        disk(right - w + 27, y, 16, 0xff9f2e);
        disk(right - w + 27, y, 13, 0xffd45a);
        star2(right - w + 27, y, 8, 0xb5651f);
        label(right - 14, y, n, 28, white, 120, 1);
        if (g.coinTime > 0 && g.coinGain)
            bold(right - w - 14, y, (g.coinGain > 0 ? "+" : "") + std::to_string(g.coinGain), 28, gold, 120, 1, int(255 * sat(g.coinTime)));
    }
    void houseBadge() {
        const int h = g.save.who.look.house;
        const float x = s.R - 128;
        if (h < 0)
            return;
        const string n = std::to_string(g.save.points[h]);
        const float w = 82 + width(n.c_str(), 30);
        round(x - w * .5f, s.T + 52, w, 52, 24, panelLow, 210);
        crest(x - w + 30, s.T + 52, 25, h);
        label(x - 16, s.T + 52, n, 30, white, 120, 1);
        if (g.coinTime > 0 || (g.target >= 0 && g.target < int(g.world.spots.size()) && g.world.spots[size_t(g.target)].kind == Kind::Cart))
            purse(s.R - 128, s.T + (g.gainTime > 0 ? 150 : 108));
        if (g.gainTime > 0)
            bold(x - w * .5f, s.T + 100 - 10 * sat(3 - g.gainTime), "+" + std::to_string(g.gained), 32, gold, 200, .5f,
                 int(255 * sat(g.gainTime)));
    }
    void play() {
        if (g.dialog()) {
            speech();
            return;
        }
        if (g.travel.on && !g.travel.dark)
            return;
        if (g.flight.sport != Sport::None)
            sportHud();
        else {
            objective();
            houseBadge();
            sideLine();
        }
        circle(Act::Pause, s.R - 58, s.T + 54, 34, 0x43309a);
        for (float d : {-9.f, 9.f})
            round(s.R - 58 + d, s.T + 54, 9, 30, 3, white);
        // Palanca.
        V base{s.L + 158, s.B - 150}, knob{};
        for (const auto& f : g.fingers)
            if (f.id >= 0 && f.which == Act::Move)
                base = f.origin;
        knob = base + g.stick() * 62;
        disk(base.x, base.z, 96, rim, 70);
        disk(base.x, base.z, 91, deep, 95);
        for (int i = 0; i < 4; i++) {
            const V q = base + fwd(i * PI * .5f) * 72;
            arrow(q.x, q.z, i * PI * .5f, 15, white, .32f);
        }
        disk(knob.x, knob.z, 44, white, 235);
        disk(knob.x, knob.z, 38, 0x9a7bff, 245);
        if (g.ride == Ride::Broom) {
            flying();
            notices();
            return;
        }
        if (g.ride == Ride::Boat) {
            if ((g.p - boatStart).flat().len() < 9)
                bold(base.x + 20, base.z - 128, "Dirige la barca", 30, white, 330);
            bold(s.R - 250, cy + 10, "Desliza aquí para mirar", 28, white, 440);
            notices();
            return;
        }
        // Botones de acción.
        if (g.canRide()) {
            circle(Act::Ride, s.R - 344, s.B - 84, 47, 0x2f8a8c);
            broomIcon(s.R - 344, s.B - 84);
        }
        circle(Act::Jump, s.R - 86, s.B - 92, 58, 0x4b38a8);
        arrow(s.R - 86, s.B - 98, 0, 38, white, .28f);
        arrow(s.R - 86, s.B - 78, 0, 38, white, .28f);
        if (g.save.light) {
            circle(Act::Spell, s.R - 222, s.B - 80, 47, g.wandLight ? 0xe09a2a : 0x4b38a8);
            star2(s.R - 222, s.B - 80, 27, g.wandLight ? white : gold);
        }
        if (g.target >= 0 && g.target < int(g.world.spots.size())) {
            const auto& t = g.world.spots[g.target];
            const char* verbs[] = {"Hablar", "Entrar", g.save.light ? "Encender" : "Mirar", "Sentarte", "Hablar", "Mirar", "Dormir", "Vestirte", "Mirar",
                                   "Atrapar", "Leer", g.past(Stage::Lift) ? "Levitar" : "Mirar", "Abrir", "Dar comida", "Cantar", "Mirar", "Mirar", "¡Jugar!", "Mirar", "Coger", "Comprar", "Leer", "Coger", "Entrenar", "Decorar", "Mirar", "Jugar", "¡Duelo!", "Acariciar"};
            static_assert(sizeof(verbs) / sizeof(*verbs) == size_t(Kind::Pet) + 1, "Un verbo por cada cosa");
            const char* verb = verbs[int(t.kind)];
            if (t.kind == Kind::Door && (t.id == int(Place::Courtyard) || (g.world.inside && g.world.place != Place::Lobby && g.world.place != Place::Hall)))
                verb = "Salir";
            if (t.kind == Kind::Seat && !(g.save.stage == Stage::Banquet && t.id == g.save.who.look.house))
                verb = "Mirar";
            string what;
            if (t.kind == Kind::Dare) {
                constexpr const char* plays[] = {"¡Volar!", "¡Tirar!", "¡Bailar!", "¡Dibujar!", "¡Cocinar!", "¡Cantar!"};
                verb = plays[t.id];
                what = g.since(dares[t.id].from) ? dares[t.id].title : "";
            } else if (t.kind == Kind::Cauldron)
                verb = !g.carried.empty() ? "Echar" : g.pot.size() >= 3 ? "¡Beber!" : "Mirar";
            else if (t.kind == Kind::Shelf)
                what = ingredientNames[t.id];
            else if (t.kind == Kind::Cart) {
                const int k = g.stock(t.id);
                verb = g.sold(k) ? "Ya es tuyo" : "Comprar";
                what = g.goodName(k) + (g.sold(k) ? "" : ": " + std::to_string(goods[k].price) + " monedas");
            }
            else if (t.kind == Kind::Slot)
                what = slotNames[t.id];
            else if (t.kind == Kind::Pet) {
                verb = g.save.snacks > 0 && g.save.love[size_t(g.save.pet)] < 60 ? "Dar baya" : "Acariciar";
                what = petNames[g.save.pet];
            } else if (t.kind == Kind::Berry)
                what = g.berryReady(t.id) ? "Bayas brillantes" : "Aún verdes";
            if (!what.empty()) {
                const float ww = std::min(430.f, width(what.c_str(), 27) + 44), wx = s.R - 38 - ww * .5f;
                round(wx, s.B - 300, ww, 46, 22, panelLow, 225);
                label(wx, s.B - 300, what, 27, gold, ww - 30);
            }
            const float x = s.R - 172, y = s.B - 222 + 3 * sinf(g.time * 4), w = 268;
            const bool lit = hot(Act::Use, x, y, w, 96);
            if (lit)
                round(x, y, w + 12, 108, 50, white);
            round(x, y + 5, w, 92, 44, deep, 170);
            round(x, y, w, 92, 44, 0xffe9a0);
            round(x, y, w - 6, 86, 41, 0xffd45a, 255, 0xff9f2e);
            actionIcon(t, x - w * .5f + 56, y);
            label(x - w * .5f + 100, y, verb, 34, 0x4a2410, w - 124, 0);
        }
        // Primeros pasos.
        if (g.save.stage == Stage::Arrive && !g.travel.on) {
            if ((g.p - V3{-72, 0, 104}).flat().len() < 3)
                bold(base.x, base.z - 128, "Muévete", 30, white, 300, .5f, 255);
        }
        notices();
    }
    // Encargo que señala la guía y, si suena, la cuenta atrás de la campana.
    void sideLine() {
        float y = s.T + 104;
        if (g.save.stage == Stage::Bell && g.bell > 0) {
            const int n = int(ceilf(g.bell));
            bold(s.L + 38, y, "La campana suena en " + std::to_string(n) + " s", 26, n < 20 ? 0xffb0b0 : gold, 460, 0);
            y += 40;
        }
        const int i = g.save.follow;
        const bool sign = g.save.guide >= 0;
        if (!sign && (i < 0 || !g.sideOpen(i)))
            return;
        string what = sign ? g.guideText() : sides[i].title;
        if (sign)
            ;
        else if (g.sideReady(i))
            what += string(". Te espera: ") + whoNames[sides[i].giver];
        else if (sides[i].count > 1)
            what += ": " + std::to_string(__builtin_popcount(g.save.sideBits[size_t(i)])) + " de " + std::to_string(sides[i].count);
        const float w = std::min(480.f, width(what.c_str(), 24) + 70), x = s.L + 24 + w * .5f;
        round(x, y, w, 44, 21, 0x55389c, 215);
        star2(x - w * .5f + 26, y, 12, 0xd9a6ff);
        label(x - w * .5f + 46, y, what, 24, white, w - 60, 0);
        V3 to;
        if (!g.errand(to))
            return;
        const V d = (to - g.p).flat();
        const string far = std::to_string(int(d.len())) + " m";
        const float room = width(far.c_str(), 22) + 46;
        round(x + w * .5f + 34 + room * .5f, y, room, 34, 17, 0x55389c, 190);
        disk(x + w * .5f + 34, y, 22, 0x55389c, 225);
        navigation(x + w * .5f + 34, y, wrap(d.dir() - g.camYaw), 13, 0xe6c4ff);
        bold(x + w * .5f + 62, y, far, 22, white, 90, 0);
    }
    void notices() {
        if (g.title > 0) {
            const int a = int(255 * sat(g.title) * sat((3 - g.title) * 2));
            bold(cx, cy - 150, g.titleText, 62, white, s.R - s.L - 80, .5f, a);
            const float w = 200;
            rect(cx, cy - 104, w, 4, gold, a);
            star2(cx, cy - 104, 13, a > 128 ? gold : blend(deep, gold, .5f));
        } else if (g.noticeTime > 0) {
            const float in = smooth(sat(g.noticeTime * 3)), y = s.T + 150 - 26 * (1 - in);
            const float w = std::max({340.f, width(g.notice.c_str(), 34) + 80, width(g.notice2.c_str(), 25) + 80});
            const float ww = std::min(w, s.R - s.L - 80), h = g.notice2.empty() ? 70 : 104;
            panel(cx, y, ww, h, 32, int(235 * in));
            label(cx, y - (g.notice2.empty() ? 0 : 19), g.notice, 34, g.noticeColor, ww - 50, .5f, int(255 * in));
            if (!g.notice2.empty())
                label(cx, y + 23, g.notice2, 25, white, ww - 50, .5f, int(255 * in));
        }
    }
    void speech() {
        hot(Act::Next, s.w * .5f, s.h * .5f, s.w, s.h);
        const auto& line = g.talk[g.talkAt];
        const float w = std::min(1060.f, s.R - s.L - 60), h = 186, y = s.B - 28 - h * .5f, x = cx - w * .5f;
        panel(cx, y, w, h, 34);
        if (line.who) {
            const string who = whoNames[line.who];
            const float n = width(who.c_str(), 28) + 56;
            round(x + 40 + n * .5f, y - h * .5f, n, 50, 24, 0xffd45a, 255, 0xff9f2e);
            label(x + 40 + n * .5f, y - h * .5f, who, 28, 0x4a2410, n - 20);
        }
        wrapped(x + 46, y - h * .5f + 62, line.text, 32, white, w - 130, 42, size_t(g.talkTime * 46));
        if (g.talkTime * 46 >= line.text.size()) {
            const float b = 4 * sinf(g.time * 6);
            tri({x + w - 66, y + h * .5f - 46 + b}, {x + w - 36, y + h * .5f - 46 + b}, {x + w - 51, y + h * .5f - 26 + b}, gold);
        }
    }
    void quiz() {
        const float w = std::min(1080.f, s.R - s.L - 50);
        gradient(s.w * .5f, s.h * .72f, s.w, s.h * .56f, deep, 0, 215);
        panel(cx, cy + 32, w, 88, 34);
        label(cx, cy + 32, Game::questionText(g.question), 33, white, w - 60);
        for (int i = 0; i < 4; i++)
            bold(cx + (i - 1.5f) * 34, s.T + 40, "·", 60, i <= g.question ? gold : dimText);
        for (int i = 0; i < 4; i++)
            button(Act::Answer, cx + (i % 2 ? .25f : -.25f) * (w + 8), cy + 132 + (i / 2) * 92, w * .5f - 12, 78,
                   Game::answerText(g.question, i), false, i, 28);
    }
    void sorting() {
        shade(110);
        const float w = std::min(270.f, (s.R - s.L - 70) / 4);
        bold(cx, s.T + 62, string("El Farol propone: ") + houses[g.proposal].name, 44, gold, s.R - s.L - 60);
        bold(cx, s.T + 112, "Toca una casa para mirarla. Tú eliges.", 28, white, s.R - s.L - 60);
        for (int i = 0; i < houseCount; i++) {
            const auto& h = houses[i];
            const bool on = g.chosen == i;
            const float x = cx + (i - 1.5f) * (w + 12), y = cy + 14 - (on ? 12 : 0), hh = 330;
            if (!on)
                hot(Act::PickHouse, x, y, w, hh, i);
            const bool lit = !on && g.focus == int(g.buttons.size()) - 1;
            round(x, y + 6, w, hh, 32, deep, 200);
            round(x, y, w + (on || lit ? 8 : 0), hh + (on || lit ? 8 : 0), 34, on ? gold : lit ? white : rim);
            round(x, y, w - 6, hh - 6, 29, on ? h.main : blend(h.main, panelLow, .55f), 255, on ? h.dark : panelLow);
            crest(x, y - 66, 62, i);
            label(x, y + 34, h.name, 38, white, w - 24);
            label(x, y + 74, h.value, 27, h.light, w - 24);
            wrapped(x, y + 108, h.motto, 20, white, w - 40, 25, 9999, .5f);
        }
        button(Act::PickHouse, cx, s.B - 72, 480, 84, string("Entrar en ") + houses[g.chosen].name, true, g.chosen, 34);
    }
    void tracing() {
        const auto& t = g.trace;
        shade(105);
        auto at = [&](size_t i) {
            V p = Game::tracePoint(t.path[i], s);
            p.x += 9 * sinf(t.shake * 60) * sat(t.shake * 3);
            return p;
        };
        const float glow = t.won > 0 ? sat(t.won * 3) : 0;
        disk(cx, cy + 22, 318, 0x35247c, 170);
        arc(cx, cy + 22, 318, 5, 0, TAU, rim, 200);
        for (int i = 0; i < 24; i++) {
            const V q = V{cx, cy + 22} + fwd(i * TAU / 24 + g.time * .06f) * 300;
            star2(q.x, q.z, i % 6 ? 4 : 9, i % 6 ? dimText : gold);
        }
        const size_t n = t.path.size();
        for (size_t i = 1; i < n; i++)
            line(at(i - 1), at(i), 30, 0x6a55c0, 150);
        for (size_t i = 0; i < n; i += 3) {
            const V q = at(i);
            disk(q.x, q.z, 4, soft, 220, 10);
        }
        for (size_t i = 1; i < n && i <= size_t(t.done); i++) {
            line(at(i - 1), at(i), 24 + 10 * glow, 0xffb030);
            line(at(i - 1), at(i), 11 + 8 * glow, 0xfff3b8);
        }
        for (size_t i = 1; i < t.trail.size() && t.drawing; i++)
            line(t.trail[i - 1], t.trail[i], 5, spark, 130, false);
        if (t.won <= 0) {
            const float beat = 1 + .16f * sinf(g.time * 5);
            const V first = at(0);
            if (!t.drawing) {
                // Un punto de luz recorre el dibujo para enseñar el sentido.
                const size_t k = size_t(fmodf(g.time * 26, float(n + 14)));
                if (k < n) {
                    const V q = at(k);
                    disk(q.x, q.z, 15, white, 220);
                }
                disk(first.x, first.z, 31 * beat, gold, 110);
                star2(first.x, first.z, 27, gold);
            } else {
                const V q = at(size_t(t.done));
                disk(q.x, q.z, 24 * beat, white, 210);
            }
        }
        bold(cx, s.T + 50, t.word, 44, t.shake > 0 ? 0xff9fb0 : glow > 0 ? gold : white, s.R - s.L - 200);
        if (t.limit > 0 && t.won <= 0) {
            const float k = 1 - t.clock / t.limit;
            bar(cx, s.B - 22, 520, 26, k, k < .3f ? 0xff8fa0 : gold, k < .3f ? 0xd0405e : 0xff9f2e);
        }
        if (t.why == Why::Sprint)
            clock(g.sprintClock);
        leave();
    }
#include "paginas.inc"
    void paused() {
        shade(140);
        panel(cx, cy, 560, 664, 38);
        label(cx, cy - 290, "Pausa", 42, gold);
        button(Act::Resume, cx, cy - 214, 440, 82, "Seguir", true, 0, 36);
        button(Act::Diary, cx, cy - 122, 440, 74, "Diario de misiones", false, 0, 32);
        button(Act::Album, cx, cy - 36, 440, 74, "Casas y cromos", false, 0, 32);
        button(Act::Options, cx, cy + 50, 440, 74, "Ajustes", false, 0, 32);
        button(Act::Unstick, cx, cy + 136, 440, 74, g.flight.sport != Sport::None ? "Dejar el juego" : "Volver a la entrada", false, 0, 30);
        button(Act::Home, cx, cy + 250, 440, 74, "Guardar y salir", false, 0, 32);
    }
    void album() {
        shade(175);
        const float w = std::min(1160.f, s.R - s.L - 50), l = cx - w * .5f;
        panel(cx, cy, w, 668, 36);
        label(cx, cy - 294, "Copa de las Casas", 34, gold);
        int most = 60;
        for (int v : g.save.points)
            most = std::max(most, v);
        for (int i = 0; i < houseCount; i++) {
            const float x = l + 36 + (i % 2) * (w * .5f - 14), y = cy - 238 + (i / 2) * 64, full = w * .5f - 190;
            crest(x + 24, y, 23, i);
            round(x + 62 + full * .5f, y, full, 30, 15, deep, 220);
            const float fill = std::max(30.f, full * g.save.points[i] / most);
            round(x + 62 + fill * .5f, y, fill, 30, 15, houses[i].light, 255, houses[i].main);
            label(x + 74 + full, y, std::to_string(g.save.points[i]), 27, white, 60, 0);
            if (i == g.save.who.look.house)
                star2(x + 62 + 17, y, 10, white);
        }
        const int sheet = std::clamp(g.sheet, 0, cardCount / 10 - 1);
        pager(cy - 118, cardCount / 10, "Cromos: " + std::to_string(__builtin_popcountll(g.save.cards)) + " de " + std::to_string(cardCount));
        const float cw = (w - 92) / 5;
        int shown = -1;
        for (int k = 0; k < 10; k++) {
            const int i = sheet * 10 + k;
            const bool have = g.save.cards >> i & 1, on = have && g.typed == i;
            const float x = l + 46 + cw * (k % 5 + .5f), y = cy - 26 + (k / 5) * 100;
            if (on)
                shown = i;
            bool lit = false;
            if (have)
                lit = hot(Act::Look, x, y, cw - 10, 94, i);
            round(x, y, cw - 10, 94, 20, on ? gold : lit ? white : rim, have ? 255 : 90);
            round(x, y, cw - 16, 88, 17, have ? (i % 2 ? 0x5744b8 : 0x2f8a8c) : deep, have ? 255 : 170, have ? panelLow : 0);
            if (have) {
                star2(x, y - 20, 17, gold);
                label(x, y + 22, Game::cardName(i), 21, white, cw - 34);
            } else
                label(x, y, "?", 40, dimText);
        }
        if (shown >= 0)
            wrapped(cx, cy + 152, Game::cardText(shown), 27, soft, w - 120, 36, 9999, .5f);
        else
            label(cx, cy + 164, g.save.cards ? "Toca un cromo para leer su secreto. Cada cinco, una capa nueva." : "Busca cromos brillantes por el castillo.", 27, soft, w - 80);
        button(Act::Back, cx, cy + 276, 320, 72, "Volver", true, 0, 32);
    }
    void toggle(Act a, float y, const string& name, const string& value, bool on) {
        const bool lit = hot(a, cx, y, 600, 72);
        round(cx, y, 600, 72, 26, lit ? white : rim, lit ? 255 : 120);
        round(cx, y, 594, 66, 23, pressed(a, 0) ? 0x4b38a8 : deep, 230);
        label(cx - 266, y, name, 30, white, 330, 0);
        round(cx + 208, y, 150, 46, 22, on ? 0xffc040 : 0x5a4a94);
        label(cx + 208, y, value, 26, on ? 0x4a2410 : white, 136);
    }
    void options() {
        shade(140);
        panel(cx, cy, 700, 560, 38);
        label(cx, cy - 230, "Ajustes", 42, gold);
        const auto& v = g.save;
        toggle(Act::Music, cy - 152, "Música", v.music ? "Sí" : "No", v.music);
        toggle(Act::Sound, cy - 70, "Efectos", v.sound ? "Sí" : "No", v.sound);
        const char* speeds[] = {"Lento", "Normal", "Rápido"};
        toggle(Act::Turn, cy + 12, "Giro de la cámara", speeds[v.turn], true);
        toggle(Act::Invert, cy + 94, "Invertir arriba y abajo", v.invert ? "Sí" : "No", v.invert);
        button(Act::Back, cx, cy + 210, 320, 76, "Volver", true, 0, 34);
    }
    void confirm() {
        shade(150);
        panel(cx, cy, 720, 360, 38);
        label(cx, cy - 112, "¿Empezar de nuevo?", 42, gold, 640);
        wrapped(cx, cy - 46, "El curso de " + g.save.who.name + " se cambiará por el nuevo cuando llegues al castillo.", 28, white, 600, 38, 9999, .5f);
        button(Act::New, cx - 165, cy + 106, 300, 78, "Empezar", false, 0, 32);
        button(Act::Back, cx + 165, cy + 106, 300, 78, "Mejor no", true, 0, 32);
    }
};
} // namespace
void Game::interface() {
    ui.points.clear();
    buttons.clear();
    Paint d(*this);
    switch (page) {
        case Page::Home:
            d.home();
            break;
        case Page::Create:
            d.create();
            break;
        case Page::Name:
            d.name();
            break;
        case Page::Play:
            d.play();
            break;
        case Page::Quiz:
            d.quiz();
            break;
        case Page::Houses:
            d.sorting();
            break;
        case Page::Trace:
            d.tracing();
            break;
        case Page::Pause:
            d.paused();
            break;
        case Page::Album:
            d.album();
            break;
        case Page::Options:
            d.options();
            break;
        case Page::Confirm:
            d.confirm();
            break;
        case Page::Wands:
            d.wands();
            break;
        case Page::Brew:
            d.brewing();
            break;
        case Page::Dance:
            d.dancing();
            break;
        case Page::Simon:
            d.singing();
            break;
        case Page::Jokes:
            d.joking();
            break;
        case Page::Diary:
            d.diary();
            break;
        case Page::Board:
            d.board();
            break;
        case Page::Letter:
            d.parchment();
            break;
        case Page::Decor:
            d.decorate();
            break;
        case Page::Wardrobe:
            d.wardrobe();
            break;
        case Page::Ending:
            d.finale();
            break;
        case Page::Result:
            d.result();
            break;
    }
    if (fade > 0)
        d.shade(int(255 * sat(fade)));
}
} // namespace magos
