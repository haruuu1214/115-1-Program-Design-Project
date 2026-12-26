/*
 * audio.c - see audio.h.
 *
 * A sound is a list of notes. For each note we compute samples of a square,
 * triangle or noise wave and fade them out, like an old game console.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "audio.h"

#include "raylib.h"

#include <math.h>
#include <stdlib.h>

#define SAMPLE_RATE 22050

typedef enum WaveShape { SHAPE_SQUARE, SHAPE_TRIANGLE, SHAPE_NOISE } WaveShape;

typedef struct Note {
    int pitch;          /* semitones above/below A4 (440 Hz) */
    float seconds;
} Note;

#define REST (-100)     /* a pitch that means "silence" */

struct Audio {
    bool ready;         /* false when the computer has no sound device */
    bool muted;
    Sound sounds[SOUND_COUNT];
    Sound music;
};

/* ---- Wave calculation ------------------------------------------------------------ */

/* `phase` runs from 0 to 1 within one period of the wave. */
static float shape_value(WaveShape shape, float phase)
{
    switch (shape) {
    case SHAPE_SQUARE:   return phase < 0.5f ? 1.0f : -1.0f;
    case SHAPE_TRIANGLE: return 4.0f * fabsf(phase - 0.5f) - 1.0f;
    default:             return (float)rand() / (float)RAND_MAX * 2.0f - 1.0f;
    }
}

/* Adds one note to `samples`, starting at `start` and never passing `total`. */
static void add_note(float *samples, int total, int start, Note note,
                     WaveShape shape, float volume)
{
    if (note.pitch == REST) return;
    float frequency = 440.0f * powf(2.0f, (float)note.pitch / 12.0f);
    int length = (int)(note.seconds * SAMPLE_RATE);
    float phase = 0.0f;

    for (int i = 0; i < length && start + i < total; i++) {
        float progress = (float)i / (float)length;
        float fade = (1.0f - progress) * (1.0f - progress);
        float attack = i < 60 ? (float)i / 60.0f : 1.0f;    /* avoids clicks */
        samples[start + i] += shape_value(shape, phase) * fade * attack * volume;
        phase += frequency / SAMPLE_RATE;
        phase -= floorf(phase);
    }
}

/* Converts the samples to 16 bit and hands them to raylib. */
static Sound samples_to_sound(const float *samples, int total)
{
    Sound sound = {0};
    short *data = malloc((size_t)total * sizeof *data);
    if (data == NULL) return sound;
    for (int i = 0; i < total; i++) {
        float value = samples[i];
        if (value > 1.0f) value = 1.0f;
        if (value < -1.0f) value = -1.0f;
        data[i] = (short)(value * 32000.0f);
    }
    Wave wave = {
        .frameCount = (unsigned int)total,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 16,
        .channels = 1,
        .data = data,
    };
    sound = LoadSoundFromWave(wave);    /* makes its own copy */
    free(data);
    return sound;
}

static Sound make_sound(const Note *notes, int count, WaveShape shape, float volume)
{
    Sound sound = {0};
    float seconds = 0.0f;
    for (int i = 0; i < count; i++) seconds += notes[i].seconds;
    int total = (int)(seconds * SAMPLE_RATE);

    float *samples = calloc((size_t)total, sizeof *samples);
    if (samples == NULL) return sound;
    float time = 0.0f;
    for (int i = 0; i < count; i++) {
        add_note(samples, total, (int)(time * SAMPLE_RATE), notes[i], shape, volume);
        time += notes[i].seconds;
    }
    sound = samples_to_sound(samples, total);
    free(samples);
    return sound;
}

/* ---- Music ------------------------------------------------------------------------- */

/* Eight bars over the chords Am F C G; the melody walks through chord tones. */
static Sound make_music(void)
{
    enum { BARS = 8, STEPS = 8 };
    static const int roots[4] = {-12, -16, -9, -14};
    static const int thirds[4] = {3, 4, 4, 4};
    static const int melody[BARS][STEPS] = {
        /* 0 = root, 1 = third, 2 = fifth, 3 = octave, -1 = rest */
        {0, -1, 1, 2, -1, 2, 3, -1}, {2, -1, 1, 0, -1, 1, 2, -1},
        {0, 1, 2, -1, 3, -1, 2, 1},  {2, -1, 2, 1, -1, 0, 1, -1},
        {3, -1, 2, 1, -1, 2, 3, -1}, {3, 2, 1, -1, 0, -1, 1, 2},
        {0, -1, 2, -1, 3, 2, 1, -1}, {2, 1, 0, -1, 1, -1, 2, -1},
    };
    const float step = 0.19f;
    Sound sound = {0};
    int total = (int)(BARS * STEPS * step * SAMPLE_RATE);
    float *samples = calloc((size_t)total, sizeof *samples);
    if (samples == NULL) return sound;

    for (int bar = 0; bar < BARS; bar++) {
        int root = roots[bar % 4];
        const int chord[4] = {root, root + thirds[bar % 4], root + 7, root + 12};
        for (int i = 0; i < STEPS; i++) {
            int start = (int)((float)(bar * STEPS + i) * step * SAMPLE_RATE);
            if (i % 2 == 0)
                add_note(samples, total, start, (Note){root - 12, step * 1.8f},
                         SHAPE_TRIANGLE, 0.30f);
            if (i % 4 == 2)
                add_note(samples, total, start, (Note){0, 0.04f}, SHAPE_NOISE, 0.08f);
            if (melody[bar][i] >= 0)
                add_note(samples, total, start,
                         (Note){chord[melody[bar][i]] + 12, step * 1.5f},
                         SHAPE_SQUARE, 0.09f);
        }
    }
    sound = samples_to_sound(samples, total);
    free(samples);
    return sound;
}

