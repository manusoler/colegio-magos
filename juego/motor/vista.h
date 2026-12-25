#pragma once
#include "malla.h"
#include "pantalla.h"
#include <GLES3/gl3.h>
#include <deque>

namespace magos {
struct Camera {
    V3 p, aim;
    float fov = 54, aspect = 1.778f;
    // Desplaza el centro de la imagen: deja sitio a un panel lateral.
    float offset = 0;
    float tangent() const { return tanf(.5f * fov * DEG); }
    V3 front() const { return (aim - p).unit(); }
    V3 right() const { return cross(front(), Y).unit(); }
    bool project(V3 point, V& out, Screen s) const {
        auto d = point - p, f = front(), r = right(), up = cross(r, f);
        float z = dot(d, f);
        if (z <= .11f)
            return false;
        float half = s.h * .5f;
        out = {s.w * .5f * (1 + offset) + dot(r, d) * half / (tangent() * z),
               half - dot(up, d) * half / (tangent() * z)};
        return true;
    }
};
struct Piece {
    Mesh mesh;
    V center{};
    // Radio de la sección. Cero: fondo que se dibuja siempre y no da sombra.
    float extent = 0;
};
struct Scene {
    std::deque<Piece> pieces; // No mueve las piezas al crecer: las referencias siguen valiendo.
    Mesh& piece(V center = {}, float extent = 0) {
        pieces.emplace_back();
        auto& s = pieces.back();
        s.center = center;
        s.extent = extent;
        s.mesh.apart = true;
        return s.mesh;
    }
};
struct Lamp {
    V3 p;
    float radius = 0;
    Color color = white;
    float power = 0;
};
class Render {
    struct Batch {
        GLuint vao = 0, vbo = 0, ibo = 0;
        int n = 0;
        // Triángulos opacos; de «plain» a «n» van los rótulos.
        int plain = 0;
        void bind(const Mesh& m, bool dyn = false);
        void range(int start, int count) const;
        void draw() const { range(0, n); }
    };
    struct Part {
        Batch data;
        V3 center, half; // Caja que envuelve la pieza.
        float radius;    // Cero: fondo que se dibuja siempre y no da sombra.
    };
    // Las posiciones de los parámetros de cada sombreador se buscan una vez.
    struct World {
        GLuint id = 0;
        GLint vp, eye, dusk, time, inside, hasMap, lamp, tone, middle, lit;
        void find();
    };
    Batch moving, shades, shine;
    vector<Part> parts;
    World full, solid;
    GLuint map = 0, atlas = 0, sky = 0, shadow = 0, overlay = 0, hudVbo = 0, hudVao = 0;
    GLuint mapBuffer = 0;
    GLint shadowMiddle = -1;
    int shadowRes = 0;
    V middle{}; // Centro de la zona con sombras.
    void lightMap();
    void bake();

  public:
    static constexpr int lampCount = 4;
    array<Lamp, lampCount> lamps{};
    int drawnTriangles = 0, drawnParts = 0; // De la escena fija, en la última imagen.
    float dusk = 0;      // 0 de día y 1 de noche.
    bool inside = false; // Dentro del castillo no hay sol ni niebla.
    V focus{};           // Las sombras cubren 90 metros alrededor de este punto.
    bool init();
    void reload(Scene& land);
    void frame(Camera cam, Screen s, const Mesh& m, const Mesh& shadows, const Mesh& glows, const Canvas& ui,
               float time);
};
} // namespace magos
