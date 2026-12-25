#include "juego.h"
namespace magos {
// Textos y reglas del curso. Frases cortas y sin suponer cómo es quien juega.
Look lookOf(int who) {
    switch (who) {
        case Brezo:
            return {2, 4, 5, 2, -1, true, 0x7a2f8f, 0};
        case Candil:
            return {0, 0, 5, 3, -1, true, 0x2f5fa8, 2};
        case Nora:
            return {3, 1, 0, 1, 1};
        case Leo:
            return {0, 5, 4, 0, 2};
        case Iria:
            return {1, 2, 6, 0, 3};
        case Bruno:
            return {4, 0, 0, 0, 0};
        case Pilar:
            return {2, 3, 1, 0, -1, true, 0x2f8a5c, 0};
        case Zarza:
            return {1, 4, 0, 1, -1, true, 0x2c6e5a, 0};
        case Rayo:
            return {3, 3, 4, 0, -1, true, 0xb5451f, 0};
        case Tomo:
            return {0, 1, 5, 1, -1, true, 0x6e4a2f, 1};
        case Roble:
            return {2, 5, 2, 0, -1, true, 0x4a5c2f, 2};
        case Sauce:
            return {4, 0, 5, 3, -1, true, 0x5a3fa8, 1};
        case Portrait:
            return {0, 4, 0, 0, -1, true, 0x7a2348, 0};
        case Canela:
            return {2, 3, 3, 0, -1, true, 0x8f3f6a, 0};
        default:
            return {};
    }
}
namespace {
struct Question {
    const char* text;
    const char* options[houseCount];
};
// Cada respuesta suma a la casa de su posición, pero en pantalla salen en otro orden.
constexpr Question questions[] = {
    {"Oyes un ruido raro detrás de una puerta. ¿Qué haces?",
     {"La abro, claro", "Escucho y tomo notas", "Busco otra entrada", "Aviso a mi pandilla"}},
    {"Te regalan una tarde libre. ¿Adónde vas?",
     {"Al bosque, a explorar", "A la biblioteca", "Al pasadizo que nadie conoce", "Al lago, con gente"}},
    {"Alguien ha roto un jarrón mágico...",
     {"Digo la verdad aunque cueste", "Averiguo cómo pasó", "Lo arreglo con ingenio", "Ayudo a quien lo rompió"}},
    {"¿Qué te gustaría llevar en la mochila?",
     {"Una capa a prueba de fuego", "Un libro que responde", "Una llave que lo abre todo", "Merienda para compartir"}}};
constexpr int questionCount = sizeof(questions) / sizeof(Question);
constexpr int orders[questionCount][houseCount] = {{2, 0, 3, 1}, {1, 3, 0, 2}, {3, 2, 1, 0}, {0, 1, 3, 2}};
struct Fact {
    const char *name, *text;
};
constexpr Fact facts[cardCount] = {
    {"La primera piedra", "Torrealba se construyó en una sola noche. Tardaron cien años en encontrar la puerta."},
    {"El seto caracol", "Crece un paso cada luna llena. Los jardineros le hablan para que no se maree."},
    {"La dama del lago", "Cada otoño devuelve los sombreros que se lleva el viento. Siempre bien doblados."},
    {"La galería que canta", "Con viento del norte, sus arcos suenan como una flauta. El martes desafina."},
    {"El reloj sin agujas", "Da la hora solo a quien no tiene prisa. A los demás les da consejos."},
    {"Semillas de risa", "Si las riegas con chistes malos, florecen antes. Con chistes buenos, salen calabazas."},
    {"El primer Farol", "Eligió la primera casa hace mil años. Dice que solo se ha equivocado con un gato."},
    {"La silla de nadie", "En la mesa del profesorado sobra siempre una silla. Nadie quiere preguntar por qué."},
    {"Tiza eterna", "No se gasta nunca, pero de vez en cuando corrige las faltas ella sola."},
    {"El globo celeste", "Si acercas el oído, se oye el mar de otro planeta. Y, a veces, a alguien que saluda."},
    {"El felpudo sabio", "Dice «bienvenido» en catorce idiomas y «límpiate los pies» en quince."},
    {"La puerta tímida", "Solo se abre si le dices algo bonito. «Buenas bisagras» funciona."},
    {"El eco educado", "Contesta siempre, pero espera a que termines de hablar."},
    {"Caldero número siete", "Hizo una sopa tan rica que se la terminó él solo."},
    {"El tarro sin etiqueta", "Nadie sabe qué lleva dentro. Lo de dentro tampoco."},
    {"El libro sin final", "La última página pone: «continúa en la primera»."},
    {"El marcapáginas viajero", "Cada noche se cambia de libro. Odia los finales tristes."},
    {"La estantería giratoria", "Quien se apoya aparece en la cocina. Nadie se queja."},
    {"El cojín cotilla", "Guarda todos los secretos que se cuentan sobre él. Por eso está tan gordo."},
    {"La alfombra dormilona", "Volaba, hasta que descubrió lo bien que se está en el suelo."},
    {"La estrella vaga", "Sale solo los jueves, y a media mañana, cuando nadie la ve."},
    {"El telescopio miope", "Lleva gafas desde 1702. Desde entonces ha descubierto once lunas."},
    {"La primera varita", "Era una cuchara de palo. Aún sabe un poco a lentejas."},
    {"El cofre bromista", "Durante cien años guardó otro cofre más pequeño, y dentro, la llave del primero."},
    {"La margarita eterna", "Le han preguntado «me quiere o no me quiere» tantas veces que ya no contesta."},
    {"El cactus abrazador", "Tiene muchísimo cariño y muy pocos amigos."},
    {"El ancla ligera", "Flota. El barquero la devolvió tres veces."},
    {"La señal indecisa", "Apuntaba a los dos lados hasta que alguien le regaló una brújula."},
    {"La seta farola", "Se apaga a las once. Las luciérnagas le pagan alquiler."},
    {"El Árbol Anciano", "Tiene mil anillos y sigue soltero."},
    {"La piedra que rueda", "Va a ver el mar. Sale cada mañana y vuelve cada noche, porque es cuesta abajo."},
    {"El pino presumido", "Se mira en el lago todos los días. El lago ya no sabe qué decirle."},
    {"La bola fugitiva", "Se escapó de un partido en 1840. Aún se oye a alguien buscándola."},
    {"La flor de las once", "Se abre a las once y cinco. Siempre tiene una excusa."},
    {"El surtidor cantarín", "Si le echas una moneda, desafina a propósito para que eches otra."},
    {"La veleta mareada", "Señala donde quiere. El viento, por educación, le hace caso."},
    {"El aro invisible", "El cuarto aro del estadio existe. Nadie ha marcado nunca. Que se sepa."},
    {"La gaviota cartera", "Entrega las cartas mojadas, pero puntuales."},
    {"El nido de nubes", "En lo alto del árbol nacen las nubes pequeñas. Las de tormenta salen dando portazos."},
    {"La teja número mil", "Quien la encuentra pide un deseo. La teja pide que no la pisen."}};
V star(int i) {
    V v = fwd(i * 2 * TAU / 5);
    return {v.x * .95f, v.z * .95f};
}
} // namespace
const char* Game::questionText(int q) {
    return questions[q].text;
}
const char* Game::answerText(int q, int a) {
    return questions[q].options[orders[q][a]];
}
const char* Game::cardName(int i) {
    return facts[i].name;
}
const char* Game::cardText(int i) {
    return facts[i].text;
}
vector<V> spellShape(int shape) {
    vector<V> corners;
    if (shape == 0) {
        for (int i = 0; i <= 24; i++) {
            const float a = PI - PI * i / 24;
            corners.push_back({cosf(a) * .95f, .45f - sinf(a) * .95f});
        }
    } else if (shape == 1) {
        corners = {{-.35f, -.95f}, {.45f, -.95f}, {-.15f, -.05f}, {.5f, -.05f}, {-.4f, .95f}};
    } else if (shape == liftShape) {
        // Pluma: una espiral de fuera hacia dentro.
        for (int i = 0; i <= 54; i++) {
            const V d = fwd(i * TAU * 2.1f / 54);
            corners.push_back(d * (.95f - .72f * i / 54));
        }
    } else if (shape == keyShape) {
        // Llave: el ojo arriba, y la tija con sus dientes hacia abajo.
        for (int i = 0; i <= 24; i++) {
            const V d = fwd(PI + i * TAU / 24);
            corners.push_back({d.x * .42f, -.5f + d.z * .42f});
        }
        for (V v : {V{0, .92f}, V{.42f, .92f}, V{.42f, .62f}})
            corners.push_back(v);
    } else if (shape == shieldShape) {
        corners = {{0, -.95f}, {.78f, -.7f}, {.74f, .1f}, {.48f, .56f}, {0, .95f}, {-.48f, .56f}, {-.74f, .1f}, {-.78f, -.7f}, {0, -.95f}};
    } else {
        for (int i = 0; i <= 5; i++)
            corners.push_back(star(i));
    }
    // Un punto cada cinco centésimas para medir el avance del dedo.
    vector<V> path{corners[0]};
    for (size_t i = 1; i < corners.size(); i++) {
        const V d = corners[i] - corners[i - 1];
        const int n = std::max(1, int(d.len() / .05f + .5f));
        for (int j = 1; j <= n; j++)
            path.push_back(corners[i - 1] + d * (float(j) / n));
    }
    return path;
}
V Game::tracePoint(V u, const Screen& s) {
    return {(s.L + s.R) * .5f + u.x * 225, (s.T + s.B) * .5f + 22 + u.z * 225};
}
void Game::say(vector<Line> lines, std::function<void()> then) {
    talk = std::move(lines);
    talkAt = 0;
    talkTime = 0;
    after = std::move(then);
    sound(Sound::Talk);
}
void Game::nextLine() {
    if (!dialog())
        return;
    // El primer toque muestra la frase entera.
    if (talkTime * 46 < talk[talkAt].text.size()) {
        talkTime = 99;
        return;
    }
    talkTime = 0;
    if (++talkAt < talk.size()) {
        sound(Sound::Talk);
        return;
    }
    talk.clear();
    talkAt = 0;
    // Lo siguiente puede abrir otro diálogo: se saca antes de llamarlo.
    auto then = std::move(after);
    after = {};
    if (then)
        then();
}
void Game::earn(int points, const string& why) {
    const int h = save.who.look.house;
    if (h >= 0)
        save.points[h] += points;
    gained = points;
    gainTime = 3;
    if (!why.empty())
        announce(why, "", gold);
    dirty = true;
}
void Game::setStage(Stage s) {
    const int before = step_();
    save.stage = s;
    save.progress = 0;
    // Las demás casas también trabajan: suman algo en cada paso del curso.
    if (stepOf(s) > stepOf(Stage::Farol))
        for (int i = 0; i < houseCount; i++)
            if (i != save.who.look.house)
                save.points[i] += 9 + (i * 7 + int(s) * 5) % 11;
    if (s == Stage::Bell)
        bell = 100;
    // Criaturas, personajes y carteles dependen de la etapa.
    if (!travel.on && before != step_())
        rebuild();
    remember();
    dirty = true;
}
string Game::objective() const {
    const Stage s = save.stage;
    auto count = [&](const char* a, int n, int all) { return string(a) + ": " + std::to_string(n) + " de " + std::to_string(all); };
    switch (s) {
        case Stage::ToHall:
            return world.place == Place::Hall ? "Acércate al Farol" : steps_[step_()].objective;
        case Stage::Banquet:
            return string("Siéntate a la mesa ") + (save.who.look.house == 1 ? "del Búho" : save.who.look.house == 0 ? "del Dragón" : save.who.look.house == 2 ? "del Zorro" : "del Ciervo");
        case Stage::Torches:
            return count("Enciende los faroles", __builtin_popcount(save.torches), torchCount);
        case Stage::Pixies:
            return count("Duendes atrapados", __builtin_popcount(save.progress & 63), pixieCount);
        case Stage::Beasts:
            return save.progress & 0x200 ? count("Criaturas contentas", __builtin_popcount(save.progress & 7), beastCount) : steps_[step_()].objective;
        case Stage::Forest:
            return wandLight ? steps_[step_()].objective : "Enciende la varita para ver los fuegos fatuos";
        case Stage::Chest:
            return world.place == Place::Passage && liftedMask != 7 && p.y < 2.5f ? count("Bloques levitados", __builtin_popcount(unsigned(liftedMask)), blockCount) : steps_[step_()].objective;
        case Stage::End:
            return "Explora: " + std::to_string(__builtin_popcountll(save.cards)) + " cromos y " + std::to_string(stars()) + " estrellas";
        default:
            return steps_[step_()].objective;
    }
}
bool Game::goal(V3& where) const {
    const auto& t = steps_[step_()];
    if (flight.sport == Sport::Rings) {
        where = flight.rings[flight.ring].p;
        return true;
    }
    if (flight.sport != Sport::None || save.stage == Stage::End)
        return false;
    if (save.stage == Stage::Boat) {
        where = dock;
        return true;
    }
    if (world.place != t.place) {
        const Spot* d = world.find(Kind::Door, int(hop(world.place, t.place)));
        if (d)
            where = d->p;
        return d != nullptr;
    }
    auto nearest = [&](Kind k, auto skip) {
        float best = 1e9f;
        for (const auto& s : world.spots)
            if (s.kind == k && !skip(s.id) && (s.p - p).len2() < best) {
                best = (s.p - p).len2();
                where = s.p;
            }
        return best < 1e8f;
    };
    switch (save.stage) {
        case Stage::Torches:
            return nearest(Kind::Torch, [&](int i) { return torchLit(i); });
        case Stage::Pixies:
            return nearest(Kind::Pixie, [](int) { return false; });
        case Stage::Beasts:
            if (save.progress & 0x200)
                return nearest(Kind::Beast, [&](int i) { return bool(save.progress >> i & 1); });
            break;
        case Stage::Forest:
            where = wispPlace(wisp);
            return wandLight;
        case Stage::Chest:
            if (p.y < 2.5f && liftedMask != 7)
                return nearest(Kind::Block, [&](int i) { return bool(liftedMask >> i & 1); });
            break;
        default:
            break;
    }
    const Spot* s = world.find(t.kind, save.stage == Stage::Banquet ? save.who.look.house : t.id);
    if (s)
        where = s->p;
    return s != nullptr;
}
float Game::duskNow() const {
    if (world.place != Place::Courtyard)
        return 1;
    if (page == Page::Home || page == Page::Create || page == Page::Name)
        return .5f;
    // En el epílogo pasa un día completo cada seis minutos.
    if (save.stage == Stage::End)
        return .5f + .42f * cosf(time * TAU / 360);
    return steps_[step_()].dusk;
}
void Game::startCourse() {
    save.started = true;
    save.stage = Stage::Boat;
    save.points = {12, 15, 13, 14};
    save.cards = 0;
    save.torches = save.progress = save.taken = save.sided = 0;
    save.sideBits = {};
    save.medals = {};
    save.wand = save.help = save.goals = save.wins = save.race = save.pet = 0;
    save.follow = guest = save.guide = -1;
    save.coins = 0;
    save.day = save.paid = save.bought = 0;
    save.did = {};
    save.mix = {};
    save.season = save.round = save.cups = save.duel = save.duelWins = save.snacks = 0;
    save.leaguePoints = {};
    save.leagueDiff = {};
    save.love = {};
    save.tricks = 0;
    save.berryDay = save.berries = save.owned = 0;
    save.decor = {};
    potionLeft = 0;
    carried.clear();
    pot.clear();
    save.light = wandLight = false;
    save.who.look.house = -1;
    save.who.look.cape = save.who.look.hat = save.who.look.broom = 0;
    dye = 0;
    go(Place::Courtyard, boatStart, PI * .5f, "Septiembre");
    sound(Sound::Bell);
}
void Game::join(int house) {
    save.who.look.house = house;
    const auto& h = houses[house];
    show(Page::Play);
    sound(Sound::Join);
    spawn(p + Y * 1.6f, 70, h.light, 5, .13f);
    spawn({0, 3, -19}, 60, gold, 5, .13f);
    setStage(Stage::Banquet);
    earn(10, "");
    announce("¡Casa del " + string(h.name) + "!", h.motto, h.light, 4.5f);
    say({{TheFarol, "¡" + string(h.name) + "! Lo veía venir desde que has cruzado la puerta. " + h.motto},
         {TheFarol, "Tu mesa te espera. Come algo, que mañana hay clase."}});
}
void Game::answer(int option) {
    votes[orders[question][option]]++;
    sound(Sound::Spark);
    if (++question < questionCount) {
        pageTime = 0;
        focus = -1;
        return;
    }
    // En un empate gana la última respuesta entre las empatadas.
    const int last = orders[questionCount - 1][option];
    proposal = last;
    for (int i = 0; i < houseCount; i++)
        if (votes[i] > votes[proposal])
            proposal = i;
    chosen = proposal;
    show(Page::Houses);
    sound(Sound::Good);
}
static const char* const spellNames[shapeCount] = {"Arco", "Rayo", "¡Candela!", "¡Pluma!", "¡Llave!", "¡Escudo!"};
void Game::openTrace(int shape, Why why, int arg, float limit) {
    const int misses = why == Why::Duel || why == Why::Shadow ? trace.misses : 0;
    trace = {};
    trace.misses = misses;
    trace.shape = shape;
    trace.why = why;
    trace.arg = arg;
    trace.limit = limit;
    trace.path = spellShape(shape);
    switch (why) {
        case Why::Lesson:
            trace.word = shape == 0 ? "Primero, un arco" : shape == 1 ? "Ahora, un rayo" : "Y la estrella de Candela";
            break;
        case Why::Duel:
            trace.word = string("El Guardián alza un puño: ") + spellNames[shape];
            break;
        case Why::Shadow:
            trace.word = arg ? "¡Otra sombra! ¡Escudo!" : "¡Una sombra! ¡Escudo!";
            break;
        case Why::Boo:
            trace.word = "Un rayo... ¡y buuu!";
            break;
        case Why::Trick:
            trace.word = "Dibuja el truco para tu mascota";
            break;
        case Why::Exam:
        case Why::Sprint:
            trace.word = std::to_string((why == Why::Exam ? arg : sprint) + 1) + " de 4: " + spellNames[shape];
            break;
        default:
            trace.word = spellNames[shape];
    }
    show(Page::Trace);
}
void Game::traceTouch(V pos, bool start, bool end) {
    auto& t = trace;
    if (t.won > 0)
        return;
    // Con cada fallo se admite un poco más de desvío, para que nadie se quede atascado.
    const float reach = 52 + 12 * std::min(t.misses, 5);
    auto fail = [&](const char* why) {
        t.drawing = false;
        t.done = 0;
        t.trail.clear();
        t.misses++;
        t.shake = .45f;
        t.word = why;
        sound(Sound::Bad);
    };
    auto far = [&](int i) { return (tracePoint(t.path[i], screen) - pos).len(); };
    const int n = int(t.path.size());
    if (start) {
        if (far(0) < reach * 1.5f) {
            t.drawing = true;
            t.done = 0;
            t.trail.assign(1, pos);
            sound(Sound::Spark, .6f);
        } else
            t.word = "Empieza en el punto dorado";
        return;
    }
    if (!t.drawing)
        return;
    int at = int(t.done);
    // Avanza por el dibujo mientras el dedo vaya llegando a los puntos siguientes.
    int best = at;
    float near = far(at);
    for (int i = at; i <= std::min(n - 1, at + 9); i++)
        if (far(i) <= near) {
            near = far(i);
            best = i;
        }
    if (near < reach) {
        if (best > at && best / 8 > at / 8)
            sound(Sound::Step, .5f);
        t.done = float(best);
    }
    if (t.trail.empty() || (t.trail.back() - pos).len() > 7)
        t.trail.push_back(pos);
    if (t.trail.size() > 400)
        t.trail.erase(t.trail.begin());
    // Si se levanta el dedo casi al final, también vale.
    if (t.done >= n - 2.5f || (end && t.done >= n * .9f)) {
        traceWon();
        return;
    }
    if (near > reach * 1.7f)
        fail("¡Uy! Sigue la línea");
    else if (end)
        fail("Sin levantar el dedo");
}
void Game::traceWon() {
    trace.drawing = false;
    trace.done = float(trace.path.size() - 1);
    trace.won = .001f;
    trace.word = trace.shape < 2 ? "¡Muy bien!" : spellNames[trace.shape];
    sound(trace.shape < 2 ? Sound::Good : Sound::Light);
}
void Game::traceStep(float dt) {
    auto& t = trace;
    t.shake = std::max(0.f, t.shake - dt);
    if (t.why == Why::Sprint && t.won <= 0)
        sprintClock += dt;
    // Con teclado o mando, mantener «aceptar» dibuja despacio.
    if (t.won <= 0 && keys[int(Key::Accept)] && !t.drawing) {
        t.done += dt * 26;
        if (t.done >= t.path.size() - 2)
            traceWon();
    }
    if (t.won <= 0) {
        if (t.limit > 0 && (t.clock += dt) > t.limit) {
            // Se acabó el tiempo: susto, risa y otra oportunidad con más margen.
            if (t.why == Why::Club) {
                clubPoint(false);
                return;
            }
            t.clock = 0;
            t.limit += 4;
            t.misses++;
            t.done = 0;
            t.drawing = false;
            t.trail.clear();
            t.shake = .45f;
            t.word = t.why == Why::Duel ? "¡Te ha despeinado! Otra vez" : "¡Buuu! ¡Qué susto! Otra vez";
            sound(Sound::Boom, .7f);
        }
        return;
    }
    t.won += dt;
    if (t.won < (t.why == Why::Sprint ? .5f : 1.05f))
        return;
    t.won = 0;
    traceDone();
}
void Game::traceDone() {
    const Why why = trace.why;
    const int arg = trace.arg, shape = trace.shape;
    const Color spell = wandTones[save.wand];
    constexpr int four[] = {starShape, liftShape, keyShape, shieldShape};
    show(Page::Play);
    cast = 1;
    spawn(p + Y * 2, 34, spell, 4, .12f);
    switch (why) {
        case Why::Torch:
            lightTorch(arg);
            break;
        case Why::Practice:
            announce("¡Estrella perfecta!", "", gold);
            break;
        case Why::Lesson:
            if (shape == 0)
                say({{Candil, "¡Un arco precioso! Casi me quedo sin sombrero de la emoción."}, {Candil, "Vamos con el rayo. Tiene esquinas: frena un poco antes de girar."}},
                    [this] { openTrace(1, Why::Lesson); });
            else if (shape == 1)
                say({{Candil, "¡Bien! Te sale mejor que a mí con tu edad."}, {Candil, "Y ahora, de una vez, la estrella. Piensa en algo que te dé calor por dentro."}},
                    [this] { openTrace(starShape, Why::Lesson); });
            else {
                save.light = wandLight = true;
                earn(20, "Hechizo aprendido: Candela");
                say({{Candil, "¡Luz! ¡Una luz como un sol pequeño!"},
                     {Candil, "Con el botón de la estrella la enciendes y la apagas cuando quieras."},
                     {Candil, "Esta tarde los faroles del patio se han quedado a oscuras. ¿Los enciendes tú? Son cinco."}},
                    [this] {
                        setStage(Stage::Torches);
                        announce("Nueva misión", "Los faroles del patio", flame);
                    });
            }
            break;
        case Why::LearnKey:
            earn(20, "Hechizo aprendido: Llave");
            say({{Nobody, "«Bien hecho», susurra el libro. «Ahora busca al profesor Candil. Y dile que me debe un marcapáginas.»"}},
                [this] {
                    setStage(Stage::Lift);
                    announce("Misión", "Habla con el profesor Candil", flame);
                });
            break;
        case Why::LearnLift:
            earn(20, "Hechizo aprendido: Pluma");
            say({{Candil, "¡Flota! ¡Flota el tintero! Y la mesa. Y... yo. Bájame, bájame."}, {Candil, "«Tras la luna», decía el libro. En lo alto del vestíbulo hay un cuadro de la luna. Llave para abrir y Pluma para seguir."}},
                [this] {
                    setStage(Stage::Secret);
                    announce("Misión", "El cuadro de la luna", 0x9fc4ff);
                });
            break;
        case Why::Block:
            liftedMask |= 1 << arg;
            world.floor({blockTops[arg].x - 1.7f, blockTops[arg].z - .9f}, {blockTops[arg].x + 1.7f, blockTops[arg].z + .9f}, blockTops[arg].y, blockTops[arg].y);
            spawn(blockTops[arg], 34, spark, 4, .13f);
            announce(liftedMask == 7 ? "¡Escalera lista!" : "¡Arriba!", liftedMask == 7 ? "Sube por los bloques" : "", spark);
            break;
        case Why::Lock:
            sound(Sound::Door);
            say({{Nobody, "La luna del cuadro bosteza, se aparta y deja ver un pasadizo. «Pasa, pasa. Cierra al salir.»"}},
                [this] { go(Place::Passage, {0, 0, 14.4f}, 0, "Pasadizo secreto", Stage::Chest); });
            break;
        case Why::LearnShield:
            say({{Candil, "¡Precioso! Y justo a tiempo. ¡Ahí vienen!"}}, [this] {
                trace.misses = 0;
                openTrace(shieldShape, Why::Shadow, 0, 14);
            });
            break;
        case Why::Shadow:
            if (arg == 0) {
                openTrace(shieldShape, Why::Shadow, 1, 11);
                break;
            }
            earn(25, "Hechizo aprendido: Escudo");
            say({{Nobody, "Las sombras rebotan, se miran y se echan a reír. Solo eran duendes con una sábana."},
                 {Nobody, "El Árbol Anciano abre un ojo, dice «hola» y deja caer el tercer fragmento en tu mano."}, {Candil, "¡Ha hablado! ¡Un siglo esperando y yo atándome el zapato!"}},
                [this] { nextDay(Stage::Match2, "Mayo", Place::Courtyard, {31, 0, 136}, 0); });
            break;
        case Why::Exam:
            if (arg < 3) {
                openTrace(four[arg + 1], Why::Exam, arg + 1);
                break;
            }
            earn(20, "");
            say({{Candil, "¡Sobresaliente! Y el techo sigue en su sitio, que no es poco."}, {Candil, "Te espera la profesora Zarza. No desayunes antes."}},
                [this] {
                    setStage(Stage::ExamPotion);
                    announce("Siguiente examen", "Pociones, en la mazmorra", 0x9dffb8);
                });
            break;
        case Why::Duel:
            if (arg < 3) {
                openTrace(four[arg + 1], Why::Duel, arg + 1, 16);
                break;
            }
            earn(40, "");
            fireworks = 3;
            say({{Guardian, "JA. JA. JA. ¡PARA! ¡COSQUILLAS! ME RINDO."},
                 {Nobody, "Los tres fragmentos se funden y el corazón del castillo vuelve a latir. Una a una, se encienden todas las ventanas."},
                 {Guardian, "MIL AÑOS GUARDANDO LA LUZ. NADIE SUBÍA A SALUDAR. POR ESO ME DORMÍ. DE ABURRIMIENTO."},
                 {Nobody, "«Pues mañana hay fiesta», le dices. El Guardián no ha ido nunca a una. Pregunta si hay que llevar algo."}},
                [this] { nextDay(Stage::Cup, "La última noche del curso", Place::Hall, {0, 0, 19}, 0); });
            break;
        case Why::Boo:
            sideStep(6, 0);
            sound(Sound::Boom);
            say({{Ghost, "¡AAAAH! ¡Qué susto! ¡Casi me muero!"}, {Nobody, "Silencio. Hipólito espera. Nada. Ni un hipo."}, {Ghost, "¡Se me ha pasado! ¡Ciento doce años! Oye... ¿y ese pequeñín?"}, {Nobody, "Del susto se le ha caído un hipo con patas. Te mira. ¡Hip!"}},
                [this] { sideWon(6); });
            break;
        case Why::Trick:
            learnTrick(arg);
            break;
        case Why::Club:
            clubPoint(true);
            break;
        case Why::Sprint:
            if (++sprint < 4)
                openTrace(four[sprint], Why::Sprint);
            else
                dareDone(3, sprintClock);
            break;
    }
}
void Game::lightTorch(int i) {
    if (torchLit(i))
        return;
    save.torches |= 1u << i;
    const int n = __builtin_popcount(save.torches);
    cast = 1;
    if (const Spot* s = world.find(Kind::Torch, i)) {
        spawn(s->p + Y * 2, 46, flame, 4.5f, .13f);
        yaw = (s->p - p).flat().dir();
    }
    earn(5, n < torchCount ? "Farol encendido: " + std::to_string(n) + " de 5" : "¡El patio vuelve a brillar!");
    if (n == torchCount && save.stage == Stage::Torches) {
        setStage(Stage::Report);
        sound(Sound::Fanfare);
    }
}
void Game::use(const Spot& s) {
    switch (s.kind) {
        case Kind::Door: {
            const Place to = Place(s.id);
            if (const char* why = locked(to)) {
                say({{Nobody, why}});
                return;
            }
            if (to == Place::Passage && save.stage == Stage::Secret) {
                openTrace(keyShape, Why::Lock);
                return;
            }
            sound(Sound::Door);
            Stage next = Stage::Count;
            if (to == Place::Hall && save.stage == Stage::ToHall)
                next = Stage::Farol;
            if (to == Place::Classroom && save.stage == Stage::ToClass)
                next = Stage::Lesson;
            if (to == Place::Dungeon && save.stage == Stage::Bell) {
                next = Stage::Potion;
                if (bell > 0)
                    earn(10, "");
                announce(bell > 0 ? "¡Has llegado a tiempo!" : "Llegas tarde, pero con estilo", bell > 0 ? "Diez puntos para tu casa" : "Zarza también acaba de llegar", bell > 0 ? gold : lilac, 5);
                bell = 0;
            }
            if (to != Place::Common)
                guest = -1;
            go(to, s.arrive, s.arriveYaw, to == Place::Common ? string("Sala del ") + houses[std::max(0, moment().house)].name : string(placeNames[int(to)]), next);
            break;
        }
        case Kind::Torch:
            if (torchLit(s.id))
                say({{Nobody, "Arde con una llama alegre."}});
            else if (save.light)
                openTrace(starShape, Why::Torch, s.id);
            else
                say({{Nobody, "Un farol apagado. Aún no sabes encenderlo."}});
            break;
        case Kind::Seat:
            if (save.stage == Stage::Banquet && s.id == save.who.look.house) {
                p = s.arrive;
                yaw = s.yaw;
                sitting = 1;
                run = 0;
                earn(5, "¡Buen provecho!");
                say({{Brezo, "¡Que empiece el banquete! Y que nadie dé postre a los retratos."},
                     {Iria, "¡Hola! ¿Has probado la tarta de nube? Hay que sujetarla, que se va volando."},
                     {Brezo, "A dormir. Mañana os espera Maese Sauce en el vestíbulo, con las varitas. La puerta está a la izquierda del estrado."}},
                    [this] {
                        nextDay(Stage::Wand, "A la mañana siguiente", Place::Hall, {0, 0, 2}, 0);
                    });
            } else if (s.id == save.who.look.house)
                say({{Nobody, "Tu sitio de siempre. Queda un trozo de tarta de nube, bien atado."}});
            else
                say({{Nobody, string("La mesa de la casa del ") + houses[s.id].name + "."}});
            break;
        case Kind::Farol:
        case Kind::Person:
            chat(s.id);
            break;
        default:
            useThing(s);
    }
}
void Game::chat(int who) {
    for (auto& n : npcs)
        if (n.who == who) {
            n.yaw = (p - n.p).flat().dir();
            n.wave = 1.6f;
        }
    // Primero la historia, después los encargos y, si no hay nada, conversación.
    daily(TaskKind::Talk, who);
    if (story(who) || sideTalk(who))
        return;
    smallTalk(who);
}
} // namespace magos
