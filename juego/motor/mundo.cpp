#include "mundo.h"
namespace magos {
const CardSpot cardSpots[cardCount] = {
    // Los diez primeros ya estaban en la versión 0.1.
    {Place::Courtyard, {-9, 1.1f, 45}},    {Place::Courtyard, {-34, 1.1f, 27}},  {Place::Courtyard, {-30.5f, 1.1f, -20}},
    {Place::Courtyard, {31, 4.3f, -12.4f}}, {Place::Courtyard, {13.6f, 2.9f, -31.5f}}, {Place::Courtyard, {33.5f, 1.1f, 34}},
    {Place::Hall, {-11.4f, 1.1f, 20.5f}},  {Place::Hall, {11.5f, 1.9f, -23.1f}},       {Place::Classroom, {-8, 1.1f, 7.3f}},
    {Place::Classroom, {8.2f, 1.6f, -6.5f}},
    {Place::Lobby, {-10.6f, 1.1f, 10.6f}}, {Place::Lobby, {10.6f, 5.1f, -10.8f}}, {Place::Lobby, {-10.8f, 9.1f, 10.8f}},
    {Place::Dungeon, {7.6f, 1.1f, 5.8f}},  {Place::Dungeon, {-7.8f, 1.1f, -5.8f}},
    {Place::Library, {-11, 1.1f, -13}},    {Place::Library, {11, 1.1f, 3}},       {Place::Library, {0, 1.1f, -13.4f}},
    {Place::Common, {7.8f, 1.1f, 6.8f}},   {Place::Common, {-7.9f, 1.1f, -6.9f}},
    {Place::Tower, {6.2f, 1.1f, -5.6f}},   {Place::Tower, {-7.6f, 1.1f, 2}},
    {Place::Passage, {-4.6f, 1.1f, 17.6f}}, {Place::Passage, {4.6f, 4.1f, -18}},
    {Place::Greenhouse, {8.8f, 1.1f, -5.8f}}, {Place::Greenhouse, {-8.8f, 1.1f, 5.6f}},
    {Place::Courtyard, {-79, .2f, 105.4f}}, {Place::Courtyard, {-34, 1.1f, 109}}, {Place::Courtyard, {-46, 1.1f, 168}},
    {Place::Courtyard, {-14, 1.1f, 206}},  {Place::Courtyard, {26, 1.1f, 226}},   {Place::Courtyard, {98, 1.1f, 118}},
    {Place::Courtyard, {40.5f, 1.1f, 186}}, {Place::Courtyard, {12, 1.1f, 86}},
    // Solo en escoba.
    {Place::Courtyard, {0, 19, 12}, true}, {Place::Courtyard, {-34, 41, -35}, true}, {Place::Courtyard, {62, 17, 150}, true},
    {Place::Courtyard, {-105, 4, 40}, true}, {Place::Courtyard, {-41, 17, 205}, true}, {Place::Courtyard, {39, 19.5f, 0}, true}};
const DareSpot darePlaces[dareSpots] = {{Place::Courtyard, {28.6f, 0, 145}, PI * .5f}, {Place::Courtyard, {28.6f, 0, 155}, PI * .5f}, {Place::Hall, {-5, 0, 18.6f}, 0},
                                        {Place::Classroom, {-8, 0, -3}, PI * .5f},   {Place::Dungeon, {5.4f, 0, -3.8f}, 0},     {Place::Greenhouse, {-5, 0, -2.6f}, 0}};
V3 cartPlace(int day) {
    constexpr V3 places[] = {{-10, 0, 24}, {11.4f, 0, 25}, {-8, 0, -1}};
    return places[((day % 3) + 3) % 3];
}
const V3 blockTops[blockCount] = {{-3, 1, 1.5f}, {0, 2, -.2f}, {3, 3, -1.9f}};
const Entry entries[int(Place::Count)] = {{{0, 0, 24}, 0},       {{0, 0, 21}, 0},      {{-6.6f, 0, 5.6f}, 0}, {{0, 0, 9.8f}, 0},
                                          {{7, 0, 0}, PI * 1.5f}, {{0, 0, 12.6f}, 0},   {{0, 0, 6.6f}, 0},     {{0, 0, 7.4f}, 0},
                                          {{0, 0, 17.6f}, 0},     {{0, 0, 5.6f}, 0},     {{0, 0, 1.2f}, 0}};
Place hop(Place from, Place to) {
    if (from == to)
        return to;
    // A la habitación solo se entra por la sala común.
    if (from == Place::Room)
        return Place::Common;
    if (to == Place::Room)
        return from == Place::Common ? to : hop(from, Place::Common);
    // El patio y el vestíbulo reparten a los demás sitios; el salón da a los dos.
    auto outer = [](Place p) { return p == Place::Classroom || p == Place::Greenhouse || p == Place::Courtyard; };
    if (from == Place::Courtyard)
        return outer(to) || to == Place::Hall ? to : Place::Lobby;
    if (from == Place::Hall)
        return outer(to) ? Place::Courtyard : Place::Lobby;
    if (from == Place::Lobby)
        return outer(to) ? Place::Courtyard : to;
    return outer(from) ? Place::Courtyard : Place::Lobby;
}
V Solid::push(V point, float r) const {
    V d = point - p;
    if (round) {
        float m = r + half.x;
        if (d.len2() >= m * m)
            return {};
        float l = d.len();
        if (l < 1e-6f)
            return {m, 0};
        return d * ((m - l) / l);
    }
    V gap{fabsf(d.x) - half.x, fabsf(d.z) - half.z};
    if (gap.x >= r || gap.z >= r)
        return {};
    if (gap.x <= 0 && gap.z <= 0) {
        if (gap.x > gap.z)
            return {copysignf(r - gap.x, d.x), 0};
        return {0, copysignf(r - gap.z, d.z)};
    }
    V u{copysignf(std::max(gap.x, 0.f), d.x), copysignf(std::max(gap.z, 0.f), d.z)};
    float length = u.len();
    if (length >= r || length == 0)
        return {};
    return u * ((r - length) / length);
}
// Orilla del lago al sur de la muralla: un gran círculo de tierra y el embarcadero.
static V shore(V q, float r) {
    constexpr V middle{28, 150};
    const V d = q - middle;
    if (d.len() < 100 - r)
        return q;
    const V inner = middle + d.unit() * (100 - r);
    const V lo{-81.6f, 102.2f}, hi{-56, 105.8f};
    const V deck{std::clamp(q.x, lo.x + r, hi.x), std::clamp(q.z, lo.z + r, hi.z - r)};
    return (deck - q).len2() < (inner - q).len2() ? deck : inner;
}
bool World::landable(V p) const {
    if (place != Place::Courtyard)
        return false;
    const bool yard = fabsf(p.x) < 38.8f && p.z > -33 && p.z < 55.2f, south = p.z > 59 && (shore(p, .6f) - p).len2() < 1e-6f;
    return (yard || south) && free(at(p, ground(p, 1.2f)), bodyRadius);
}
void World::separateAir(V3& p, float r) const {
    p.x = std::clamp(p.x, -215.f, 150.f);
    p.z = std::clamp(p.z, -95.f, 262.f);
    float low = ground(p.flat(), 1e6f) + .9f;
    p.y = std::clamp(p.y, low, 62.f);
    for (int k = 0; k < 3; k++)
        for (const int i : near(p.flat())) {
            const auto& s = solids[size_t(i)];
            if (p.y > s.hi || p.y + 1.9f < s.lo)
                continue;
            const V d = s.push(p.flat(), r);
            if (d.len2() == 0)
                continue;
            if (p.y > s.hi - 1.5f)
                p.y = s.hi + .02f;
            else {
                p.x += d.x;
                p.z += d.z;
            }
        }
}
void World::moveStairs(float t) {
    for (auto& s : movers) {
        const float go = 2.6f, cycle = 2 * (s.wait + go), u = fmodf(t + s.phase * cycle, cycle);
        const float k = u < s.wait ? 0 : u < s.wait + go ? smooth((u - s.wait) / go) : u < 2 * s.wait + go ? 1 : 1 - smooth((u - 2 * s.wait - go) / go);
        s.x = mix(s.x0, s.x1, k);
        auto& f = floors[s.floor];
        const float half = (f.hi.x - f.lo.x) * .5f;
        f.lo.x = s.x - half;
        f.hi.x = s.x + half;
    }
}
float World::ground(V p, float y) const {
    float best = 0;
    for (const auto& f : floors)
        if (f.over(p)) {
            float h = f.height(p);
            if (h <= y + stepHeight && h > best)
                best = h;
        }
    return best;
}
void World::separate(V3& p, float r) const {
    for (int k = 0; k < 4; k++) {
        V q = p.flat();
        const V start = q;
        for (const int i : near(q)) {
            const auto& s = solids[size_t(i)];
            if (s.hi > p.y + .3f && s.lo < p.y + bodyHeight)
                q += s.push(q, r);
        }
        for (const auto& f : floors) {
            // El borde de una terraza es una pared para quien llega desde abajo.
            const V edge{std::clamp(q.x, f.lo.x, f.hi.x), std::clamp(q.z, f.lo.z, f.hi.z)};
            if (f.height(edge) > p.y + stepHeight && f.base < p.y + bodyHeight)
                q += Solid{(f.lo + f.hi) * .5f, (f.hi - f.lo) * .5f}.push(q, r);
        }
        q.x = std::clamp(q.x, lo.x + r, hi.x - r);
        q.z = std::clamp(q.z, lo.z + r, hi.z - r);
        if (place == Place::Courtyard && q.z > 56)
            q = shore(q, r);
        p.x = q.x;
        p.z = q.z;
        if ((q - start).len2() < 1e-8f)
            break;
    }
}
bool World::free(V3 p, float r) const {
    V3 q = p;
    separate(q, r);
    return (q - p).len2() < 1e-6f;
}
float World::clear(V3 from, V3 to, float margin) const {
    const int n = std::max(2, int((to - from).len() / .14f));
    for (int i = 1; i <= n; i++) {
        const V3 p = mix(from, to, float(i) / n);
        const V q = p.flat();
        bool hit = p.y < .22f || p.y > ceiling - .2f;
        if (inside)
            hit = hit || q.x < lo.x + margin || q.x > hi.x - margin || q.z < lo.z + margin || q.z > hi.z - margin;
        if (!hit)
            for (const int j : near(q)) {
                const auto& s = solids[size_t(j)];
                if ((hit = s.opaque && p.y > s.lo - margin && p.y < s.hi + margin && s.push(q, margin).len2() > 0))
                    break;
            }
        for (size_t j = 0; !hit && j < floors.size(); j++)
            hit = floors[j].over(q) && p.y < floors[j].height(q) + .22f && p.y > floors[j].base;
        if (hit)
            return float(i - 1) / n;
    }
    return 1;
}
const Spot* World::find(Kind k, int id) const {
    for (const auto& s : spots)
        if (s.kind == k && s.id == id)
            return &s;
    return nullptr;
}
void World::create(Place where, When now) {
    *this = World();
    place = where;
    when = now;
    season = now.season;
    switch (where) {
        case Place::Hall:
            hall();
            break;
        case Place::Classroom:
            classroom();
            break;
        case Place::Lobby:
            lobby();
            break;
        case Place::Dungeon:
            dungeon();
            break;
        case Place::Library:
            library();
            break;
        case Place::Common:
            common();
            break;
        case Place::Tower:
            observatory();
            break;
        case Place::Passage:
            passage();
            break;
        case Place::Greenhouse:
            greenhouse();
            break;
        case Place::Room:
            room_();
            break;
        default:
            courtyard();
            grounds();
    }
    for (int i = 0; i < dareSpots; i++) {
        const auto& d = darePlaces[i];
        if (d.place != where)
            continue;
        Mesh& m = scene.piece(d.p.flat(), 3);
        m.pose = Pose{d.p}.yaw(d.yaw);
        dareProp(m, i);
        m.pose = {};
        post(d.p.flat(), .6f, 0, 1.6f);
        spots.push_back({Kind::Dare, d.p, 0, 1.9f, i});
    }
    moveStairs(0);
    index();
}
void World::index() {
    V a{1e9f, 1e9f}, b{-1e9f, -1e9f};
    for (const auto& s : solids) {
        a = {std::min(a.x, s.p.x - s.half.x - 1), std::min(a.z, s.p.z - s.half.z - 1)};
        b = {std::max(b.x, s.p.x + s.half.x + 1), std::max(b.z, s.p.z + s.half.z + 1)};
    }
    if (solids.empty())
        return;
    corner = a;
    across = int((b.x - a.x) / cellSize) + 1;
    down = int((b.z - a.z) / cellSize) + 1;
    cells.assign(size_t(across * down), {});
    for (size_t i = 0; i < solids.size(); i++) {
        const auto& s = solids[i];
        const int x0 = int((s.p.x - s.half.x - 1 - a.x) / cellSize), x1 = int((s.p.x + s.half.x + 1 - a.x) / cellSize);
        const int z0 = int((s.p.z - s.half.z - 1 - a.z) / cellSize), z1 = int((s.p.z + s.half.z + 1 - a.z) / cellSize);
        for (int z = std::max(0, z0); z <= std::min(z1, down - 1); z++)
            for (int x = std::max(0, x0); x <= std::min(x1, across - 1); x++)
                cells[size_t(z * across + x)].push_back(uint16_t(i));
    }
}
} // namespace magos
