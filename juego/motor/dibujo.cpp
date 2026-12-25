#include "juego.h"
namespace magos {
void Game::draw(float t) {
    mobile.clear();
    shadows.clear();
    glows.clear();
    const bool home = page == Page::Home || ((page == Page::Options || page == Page::Confirm) && parent == Page::Home),
               making = page == Page::Create || page == Page::Name;
    if (home) {
        // La portada da una vuelta muy lenta frente al castillo.
        const float a = .3f * sinf(t * .09f);
        camera.p = V3{sinf(a) * 34 - 5, 7.5f + sinf(t * .13f), 12 + 34 * cosf(a)};
        camera.aim = {-9, 12.5f, -34};
        camera.fov = 56;
        camera.offset = 0;
    } else if (making) {
        camera.p = p + V3{0, 1.75f, 4.4f};
        camera.aim = p + V3{0, 1.2f, 0};
        camera.fov = 44;
        camera.offset = -.42f;
    }
    const bool decorating = page == Page::Decor;
    if (decorating) {
        // De frente al hueco que se está decorando, desde el lado contrario del cuarto.
        const V3 q = decorPlaces[decorSlot];
        const V away = (V{0, .6f} - q.flat()).len() < 1.5f ? V{0, 1} : (V{0, .6f} - q.flat()).unit();
        camera.p = at(q.flat() + away * 4.6f, decorSlot == 1 ? 3.9f : 2.9f);
        camera.p.x = std::clamp(camera.p.x, -4.5f, 4.5f);
        camera.p.z = std::clamp(camera.p.z, -4.f, 4.f);
        camera.aim = q + Y * (decorSlot == 3 ? 2.2f : decorSlot == 1 ? 0 : .7f);
        camera.fov = 60;
        camera.offset = 0;
    }
    const V3 right = camera.right(), front = camera.front(), up = cross(right, front);
    auto glow = [&](V3 at, float r, Color c) {
        const V3 x = right * r, y = up * r;
        const uint32_t i = uint32_t(glows.vertices.size());
        glows.vertex(at - x - y, -front, c, Halo, 0, 0);
        glows.vertex(at + x - y, -front, c, Halo, 1, 0);
        glows.vertex(at + x + y, -front, c, Halo, 1, 1);
        glows.vertex(at - x + y, -front, c, Halo, 0, 1);
        glows.indices.insert(glows.indices.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
    };
    auto shadow = [&](V3 at, float r) {
        shadows.pose = {};
        shadows.ground({at.x, world.ground(at.flat(), at.y) + .045f, at.z}, r * 2, r * 2, 0x140c30, Sombra);
    };
    auto seen = [&](V3 at, float r) { return dot(at - camera.p, front) > -r; };
    Mesh& m = mobile;
    Look mine = save.who.look;
    if (dye > 0) {
        // Crecepelo: el pelo va cambiando de color.
        mine.tone = int(t * 1.4f) % toneCount;
        mine.hair = 1;
    }
    // Lo que ha hecho la última poción, creciendo y encogiendo sin saltos.
    const float brewed = potionLeft > 0 && !making ? smooth(sat(std::min(potionLeft, potionTime - potionLeft) * 1.6f)) : 0;
    if (brewed > 0) {
        if (potion == 0)
            mine.head = 1 + 1.05f * brewed;
        if (potion == 1)
            mine.head = 1 - .58f * brewed;
        if (potion == 11)
            mine.paint = blend(skins[mine.skin], 0x3f6fe8, brewed);
        if (potion == 2)
            mine.paint = blend(skins[mine.skin], 0x6fd06a, brewed);
        if (potion == 17) {
            mine.tone = int(t * 5) % toneCount;
            mine.hair = int(t * 1.2f) % hairCount;
        }
    }
    auto body = [&](const Motion& a) {
        const Pose keep = m.pose;
        if (brewed > 0) {
            const float size = potion == 5 ? 1 - .55f * brewed : potion == 6 ? 1 + .6f * brewed : 1;
            m.pose = m.pose.scaled(size);
            if (potion == 3)
                m.pose = m.pose.moved(Y * (brewed * (.75f + .14f * sinf(t * 2))));
            if (potion == 16)
                m.pose = m.pose.moved(Y * (2.05f * brewed)).roll(PI * brewed);
            if (potion >= 12 && potion <= 15 && brewed > .5f) {
                m.pose = m.pose.scaled(potion == 13 ? .42f : potion == 14 ? 1.8f : potion == 15 ? 2 : 1);
                if (potion == 12)
                    ghost(m, t, a.talk);
                else if (potion == 13)
                    golem(m, t, 1);
                else
                    pet(m, potion == 14 ? 1 : 3, t, std::max(a.run, a.air));
                m.pose = keep;
                return;
            }
        }
        person(m, mine, a);
        m.pose = keep;
    };
    // Quien juega.
    if (!home && !decorating && (making || camDist > 1.1f)) {
        Motion a;
        a.phase = phase;
        a.run = making ? 0 : run;
        a.time = t;
        a.air = making ? 0 : air;
        a.sit = making ? 0 : ride != Ride::None ? 1 : sitting;
        a.cast = making ? 0 : std::max(sat(cast * 1.6f), page == Page::Trace ? 1.f : 0.f);
        a.wand = making || past(Stage::Wand);
        a.lit = !making && wandLight;
        a.wave = making && pageTime < 1.6f ? 1 : 0;
        const bool dressing = page == Page::Wardrobe;
        if (dressing)
            a.sit = a.run = 0;
        m.pose = Pose{p}.yaw(making || dressing ? (making ? 0 : camYaw) + PI + .35f * sinf(t * .5f) : yaw);
        if (page == Page::Dance) {
            const float beat = fmodf(dance.clock / .56f, 2);
            m.pose = m.pose.moved(Y * (.14f * fabsf(sinf(beat * PI)))).yaw(.5f * sinf(beat * PI));
            a.wave = .6f + .4f * sinf(beat * PI);
            a.run = .35f;
            a.phase = dance.clock * 5.6f;
        }
        if (ride == Ride::Broom) {
            m.pose = m.pose.moved(Y * (.06f * sinf(t * 2.4f))).pitch(-.18f * sat(vel.flat().len() / 14)).roll(-bank);
            const Pose seat = m.pose;
            m.pose = seat.moved({0, .3f, -.1f});
            broomstick(m, broomTones[mine.broom]);
            m.pose = seat;
            a.wand = false;
        } else if (ride == Ride::Boat) {
            boat(m, t);
            for (int i = 0; i < 2; i++) {
                m.pose = Pose{p}.yaw(yaw).moved({i ? .4f : -.4f, -.02f, -.85f});
                Motion b;
                b.sit = 1;
                b.time = t + i * 2;
                b.talk = dialog() && talk[talkAt].who == (i ? Leo : Nora);
                b.wave = i && fmodf(t, 7) < 1.5f ? 1 : 0;
                person(m, lookOf(i ? Leo : Nora), b);
            }
            glow(p + V3{sinf(yaw) * 2.95f, 2, -cosf(yaw) * 2.95f}, 2.2f, flame);
            m.pose = Pose{p}.yaw(yaw).moved({0, -.02f, .95f});
        }
        body(a);
        m.pose = {};
        if (brewed > 0 && potion == 4)
            glow(p + Y * 1.1f, (2.6f + .25f * sinf(t * 4)) * brewed, 0xffd060);
        if (brewed > 0 && potion == 19)
            for (int i = 0; i < 5; i++)
                m.ball(p + V3{.42f * sinf(i * 1.257f + t * .3f), 2.75f + .06f * sinf(t * 2 + i), .3f * cosf(i * 1.257f)}, V3{.42f, .27f, .36f} * brewed, i % 2 ? 0xaab4d8 : 0xc4cce8, 8, 5);
        if (ride != Ride::Boat)
            shadow(ride == Ride::Broom ? at(p.flat(), p.y) : p, ride == Ride::Broom ? 1.1f : .72f);
        if (save.pet && !making && ride != Ride::Boat) {
            m.pose = Pose{petAt + Y * (ride == Ride::Broom ? .5f + .2f * sinf(t * 3) : 0)}.yaw(petYaw);
            m.pose = m.pose.scaled(petSize());
            if (petTrick >= 0) {
                const float k = sat(petTrickTime / 1.2f), hop = sinf(k * PI);
                m.pose = petTrick == 0 ? m.pose.moved(Y * (.35f + 1.2f * hop)).pitch(TAU * smooth(k)).moved(Y * -.35f) :
                         petTrick == 1 ? m.pose.moved(Y * (1.3f * fabsf(sinf(k * PI * 3)))) :
                                         m.pose.moved(Y * (.3f * hop)).yaw(TAU * 3 * smooth(k));
            }
            pet(m, save.pet, t, petRun);
            m.pose = {};
            shadow(petAt, .4f);
        }
    }
    if (!home && !making)
        for (const auto& n : npcs) {
            if (!seen(n.p, 2) || (n.p - camera.p).len2() > sq(75))
                continue;
            Motion a;
            a.phase = n.phase;
            a.run = n.run;
            a.time = t + n.who * 1.7f;
            a.talk = dialog() && talk[talkAt].who == n.who && talkTime < 2.4f;
            a.wave = sat(n.wave);
            a.wand = n.who == Candil;
            m.reduced = (n.p - camera.p).len2() > sq(22);
            m.pose = Pose{n.p}.yaw(n.yaw);
            if (n.who == Rayo && flight.sport == Sport::Shots) {
                m.reduced = false;
                m.pose = {};
                continue;
            }
            // Quien tiene un encargo que dar o que cerrar lleva una estrella lila.
            if (page == Page::Play && !dialog() && flight.sport == Sport::None && (n.p - camera.p).len2() < sq(45)) {
                bool has = false;
                for (int i = 0; i < Save::sideCount; i++)
                    has = has || (sides[i].giver == n.who && (sideOffered(i) || sideReady(i)));
                if (has && !(steps_[step_()].kind == Kind::Person && steps_[step_()].id == n.who)) {
                    const Pose keep = m.pose;
                    const V3 q = n.p + Y * ((n.who == Guardian ? 5.3f : n.who == Portrait ? 4.2f : 3.1f) + .1f * sinf(t * 3 + n.who));
                    m.pose = Pose{q}.yaw(t * 1.7f);
                    star(m, .27f, 0xd9a6ff, Luz);
                    m.pose = keep;
                    glow(q, .8f, 0xa26bff);
                }
            }
            if (n.who == Guardian) {
                golem(m, t, past(Stage::Guardian) || page == Page::Trace || dialog() ? 1.f : .15f);
                m.reduced = false;
                m.pose = {};
                shadow(n.p, 2);
                continue;
            }
            if (n.who == Ghost) {
                ghost(m, t, a.talk);
                m.reduced = false;
                m.pose = {};
                glow(n.p + Y * 1.3f, 1.8f, 0x8fa8ff);
                continue;
            }
            if (n.who == Portrait) {
                // Asoma medio cuerpo por el marco.
                m.pose = Pose{{-12.05f, 1.15f, 6}}.yaw(PI * .5f).scaled(.9f);
                a.sit = 0;
                person(m, lookOf(n.who), a);
                m.reduced = false;
                m.pose = {};
                continue;
            }
            person(m, lookOf(n.who), a);
            m.reduced = false;
            m.pose = {};
            shadow(n.p, .75f);
        }
    if (world.place == Place::Hall) {
        const Spot* s = world.find(Kind::Farol, TheFarol);
        const Color c = page == Page::Houses ? houses[chosen].light : flame;
        const bool speaking = (dialog() && talk[talkAt].who == TheFarol) || (page == Page::Quiz && pageTime < 2);
        m.pose = Pose{s->p}.yaw(PI);
        m.cylinder({0, .45f, 0}, .75f, .9f, deepStone, 10);
        m.cylinder({0, .93f, 0}, .9f, .1f, gold, 10, Oro);
        m.pose = Pose{s->p + Y * 2.05f}.yaw(PI);
        lantern(m, t, c, speaking);
        m.pose = {};
        glow(s->p + Y * 2.1f, 2.7f + .15f * sinf(t * 3), c);
        world.lamps[0].color = c;
    }
    // Farolillos flotantes.
    for (size_t i = 0; i < world.floating.size(); i++) {
        const V3 q = world.floating[i] + Y * (.22f * sinf(t * .8f + i * 1.7f));
        constexpr Color papers[] = {0xffc26b, 0xffa0c8, 0xa8b4ff, 0xffe39a};
        const Color c = papers[i % 4];
        m.rod(q - Y * .26f, q, .13f, .24f, c, 6, Luz);
        m.rod(q, q + Y * .26f, .24f, .13f, c, 6, Luz);
        m.rod(q + Y * .25f, q + Y * .3f, .16f, .16f, gold, 6);
        if ((q - camera.p).len2() < sq(34))
            glow(q, 1.05f, tint(c, .5f));
    }
    // Cromos.
    if (!home && !making)
        for (int i = 0; i < cardCount; i++) {
            const auto& c = cardSpots[i];
            if (c.place != world.place || (save.cards >> i & 1) || (c.p - camera.p).len2() > sq(70) || !seen(c.p, 1))
                continue;
            const V3 q = c.p + Y * (.1f * sinf(t * 2.2f + i));
            m.pose = Pose{q}.yaw(t * 1.6f + i);
            card(m, i % 2 ? 0x5744b8 : 0x2f8a8c, .75f);
            m.pose = {};
            glow(q, .95f, 0x8c6bff);
        }
    // Agua de la fuente.
    if (world.place == Place::Courtyard && (camera.p - V3{0, 0, 12}).len2() < sq(60))
        for (int i = 0; i < 40; i++) {
            const float a = (i % 8) * TAU / 8 + .2f, u = fmodf(t * .75f + i * .137f, 1);
            const float r = 1.35f + 1.35f * u, y = 2.45f + .5f * u - 2.1f * u * u;
            m.ball(V3{sinf(a) * r, y, 12 - cosf(a) * r}, {.07f, .1f, .07f}, 0xc8f6ff, 5, 3, Luz);
        }
    // Llamas de los faroles encendidos y luces de la zona.
    const float dark = world.inside ? 1 : .25f + .75f * smooth((dusk - .15f) / .5f);
    for (const auto& g : world.glows) {
        if (g.torch >= 0 && !torchLit(g.torch))
            continue;
        if (!seen(g.p, g.size) || (g.p - camera.p).len2() > sq(130))
            continue;
        const float beat = 1 + .06f * sinf(t * 9 + g.p.x * 3) + .04f * sinf(t * 14.3f + g.p.z);
        glow(g.p, g.size * beat, tint(g.color, .75f * dark));
        if (g.torch >= 0) {
            for (int i = 0; i < 3; i++) {
                const float h = (i == 1 ? .95f : .6f) * beat, x = (i - 1) * .2f;
                m.rod(g.p + V3{x, -.42f, .08f * (i % 2)}, g.p + V3{x + .06f * sinf(t * 8 + i), -.42f + h, 0}, .19f, 0,
                      i == 1 ? 0xfff0a0 : 0xffa030, 6, Luz);
            }
        }
    }
    things(t, glow, shadow);
    // Marca de la misión: una estrella dorada sobre el objetivo.
    V3 mark;
    if (page == Page::Play && !dialog() && !travel.on && flight.sport == Sport::None && ride != Ride::Boat && goal(mark)) {
        for (const auto& n : npcs)
            if ((n.from - mark).len2() < .01f)
                mark = n.p;
        bool someone = false;
        for (const auto& n : npcs)
            someone = someone || (n.p - mark).len2() < .01f;
        const float lift = save.stage == Stage::Guardian && someone ? 5.6f : someone ? 3.75f : save.stage == Stage::Torches && world.place == Place::Courtyard ? 3 : world.place == Place::Hall && !since(Stage::Banquet) ? 4.2f : save.stage == Stage::Forest ? 1.6f : save.stage == Stage::Beasts || save.stage == Stage::Chest || save.stage == Stage::Pixies ? 2.4f : 3.4f;
        const V3 q = mark + Y * (lift + .15f * sinf(t * 3));
        m.pose = Pose{q}.yaw(t * 2);
        star(m, .36f, gold, Luz);
        m.pose = {};
        glow(q, 1, 0xffb030);
    }
    if (wandLight && !home && !making) {
        const V3 tip = p + V3{0, 1.35f, 0} + at(fwd(yaw).right() * .42f + fwd(yaw) * .35f);
        glow(tip, 1.25f + .08f * sinf(t * 7), wandTones[save.wand]);
        if (rng.pick(5) == 0 && active())
            particles.push_back({tip, {rng.range(-.4f, .4f), rng.range(.1f, .7f), rng.range(-.4f, .4f)}, 0xffeeb0, .9f, .9f, .05f, 0});
    }
    for (const auto& a : particles) {
        const float k = a.life / a.total, r = a.size * (.4f + .6f * k);
        const V3 x = right * r, y = up * r;
        m.tri(a.p - x, a.p - y, a.p + x, a.c, Luz);
        m.tri(a.p - x, a.p + x, a.p + y, a.c, Luz);
        if (a.size > .2f)
            glow(a.p, r * 3, tint(a.c, .5f * k));
    }
}
// Todo lo que se mueve en los capítulos nuevos: escaleras, criaturas, partido, encargos y tiempo.
void Game::things(float t, const std::function<void(V3, float, Color)>& glow, const std::function<void(V3, float)>& shadow) {
    Mesh& m = mobile;
    const V3 front = camera.front();
    auto seen = [&](V3 at, float r) { return dot(at - camera.p, front) > -r; };
    for (const auto& s : world.movers) {
        const auto& f = world.floors[size_t(s.floor)];
        const int n = 16;
        for (int i = 0; i < n; i++) {
            const float z = mix(f.lo.z, f.hi.z, (i + .5f) / n), y = mix(f.y0, f.y1, (i + .5f) / n);
            m.box({s.x, y - .22f, z}, {3, .44f, (f.hi.z - f.lo.z) / n + .04f}, i % 2 ? paleStone : tint(paleStone, 1.05f), Mate, .8f);
        }
        for (float k : {-1.45f, 1.45f}) {
            m.rod({s.x + k, f.y0 + .95f, f.lo.z}, {s.x + k, f.y1 + .95f, f.hi.z}, .09f, .09f, gold, 6, Oro);
            for (int i = 0; i <= 6; i++) {
                const float u = i / 6.f;
                m.rod({s.x + k, mix(f.y0, f.y1, u), mix(f.lo.z, f.hi.z, u)}, {s.x + k, mix(f.y0, f.y1, u) + .95f, mix(f.lo.z, f.hi.z, u)}, .05f, .05f, 0x7a63b5, 5);
            }
        }
    }
    for (const auto& c : critters) {
        if (!seen(c.p, 2))
            continue;
        m.pose = Pose{c.p}.yaw(c.yaw);
        if (c.kind == Kind::Pixie) {
            pixie(m, t + c.id);
            glow(c.p + Y * .4f, 1.2f, 0x4fc3ff);
        } else {
            beast(m, c.id, t + c.id, c.run);
            shadow(c.p, .7f);
            if (save.progress >> c.id & 1)
                glow(c.p + Y * 1.7f, .7f, 0xff6bb4);
        }
        m.pose = {};
    }
    for (const auto& it : items) {
        if (!seen(it.p, 2) || (it.p - camera.p).len2() > sq(120))
            continue;
        if (it.kind == 9) {
            // Lirio de luz sobre el agua.
            for (int i = 0; i < 6; i++) {
                const V d = fwd(i * TAU / 6 + t * .2f);
                m.tri(it.p + at(d * .15f, .1f), it.p + at(d * .8f + d.right() * .3f, .45f), it.p + at(d * .8f - d.right() * .3f, .45f), i % 2 ? 0xff93d8 : 0xffc4ea, Luz);
            }
            m.ball(it.p + Y * .35f, {.2f, .2f, .2f}, gold, 7, 5, Luz);
            glow(it.p + Y * .5f, 1.6f, 0xff6bc4);
            continue;
        }
        const float lift = it.hop || it.kind == 4 ? 0 : .12f * sinf(t * 2 + it.phase);
        m.pose = Pose{it.p + Y * lift}.yaw(it.kind == 4 ? 0 : t * (it.kind == 5 ? .4f : 1.2f) + it.n);
        if (it.kind == 6) {
            m.pose = m.pose.scaled(1.4f);
            ingredientModel(m, 5, t + it.n);
        } else if (it.kind == 7) {
            // Tito, agachado y convencido de que no se le ve.
            m.pose = Pose{it.p}.yaw((p - it.p).flat().dir()).scaled(.72f);
            Motion a;
            a.sit = 1;
            a.time = t;
            a.wave = 1;
            person(m, {0, 5, 4, 0, -1}, a);
            m.pose = {};
            continue;
        } else
            trinket(m, it.kind, it.n, t + it.n);
        m.pose = {};
        glow(it.p + Y * .4f, it.kind == 4 ? 1.6f : 1, 0xa26bff);
    }
    dailyThings(t, glow, shadow);
    hobbyThings(t, glow, shadow);
    if (world.place == Place::Passage) {
        for (int i = 0; i < blockCount; i++) {
            const Spot* s = world.find(Kind::Block, i);
            const float k = smooth(lifted[i]);
            const V3 low = s->p + Y * .5f, high = blockTops[i] - Y * .5f;
            const V3 q = mix(low, high, k) + Y * (sinf(k * PI) * 1.4f + (k >= 1 ? 0 : .03f * sinf(t * 2 + i)));
            m.box(q, {mix(1.6f, 3.4f, k), 1, mix(1.4f, 1.8f, k)}, 0xa99fd6, Piedra);
            m.box(q + Y * .47f, {mix(1.2f, 2.8f, k), .1f, mix(1, 1.3f, k)}, k > 0 ? spark : 0x6f64a8, k > 0 ? Luz : Mate);
            if (k > 0)
                glow(q - Y * .5f, 1.8f, 0x3fa7ff);
        }
        m.pose = Pose{{0, 3, -17.8f}}.yaw(PI);
        chest(m, smooth(past(Stage::Chest) ? 1 : chestOpen));
        m.pose = {};
        if (chestOpen > 0)
            glow({0, 4.4f, -17.6f}, 2.6f * chestOpen, gold);
    }
    if (world.place == Place::Greenhouse)
        for (int i = 0; i < 4; i++) {
            m.pose = Pose{{-3.3f + i * 2.2f, .5f, -4.6f}};
            singingPlant(m, i, t, page == Page::Simon ? simon.flash[size_t(i)] : 0);
            m.pose = {};
        }
    if (save.stage == Stage::Forest && world.place == Place::Courtyard && wandLight) {
        const V3 q = wispPlace(wisp) + Y * (.3f * sinf(t * 2.3f));
        m.ball(q, {.2f, .24f, .2f}, 0xe8fdff, 8, 6, Luz);
        glow(q, 2.6f + .3f * sinf(t * 5), 0x4fe0ff);
        for (int i = 0; i < 3; i++)
            glow(q + V3{.6f * sinf(t * 2 + i * 2.1f), .4f * sinf(t * 3 + i), .6f * cosf(t * 2 + i * 2.1f)}, .5f, 0xa8f4ff);
    }
    if (page == Page::Trace && trace.why == Why::Shadow) {
        // Las «sombras» son lo que son.
        const V3 q = p + at(fwd(yaw) * 5, .3f);
        m.pose = Pose{q}.yaw(yaw + PI).scaled(1.5f);
        ghost(m, t * 1.7f, true);
        m.pose = {};
    }
    // Aros del recorrido.
    if (flight.sport == Sport::Rings)
        for (int i = flight.ring; i < std::min(flight.ring + 3, int(flight.rings.size())); i++) {
            const auto& r = flight.rings[size_t(i)];
            const bool next = i == flight.ring;
            m.pose = Pose{r.p}.yaw(r.yaw);
            V3 prev{};
            const int n = 20;
            for (int k = 0; k <= n; k++) {
                const V3 q{2.9f * cosf(k * TAU / n), 2.9f * sinf(k * TAU / n), 0};
                if (k)
                    m.rod(prev, q, next ? .2f : .1f, next ? .2f : .1f, next ? (k % 2 ? gold : 0xffe9a0) : 0x8f7ad8, 6, next ? Luz : Mate, false);
                prev = q;
            }
            m.pose = {};
            if (next)
                glow(r.p, 4.4f + .3f * sinf(t * 4), 0xffb030);
        }
    // Partido.
    if (!flight.crew.empty()) {
        for (size_t i = 1; i < flight.crew.size(); i++) {
            const auto& c = flight.crew[i];
            if (!seen(c.p, 2))
                continue;
            m.pose = Pose{c.p + Y * (.06f * sinf(t * 2.2f + float(i)))}.yaw(c.yaw).pitch(-.15f * sat(c.v.flat().len() / 12)).roll(-c.bank);
            const Pose seat = m.pose;
            m.pose = seat.moved({0, .3f, -.1f});
            broomstick(m, broomTones[c.team ? 1 : 2]);
            m.pose = seat;
            Motion a;
            a.sit = 1;
            a.time = t + float(i);
            m.reduced = (c.p - camera.p).len2() > sq(16);
            person(m, c.look, a);
            m.reduced = false;
            m.pose = {};
            shadow(c.p, .9f);
        }
        const V3 b = flight.ball;
        m.ball(b, {.36f, .36f, .36f}, 0xff8a3a, 12, 8, Pintura);
        m.rod(b - Y * .06f, b + Y * .06f, .38f, .38f, cream, 12);
        glow(b, 1.5f, 0xff9a40);
        shadow({b.x, .2f, b.z}, .6f);
        if (flight.spark) {
            const V3 q = flight.sparkAt;
            m.pose = Pose{q}.yaw(t * 6);
            star(m, .4f, 0xfff0a0, Luz);
            m.pose = {};
            glow(q, 3 + .5f * sinf(t * 12), gold);
        }
    }
    // Estaciones: hojas, nieve, pétalos o luciérnagas alrededor de la cámara.
    if (world.place == Place::Courtyard) {
        const int kind = world.when.season;
        const int count = kind == Winter ? 130 : 34;
        const V3 right = camera.right(), up = cross(right, front);
        for (int i = 0; i < count; i++) {
            const float a = i * 12.9898f, fall = kind == Summer ? 0 : kind == Winter ? 1.7f : 1.1f, box = kind == Winter ? 26.f : 34.f;
            auto wrapTo = [&](float v, float c) { return c + (v - c) - box * floorf((v - c) / box + .5f); };
            V3 q{fmodf(a * 7.13f, box) + .7f * sinf(t * .7f + a), fmodf(a * 3.71f, 14) - t * fall, fmodf(a * 5.37f, box) + .6f * cosf(t * .6f + a)};
            q.x = wrapTo(q.x, camera.p.x + front.x * 9);
            q.z = wrapTo(q.z, camera.p.z + front.z * 9);
            q.y = camera.p.y + q.y - camera.p.y - 14 * floorf((q.y - camera.p.y + 5) / 14);
            if (!seen(q, -1) || q.y < .1f)
                continue;
            if (kind == Summer) {
                if (dusk > .4f)
                    glow({q.x, .5f + fmodf(a, 2.5f), q.z}, .2f + .12f * sinf(t * 3 + a), 0xd8ff7a);
                continue;
            }
            constexpr Color leaf[] = {0xffb04a, 0xd9782c, 0xb67cf2};
            const Color c = kind == Winter ? white : kind == Spring ? (i % 2 ? 0xffc4de : 0xffe6f2) : leaf[i % 3];
            const float s = kind == Winter ? .045f + .03f * (i % 3) : .1f, turn = t * 2 + a;
            const V3 x = (right * cosf(turn) + up * sinf(turn)) * s, y = (up * cosf(turn) - right * sinf(turn)) * (kind == Winter ? s : s * .55f);
            m.tri(q - x, q - y, q + x, c, Luz);
            m.tri(q - x, q + x, q + y, c, Luz);
        }
    }
    // Estela de la escoba.
    if (ride == Ride::Broom && vel.len() > 9 && active() && rng.pick(3) == 0)
        particles.push_back({p + Y * .35f - at(fwd(yaw) * 1.3f), {rng.range(-.5f, .5f), rng.range(-.4f, .4f), rng.range(-.5f, .5f)}, broomTones[save.who.look.broom], .8f, .8f, .08f, 0});
}
void Game::frame(Render& r) {
    draw(time);
    interface();
    r.inside = world.inside;
    r.dusk = dusk;
    // Las cuatro luces más próximas. La última entra y sale sin saltos porque su fuerza depende
    // de lo que falta para que la quinta la adelante.
    const bool cinematic = page == Page::Home || page == Page::Create || page == Page::Name;
    const V3 center = cinematic ? camera.aim : p;
    r.focus = center.flat();
    if (reload) {
        reload = false;
        r.reload(world.scene);
    }
    const float dark = world.inside ? 1 : smooth((dusk - .1f) / .45f);
    vector<std::pair<float, Lamp>> near;
    int torch = 0;
    for (auto l : world.lamps) {
        const bool mission = !world.inside && l.power == 0;
        if (mission && !torchLit(torch++))
            continue;
        if (mission)
            l.power = 1.05f;
        l.power *= dark;
        near.push_back({(l.p - center).len() - l.radius, l});
    }
    std::sort(near.begin(), near.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    r.lamps = {};
    int n = 0;
    if (wandLight && !cinematic)
        r.lamps[n++] = {p + V3{0, 1.9f, 0} + at(fwd(yaw) * .8f) + Y * .5f, 12, blend(wandTones[save.wand], 0xffd58a, .5f), .25f + .4f * dark};
    const int room = Render::lampCount - n;
    const float limit = int(near.size()) > room ? near[room].first : 1e9f;
    for (int i = 0; i < room && i < int(near.size()); i++) {
        r.lamps[n] = near[i].second;
        r.lamps[n++].power *= sat((limit - near[i].first) / 3);
    }
    r.frame(camera, screen, mobile, shadows, glows, ui, time);
}
} // namespace magos
