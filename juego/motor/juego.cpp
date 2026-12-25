#include "juego.h"
namespace magos {
void Game::init(const vector<uint8_t>& state) {
    if (!state.empty() && !save.unpack(state))
        unreadable = true;
    enter(Place::Courtyard, {0, 0, 34}, PI);
    dusk = duskNow();
}
bool Game::initGraphics(Render& r) {
    if (!r.init())
        return false;
    // Las mallas se liberan al subirlas: un contexto nuevo necesita construirlas otra vez.
    rebuild();
    return true;
}
void Game::resize(Screen s) {
    screen = s;
}
void Game::show(Page next) {
    page = next;
    pageTime = 0;
    focus = -1;
    for (auto& f : fingers)
        f = {};
    if (next == Page::Wardrobe) {
        // De frente y de cuerpo entero, por el lado con más sitio.
        const V3 body = p + Y * 1.05f;
        float best = -1;
        for (int i = 0; i < 16; i++) {
            const float a = camYaw + i * TAU / 16, far = 4.8f * world.clear(body, body - at(fwd(a) * 4.8f, -.5f), .3f);
            if (far > best + .2f) {
                best = far;
                camera.p = body - at(fwd(a) * far, -.5f);
                petYaw = a;
            }
        }
        camYaw = petYaw;
        camera.aim = body;
        camera.fov = 48;
        camera.offset = -.38f;
        petYaw += PI;
        petAt = p + at(fwd(camYaw).right() * -1.1f);
    }
}
void Game::enter(Place place, V3 to, float angle) {
    if (!fixedDay)
        today = calendar();
    world.create(place, moment());
    reload = true;
    owlDown = 0;
    if (save.started && page == Page::Play)
        daily(TaskKind::Places, int(place));
    ride = Ride::None;
    flight = {};
    vel = {};
    lifted = {};
    chestOpen = 0;
    liftedMask = place == Place::Passage && past(Stage::Chest) ? 7 : 0;
    p = to;
    p.y = world.ground(p.flat(), to.y + .3f);
    yaw = camYaw = angle;
    camTilt = world.inside ? .2f : .24f;
    camHold = vy = run = sitting = stuck = 0;
    grounded = true;
    target = -1;
    particles.clear();
    if (liftedMask)
        rebuild();
    else
        populate();
    if (place == Place::Courtyard) {
        safe = p;
        if (save.stage == Stage::Boat && page == Page::Play && save.started) {
            ride = Ride::Boat;
            p = boatStart;
            yaw = camYaw = (dock - boatStart).flat().dir();
            camTilt = .16f;
            // Lirios de luz que se encienden al pasar.
            for (int i = 0; i < 7; i++)
                items.push_back({at(mix(boatStart.flat(), dock.flat(), (i + 1.4f) / 8.6f) + V{.72f, .69f} * (6 * sinf(i * 1.9f)), lakeLevel), {}, float(i), 0, false, 9, -1, i, {}});
        }
    }
    petAt = p - at(fwd(yaw) * 1.4f);
    view(10);
}
void Game::rebuild() {
    world.create(world.place, moment());
    reload = true;
    for (int i = 0; i < blockCount; i++)
        if (liftedMask >> i & 1) {
            world.floor({blockTops[i].x - 1.7f, blockTops[i].z - .9f}, {blockTops[i].x + 1.7f, blockTops[i].z + .9f}, blockTops[i].y, blockTops[i].y);
            lifted[i] = 1;
        }
    target = -1;
    const bool boat = ride == Ride::Boat;
    const auto keep = items;
    populate();
    if (boat)
        items = keep;
    if (ride == Ride::None)
        world.separate(p, bodyRadius);
}
void Game::populate() {
    npcs.clear();
    critters.clear();
    for (int i = 0; i < int(world.spots.size());) {
        const auto s = world.spots[i];
        if (s.kind == Kind::Pixie || s.kind == Kind::Beast) {
            // Los duendes ya atrapados no vuelven al reabrir el juego.
            if (s.kind == Kind::Pixie && save.progress >> s.id & 1) {
                world.spots.erase(world.spots.begin() + i);
                continue;
            }
            Critter c;
            c.kind = s.kind;
            c.id = s.id;
            c.spot = i;
            c.p = c.home = s.p;
            c.rest = 1 + s.id * .5f;
            critters.push_back(c);
        }
        i++;
    }
    sideItems();
    for (const auto& s : world.spots)
        if (s.kind == Kind::Person) {
            Npc n;
            n.who = s.id;
            n.p = n.from = s.p;
            n.yaw = n.home = s.yaw;
            n.walk = s.walk;
            npcs.push_back(n);
        }
}
void Game::arrived() {
    // Escenas que empiezan al llegar.
    if (ride == Ride::Boat)
        say({{Leo, "¡Nos vamos! ¿Quién rema? ¿Nadie? Ah, que la barca va sola. ¡Qué moderna!"},
             {Nora, "Se dirige con la palanca. Y si pasas junto a los lirios, se encienden. Lo pone en el folleto."},
             {Leo, "Mira qué castillo... Oye, ¿tú sabes nadar? Es por hablar de algo."}});
    else if (save.stage == Stage::Bell && world.place == Place::Common)
        say({{Nobody, "La almohada tose con educación. ¡Te has dormido!"}, {Nobody, "Pociones empieza en nada: baja por las escaleras del vestíbulo hasta la mazmorra."}});
    else if (save.stage == Stage::Forest && world.place == Place::Courtyard && !wandLight)
        say({{Nobody, "Es noche cerrada. Entre los árboles parpadea algo..."}, {Nobody, "Con la varita encendida, los fuegos fatuos se dejan ver."}});
    else if (save.stage == Stage::Dance && world.place == Place::Courtyard)
        announce("¡Ha nevado!", "El castillo entero huele a chocolate", 0xd8ecff, 4);
}
void Game::go(Place place, V3 to, float angle, const string& title, Stage next) {
    show(Page::Play);
    travel = {true, false, place, to, angle, title, next};
    wandLight = wandLight && save.light;
}
void Game::remember() {
    // Sentado o a mitad de un cambio de zona no hay una posición útil que guardar.
    if (page == Page::Home || page == Page::Create || page == Page::Name || !save.started)
        return;
    if (travel.on && !travel.dark) {
        save.place = int(travel.place);
        save.p = travel.p;
        save.yaw = travel.yaw;
        // La etapa que empezaba al llegar no se pierde si se cierra el juego en el fundido.
        if (travel.next != Stage::Count && stepOf(travel.next) > step_()) {
            save.stage = travel.next;
            save.progress = 0;
        }
    } else if (ride == Ride::Broom) {
        save.place = int(Place::Courtyard);
        save.p = safe;
        save.yaw = yaw;
    } else if (ride == Ride::Boat) {
        save.place = int(Place::Courtyard);
    } else if (sitting <= 0) {
        save.place = int(world.place);
        save.p = p;
        save.yaw = yaw;
    }
    dirty = true;
}
void Game::announce(const string& a, const string& b, Color c, float seconds) {
    notice = a;
    notice2 = b;
    noticeColor = c;
    noticeTime = seconds;
}
void Game::spawn(V3 at, int count, Color c, float speed, float size, float fall) {
    for (int i = 0; i < count && particles.size() < 420; i++) {
        const float a = rng.range(0, TAU), u = rng.range(-1, 1), r = sqrtf(1 - u * u);
        const float life = rng.range(.6f, 1.5f);
        particles.push_back({at, V3{r * cosf(a), u + .35f, r * sinf(a)} * (speed * rng.range(.3f, 1)),
                             blend(c, white, rng.range(0, .5f)), life, life, size * rng.range(.6f, 1.3f), fall});
    }
}
void Game::pause() {
    keys = {};
    for (auto& f : fingers)
        f = {};
    if (scene()) {
        remember();
        if (page == Page::Play && !dialog() && !travel.on)
            show(Page::Pause);
        trace.drawing = false;
    }
}
bool Game::back() {
    switch (page) {
        case Page::Home:
            return true;
        case Page::Create:
            // Salir sin empezar conserva a quien ya estaba.
            save.who = previous;
            show(Page::Home);
            break;
        case Page::Name:
            show(Page::Create);
            break;
        case Page::Play:
            if (dialog())
                nextLine();
            else
                pause();
            break;
        case Page::Pause:
            show(Page::Play);
            break;
        case Page::Album:
        case Page::Options:
        case Page::Confirm:
        case Page::Diary:
        case Page::Board:
        case Page::Letter:
        case Page::Wardrobe:
            show(parent);
            break;
        case Page::Brew:
        case Page::Dance:
        case Page::Simon:
        case Page::Jokes:
        case Page::Ending:
        case Page::Result:
            show(Page::Play);
            break;
        case Page::Wands:
            break;
        case Page::Trace:
            if (trace.won <= 0)
                show(Page::Play);
            break;
        case Page::Houses:
        case Page::Quiz:
            break;
    }
    sound(Sound::Click);
    return false;
}
bool Game::down(Act a) const {
    for (const auto& f : fingers)
        if (f.id >= 0 && f.which == a)
            return true;
    return false;
}
V Game::stick() const {
    V v{float(keys[int(Key::Right)]) - float(keys[int(Key::Left)]),
        float(keys[int(Key::Down)]) - float(keys[int(Key::Up)])};
    if (v.len2() > 0)
        return v.unit();
    for (const auto& f : fingers)
        if (f.id >= 0 && f.which == Act::Move) {
            v = (f.pos - f.origin) / 82;
            const float l = v.len();
            if (l < .12f)
                return {};
            return v / std::max(1.f, l);
        }
    return {};
}
void Game::perform(Act a, int arg) {
    auto cycle = [&](int& value, int count) { value = (value + arg + count) % count; };
    auto& look = save.who.look;
    if (a != Act::Jump && a != Act::Next && a != Act::Use && a != Act::Spell && a != Act::Answer && a != Act::Pad && a != Act::Dive && a != Act::StopColor && a != Act::Ingredient)
        sound(Sound::Click);
    switch (a) {
        case Act::Continue: {
            const V3 to = save.p;
            go(Place(save.place), to, save.yaw, save.stage == Stage::Boat ? "Septiembre" : placeNames[save.place]);
            break;
        }
        case Act::New:
            if (save.started && page != Page::Confirm) {
                parent = Page::Home;
                show(Page::Confirm);
            } else {
                previous = save.who;
                save.who = {};
                p = {0, 0, 34};
                yaw = PI;
                show(Page::Create);
            }
            break;
        case Act::Begin:
            startCourse();
            break;
        case Act::Accept:
            if (save.who.name.empty())
                save.who.name = "Alex";
            show(Page::Create);
            break;
        case Act::Back:
            back();
            break;
        case Act::Options:
        case Act::Album:
        case Act::Diary:
            parent = page;
            sheet = a == Act::Diary ? steps_[step_()].mission / 4 : 0;
            typed = -1;
            show(a == Act::Album ? Page::Album : a == Act::Diary ? Page::Diary : Page::Options);
            break;
        case Act::Page:
            sheet = arg;
            typed = -1;
            focus = -1;
            break;
        case Act::Pause:
            pause();
            break;
        case Act::Resume:
            show(Page::Play);
            break;
        case Act::Home:
            remember();
            show(Page::Home);
            wandLight = false;
            enter(Place::Courtyard, {0, 0, 34}, PI);
            break;
        case Act::Music:
            save.music = !save.music;
            dirty = true;
            break;
        case Act::Sound:
            save.sound = !save.sound;
            dirty = true;
            break;
        case Act::Invert:
            save.invert = !save.invert;
            dirty = true;
            break;
        case Act::Turn:
            save.turn = (save.turn + 1) % 3;
            dirty = true;
            break;
        case Act::Skin:
            cycle(look.skin, skinCount);
            break;
        case Act::Hair:
            cycle(look.hair, hairCount);
            break;
        case Act::Tone:
            cycle(look.tone, toneCount);
            break;
        case Act::Extra:
            cycle(look.extra, extraCount);
            break;
        case Act::Rename:
            show(Page::Name);
            break;
        case Act::Letter: {
            size_t letters = 0;
            for (const char* c = save.who.name.c_str(); *c; letters++)
                letter(c);
            if (letters < size_t(Save::nameMost)) {
                // Mayúscula al empezar y minúsculas después.
                const bool first = save.who.name.empty();
                if (arg == 'N' + 256)
                    save.who.name += first ? "Ñ" : "ñ";
                else
                    save.who.name += char(first ? arg : arg - 'A' + 'a');
            }
            break;
        }
        case Act::Erase:
            if (!save.who.name.empty()) {
                // La eñe ocupa dos bytes.
                while (!save.who.name.empty() && (save.who.name.back() & 0xc0) == 0x80)
                    save.who.name.pop_back();
                if (!save.who.name.empty())
                    save.who.name.pop_back();
            }
            break;
        case Act::Answer:
            answer(arg);
            break;
        case Act::PickHouse:
            if (chosen == arg && pageTime > .4f)
                join(arg);
            else
                chosen = arg;
            break;
        case Act::Jump:
            if (ride != Ride::None)
                break;
            if (control() && grounded) {
                vy = under(7) ? 8 : 6.6f;
                daily(TaskKind::Jump);
                grounded = false;
                sound(Sound::Jump);
            }
            break;
        case Act::Use:
            if (control() && (flight.sport == Sport::Match || flight.sport == Sport::Shots)) {
                auto& f = flight;
                if (f.holder == 0)
                    shoot(0);
                else if (f.holder > 0 && f.crew[f.holder].team == 1 && (f.crew[f.holder].p - p).len() < 3.8f && f.crew[0].cool <= 0) {
                    f.crew[f.holder].cool = 1.2f;
                    f.holder = 0;
                    f.steal = 0;
                    sound(Sound::Card);
                    announce("¡Se la has quitado!", "", 0x9dffb8, 1.4f);
                }
                break;
            }
            if (control() && target >= 0 && target < int(world.spots.size())) {
                const Spot s = world.spots[target];
                target = -1;
                yaw = (s.p - p).flat().len2() > .05f ? (s.p - p).flat().dir() : yaw;
                run = 0;
                use(s);
            }
            break;
        case Act::Spell:
            if (control() && flight.sport == Sport::Match) {
                if (flight.holder == 0)
                    pass(0);
                break;
            }
            if (control() && save.light) {
                wandLight = !wandLight;
                cast = 1;
                sound(Sound::Light, .7f);
                if (wandLight)
                    spawn(p + V3{0, 1.9f, 0}, 22, wandTones[save.wand], 3, .1f);
            }
            break;
        case Act::Look:
            typed = arg;
            break;
        case Act::Next:
            nextLine();
            break;
        case Act::Unstick:
            // Vuelve a la entrada de la zona, por si se queda en un rincón.
            show(Page::Play);
            enter(world.place, entries[int(world.place)].p, entries[int(world.place)].yaw);
            break;
        case Act::Ride:
            if (!control() || !canRide() || flight.sport != Sport::None)
                break;
            if (ride == Ride::None) {
                if (p.y < 3.9f || world.ground(p.flat(), p.y) > 0)
                    mount(true);
            } else if (world.landable(p.flat()))
                mount(false);
            else
                announce("Aquí no se puede bajar", "Busca un claro sin agua ni tejados", lilac, 2);
            break;
        case Act::Wand:
            save.wand = arg;
            cast = 1;
            show(Page::Play);
            sound(Sound::Light);
            spawn(p + Y * 1.8f, 70, wandTones[arg], 5, .13f);
            earn(10, "");
            say({{Sauce, arg == 0 ? "¡Pluma de fénix! Calienta las manos en invierno. Y a veces, el jersey." :
                         arg == 1 ? "¡Polvo de estrella! Brilla más cuando le cuentas un chiste." :
                                    "¡Escarcha de luna! Muy elegante. No la dejes junto a la sopa."},
                 {Sauce, "Ahora, al aula de Encantamientos. Sal al patio y sube por la galería del este."}},
                [this] {
                    setStage(Stage::ToClass);
                    announce("Misión", "Tu primera clase", flame);
                });
            break;
        case Act::Ingredient: {
            auto& b = brew;
            if (b.step != 0 || b.shake > 0)
                break;
            if (recipes[b.recipe].parts[b.picked] == arg) {
                b.used |= 1u << arg;
                sound(Sound::Bubble, 1, b.picked);
                if (++b.picked == 3) {
                    b.step = 1;
                    sound(Sound::Good);
                }
            } else {
                b.misses++;
                b.shake = .5f;
                sound(Sound::Boom, .5f);
            }
            break;
        }
        case Act::StopColor: {
            auto& b = brew;
            if (b.step != 2 || b.done > 0)
                break;
            const float x = b.needle < 1 ? b.needle : 2 - b.needle, middle = (recipes[b.recipe].color + .5f) / 6;
            if (fabsf(x - middle) < 1 / 12.f + .015f * std::min(b.misses, 4)) {
                b.done = .01f;
                sound(Sound::Fanfare);
            } else {
                b.misses++;
                b.shake = .5f;
                sound(Sound::Boom, .5f);
            }
            break;
        }
        case Act::Pad:
            if (page == Page::Dance)
                dancePad(arg);
            else if (page == Page::Simon)
                simonPad(arg);
            break;
        case Act::Joke: {
            // La respuesta graciosa es la que tiene signos de admiración.
            const bool good = strstr(punchText(joke, arg), "¡") != nullptr;
            laughs += good;
            sound(good ? Sound::Good : Sound::Bad);
            spawn(p + Y * 2, good ? 24 : 0, gold, 3, .1f);
            if (++joke < 4) {
                pageTime = 0;
                announce(good ? "¡Ja, ja, ja!" : "Doña Urraca ni parpadea", "", good ? gold : lilac, 1.6f);
                break;
            }
            show(Page::Play);
            if (laughs >= 2) {
                sideStep(4, 0);
                say({{Portrait, "¡JA, JA, JA! ¡Ay, que se me corre el óleo!"}, {Nobody, "Todos los cuadros del vestíbulo se ríen a la vez. Uno se cae."}, {Portrait, "Toma este gorro de lana. Lo tejí yo con el fondo del cuadro. Ahora detrás de mí hay corriente."}},
                    [this] { sideWon(4); });
            } else
                say({{Portrait, "He oído lápidas con más chispa. Vuelve cuando ensayes, anda."}});
            break;
        }
        case Act::Follow:
            save.follow = save.follow == arg ? -1 : arg;
            dirty = true;
            break;
        case Act::Guide:
            show(Page::Play);
            guideTo(arg);
            break;
        case Act::Dare:
            startDare(arg);
            break;
        case Act::Cape:
        case Act::Hat:
        case Act::Broom:
        case Act::Pet: {
            int& v = a == Act::Cape ? look.cape : a == Act::Hat ? look.hat : a == Act::Broom ? look.broom : save.pet;
            const int n = a == Act::Cape ? capeCount : a == Act::Hat ? hatCount : a == Act::Broom ? broomCount : petCount;
            do
                v = (v + arg + n) % n;
            while (!unlocked(a, v));
            petAt = p + at(fwd(camYaw).right() * 1.2f);
            dirty = true;
            break;
        }
        default:
            break;
    }
}
void Game::touch(int action, int id, float x, float y) {
    const V pos{x, y};
    if (action == 3) {
        for (auto& f : fingers)
            f = {};
        trace.drawing = false;
        return;
    }
    Finger* f = nullptr;
    for (auto& o : fingers)
        if (o.id == id)
            f = &o;
    if (action == 0) {
        focus = -1;
        for (auto& o : fingers)
            if (!f && o.id < 0)
                f = &o;
        if (!f)
            return;
        *f = {id, Act::None, 0, pos, pos};
        if (travel.on)
            return;
        // El último botón dibujado queda encima.
        for (float edge : {0.f, 14.f}) {
            for (size_t i = buttons.size(); i-- > 0 && f->which == Act::None;)
                if (buttons[i].contains(pos, edge)) {
                    f->which = buttons[i].act;
                    f->arg = buttons[i].arg;
                }
            if (f->which != Act::None)
                break;
        }
        // Los mandos de acción responden al pulsar; los menús, al soltar.
        if (f->which == Act::Jump || f->which == Act::Use || f->which == Act::Spell || f->which == Act::Dive || f->which == Act::Pad || f->which == Act::StopColor) {
            perform(f->which, f->arg);
            return;
        }
        if (f->which != Act::None)
            return;
        if (page == Page::Trace) {
            f->which = Act::Draw;
            traceTouch(pos, true, false);
        } else if (page == Page::Brew) {
            f->which = Act::Draw;
            brew.touching = false;
            brewTouch(pos, true);
        } else if (control())
            f->which = x < screen.w * .42f && !down(Act::Move) ? Act::Move : Act::Look;
        return;
    }
    if (!f)
        return;
    const V last = f->pos;
    f->pos = pos;
    if (f->which == Act::Move && control()) {
        // La base sigue al pulgar si se aleja demasiado.
        const V d = pos - f->origin;
        if (d.len() > 120)
            f->origin = pos - d.unit() * 120;
    } else if (f->which == Act::Look && control()) {
        const float k = .0042f * (save.turn == 0 ? .6f : save.turn == 1 ? 1 : 1.6f);
        const V d = pos - last;
        camYaw = wrap(camYaw + d.x * k);
        camTilt = std::clamp(camTilt + d.z * k * (save.invert ? -.8f : .8f), -.35f, 1.1f);
        camHold = 1.8f;
    } else if (f->which == Act::Draw && page == Page::Brew) {
        brewTouch(pos, action == 2);
    } else if (f->which == Act::Draw && page == Page::Trace) {
        // Un trazo rápido llega en saltos: se rellenan.
        const int n = std::max(1, int((pos - last).len() / 18));
        for (int i = 1; i <= n && page == Page::Trace && trace.drawing; i++)
            traceTouch(mix(last, pos, float(i) / n), false, false);
        if (action != 2 && trace.drawing)
            traceTouch(pos, false, true);
    }
    if (action == 2)
        return;
    const Finger done = *f;
    *f = {};
    if (action != 1 || done.which == Act::None)
        return;
    for (const auto& b : buttons)
        if (b.act == done.which && b.arg == done.arg && b.contains(pos, 22)) {
            if (done.which != Act::Jump && done.which != Act::Use && done.which != Act::Spell && done.which != Act::Dive && done.which != Act::Pad && done.which != Act::StopColor)
                perform(b.act, b.arg);
            return;
        }
}
void Game::key(Key k, bool isDown) {
    if (k >= Key::Count)
        return;
    keys[int(k)] = isDown;
    if (k == Key::Main)
        keys[int(Key::Accept)] = isDown;
    if (!isDown || travel.on)
        return;
    const bool accept = k == Key::Accept || k == Key::Main || k == Key::Use;
    if (k == Key::Cancel || k == Key::Pause) {
        if (page != Page::Home)
            back();
        return;
    }
    if (page == Page::Play) {
        if (dialog()) {
            if (accept || k == Key::Jump)
                nextLine();
        } else if (accept)
            perform(target >= 0 || flight.sport != Sport::None ? Act::Use : Act::Jump, 0);
        else if (k == Key::Look)
            perform(Act::Ride, 0);
        else if (k == Key::Jump)
            perform(Act::Jump, 0);
        else if (k == Key::Spell)
            perform(Act::Spell, 0);
        return;
    }
    if (page == Page::Dance || page == Page::Simon) {
        // Las flechas son las cuatro baldosas.
        const int pad = k == Key::Left ? 0 : k == Key::Down ? 1 : k == Key::Up ? 2 : k == Key::Right ? 3 : -1;
        if (pad >= 0)
            perform(Act::Pad, pad);
        return;
    }
    if (page == Page::Brew && brew.step > 0) {
        if (accept && brew.step == 2)
            perform(Act::StopColor, 0);
        return;
    }
    if (buttons.empty() || page == Page::Trace)
        return;
    if (accept && focus >= 0 && focus < int(buttons.size())) {
        const Button b = buttons[focus];
        const int keep = focus;
        const Page before = page;
        perform(b.act, b.arg);
        if (page == before)
            focus = keep;
        return;
    }
    const V dir = k == Key::Left ? V{-1, 0} : k == Key::Right ? V{1, 0} : k == Key::Up ? V{0, -1} : k == Key::Down ? V{0, 1} : V{};
    if (accept || focus < 0 || focus >= int(buttons.size())) {
        focus = int(buttons.size()) - 1;
        return;
    }
    // El botón más cercano en la dirección pulsada.
    float best = 1e9f;
    int next = focus;
    for (int i = 0; i < int(buttons.size()); i++) {
        const V d = buttons[i].p - buttons[focus].p;
        const float along = dot(d, dir), side = fabsf(dot(d, dir.right()));
        if (along > 4 && along + side * 2.4f < best) {
            best = along + side * 2.4f;
            next = i;
        }
    }
    focus = next;
}
void Game::walkStep(float dt) {
    const V v = control() ? stick() : V{};
    const float power = v.len();
    if (power > .01f) {
        const V dir = fwd(camYaw).right() * v.x - fwd(camYaw) * v.z;
        yaw = lerpAngle(yaw, dir.dir(), follow(14, dt));
        sitting = 0;
    }
    run = mix(run, power, follow(grounded ? 14 : 5, dt));
    const V ahead = power > .01f ? (fwd(camYaw).right() * v.x - fwd(camYaw) * v.z).unit() : fwd(yaw);
    const V3 before = p;
    if (sitting <= 0) {
        p += at(ahead * (6.1f * (under(8) ? 1.55f : 1) * run * dt));
        world.separate(p, bodyRadius);
    }
    // Suelo: se baja pegado a rampas y escalones; desde más alto, se cae.
    const float ground = world.ground(p.flat(), p.y);
    if (grounded) {
        if (p.y - ground > stepHeight)
            grounded = false;
        else
            p.y = mix(p.y, ground, follow(26, dt));
        vy = 0;
    }
    if (!grounded) {
        vy -= 17 * dt;
        p.y += vy * dt;
        if (vy <= 0 && p.y <= ground) {
            p.y = ground;
            grounded = true;
            if (vy < -4)
                sound(Sound::Land, std::min(1.f, -vy / 10));
            vy = 0;
        }
    }
    air = mix(air, grounded ? 0 : 1, follow(12, dt));
    const float old = phase;
    phase = wrap(phase + dt * run * 11.5f);
    if (grounded && run > .3f && old * phase < 0)
        sound(Sound::Step, .5f + .5f * run);
    // Empujar contra una pared no anima la carrera entera.
    const float moved = (p - before).flat().len() / std::max(dt, 1e-5f);
    stuck = power > .3f && moved < .8f ? stuck + dt : 0;
    if (stuck > .2f)
        run = std::min(run, .35f);
}
void Game::view(float dt) {
    const V v = control() ? stick() : V{};
    camHold = std::max(0.f, camHold - dt);
    // Al caminar de lado la cámara acompaña despacio, salvo que se acabe de mover a mano.
    if (camHold <= 0 && run > .2f && v.len2() > .04f) {
        const float turn = v.x * (v.z > .5f ? .35f : 1);
        camYaw = wrap(camYaw + turn * 1.35f * dt);
        camTilt = mix(camTilt, world.inside ? .2f : .24f, follow(.7f, dt));
    }
    if (ride == Ride::Broom && camHold <= 0 && v.len2() > .04f)
        camYaw = wrap(camYaw + v.x * (v.z > .5f ? .3f : 1) * .9f * dt);
    // En un partido, sin mover la cámara a mano, se mira hacia la bola o hacia los aros.
    if ((flight.sport == Sport::Match || flight.sport == Sport::Shots) && camHold <= 0) {
        const V look = (flight.holder == 0 ? hoop(true, 1) : flight.ball).flat() - p.flat();
        if (look.len() > 3)
            camYaw = lerpAngle(camYaw, look.dir(), follow(1.6f, dt));
    }
    if (flight.sport == Sport::Rings && camHold <= 0)
        camYaw = lerpAngle(camYaw, (flight.rings[flight.ring].p - p).flat().dir(), follow(1.1f, dt));
    V3 aim = p + Y * (1.62f - .25f * sitting);
    if (dt > 1 || (camAim - aim).len2() > 25)
        camAim = aim;
    else {
        camAim.x = aim.x;
        camAim.z = aim.z;
        camAim.y = mix(camAim.y, aim.y, follow(9, dt));
    }
    const float wish = ride == Ride::Boat ? 9.5f : ride == Ride::Broom ? 7.4f : world.inside ? 4.9f : 5.8f;
    const V f = fwd(camYaw);
    const V3 dir = at(f * -cosf(camTilt), sinf(camTilt));
    const float free = std::max(.55f, wish * world.clear(camAim, camAim + dir * wish, .24f));
    camDist = dt > 1 || free < camDist ? free : mix(camDist, free, follow(3.5f, dt));
    // Con una pared detrás, la cámara sube y mira por encima del sombrero.
    const float lift = ride == Ride::None ? smooth(sat((3.7f - camDist) / 2.8f)) : 0;
    camera.p = camAim + dir * camDist + Y * (1.55f * lift);
    camera.aim = camAim + at(f * (.8f + 2.2f * lift), .12f);
    if ((camera.aim - camera.p).len2() < .3f)
        camera.aim = camera.p - dir;
    camera.fov = ride == Ride::Broom ? 58 + 8 * sat(vel.len() / 16) : 58 + 12 * lift;
    camera.offset = 0;
}
void Game::people(float dt) {
    for (auto& n : npcs) {
        const bool near = (n.p - p).flat().len2() < sq(4.2f) && page == Page::Play;
        float goal = 0;
        if (n.walk.len2() > 0 && !near) {
            const V to = (n.back ? n.from.flat() : n.from.flat() + n.walk) - n.p.flat();
            if (n.rest > 0)
                n.rest -= dt;
            else if (to.len() < .3f) {
                n.back = !n.back;
                n.rest = 2.5f;
            } else {
                goal = .5f;
                n.yaw = lerpAngle(n.yaw, to.dir(), follow(5, dt));
                n.p += at(to.unit() * (2.6f * dt));
            }
        } else if (near)
            n.yaw = lerpAngle(n.yaw, (p - n.p).flat().dir(), follow(4, dt));
        else if (n.walk.len2() == 0)
            n.yaw = lerpAngle(n.yaw, n.home, follow(2, dt));
        n.run = mix(n.run, goal, follow(8, dt));
        n.phase = wrap(n.phase + dt * n.run * 11);
        n.wave = std::max(0.f, n.wave - dt);
        // La guía y el botón de hablar siguen a quien pasea.
        if (n.walk.len2() > 0)
            for (auto& s : world.spots)
                if (s.kind == Kind::Person && s.id == n.who)
                    s.p = n.p;
    }
}
void Game::findTarget() {
    target = -1;
    if (!control() || !grounded || ride != Ride::None)
        return;
    // Lo que pide la misión tiene preferencia; después, el encargo señalado.
    V3 mission, errand;
    const bool one = goal(mission), two = this->errand(errand);
    float best = 1e9f;
    for (int i = 0; i < int(world.spots.size()); i++) {
        const auto& s = world.spots[i];
        if (s.kind == Kind::Torch && torchLit(s.id))
            continue;
        if (s.kind == Kind::Block && liftedMask >> s.id & 1)
            continue;
        if (s.kind == Kind::Seat && !since(Stage::Banquet))
            continue;
        const V3 d = s.p - p;
        const float l = d.flat().len();
        if (l > s.reach || fabsf(d.y) > 1.6f)
            continue;
        // Entre varios, el que está delante.
        float score = l - dot(d.flat().unit(), fwd(yaw)) * .8f;
        if (one && (s.p - mission).len2() < .04f)
            score -= 10;
        else if (two && (s.p - errand).len2() < .04f)
            score -= 5;
        if (score < best) {
            best = score;
            target = i;
        }
    }
}
void Game::collect() {
    for (int i = 0; i < cardCount; i++) {
        const auto& c = cardSpots[i];
        if (c.place != world.place || (save.cards >> i & 1) || (c.p - (p + Y)).len2() > sq(ride == Ride::Broom ? 2.6f : 1.35f))
            continue;
        save.cards |= uint64_t(1) << i;
        spawn(c.p, 36, 0xb79cff, 4, .11f);
        sound(Sound::Card);
        earn(2, "");
        announce("Cromo: " + string(cardName(i)), std::to_string(__builtin_popcountll(save.cards)) + " de " + std::to_string(cardCount), lilac, 3.6f);
        const int all = __builtin_popcountll(save.cards);
        if (all % 5 == 0 && all / 5 < cardCapes)
            announce("¡Capa nueva: " + string(capeNames[all / 5]) + "!", "Pruébatela en el armario de tu sala común", gold, 5);
        else if (all == cardCount)
            announce("¡Los cuarenta cromos!", "Ni la directora Brezo lo ha conseguido", gold, 7);
        if (save.guide == 9)
            save.guide = -1;
        remember();
    }
}
void Game::step(float dt) {
    dt = std::clamp(dt, 0.f, .1f);
    if (!active()) {
        pageTime += dt;
        return;
    }
    time += dt;
    pageTime += dt;
    talkTime += dt;
    noticeTime = std::max(0.f, noticeTime - dt);
    gainTime = std::max(0.f, gainTime - dt);
    title = std::max(0.f, title - dt);
    cast = std::max(0.f, cast - dt * .9f);
    dusk = mix(dusk, duskNow(), follow(.8f, dt));
    if (travel.on) {
        // Fundido, cambio de zona en negro y vuelta.
        if (!travel.dark) {
            fade += dt * 3.2f;
            if (fade >= 1) {
                fade = 1;
                if (travel.next != Stage::Count && stepOf(travel.next) > step_())
                    setStage(travel.next);
                enter(travel.place, travel.p, travel.yaw);
                travel.dark = true;
                dusk = duskNow();
                titleText = travel.title;
                title = 3;
                remember();
            }
        } else {
            fade -= dt * 2.2f;
            if (fade <= 0) {
                fade = 0;
                travel = {};
                arrived();
            }
        }
    }
    people(dt);
    for (auto& a : particles) {
        a.life -= dt;
        a.v.y -= a.fall * dt;
        a.v = a.v * (1 - 1.1f * dt);
        a.p += a.v * dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& a) { return a.life <= 0; }),
                    particles.end());
    if (page == Page::Trace)
        traceStep(dt);
    if (page == Page::Brew)
        brewStep(dt);
    if (page == Page::Dance)
        danceStep(dt);
    if (page == Page::Simon)
        simonStep(dt);
    if (!scene())
        return;
    creatures(dt);
    dye = std::max(0.f, dye - dt);
    coinTime = std::max(0.f, coinTime - dt);
    potionStep(dt);
    if (world.place == Place::Courtyard && letterWaiting() && page == Page::Play && !travel.on) {
        // Con la carta sin abrir, baja a la percha cuando te acercas.
        const float old = owlDown;
        owlDown = std::clamp(owlDown + (ride == Ride::None && (p - perch).flat().len() < 24 ? dt * .45f : -dt * .3f), 0.f, 1.f);
        if (old < 1 && owlDown >= 1) {
            sound(Sound::Note, .8f, 62);
            announce("Correo para ti", "La lechuza espera en su percha, junto a la fuente", 0xffe1a0, 3.5f);
        }
    }
    if (page == Page::Play && !dialog() && !travel.on) {
        if (save.stage == Stage::Bell && bell > 0 && (bell -= dt) <= 0) {
            bell = 0;
            sound(Sound::Bell);
            announce("¡La campana!", "Tranquilidad: Zarza siempre llega tarde", 0xffb0b0, 4);
        }
        if (save.stage == Stage::Forest && wandLight && world.place == Place::Courtyard && (wispPlace(wisp) - p).flat().len() < 3.6f) {
            spawn(wispPlace(wisp), 34, spark, 4, .12f);
            sound(Sound::Note, 1.2f, 72 + wisp * 2);
            if (++wisp > 5) {
                wisp = 0;
                setStage(Stage::Shield);
                announce("El Árbol Anciano", "Candil te hace señas", spark, 4);
            }
        }
    }
    // La mascota va detrás a su aire y, si se queda lejos, aparece de un salto.
    if (save.pet) {
        const V3 to = p - at(fwd(yaw) * 1.5f) + at(fwd(yaw).right() * .8f);
        const V d = (to - petAt).flat();
        if (d.len() > 14 || (ride != Ride::None && d.len() > 7))
            petAt = to;
        const float speed = ride != Ride::None ? 14 : d.len() > .7f ? std::min(7.f, d.len() * 3) : 0;
        petRun = mix(petRun, sat(speed / 5), follow(8, dt));
        if (d.len() > .1f && speed > 0) {
            petAt += at(d.unit() * std::min(d.len(), speed * dt));
            petYaw = lerpAngle(petYaw, d.dir(), follow(8, dt));
        }
        petAt.y = ride != Ride::None ? mix(petAt.y, p.y, follow(5, dt)) : world.ground(petAt.flat(), p.y);
    }
    if (fireworks > 0) {
        const float old = fireworks;
        fireworks -= dt;
        if (int(old * 2.2f) != int(fireworks * 2.2f) && world.place == Place::Courtyard) {
            const V3 o{rng.range(-22, 22), rng.range(17, 27), rng.range(-24, 0)};
            spawn(o, 44, houses[rng.pick(4)].light, 11, .34f, 2.2f);
            sound(Sound::Boom, .8f);
        }
    }
    if (!world.movers.empty()) {
        // Las escaleras se llevan a quien está encima.
        array<float, 4> old{};
        int riding = -1;
        for (size_t i = 0; i < world.movers.size(); i++) {
            const auto& f = world.floors[size_t(world.movers[i].floor)];
            old[i] = world.movers[i].x;
            if (grounded && f.over(p.flat()) && fabsf(f.height(p.flat()) - p.y) < .35f)
                riding = int(i);
        }
        world.moveStairs(time);
        if (riding >= 0)
            p.x += world.movers[size_t(riding)].x - old[size_t(riding)];
    }
    float left = dt;
    while (left > 1e-5f) {
        const float h = std::min(left, 1.f / 120);
        if (ride != Ride::None)
            rideStep(h);
        else
            walkStep(h);
        left -= h;
    }
    if (page == Page::Play && !travel.on)
        sportStep(dt);
    view(dt);
    if (page == Page::Play) {
        findTarget();
        if (!travel.on)
            collect();
        if ((saveClock += dt) > 20 && !dialog()) {
            saveClock = 0;
            remember();
        }
    }
}
} // namespace magos
