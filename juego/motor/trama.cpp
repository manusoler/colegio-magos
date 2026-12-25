#include "juego.h"
namespace magos {
// La historia: qué dice y qué hace cada cual en cada paso del curso.
namespace {
constexpr V3 wisps[] = {{-24, 1.4f, 122}, {-34, 1.4f, 138}, {-27, 1.4f, 158}, {-38, 1.4f, 172}, {-28, 1.4f, 188}, {-37, 1.4f, 199}};
constexpr int wispCount = sizeof(wisps) / sizeof(V3);
} // namespace
V3 wispPlace(int i) {
    return wisps[std::clamp(i, 0, wispCount - 1)];
}
When Game::moment() const {
    const int s = step_();
    int house = save.who.look.house;
    if (guest >= 0)
        house = guest;
    // En el epílogo cada visita al exterior trae otra estación.
    const int when = save.stage == Stage::End ? (int(time / 360) + 3) % 4 : steps_[s].season;
    return {house, when, s, today};
}
void Game::nextDay(Stage next, const string& title, Place place, V3 to, float angle) {
    wandLight = false;
    go(place, to, angle, title, next);
    sound(Sound::Bell);
}
const char* Game::locked(Place to) const {
    switch (to) {
        case Place::Hall:
            return since(Stage::ToHall) ? nullptr : "¡Un momento! Antes de entrar, saluda a la directora junto a la fuente.";
        case Place::Lobby:
            return since(Stage::Wand) ? nullptr : "Tras la puerta algo cruje: las escaleras están cambiando de sitio. Mejor mañana.";
        case Place::Classroom:
            return since(Stage::ToClass) ? nullptr : "Está cerrada. Dentro alguien estornuda chispas.";
        case Place::Dungeon:
            return since(Stage::Bell) ? nullptr : "Por debajo de la puerta sale humo verde. Y una risita.";
        case Place::Library:
            return since(Stage::Bell) ? nullptr : "«Cerrado por inventario. Faltan tres libros y sobra un cocodrilo.»";
        case Place::Room:
            return guest < 0 ? nullptr : "Es el cuarto de otra persona. Desde dentro, alguien ensaya un discurso con su almohada.";
        case Place::Common:
            return since(Stage::Rest) ? nullptr : "Tu sala común abre al caer la tarde.";
        case Place::Greenhouse:
            return since(Stage::Plants) ? nullptr : "Las plantas aún están eligiendo maceta. Abre en primavera.";
        case Place::Tower:
            return since(Stage::Guardian) ? nullptr : "Una puerta con tres huecos vacíos. Al otro lado, alguien ronca como una montaña.";
        case Place::Passage:
            return since(Stage::Secret) ? nullptr : "Un cuadro de la luna. Juraría que te ha guiñado un cráter.";
        default:
            return nullptr;
    }
}
bool Game::story(int who) {
    const string& me = save.who.name;
    const Stage s = save.stage;
    if (steps_[step_()].kind != Kind::Person && steps_[step_()].kind != Kind::Farol)
        return false;
    if (who != steps_[step_()].id && !(who == TheFarol && s == Stage::ToHall))
        return false;
    switch (s) {
        case Stage::Arrive:
            say({{Brezo, "¡Qué alegría verte! " + me + ", ¿verdad? Te esperábamos."},
                 {Brezo, "Soy la directora Brezo. Esto es Torrealba, y desde hoy también es tu casa."},
                 {Brezo, "Sube la escalinata y entra en el Gran Salón. El Farol quiere conocerte."}},
                [this] {
                    setStage(Stage::ToHall);
                    announce("Misión", "Conoce al Farol", flame);
                });
            break;
        case Stage::ToHall:
        case Stage::Farol:
            say({{TheFarol, "Mmm... Acércate, que te alumbre bien. " + me + ", ¿eh?"},
                 {TheFarol, "Te haré cuatro preguntas y te propondré una casa. Pero la última palabra es tuya."}},
                [this] {
                    question = 0;
                    votes = {};
                    show(Page::Quiz);
                });
            break;
        case Stage::Wand:
            say({{Sauce, "¡Pasa, pasa! No toques nada. Bueno, toca eso. ¡Eso no!"},
                 {Sauce, "Las varitas eligen a su dueño, pero son muy vergonzosas. Tendrás que dar tú el primer paso."},
                 {Sauce, "Tengo tres que te miran fijamente. ¿Con cuál te quedas?"}},
                [this] { show(Page::Wands); });
            break;
        case Stage::ToClass:
        case Stage::Lesson:
            say({{Candil, "¡Pasa, " + me + ", pasa! Cuidado con la alfombra, que hoy está sensible."},
                 {Candil, "Un hechizo es un dibujo en el aire. Se sigue con el dedo, de una vez y sin prisa."},
                 {Candil, "Empecemos por un arco."}},
                [this] { openTrace(0, Why::Lesson); });
            break;
        case Stage::Report:
            say({{Brezo, "¡Mira qué patio, " + me + "! Hacía años que no brillaba así."},
                 {Brezo, "Treinta puntos para tu casa. Y un secreto: el castillo entero lleva tiempo apagándose. Ya hablaremos."},
                 {Brezo, "Tu sala común está en el vestíbulo, subiendo la primera escalera. ¡A dormir!"}},
                [this] {
                    setStage(Stage::Rest);
                    earn(30, "");
                    announce("¡Primeros días superados!", "Busca tu sala común en el vestíbulo", gold, 6);
                    fireworks = 12;
                    sound(Sound::Fanfare);
                });
            break;
        case Stage::Bell:
        case Stage::Potion:
            say({{Zarza, "Soy la profesora Zarza. Regla uno: no se bebe nada. Regla dos: tampoco se huele."},
                 {Zarza, "Regla tres: si algo hace «blup», se saluda. Hoy, la poción Luciérnaga."},
                 {Zarza, "Tres ingredientes en orden, remover sin salpicar y parar en el color justo."}},
                [this] { openBrew(0); });
            break;
        case Stage::Broom:
            say({{Rayo, "¡Soy la capitana Rayo! Entreno, arbitro y vendo las palomitas."},
                 {Rayo, "Sube a la escoba. Se conduce como se camina, y con las flechas subes y bajas."},
                 {Rayo, "Seis aros, sin prisa. Si te caes, el suelo hoy está blandito. Lo he probado."}},
                [this] { startRings(true); });
            break;
        case Stage::Rings:
            say({{Rayo, "Doce aros: el estadio, la muralla, el patio, el lago y vuelta por el bosque."}, {Rayo, "Sigue la flecha dorada. ¡Y saluda a las gaviotas, que son muy suyas!"}},
                [this] { startRings(false); });
            break;
        case Stage::Shots:
            say({{Rayo, "Yo me pongo de portera y tú me metes cinco."}, {Rayo, "Coge la bola, acércate a los aros y dispara. De cerca es mucho más difícil pararla."}},
                [this] { startShots(); });
            break;
        case Stage::Match1:
        case Stage::Match2:
        case Stage::Match3:
            say({{Rayo, s == Stage::Match1 ? "Cuatro contra cuatro, tres minutos. Cada aro, diez puntos; la chispa dorada, treinta." :
                            s == Stage::Match2 ? "La semifinal. Estos vuelan más deprisa, pero se ríen con cualquier cosa." :
                                                 "La final. Mira qué gradas. Hasta el lago ha venido a mirar."},
                 {Rayo, "Si te rodean, pasa. Si estás cerca, tira. ¿Hay ganas?"}},
                [this] { startMatch(); });
            break;
        case Stage::Dance:
            say({{Iria, "¡" + me + "! ¡Menuda nevada! El baile está a punto de empezar."}, {Iria, "Es fácil: pisa cada flecha cuando llegue a su círculo. Si te equivocas, pon cara de artista."}},
                [this] { openDance(false); });
            break;
        case Stage::Lift:
            say({{Candil, "Cuéntame... ¿una página que susurra y habla de un corazón? Entonces era verdad."},
                 {Candil, "Para llegar al pasadizo te hará falta Pluma, el hechizo de levitar. Una espiral, de fuera hacia dentro."},
                 {Candil, "Con cariño, que la última vez levité a un inspector."}},
                [this] { openTrace(liftShape, Why::LearnLift); });
            break;
        case Stage::Beasts:
            if (save.progress & 0x200) {
                say({{Roble, "Están en el cercado del claro, al sur de la cabaña. Despacito y sin correr."}});
                break;
            }
            say({{Roble, "¡Buenas! Con el deshielo han vuelto mis pequeños: una pelusa, un zorrillo de musgo y un erizo de cristal."},
                 {Roble, "Tienen hambre y vergüenza, a partes iguales. Acércate despacio: si corres, se asustan."},
                 {Roble, "Están en el cercado del claro. Yo os miro desde aquí, que me hacen cosquillas."}},
                [this] {
                    save.progress |= 0x200;
                    announce("Misión", "Da de comer a las tres criaturas", 0x9dffb8);
                });
            break;
        case Stage::Forest:
            say({{Candil, "¡Has venido! Los fuegos fatuos solo se dejan ver con la varita encendida."}});
            break;
        case Stage::Shield:
            say({{Candil, "¡Chsss! El Árbol Anciano guarda el último fragmento. Pero hay sombras traviesas rondando."},
                 {Candil, "No son malas: solo hacen ¡buuu! Aun así, aprende Escudo. Sigue el borde, de una sola vez."}},
                [this] { openTrace(shieldShape, Why::LearnShield); });
            break;
        case Stage::ExamSpells:
            say({{Candil, "Examen final de Encantamientos. Respira. Yo también estoy nervioso, y soy el que pregunta."}, {Candil, "Cuatro hechizos: Candela, Pluma, Llave y Escudo. ¡Adelante!"}},
                [this] { openTrace(starShape, Why::Exam, 0); });
            break;
        case Stage::ExamPotion:
            say({{Zarza, "Poción de Nube. Si sale bien, flota. Si sale mal, también, pero gritando."}}, [this] { openBrew(2); });
            break;
        case Stage::ExamBroom:
            say({{Rayo, "Examen de vuelo: los doce aros de siempre. El tiempo da igual; la sonrisa, no."}}, [this] { startRings(false); });
            break;
        case Stage::Guardian:
            say({{Guardian, "¿QUIÉN DESPIERTA AL GUARDIÁN? ESTABA SOÑANDO CON SER UNA MONTAÑA."},
                 {Nobody, "Los tres fragmentos brillan en tu bolsillo. El corazón del castillo late despacio, casi apagado."},
                 {Guardian, "SOLO QUIEN DOMINE LOS CUATRO HECHIZOS PUEDE ENCENDERLO. DEMUÉSTRALO, " + me + ". CON CUIDADO, QUE SOY DE COSQUILLAS."}},
                [this] { openTrace(starShape, Why::Duel, 0, 16); });
            break;
        case Stage::Cup: {
            int best = 0;
            for (int i = 1; i < houseCount; i++)
                if (save.points[i] > save.points[best])
                    best = i;
            const int mine = std::max(0, save.who.look.house);
            const bool won = best == mine || save.points[best] == save.points[mine];
            say({{Brezo, "¡Silencio, por favor! También los retratos. Gracias, doña Urraca."},
                 {Brezo, "Este año hemos tenido duendes, sombras y un guardián con cosquillas. Y a alguien que no se rindió: " + me + "."},
                 {Brezo, string("Y la Copa de las Casas es para... ¡la casa del ") + houses[won ? mine : best].name + ", con " + std::to_string(save.points[won ? mine : best]) + " puntos!"},
                 {Guardian, "YO TAMBIÉN APLAUDO. PERDÓN POR EL TECHO."},
                 {Brezo, won ? "¡Que vuelen los sombreros!" : "Y para tu casa, el aplauso más largo: sin ti, hoy estaríamos a oscuras."}},
                [this] { ending(); });
            break;
        }
        default:
            return false;
    }
    return true;
}
void Game::ending() {
    setStage(Stage::End);
    earn(25, "");
    fireworks = 10;
    sound(Sound::Fanfare);
    for (int i = 0; i < houseCount; i++)
        spawn(p + V3{i * 1.4f - 2, 3, -2}, 40, houses[i].light, 6, .16f);
    show(Page::Ending);
}
void Game::useThing(const Spot& s) {
    const Stage now = save.stage;
    switch (s.kind) {
        case Kind::Bed:
            if (now == Stage::Rest)
                say({{Nobody, "La cama ronronea. Es normal: antes fue un gato muy grande."}},
                    [this] { nextDay(Stage::Bell, "Octubre", Place::Common, {-4, 0, 2.6f}, PI * .5f); });
            else
                say({{Nobody, "Una siesta de un minuto. Has soñado que eras una croqueta."}});
            break;
        case Kind::Wardrobe:
            parent = Page::Play;
            show(Page::Wardrobe);
            break;
        case Kind::Frame: {
            if (now != Stage::End) {
                say({{Nobody, "Un cuadro con las cuatro casas merendando juntas. Alguien ha dibujado un bigote al Búho."}});
                break;
            }
            guest = (std::max(0, world.when.house) + 1) % houseCount;
            if (guest == save.who.look.house)
                guest = -1;
            const int to = guest < 0 ? save.who.look.house : guest;
            go(Place::Common, {5, 0, 5.6f}, 0, string("Sala del ") + houses[to].name);
            sound(Sound::Door);
            break;
        }
        case Kind::Pixie: {
            const int id = s.id;
            for (size_t i = 0; i < critters.size(); i++)
                if (critters[i].id == id) {
                    spawn(critters[i].p + Y * .5f, 34, spark, 4, .11f);
                    critters.erase(critters.begin() + long(i));
                    break;
                }
            for (size_t i = 0; i < world.spots.size(); i++)
                if (world.spots[i].kind == Kind::Pixie && world.spots[i].id == id) {
                    world.spots.erase(world.spots.begin() + long(i));
                    for (auto& c : critters)
                        if (c.spot > int(i))
                            c.spot--;
                    break;
                }
            save.progress |= 1u << id;
            sound(Sound::Card);
            const int n = __builtin_popcount(save.progress & 63);
            static const char* const last[] = {"«¡Trampa! ¡Estaba leyendo!»", "«¡Yo solo ordenaba por sabor!»", "«¡Achís! Alergia al polvo»",
                                               "«¡Me rindo! ¿Hay merienda?»", "«¡Este libro sabía a fresa!»", "«¡Otra vez, otra vez!»"};
            announce("Duende atrapado: " + std::to_string(n) + " de 6", last[id % 6], spark);
            if (n == pixieCount) {
                earn(15, "");
                say({{Tomo, "¡Silencio! Digo... ¡gracias! Se habían comido la letra eñe de tres novelas."},
                     {Tomo, "Uno llevaba esto escondido: al fondo, el libro del atril se ha puesto a susurrar. Lleva cien años callado."}},
                    [this] {
                        setStage(Stage::Book);
                        announce("Misión", "Lee el libro que susurra", 0xc79cff);
                    });
            }
            remember();
            break;
        }
        case Kind::Book:
            if (now == Stage::Book)
                say({{Nobody, "Las páginas se pasan solas. El libro carraspea."},
                     {Nobody, "«Torrealba tiene un corazón de luz. Cuando se duerme, el castillo se apaga.»"},
                     {Nobody, "«Tres fragmentos lo despiertan: uno lo guardo yo, otro está tras la luna, otro bajo el Árbol Anciano.»"},
                     {Nobody, "Entre las páginas brilla el primer fragmento. Y un dibujo: el hechizo Llave."}},
                    [this] { openTrace(keyShape, Why::LearnKey); });
            else
                say({{Nobody, past(Stage::Book) ? "«Chsss. Estoy leyendo», dice el libro." : "Un libro enorme, cerrado con siete hebillas y un lazo."}});
            break;
        case Kind::Block:
            if (liftedMask >> s.id & 1)
                break;
            if (past(Stage::Lift))
                openTrace(liftShape, Why::Block, s.id);
            else
                say({{Nobody, "Un bloque de piedra. Pesa como un lunes."}});
            break;
        case Kind::Chest:
            if (now == Stage::Chest) {
                chestOpen = .01f;
                sound(Sound::Light);
                spawn(s.p + Y, 60, gold, 5, .13f);
                say({{Nobody, "¡El segundo fragmento! Y una nota: «Vale por una galleta. Caducó hace trescientos años»."},
                     {Nobody, "El fragmento está tibio. A lo lejos, en la torre, algo muy grande se da la vuelta y sigue roncando."}},
                    [this] {
                        earn(20, "Segundo fragmento");
                        nextDay(Stage::Beasts, "Marzo", Place::Courtyard, {-14, 0, 104}, PI * 1.5f);
                    });
            } else
                say({{Nobody, "Vacío. Bueno, queda la galleta. Mejor no."}});
            break;
        case Kind::Beast: {
            const int id = s.id;
            if (save.progress >> id & 1) {
                say({{Nobody, id == 0 ? "La pelusa eructa purpurina y se queda tan ancha." : id == 1 ? "El zorrillo te ofrece media lombriz. Es un gran honor." : "El erizo tintinea de felicidad. Suena a cuchara en vaso."}});
                break;
            }
            save.progress |= 1u << id;
            for (auto& c : critters)
                if (c.id == id && c.kind == Kind::Beast)
                    spawn(c.p + Y * 1.2f, 30, 0xff93d8, 3, .13f, -.5f);
            sound(Sound::Good);
            const int n = __builtin_popcount(save.progress & 7);
            announce("Criatura contenta: " + std::to_string(n) + " de 3", id == 0 ? "La pelusa se ha comido también la servilleta" : id == 1 ? "El zorrillo guarda la mitad para luego" : "El erizo te ha dado un beso. Con cuidado", 0x9dffb8, 4);
            if (n == beastCount) {
                earn(15, "");
                say({{Roble, "¡Las tres! A mí el erizo tardó un año en dejarme pasar."}, {Roble, "Pilar te busca: el invernadero ha florecido y las plantas quieren coro."}},
                    [this] {
                        setStage(Stage::Plants);
                        announce("Misión", "Visita el invernadero del patio", 0x9dffb8);
                    });
            }
            remember();
            break;
        }
        case Kind::Plants:
            say({{Pilar, since(Stage::Plants) ? "Ellas cantan y tú repites. Toca las macetas en el mismo orden." : ""}}, [this] { openSimon(false); });
            break;
        case Kind::Scope: {
            static const char* const views[] = {"Se ve la luna. En la luna, alguien con un telescopio te saluda.", "Un cometa con forma de calcetín. Bruno dirá que es suyo.",
                                                "Tres estrellas forman una tarta. Iria ya se ha comido la cuarta."};
            say({{Nobody, views[rng.pick(3)]}});
            break;
        }
        case Kind::Board:
            parent = Page::Play;
            show(Page::Board);
            break;
        case Kind::Dare:
            askDare(s.id);
            break;
        case Kind::Shelf:
            takePart(s.id);
            break;
        case Kind::Cauldron:
            usePot();
            break;
        case Kind::Cart:
            buy(s.id);
            break;
        case Kind::Berry:
            takeBerry(s.id);
            break;
        case Kind::Trick:
            petSchool();
            break;
        case Kind::Slot:
            parent = Page::Play;
            decorSlot = s.id;
            decorTry = save.decor[size_t(s.id)];
            show(Page::Decor);
            break;
        case Kind::Trophies:
            readTrophies();
            break;
        case Kind::League:
            askLeague();
            break;
        case Kind::Duel:
            askDuel();
            break;
        case Kind::Pet:
            petTouch();
            break;
        case Kind::Mail:
            if (since(Stage::ToClass))
                openLetter();
            else
                say({{Nobody, "Una percha vacía y un buzón. Huele a pluma y a sello."}});
            break;
        default:
            break;
    }
}
void Game::smallTalk(int who) {
    const Stage s = save.stage;
    const int n = rng.pick(3);
    auto pick = [&](const char* a, const char* b, const char* c) { say({{who, n == 0 ? a : n == 1 ? b : c}}); };
    const bool dark = s == Stage::Torches, winter = world.when.season == Winter;
    if (potionLeft > 0) {
        say({{who, potions[potion].remark}});
        return;
    }
    if (gossip(who))
        return;
    switch (who) {
        case Canela:
            pick("Todo lo que ves cabe en un calcetín. No preguntes cuál.", "Acércate a lo que te guste. Mirar es gratis; suspirar, también.", "Cada día traigo cosas distintas. El carrito decide y yo empujo.");
            break;
        case Brezo:
            if (s == Stage::ToHall)
                say({{Brezo, "La puerta grande, en lo alto de la escalinata. No muerde. Ya no."}});
            else if (s == Stage::Farol)
                say({{Brezo, "Responde lo que sientas. Con el Farol no hay respuestas malas."}});
            else if (s == Stage::Banquet)
                say({{Brezo, "Busca los colores de tu casa y siéntate. ¡La sopa se enfría sola!"}});
            else
                pick("Hay cuarenta cromos escondidos en Torrealba. Yo solo encontré treinta y nueve.", "Si te pierdes, mira la flecha dorada. Yo la uso para volver a mi despacho.",
                     "Un año intenté dirigir el colegio desde un globo. Precioso. Nadie me oía.");
            break;
        case Candil:
            if (s == Stage::Torches)
                say({{Candil, "Acércate a un farol apagado y dibuja la estrella. ¡Los cinco están en el patio!"}});
            else if (save.light)
                say({{Candil, "¿Quieres repasar la estrella? La práctica alumbra."}}, [this] { openTrace(starShape, Why::Practice); });
            else
                say({{Candil, "¡Achís! Perdón. Alergia a la purpurina."}});
            break;
        case TheFarol:
            if (save.who.look.house >= 0)
                say({{TheFarol, string("¿Qué tal en la casa del ") + houses[save.who.look.house].name + "? Yo nunca me equivoco. Casi."}});
            break;
        case Nora:
            if (dark)
                say({{Nora, "¡Qué oscuro! He leído que hay un farol junto a los bancos del jardín y otro en la terraza."}});
            else if (!since(Stage::Banquet))
                say({{Nora, "Me he leído el reglamento entero. Está prohibido planchar gatos."}});
            else
                pick("Si buscas cromos, mira detrás de las cosas grandes. Funciona siempre.", "Dicen que hay seis cromos que solo se alcanzan volando.", "He contado los escalones: son los mismos que ayer. Sospechoso.");
            break;
        case Leo:
            if (dark)
                say({{Leo, "No tengo miedo a la oscuridad. Es que me gusta andar deprisa."}});
            else
                pick("Dicen que ese seto con forma de caracol esconde algo dentro.", "¿Has probado los retos del castillo? Yo tengo la medalla de «casi».", winter ? "He hecho un muñeco de nieve. Me ha pedido una bufanda." : "He visto algo brillar en el embarcadero.");
            break;
        case Iria:
            if (!since(Stage::Banquet))
                say({{Iria, "¿Vas a hablar con el Farol? Tranquilidad: solo pregunta y luego eliges tú."}});
            else
                pick("¿Te has fijado en el techo? Las estrellas dibujan las cuatro casas.", "La sopa de hoy es de letras. La mía ponía «ayuda».", "En el estadio, desde lo más alto, se ve el mar.");
            break;
        case Bruno:
            pick("¡Este año entro en el equipo de escobalón! Bueno, en cuanto aprenda a frenar.", "Para ganar un partido hay que tirar de cerca. Me lo ha dicho mi escoba.", "Le he puesto nombre a mi escoba: Señor Barrido.");
            break;
        case Pilar:
            if (since(Stage::Plants))
                pick("Si les cantas, crecen. Si les cantas mal, crecen por no oírte.", "La violeta es muy dramática. No le digas que te lo he dicho.", "¡Cuidado con esa! Muerde. Con cariño, pero muerde.");
            else
                say({{Pilar, "El invernadero abre en primavera. Las plantas aún están eligiendo maceta."}});
            break;
        case Zarza:
            say({{Zarza, "¿Practicamos la Luciérnaga? Hoy no ha explotado nada y me aburro."}}, [this] { openBrew(rng.pick(3)); });
            break;
        case Rayo:
            if (past(Stage::Match1))
                askLeague();
            else if (past(Stage::Broom))
                say({{Rayo, "¡Vuela por ahí! La escoba se cansa menos que tú."}});
            else
                say({{Rayo, "Las escobas se estrenan en noviembre. Hasta entonces, ¡a mirar con envidia!"}});
            break;
        case Tomo:
            if (s == Stage::Pixies)
                say({{Tomo, "¡Seis duendes! Espera a que se paren a reírse y entonces, ¡zas!"}});
            else
                pick("Chsss. Los diccionarios están durmiendo.", "Si un libro te muerde, no tires: hazle cosquillas en el lomo.", "Ese pasillo lleva a Poesía. A veces no vuelve nadie. Es que gusta mucho.");
            break;
        case Roble:
            pick("No le tengo miedo a nada. Excepto a las mariposas. Y a los domingos.", "El Árbol Anciano habla una vez al siglo. La última dijo «hola».", "Si ves setas que brillan, no las lamas. Pregúntame cómo lo sé.");
            break;
        case Sauce:
            pick("Una varita se limpia con un paño y dos piropos.", "Hoy las escaleras están de buen humor. Aprovecha.", "Las escaleras paran cuatro segundos. Lo justo para arrepentirse.");
            break;
        case Guardian:
            pick("EL CORAZÓN LATE FUERTE. YO TAMBIÉN. BUENO, YO HAGO «CRAC».", "TENGO UNA MARGARITA EN LA CABEZA. SE LLAMA ROSA.", "DESDE AQUÍ VEO TODO. BRUNO HA PERDIDO OTRO CALCETÍN.");
            break;
        case Ghost:
            pick("Ya no tengo hipo. Ahora me aburro un poco.", "Atravieso paredes, pero sigo tropezando con las alfombras.", "Chsss, que Tomo cree que soy una corriente de aire.");
            break;
        default:
            pick("Ponte derecho, que te están pintando.", "En mis tiempos las escaleras se estaban quietas. ¡Qué aburrimiento!", "¿Has visto mi marco? Es de oro. Bueno, dorado. Bueno, amarillo.");
    }
}
} // namespace magos
