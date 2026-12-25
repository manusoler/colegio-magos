#pragma once
#include "modelos.h"
namespace magos {
// Pasos del curso. Los valores son parte del guardado: los nuevos se añaden al final. El orden en
// que se juegan está en la tabla de misiones; para comparar se usa stepOf().
enum class Stage : uint8_t {
    Arrive, ToHall, Farol, Banquet, ToClass, Lesson, Torches, Report, Rest,
    Boat, Wand, Bell, Potion, Broom, Rings, Shots, Match1, Dance, Pixies, Book, Lift, Secret, Chest,
    Beasts, Plants, Forest, Shield, Match2, ExamSpells, ExamPotion, ExamBroom, Match3, Guardian, Cup, End, Count
};
int stepOf(Stage s);
struct Student {
    string name = "Alex";
    Look look{};
};
struct Save {
    static constexpr int nameMost = 12;
    bool started = false;
    Student who;
    Stage stage = Stage::Boat;
    array<int, houseCount> points{};
    uint64_t cards = 0;
    uint32_t torches = 0;
    uint32_t progress = 0; // Lo hecho en la etapa actual: duendes, criaturas...
    int wand = 0, help = 0, goals = 0, wins = 0, race = 0; // La carrera, en décimas de segundo.
    // Encargos fuera de la historia y retos del tablón.
    static constexpr int sideCount = 12, dareCount = 6;
    uint32_t taken = 0, sided = 0;
    array<uint8_t, sideCount> sideBits{};
    array<uint8_t, dareCount> medals{}; // 0 nada, 1 bronce, 2 plata y 3 oro.
    int pet = 0, follow = -1;           // Mascota, y encargo que señala la guía.
    // Día a día: monedas, carta de la lechuza, compras y pociones descubiertas.
    static constexpr int taskCount = 3, potionCount = 20, guideCount = 15;
    int coins = 0;
    uint32_t day = 0;                    // Día de la última carta abierta.
    int guide = -1;                      // Lugar que señala la guía, elegido en un cartel o en la carta.
    uint32_t paid = 0;                   // Tareas ya cobradas.
    array<uint8_t, taskCount> task{};
    array<uint32_t, taskCount> did{};
    uint32_t bought = 0;
    array<uint8_t, potionCount> mix{};   // Mezcla con la que salió cada poción, más uno.
    // Afición: liga, duelos, mascotas y habitación.
    int season = 0, round = 0, cups = 0, duel = 0, duelWins = 0, snacks = 0;
    array<uint8_t, houseCount> leaguePoints{};
    array<int16_t, houseCount> leagueDiff{};
    array<uint8_t, petCount> love{};
    uint16_t tricks = 0;                 // Tres por mascota.
    uint32_t berryDay = 0, berries = 0, owned = 0;
    array<uint8_t, 6> decor{};
    bool light = false; // Ya sabe el hechizo Candela.
    bool music = true, sound = true, invert = false;
    int turn = 1; // Velocidad de la cámara: 0, 1 o 2.
    int place = 0;
    V3 p{0, 0, 50};
    float yaw = 0;
    vector<uint8_t> pack() const;
    // Falso si los datos no son un guardado válido; entonces no cambia nada.
    bool unpack(const vector<uint8_t>& data);
};
} // namespace magos
