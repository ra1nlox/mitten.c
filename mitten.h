#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <string.h>

#define NOB_IMPLEMENTATION
#include "thirdparty/nob.h"

// PARTS OF MITTEN
#include "include/types.h"
#include "include/parser.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// DEFINITIONS

// Note methods

Note get_note(NoteName name, uint8_t octave, NoteDuration duration, double volume, uint8_t mask);

// Idk how else to pass filename and line number. This crutch works good enough.
Note parse_note_raw(const char* file, int line, const char *note_str, double volume);
Chord parse_chord_raw(const char* file, int line, const char *chord_str, double volume);

#define parse_note(note_str, volume)                    \
  parse_note_raw(__FILE__, __LINE__, note_str, volume)

#define parse_chord(chord_str, volume)                    \
  parse_chord_raw(__FILE__, __LINE__, chord_str, volume)

// Wave methods

Samples generate_pause(SongInfo info, Note pause);
Samples generate_sine(SongInfo info, Note note);
Samples generate_square(SongInfo info, Note note);
Samples generate_triangle(SongInfo info, Note note);
Samples generate_sawtooth(SongInfo info, Note note);
Samples generate_noise(SongInfo info, double amplitude, NoteDuration duration);

// Samples methods

// adds contents of samples2 to samples1
void samples_mix_buffer(MixBuffer *buffer, Samples *s1);
void samples_mix(Samples *s1, Samples *s2);
void samples_pad_left(Samples *samples, size_t target_amount);
void samples_pad_right(Samples *samples, size_t target_amount);
void samples_concat(Samples *dest, const Samples *src);
Samples mix_buffer_normalize(const MixBuffer *buffer);
void mix_buffer_init(MixBuffer *buffer, size_t size);

// Track methods

void track_add_note_raw(const char *file, int line, SongInfo info, Track *track, const char *str, double volume);
#define track_add_note(info, track, str, volume)                  \
  track_add_note_raw(__FILE__, __LINE__, info, track, str, volume)

void track_add_chord_raw(const char *file, int line, SongInfo info, Track *track, const char *str, double volum);
#define track_add_chord(info, track, str, volume)                   \
  track_add_chord_raw(__FILE__, __LINE__, info, track, str, volume)

Samples track_to_samples(Track *track);

// Song methods

size_t song_get_max_track_length(Song *song);
void song_add_track(Song *song, Track track);
uint32_t song_get_size(Song *song);

// File methods

WavHeader create_wav_header(Song *song);
FILE* create_wav_file(const char *path);
void write_wav_header(FILE *file, WavHeader *header);
void write_wav_song(const char *path, Song *song);

#ifdef MITTEN_IMPLEMENTATION

// Note methods

Note get_note(NoteName name, uint8_t octave, NoteDuration duration, double volume, uint8_t mask) {
  Note note = {.name = name, .octave = octave, .duration = duration, .amplitude = 127.0 * volume / 100.0, .time_mod_mask = mask};
  int midi_note;
  switch (name) {
  case NOTE_C:
    midi_note = 60 + (octave - 4) * 12;
    break;
  case NOTE_CS:
    midi_note = 61 + (octave - 4) * 12;
    break;
  case NOTE_D:
    midi_note = 62 + (octave - 4) * 12;
    break;
  case NOTE_DS:
    midi_note = 63 + (octave - 4) * 12;
    break;
  case NOTE_E:
    midi_note = 64 + (octave - 4) * 12;
    break;
  case NOTE_F:
    midi_note = 65 + (octave - 4) * 12;
    break;
  case NOTE_FS:
    midi_note = 66 + (octave - 4) * 12;
    break;
  case NOTE_G:
    midi_note = 67 + (octave - 4) * 12;
    break;
  case NOTE_GS:
    midi_note = 68 + (octave - 4) * 12;
    break;
  case NOTE_A:
    midi_note = 69 + (octave - 4) * 12;
    break;
  case NOTE_AS:
    midi_note = 70 + (octave - 4) * 12;
    break;
  case NOTE_B:
    midi_note = 71 + (octave - 4) * 12;
    break;
  case NOTE_P:
    note.frequency = 0;
    note.amplitude = 128;
    return note;
  }

  note.frequency = 440.0 * pow(2.0, (midi_note - 69) / 12.0);
  return note;
}

