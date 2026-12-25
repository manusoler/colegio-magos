#pragma once
#include "guardado.h"
#include <functional>
#include "mundo.h"
namespace magos {
enum class Page { Home, Create, Name, Play, Quiz, Houses, Trace, Pause, Album, Options, Confirm,
                  Wands, Brew, Dance, Simon, Jokes, Diary, Board, Letter, Decor, Wardrobe, Ending, Result };
enum class Act {
    None,
    Continue,
    New,
    Accept,
    Back,
    Options,
    Pause,
    Resume,
    Home,
    Album,
    Music,
    Sound,
    Invert,
    Turn,
    Skin,
    Hair,
    Tone,
    Extra,
    Rename,
    Letter,
    Erase,
    Begin,
    Answer,
    PickHouse,
    Jump,
    Use,
    Spell,
    Next,
    Move,
    Look,
    Draw,
    Unstick,
    Ride,
    Dive,
    Wand,
    Ingredient,
    StopColor,
    Pad,
    Joke,
    Diary,
    Follow,
    Dare,
    Cape,
    Hat,
    Broom,
    Pet,
    Page,
    Guide,
    Style,
    PlaceDecor
};
enum class Sound : uint8_t { Click, Step, Jump, Land, Door, Talk, Spark, Good, Bad, Card, Fanfare, Bell, Light, Join, Boom, Note, Whistle, Bubble, Hiccup };
// Mismo orden que en Colegio.java.
enum class Key { Left, Right, Up, Down, Accept, Cancel, Jump, Spell, Look, Use, Pause, Main, Count };
struct Event {
    Sound sound;
    float power = 1;
    int pitch = 0;
};
struct Finger {
    int id = -1;
    Act which = Act::None;
    int arg = 0;
    V pos, origin;
};
struct Button {
    Act act;
    int arg;
    V p, half;
    bool contains(V q, float edge = 0) const {
        return fabsf(q.x - p.x) <= half.x + edge && fabsf(q.z - p.z) <= half.z + edge;
    }
};
struct Particle {
    V3 p, v;
    Color c;
    float life, total, size, fall;
};
struct Line {
    int who;
    string text;
};
struct Npc {
    int who = 0;
    V3 p;
    float yaw = 0, home = 0, phase = 0, run = 0, wave = 0, rest = 0;
    V walk{};
    V3 from;
    bool back = false;
};
// Pociones: seis ingredientes y tres por receta, en orden.
struct Recipe {
    const char* name;
    int parts[3];
    int color;
};
inline constexpr auto& ingredientNames = brewShelfNames;
constexpr Color brewTones[] = {0xff7a6b, 0xffb648, 0xffe15a, 0x7dffb0, 0x6fd8ff, 0xc79cff};
constexpr const char* brewNames[] = {"rojo", "naranja", "amarillo", "verde", "azul", "violeta"};
constexpr Recipe recipes[] = {{"Poción Luciérnaga", {0, 1, 2}, 2}, {"Poción Burbuja", {4, 3, 1}, 4}, {"Poción de Nube", {5, 2, 4}, 5}, {"Crecepelo exprés", {3, 5, 0}, 3}};
Look lookOf(int who);
constexpr V3 boatStart{-162, lakeLevel, 188};
// Hechizos: líneas en un cuadrado de -1 a 1 que se siguen con el dedo.
constexpr int shapeCount = 6, starShape = 2, liftShape = 3, keyShape = 4, shieldShape = 5;
vector<V> spellShape(int shape);
// Para qué se dibuja: decide qué pasa al terminar.
enum class Why { Lesson, Practice, Torch, LearnLift, LearnKey, LearnShield, Block, Lock, Shadow, Exam, Duel, Boo, Sprint, Trick, Club };
struct Trace {
    int shape = 0;
    Why why = Why::Lesson;
    int arg = 0;                  // Farol, bloque o número de asalto.
    float limit = 0, clock = 0;   // Con límite, el contrario ataca al agotarse.
    int misses = 0;
    vector<V> path;
    float done = 0;  // Puntos ya recorridos.
    bool drawing = false;
    float shake = 0, won = 0;
    string word;
    vector<V> trail;
};
// La tabla del curso: una fila por paso, en el orden en que se juegan.
struct Step {
    Stage stage;
    int mission; // Índice de la misión, de 0 a 23.
    const char* objective;
    Place place;
    Kind kind;
    int id;
    float dusk;
    int season;
};
extern const Step steps_[];
constexpr int missionCount = 24, chapterCount = 6;
extern const char* const missionNames[missionCount];
extern const char* const chapterNames[chapterCount];
// Encargos: los piden los personajes y se hacen cuando se quiera.
enum class SideKind { Collect, Deliver, Jokes, Boo, Frogs, Brew, Dance };
struct Side {
    const char *title, *hint, *prize;
    int giver;
    Stage from;
    SideKind kind;
    Place place;
    int count, item, points;
};
extern const Side sides[Save::sideCount];
// Retos del tablón, con sus tres medallas.
struct Dare {
    const char *title, *hint;
    Stage from;
    float marks[3];  // Bronce, plata y oro.
    bool less;       // Gana quien tarda menos.
};
extern const Dare dares[Save::dareCount];
// Pociones libres: nombre, lo que se nota y lo que dicen los demás.
struct Potion {
    const char *name, *text, *remark;
};
extern const Potion potions[Save::potionCount];
// Tareas de la carta diaria. Los valores se guardan: las nuevas, al final.
enum class TaskKind : uint8_t { Potion, Laugh, Talk, Jump, Medal, Rings, Goals, Hide, Places, Song, Dance, Feathers, Pet, Duel, League };
struct Task {
    const char* text;
    int count;
    Stage from;
    int guide;
};
constexpr int taskKinds = 15, goodCount = 12;
constexpr int leagueRounds = 6, duelRanks = 6;
extern const char* const slotNames[decorSlots];
extern const char* const decorNames[decorSlots][decorKinds];
extern const Task tasks[taskKinds];
struct Good {
    Act what;
    int id, price;
};
extern const Good goods[goodCount];
struct Item {
    V3 p, home;
    float phase = 0, rest = 0;
    bool hop = false;
    int kind = 0, side = 0, n = 0;
    V to{};
};
struct Critter {
    Kind kind;
    int id, spot;
    V3 p, home;
    float yaw = 0, rest = 0, run = 0, phase = 0, fright = 0;
    V to{};
};
enum class Ride { None, Boat, Broom };
enum class Sport { None, Rings, Shots, Match };
struct Flyer {
    int team, role;
    V3 p, v;
    float yaw = 0, bank = 0, hold = 0, cool = 0;
    Look look;
};
struct Flight {
    Sport sport = Sport::None;
    bool dare = false, friendly = false;
    int league = -1; // Casa rival en un partido de liga.
    // Aros.
    vector<Entry> rings;
    int ring = 0;
    float clock = 0, wait = 0;
    // Partido.
    vector<Flyer> crew; // El primero es quien juega.
    V3 ball, speed;
    int holder = -1, shooter = -1, hoopIndex = 1;
    bool shot = false;
    float flight = 0, left = 0, steal = 0, cheer = 0;
    int score[2] = {0, 0};
    bool spark = false;
    V3 sparkAt;
    float sparkLeft = 0;
    int sparks = 0;
};
struct Brew {
    int recipe = 0, step = 0, picked = 0, misses = 0; // Pasos: ingredientes, remover y color.
    float stir = 0, angle = 0, needle = 0, done = 0, clock = 0, shake = 0;
    bool touching = false, dare = false;
    uint32_t used = 0;
};
struct Dance {
    float clock = 0;
    int next = 0, hits = 0, count = 0;
    array<uint8_t, 64> state{};
    array<float, 4> flash{};
    string word;
    float wordTime = 0;
    bool dare = false, golem = false;
};
struct Simon {
    vector<int> tune;
    int round = 0, rounds = 3, at = 0, misses = 0;
    float clock = 0, wait = 0;
    bool listening = false, frogs = false, dare = false;
    array<float, 4> flash{};
    float done = 0;
};
struct Game {
    Save save;
    World world;
    Screen screen;
    Camera camera;
    Mesh mobile, shadows, glows;
    Canvas ui;
    Page page = Page::Home, parent = Page::Home;
    vector<Button> buttons;
    array<Finger, 10> fingers{};
    array<bool, int(Key::Count)> keys{};
    vector<Event> sounds;
    bool dirty = false, reload = false, unreadable = false;
    int focus = -1; // Botón señalado con teclado o mando.

