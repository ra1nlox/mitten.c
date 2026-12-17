#pragma once

#include <stddef.h>
#include <stdint.h>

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

typedef enum {
  WAVE_SINE,
  WAVE_SQUARE,
  WAVE_TRIANGLE,
  WAVE_SAWTOOTH,
  WAVE_NOISE
} WaveType;

typedef enum {
  N_WHOLE = 1,
  N_HALF = 2,
  N_QUARTER = 4,
  N_EIGHT = 8,
  N_SIXTEENTH = 16,
} NoteDuration;

typedef enum {
  TM_DOTTED = 0,
  TM_STACCATO = 1
} TimeModifiers;

typedef struct {
  uint8_t N;
  uint8_t D;
} TimeSignature;

typedef struct {
  uint8_t *items;
  size_t count;
  size_t capacity;
} Samples;

typedef struct {
  int32_t *items;
  size_t count;
  size_t capacity;
} MixBuffer;

typedef struct {
  NoteName name;
  float frequency;
  uint8_t octave;

  NoteDuration duration;
  double amplitude;
  uint8_t time_mod_mask;
} Note;

typedef struct {
  Note *items;
  size_t count;
  size_t capacity;
} Chord;

typedef struct {
  Samples *items;
  size_t count;
  size_t capacity;

  WaveType wave_type;
} Track;

typedef struct {
  uint16_t channels_nr;
  uint32_t sample_rate;
  uint16_t bpm;
  TimeSignature sig;
} SongInfo;

typedef struct {
  Track* items;
  size_t count;
  size_t capacity;

  SongInfo info;
} Song;

typedef struct {
  char Riff[4]; // 4 bytes; RIFF
  uint32_t ChunkSize; // 4 bytes; "remaining file size in bytes"
  char FormatId[4]; // 4 bytes; WAVE
  char ChunkId[4]; // 4 bytes; "fmt "
  uint32_t Subchunk1Size;
  uint16_t AudioFormat; // 2 bytes; 0x0001 - PCM
  uint16_t NumChannels; // 2 bytes; 1 - mono, 2 - stereo
  uint32_t SampleRate; // 4 bytes; 44100
  uint32_t ByteRate; // 4 bytes; SampleRate * NumChannels * BitsPerSample / 8
  uint16_t BlockAlign; // 2 bytes; NumChannels * BitsPerSample / 8
  uint16_t BitsPerSample; // 2 bytes; 8, 16, 24 for PCM;
  char dataId[4]; // 4 bytes; "data"
  uint32_t Subchunk2Size;
} WavHeader;
