    // ---- Páginas del curso completo ----
    void bar(float x, float y, float w, float h, float k, Color c, Color low) {
        round(x, y, w, h, h * .5f, deep, 220);
        const float f = std::max(h, w * sat(k));
        round(x - w * .5f + f * .5f, y, f - 6, h - 6, h * .5f - 3, c, 255, low);
    }
    void leave() {
        circle(Act::Back, s.L + 58, s.T + 58, 36, 0x43309a);
        arrow(s.L + 53, s.T + 58, -PI * .5f, 30, white, .3f);
    }
    void medal(float x, float y, float r, int k) {
        constexpr Color tones_[] = {0x4a3a86, 0xd98a4e, 0xd5dcef, 0xffcf3f};
        tri({x - r * .8f, y - r * 1.7f}, {x + r * .1f, y - r * 1.7f}, {x + r * .3f, y}, 0xff6b8f, k ? 255 : 90);
        tri({x + r * .8f, y - r * 1.7f}, {x - r * .1f, y - r * 1.7f}, {x - r * .3f, y}, 0x6fd8ff, k ? 255 : 90);
        disk(x, y, r, k ? white : rim, k ? 255 : 120);
        disk(x, y, r * .88f, tones_[k]);
        star2(x, y, r * .55f, k ? white : dimText);
    }
    void ingredient(int i, float x, float y, float r) {
        switch (i) {
            case 0:
                star2(x, y, r, gold);
                break;
            case 1:
                tri({x, y - r}, {x + r * .62f, y}, {x - r * .62f, y}, 0x5fd06a);
                tri({x - r * .62f, y}, {x + r * .62f, y}, {x, y + r * .8f}, 0x3fae5a);
                line({x, y - r * .7f}, {x, y + r}, r * .1f, 0xd8ffd0);
                break;
            case 2: {
                // Media luna: dos arcos que se juntan en las puntas.
                V a{}, b{};
                for (int k = 0; k <= 16; k++) {
                    const float t = PI + PI * k / 16;
                    const V u{x + r * .3f + sinf(t) * r * .95f, y - cosf(t) * r * .95f}, v{x + r * .3f + sinf(t) * r * .42f, u.z};
                    if (k) {
                        tri(a, u, v, 0xe8ecff);
                        tri(a, v, b, 0xe8ecff);
                    }
                    a = u;
                    b = v;
                }
                break;
            }
            case 3:
                round(x, y + r * .4f, r * .55f, r * .95f, r * .2f, cream);
                round(x, y - r * .2f, r * 1.8f, r * .95f, r * .46f, 0xff5f6d);
                disk(x - r * .4f, y - r * .25f, r * .16f, white);
                disk(x + r * .35f, y - r * .15f, r * .2f, white);
                break;
            case 4:
                tri({x, y - r}, {x + r * .6f, y - r * .2f}, {x - r * .6f, y - r * .2f}, 0xb8f4ff);
                tri({x - r * .6f, y - r * .2f}, {x + r * .6f, y - r * .2f}, {x, y + r}, 0x4fbfe8);
                break;
            default:
                for (int k = 0; k < 6; k++) {
                    const float t = -.8f + k * .27f;
                    line({x + t * r * .55f, y - t * r}, {x + t * r * .55f - r * .42f, y - t * r - r * .15f}, r * .17f, 0xd8b8ff);
                    line({x + t * r * .55f, y - t * r}, {x + t * r * .55f + r * .42f, y - t * r + r * .1f}, r * .17f, 0xb58cf0);
                }
                line({x - r * .5f, y + r}, {x + r * .5f, y - r}, r * .1f, white);
        }
    }
    void wands() {
        shade(120);
        bold(cx, s.T + 64, "Elige tu varita", 46, gold, 900);
        const float w = std::min(330.f, (s.R - s.L - 80) / 3);
        for (int i = 0; i < wandCount; i++) {
            const float x = cx + (i - 1) * (w + 14), y = cy + 30;
            const bool lit = hot(Act::Wand, x, y, w, 400, i), in = pressed(Act::Wand, i);
            round(x, y + 6, w, 400, 34, deep, 200);
            round(x, y, w, 400, 34, lit || in ? gold : rim);
            round(x, y, w - 6, 394, 31, blend(wandTones[i], panelTop, .62f), 255, panelLow);
            const V a{x - 62, y + 74}, b{x + 62, y - 96};
            line(a, b, 15, 0x6b4327);
            line(a, a + (b - a) * .3f, 23, 0x4a2c1b);
            disk(b.x, b.z, 34 + 5 * sinf(g.time * 4 + i * 2), wandTones[i], 90);
            star2(b.x, b.z, 26, wandTones[i], g.time * .8f);
            wrapped(x, y + 130, wandNames[i], 29, white, w - 40, 34, 9999, .5f);
        }
    }
    void brewing() {
        const auto& b = g.brew;
        const auto& r = recipes[b.recipe];
        shade(120);
        const float off = 9 * sinf(b.shake * 60) * sat(b.shake * 3), x = cx + off, y = cy + 60;
        bold(cx, s.T + 44, r.name, 40, gold, s.R - s.L - 260);
        leave();
        const Color liquid = b.step == 0 ? blend(0x6fd8ff, 0x7dffb0, b.picked / 3.f) :
                             b.step == 1 ? blend(0x7dffb0, 0xc79cff, .5f + .5f * sinf(b.stir * 3)) :
                                           brewTones[std::clamp(int((b.needle < 1 ? b.needle : 2 - b.needle) * 6), 0, 5)];
        // Caldero visto desde arriba.
        disk(x, y + 8, 176, deep, 200);
        disk(x, y, 172, 0x4c4668);
        disk(x, y, 156, 0x2c2744);
        disk(x, y, 146, b.done > 0 ? brewTones[r.color] : liquid);
        for (int i = 0; i < 9; i++) {
            const float k = fmodf(g.time * .5f + i * .37f, 1);
            const V q = V{x, y} + fwd(i * 2.4f + b.stir * 2) * (28 + 12.f * i);
            disk(q.x, q.z, 5 + 13 * k, white, int(110 * (1 - k)));
        }
        if (b.step == 1) {
            for (int i = 0; i < 3; i++)
                arc(x, y, 92, 7, g.time * 2.2f + i * TAU / 3, g.time * 2.2f + i * TAU / 3 + 1.3f, white, 150);
            const V q = V{x, y} + fwd(b.touching ? b.angle : g.time * 2.2f) * 92;
            line({x, y - 8}, q, 13, 0x8a5a34);
            disk(q.x, q.z, 25, 0xb57b4a);
        }
        if (b.done > 0)
            for (int i = 0; i < 12; i++) {
                const V q = V{x, y} + fwd(i * TAU / 12 + g.time) * (60 + 150 * std::min(1.f, b.done));
                star2(q.x, q.z, 15, i % 2 ? gold : brewTones[r.color], g.time * 3);
            }
        const char* help = b.done > 0 ? "¡Perfecta!" : b.shake > 0 ? "¡Puf! Prueba otra vez" : b.step == 0 ? "Echa los ingredientes en este orden" :
                           b.step == 1 ? "Remueve en círculos con el dedo" : "Para cuando esté en su color";
        bold(cx, s.T + 96, help, 28, b.shake > 0 ? 0xff9fb0 : white, s.R - s.L - 260);
        // Receta, siempre a la vista.
        const float rx = s.L + 150;
        panel(rx, cy + 10, 240, 330, 30);
        label(rx, cy - 128, "Receta", 28, gold);
        for (int i = 0; i < 3; i++) {
            const float ry = cy - 82 + i * 58;
            ingredient(r.parts[i], rx - 72, ry, 20);
            label(rx - 38, ry, ingredientNames[r.parts[i]], 26, b.picked > i ? 0x9dffb8 : white, 140, 0);
        }
        label(rx - 92, cy + 98, "Color:", 24, dimText, 90, 0);
        disk(rx - 2, cy + 98, 13, brewTones[r.color]);
        label(rx + 20, cy + 98, brewNames[r.color], 24, white, 92, 0);
        if (b.step == 0) {
            const float w = std::min(150.f, (s.R - s.L - 40) / 6);
            for (int i = 0; i < 6; i++) {
                const float bx = cx + (i - 2.5f) * w, by = s.B - 74;
                const bool lit = hot(Act::Ingredient, bx, by, w - 10, 112, i), used = b.used >> i & 1;
                round(bx, by + 5, w - 10, 112, 26, deep, 180);
                round(bx, by, w - 10, 112, 26, lit ? white : rim, used ? 110 : 255);
                round(bx, by, w - 16, 106, 23, pressed(Act::Ingredient, i) ? 0x8a70f0 : panelTop, 255, panelLow);
                if (!used)
                    ingredient(i, bx, by - 16, 26);
                label(bx, by + 34, ingredientNames[i], 23, used ? dimText : white, w - 24);
            }
        } else if (b.step == 1)
            bar(s.R - 170, cy + 40, 250, 34, b.stir / 4, 0x9dffb8, 0x3fae7a);
        else {
            const float w = 560, l = cx - w * .5f, by = s.B - 150;
            round(cx, by, w + 14, 50, 22, deep, 230);
            for (int i = 0; i < 6; i++)
                rect(l + (i + .5f) * w / 6, by, w / 6 - 2, 36, brewTones[i]);
            const float tx = l + (r.color + .5f) * w / 6;
            tri({tx - 13, by - 46}, {tx + 13, by - 46}, {tx, by - 26}, gold);
            const float nx = l + w * (b.needle < 1 ? b.needle : 2 - b.needle);
            round(nx, by, 14, 66, 7, deep);
            round(nx, by, 8, 60, 4, white);
            if (b.done <= 0)
                button(Act::StopColor, cx, s.B - 62, 300, 84, "¡Para!", true, 0, 38);
        }
        if (b.dare)
            clock(b.clock);
    }
    void clock(float v) {
        char t[16];
        snprintf(t, sizeof t, "%.1f", double(v));
        round(s.R - 96, s.T + 52, 140, 52, 24, panelLow, 220);
        label(s.R - 96, s.T + 52, t, 32, white, 120);
    }
    void dancing() {
        const auto& d = g.dance;
        gradient(s.w * .5f, s.h * .5f, s.w, s.h, deep, 40, 170);
        leave();
        const float gap = std::min(150.f, (s.R - s.L - 60) / 4), py = s.B - 96;
        constexpr Color lanes[] = {0xff7ab8, 0x6fd8ff, 0xffd45a, 0x9dffb8};
        constexpr float turns[] = {-PI * .5f, PI, 0, PI * .5f};
        round(cx, cy + 20, gap * 4 + 16, s.B - s.T + 20, 40, deep, 120);
        for (int i = 0; i < 4; i++) {
            const float x = cx + (i - 1.5f) * gap;
            hot(Act::Pad, x, py, gap - 6, 170, i);
            rect(x, cy - 60, 3, s.h * .7f, lanes[i], 60);
            disk(x, py, 58 + 10 * d.flash[size_t(i)], lanes[i], 110);
            disk(x, py, 50, panelLow, 240);
            arrow(x, py, turns[i], 38, lanes[i], .3f);
        }
        for (int i = d.next; i < Game::danceNotes; i++) {
            const float left = Game::danceTime(i) - d.clock;
            if (left > 2.1f)
                break;
            if (d.state[size_t(i)])
                continue;
            const int k = Game::danceLane(i);
            const float x = cx + (k - 1.5f) * gap, y = py - left * 300;
            disk(x, y, 45, white);
            disk(x, y, 40, lanes[k]);
            arrow(x, y, turns[k], 30, 0x2a1c5e, .32f);
        }
        const float side = cx + gap * 2 + 30;
        if (d.wordTime > 0)
            bold(cx, cy - 170, d.word, 46, d.word[0] == '\xc2' && d.hits ? gold : white, s.R - s.L - 80, .5f, int(255 * sat(d.wordTime * 3)));
        if (side + 130 < s.R)
            bold((side + s.R) * .5f, s.T + 60, std::to_string(d.hits) + " de " + std::to_string(Game::danceNotes), 38, gold, s.R - side);
        if (d.clock < 2)
            bold(cx, cy - 40, "Pulsa cuando la flecha llegue al círculo", 34, white, s.R - s.L - 60);
    }
    void singing() {
        const auto& m = g.simon;
        gradient(s.w * .5f, s.h * .75f, s.w, s.h * .5f, deep, 0, 200);
        leave();
        bold(cx, s.T + 54, m.listening ? "¡Te toca!" : "Escucha...", 46, m.listening ? gold : white, 700);
        bold(cx, s.T + 104, m.dare ? "Notas: " + std::to_string(m.tune.size()) : "Canción " + std::to_string(std::min(m.round + 1, m.rounds)) + " de " + std::to_string(m.rounds), 28, soft, 700);
        constexpr Color pads[] = {0xff7ab8, 0xffd45a, 0x7dffb0, 0x7fc4ff};
        const float gap = std::min(230.f, (s.R - s.L - 40) / 4);
        for (int i = 0; i < 4; i++) {
            const float x = cx + (i - 1.5f) * gap, y = s.B - 130, f = m.flash[size_t(i)], r = 82 + 14 * f;
            const bool lit = hot(Act::Pad, x, y, gap - 10, 190, i);
            disk(x, y + 6, r, deep, 170);
            disk(x, y, r, lit ? white : tint(pads[i], .7f));
            disk(x, y, r - 7, blend(blend(pads[i], panelLow, .45f), white, f * .7f));
            // Una carita que abre la boca al cantar.
            for (float e : {-24.f, 24.f}) {
                disk(x + e, y - 18 - (m.frogs ? 22 : 0), m.frogs ? 17 : 10, m.frogs ? pads[i] : 0x2a1c5e);
                disk(x + e, y - 18 - (m.frogs ? 22 : 0), 9, 0x2a1c5e);
            }
            round(x, y + 22, 40 + 8 * f, 10 + 38 * f, 20, 0x2a1c5e);
        }
    }
    void joking() {
        const float w = std::min(1080.f, s.R - s.L - 50);
        gradient(s.w * .5f, s.h * .72f, s.w, s.h * .56f, deep, 0, 215);
        leave();
        panel(cx, cy + 20, w, 92, 34);
        label(cx, cy + 20, Game::jokeText(g.joke), 33, white, w - 60);
        for (int i = 0; i < 3; i++)
            button(Act::Joke, cx, cy + 116 + i * 80, std::min(w, 760.f), 68, Game::punchText(g.joke, i), false, i, 28);
        notices();
    }
    void pager(float y, int pages, const string& name) {
        label(cx, y, name, 32, gold, 640);
        for (int d : {-1, 1}) {
            const int to = (g.sheet + d + pages) % pages;
            const float x = cx + d * 380;
            const bool lit = hot(Act::Page, x, y, 96, 72, to);
            if (lit)
                round(x, y, 80, 64, 24, white, 230);
            round(x, y, 68, 52, 20, pressed(Act::Page, to) ? 0x8a70f0 : 0x6a51cc);
            arrow(x + d * 5, y, d * PI * .5f, 26, white, .3f);
        }
    }
    void diary() {
        shade(175);
        const float w = std::min(1160.f, s.R - s.L - 50), l = cx - w * .5f;
        panel(cx, cy, w, 676, 36);
        const int sheet = std::clamp(g.sheet, 0, chapterCount + 1);
        if (sheet > chapterCount)
            recipesPage(w, l);
        else if (sheet < chapterCount) {
            pager(cy - 286, chapterCount + 2, chapterNames[sheet]);
            const int now = g.save.stage == Stage::End ? missionCount : steps_[g.step_()].mission;
            for (int i = 0; i < 4; i++) {
                const int m = sheet * 4 + i;
                const float y = cy - 188 + i * 106;
                const bool done = m < now, on = m == now;
                round(cx, y, w - 70, 94, 26, on ? gold : rim, done || on ? 255 : 100);
                round(cx, y, w - 76, 88, 23, on ? 0x6a3fb0 : deep, done || on ? 255 : 160, on ? panelLow : 0);
                star2(l + 92, y, 25, done ? gold : on ? white : 0x4a3a86, on ? .2f * sinf(g.time * 2) : 0);
                label(l + 136, y - (on ? 16 : 0), done || on ? missionNames[m] : "Aún por descubrir", 31, done || on ? white : dimText, w - 380, 0);
                if (on)
                    label(l + 136, y + 21, g.objective(), 24, soft, w - 240, 0);
                if (done)
                    label(l + w - 70, y, "Hecha", 25, 0x9dffb8, 120, 1);
            }
        } else {
            pager(cy - 286, chapterCount + 2, "Encargos: " + std::to_string(__builtin_popcount(g.save.sided)) + " de " + std::to_string(Save::sideCount));
            const float cw = (w - 60) / 2;
            for (int i = 0; i < Save::sideCount; i++) {
                const auto& q = sides[i];
                const float x = l + 30 + cw * (i % 2 + .5f), y = cy - 206 + (i / 2) * 82;
                const bool done = g.save.sided >> i & 1, open = g.sideOpen(i), offered = g.sideOffered(i), on = g.save.follow == i;
                bool lit = false;
                if (open)
                    lit = hot(Act::Follow, x, y, cw - 10, 74, i);
                round(x, y, cw - 10, 74, 20, on ? 0xd9a6ff : lit ? white : rim, done || open ? 255 : 100);
                round(x, y, cw - 16, 68, 17, open ? 0x55389c : deep, done || open ? 255 : 170);
                star2(x - cw * .5f + 38, y, 17, done ? gold : open ? 0xd9a6ff : 0x4a3a86);
                label(x - cw * .5f + 66, y - 15, done || open || offered ? q.title : "Más adelante...", 25, done || open ? white : dimText, cw - 90, 0);
                label(x - cw * .5f + 66, y + 16, done ? string("Premio: ") + q.prize : open ? q.hint : offered ? string("Lo pide: ") + whoNames[q.giver] : "", 22,
                      done ? 0x9dffb8 : soft, cw - 90, 0);
            }
        }
        button(Act::Back, cx, cy + 288, 300, 66, "Volver", true, 0, 32);
    }
    // El cartel no abre los retos: enseña dónde se juega cada uno y marca el camino.
    void board() {
        shade(150);
        const float w = std::min(1160.f, s.R - s.L - 50), l = cx - w * .5f, cw = (w - 60) / 2;
        panel(cx, cy, w, 676, 36);
        label(cx, cy - 294, "Retos del castillo", 38, gold);
        label(cx, cy - 252, "Toca uno y sigue la flecha: se juega allí. Estrellas: " + std::to_string(g.stars()), 26, soft, w - 80);
        constexpr const char* where[] = {"En el estadio, junto al aro dorado", "En el estadio, junto al cesto de bolas", "En el Gran Salón, junto a la gramola",
                                         "En el aula de Encantamientos", "En la mazmorra, junto a la olla", "En el invernadero, junto al atril"};
        for (int i = 0; i < Save::dareCount; i++) {
            const auto& d = dares[i];
            const float x = l + 30 + cw * (i % 2 + .5f), y = cy - 156 + (i / 2) * 156;
            const bool open = g.since(d.from), on = g.save.guide == i;
            bool lit = false;
            if (open)
                lit = hot(Act::Guide, x, y, cw - 14, 144, i);
            round(x, y, cw - 14, 144, 26, on ? 0xd9a6ff : lit ? white : rim, open ? 255 : 100);
            round(x, y, cw - 20, 138, 23, open ? 0x4b38a8 : deep, 255, panelLow);
            medal(x - cw * .5f + 62, y + 8, 33, g.save.medals[size_t(i)]);
            label(x - cw * .5f + 114, y - 44, open ? d.title : "Más adelante...", 28, open ? white : dimText, cw - 140, 0);
            if (!open) {
                label(x - cw * .5f + 114, y, "Se abre al avanzar el curso", 23, dimText, cw - 140, 0);
                continue;
            }
            label(x - cw * .5f + 114, y - 8, where[i], 23, soft, cw - 140, 0);
            char marks[64];
            snprintf(marks, sizeof marks, "%.0f · %.0f · %.0f%s", double(d.marks[0]), double(d.marks[1]), double(d.marks[2]), d.less ? " s" : "");
            label(x - cw * .5f + 114, y + 36, marks, 25, gold, cw - 140, 0);
        }
        button(Act::Back, cx, cy + 288, 300, 66, "Volver", false, 0, 32);
    }
    // La carta de la lechuza, en pergamino.
    void parchment() {
        shade(120);
        const float w = std::min(840.f, s.R - s.L - 60);
        round(cx, cy + 8, w, 610, 26, deep, 200);
        round(cx, cy, w, 610, 26, 0xd9b98a);
        round(cx, cy, w - 12, 598, 22, 0xfff3d9, 255, 0xf6dfb4);
        constexpr Color inkText = 0x4a2f4e;
        label(cx, cy - 254, "Recados de hoy", 40, 0x8a3f6a, w - 80);
        label(cx, cy - 208, "Para " + g.save.who.name + ", con prisa y una pluma de menos", 25, inkText, w - 80);
        for (int i = 0; i < Save::taskCount; i++) {
            const auto& t = tasks[g.save.task[size_t(i)] % taskKinds];
            const bool done = g.save.paid >> i & 1, way = !done && t.guide >= 0, on = way && g.save.guide == t.guide;
            const float y = cy - 126 + i * 104;
            bool lit = false;
            if (way)
                lit = hot(Act::Guide, cx, y, w - 60, 92, t.guide);
            round(cx, y, w - 60, 92, 22, on ? 0x9a6cf0 : lit ? 0x8a3f6a : 0xe6c592);
            round(cx, y, w - 66, 86, 19, done ? 0xdff0c8 : 0xfffaec);
            star2(cx - w * .5f + 74, y, 23, done ? 0xffb020 : 0xd8c4a0);
            label(cx - w * .5f + 112, y - 16, t.text, 27, inkText, w - 250, 0);
            const string state = done ? "¡Hecho! Diez monedas" : std::to_string(g.taskDone(i)) + " de " + std::to_string(t.count) + (way ? " · toca para ver el camino" : "");
            label(cx - w * .5f + 112, y + 20, state, 22, done ? 0x3f8a4a : 0x9a7a6a, w - 250, 0);
        }
        label(cx, cy + 176, g.save.paid == 7 ? "¡Todo hecho! Mañana, más." : "Si haces los tres, hay premio doble. Y si no, no pasa nada.", 24, inkText, w - 80);
        button(Act::Back, cx, cy + 246, 300, 72, "Guardar", true, 0, 32);
        purse(s.R - 24, s.T + 40);
    }
    // Se prueba en el propio cuarto: detrás se ve cómo queda.
    void decorate() {
        const int k = g.decorTry, price = Game::decorPrice(k);
        const bool mine = g.ownsDecor(g.decorSlot, k), rich = g.save.coins >= price;
        const float w = std::min(960.f, s.R - s.L - 60), y = s.B - 92;
        panel(cx, y, w, 156, 34);
        arrows(Act::Style, cx - w * .5f + 250, y + 14, 440, slotNames[g.decorSlot], decorNames[g.decorSlot][k], 0, false);
        button(Act::PlaceDecor, cx + w * .5f - 230, y + 18, 300, 78, mine ? "Poner" : rich ? "Comprar: " + std::to_string(price) : "Faltan " + std::to_string(price - g.save.coins), mine || rich, 0, 30);
        leave();
        purse(s.R - 24, s.T + 40);
    }
    // Recetario de pociones libres.
    void recipesPage(float w, float l) {
        pager(cy - 286, chapterCount + 2, "Pociones: " + std::to_string(g.potionsKnown()) + " de " + std::to_string(Save::potionCount));
        const float cw = (w - 60) / 4;
        for (int i = 0; i < Save::potionCount; i++) {
            const float x = l + 30 + cw * (i % 4 + .5f), y = cy - 198 + (i / 4) * 98;
            const int mix = g.save.mix[size_t(i)];
            round(x, y, cw - 10, 90, 20, rim, mix ? 255 : 90);
            round(x, y, cw - 16, 84, 17, mix ? 0x4b38a8 : deep, mix ? 255 : 170, mix ? panelLow : 0);
            if (!mix) {
                label(x, y, "?", 38, dimText);
                continue;
            }
            label(x, y - 21, potions[i].name, 23, brewTones[i % 6], cw - 30);
            const auto parts = Game::mixParts(mix - 1);
            for (int k = 0; k < 3; k++)
                ingredient(parts[size_t(k)], x + (k - 1) * 48, y + 17, 15);
        }
    }
    void wardrobe() {
        const auto& k = g.save.who.look;
        const float w = 470, x = s.R - 48 - w * .5f, top = cy - 300;
        panel(x, cy, w + 50, 620, 36);
        label(x, top + 34, "Tu armario", 38, gold, w);
        arrows(Act::Cape, x, top + 126, w, "Capa", capeNames[k.cape], 0, false);
        arrows(Act::Hat, x, top + 228, w, "Sombrero", hatNames[k.hat], 0, false);
        arrows(Act::Broom, x, top + 330, w, "Escoba", broomNames[k.broom], 0, false);
        arrows(Act::Pet, x, top + 432, w, "Mascota", petNames[g.save.pet], 0, false);
        button(Act::Back, x, top + 542, w, 72, "¡Listo!", true, 0, 34);
        bold(s.L + 40, s.B - 40, "Se gana más con cromos y encargos", 26, soft, s.R - s.L - w - 160, 0);
    }
    void finale() {
        shade(90);
        panel(cx, cy, 860, 640, 40);
        for (int i = 0; i < 9; i++)
            star2(cx + (i - 4) * 86, cy - 272 + 9 * sinf(g.time * 2 + i), i % 2 ? 12 : 19, i % 2 ? soft : gold, g.time);
        label(cx, cy - 214, "¡Curso superado!", 56, gold, 780);
        label(cx, cy - 156, g.save.who.name + (g.save.who.look.house >= 0 ? string(", de la casa ") + houses[g.save.who.look.house].name : ""), 32, white, 780);
        const string names[] = {"Puntos para tu casa", "Cromos", "Encargos", "Partidos ganados", "Goles", "Estrellas"};
        const string values[] = {std::to_string(g.save.points[size_t(std::max(0, g.save.who.look.house))]), std::to_string(__builtin_popcountll(g.save.cards)) + " de 40",
                                 std::to_string(__builtin_popcount(g.save.sided)) + " de 12", std::to_string(g.save.wins), std::to_string(g.save.goals), std::to_string(g.stars())};
        for (int i = 0; i < 6; i++) {
            const float x = cx + (i % 2 ? 200.f : -200.f), y = cy - 80 + (i / 2) * 82;
            round(x, y, 384, 70, 22, deep, 220);
            label(x - 174, y, names[i], 25, soft, 240, 0);
            label(x + 174, y, values[i], 31, gold, 130, 1);
        }
        label(cx, cy + 172, "Torrealba sigue abierto: quedan encargos, retos y cromos.", 26, white, 780);
        button(Act::Back, cx, cy + 246, 420, 82, "Seguir explorando", true, 0, 34);
    }
    void result() {
        shade(120);
        panel(cx, cy, 700, 520, 40);
        label(cx, cy - 206, g.resultTitle, 40, gold, 620);
        medal(cx, cy - 56, 66, g.resultMedal);
        constexpr const char* words[] = {"¡Casi! Prueba otra vez", "Medalla de bronce", "Medalla de plata", "¡Medalla de oro!"};
        label(cx, cy + 56, words[g.resultMedal], 38, white, 620);
        label(cx, cy + 104, g.resultText, 28, soft, 620);
        for (int i = 0; i < Save::dareCount; i++)
            if (g.resultTitle == dares[i].title)
                button(Act::Dare, cx - 160, cy + 192, 290, 78, "Otra vez", false, i, 32);
        button(Act::Back, cx + 160, cy + 192, 290, 78, "Seguir", true, 0, 34);
    }
    // ---- Marcador y mandos de vuelo ----
    void sportHud() {
        const auto& f = g.flight;
        char t[48];
        const int left = int(ceilf(std::max(0.f, f.left)));
        V3 to = f.ball;
        string tip;
        if (f.sport == Sport::Rings) {
            to = f.rings[size_t(f.ring)].p;
            snprintf(t, sizeof t, "Aro %d de %d", f.ring + 1, int(f.rings.size()));
            panel(cx, s.T + 50, 420, 66, 30, 220);
            label(cx - 184, s.T + 50, t, 31, white, 230, 0);
            snprintf(t, sizeof t, "%.1f", double(f.clock));
            label(cx + 184, s.T + 50, t, 31, gold, 130, 1);
        } else if (f.sport == Sport::Match) {
            const int mine = std::max(0, f.crew[0].look.house), other = std::max(0, f.crew[4].look.house);
            panel(cx, s.T + 50, 440, 72, 32, 225);
            crest(cx - 184, s.T + 50, 25, mine);
            crest(cx + 184, s.T + 50, 25, other);
            label(cx - 116, s.T + 50, std::to_string(f.score[0]), 40, white, 90);
            label(cx + 116, s.T + 50, std::to_string(f.score[1]), 40, white, 90);
            snprintf(t, sizeof t, "%d:%02d", left / 60, left % 60);
            label(cx, s.T + 50, t, 33, left <= 15 ? 0xff9fb0 : gold, 120);
        } else {
            panel(cx, s.T + 50, 400, 66, 30, 220);
            label(cx - 172, s.T + 50, f.dare ? "Goles: " + std::to_string(f.score[0]) : "Goles: " + std::to_string(f.score[0]) + " de 5", 31, white, 230, 0);
            if (f.dare)
                label(cx + 172, s.T + 50, std::to_string(left), 33, left <= 10 ? 0xff9fb0 : gold, 90, 1);
        }
        if (f.sport != Sport::Rings) {
            if (f.holder == 0) {
                to = hoop(true, 1);
                tip = (to - g.p).flat().len() < 15 ? "¡Tira!" : "A los aros";
            } else
                tip = f.spark ? "¡Chispa!" : f.holder > 0 && f.crew[size_t(f.holder)].team == 0 ? "¡Desmárcate!" : "La bola";
            if (f.spark && f.holder != 0)
                to = f.sparkAt;
        } else {
            const float up = to.y - 1 - g.p.y;
            tip = up > 2 ? "Sube" : up < -2 ? "Baja" : "";
        }
        const V d = (to - g.p).flat();
        const float px = cx + 266;
        disk(px, s.T + 50, 30, rim, 215);
        disk(px, s.T + 50, 26, panelLow, 225);
        navigation(px, s.T + 50, wrap(d.dir() - g.camYaw), 18, gold);
        if (!tip.empty())
            round(cx, s.T + 112, width(tip.c_str(), 29) + 44, 44, 22, panelLow, 200);
        bold(cx, s.T + 112, tip, 29, gold, 300);
        if (f.holder == 0 && f.steal > .1f)
            bold(cx, cy + 120, "¡Que te la quitan! Pasa", 34, 0xffb0b0, 600);
    }
    void flying() {
        circle(Act::Jump, s.R - 88, s.B - 226, 56, 0x4b38a8);
        arrow(s.R - 88, s.B - 226, 0, 42, white, .28f);
        circle(Act::Dive, s.R - 88, s.B - 92, 56, 0x4b38a8);
        arrow(s.R - 88, s.B - 92, PI, 42, white, .28f);
        const auto& f = g.flight;
        if (f.sport == Sport::None) {
            circle(Act::Ride, s.R - 222, s.B - 92, 52, 0x2f8a8c);
            broomIcon(s.R - 222, s.B - 92);
            circle(Act::Spell, s.R - 340, s.B - 84, 44, g.wandLight ? 0xe09a2a : 0x4b38a8);
            star2(s.R - 340, s.B - 84, 25, g.wandLight ? white : gold);
            return;
        }
        if (f.sport == Sport::Rings)
            return;
        const bool mine = f.holder == 0, steal = f.holder > 0 && f.crew[size_t(f.holder)].team == 1;
        if (mine || steal) {
            circle(Act::Use, s.R - 232, s.B - 150, 66, mine ? 0xff9f2e : 0x3a9a6a);
            label(s.R - 232, s.B - 150, mine ? "Tirar" : "Quitar", 32, white, 116);
        }
        if (mine && f.sport == Sport::Match) {
            circle(Act::Spell, s.R - 370, s.B - 92, 52, 0x4b38a8);
            label(s.R - 370, s.B - 92, "Pasar", 27, white, 92);
        }
    }
    void broomIcon(float x, float y) {
        line({x - 8, y + 8}, {x + 26, y - 26}, 7, 0xd59a5e);
        tri({x - 2, y + 14}, {x - 14, y + 2}, {x - 34, y + 30}, gold);
        tri({x - 2, y + 14}, {x - 34, y + 30}, {x - 18, y + 36}, 0xffa62e);
    }