    // Alumno.
    V3 p{0, 0, 50};
    float vy = 0, yaw = 0, phase = 0, run = 0, air = 0, cast = 0, sitting = 0;
    bool grounded = true, wandLight = false;
    float camYaw = 0, camTilt = .28f, camDist = 5.4f, camHold = 0, stuck = 0;
    V3 camAim{};
    // Escena.
    float time = 0, pageTime = 0, dusk = .5f, fade = 0, saveClock = 0;
    struct Travel {
        bool on = false, dark = false;
        Place place = Place::Courtyard;
        V3 p;
        float yaw = 0;
        string title;
        Stage next = Stage::Count; // Etapa que empieza al llegar.
    } travel;
    vector<Npc> npcs;
    vector<Particle> particles;
    Random rng{77123};
    int target = -1; // Índice en world.spots de lo que se puede usar.
    // Diálogo.
    vector<Line> talk;
    size_t talkAt = 0;
    float talkTime = 0;
    std::function<void()> after;
    // Avisos.
    string notice, notice2;
    Color noticeColor = gold;
    float noticeTime = 0, title = 0;
    string titleText;
    int gained = 0;
    float gainTime = 0;
    // Preguntas del Farol.
    int question = 0, proposal = 0, chosen = 0;
    array<int, houseCount> votes{};
    Trace trace;
    int typed = -1; // Cromo abierto en el álbum.
    int sheet = 0;  // Hoja del diario, el álbum o el tablón.
    Student previous;
    float fireworks = 0;
    // Curso completo.
    Ride ride = Ride::None;
    V3 vel{}, safe{0, 0, 24}; // Último sitio firme bajo la escoba.
    float bank = 0;
    Flight flight;
    Brew brew;
    Dance dance;
    Simon simon;
    vector<Critter> critters;
    vector<Item> items;
    int wisp = 0;                       // Fuegos fatuos del bosque.
    array<float, blockCount> lifted{};  // De 0 a 1 según suben los bloques.
    int liftedMask = 0;
    float bell = 0;                     // Segundos hasta la campana de Pociones.
    float chestOpen = 0;
    int joke = 0, laughs = 0;
    float dye = 0;                      // Pelo de colores por la poción crecepelo.
    int sprint = 0;
    float sprintClock = 0;
    int guest = -1;                     // Casa cuya sala se visita.
    V3 petAt{};
    float petYaw = 0, petRun = 0;
    // Día a día (dia.cpp).
    int today = calendar();
    bool fixedDay = false;      // Las pruebas eligen el día.
    vector<int> carried, pot;   // Ingredientes en la mano y en el caldero viejo.
    float potBoil = 0, potionLeft = 0, potionTime = 100, hiccup = 0;
    int potion = 0;
    uint32_t laughed = 0;       // Quién se ha reído ya con esta poción.
    // Afición (aficion.cpp).
    float petIdle = 0, petBusy = 0, petRest = 0, petTrickTime = 0, sniff = 0, sniffWait = 5;
    int petTrick = -1;
    bool petGo = false;
    V sniffDir{};
    int decorSlot = 0, decorTry = 0;
    array<int, 2> club{};
    int clubHelp = 0, duelFx = -1;
    float owlDown = 0, coinTime = 0;
    int coinGain = 0;
    // Resultado de un reto.
    string resultTitle, resultText;
    int resultMedal = 0;