Note parse_note_raw(const char* file, int line, const char *note_str, double volume) {
  /*
    Little introduction to note notation (and this parser is basically it's interpretter)
    A note string representations is something like 'C4 4'
    The first part *before* the space delimiter is the note's name and octave e.g C4 C#3 G5 Ab2
    Note: Do not confuse it with chord notation.
    The second part *after* the space delimiter is the duration. E.g. 1 2 4 8 16
    Note: The '1/' part is presumed.
    TBA: add support for longer notes.

    NOTE: P is a pause. you can't specify an octave, but why would you?

    SYNTAX:
    Note: [C, D, E, F, G, A, B]
    Note modifiers: [#, b]
    Octave: [0-9]
    Time: [1, 2, 4, 8, 16]
    Time modifier: ['.', 's']
  */

  Note note = {0};
  StringArray note_parts = {0};
  // TODO: think of something better than returning an empty structure.
  char *error_msg;
  if (strlen(note_str) == 0) {
    error_msg = "Note string is empty";
    goto note_parse_error;
  }

  // Tokenize this bih
  char *note_ir = strdup(note_str);
  char *saveptr;
  char *token = strtok_r(note_ir, " ", &saveptr);

  while (token != NULL) {
    da_append(&note_parts, strdup(token));
    token = strtok_r(NULL, " ", &saveptr);
  }

  free(note_ir);

  if (note_parts.count != 2) {
    error_msg = "Note string doesn't containt note duration (probably)";
    goto note_parse_error;
  }

  // logically - first part is the note name, modifier, and octave
  // second part is solely duration (+modifier, but that will be added later)

  NoteName name;
  NoteName old_name;
  uint8_t octave = 0;
  NoteDuration duration;
  uint8_t mask = 0;
  // The offset helps determining if it's a main note or an altered note. If it's altered, then the whole string parsing should be

  char *temp_str = calloc(1, 8);
  for (size_t i = 0; i < note_parts.count; ++i) {
    strcat(temp_str, note_parts.items[i]);
    free(note_parts.items[i]);
  }
  da_free(note_parts);

  Parser parser = {.state = NOTE, .str = sv_from_cstr(temp_str)};
  while (parser.state != NONE) {
    switch (parser.state) {
    case NOTE:
      switch (parser.str.data[0]) {
      case 'C':
        name = NOTE_C;
        old_name = NOTE_C;
        break;
      case 'D':
        name = NOTE_D;
        old_name = NOTE_D;
        break;
      case 'E':
        name = NOTE_E;
        old_name = NOTE_E;
        break;
      case 'F':
        name = NOTE_F;
        old_name = NOTE_F;
        break;
      case 'G':
        name = NOTE_G;
        old_name = NOTE_G;
        break;
      case 'A':
        name = NOTE_A;
        old_name = NOTE_A;
        break;
      case 'B':
        name = NOTE_B;
        old_name = NOTE_B;
        break;
      case 'P':
        name = NOTE_P;
        old_name = NOTE_P;
        break;
      default:
        error_msg = "Invalid note";
        goto note_parse_error;
        break;
      }
      sv_chop_left(&parser.str, 1);
      parser.state = NOTE_MODIFIER;
      break;

    case NOTE_MODIFIER:
      switch (parser.str.data[0]) {
      case 'b':
        name = (name + 11) % 12;
        if (abs((int)old_name - (int)name) > 1)
          octave += -1;
        sv_chop_left(&parser.str, 1);
        break;
      case '#':
        name = (name + 1) % 12;
        if ((int)old_name - (int)name < -1)
          octave += 1;
        sv_chop_left(&parser.str, 1);
        break;
      default:
        break;
      }
      parser.state = OCTAVE;
      break;

    case OCTAVE:
      if (!isdigit(parser.str.data[0]) && name != NOTE_P) {
        error_msg = "Invalid octave";
        goto note_parse_error;
      }
      if (name == NOTE_P) {
        octave = 0;
      } else {
        octave += parser.str.data[0] - '0';
        sv_chop_left(&parser.str, 1);
      }
      parser.state = TIME;
      break;

    case TIME:
      if (!isdigit(parser.str.data[0])) {
        error_msg = "Invalid note duration";
        goto note_parse_error;
      } else {
        if (parser.str.data[0] == '1') {
          if (parser.str.count > 1 && parser.str.data[1] == '6') {
            duration = 16;
            sv_chop_left(&parser.str, 2);
          } else {
            duration = 1;
            sv_chop_left(&parser.str, 1);
          }
        } else {
          duration = atoi(&parser.str.data[0]);
          sv_chop_left(&parser.str, 1);
        }
        if (duration != 1 && duration != 2 && duration != 4 && duration != 8 &&
            duration != 16) {
          error_msg = "Invalid note duration. Must be 1, 2, 4, 8 or 16";
          goto note_parse_error;
        }
      }
      parser.state = TIME_MODIFIER;
      break;

    case TIME_MODIFIER:
      while (parser.str.count != 0) {
        char tok = parser.str.data[0];
        switch (tok) {
        case '.':
          mask = mask | (1 << TM_DOTTED);
          sv_chop_left(&parser.str, 1);
          break;
        case 's':
          mask = mask | (1 << TM_STACCATO);
          sv_chop_left(&parser.str, 1);
          break;
        default:
          sv_chop_left(&parser.str, 1);
          break;
        }
      }
      parser.state = NONE;
      break;

    case NONE:
      break;
    }
  }

  note = get_note(name, octave, duration, volume, mask);
  /* printf("Note:\n\tname = %d\n\toctave = %d\n\tduration = %d\n\tvolume = %f\n\tmask = %b\n", note.name, note.octave, note.duration, note.amplitude, note.time_mod_mask); */
  free(temp_str);
  return note;

note_parse_error:
  nob_log(NOB_ERROR, "There is something wrong with the note string in: %s:%d at: %s", file, line, error_msg);
  note.frequency = -1;
  return note;
}

