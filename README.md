# Mitten — C Audio Library

## Overview

Mitten is a lightweight C library for generating simple musical compositions and exporting them as WAV audio files.

The library provides:
- Note and chord parsing from strings.
- Several waveform types.
- Sequential note arrangement within tracks.
- Simultaneous playback of multiple tracks.
- WAV file export using 8-bit PCM audio.

## Getting Started

### Song configuration

Every song contains a `SongInfo` structure that defines its audio and musical settings.

```c
typedef struct {
    uint16_t channels_nr;
    uint32_t sample_rate;
    uint16_t bpm;
    TimeSignature sig;
} SongInfo;
```

| Field | Description |
|---|---|
| `channels_nr` | Number of audio channels. (only mono is implemented, so use 1)) |
| `sample_rate` | Audio sample rate in Hz. |
| `bpm` | Tempo in beats per minute. |
| `sig` | Time signature. |

The time signature is represented by:

```c
typedef struct {
    uint8_t N;
    uint8_t D;
} TimeSignature;
```

For example, a 4/4 time signature can be initialized as:

```c
SongInfo info = {
    .channels_nr = 1,
    .sample_rate = 44100,
    .bpm = 120,
    .sig = { .N = 4, .D = 4 }
};
```

### Creating a song and a track

A `Song` contains multiple tracks. Each track has its own waveform type.

```c
Song song = {.info = info};

Track track = {
    .wave_type = WAVE_SINE
};
```

Available waveform types:

| Value | Description |
|---|---|
| `WAVE_SINE` | Sine wave |
| `WAVE_SQUARE` | Square wave |
| `WAVE_TRIANGLE` | Triangle wave |
| `WAVE_SAWTOOTH` | Sawtooth wave |
| `WAVE_NOISE` | Noise |

Add the track to the song:

```c
song_add_track(&song, track);
```

## API Reference

### Tracks

A `Track` represents a sequence of notes and chords using a single waveform type.

#### `track_add_note`

```c
void track_add_note(
    SongInfo info,
    Track *track,
    const char *str,
    double volume
);
```

Parses a note string, generates its audio samples using the track's waveform type, and appends those samples to the track.

Example:

```c
track_add_note(info, &track, "C4 4", 100);
track_add_note(info, &track, "E4 4", 100);
track_add_note(info, &track, "G4 4", 100);
```

Notes are appended sequentially. The second note begins after the first one ends.

Pauses can be inserted using `P`:

```c
track_add_note(info, &track, "P 4", 100);
```

#### `track_add_chord`

```c
void track_add_chord(
    SongInfo info,
    Track *track,
    const char *str,
    double volume
);
```

Parses a chord, generates its notes, mixes them together, normalizes the resulting samples, and appends the chord to the track.

Example:

```c
track_add_chord(info, &track, "C4 4|E4 4|G4 4", 100);
```

All notes in a chord are played simultaneously.

### Songs

#### `song_add_track`

```c
void song_add_track(Song *song, Track track);
```

Appends a track to a song.

Tracks are mixed together during WAV export, so they play simultaneously rather than sequentially.

### WAV Export

#### `write_wav_song`

```c
void write_wav_song(const char *path, Song *song);
```

Exports a song to a WAV file.

The function:
1. Calculates the length of the longest track.
2. Mixes all tracks together.
3. Normalizes the resulting audio.
4. Creates a WAV header.
5. Writes the audio data to the specified file.

Example:

```c
write_wav_song("output.wav", &song);
```

The current implementation writes 8-bit PCM audio.

## Data Types

### `NoteName`

```c
typedef enum {
    NOTE_C,
    NOTE_CS,
    NOTE_D,
    NOTE_DS,
    NOTE_E,
    NOTE_F,
    NOTE_FS,
    NOTE_G,
    NOTE_GS,
    NOTE_A,
    NOTE_AS,
    NOTE_B,
    NOTE_P
} NoteName;
```

Represents a musical note. `NOTE_P` represents a pause.

`*S` means 'sharp'.

### `NoteDuration`

```c
typedef enum {
    N_WHOLE = 1,
    N_HALF = 2,
    N_QUARTER = 4,
    N_EIGHT = 8,
    N_SIXTEENTH = 16
} NoteDuration;
```

Represents the duration of a note relative to the time signature.

### `TimeModifiers`

```c
typedef enum {
    TM_DOTTED = 0,
    TM_STACCATO = 1
} TimeModifiers;
```

Identifies supported note time modifiers. These values are used as bit positions in `Note.time_mod_mask`.

### `Note`

```c
typedef struct {
    NoteName name;
    float frequency;
    uint8_t octave;
    NoteDuration duration;
    double amplitude;
    uint8_t time_mod_mask;
} Note;
```

Stores the properties of a musical note.

### `Chord`

```c
typedef struct {
    Note *items;
    size_t count;
    size_t capacity;
} Chord;
```

A dynamically allocated collection of notes.

### `Samples`

```c
typedef struct {
    uint8_t *items;
    size_t count;
    size_t capacity;
} Samples;
```

Stores generated 8-bit audio samples.

### `Track`

```c
typedef struct {
    Samples *items;
    size_t count;
    size_t capacity;
    WaveType wave_type;
} Track;
```

A dynamically allocated collection of sample blocks with an associated waveform type.

The waveform type doesn't necessarily means that every sample represents the same waveform. You can change waveform type between adding notes/chords to the track.

### `Song`

```c
typedef struct {
    Track *items;
    size_t count;
    size_t capacity;
    SongInfo info;
} Song;
```

Contains all tracks and the song's audio configuration.

## Complete Example

```c
#define MITTEN_IMPLEMENTATION
#include "mitten.h"

int main(void) {
    Song song = {
        .info = {
            .channels_nr = 1,
            .sample_rate = 44100,
            .bpm = 120,
            .sig = { .N = 4, .D = 4 }
        }
    };

    Track melody = {
        .wave_type = WAVE_SINE
    };

    track_add_note(song.info, &melody, "C4 4", 100);
    track_add_note(song.info, &melody, "E4 4", 100);
    track_add_note(song.info, &melody, "G4 4", 100);
    track_add_note(song.info, &melody, "P 4", 100);

    song_add_track(&song, melody);

    Track bass = {
        .wave_type = WAVE_SQUARE
    };

    track_add_note(song.info, &bass, "C3 2", 80);
    track_add_note(song.info, &bass, "G3 2", 80);

    song_add_track(&song, bass);

    write_wav_song("output.wav", &song);

    return 0;
}
```

The example creates two tracks:
- A sine-wave melody.
- A square-wave bass line.

Both tracks are mixed together during export.

You can leave memory leaks, since the app terminates itself quite fast. The OS will handle memory cleaning.

