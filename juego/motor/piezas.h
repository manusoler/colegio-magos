#pragma once
#include "modelos.h"
namespace magos {
// Estación con la que se construyen árboles, setos y tejados.
enum Season : int { Autumn, Winter, Spring, Summer };
inline int season = Autumn;
Color roofTone(Color c);
// Piezas de arquitectura y decoración. El frente mira hacia +Z de la pose, salvo que se indique.
void arch(Mesh& m, V3 p, float w, float h, float depth, Color c, Material mat = Piedra, int n = 10);
void doorway(Mesh& m, V3 p, float w, float h, Color leaf, Color accent);
void gothic(Mesh& m, V3 p, float w, float h, Color glass, Color frame = paleStone, int panes = 2);
void tower(Mesh& m, V3 p, float r, float h, Color c, Color roof, float cone, int windows, uint32_t seed);
void merlons(Mesh& m, V3 a, V3 b, Color c);
void gable(Mesh& m, V3 lo, V3 hi, float rise, bool alongX, Color c);
void banner(Mesh& m, V3 p, float w, float h, int house);
void emblem3(Mesh& m, V3 p, float r, int house);
void pole(Mesh& m, V3 p, int house);
void tree(Mesh& m, V3 p, float h, int kind);
void cypress(Mesh& m, V3 p, float h);
void bench(Mesh& m, V3 p, float yaw);
void shrub(Mesh& m, V3 p, V3 size, Color c);
void flowers(Mesh& m, V3 p, float r, uint32_t seed);
void crystal(Mesh& m, V3 p, float h, Color c);
void streetLamp(Mesh& m, V3 p, Color c);
void balustrade(Mesh& m, V3 a, V3 b, Color c);
void steps(Mesh& m, V lo, V hi, float top, bool northUp, Color c, int count);
void table(Mesh& m, V3 p, float w, float l, Color top, Color runner);
void shelf(Mesh& m, V3 p, float yaw, float w, float h, uint32_t seed);
// Paredes de una sala rectangular con zócalo y cornisa.
void room(Mesh& m, V lo, V hi, float h, Color c, Color base);
void pine(Mesh& m, V3 p, float h);
void rock(Mesh& m, V3 p, float r, uint32_t seed);
void mushroom(Mesh& m, V3 p, float h, Color c);
void sofa(Mesh& m, V3 p, float yaw, float w, Color c);
void bed(Mesh& m, V3 p, float yaw, Color c);
void fireplace(Mesh& m, V3 p, float yaw);
void cauldron(Mesh& m, V3 p, float r, Color brew);
void jar(Mesh& m, V3 p, float h, Color c);
void window(Mesh& m, V3 p, float yaw, float w, float h, Color glass);
} // namespace magos