Chord parse_chord_raw(const char* file, int line, const char *chord_str, double volume) {
  /*
    Little introduction to chord notation (and this parser is basically it's interpretter)
    A chord string representations is something like 'C', 'Cm', 'A7', 'Bbm', 'G5', 'Em', 'Cmaj7', etc.
    First character (or two) is always the root note.
    If nothing else is specified then it is the major triad.
    Then go the specifiers: m, 5, aug, dim,
    Then go additional specifiers 7, m7, maj7, sus2, sus4, add9, add11, add13

    NEW PLAN: just list notes. Parsing chord expressions is exhausting.
    Chord string is just a list of notes now: "C4|E4|G4" is C major, and so on. This way the user gains more control.
    You can also specify now duration of every note separately: "C4 2|E4 4|G4 8" is a valid chord representation.
  */

  Chord chord = {0};
  // TODO: think of something better than returning an empty structure.
  char *error_msg;
  if (strlen(chord_str) == 0) {
    error_msg = "Chord string is empty";
    goto chord_parse_error;
  }

  char *saveptr;

  // Since we are passing a string literal, it can't be modified. We need to dup the string and then free it.
  char *chord_strcpy = strdup(chord_str);
  char *tok = strtok_r(chord_strcpy, "|", &saveptr);

  while (tok != NULL) {
    Note note = parse_note(tok, volume);
    if (note.amplitude == 0.0) {
      error_msg = "Error parsing a note";
    }

    da_append(&chord, note);

    tok = strtok_r(NULL, "|", &saveptr);
  }

  free(chord_strcpy);
  return chord;

chord_parse_error:
  nob_log(NOB_ERROR, "There is something wrong with the chord string in: %s:%d at: %s", file, line, error_msg);
  return chord;
}

// Wave methods

Samples generate_pause(SongInfo info, Note pause) {
  Samples samples = {0};

  double secs = (60.0/info.bpm) * ( (double) info.sig.D / pause.duration);
  size_t total_samples = secs * info.sample_rate;

  for (size_t i = 0; i < total_samples; i++) {
    // 128 amplitude is the middle of 0-255 range, since it should be just silence
    da_append(&samples, (uint8_t)128.0);
  }
  return samples;
}

