#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL.h>

#ifndef DEBUG
#define DEBUG 0
#endif

typedef struct {double phase;} EtatAudio;

int key_get(SDL_Scancode);
void rappel_audio(void *, Uint8 *, int);