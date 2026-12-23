#include <stdio.h>
#include <stdlib.h>
#include <chip8.h>
#include <platform.h>
#include <time.h>
#include <SDL2/SDL.h>






int main(int argc, char *argv[]) {
    SDL_Window *fenetre = NULL;
    SDL_Renderer *rendu = NULL;
    SDL_Event evenement;

    EtatAudio etat = {0.0};
    SDL_AudioSpec voulu = {0};
    SDL_AudioSpec obtenu = {0};
    SDL_AudioDeviceID peripherique;

    int status = 1;
    MEMORY_Type memory = {0};
    voulu.freq = 44100;              // échantillons par seconde 
    voulu.format = AUDIO_S16SYS;     // chaque échantillon : entier signé 16 bits 
    voulu.channels = 1;              // mono, un seul canal
    voulu.samples = 1024;            // taille du tampon demandé à chaque rappel
    voulu.callback = rappel_audio;    // ta fonction qui remplit le tampon 
    voulu.userdata = &etat;          // pointeur transmis à ta fonction 


    srand((unsigned int) time(NULL));
    init_memory(&memory);
    
    if(argc != 2) {
        fprintf(stderr, "Nombre d'argument non correct ./chip8 nom_de_la_ROM \n");
        return EXIT_FAILURE;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {                                                // Initialisation de SDL
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

    peripherique = SDL_OpenAudioDevice(NULL, 0, &voulu, &obtenu, 0);

    if (peripherique == 0) {
        fprintf(stderr, "SDL_OpenAudioDevice : %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

    fenetre = SDL_CreateWindow("CHIP-8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 320, 0);  // Création de la fenetre

    if (fenetre == NULL) {                                                                              // Echec de la création de la fenetre
        fprintf(stderr, "SDL_CreateWindow : %s\n", SDL_GetError());
        SDL_CloseAudioDevice(peripherique);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    rendu = SDL_CreateRenderer(fenetre, -1, SDL_RENDERER_ACCELERATED);                                  // Outil de rendu de la fenetre
    if (rendu == NULL) {
        fprintf(stderr, "SDL_CreateRenderer : %s\n", SDL_GetError());
        SDL_CloseAudioDevice(peripherique);
        SDL_DestroyWindow(fenetre);
        SDL_Quit();
        return EXIT_FAILURE;
    }


    int cycle;
    int key;
    status = load_ROM(argv[1], &memory);

    while (status) {
        Uint32 debut = SDL_GetTicks();

        while (SDL_PollEvent(&evenement)) {
            if (evenement.type == SDL_QUIT) {
                status = 0;
            } else if (evenement.type == SDL_KEYDOWN) {
                if (evenement.key.keysym.sym == SDLK_ESCAPE) {
                    status = 0;
                } else {
                    key = key_get(evenement.key.keysym.scancode);
                    if(key != -1) {
                        memory.CLAVIER[key & 0xF] = 1;
                    }
                }
            } else if(evenement.type == SDL_KEYUP) {
                key = key_get(evenement.key.keysym.scancode);
                if(key != -1) {
                    memory.CLAVIER[key & 0xF] = 0;
                }
            }
        }

        for(cycle = 0; cycle<10 && status; cycle++) {
            if(fetch_decode_exe(&memory) == 0) {
                status = 0;
            }
        }

        SDL_SetRenderDrawColor(rendu, 0, 0, 0, 255);                        // Fond noir

        if(memory.MOD_ECR) {
            SDL_RenderClear(rendu);
            SDL_SetRenderDrawColor(rendu, 255, 255, 255, 255);
            for(int y =0; y<32; y++) {
                for(int x=0; x<64; x++) {
                    if(memory.ECRAN[y][x]) {
                        SDL_Rect pixel = {x * 10, y * 10, 10, 10};
                        SDL_RenderFillRect(rendu, &pixel);
                    }
                }
            }
            memory.MOD_ECR = false;
            SDL_RenderPresent(rendu);                                           // Affichage des modifs
        }



        if(memory.TIMER_S > 0) {
            SDL_PauseAudioDevice(peripherique, 0);
        } else {
            SDL_PauseAudioDevice(peripherique, 1);
        }
        
        tick_timers(&memory);
        
        Uint32 ecoule = SDL_GetTicks() - debut;
        if (ecoule < 16) {
            SDL_Delay(16 - ecoule);                                     // Délai de 16ms pile
        }
    }

    SDL_CloseAudioDevice(peripherique);
    SDL_DestroyRenderer(rendu);
    SDL_DestroyWindow(fenetre);
    SDL_Quit();

    if(DEBUG) memory_debug(&memory);

    return EXIT_SUCCESS;
}