Samples generate_sine(SongInfo info, Note note) {
  Samples samples = {0};

  double secs = (60.0/info.bpm) * ( (double) info.sig.D / note.duration);
  size_t total_samples = secs * info.sample_rate;

  for (size_t i = 0; i < total_samples; i++) {
    double time = (double)i / info.sample_rate;
    da_append(&samples, (uint8_t)(128.0 + note.amplitude * sin(2.0 * M_PI * note.frequency * time)));
  }
  return samples;
}

Samples generate_square(SongInfo info, Note note) {
  Samples samples = {0};

  double secs = (60.0/info.bpm) * ( (double) info.sig.D / note.duration);
  size_t total_samples = (size_t) secs * info.sample_rate;

  for (size_t i = 0; i < total_samples; i++) {
    double time = (double)i / info.sample_rate;
    double wave = sin(2.0 * M_PI * note.frequency * time);
    uint8_t sample = wave >= 0.0
      ? 128 + note.amplitude
      : 128 - note.amplitude;
    da_append(&samples, sample);
  }
  return samples;
}

Samples generate_triangle(SongInfo info, Note note) {
  Samples samples = {0};

  double secs = (60.0/info.bpm) * ( (double) info.sig.D / note.duration);
  size_t total_samples = (size_t) secs * info.sample_rate;

  for (size_t i = 0; i < total_samples; i++) {
    double time = (double)i / info.sample_rate;
    uint8_t sample = (uint8_t)(128.0 + note.amplitude * asin(sin(2.0 * M_PI * note.frequency * time)));
    da_append(&samples, sample);
  }
  return samples;
}

Samples generate_sawtooth(SongInfo info, Note note) {
  Samples samples = {0};

  double secs = (60.0/info.bpm) * ( (double) info.sig.D / note.duration);
  size_t total_samples = (size_t) secs * info.sample_rate;

  for (size_t i = 0; i < total_samples; i++) {
    uint8_t sample = (uint8_t) note.amplitude * (2.0 * fmod((double) i * note.frequency / info.sample_rate, 1.0)) - 1;
    da_append(&samples, sample);
  }
  return samples;
}

Samples generate_noise(SongInfo info, double amplitude, NoteDuration duration) {
  Samples samples = {0};
  amplitude = 127.0 * amplitude / 100;

  double secs = (60.0/info.bpm) * ( (double) info.sig.D / duration);
  size_t total_samples = (size_t) secs * info.sample_rate;

  for (size_t i = 0; i < total_samples; i++) {
    uint8_t sample = (uint8_t) (rand() % (int) ((2 * amplitude + 1) - amplitude));
    da_append(&samples, sample);
  }
  return samples;
}

// Sample methods

void samples_mix_buffer(MixBuffer *buffer, Samples *s1) {
  for (size_t i = 0; i < s1->count; ++i) {
        buffer->items[i] += (int32_t)s1->items[i] - 128;
  }
}

void samples_mix(Samples *s1, Samples *s2) {
  if (s1->count < s2->count) {
    nob_log(NOB_INFO, "s1 is smaller than s2. Padding s1 to right...");
    samples_pad_right(s1, s2->count);
  }

  for (size_t i = 0; i < s2->count; ++i) {
        int mixed = (int)s1->items[i] +
                    (int)s2->items[i] - 128;

        if (mixed > 255) mixed = 255;
        if (mixed < 0) mixed = 0;

        s1->items[i] = (uint8_t)mixed;
    }
}


void samples_pad_left(Samples *samples, size_t target_amount) {
  size_t old_count = samples->count;
  samples_pad_right(samples, target_amount);

  size_t difference = target_amount - old_count;

  for (int i = old_count; i >= 0; --i) {
    samples->items[i + difference] = samples->items[i];
    samples->items[i] = 128;
  }
}

void samples_pad_right(Samples *samples, size_t target_amount) {
  if (samples->count >= target_amount) {
    nob_log(NOB_WARNING, "Target amount below or equals samples count");
    return;
  }
  for (size_t i = samples->count; i < target_amount; ++i) {
    da_append(samples, (uint8_t) 128);
  }
}