    void init(const vector<uint8_t>& state);
    bool initGraphics(Render& r);
    void frame(Render& r);
    void step(float dt);
    void resize(Screen s);
    void touch(int action, int id, float x, float y);
    void key(Key k, bool down);
    bool back();
    void pause();
    void sound(Sound s, float power = 1, int pitch = 0) {
        if (sounds.size() < 32)
            sounds.push_back({s, power, pitch});
    }
    bool dialog() const { return talkAt < talk.size(); }
    bool control() const { return page == Page::Play && !dialog() && !travel.on; }
    bool active() const { return page != Page::Pause && page != Page::Options && page != Page::Album && page != Page::Confirm && page != Page::Diary && page != Page::Board && page != Page::Letter &&
               page != Page::Wardrobe && page != Page::Ending && page != Page::Result; }
    bool torchLit(int i) const { return save.torches >> i & 1; }

    // Curso (curso.cpp).
    void startCourse();
    void say(vector<Line> lines, std::function<void()> then = {});
    void nextLine();
    void setStage(Stage s);
    void use(const Spot& s);
    void chat(int who);
    void answer(int option);
    void join(int house);
    void earn(int points, const string& why);
    void lightTorch(int i);
    void openTrace(int shape, Why why, int arg = 0, float limit = 0);
    void traceStep(float dt);
    void traceTouch(V pos, bool down, bool up);
    void traceWon();
    void traceDone();
    // Trama (trama.cpp).
    int step_() const { return stepOf(save.stage); }
    bool since(Stage s) const { return step_() >= stepOf(s); }
    bool past(Stage s) const { return step_() > stepOf(s); }
    When moment() const;
    void nextDay(Stage next, const string& title, Place place, V3 to, float angle);
    const char* locked(Place to) const;
    bool story(int who);   // Diálogos que hacen avanzar la historia.
    void smallTalk(int who);
    void useThing(const Spot& s);
    void ending();
    // Encargos y retos (encargos.cpp).
    bool sideOpen(int i) const { return save.taken >> i & 1 && !(save.sided >> i & 1); }
    bool sideOffered(int i) const;
    bool sideTalk(int who);
    void sideStep(int i, int bit);
    void sideWon(int i);
    void sideItems();
    bool sideGoal(int i, V3& where) const;
    bool sideReady(int i) const;
    void startDare(int i);
    void dareDone(int i, float value);
    int stars() const;
    bool unlocked(Act what, int i) const;
    // Día a día (dia.cpp).
    static int calendar();
    bool lead(Place place, Kind kind, int id, V3& where) const;
    bool guideGoal(V3& where) const;
    bool errand(V3& where) const; // Lo que señala la flecha lila: una señal o un encargo.
    string guideText() const;
    void guideTo(int g);
    void coin(int n);
    bool letterWaiting() const;
    bool doing(TaskKind k) const;
    int taskDone(int i) const;
    void openLetter();
    void daily(TaskKind k, int bit = -1);
    void dailyItems();
    void dailyFound(const Item& it);
    static int mixIndex(int a, int b, int c);
    static array<int, 3> mixParts(int index);
    int potionsKnown() const;
    void takePart(int i);
    void usePot();
    void drink(int which, int mix = -1);
    void potionStep(float dt);
    bool under(int which) const { return potionLeft > 0 && potion == which; }
    int stock(int slot) const;
    string goodName(int g) const;
    bool sold(int g) const;
    void buy(int slot);
    bool gossip(int who);
    void askDare(int i);
    void dailyThings(float t, const std::function<void(V3, float, Color)>& glow, const std::function<void(V3, float)>& shadow);
    // Afición (aficion.cpp).
    struct Manner {
        float speed, resist, keeper, shoot, pass, miss;
    };
    bool knowsTrick(int k) const;
    float petSize() const;
    void petStep(float dt);
    void petTouch();
    bool berryReady(int i) const;
    void takeBerry(int i);
    void petSchool();
    void learnTrick(int k);
    bool ownsDecor(int slot, int kind) const;
    static int decorPrice(int kind);
    int decorShown(int slot) const;
    void placeDecor();
    void readTrophies();
    array<int, houseCount> table_() const;
    int leagueRival() const;
    void askLeague();
    float rivalSkill() const;
    Manner rivalManner() const;
    void leagueOver(int rival, int mine, int other);
    int duelRival() const;
    void askDuel();
    void nextSpell();
    void clubPoint(bool mine);
    void hobbyThings(float t, const std::function<void(V3, float, Color)>& glow, const std::function<void(V3, float)>& shadow);
    // Minijuegos (juegos.cpp).
    void openBrew(int recipe, bool dare = false);
    void brewStep(float dt);
    void brewTouch(V pos, bool down);
    void brewDone();
    void openDance(bool golem, bool dare = false);
    void danceStep(float dt);
    void dancePad(int lane);
    void danceDone();
    void openSimon(bool frogs, bool dare = false);
    void simonStep(float dt);
    void simonPad(int i);
    void simonDone();
    void creatures(float dt);
    static float danceTime(int i);
    static int danceLane(int i);
    static constexpr int danceNotes = 32;
    // Vuelo y barca (vuelo.cpp).
    void startRings(bool lesson, bool dare = false);
    void startShots(bool dare = false);
    void startMatch(bool friendly = false, int league = -1);
    void rideStep(float dt);
    void sportStep(float dt);
    void matchStep(float dt);
    void matchOver();
    void shoot(int who);
    void pass(int who);
    void stopSport();
    void mount(bool on);
    bool canRide() const { return past(Stage::Broom) && world.place == Place::Courtyard && ride != Ride::Boat; }
    float duskNow() const;
    string objective() const;
    // Lugar señalado por la misión en la zona actual.
    bool goal(V3& where) const;
    static const char* questionText(int q);
    static const char* answerText(int q, int a);
    static const char* cardName(int i);
    static const char* cardText(int i);
    static const char* jokeText(int i);
    static const char* punchText(int i, int option);
    static V tracePoint(V unit, const Screen& s);

    // Interno.
    void go(Place place, V3 to, float angle, const string& title, Stage next = Stage::Count);
    void arrived();
    // Páginas en las que la escena sigue viva detrás.
    bool scene() const {
        return page == Page::Play || page == Page::Trace || page == Page::Quiz || page == Page::Houses || page == Page::Wands || page == Page::Brew ||
               page == Page::Dance || page == Page::Simon || page == Page::Jokes;
    }
    void enter(Place place, V3 to, float angle);
    void rebuild(); // La misma zona, con lo que toca en la etapa nueva.
    void populate();
    void announce(const string& a, const string& b, Color c, float seconds = 3.2f);
    void show(Page next);
    void perform(Act a, int arg);
    void walkStep(float dt);
    void view(float dt);
    void people(float dt);
    void spawn(V3 at, int count, Color c, float speed, float size, float fall = 3);
    void draw(float eyeTime);
    void things(float t, const std::function<void(V3, float, Color)>& glow, const std::function<void(V3, float)>& shadow);
    void interface();
    void findTarget();
    void collect();
    void remember();
    V stick() const;
    bool down(Act a) const;
};
} // namespace magos
