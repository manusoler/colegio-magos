#pragma once
#include "vista.h"
#include "piezas.h"
namespace magos {
// Una unidad es un metro. X va al este, Y arriba y Z al sur. El frente local es -Z.
constexpr float bodyRadius = .36f, bodyHeight = 1.75f, stepHeight = .5f;
// El orden es parte del guardado. Patio, lago, bosque y estadio son una sola zona exterior.
enum class Place : int { Courtyard, Hall, Classroom, Lobby, Dungeon, Library, Common, Tower, Passage, Greenhouse, Room, Count };
constexpr const char* placeNames[] = {"Patio de Torrealba", "Gran Salón", "Aula de Encantamientos", "Vestíbulo de las Escaleras", "Aula de Pociones",
                                      "Biblioteca", "Sala común", "Torre de Astronomía", "Pasadizo secreto", "Invernadero", "Tu habitación"};
V3 wispPlace(int i); // Fuegos fatuos del bosque.
// La puerta por la que se va de un sitio a otro.
Place hop(Place from, Place to);
struct Entry {
    V3 p;
    float yaw;
};
extern const Entry entries[int(Place::Count)];
constexpr V3 arena{62, 0, 150};       // Centro del campo de escobalón.
constexpr V arenaHalf{21, 37};
constexpr float hoopRadius = 1.75f;
// Los aros de una portería: al norte marca el equipo propio.
inline V3 hoop(bool north, int i) {
    return arena + V3{(i - 1) * 5.4f, i == 1 ? 9.5f : 6.4f, north ? -arenaHalf.z : arenaHalf.z};
}
constexpr float lakeLevel = -1;
constexpr V3 dock{-82, lakeLevel, 104};

// Suelo elevado o rampa. Bajo él todo es macizo hasta «base».
struct Floor {
    V lo, hi;
    float y0 = 0, y1 = 0; // Alturas en lo.z y hi.z; iguales si es llano.
    float base = 0;
    bool over(V p) const { return p.x >= lo.x && p.x <= hi.x && p.z >= lo.z && p.z <= hi.z; }
    float height(V p) const { return mix(y0, y1, sat((p.z - lo.z) / (hi.z - lo.z))); }
};
struct Solid {
    V p, half;
    float lo = 0, hi = 3;
    bool round = false;
    // Los objetos pequeños no acercan la cámara.
    bool opaque = true;
    V push(V point, float r) const;
};
enum class Kind : int { Person, Door, Torch, Seat, Farol, Wands, Bed, Wardrobe, Frame, Pixie, Book, Block, Chest, Beast, Plants, Scope, Board,
                        Dare, Cauldron, Shelf, Cart, Mail, Berry, Trick, Slot, Trophies, League, Duel, Pet };
enum Who : int { Nobody, Brezo, Candil, Nora, Leo, Iria, Bruno, Pilar, TheFarol, Zarza, Rayo, Tomo, Roble, Sauce, Guardian, Ghost, Portrait, Canela, WhoCount };
constexpr const char* whoNames[] = {"", "Directora Brezo", "Profesor Candil", "Nora", "Leo", "Iria", "Bruno",
                                    "Pilar, la jardinera", "El Farol", "Profesora Zarza", "Capitana Rayo", "Don Tomo", "Roble, guardabosques",
                                    "Maese Sauce", "El Guardián", "Hipólito, fantasma", "Doña Urraca, retrato", "Canela, buhonera"};
constexpr int dareSpots = 6, cartSlots = 4;
struct DareSpot {
    Place place;
    V3 p;
    float yaw;
};
// Cada reto se juega donde está su objeto.
extern const DareSpot darePlaces[dareSpots];
constexpr V3 oldPot{4.4f, 0, 2.6f}, perch{-7.6f, 0, 17};
// Bayas para la mascota, escuela de trucos, marcador de la liga y tarima de duelos.
constexpr int berryCount = 3, decorSlots = 6, decorKinds = 4;
constexpr V3 berryPlaces[berryCount] = {{-7.8f, 0, 4.4f}, {0, 0, 1.6f}, {7.8f, 0, 4.4f}};
constexpr V3 petYard{-46, 0, 150}, leagueBoard{31.4f, 0, 130}, duelPlace{0, .3f, -7.2f}, shelfPlace{-4.62f, 0, .6f};
constexpr V3 decorPlaces[decorSlots] = {{-3.6f, 0, -2.6f}, {0, 0, -.4f}, {3.6f, 0, -2.9f}, {0, 0, -3.6f}, {4.2f, 0, 2.6f}, {-4.2f, 0, 3.4f}};
// El carrito cambia de sitio cada día.
V3 cartPlace(int day);
inline V3 cartSlot(int day, int slot) { return cartPlace(day) + V3{(slot - 1.5f) * 1.15f, 0, .55f}; }
struct Spot {
    Kind kind;
    V3 p;
    float yaw = 0, reach = 2.4f;
    int id = 0;              // Who, Place, índice del farol o casa de la mesa.
    V3 arrive{};             // Dónde se aparece al cruzar una puerta.
    float arriveYaw = 0;
    V walk{};                // Quien pasea va y vuelve hasta p + walk.
};
struct Glow {
    V3 p;
    float size;
    Color color;
    int torch = -1; // Solo brilla si el farol de la misión está encendido.
};
constexpr Color brewShelf[] = {0xffe15a, 0x7dffb0, 0xd8e0ff, 0xff7a6b, 0x6fd8ff, 0xc79cff};
constexpr const char* brewShelfNames[] = {"Estrella", "Hoja", "Luna", "Seta", "Cristal", "Pluma"};
constexpr int cardCount = 40, torchCount = 5, pixieCount = 6, beastCount = 3, blockCount = 3;
extern const V3 blockTops[blockCount];
struct CardSpot {
    Place place;
    V3 p;
    bool high = false; // Solo se alcanza volando.
};
extern const CardSpot cardSpots[cardCount];
// Escalera que se desliza entre dos descansillos y lleva consigo a quien la pisa.
struct Mover {
    int floor;
    float x0, x1, wait, phase;
    float x = 0;
};
struct When {
    int house = -1, season = Autumn, step = 0, day = 0;
};
struct World {
    Place place = Place::Courtyard;
    When when;
    vector<Mover> movers;
    Scene scene;
    vector<Floor> floors;
    vector<Solid> solids;
    vector<Spot> spots;
    vector<Glow> glows;
    vector<Lamp> lamps;
    vector<V3> floating; // Farolillos que flotan en el salón.
    V lo{}, hi{};        // Límites para el alumno.
    float ceiling = 1e6f;
    bool inside = false;
    void create(Place where, When now);
    // La escalera y el desplazamiento de este instante.
    void moveStairs(float time);
    // Se puede poner el pie aquí al bajar de la escoba.
    bool landable(V p) const;
    // Al volar se pasa por encima de muros y tejados.
    void separateAir(V3& p, float r) const;
    // Suelo bajo un punto al que se puede subir desde la altura y.
    float ground(V p, float y) const;
    // Separa un cuerpo de paredes, escalones altos y límites.
    void separate(V3& p, float r) const;
    // Fracción libre del segmento entre la cabeza y la cámara.
    float clear(V3 from, V3 to, float margin) const;
    bool free(V3 p, float r) const;
    const Spot* find(Kind k, int id) const;

    void floor(V a, V b, float y0, float y1, float base = 0) { floors.push_back({a, b, y0, y1, base}); }
    void wall(V a, V b, float lo, float hi, bool opaque = true) {
        solids.push_back({(a + b) * .5f, (b - a) * .5f, lo, hi, false, opaque});
    }
    void post(V p, float r, float lo, float hi, bool opaque = false) {
        solids.push_back({p, {r, r}, lo, hi, true, opaque});
    }

  private:
    // Rejilla de ocho metros: cada casilla guarda los obstáculos que quedan a menos de un metro.
    static constexpr float cellSize = 8;
    vector<vector<uint16_t>> cells;
    V corner{};
    int across = 0, down = 0;
    void index();
    const vector<uint16_t>& near(V p) const {
        static const vector<uint16_t> none;
        const int x = int(floorf((p.x - corner.x) / cellSize)), z = int(floorf((p.z - corner.z) / cellSize));
        return x < 0 || z < 0 || x >= across || z >= down ? none : cells[size_t(z * across + x)];
    }
    void courtyard();
    void grounds();
    void hall();
    void classroom();
    void lobby();
    void dungeon();
    void library();
    void common();
    void observatory();
    void passage();
    void greenhouse();
    void room_();
};
} // namespace magos