void samples_concat(Samples *dest, const Samples *src) {
    for (size_t i = 0; i < src->count; ++i) {
        da_append(dest, src->items[i]);
    }
}

Samples mix_buffer_normalize(const MixBuffer *buffer) {
  Samples result = {0};
  int32_t max_amplitude = 0;

  for (size_t i = 0; i < buffer->count; ++i) {
    int32_t amplitude = abs(buffer->items[i]);

    if (amplitude > max_amplitude) {
      max_amplitude = amplitude;
    }
  }

  for (size_t i = 0; i < buffer->count; ++i) {
    int32_t sample = 128;

    if (max_amplitude != 0) {
      sample += (int32_t)(
        (double)buffer->items[i] * 127.0 / max_amplitude
        );
    }

    nob_da_append(&result, (uint8_t)sample);
  }

  return result;
}

void mix_buffer_init(MixBuffer *buffer, size_t size) {
    nob_da_reserve(buffer, size);

    for (size_t i = 0; i < size; ++i) {
        buffer->items[i] = 0;
    }

    buffer->count = size;
}


// Track methods

void track_add_note_raw(const char *file, int line, SongInfo info, Track *track, const char *str, double volume) {
  char *error_msg;
  Note note = parse_note(str, volume);
  if (note.frequency == -1) {
    error_msg = "Error while parsing note for track";
    goto track_add_note_error;
  }

  Samples samples;
  if (note.name == NOTE_P) {
    samples = generate_pause(info, note);
    da_append(track, samples);
    return;
  }
  switch (track->wave_type) {
  case WAVE_SINE:
    samples = generate_sine(info, note);
    break;
  case WAVE_SQUARE:
    samples = generate_square(info, note);
    break;
  case WAVE_TRIANGLE:
    samples = generate_triangle(info, note);
    break;
  case WAVE_SAWTOOTH:
    samples = generate_sawtooth(info, note);
    break;
  case WAVE_NOISE:
    samples = generate_noise(info, note.amplitude, note.duration);
    break;
  }

  da_append(track, samples);

  return;

track_add_note_error:
  nob_log(NOB_ERROR, "There is something wrong with adding a note to a track in: %s:%d at: %s", file, line, error_msg);
  return;
}

void track_add_chord_raw(const char *file, int line, SongInfo info, Track *track, const char *str, double volume) {
  char *error_msg;
  Chord chord = parse_chord(str, volume);
  if (chord.count == 0) {
    error_msg = "Error while parsing chord for track";
    goto track_add_note_error;
  }

  size_t max_duration = 0;
  for (size_t n = 0; n < chord.count; ++n) {
    if (chord.items[n].duration > max_duration) {
      max_duration = chord.items[n].duration;
    }
  }

  double secs = (60.0/info.bpm) * ( (double) info.sig.D / max_duration);
  size_t total_samples = (size_t) secs * info.sample_rate;

  MixBuffer buffer = {0};
  mix_buffer_init(&buffer, total_samples);

  for (size_t n = 0; n < chord.count; ++n) {
    Note note = chord.items[n];
    Samples note_samples;
    switch (track->wave_type) {
    case WAVE_SINE:
      note_samples = generate_sine(info, note);
      break;
    case WAVE_SQUARE:
      note_samples = generate_square(info, note);
      break;
    case WAVE_TRIANGLE:
      note_samples = generate_triangle(info, note);
      break;
    case WAVE_SAWTOOTH:
      note_samples = generate_sawtooth(info, note);
      break;
    case WAVE_NOISE:
      note_samples = generate_noise(info, note.amplitude, note.duration);
      break;
    }
    samples_mix_buffer(&buffer, &note_samples);
  }

  Samples samples = mix_buffer_normalize(&buffer);
  da_free(buffer);

  da_append(track, samples);

  return;

track_add_note_error:
  nob_log(NOB_ERROR, "There is something wrong with adding a chord to a track in: %s:%d at: %s", file, line, error_msg);
  return;
}

