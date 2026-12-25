#include "guardado.h"
#include "mundo.h"
#include <zlib.h>
namespace magos {
// «TBR1», bloques de tres bytes de cabecera (etiqueta y longitud) y un CRC32. Una versión futura
// puede añadir bloques: los desconocidos se saltan y los que falten conservan su valor inicial.
namespace {
constexpr uint8_t magic[] = {'T', 'B', 'R', '1'};
struct Writer {
    vector<uint8_t> out{magic, magic + 4};
    void block(uint8_t tag, const vector<uint8_t>& data) {
        out.push_back(tag);
        out.push_back(uint8_t(data.size() & 255));
        out.push_back(uint8_t(data.size() >> 8));
        out.insert(out.end(), data.begin(), data.end());
    }
};
void put(vector<uint8_t>& to, uint32_t v) {
    for (int i = 0; i < 4; i++)
        to.push_back(uint8_t(v >> (8 * i)));
}
uint32_t get(const uint8_t* p) {
    return p[0] | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
uint32_t centi(float v) {
    return uint32_t(int32_t(lroundf(v * 100)));
}
} // namespace
vector<uint8_t> Save::pack() const {
    Writer w;
    w.block(1, {uint8_t(started), uint8_t(stage), uint8_t(light), uint8_t(place)});
    w.block(2, {who.name.begin(), who.name.end()});
    const Look& k = who.look;
    w.block(3, {uint8_t(k.skin), uint8_t(k.hair), uint8_t(k.tone), uint8_t(k.extra), uint8_t(k.house + 1)});
    vector<uint8_t> numbers;
    for (int p : points)
        put(numbers, uint32_t(p));
    put(numbers, uint32_t(cards));
    put(numbers, torches);
    w.block(4, numbers);
    w.block(5, {uint8_t(music), uint8_t(sound), uint8_t(invert), uint8_t(turn)});
    vector<uint8_t> where;
    for (float v : {p.x, p.y, p.z, yaw})
        put(where, centi(v));
    w.block(6, where);
    vector<uint8_t> more;
    for (uint32_t v : {uint32_t(cards >> 32), progress, uint32_t(help), uint32_t(goals), uint32_t(wins), uint32_t(race)})
        put(more, v);
    w.block(7, more);
    w.block(8, {uint8_t(wand), uint8_t(k.cape), uint8_t(k.hat), uint8_t(k.broom)});
    vector<uint8_t> extra;
    put(extra, taken);
    put(extra, sided);
    extra.push_back(uint8_t(pet));
    extra.push_back(uint8_t(follow + 1));
    extra.insert(extra.end(), sideBits.begin(), sideBits.end());
    extra.insert(extra.end(), medals.begin(), medals.end());
    w.block(9, extra);
    put(w.out, uint32_t(crc32(0, w.out.data(), uInt(w.out.size()))));
    return w.out;
}
bool Save::unpack(const vector<uint8_t>& data) {
    const size_t n = data.size();
    if (n < 8 || n > 65536 || !std::equal(magic, magic + 4, data.begin()) ||
        get(&data[n - 4]) != uint32_t(crc32(0, data.data(), uInt(n - 4))))
        return false;
    Save s;
    for (size_t i = 4; i < n - 4;) {
        if (i + 3 > n - 4)
            return false;
        const int tag = data[i];
        const size_t size = data[i + 1] | size_t(data[i + 2]) << 8;
        const uint8_t* b = data.data() + i + 3;
        i += 3 + size;
        if (i > n - 4)
            return false;
        if (tag == 1 && size >= 4) {
            if (b[1] >= int(Stage::Count) || b[3] >= int(Place::Count))
                return false;
            s.started = b[0];
            s.stage = Stage(b[1]);
            s.light = b[2];
            s.place = b[3];
        } else if (tag == 2 && size > 0 && size <= size_t(nameMost) * 2) {
            s.who.name.assign(b, b + size);
        } else if (tag == 3 && size >= 5) {
            if (b[0] >= skinCount || b[1] >= hairCount || b[2] >= toneCount || b[3] >= extraCount || b[4] > houseCount)
                return false;
            Look& k = s.who.look;
            k.skin = b[0];
            k.hair = b[1];
            k.tone = b[2];
            k.extra = b[3];
            k.house = int(b[4]) - 1;
        } else if (tag == 4 && size >= 24) {
            for (int j = 0; j < houseCount; j++)
                s.points[j] = std::clamp(int(get(b + j * 4)), 0, 99999);
            s.cards |= get(b + 16);
            s.torches = get(b + 20) & ((1u << torchCount) - 1);
        } else if (tag == 5 && size >= 4) {
            s.music = b[0];
            s.sound = b[1];
            s.invert = b[2];
            s.turn = std::min<int>(b[3], 2);
        } else if (tag == 6 && size >= 16) {
            auto real = [&](int j) { return std::clamp(int32_t(get(b + j * 4)) * .01f, -500.f, 500.f); };
            s.p = {real(0), real(1), real(2)};
            s.yaw = wrap(real(3));
        } else if (tag == 7 && size >= 24) {
            s.cards |= uint64_t(get(b)) << 32;
            s.progress = get(b + 4);
            s.help = std::clamp(int(get(b + 8)), 0, 9);
            s.goals = std::clamp(int(get(b + 12)), 0, 99999);
            s.wins = std::clamp(int(get(b + 16)), 0, 9999);
            s.race = std::clamp(int(get(b + 20)), 0, 99999);
        } else if (tag == 9 && size >= size_t(10 + sideCount + dareCount)) {
            constexpr uint32_t all = (1u << sideCount) - 1;
            s.taken = get(b) & all;
            s.sided = get(b + 4) & all;
            if (b[8] >= petCount || b[9] > sideCount)
                return false;
            s.pet = b[8];
            s.follow = int(b[9]) - 1;
            std::copy(b + 10, b + 10 + sideCount, s.sideBits.begin());
            for (int j = 0; j < dareCount; j++)
                s.medals[j] = std::min<uint8_t>(b[10 + sideCount + j], 3);
        } else if (tag == 8 && size >= 4) {
            if (b[0] >= wandCount || b[1] >= capeCount || b[2] >= hatCount || b[3] >= broomCount)
                return false;
            s.wand = b[0];
            s.who.look.cape = b[1];
            s.who.look.hat = b[2];
            s.who.look.broom = b[3];
        }
    }
    s.cards &= (uint64_t(1) << cardCount) - 1;
    // Desde el banquete siempre hay casa.
    if (stepOf(s.stage) > stepOf(Stage::Farol) && s.who.look.house < 0)
        return false;
    *this = s;
    return true;
}
} // namespace magos
