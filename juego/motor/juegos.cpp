#include "juego.h"
namespace magos {
// Minijuegos de mesa: pociones, baile y canciones. También duendes, criaturas y objetos sueltos.
// ---- Pociones ----
void Game::openBrew(int recipe, bool dare) {
    brew = {};
    brew.recipe = recipe;
    brew.dare = dare;
    brew.needle = .1f;
    show(Page::Brew);
    sound(Sound::Bubble);
}
void Game::brewTouch(V pos, bool down) {
    if (brew.step != 1)
        return;
    // Remover: cuenta el ángulo que recorre el dedo alrededor del caldero, en cualquier sentido.
    const V c{(screen.L + screen.R) * .5f, (screen.T + screen.B) * .5f + 60};
    const V d = pos - c;
    if (!down || d.len() < 34) {
        brew.touching = false;
        return;
    }
    const float a = d.dir();
    if (brew.touching) {
        const float turn = std::min(fabsf(wrap(a - brew.angle)), .9f);
        const int before = int(brew.stir);
        brew.stir += turn / TAU;
        if (int(brew.stir) != before)
            sound(Sound::Bubble, .8f, before);
    }
    brew.touching = true;
    brew.angle = a;
}
void Game::brewStep(float dt) {
    auto& b = brew;
    b.shake = std::max(0.f, b.shake - dt);
    if (b.done > 0) {
        if ((b.done += dt) > 1.7f)
            brewDone();
        return;
    }
    b.clock += dt;
    if (b.step == 1) {
        if (keys[int(Key::Accept)])
            b.stir += dt * .9f;
        if (b.stir >= 4) {
            b.step = 2;
            b.needle = 0;
            sound(Sound::Good);
        }
    } else if (b.step == 2) {
        // La aguja recorre los colores de ida y vuelta, más despacio con cada fallo.
        b.needle += dt * std::max(.22f, .52f - .1f * b.misses);
        if (b.needle > 2)
            b.needle -= 2;
    }
}
void Game::brewDone() {
    const int recipe = brew.recipe, misses = brew.misses;
    const float clock = brew.clock;
    if (brew.dare) {
        dareDone(4, clock);
        return;
    }
    show(Page::Play);
    spawn(p + Y * 2, 40, 0x9dffb8, 4, .13f);
    const string grade = misses == 0 ? "¡Matrícula de honor!" : misses < 3 ? "¡Notable alto!" : "¡Aprobado con burbujas!";
    if (recipe == 3) {
        sideStep(8, 0);
        say({{Zarza, "¡Lista! Ahora, de un trago. No pienses en el color."},
             {Nobody, "Notas un cosquilleo en la cabeza. Mucho cosquilleo. Demasiado."},
             {Zarza, "Funciona. A ver, crecer no ha crecido, pero... ¿a que el arcoíris te sienta bien?"},
             {Zarza, "Se pasa en unos minutos. O en unos años. Es que se me ha borrado la etiqueta."}},
            [this] { sideWon(8); });
        return;
    }
    if (save.stage == Stage::Potion) {
        earn(20, "");
        say({{Zarza, grade + " Tu poción Luciérnaga brilla y no ha explotado casi nada."},
             {Zarza, "Mañana, al aire libre: la capitana Rayo os espera en el estadio. Abrochaos las ideas."}},
            [this] { nextDay(Stage::Broom, "Noviembre", Place::Courtyard, {0, 0, 66}, PI); });
    } else if (save.stage == Stage::ExamPotion) {
        earn(20, "");
        say({{Zarza, grade + " La poción de Nube flota sola. Apruebas y además hueles a merengue."}, {Zarza, "Te falta el examen de vuelo. La capitana ya está en el estadio."}},
            [this] {
                setStage(Stage::ExamBroom);
                announce("Siguiente examen", "Vuelo, con la capitana Rayo", gold);
            });
    } else
        say({{Zarza, grade + " Practicar pociones es gratis. Limpiar el techo, no tanto."}});
}
// ---- Baile ----
// Un vals propio: compás de tres, una nota por paso.
float Game::danceTime(int i) {
    static constexpr float beat = .56f;
    // Alguna corchea al final de cada frase.
    const int phrase = i / 8, k = i % 8;
    return 2.6f + (phrase * 8 + (k < 6 ? k : 6 + (k - 6) * .5f)) * beat;
}
int Game::danceLane(int i) {
    static constexpr int lanes[danceNotes] = {0, 2, 1, 3, 0, 2, 1, 3, 1, 1, 2, 0, 3, 3, 1, 2, 0, 3, 0, 3, 2, 1, 2, 1, 0, 1, 2, 3, 2, 1, 0, 2};
    return lanes[i];
}
void Game::openDance(bool golem, bool dare) {
    dance = {};
    dance.golem = golem;
    dance.dare = dare;
    show(Page::Dance);
}
void Game::dancePad(int lane) {
    auto& d = dance;
    static constexpr int melody[danceNotes] = {67, 71, 74, 79, 78, 74, 71, 69, 67, 72, 76, 79, 76, 74, 72, 71, 69, 74, 78, 81, 79, 78, 76, 74, 71, 74, 79, 83, 81, 78, 79, 79};
    d.flash[lane] = 1;
    // Se admite un cuarto de segundo de adelanto o de retraso.
    for (int i = d.next; i < danceNotes && danceTime(i) < d.clock + .26f; i++)
        if (!d.state[i] && danceLane(i) == lane && fabsf(danceTime(i) - d.clock) < .26f) {
            d.state[i] = 1;
            d.hits++;
            const bool sharp = fabsf(danceTime(i) - d.clock) < .11f;
            d.word = sharp ? "¡Perfecto!" : "¡Bien!";
            d.wordTime = .6f;
            sound(Sound::Note, 1, melody[i]);
            return;
        }
    sound(Sound::Step, .7f);
}
void Game::danceStep(float dt) {
    auto& d = dance;
    // Acompañamiento de vals: un bajo y dos golpes.
    constexpr float beat = .56f;
    const int before = int(floorf((d.clock - 2.6f) / beat));
    d.clock += dt;
    const int now = int(floorf((d.clock - 2.6f) / beat));
    if (now != before && now < 40) {
        constexpr int bass[] = {43, 48, 50, 43}, high[] = {59, 64, 66, 59};
        const int bar = ((now + 6) / 3) % 4, k = (now + 6) % 3;
        sound(Sound::Note, k ? .3f : .6f, k ? high[bar] : bass[bar]);
    }
    d.wordTime = std::max(0.f, d.wordTime - dt);
    for (float& f : d.flash)
        f = std::max(0.f, f - dt * 4);
    while (d.next < danceNotes && danceTime(d.next) < d.clock - .26f) {
        if (!d.state[d.next]) {
            d.state[d.next] = 2;
            static const char* const slips[] = {"¡Uy, un pisotón!", "Eso ha sido un tropiezo artístico", "¡Ay, mi juanete!"};
            d.word = slips[d.next % 3];
            d.wordTime = .7f;
        }
        d.next++;
    }
    if (d.clock > danceTime(danceNotes - 1) + 1.6f)
        danceDone();
}
void Game::danceDone() {
    const int hits = dance.hits;
    if (dance.dare) {
        dareDone(2, float(hits));
        return;
    }
    show(Page::Play);
    spawn(p + Y * 2, 60, gold, 5, .13f);
    if (dance.golem) {
        sideStep(11, 0);
        say({{Guardian, hits > 20 ? "¡HE BAILADO! ¡Y SOLO HE ROTO CUATRO BALDOSAS!" : "¡HE BAILADO! MAL. PERO CON MUCHO SENTIMIENTO."},
             {Nobody, "En el piso de abajo, un armario se cae. Nadie se atreve a protestar."}, {Guardian, "TOMA. ERA LA CORONA DE UNA REINA. DECÍA QUE LE APRETABA."}},
            [this] { sideWon(11); });
        return;
    }
    if (save.stage == Stage::Dance) {
        earn(10 + hits / 3, "");
        say({{Iria, hits > 24 ? "¡Has bailado como una hoja en otoño! Pero sin caerte." : hits > 12 ? "¡Qué divertido! Solo me has pisado un poquito." : "Tus pies tienen ideas propias. ¡Me encanta!"},
             {Brezo, "Aprovecho que la música para: alguien ha dejado abierta la jaula de los duendes."},
             {Brezo, "Están en la biblioteca, ordenando los libros por sabor. Mañana hay que atraparlos."}},
            [this] { nextDay(Stage::Pixies, "Enero", Place::Lobby, {0, 0, 9}, 0); });
    }
}
// ---- Canciones ----
void Game::openSimon(bool frogs, bool dare) {
    simon = {};
    simon.frogs = frogs;
    simon.dare = dare;
    simon.rounds = dare ? 99 : 3;
    const int first = dare ? 2 : 3;
    for (int i = 0; i < first; i++)
        simon.tune.push_back(rng.pick(4));
    simon.wait = 1.2f;
    show(Page::Simon);
}
void Game::simonStep(float dt) {
    auto& s = simon;
    for (float& f : s.flash)
        f = std::max(0.f, f - dt * (s.listening ? 3.4f : 2.2f));
    if (s.done > 0) {
        if ((s.done += dt) > 1.3f)
            simonDone();
        return;
    }
    if (s.listening)
        return;
    // Las plantas cantan y después se repite. Con fallos cantan más despacio.
    if ((s.wait -= dt) > 0)
        return;
    if (s.at < int(s.tune.size())) {
        const int n = s.tune[s.at++];
        s.flash[n] = 1;
        constexpr int notes[] = {60, 64, 67, 72};
        sound(Sound::Note, 1.2f, notes[n] - (s.frogs ? 12 : 0));
        s.wait = .62f + .12f * std::min(s.misses, 3);
    } else {
        s.at = 0;
        s.listening = true;
    }
}
void Game::simonPad(int i) {
    auto& s = simon;
    if (!s.listening || s.done > 0)
        return;
    constexpr int notes[] = {60, 64, 67, 72};
    s.flash[i] = 1;
    sound(Sound::Note, 1.2f, notes[i] - (s.frogs ? 12 : 0));
    if (s.tune[s.at] != i) {
        s.misses++;
        sound(Sound::Bad);
        if (s.dare) {
            s.done = .01f;
            return;
        }
        s.listening = false;
        s.at = 0;
        s.wait = 1.3f;
        return;
    }
    if (++s.at < int(s.tune.size()))
        return;
    s.round++;
    s.at = 0;
    s.listening = false;
    s.wait = 1.2f;
    if (s.round >= s.rounds)
        s.done = .01f;
    else {
        s.tune.push_back(rng.pick(4));
        sound(Sound::Spark);
    }
}
void Game::simonDone() {
    if (simon.dare) {
        dareDone(5, simon.round ? float(simon.tune.size() - 1) : 0.f);
        return;
    }
    show(Page::Play);
    if (!simon.frogs)
        daily(TaskKind::Song);
    spawn(p + Y * 2, 50, 0x9dffb8, 4, .13f);
    if (simon.frogs) {
        sideStep(7, 0);
        say({{Leo, "¡Afinadísimo! La del fondo ha llorado. O es que es una rana."}, {Nobody, "Una rana con pajarita salta a tus pies y te mira como a su representante."}, {Leo, "Creo que te ha contratado."}},
            [this] { sideWon(7); });
        return;
    }
    if (save.stage == Stage::Plants) {
        earn(15, "");
        say({{Pilar, "¡Qué coro! La violeta lleva meses sin cantar para nadie."}, {Pilar, "Me ha dicho algo al oído: esta noche habrá fuegos fatuos en el bosque. Llévate la varita encendida."}},
            [this] { nextDay(Stage::Forest, "Una noche de abril", Place::Courtyard, {-14, 0, 106}, PI * 1.5f); });
    } else
        say({{Pilar, "¡Otra, otra! Digo... no, que se emocionan y luego no duermen."}});
}
// ---- Duendes, criaturas y objetos sueltos ----
void Game::creatures(float dt) {
    for (auto& c : critters) {
        c.rest -= dt;
        c.phase += dt;
        c.fright = std::max(0.f, c.fright - dt);
        const V away = c.p.flat() - p.flat();
        const float d = away.len();
        if (c.kind == Kind::Pixie) {
            // Los duendes van de estante en estante y se paran a reírse.
            if (c.rest <= 0 && c.to.len2() == 0) {
                for (int k = 0; k < 8; k++) {
                    const V q{rng.range(-10.5f, 10.5f), rng.range(-12.5f, 12)};
                    if (world.free(at(q), .5f) && (q - p.flat()).len() > 5) {
                        c.to = q;
                        break;
                    }
                }
            }
            if (c.to.len2() > 0) {
                const V go = c.to - c.p.flat();
                if (go.len() < .4f) {
                    c.to = {};
                    c.rest = 2.6f + rng.range(0, 1.5f) + .5f * save.help;
                } else {
                    c.p += at(go.unit() * (6.5f * dt));
                    c.yaw = go.dir();
                }
                c.p.y = mix(c.p.y, 2.6f, follow(4, dt));
            } else {
                c.p.y = mix(c.p.y, .9f, follow(5, dt));
                c.yaw = lerpAngle(c.yaw, (away * -1.f).dir(), follow(5, dt));
            }
        } else {
            // Las criaturas se asustan de quien corre cerca; si se va despacio, se dejan acercar.
            const bool fed = save.progress >> c.id & 1;
            if (!fed && d < 7 && run > .62f && c.fright <= 0 && page == Page::Play) {
                c.fright = 2.2f;
                const V center{-46, 150};
                c.to = center + fwd((c.p.flat() - center).dir() + rng.range(1.6f, 2.8f)) * 5;
                sound(Sound::Spark, .5f);
                if (!(save.progress & 0x100)) {
                    save.progress |= 0x100;
                    announce("¡Se ha asustado!", "Acércate despacio, moviendo poco la palanca", 0xffd1e4, 4);
                }
            }
            float speed = 0;
            if (c.to.len2() > 0) {
                const V go = c.to - c.p.flat();
                if (go.len() < .3f)
                    c.to = {};
                else {
                    speed = 5.5f;
                    c.p += at(go.unit() * std::min(go.len(), speed * dt));
                    c.yaw = lerpAngle(c.yaw, go.dir(), follow(9, dt));
                }
            } else if (d < 6)
                c.yaw = lerpAngle(c.yaw, (away * -1.f).dir(), follow(4, dt));
            c.run = mix(c.run, speed > 0 ? 1 : 0, follow(8, dt));
        }
        if (c.spot >= 0 && c.spot < int(world.spots.size()))
            world.spots[c.spot].p = {c.p.x, c.kind == Kind::Pixie ? 0 : c.p.y, c.p.z};
    }
    for (size_t i = 0; i < items.size(); i++) {
        auto& it = items[i];
        it.phase += dt;
        if (it.hop) {
            // Calcetines y semillas: brincan alrededor de su sitio.
            it.rest -= dt;
            if (it.rest <= 0) {
                it.rest = rng.range(.7f, 1.3f);
                const V q = it.home.flat() + fwd(rng.range(0, TAU)) * rng.range(.5f, 3);
                it.to = world.free(at(q), .4f) ? q : it.home.flat();
            }
            const V go = it.to - it.p.flat();
            it.p += at(go * std::min(1.f, 3.2f * dt));
            it.p.y = it.home.y + .75f * fabsf(sinf(it.phase * 5));
        }
        const float reach = ride == Ride::Broom ? 2.6f : 1.6f;
        const V3 body = p + Y * .8f;
        if (page == Page::Play && !dialog() && !travel.on && (it.p.flat() - body.flat()).len() < reach && fabsf(it.p.y - body.y) < 2.4f) {
            const Item got = it;
            spawn(got.p + Y * .4f, 30, lilac, 4, .11f);
            items.erase(items.begin() + long(i));
            if (got.side < 0)
                dailyFound(got);
            else
                sideStep(got.side, got.n);
            break;
        }
    }
    // Bloques que suben al levitarlos.
    for (int i = 0; i < blockCount; i++)
        if (liftedMask >> i & 1)
            lifted[i] = std::min(1.f, lifted[i] + dt * .8f);
    chestOpen = chestOpen > 0 ? std::min(1.f, chestOpen + dt * 1.4f) : 0;
}
} // namespace magos