Samples track_to_samples(Track *track) {
  Samples result = {0};

  for (size_t i = 0; i < track->count; ++i) {
    samples_concat(&result, &track->items[i]);
  }

  return result;
}

// Song methods

size_t song_get_max_track_length(Song *song) {
    size_t max_length = 0;

    for (size_t i = 0; i < song->count; ++i) {
        Samples track_samples = track_to_samples(&song->items[i]);

        if (track_samples.count > max_length) {
            max_length = track_samples.count;
        }

        da_free(track_samples);
    }

    return max_length;
}

void song_add_track(Song *song, Track track) {
  da_append(song, track);
}

uint32_t song_get_size(Song *song) {
  uint64_t size_inter = 0;
  for (size_t track = 0; track < song->count; ++track) {
    Track *t = &song->items[track];
    for(size_t samples = 0; samples < t->count; ++samples) {
      Samples *s = &t->items[samples];
      size_inter += s->count;
    }
  }

  if (size_inter >= pow(2, 32) - 1) {
    nob_log(NOB_ERROR, "File size is too big. WAV supports only 32 bits integer file size.");
  }

  return (uint32_t) size_inter;
}

// File methods

WavHeader create_wav_header(Song *song) {
  WavHeader header = {0};

  memcpy(header.Riff, "RIFF", 4);
  header.ChunkSize = (uint32_t) 36;
  memcpy(header.FormatId, "WAVE", 4);
  memcpy(header.ChunkId, "fmt ", 4);
  header.Subchunk1Size = (uint32_t) 16;
  header.AudioFormat = (uint16_t) 1;
  header.NumChannels = song->info.channels_nr;
  header.SampleRate = song->info.sample_rate;
  header.ByteRate = (uint32_t) song->info.sample_rate * song->info.channels_nr;
  header.BlockAlign = (uint16_t) song->info.channels_nr;
  header.BitsPerSample = (uint16_t) 8;
  memcpy(header.dataId, "data", 4);
  header.Subchunk2Size = song->count;

  return header;
}

FILE* create_wav_file(const char *path) {
  FILE *file = fopen(path, "wb");
  if (!file) {
    nob_log(NOB_ERROR, "Failed to create a file...");
    return NULL;
  }

  return file;
}

void write_wav_header(FILE *file, WavHeader *header) {
  fwrite(&header->Riff,          4, 1, file);
  fwrite(&header->ChunkSize,     4, 1, file);
  fwrite(&header->FormatId,      4, 1, file);
  fwrite(&header->ChunkId,       4, 1, file);
  fwrite(&header->Subchunk1Size, 4, 1, file);
  fwrite(&header->AudioFormat,   2, 1, file);
  fwrite(&header->NumChannels,   2, 1, file);
  fwrite(&header->SampleRate,    4, 1, file);
  fwrite(&header->ByteRate,      4, 1, file);
  fwrite(&header->BlockAlign,    2, 1, file);
  fwrite(&header->BitsPerSample, 2, 1, file);
  fwrite(&header->dataId,        4, 1, file);
  fwrite(&header->Subchunk2Size, 4, 1, file);
}

void write_wav_song(const char *path, Song *song) {
  WavHeader header = create_wav_header(song);
  FILE* file = create_wav_file(path);
  if (file == NULL) {
    return;
  }

  size_t mixbuffer_size = song_get_max_track_length(song);
  MixBuffer mbuf = {0};
  mix_buffer_init(&mbuf, mixbuffer_size);

  for (size_t track = 0; track < song->count; ++track) {
    Track *t = &song->items[track];
    Samples s = track_to_samples(t);
    samples_mix_buffer(&mbuf, &s);
    da_free(s);
  }
  Samples final_samples = mix_buffer_normalize(&mbuf);

  header.ChunkSize += final_samples.count;
  header.Subchunk2Size = final_samples.count;

  write_wav_header(file, &header);

  size_t written_count = fwrite(final_samples.items, sizeof(uint8_t), final_samples.count, file);

  if (written_count != final_samples.count) {
    nob_log(NOB_ERROR, "Something happened while writing to the file...");
  }

  fclose(file);
}

#endif // MITTEN_IMPLEMENTATION
