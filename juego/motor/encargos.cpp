#include "juego.h"
namespace magos {
// Encargos de los personajes y retos del tablón: todo lo que se juega fuera de la historia.
namespace {
struct Place3 {
    int side;
    V3 p;
    bool hop;
};
constexpr Place3 places[] = {
    {0, {0, 10.4f, 57}, false},
    {1, {-6.6f, 1.2f, 16}, false}, {1, {0, 1.2f, 7}, false}, {1, {6.6f, 1.2f, -4}, false}, {1, {-11, 1.2f, 2}, false}, {1, {0, 1.2f, -8}, false},
    {2, {-57, .4f, 176}, false},
    {3, {-20, 0, 38}, true}, {3, {10, 0, 40}, true}, {3, {-10, 0, 20}, true}, {3, {20, 0, 8}, true}, {3, {-20, 0, -4}, true}, {3, {8, 0, -6}, true},
    {9, {-7, 0, 4}, true}, {9, {-2, 0, 3}, true}, {9, {3, 0, 4}, true}, {9, {7.4f, 0, 4}, true}, {9, {0, 0, -1}, true}, {9, {-6, 0, -2.4f}, true},
    {10, {-24, 0, 134}, false}, {10, {-30, 0, 160}, false}, {10, {-20, 0, 180}, false}, {10, {-28, 0, 196}, false}, {10, {-38, 0, 186}, false}};
constexpr int mail[] = {Zarza, Tomo, Pilar, Roble};
struct Joke {
    const char* text;
    const char* options[3];
    int good;
};
constexpr Joke jokes[] = {
    {"¿Qué le dice una escoba a otra?", {"Barre, barre", "¡Te veo muy volada!", "Buenas tardes"}, 1},
    {"¿Por qué los fantasmas no saben mentir?", {"Porque son buenos", "Porque no hablan", "¡Porque se les ve todo!"}, 2},
    {"¿Qué hace un mago con una sopa de letras?", {"¡Un hechizo de cuchara!", "Se la come", "La deja enfriar"}, 0},
    {"¿Cuál es el colmo de un retrato?", {"Tener polvo", "¡Que lo cuelguen y no se quede colgado!", "Ser de óleo"}, 1}};
constexpr int jokeCount = sizeof(jokes) / sizeof(Joke);
} // namespace
const char* Game::jokeText(int i) {
    return jokes[std::min(i, jokeCount - 1)].text;
}
const char* Game::punchText(int i, int option) {
    return jokes[std::min(i, jokeCount - 1)].options[option];
}
int Game::stars() const {
    int n = __builtin_popcount(save.sided) * 2;
    for (int m : save.medals)
        n += m;
    return n;
}
// Qué ropa, escobas y mascotas se han ganado ya.
bool Game::unlocked(Act what, int i) const {
    const int cards = __builtin_popcountll(save.cards);
    auto side = [&](int n) { return bool(save.sided >> n & 1); };
    auto ownsGood = [&](Act a, int id) {
        for (int g = 0; g < goodCount; g++)
            if (goods[g].what == a && goods[g].id == id)
                return sold(g);
        return false;
    };
    if (i == 0)
        return true;
    switch (what) {
        case Act::Cape:
            return i < cardCapes ? cards >= i * 5 : ownsGood(Act::Cape, i);
        case Act::Hat:
            return i >= 5 ? ownsGood(Act::Hat, i) : i == 1 ? side(4) : i == 2 ? side(9) : i == 3 ? side(2) : side(11);
        case Act::Broom:
            return past(Stage::Broom) && (i >= 5 ? ownsGood(Act::Broom, i) : i == 1 ? past(Stage::Match1) : i == 2 ? cards >= 20 : i == 3 ? side(5) : save.medals[0] == 3 || past(Stage::Match3));
        case Act::Pet:
            return i == 1 ? side(0) : i == 2 ? side(6) : i == 3 ? side(7) : side(10);
        default:
            return false;
    }
}
bool Game::sideOffered(int i) const {
    const auto& s = sides[i];
    // En primavera y verano el patio no tiene sitio para dos asuntos a la vez con la misma persona.
    return !(save.taken >> i & 1) && since(s.from);
}
bool Game::sideReady(int i) const {
    return sideOpen(i) && __builtin_popcount(save.sideBits[i]) >= sides[i].count;
}
void Game::sideItems() {
    items.clear();
    dailyItems();
    int n = 0, last = -1;
    for (const auto& q : places) {
        n = q.side == last ? n + 1 : 0;
        last = q.side;
        if (!sideOpen(q.side) || sides[q.side].place != world.place || (save.sideBits[q.side] >> n & 1))
            continue;
        // Las huellas aparecen de una en una.
        if (q.side == 10 && n > __builtin_popcount(save.sideBits[q.side]))
            continue;
        Item it;
        it.p = it.home = q.p;
        it.phase = n * 1.3f;
        it.hop = q.hop;
        it.kind = sides[q.side].item;
        it.side = q.side;
        it.n = n;
        items.push_back(it);
    }
}
void Game::sideStep(int i, int bit) {
    if (!sideOpen(i) || (save.sideBits[i] >> bit & 1))
        return;
    save.sideBits[i] |= uint8_t(1 << bit);
    const int done = __builtin_popcount(save.sideBits[i]);
    sound(Sound::Card);
    if (sideReady(i))
        announce(sides[i].title, string("¡Listo! Te espera: ") + whoNames[sides[i].giver], lilac, 4);
    else
        announce(sides[i].title, std::to_string(done) + " de " + std::to_string(sides[i].count), lilac);
    if (i == 10)
        sideItems();
    remember();
}
void Game::sideWon(int i) {
    save.sided |= 1u << i;
    if (save.follow == i)
        save.follow = -1;
    earn(sides[i].points, "");
    coin(10);
    announce("Encargo cumplido: " + string(sides[i].title), sides[i].prize, gold, 5);
    sound(Sound::Fanfare);
    spawn(p + Y * 2, 60, lilac, 5, .13f);
    // Lo ganado se pone solo la primera vez, para que se vea.
    auto& k = save.who.look;
    if (i == 0 || i == 6 || i == 7 || i == 10) {
        save.pet = i == 0 ? 1 : i == 6 ? 2 : i == 7 ? 3 : 4;
        petAt = p;
    }
    if (i == 2 || i == 4 || i == 9 || i == 11)
        k.hat = i == 4 ? 1 : i == 9 ? 2 : i == 2 ? 3 : 4;
    if (i == 5)
        k.broom = 3;
    if (i == 8)
        dye = 180;
    remember();
}
bool Game::sideGoal(int i, V3& where) const {
    if (i < 0 || !sideOpen(i))
        return false;
    const auto& s = sides[i];
    auto person = [&](int who, Place at) {
        if (world.place != at) {
            const Spot* d = world.find(Kind::Door, int(hop(world.place, at)));
            if (d)
                where = d->p;
            return d != nullptr;
        }
        const Spot* q = world.find(Kind::Person, who);
        if (q)
            where = q->p;
        return q != nullptr;
    };
    auto home = [](int who) {
        switch (who) {
            case Iria:
                return Place::Hall;
            case Candil:
                return Place::Classroom;
            case Portrait:
            case Sauce:
                return Place::Lobby;
            case Ghost:
            case Tomo:
                return Place::Library;
            case Zarza:
                return Place::Dungeon;
            case Guardian:
                return Place::Tower;
            default:
                return Place::Courtyard;
        }
    };
    if (s.kind == SideKind::Deliver && !sideReady(i)) {
        for (int k = 0; k < 4; k++)
            if (!(save.sideBits[i] >> k & 1))
                return person(mail[k], home(mail[k]));
    }
    if (s.kind == SideKind::Collect && !sideReady(i)) {
        if (world.place != s.place)
            return person(s.giver, s.place);
        float best = 1e9f;
        for (const auto& it : items)
            if (it.side == i && (it.p - p).len2() < best) {
                best = (it.p - p).len2();
                where = it.p;
            }
        return best < 1e8f;
    }
    return person(s.giver, home(s.giver));
}
bool Game::sideTalk(int who) {
    const string& me = save.who.name;
    // Entregar una carta tiene preferencia: es rápido y tiene gracia.
    if (sideOpen(5))
        for (int k = 0; k < 4; k++)
            if (mail[k] == who && !(save.sideBits[5] >> k & 1)) {
                static const char* const replies[] = {
                    "¿Para mí? «Su caldero le echa de menos». ¡Pero si lo tengo al lado! Qué celoso es.",
                    "Una carta... con doscientas páginas de retraso. La multa la paga el remitente.",
                    "Es de mi prima la palmera. Dice que hace calor. Siempre dice que hace calor.",
                    "Ah, la suscripción a «Bichos y Bigotes». ¡Trae póster del erizo de cristal!"};
                say({{who, replies[k]}}, [this, k] { sideStep(5, k); });
                return true;
            }
    for (int i = 0; i < Save::sideCount; i++) {
        const auto& s = sides[i];
        if (s.giver != who || (save.sided >> i & 1))
            continue;
        if (sideReady(i)) {
            vector<Line> t;
            switch (i) {
                case 0:
                    t = {{Nora, "¡Bigotes! ¿Qué hacías ahí arriba?"}, {Nobody, "Bigotes bosteza. Al parecer, el mundo se ve mejor desde lejos."}, {Nora, "Creo que ahora te prefiere a ti. ¡Traidor peludo! Cuídalo, " + me + "."}};
                    break;
                case 1:
                    t = {{Iria, "¡Los cinco trozos! A ver... uno, dos, tres..."}, {Nobody, "Iria se come el cuarto."}, {Iria, "Hum. Cuatro. Bueno, ¡cinco estaban, cinco había!"}};
                    break;
                case 2:
                    t = {{Candil, "¡Mi sombrero! ¿Dónde estaba?"}, {Candil, "¿En el bosque? ¿Y con un nido dentro? Ya decía yo que pensaba mucho en gusanos."}, {Candil, "Ten, este birrete no vuela. O eso ponía en la etiqueta."}};
                    break;
                case 3:
                    t = {{Bruno, "¡Seis calcetines! Y ninguno hace pareja."}, {Bruno, "Da igual. Así me los pongo todos en el mismo pie."}, {Nobody, "Los calcetines se quejan bajito."}};
                    break;
                case 5:
                    t = {{Sauce, "¿Todas entregadas? ¿Y nadie te ha mordido? ¡Eso es nuevo!"}, {Sauce, "Esta escoba echa hojas en primavera. No la riegues mucho, que se crece."}};
                    break;
                case 9:
                    t = {{Pilar, "¡Mis semillas! Sois unas maleducadas. Sí, tú también, la del fondo."}, {Pilar, "Con las que han florecido por el camino te he hecho una corona."}};
                    break;
                default:
                    t = {{Roble, "¿Las huellas daban la vuelta y acababan... aquí?"}, {Roble, "Espera. Son mis zapatillas. Las que brillan. Las perdí ayer sonámbulo."}, {Roble, "Llevo una semana siguiéndome a mí mismo. Este pequeñajo también te seguía a ti: ¡quédatelo!"}};
            }
            say(t, [this, i] { sideWon(i); });
            return true;
        }
        const bool fresh = sideOffered(i);
        if (!fresh && !sideOpen(i))
            continue;
        auto accept = [this, i] {
            if (!(save.taken >> i & 1)) {
                save.taken |= 1u << i;
                save.follow = i;
                sideItems();
                announce("Encargo: " + string(sides[i].title), sides[i].hint, lilac, 5);
                sound(Sound::Good);
                remember();
            }
        };
        switch (i) {
            case 0:
                say({{Nora, fresh ? "He probado a levitar el almuerzo y... bueno. El gato estaba encima." : "¡Sigue ahí arriba! Sobre la puerta de la muralla. Creo que está haciendo la digestión."},
                     {Nora, "Bigotes flota sobre la puerta de la muralla. ¿Subes a por él en escoba?"}}, accept);
                break;
            case 1:
                say({{Iria, fresh ? "¡La tarta de nube se ha soltado! Le dije al cocinero que la atara." : "Aún quedan trozos sueltos. Uno me ha guiñado un ojo."},
                     {Iria, "Hay cinco trozos volando por el salón. ¡Que no lleguen a las ventanas!"}}, accept);
                break;
            case 2:
                say({{Candil, "Ayer estornudé mirando al norte y mi sombrero salió volando hacia el sur. Física pura."},
                     {Candil, "Lo vieron en el bosque, más allá del cercado de Roble. Tengo frío en las ideas."}}, accept);
                break;
            case 3:
                say({{Bruno, fresh ? "Eché poción saltarina en la lavadora. Creía que era suavizante." : "¡Ahí va uno! ¡Y ahí otro! Son más rápidos que yo."},
                     {Bruno, "Mis seis calcetines andan sueltos por el patio. Acércate y agárralos."}}, accept);
                break;
            case 4:
                say({{Portrait, "Trescientos años colgada y nadie me cuenta un chiste bueno."}, {Portrait, "Yo empiezo la adivinanza y tú la acabas. Si me río, hay regalo."}},
                    [this, accept] {
                        accept();
                        joke = laughs = 0;
                        show(Page::Jokes);
                    });
                break;
            case 5:
                say({{Sauce, "El búho del correo está de baja: se ha torcido un ala jugando al ajedrez."}, {Sauce, "¿Llevas estas cuatro cartas? Zarza, Tomo, Pilar y Roble."}}, accept);
                break;
            case 6:
                say({{Ghost, "Hola, ¡hip!, soy Hipólito. Llevo, ¡hip!, ciento doce años con hipo."}, {Ghost, "Necesito un buen susto. Pero avísame antes, ¡hip!, que soy muy miedoso."}, {Nobody, "Dibuja un rayo. Uno muy gordo."}},
                    [this, accept] {
                        accept();
                        openTrace(1, Why::Boo);
                    });
                break;
            case 7:
                say({{Leo, "Las ranas de la fuente ensayan para el concierto. Les falta quien dirija."}, {Leo, "Ellas cantan y tú repites. Si te equivocas, disimulan fatal."}},
                    [this, accept] {
                        accept();
                        openSimon(true);
                    });
                break;
            case 8:
                say({{Zarza, "Necesito a alguien valiente para probar el crecepelo exprés. ¿Tienes pelo? Perfecto."}, {Zarza, "Lo preparas tú y lo pruebas tú. Así nadie se queja."}},
                    [this, accept] {
                        accept();
                        openBrew(3);
                    });
                break;
            case 9:
                say({{Pilar, fresh ? "He dejado abierta la bolsa de semillas saltarinas. Un segundo. ¡Uno!" : "Quedan semillas dando brincos. No las mires a los ojos, que se envalentonan."}, {Pilar, "Son seis y andan por aquí. Acércate despacio... o corriendo, a ellas les da igual."}}, accept);
                break;
            case 10:
                say({{Roble, "Hay unas huellas que brillan junto a mi cabaña. Enormes. Terribles. De noche no duermo."}, {Roble, "Síguelas tú, que yo te cubro. Desde aquí. Desde dentro."}}, accept);
                break;
            default:
                say({{Guardian, "MIL AÑOS DE PIE. TENGO LOS TOBILLOS COMO PIEDRAS."}, {Guardian, "SON PIEDRAS. PERO QUIERO BAILAR. ¿ME ENSEÑAS?"}},
                    [this, accept] {
                        accept();
                        openDance(true);
                    });
        }
        return true;
    }
    return false;
}
void Game::startDare(int i) {
    const auto at = [&](Place to, V3 where, float angle) {
        if (world.place != to || (p - where).len() > 25)
            enter(to, where, angle);
        show(Page::Play);
    };
    switch (i) {
        case 0:
            at(Place::Courtyard, {34, 0, 150}, PI * .5f);
            startRings(false, true);
            break;
        case 1:
            at(Place::Courtyard, {34, 0, 150}, PI * .5f);
            startShots(true);
            break;
        case 2:
            openDance(false, true);
            break;
        case 3:
            sprint = 0;
            sprintClock = 0;
            openTrace(starShape, Why::Sprint);
            break;
        case 4:
            openBrew(1, true);
            break;
        default:
            openSimon(false, true);
    }
}
void Game::dareDone(int i, float value) {
    const auto& d = dares[i];
    int medal = 0;
    for (int k = 0; k < 3; k++)
        if (d.less ? value <= d.marks[k] : value >= d.marks[k])
            medal = k + 1;
    const int before = save.medals[i];
    if (medal)
        daily(TaskKind::Medal);
    if (i == 2)
        daily(TaskKind::Dance);
    if (i == 5)
        daily(TaskKind::Song);
    if (medal > before) {
        save.medals[i] = uint8_t(medal);
        earn((medal - before) * 5, "");
        coin((medal - before) * 5);
        sound(Sound::Fanfare);
    } else
        sound(medal ? Sound::Good : Sound::Bad);
    if (i == 0 && (!save.race || value * 10 < save.race))
        save.race = int(value * 10);
    char text[96];
    snprintf(text, sizeof text, d.less ? "Has tardado %.1f segundos" : i == 1 ? "Has marcado %.0f goles" : i == 2 ? "Has clavado %.0f pasos" : "Has repetido %.0f notas", double(value));
    resultTitle = d.title;
    resultText = text;
    resultMedal = medal;
    remember();
    dirty = true;
    show(Page::Result);
}
} // namespace magos
