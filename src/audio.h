/*
 * audio.h - all sound effects and the background music.
 *
 * There are no sound files: every sound is calculated as a wave when the
 * program starts (see audio.c).
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

typedef enum SoundId {
    SOUND_CLICK,
    SOUND_EAT,
    SOUND_GOLDEN,
    SOUND_BOOSTER,
    SOUND_TELEPORT,
    SOUND_CRASH,
    SOUND_GAME_OVER,
    SOUND_LEVEL_CLEAR,
    SOUND_TRAP,
    SOUND_COUNT
} SoundId;

typedef struct Audio Audio;     /* details are private to audio.c */

Audio *audio_create(void);
void audio_destroy(Audio *audio);
void audio_play(Audio *audio, SoundId id);

/* Call once per frame: restarts the music when it ends. It is quieter in menus
 * and faster during a Speed Booster. */
void audio_update_music(Audio *audio, bool in_menu, bool fast);

void audio_toggle_mute(Audio *audio);
bool audio_is_muted(const Audio *audio);

#endif
