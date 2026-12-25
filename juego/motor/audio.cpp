#include "audio.h"
namespace magos {
static constexpr int songCount = 7;
void Mixer::sync(Game& g) {
    const bool held = !g.active();
    int route = 0;
    if (g.page != Page::Home && g.page != Page::Create && g.page != Page::Name)
        switch (g.world.place) {
            case Place::Courtyard:
                route = g.flight.sport != Sport::None ? 5 : g.dusk > .7f ? 0 : g.world.when.season == Winter ? 6 : 1;
                break;
            case Place::Hall:
            case Place::Common:
                route = 2;
                break;
            case Place::Classroom:
            case Place::Greenhouse:
            case Place::Dungeon:
                route = 3;
                break;
            default:
                route = 4;
        }
    // En el baile y en el coro, la música la pone quien juega.
    const bool own = g.page == Page::Dance || g.page == Page::Simon;
    if (held)
        route = int(params.load(std::memory_order_relaxed) & 15);
    const unsigned word = unsigned(route) | (g.save.music && !held && !own ? 16 : 0) | (g.save.sound ? 32 : 0);
    // Volver a encender la música es pedir la del juego.
    if (g.save.music && !wanted && known && guest.exchange(false, std::memory_order_relaxed))
        insisted.store(true, std::memory_order_relaxed);
    wanted = g.save.music;
    known = true;
    params.store(word, std::memory_order_relaxed);
    unsigned w = write.load(std::memory_order_relaxed);
    for (auto e : g.sounds) {
        if (w - read.load(std::memory_order_acquire) >= slots)
            break;
        queue[w % slots] = e;
        w++;
    }
    write.store(w, std::memory_order_release);
    g.sounds.clear();
}
void Mixer::yield(bool other) {
    if (!other)
        insisted.store(false, std::memory_order_relaxed);
    guest.store(other && !insisted.load(std::memory_order_relaxed), std::memory_order_relaxed);
}
void Mixer::silence() {
    read.store(write.load(std::memory_order_acquire), std::memory_order_release);
    voices = {};
    std::fill(echo.begin(), echo.end(), 0.f);
    stepClock = 0;
    beat = 0;
    tune = -1;
    tail.store(false, std::memory_order_relaxed);
}
void Mixer::play(float pitch, float volume, float duration, int timbre, float slide, float delay) {
    for (auto& v : voices)
        if (v.life <= 0) {
            v = {pitch, 0, duration, duration, volume, slide, delay, timbre};
            return;
        }
}
void Mixer::effect(Sound sound, float power, int pitch) {
    auto note = [&](float f, float d, float length, float level = .13f, int timbre = 1, float slide = 0) {
        play(f, level * power, length, timbre, slide, d);
    };
    switch (sound) {
        case Sound::Click:
            note(880, 0, .09f, .09f);
            note(1320, .04f, .12f, .06f);
            break;
        case Sound::Step:
            note(130, 0, .07f, .06f, 0, -50);
            note(900, 0, .035f, .025f, 3);
            break;
        case Sound::Jump:
            note(300, 0, .22f, .09f, 0, 380);
            break;
        case Sound::Land:
            note(140, 0, .14f, .12f, 0, -80);
            break;
        case Sound::Door:
            note(95, 0, .5f, .16f, 2, 30);
            note(70, .28f, .35f, .2f, 0, -20);
            break;
        case Sound::Talk:
            for (int i = 0; i < 4; i++)
                note(rng.range(330, 520), i * .07f, .09f, .055f, 0);
            break;
        case Sound::Spark:
            note(1568, 0, .3f, .07f);
            note(2093, .06f, .35f, .06f);
            break;
        case Sound::Good:
            for (int i = 0; i < 4; i++)
                note(523.25f * exp2f((i * 4 - (i == 3 ? 0 : i / 2)) / 12.f), i * .08f, .5f, .1f);
            break;
        case Sound::Bad:
            note(311, 0, .2f, .09f, 0, -40);
            note(233, .13f, .3f, .09f, 0, -40);
            break;
        case Sound::Card:
            for (int i = 0; i < 5; i++)
                note(1047 * exp2f(i * 3 / 12.f), i * .05f, .45f, .07f);
            break;
        case Sound::Light:
            note(392, 0, .9f, .08f, 1, 392);
            for (int i = 0; i < 6; i++)
                note(1175 * exp2f((i * 5 % 12) / 12.f), .12f + i * .055f, .6f, .055f);
            note(3000, 0, .5f, .04f, 3);
            break;
        case Sound::Bell:
            for (int i = 0; i < 3; i++) {
                note(220, i * .8f, 1.7f, .13f);
                note(554, i * .8f, 1.2f, .05f);
                note(660, i * .8f, 1.f, .04f);
            }
            break;
        case Sound::Join:
        case Sound::Fanfare: {
            constexpr int tune[] = {62, 66, 69, 74, 73, 74, 78, 81};
            for (int i = 0; i < 8; i++) {
                const float f = 440 * exp2f((tune[i] - 69) / 12.f);
                note(f, i * .13f, i == 7 ? 1.4f : .4f, .12f, 1);
                note(f * .5f, i * .13f, .45f, .09f, 2);
            }
            break;
        }
        case Sound::Note:
            note(440 * exp2f((pitch - 69) / 12.f), 0, .9f, .13f);
            break;
        case Sound::Whistle:
            note(1760, 0, .16f, .08f, 0);
            note(2090, .02f, .16f, .05f, 0);
            note(1760, .2f, .4f, .08f, 0);
            note(2090, .22f, .4f, .05f, 0);
            break;
        case Sound::Bubble:
            for (int i = 0; i < 3; i++)
                note(260 + 60 * pitch + 90 * i, i * .07f, .13f, .1f, 0, 260);
            break;
        case Sound::Hiccup:
            note(420, 0, .12f, .12f, 0, 500);
            break;
        case Sound::Boom:
            note(75, 0, .6f, .2f, 0, -40);
            note(1800, .02f, .5f, .07f, 3);
            break;
    }
}
void Mixer::music(int route) {
    // Vals de caja de música en compases de seis corcheas. Melodías propias.
    struct Song {
        float step;
        int chords[8][3];
        int melody[48];
    };
    constexpr int o = -1;
    static constexpr Song songs[songCount] = {
        // Noche: re menor, misteriosa.
        {.235f,
         {{50, 57, 65}, {48, 55, 64}, {46, 53, 62}, {45, 52, 61}, {50, 57, 65}, {53, 60, 69}, {43, 50, 58}, {45, 52, 61}},
         {74, o, 77, 81, o, 80, 79, o, o, 76, o, o, 74, o, 77, 82, o, 81, 76, o, o, o, o, 69,
          74, o, 77, 81, o, 84, 84, o, 83, 81, o, 77, 79, o, 77, 74, o, 70, 73, o, o, o, o, o}},
        // Mañana en el patio: sol mayor, saltarina.
        {.205f,
         {{43, 50, 59}, {48, 55, 64}, {43, 50, 59}, {50, 57, 66}, {52, 59, 67}, {48, 55, 64}, {50, 57, 66}, {43, 50, 59}},
         {79, o, 83, 86, o, 83, 84, o, 88, 84, o, 79, 83, o, 79, 74, o, 79, 81, o, o, 78, o, 74,
          79, o, 83, 88, o, 86, 84, 83, 84, 79, o, 76, 78, o, 81, 84, o, 78, 79, o, o, o, o, o}},
        // Gran Salón: fa mayor, solemne y cálida.
        {.25f,
         {{41, 48, 57}, {46, 53, 62}, {48, 55, 64}, {41, 48, 57}, {50, 57, 65}, {46, 53, 62}, {48, 55, 64}, {41, 48, 57}},
         {72, o, 77, o, 81, o, 82, o, 81, 77, o, 74, 76, o, 79, o, 84, o, 81, o, o, o, o, 77,
          81, o, 77, 74, o, 77, 82, o, 81, 79, o, 77, 76, o, 77, 79, o, 76, 77, o, o, o, o, o}},
        // Aula: do mayor con chispa.
        {.19f,
         {{48, 55, 64}, {45, 52, 60}, {41, 48, 57}, {43, 50, 59}, {48, 55, 64}, {45, 52, 60}, {43, 50, 59}, {48, 55, 64}},
         {76, 79, o, 84, o, 79, 76, o, 72, o, 76, o, 77, 81, o, 84, o, 81, 79, o, o, 74, o, o,
          76, 79, o, 84, o, 88, 86, o, 84, 81, o, 76, 79, o, 83, 86, o, 83, 84, o, o, o, o, o}},
        // Vestíbulo, biblioteca y torre: la menor, curiosa y de puntillas.
        {.215f,
         {{45, 52, 60}, {41, 48, 57}, {43, 50, 59}, {40, 47, 56}, {45, 52, 60}, {50, 57, 65}, {40, 47, 56}, {45, 52, 60}},
         {76, o, 75, 76, o, 72, 77, o, 76, 72, o, 69, 74, o, 73, 74, o, 71, 76, o, 71, 68, o, o,
          76, o, 75, 76, o, 81, 77, o, 74, 69, o, 74, 71, o, 68, 64, o, 68, 69, o, o, o, o, o}},
        // Escobalón: re mayor, a toda vela.
        {.15f,
         {{50, 57, 66}, {50, 57, 66}, {43, 50, 59}, {45, 52, 61}, {50, 57, 66}, {47, 54, 62}, {43, 50, 59}, {45, 52, 61}},
         {74, o, 78, 81, o, 78, 86, o, 85, 81, o, o, 83, o, 79, 83, o, 86, 85, 83, 81, 76, o, 73,
          74, o, 78, 81, o, 86, 90, o, 86, 83, o, 78, 79, o, 83, 81, o, 76, 74, o, o, 81, o, o}},
        // Invierno: mi bemol mayor, campanillas en la nieve.
        {.225f,
         {{51, 58, 67}, {48, 55, 63}, {44, 51, 60}, {46, 53, 62}, {51, 58, 67}, {44, 51, 60}, {46, 53, 62}, {51, 58, 67}},
         {79, o, 82, 87, o, o, 84, o, 82, 79, o, o, 80, o, 84, 87, o, 84, 82, o, o, o, o, o,
          79, o, 82, 91, o, 87, 89, 87, 84, 80, o, 84, 82, o, 86, 89, o, 86, 87, o, o, o, o, o}}};
    const auto& song = songs[std::min(route, songCount - 1)];
    auto freq = [](int n) { return 440.f * exp2f((n - 69) / 12.f); };
    const int bar = beat / 6 % 8, j = beat % 6;
    const int m = song.melody[beat % 48];
    // Cada dos vueltas la melodía descansa y queda el acompañamiento.
    const int round = beat / 48 % 4;
    if (m > 0 && round != 3)
        play(freq(m), .062f, 1.1f, 1);
    if (m > 0 && round == 2)
        play(freq(m - 12), .034f, .9f, 1);
    if (j == 0)
        play(freq(song.chords[bar][0] - 12 + (song.chords[bar][0] < 45 ? 12 : 0)), .085f, 1.3f, 0);
    if (j == 0 || j == 3)
        play(freq(song.chords[bar][0]), .03f, 1.2f, 2);
    if (j == 2 || j == 4)
        for (int k = 1; k < 3; k++)
            play(freq(song.chords[bar][k]), .026f, .7f, 1);
    if (round == 3 && j % 2 == 1)
        play(freq(song.chords[bar][(beat / 2) % 3] + 24), .03f, .8f, 1);
    beat = (beat + 1) % 192;
    stepClock += song.step;
}
void Mixer::produce(int16_t* samples, int count) {
    const unsigned word = params.load(std::memory_order_relaxed);
    const bool song = (word & 16) && !guest.load(std::memory_order_relaxed), sfx = word & 32;
    const int route = word & 15;
    unsigned r = read.load(std::memory_order_relaxed), w = write.load(std::memory_order_acquire);
    while (r != w) {
        auto e = queue[(r++) % slots];
        if (sfx)
            effect(e.sound, e.power, e.pitch);
    }
    read.store(r, std::memory_order_release);
    if (route != tune) {
        tune = route;
        beat = 0;
        stepClock = .3f;
    }
    constexpr float tick = 1.f / rate;
    float peak = 0;
    for (int j = 0; j < count; j++) {
        if (song) {
            if (stepClock <= 0)
                music(route);
            stepClock -= tick;
        }
        const float noise = rng.range(-1, 1);
        float sample = 0;
        for (auto& v : voices)
            if (v.life > 0) {
                if (v.delay > 0) {
                    v.delay -= tick;
                    continue;
                }
                const float t = 1 - v.life / v.duration;
                float wave = sinf(v.phase);
                if (v.timbre == 1) // Campanilla.
                    wave += (.42f * sinf(v.phase * 2) + .3f * sinf(v.phase * 4)) * (1 - t) * (1 - t);
                else if (v.timbre == 2) // Cuerda suave.
                    wave = .7f * wave + .3f * sinf(v.phase * 2) + .16f * sinf(v.phase * 3);
                else if (v.timbre == 3)
                    wave = .74f * (noise - lastNoise) + .26f * noise;
                const float attack = v.timbre == 2 ? 14 : 300;
                const float env = (1 - t) * (1 - t) * sat((v.duration - v.life) * attack);
                v.phase = wrap(v.phase + TAU * tick * std::max(20.f, v.pitch + v.slide * t));
                v.life -= tick;
                sample += wave * v.vol * env;
            }
        lastNoise = noise;
        float& e = echo[echoAt];
        const float wet = e;
        e = sample * .5f + wet * .36f;
        echoAt = (echoAt + 1) % echo.size();
        sample += wet * .42f;
        loud = approach(loud, sfx || song, tick / .008f);
        const float out = sample * 1.75f * loud;
        peak = std::max(peak, fabsf(out));
        samples[j] = int16_t(std::clamp(31200.f * out / (1 + .85f * fabsf(out)), -32767.f, 32767.f));
    }
    bool alive = peak > .0006f;
    for (const auto& v : voices)
        alive = alive || (v.life > 0 && loud > 0);
    tail.store(alive, std::memory_order_relaxed);
}
} // namespace magos
