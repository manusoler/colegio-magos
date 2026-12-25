#include "juego.h"
namespace magos {
// Tablas del curso, de los encargos y de los retos.
const Step steps_[] = {
    {Stage::Boat, 1, "Lleva la barca hasta el embarcadero", Place::Courtyard, Kind::Person, -1, .55f, Autumn},
    {Stage::Arrive, 2, "Habla con la directora Brezo", Place::Courtyard, Kind::Person, Brezo, .5f, Autumn},
    {Stage::ToHall, 2, "Entra en el Gran Salón", Place::Hall, Kind::Farol, TheFarol, .5f, Autumn},
    {Stage::Farol, 2, "Habla con el Farol", Place::Hall, Kind::Farol, TheFarol, .5f, Autumn},
    {Stage::Banquet, 3, "Siéntate a la mesa de tu casa", Place::Hall, Kind::Seat, -1, .6f, Autumn},
    {Stage::Wand, 4, "Elige varita con Maese Sauce", Place::Lobby, Kind::Person, Sauce, .1f, Autumn},
    {Stage::ToClass, 5, "Sube al aula de Encantamientos", Place::Classroom, Kind::Person, Candil, .1f, Autumn},
    {Stage::Lesson, 5, "Habla con el profesor Candil", Place::Classroom, Kind::Person, Candil, .1f, Autumn},
    {Stage::Torches, 5, "Enciende los faroles", Place::Courtyard, Kind::Torch, -1, .86f, Autumn},
    {Stage::Report, 5, "Vuelve con la directora Brezo", Place::Courtyard, Kind::Person, Brezo, .86f, Autumn},
    {Stage::Rest, 5, "Descansa en tu sala común", Place::Common, Kind::Bed, 0, .9f, Autumn},
    {Stage::Bell, 6, "Llega a Pociones antes de la campana", Place::Dungeon, Kind::Person, Zarza, .12f, Autumn},
    {Stage::Potion, 7, "Prepara la poción con la profesora Zarza", Place::Dungeon, Kind::Person, Zarza, .2f, Autumn},
    {Stage::Broom, 8, "Busca a la capitana Rayo en el estadio", Place::Courtyard, Kind::Person, Rayo, .08f, Autumn},
    {Stage::Rings, 9, "Entreno de aros con la capitana Rayo", Place::Courtyard, Kind::Person, Rayo, .15f, Autumn},
    {Stage::Shots, 10, "Entreno de tiros con la capitana Rayo", Place::Courtyard, Kind::Person, Rayo, .2f, Autumn},
    {Stage::Match1, 11, "Primer partido: habla con la capitana", Place::Courtyard, Kind::Person, Rayo, .12f, Autumn},
    {Stage::Dance, 12, "Ve al baile de invierno: habla con Iria", Place::Hall, Kind::Person, Iria, .75f, Winter},
    {Stage::Pixies, 13, "Atrapa a los duendes de la biblioteca", Place::Library, Kind::Pixie, -1, .3f, Winter},
    {Stage::Book, 13, "Lee el libro que susurra", Place::Library, Kind::Book, 0, .3f, Winter},
    {Stage::Lift, 14, "Aprende a levitar con el profesor Candil", Place::Classroom, Kind::Person, Candil, .1f, Winter},
    {Stage::Secret, 15, "Abre el cuadro de la luna, en lo alto del vestíbulo", Place::Lobby, Kind::Door, int(Place::Passage), .6f, Winter},
    {Stage::Chest, 15, "Levita los bloques y llega al cofre", Place::Passage, Kind::Chest, 0, .6f, Winter},
    {Stage::Beasts, 16, "Da de comer a las criaturas de Roble", Place::Courtyard, Kind::Person, Roble, .1f, Spring},
    {Stage::Plants, 17, "Canta con las plantas del invernadero", Place::Greenhouse, Kind::Plants, 0, .15f, Spring},
    {Stage::Forest, 18, "Sigue los fuegos fatuos por el bosque", Place::Courtyard, Kind::Person, Candil, .95f, Spring},
    {Stage::Shield, 18, "Habla con Candil junto al Árbol Anciano", Place::Courtyard, Kind::Person, Candil, .95f, Spring},
    {Stage::Match2, 19, "Semifinal: habla con la capitana Rayo", Place::Courtyard, Kind::Person, Rayo, .15f, Spring},
    {Stage::ExamSpells, 20, "Examen de hechizos con el profesor Candil", Place::Classroom, Kind::Person, Candil, .08f, Summer},
    {Stage::ExamPotion, 20, "Examen de pociones con la profesora Zarza", Place::Dungeon, Kind::Person, Zarza, .08f, Summer},
    {Stage::ExamBroom, 20, "Examen de vuelo con la capitana Rayo", Place::Courtyard, Kind::Person, Rayo, .3f, Summer},
    {Stage::Match3, 21, "¡La final! Habla con la capitana Rayo", Place::Courtyard, Kind::Person, Rayo, .42f, Summer},
    {Stage::Guardian, 22, "Sube a la torre y despierta al Guardián", Place::Tower, Kind::Person, Guardian, .9f, Summer},
    {Stage::Cup, 23, "Ve a la ceremonia: habla con Brezo en el salón", Place::Hall, Kind::Person, Brezo, .6f, Summer},
    {Stage::End, 23, "Explora el castillo", Place::Count, Kind::Person, 0, .3f, Summer}};
int stepOf(Stage s) {
    static const auto order = [] {
        array<int, int(Stage::Count)> o{};
        for (int i = 0; i < int(Stage::Count); i++)
            o[int(steps_[i].stage)] = i;
        return o;
    }();
    static_assert(sizeof(steps_) / sizeof(Step) == size_t(Stage::Count), "Una fila por etapa");
    return s < Stage::Count ? order[int(s)] : 0;
}
const char* const chapterNames[chapterCount] = {"Septiembre: la llegada", "Octubre: primeras clases", "Noviembre: a volar",
                                                "Invierno: nieve y secretos", "Primavera: el misterio", "Verano: el gran final"};
const char* const missionNames[missionCount] = {
    "Una carta con plumas", "La barca del lago",        "El Farol pregunta",   "El banquete",
    "La varita te elige",   "Candela y los faroles",    "¡Que suena la campana!", "La poción Luciérnaga",
    "Pies fuera del suelo", "Doce aros de oro",         "Puntería",            "Primer partido",
    "El baile de invierno", "Duendes en la biblioteca", "Más ligero que el aire", "El cuadro de la luna",
    "Bichos con carácter",  "El coro del invernadero",  "Noche en el bosque",  "La semifinal",
    "Exámenes",             "La final",                 "El Guardián",         "La Copa de las Casas"};
const Side sides[Save::sideCount] = {
    {"El gato astronauta", "Bigotes flota sobre la puerta de la muralla: ve en escoba", "Mascota: Bigotes", Nora, Stage::Rings, SideKind::Collect, Place::Courtyard, 1, 5, 15},
    {"La tarta fugitiva", "Atrapa los cinco trozos que vuelan por el Gran Salón", "15 puntos", Iria, Stage::ToClass, SideKind::Collect, Place::Hall, 5, 0, 15},
    {"El sombrero volador", "El sombrero de Candil se ha ido al bosque, más allá del cercado", "Birrete", Candil, Stage::Rings, SideKind::Collect, Place::Courtyard, 1, 1, 10},
    {"Calcetines rebeldes", "Seis calcetines saltan por el patio de Torrealba", "15 puntos", Bruno, Stage::Bell, SideKind::Collect, Place::Courtyard, 6, 2, 15},
    {"Un retrato aburrido", "Haz reír a Doña Urraca, en el vestíbulo", "Gorro de lana", Portrait, Stage::ToClass, SideKind::Jokes, Place::Lobby, 1, 0, 10},
    {"Correo urgente", "Entrega las cartas a Zarza, Tomo, Pilar y Roble", "Escoba Rama viva", Sauce, Stage::Potion, SideKind::Deliver, Place::Lobby, 4, 0, 20},
    {"Hipo fantasma", "Dale un susto a Hipólito, en la biblioteca", "Mascota: Hipito", Ghost, Stage::Book, SideKind::Boo, Place::Library, 1, 0, 10},
    {"El coro de las ranas", "Repite la canción de las ranas con Leo", "Mascota: Rana tenor", Leo, Stage::Potion, SideKind::Frogs, Place::Courtyard, 1, 0, 15},
    {"Crecepelo exprés", "Prepara la poción crecepelo con Zarza", "Un peinado... especial", Zarza, Stage::Rings, SideKind::Brew, Place::Dungeon, 1, 0, 15},
    {"Semillas saltarinas", "Recoge las seis semillas que brincan por el invernadero", "Corona de flores", Pilar, Stage::Forest, SideKind::Collect, Place::Greenhouse, 6, 3, 15},
    {"Huellas misteriosas", "Sigue las cinco huellas que brillan en el bosque", "Mascota: Pelusín", Roble, Stage::Plants, SideKind::Collect, Place::Courtyard, 5, 4, 15},
    {"El baile de piedra", "Enseña a bailar al Guardián, en la torre", "Corona de estrellas", Guardian, Stage::End, SideKind::Dance, Place::Tower, 1, 0, 25}};
const Dare dares[Save::dareCount] = {
    {"Vuelta de los doce aros", "Pasa los doce aros en el menor tiempo", Stage::Shots, {110, 75, 55}, true},
    {"Minuto de tiros", "Marca todos los goles que puedas en un minuto", Stage::Match1, {3, 6, 9}, false},
    {"Pies de pluma", "Baila sin perder el compás", Stage::Pixies, {16, 24, 30}, false},
    {"Varita veloz", "Dibuja los cuatro hechizos sin entretenerte", Stage::Match2, {60, 40, 26}, true},
    {"Olla exprés", "Prepara una poción a toda prisa", Stage::Broom, {60, 40, 25}, true},
    {"Memoria de elefante", "Repite la canción más larga que recuerdes", Stage::Forest, {4, 6, 9}, false}};
} // namespace magos
