#include "juego.h"
namespace magos {
// La barca, la escoba y el escobalón.
namespace {
constexpr float ballSpeed = 26;
constexpr V3 course[] = {{62, 9, 150}, {80, 12, 124}, {58, 13, 96},  {20, 9, 92},   {0, 11, 72},    {0, 15, 40},
                         {-6, 12, 14}, {-26, 14, 8},  {-58, 10, 48}, {-74, 7, 100}, {-36, 19, 142}, {12, 14, 152}};
constexpr V3 lesson[] = {{44, 4, 150}, {62, 5, 142}, {72, 7, 128}, {62, 8, 118}, {51, 8, 132}, {58, 6, 150}};
} // namespace
void Game::mount(bool on) {
    if (on) {
        ride = Ride::Broom;
        vel = {0, 3.5f, 0};
        grounded = false;
        sitting = 0;
        sound(Sound::Jump);
        spawn(p + Y * .4f, 14, broomTones[save.who.look.broom], 3, .09f);
        return;
    }
    ride = Ride::None;
    vel = {};
    vy = 0;
    grounded = false;
    p.y = std::max(p.y, world.ground(p.flat(), p.y));
    world.separate(p, bodyRadius);
}
void Game::stopSport() {
    flight = {};
    if (ride == Ride::Broom && !travel.on) {
        p = {33.4f, 0, 150};
        yaw = camYaw = PI * .5f;
        mount(false);
        view(10);
    }
}
void Game::startRings(bool first, bool dare) {
    flight = {};
    flight.sport = Sport::Rings;
    flight.dare = dare;
    vector<V3> points;
    if (first)
        points.assign(std::begin(lesson), std::end(lesson));
    else
        points.assign(std::begin(course), std::end(course));
    for (size_t i = 0; i < points.size(); i++) {
        const V from = i ? points[i - 1].flat() : p.flat(), to = i + 1 < points.size() ? points[i + 1].flat() : points[i].flat() * 2 - from;
        flight.rings.push_back({points[i], (to - from).dir()});
    }
    if (ride != Ride::Broom)
        mount(true);
    show(Page::Play);
    sound(Sound::Whistle);
    announce(first ? "¡A volar!" : "¡Doce aros!", "Flecha arriba para subir, flecha abajo para bajar", spark, 4);
}
void Game::startShots(bool dare) {
    flight = {};
    flight.sport = Sport::Shots;
    flight.dare = dare;
    flight.left = dare ? 60 : 0;
    flight.crew = {{0, 1, p, {}, 0, 0, 0, 0, save.who.look}, {1, 0, hoop(true, 1), {}, PI, 0, 0, 0, lookOf(Rayo)}};
    flight.ball = arena + V3{0, 6, 4};
    if (ride != Ride::Broom)
        mount(true);
    show(Page::Play);
    sound(Sound::Whistle);
    announce("¡A tirar!", "Coge la bola y acércate a los aros del norte", spark, 4);
}
void Game::startMatch(bool friendly, int league) {
    flight = {};
    flight.sport = Sport::Match;
    flight.friendly = friendly;
    flight.league = league;
    flight.left = 180;
    const int mine = std::max(0, save.who.look.house);
    int rival = (mine + (save.stage == Stage::Match1 ? 1 : save.stage == Stage::Match2 ? 2 : 3)) % houseCount;
    if (friendly)
        rival = (mine + 1 + rng.pick(3)) % houseCount;
    if (league >= 0)
        rival = league;
    for (int i = 0; i < 8; i++) {
        const int team = i / 4, role = i % 4;
        Flyer f{team, role, {}, {}, 0, 0, 0, 0, {}};
        // El primero es quien juega; el portero propio es el segundo y el rival, el quinto.
        const bool keeper = i == 1 || i == 4;
        f.role = keeper ? 0 : i == 0 ? 1 : role;
        f.look = i == 0 ? save.who.look : Look{(i * 2 + 1) % skinCount, (i * 5 + 2) % hairCount, i % 6, i == 6 ? 1 : 0, team ? rival : mine};
        const float side = team ? -1.f : 1.f;
        f.p = keeper ? arena + V3{0, 6, side * (arenaHalf.z - 1.4f)} : arena + V3{(f.role - 2) * 8.f, 5, side * 11};
        f.yaw = team ? PI : 0;
        flight.crew.push_back(f);
    }
    if (ride != Ride::Broom)
        mount(true);
    p = arena + V3{0, 5, 12};
    vel = {};
    yaw = camYaw = 0;
    flight.crew[0].p = p;
    flight.ball = arena + V3{0, 7, 0};
    show(Page::Play);
    view(10);
    sound(Sound::Whistle);
    announce("¡Empieza el partido!", string("Casa ") + houses[mine].name + " contra casa " + houses[rival].name, gold, 4);
}
void Game::shoot(int who) {
    auto& f = flight;
    const auto& me = f.crew[who];
    const bool north = me.team == 0;
    // Quien juega apunta solo al aro más alejado del portero rival.
    int best = rng.pick(3);
    if (who == 0) {
        float far = -1;
        for (int i = 0; i < 3; i++)
            for (const auto& k : f.crew)
                if (k.role == 0 && k.team != me.team && (k.p + Y - hoop(north, i)).len() > far) {
                    far = (k.p + Y - hoop(north, i)).len();
                    best = i;
                }
    }
    f.hoopIndex = best;
    V3 to = hoop(north, best);
    // Los demás fallan de vez en cuando.
    if (who != 0 && rng.range() < (me.team ? rivalManner().miss + .07f * save.help : .36f))
        to += V3{rng.pick(2) ? 2.6f : -2.6f, 1.6f, 0};
    f.speed = (to - f.ball).unit() * ballSpeed;
    f.shot = true;
    f.shooter = who;
    f.holder = -1;
    f.flight = 0;
    f.crew[who].cool = .8f;
    f.steal = 0;
    sound(Sound::Jump, 1);
}
void Game::pass(int who) {
    auto& f = flight;
    const auto& me = f.crew[who];
    int best = -1;
    float value = 1e9f;
    for (int i = 0; i < int(f.crew.size()); i++) {
        const auto& o = f.crew[i];
        if (i == who || o.team != me.team || o.role == 0)
            continue;
        const float d = (o.p - me.p).len() - (i == 0 ? 9 : 0) + (o.p.z - me.p.z) * (me.team ? -.3f : .3f);
        if (d < value) {
            value = d;
            best = i;
        }
    }
    if (best < 0)
        return;
    const V3 to = f.crew[best].p + Y + f.crew[best].v * .4f, d = to - f.ball;
    f.speed = d.unit() * std::clamp(d.len() * 1.8f, 12.f, 22.f);
    f.holder = -1;
    f.shot = false;
    f.crew[who].cool = .7f;
    f.steal = 0;
    sound(Sound::Spark, .7f);
}
void Game::sportStep(float dt) {
    auto& f = flight;
    if (f.sport == Sport::None)
        return;
    const V3 body = p + Y;
    if (f.sport == Sport::Rings) {
        if (dialog())
            return;
        f.clock += dt;
        const auto& r = f.rings[f.ring];
        if ((r.p - body).len2() > sq(3.3f))
            return;
        spawn(r.p, 40, gold, 7, .14f);
        sound(Sound::Note, 1.2f, 67 + f.ring);
        daily(TaskKind::Rings);
        if (++f.ring < int(f.rings.size()))
            return;
        const float clock = f.clock;
        const bool dare = f.dare;
        const Stage s = save.stage;
        sound(Sound::Fanfare);
        stopSport();
        if (dare) {
            dareDone(0, clock);
            return;
        }
        char text[40];
        snprintf(text, sizeof text, "%.1f segundos", double(clock));
        if (s == Stage::Broom)
            say({{Rayo, "¡Y sin caerte! La primera vez yo acabé en el lago. Dos veces. El mismo día."},
                 {Rayo, "La escoba ya es tuya: el botón de la escoba la llama siempre que estés fuera."},
                 {Rayo, "Cuando quieras, habla conmigo y probamos el recorrido grande. Doce aros."}},
                [this] {
                    earn(15, "Ya sabes volar");
                    setStage(Stage::Rings);
                });
        else if (s == Stage::Rings) {
            save.race = !save.race || clock * 10 < save.race ? int(clock * 10) : save.race;
            say({{Rayo, string("¡Doce de doce! ") + text + ". He visto rayos más lentos."}, {Rayo, "Ahora, puntería. Avísame cuando quieras tirar a los aros."}},
                [this] {
                    earn(15, "Recorrido completo");
                    setStage(Stage::Shots);
                });
        } else if (s == Stage::ExamBroom) {
            save.race = !save.race || clock * 10 < save.race ? int(clock * 10) : save.race;
            say({{Rayo, string("Examen de vuelo: ") + text + ". ¡Aprobadísimo!"}, {Rayo, "Descansa. Mañana jugamos la final, y todo Torrealba estará en las gradas."}},
                [this] {
                    earn(20, "");
                    nextDay(Stage::Match3, "El día de la final", Place::Courtyard, {31, 0, 136}, 0);
                });
        }
        return;
    }
    matchStep(dt);
}
void Game::matchStep(float dt) {
    auto& f = flight;
    if (dialog() || f.crew.empty())
        return;
    const bool match = f.sport == Sport::Match;
    if (match || f.dare)
        f.left -= dt;
    f.cheer = std::max(0.f, f.cheer - dt);
    f.crew[0].p = p;
    f.crew[0].v = vel;
    f.crew[0].yaw = yaw;
    const Manner style = rivalManner();
    const float skill = std::max(.42f, rivalSkill() - (f.league >= 0 ? 0 : .11f * save.help));
    for (auto& c : f.crew)
        c.cool = std::max(0.f, c.cool - dt);
    auto give = [&](int who) {
        f.holder = who;
        f.shot = false;
        f.steal = 0;
        f.crew[who].hold = 0;
        if (who == 0)
            sound(Sound::Spark);
    };
    // Quién persigue la bola en cada equipo, además de quien juega.
    int chaser[2] = {-1, -1};
    float near[2] = {1e9f, 1e9f};
    for (int i = 1; i < int(f.crew.size()); i++) {
        const auto& c = f.crew[i];
        const float d = (c.p + Y - f.ball).len2();
        if (c.role && d < near[c.team]) {
            near[c.team] = d;
            chaser[c.team] = i;
        }
    }
    const int side = f.holder >= 0 ? f.crew[f.holder].team : -1;
    for (int i = 1; i < int(f.crew.size()); i++) {
        auto& c = f.crew[i];
        const bool north = c.team == 0; // Hacia dónde ataca.
        V3 to = c.p;
        float speed = c.team ? 12.6f * skill * style.speed : 11.f;
        if (c.role == 0) {
            // El portero sigue la bola; si va a puerta, corre hacia ese aro.
            const V3 mid = hoop(!north, 1);
            const bool alarm = f.shot && f.crew[f.shooter].team != c.team;
            to = alarm ? hoop(!north, f.hoopIndex) - Y : V3{arena.x + std::clamp((f.ball.x - arena.x) * .5f, -4.f, 4.f), 6, mid.z};
            to.z = mid.z + (north ? -1.1f : 1.1f);
            speed = c.team ? (match ? 5.6f * skill * style.keeper : 3.6f) : 5.4f + .5f * save.help;
            if (f.holder == i && (c.hold += dt) > 1.1f)
                pass(i);
        } else if (f.holder == i) {
            c.hold += dt;
            const V3 goal = hoop(north, 1);
            to = {goal.x + 6 * sinf(time * .9f + i), 6.5f, goal.z + (north ? 6.f : -6.f)};
            const float d = fabsf(c.p.z - goal.z);
            if (d < (c.team ? style.shoot : 13) && c.hold > .7f)
                shoot(i);
            else if (c.hold > 2.2f && rng.range() < dt * (c.team ? style.pass : .9f))
                pass(i);
        } else if (side == c.team) {
            // Desmarque: por delante y por las bandas.
            to = {arena.x + (i % 2 ? 11.f : -11.f), 6 + 1.5f * sinf(time + i), std::clamp(f.ball.z + (north ? -9.f : 9.f), arena.z - 30, arena.z + 30)};
        } else if (chaser[c.team] == i) {
            to = f.ball - Y;
        } else {
            const V3 own = hoop(!north, 1);
            to = mix(f.ball, own, .45f) + X * (i % 2 ? 6.f : -6.f);
            to.y = 6;
        }
        const V3 d = to - c.p;
        const V3 wish = d.unit() * std::min(speed, d.len() * 3);
        c.v = mix(c.v, wish, follow(3.2f, dt));
        // Cada cual deja sitio a los demás.
        for (const auto& o : f.crew)
            if (&o != &c && (o.p - c.p).len2() < 2.2f)
                c.v += (c.p - o.p).unit() * (6 * dt);
        c.p += c.v * dt;
        c.p.y = std::clamp(c.p.y, 1.2f, 13.f);
        const float old = c.yaw;
        const V look = c.role == 0 && c.v.flat().len() < 2 ? f.ball.flat() - c.p.flat() : c.v.flat();
        if (look.len2() > .2f)
            c.yaw = lerpAngle(c.yaw, look.dir(), follow(6, dt));
        c.bank = mix(c.bank, std::clamp(wrap(c.yaw - old) / std::max(dt, 1e-4f) * .16f, -.6f, .6f), follow(5, dt));
    }
    // La bola.
    if (f.holder >= 0) {
        const auto& h = f.crew[f.holder];
        f.ball = h.p + Y * .75f + at(fwd(h.yaw) * .55f + fwd(h.yaw).right() * .3f);
        int thief = -1;
        for (int i = 0; i < int(f.crew.size()); i++)
            if (i != 0 && f.crew[i].team != h.team && f.crew[i].role && f.crew[i].cool <= 0 && (f.crew[i].p - h.p).len2() < sq(2))
                thief = i;
        f.steal = thief >= 0 ? f.steal + dt : std::max(0.f, f.steal - dt * 2);
        const float resist = f.holder == 0 ? (style.resist + .2f) + .4f * save.help : h.team ? .9f : 1.2f + .3f * save.help;
        if (thief >= 0 && f.steal > resist) {
            f.crew[f.holder].cool = 1;
            if (f.holder == 0)
                sound(Sound::Bad, .6f);
            give(thief);
        }
    } else {
        const V3 old = f.ball;
        f.ball += f.speed * dt;
        f.flight += dt;
        if (f.shot) {
            const bool north = f.crew[f.shooter].team == 0;
            const float line = hoop(north, 0).z;
            if ((old.z - line) * (f.ball.z - line) <= 0) {
                // Justo en la línea: aro, portero o fuera.
                const V3 at_ = mix(old, f.ball, sat((line - old.z) / (f.ball.z - old.z + (f.ball.z == old.z ? 1e-5f : 0))));
                int keeper = -1;
                for (int i = 0; i < int(f.crew.size()); i++)
                    if (f.crew[i].role == 0 && f.crew[i].team != f.crew[f.shooter].team)
                        keeper = i;
                const bool in = (at_ - hoop(north, f.hoopIndex)).len() < hoopRadius;
                const bool saved = in && keeper >= 0 && ((f.crew[keeper].p + Y - at_).flat().len() < 1.5f && fabsf(f.crew[keeper].p.y + 1 - at_.y) < 2.2f);
                f.shot = false;
                if (saved) {
                    if (match)
                        give(keeper);
                    else
                        f.speed = {};
                    announce(f.crew[f.shooter].team == 0 ? "¡Parada!" : "¡Qué paradón de tu portera!", "", f.crew[f.shooter].team == 0 ? 0xffb0b0 : 0x9dffb8, 1.6f);
                } else if (in) {
                    const int team = f.crew[f.shooter].team;
                    f.score[team] += match ? 10 : 1;
                    f.cheer = 2;
                    spawn(at_, 70, houses[std::max(0, f.crew[f.shooter].look.house)].light, 8, .2f);
                    announce(team == 0 ? "¡Gol!" : "Gol del rival", f.shooter == 0 ? "¡Y es tuyo!" : "", team == 0 ? gold : 0xffb0b0, 2);
                    sound(team == 0 ? Sound::Good : Sound::Bad);
                    if (f.shooter == 0) {
                        save.goals++;
                        daily(TaskKind::Goals);
                    }
                    if (match && keeper >= 0)
                        give(keeper);
                } else {
                    announce("¡Fuera!", "", 0xcfc2ff, 1.3f);
                    if (match && keeper >= 0)
                        give(keeper);
                }
                if (!match) {
                    f.ball = arena + V3{rng.range(-9, 9), rng.range(4, 8), rng.range(-4, 8)};
                    f.speed = {};
                    f.holder = -1;
                }
            }
        } else {
            f.speed = f.speed * (1 - std::min(1.f, 1.2f * dt));
            f.ball.y = mix(f.ball.y, 6, follow(.5f, dt));
            int best = -1;
            float d = 1e9f;
            for (int i = 0; i < int(f.crew.size()); i++) {
                const float reach = i == 0 ? 2.7f : 1.7f, k = (f.crew[i].p + Y - f.ball).len();
                if (f.crew[i].cool <= 0 && k < reach && k < d && (match || i == 0)) {
                    d = k;
                    best = i;
                }
            }
            if (best >= 0)
                give(best);
        }
        f.ball.x = std::clamp(f.ball.x, arena.x - arenaHalf.x, arena.x + arenaHalf.x);
        f.ball.z = std::clamp(f.ball.z, arena.z - arenaHalf.z - 1, arena.z + arenaHalf.z + 1);
        f.ball.y = std::clamp(f.ball.y, 1.2f, 14.f);
    }
    if (match) {
        // La chispa dorada sale dos veces y solo espera un rato.
        if (!f.spark && ((f.sparks == 0 && f.left < 125) || (f.sparks == 1 && f.left < 55))) {
            f.spark = true;
            f.sparks++;
            f.sparkLeft = 22;
            announce("¡La chispa dorada!", "Atrápala: vale treinta puntos", gold, 3);
            sound(Sound::Light);
        }
        if (f.spark) {
            f.sparkLeft -= dt;
            const float k = time * .55f;
            f.sparkAt = arena + V3{15 * sinf(k * 1.3f + 1), 6.5f + 3 * sinf(k * 2.1f), 24 * sinf(k * .9f)};
            if ((f.sparkAt - (p + Y)).len2() < sq(2.9f)) {
                f.spark = false;
                f.score[0] += 30;
                spawn(f.sparkAt, 90, gold, 8, .16f);
                announce("¡Chispa atrapada!", "Treinta puntos", gold, 3);
                sound(Sound::Fanfare);
            } else if (f.sparkLeft <= 0)
                f.spark = false;
        }
    }
    if (f.sport == Sport::Shots && !f.dare && f.score[0] >= 5) {
        stopSport();
        sound(Sound::Fanfare);
        say({{Rayo, "¡Cinco! Y la última casi me despeina. Eso no lo consigue ni el viento."}, {Rayo, "Estás en el equipo. Mañana, primer partido: tres minutos, tres aros y ninguna excusa."}},
            [this] {
                earn(15, "");
                nextDay(Stage::Match1, "El día del partido", Place::Courtyard, {31, 0, 136}, 0);
            });
    } else if (f.left <= 0 && (match || f.dare))
        matchOver();
}
void Game::matchOver() {
    const int mine = flight.score[0], other = flight.score[1];
    const bool dare = flight.dare, friendly = flight.friendly;
    const int league = flight.league;
    sound(Sound::Whistle);
    stopSport();
    if (dare) {
        dareDone(1, float(mine));
        return;
    }
    if (league >= 0) {
        leagueOver(league, mine, other);
        return;
    }
    const string score = std::to_string(mine) + " a " + std::to_string(other);
    const bool won = mine >= other;
    if (won) {
        save.wins++;
        sound(Sound::Fanfare);
    }
    dirty = true;
    if (friendly) {
        say({{Rayo, (won ? "¡" + score + "! ¿Otro? Yo podría jugar hasta dormida." : score + ". En los amistosos gana la merienda.")}});
        return;
    }
    // Perder da ayuda en el siguiente intento; a la segunda, el curso sigue igualmente.
    if (!won && save.help < 2) {
        save.help++;
        remember();
        say({{Rayo, score + ". Hoy han volado mejor. Y no pasa nada: a mí me ganó una vez una bandada de patos."}, {Rayo, "He hablado con los rivales y prometen bostezar un poco más. ¿Repetimos?"}});
        return;
    }
    save.help = 0;
    const string cheer = won ? "¡" + score + "! " : score + ", pero qué partidazo. ";
    if (save.stage == Stage::Match1)
        say({{Rayo, cheer + "Las gradas aún tiemblan. O es que Bruno sigue saltando."}, {Rayo, "Con esta nieve paramos un tiempo. ¡Y dicen que habrá baile!"}},
            [this, won] {
                earn(won ? 30 : 15, "");
                nextDay(Stage::Dance, "Diciembre", Place::Courtyard, {0, 1.8f, -29}, PI);
            });
    else if (save.stage == Stage::Match2)
        say({{Rayo, cheer + "¡Estamos en la final!"}, {Rayo, "Pero antes... exámenes. Sí, yo también he puesto esa cara."}},
            [this, won] {
                earn(won ? 30 : 15, "");
                nextDay(Stage::ExamSpells, "Junio", Place::Courtyard, {20, 0, 20}, .6f);
            });
    else if (save.stage == Stage::Match3)
        say({{Rayo, cheer + (won ? "¡Campeonas y campeones de Torrealba!" : "Subcampeones y con la cabeza bien alta.")}, {Rayo, "Un momento... ¿por qué se apagan las luces del castillo?"},
             {Brezo, save.who.name + ", es el corazón del castillo. Se está durmiendo. Lleva los tres fragmentos a la torre, ¡deprisa!"}},
            [this, won] {
                earn(won ? 40 : 20, "");
                nextDay(Stage::Guardian, "La última noche", Place::Lobby, {0, 0, 9}, 0);
            });
}
void Game::rideStep(float dt) {
    const V v = control() ? stick() : V{};
    const float power = v.len();
    const V dir = fwd(camYaw).right() * v.x - fwd(camYaw) * v.z;
    const float oldYaw = yaw;
    if (ride == Ride::Boat) {
        // La corriente ayuda: aunque no se toque nada, la barca llega.
        const V home = (dock - p).flat();
        V wish = home.unit() * (control() ? 2.4f : 0);
        if (power > .05f) {
            yaw = lerpAngle(yaw, dir.dir(), follow(1.8f, dt));
            wish = wish * .4f + fwd(yaw) * (9.5f * power);
        } else if (control())
            yaw = lerpAngle(yaw, home.dir(), follow(.6f, dt));
        const V now = mix(vel.flat(), wish, follow(1.4f, dt));
        vel = at(now);
        p += vel * dt;
        p.x = std::clamp(p.x, -190.f, -83.5f);
        p.z = std::clamp(p.z, 66.f, 215.f);
        p.y = lakeLevel;
        run = 0;
        for (size_t i = 0; i < items.size(); i++)
            if ((items[i].p - p).flat().len() < 3.4f) {
                spawn(items[i].p + Y, 30, 0xff93d8, 4, .12f);
                sound(Sound::Note, 1.2f, 72 + int(items.size()));
                items.erase(items.begin() + long(i));
                break;
            }
        if (home.len() < 8 && !travel.on) {
            sound(Sound::Bell);
            go(Place::Courtyard, {-72, 0, 104}, PI * .5f, "Torrealba", Stage::Arrive);
        }
        return;
    }
    // Escoba: la palanca lleva hacia donde se mira y las flechas suben o bajan.
    const bool ups = control() && (down(Act::Jump) || keys[int(Key::Jump)]), downs = control() && (down(Act::Dive) || keys[int(Key::Spell)] || keys[int(Key::Look)]);
    const bool playing = flight.sport == Sport::Match || flight.sport == Sport::Shots;
    const float top = playing ? 14 : 16.5f;
    V3 wish = at(dir * (top * power));
    if (power > .05f)
        yaw = lerpAngle(yaw, dir.dir(), follow(5, dt));
    wish.y = ups ? 7 : downs ? -7 : 0;
    // Ayuda: cerca del siguiente objetivo, la altura se ajusta sola.
    if (!ups && !downs && power > .1f) {
        float aid = -1;
        if (flight.sport == Sport::Rings)
            aid = flight.rings[flight.ring].p.y - 1;
        else if (playing)
            aid = flight.holder == 0 ? 7 : flight.spark && (flight.sparkAt - p).flat().len() < 9 ? flight.sparkAt.y - 1 : flight.ball.y - 1;
        if (aid > 0)
            wish.y = std::clamp((aid - p.y) * 1.4f, -6.f, 6.f);
    }
    vel = mix(vel, wish, follow(power > .05f ? 2.8f : 2.2f, dt));
    p += vel * dt;
    world.separateAir(p, .6f);
    if (playing) {
        p.x = std::clamp(p.x, arena.x - arenaHalf.x, arena.x + arenaHalf.x);
        p.z = std::clamp(p.z, arena.z - arenaHalf.z + 1.5f, arena.z + arenaHalf.z - 1.5f);
        p.y = std::clamp(p.y, .9f, 13.5f);
    }
    if (world.landable(p.flat()))
        safe = at(p.flat(), world.ground(p.flat(), 1.2f));
    run = mix(run, 0, follow(6, dt));
    air = mix(air, 0, follow(6, dt));
    grounded = false;
    bank = mix(bank, std::clamp(wrap(yaw - oldYaw) / std::max(dt, 1e-4f) * .14f, -.55f, .55f), follow(5, dt));
}
} // namespace magos
