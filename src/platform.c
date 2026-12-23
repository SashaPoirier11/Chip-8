#include <platform.h>

// Renvoie le code héxa correspondant à la touche appuyée -1 sinon

int key_get(SDL_Scancode key) {
    switch (key) {
    case  SDL_SCANCODE_1:
        return 0x1;
        break;
    case  SDL_SCANCODE_2:
        return 0x2;
        break;
    case  SDL_SCANCODE_3:
        return 0x3;
        break;
    case  SDL_SCANCODE_4:
        return 0xC;
        break;
    case  SDL_SCANCODE_Q:
        return 0x4;
        break;
    case  SDL_SCANCODE_W:
        return 0x5;
        break;
    case  SDL_SCANCODE_E:
        return 0x6;
        break;
    case  SDL_SCANCODE_R:
        return 0xD;
        break;
    case  SDL_SCANCODE_A:
        return 0x7;
        break;
    case  SDL_SCANCODE_S:
        return 0x8;
        break;
    case  SDL_SCANCODE_D:
        return 0x9;
        break;
    case  SDL_SCANCODE_F:
        return 0xE;
        break;
    case  SDL_SCANCODE_Z:
        return 0xA;
        break;
    case  SDL_SCANCODE_X:
        return 0x0;
        break;
    case  SDL_SCANCODE_C:
        return 0xB;
        break;
    case  SDL_SCANCODE_V:
        return 0xF;
        break;
    default:
        return -1;
        break;
    }
}


// Génère un son

void rappel_audio(void *userdata, Uint8 *stream, int len) {
    EtatAudio *etat = (EtatAudio *)userdata;
    Sint16 *echantillons = (Sint16 *)stream;
    int nombre = len / 2;
    int i;

    for (i = 0; i < nombre; i++) {
        if (etat->phase < 0.5) {
            echantillons[i] = 3000;
        } else {
            echantillons[i] = -3000;
        }

        etat->phase += 440.0 / 44100.0;
        if (etat->phase >= 1.0) {
            etat->phase -= 1.0;
        }
    }
}