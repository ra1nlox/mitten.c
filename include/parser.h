#pragma once

#include <stdlib.h>
#include <stddef.h>

typedef struct {
  char **items;
  size_t count;
  size_t capacity;
} StringArray;

typedef enum {
  NONE = 0,
  NOTE = 1,
  NOTE_MODIFIER = 2,
  OCTAVE = 3,
  TIME = 4,
  TIME_MODIFIER = 5
} ParserState;

typedef struct {
  ParserState state;
  String_View str;
} Parser;