/* ---- Sound effects ------------------------------------------------------------------- */

#define COUNT_OF(array) ((int)(sizeof(array) / sizeof((array)[0])))

static void make_effects(Audio *audio)
{
    const Note click[] = {{12, 0.05f}};
    const Note eat[] = {{7, 0.05f}, {14, 0.09f}};
    const Note golden[] = {{12, 0.06f}, {16, 0.06f}, {19, 0.06f}, {24, 0.18f}};
    const Note booster[] = {{0, 0.06f}, {5, 0.06f}, {9, 0.06f}, {12, 0.06f}, {17, 0.2f}};
    const Note teleport[] = {{24, 0.04f}, {17, 0.04f}, {10, 0.04f}, {17, 0.04f}, {24, 0.1f}};
    const Note crash[] = {{0, 0.35f}};
    const Note over[] = {{3, 0.18f}, {0, 0.18f}, {-4, 0.18f}, {-9, 0.6f}};
    const Note clear[] = {{3, 0.1f}, {7, 0.1f}, {10, 0.1f}, {15, 0.2f}, {10, 0.1f}, {15, 0.45f}};
    const Note trap[] = {{-5, 0.07f}, {2, 0.07f}, {7, 0.07f}, {14, 0.2f}};

    Sound *s = audio->sounds;
    s[SOUND_CLICK] = make_sound(click, COUNT_OF(click), SHAPE_SQUARE, 0.15f);
    s[SOUND_EAT] = make_sound(eat, COUNT_OF(eat), SHAPE_SQUARE, 0.25f);
    s[SOUND_GOLDEN] = make_sound(golden, COUNT_OF(golden), SHAPE_SQUARE, 0.25f);
    s[SOUND_BOOSTER] = make_sound(booster, COUNT_OF(booster), SHAPE_TRIANGLE, 0.6f);
    s[SOUND_TELEPORT] = make_sound(teleport, COUNT_OF(teleport), SHAPE_TRIANGLE, 0.5f);
    s[SOUND_CRASH] = make_sound(crash, COUNT_OF(crash), SHAPE_NOISE, 0.4f);
    s[SOUND_GAME_OVER] = make_sound(over, COUNT_OF(over), SHAPE_SQUARE, 0.25f);
    s[SOUND_LEVEL_CLEAR] = make_sound(clear, COUNT_OF(clear), SHAPE_SQUARE, 0.25f);
    s[SOUND_TRAP] = make_sound(trap, COUNT_OF(trap), SHAPE_TRIANGLE, 0.6f);
}

/* ---- Public functions ------------------------------------------------------------------ */

Audio *audio_create(void)
{
    Audio *audio = calloc(1, sizeof *audio);
    if (audio == NULL) return NULL;
    InitAudioDevice();
    audio->ready = IsAudioDeviceReady();
    if (audio->ready) {
        make_effects(audio);
        audio->music = make_music();
    }
    return audio;
}

void audio_destroy(Audio *audio)
{
    if (audio == NULL) return;
    if (audio->ready) {
        for (int i = 0; i < SOUND_COUNT; i++) UnloadSound(audio->sounds[i]);
        UnloadSound(audio->music);
        CloseAudioDevice();
    }
    free(audio);
}

void audio_play(Audio *audio, SoundId id)
{
    if (audio->ready) PlaySound(audio->sounds[id]);
}

void audio_update_music(Audio *audio, bool in_menu, bool fast)
{
    if (!audio->ready) return;
    SetSoundVolume(audio->music, in_menu ? 0.4f : 1.0f);
    SetSoundPitch(audio->music, fast ? 1.25f : 1.0f);
    if (!IsSoundPlaying(audio->music)) PlaySound(audio->music);
}

void audio_toggle_mute(Audio *audio)
{
    audio->muted = !audio->muted;
    if (audio->ready) SetMasterVolume(audio->muted ? 0.0f : 1.0f);
}

bool audio_is_muted(const Audio *audio) { return audio->muted; }
