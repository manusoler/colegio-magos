#pragma once
#include "juego.h"
#include <atomic>
namespace magos {
// Un productor (hilo gráfico) y un consumidor (AudioTrack). El consumidor nunca accede al juego.
class Mixer {
    static constexpr int slots = 64;
    std::atomic<unsigned> write{0}, read{0};
    // Bits 0-3, melodía; 4, música; 5, efectos.
    std::atomic<unsigned> params{0};
    // Ya sonaba otra música: la del juego calla hasta que se cambie en Ajustes.
    std::atomic<bool> guest{false}, insisted{false}, tail{false};
    bool wanted = false, known = false;
    array<Event, slots> queue{};
    struct Voice {
        float pitch = 0, phase = 0, life = 0, duration = 0, vol = 0, slide = 0, delay = 0;
        int timbre = 0;
    };
    array<Voice, 40> voices{};
    float loud = 0, stepClock = 0, lastNoise = 0;
    int beat = 0, tune = -1;
    // Eco breve: da el aire de sala grande.
    vector<float> echo = vector<float>(7200, 0.f);
    size_t echoAt = 0;
    Random rng;
    void play(float pitch, float volume, float duration, int timbre = 0, float slide = 0, float delay = 0);
    void effect(Sound sound, float power, int pitch);
    void music(int route);

  public:
    static constexpr int rate = 24000;
    void sync(Game& g);
    void produce(int16_t* samples, int count);
    void silence();
    void yield(bool other);
    bool muted() const {
        const unsigned word = params.load(std::memory_order_relaxed);
        const bool song = (word & 16) && !guest.load(std::memory_order_relaxed);
        const bool effects = (word & 32) && read.load(std::memory_order_relaxed) != write.load(std::memory_order_acquire);
        return !song && !effects && !tail.load(std::memory_order_relaxed);
    }
};
} // namespace magos
