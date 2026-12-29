#include <stdio.h>
#include <stdlib.h>
#include <chip8.h>
#include <platform.h>
#include <time.h>
#include <SDL2/SDL.h>


#define FACTEUR 4                                       // Facteur d'agrandissement de l'écran (640,320)


int main(int argc, char *argv[]) {
    SDL_Window *fenetre = NULL;
    SDL_Renderer *rendu = NULL;
    SDL_Event evenement;

    EtatAudio etat = {0.0};
    SDL_AudioSpec voulu = {0};
    SDL_AudioSpec obtenu = {0};
    SDL_AudioDeviceID peripherique;


    char titre[64];                                     // Titre de la fenetre
    int status = 1;                                     // Status du programme 1=OK 0=Erreur
    MEMORY_Type memory = {0};                           // Etat de la machine
    int instr_par_image[7] = {1,2,5,10,20,30,60};       // Nb d'instructions par image
    int ipi = 3;                                        // indice dans le tableau instr_par_image
    bool pause = false;                                 // Pause de l'execution
    unsigned char palette[6][2][4] = {{{0,0,0,255},{255,255,255,255}}, {{0,10,0,255},{51,255,51,255}}, {{20,10,0,255},{255,176,0,255}}, 
                        {{155,188,15,255},{15,56,15,255}}, {{10,15,40,255},{220,230,255,255}}, {{30,0,10,255},{255,80,80,255}}};
    int etat_color = 0;                                 // Indice dans le tableau des palettes
    static MEMORY_Type tab_rewind[600] = {0};           // Tableau des états sauvegardés
    bool etat_rewind = false;                           // Rewind en cours
    int indice_rewind = 0;                              // Indice dans le tableau etat_rewind
    int nb_rewind_charge = 0;                           // Nombre de sauvegarde réalisées dans le tableau

    voulu.freq = 44100;              // échantillons par seconde 
    voulu.format = AUDIO_S16SYS;     // chaque échantillon : entier signé 16 bits 
    voulu.channels = 1;              // mono, un seul canal
    voulu.samples = 1024;            // taille du tampon demandé à chaque rappel
    voulu.callback = rappel_audio;   // fonction qui génère le son
    voulu.userdata = &etat;          // pointeur transmis à ta fonction 


    srand((unsigned int) time(NULL));                                                                   // Initialisation de la graine
    init_memory(&memory);                                                                               // Initialisation de la machine
    
    if(argc != 2) {
        fprintf(stderr, "Nombre d'argument non correct ./chip8 nom_de_la_ROM \n");
        return EXIT_FAILURE;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {                                               // Initialisation de SDL
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

    peripherique = SDL_OpenAudioDevice(NULL, 0, &voulu, &obtenu, 0);                                    // Overture du périphérique audio

    if (peripherique == 0) {                                                                            // Echec ouverture du périphérique audio
        fprintf(stderr, "SDL_OpenAudioDevice : %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

    fenetre = SDL_CreateWindow("CHIP-8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640*FACTEUR, 320*FACTEUR, 0);  // Création de la fenetre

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


    int cycle;                                                                                          // Cycle d'éxecution
    int Pkey;                                                                                           // Touche appuyée
    status = load_ROM(argv[1], &memory);                                                                // Chargement de la ROM

    while (status) {
        Uint32 debut = SDL_GetTicks();                                                                  // Temps début de boucle

        while (SDL_PollEvent(&evenement)) {                                                             // Dépilement des évènements
            if (evenement.type == SDL_QUIT) {                                                           // Quitte
                status = 0;
            } else if (evenement.type == SDL_KEYDOWN) {                                                 // Touche appuyée
                if (evenement.key.keysym.sym == SDLK_ESCAPE) {
                    status = 0;
                } else if(evenement.key.keysym.scancode == SDL_SCANCODE_F1) {                           // Diminuer le nombre d'instructions par images
                    if(ipi == 0) {
                        pause = true;
                    } else {
                        ipi -=1;
                    }
                } else if(evenement.key.keysym.scancode == SDL_SCANCODE_F3) {                           // Augmenter le nombre d'instruction par image
                    if(ipi < 6) {
                        ipi +=1;
                    }
                } else if(evenement.key.keysym.scancode == SDL_SCANCODE_F2) {                           // Mettre en pause le déroulement des instructions
                    pause = !pause;
                } else if(evenement.key.keysym.scancode == SDL_SCANCODE_F4) {                           // Basculer de palette de couleurs
                    etat_color = (etat_color + 1) % 6;
                    memory.MOD_ECR = true;
                } else if(evenement.key.keysym.scancode == SDL_SCANCODE_F5) {                           // Sauvegarde de l'état de la machine dans le fichier ./saves
                    sauvegarde(argv[1], memory);
                } else if(evenement.key.keysym.scancode == SDL_SCANCODE_F6) {                           // Charge la sauvegarde de l'état de la machine correspondant à la ROM chargée
                    chargement_save(argv[1], &memory);
                    nb_rewind_charge = 0;
                    indice_rewind = 0;
                    etat_rewind = false;
                } else if(evenement.key.keysym.scancode == SDL_SCANCODE_F7) {                           // Défilement en arrière des états précédent de la machine
                    etat_rewind = true;
                } else {
                    Pkey = key_get(evenement.key.keysym.scancode);                                      // Récupération du code héxa de la touche
                    if(Pkey != -1) {                                                                    
                        memory.CLAVIER[Pkey & 0xF] = 1;                                                 // Touche est reconnue on la met appuyée dans CLAVIER
                    }
                }
            } else if(evenement.type == SDL_KEYUP) {                                                    // Touche relachée
                if(evenement.key.keysym.scancode == SDL_SCANCODE_F7) {                                  // Arret du défilement
                    etat_rewind = false;
                } else {
                    Pkey = key_get(evenement.key.keysym.scancode);                                      // Récupération du code héxa de la touche
                    if(Pkey != -1) {
                        memory.CLAVIER[Pkey & 0xF] = 0;                                                 // Touche est reconnue on la met relachée dans CLAVIER
                    }
                }
            }
        }

        if(pause) {
            SDL_SetWindowTitle(fenetre, "CHIP-8 -- Pause");
        } else {
            snprintf(titre, sizeof(titre), "CHIP-8 -- %d instr/image (%d Hz)", instr_par_image[ipi], instr_par_image[ipi]*60);
            SDL_SetWindowTitle(fenetre, titre);
        }

        if(!etat_rewind && !pause) {                                                                    // Sauvegarde de l'état de la machine
            unsigned char CLAV[16] = {0};
            tab_rewind[indice_rewind] = memory;                                                         // Sauvegarde dans le tableau
            memcpy(&(tab_rewind[indice_rewind].CLAVIER), CLAV, 16*sizeof(unsigned char));               // Mise à 0 des touches pressées
            tab_rewind[indice_rewind].MOD_ECR = true;                                                   // Mise à jour de l'écran à faire
            indice_rewind = (indice_rewind+1)%600;
            if(nb_rewind_charge < 600) nb_rewind_charge +=1;
        } else if(etat_rewind){                                                                         // Défilement en cours
            if(nb_rewind_charge > 0) {                                                                  // Si on a assez d'état sauvegardés
                if(indice_rewind == 0) indice_rewind = 599;
                else indice_rewind -=1;
                nb_rewind_charge -=1;
                memory = tab_rewind[indice_rewind];                                                     // On récupère l'ancien état
            }
        }
                    


        for(cycle = 0; (cycle<instr_par_image[ipi] && status && (!pause) && (!etat_rewind)); cycle++) { // Execution d'instructions
            if(fetch_decode_exe(&memory) == 0) {
                status = 0;
            }
        }

        SDL_SetRenderDrawColor(rendu, palette[etat_color][0][0], palette[etat_color][0][1], palette[etat_color][0][2], palette[etat_color][0][3]);                                                    // Fond noir

        if(memory.MOD_ECR) {                                                                            // Ecran est il a mettre à jour
            SDL_RenderClear(rendu);                                                                     // Clear de l'écran
            SDL_SetRenderDrawColor(rendu, palette[etat_color][1][0], palette[etat_color][1][1], palette[etat_color][1][2], palette[etat_color][1][3]);   // Couleur blanche pour le rendu
            for(int y =0; y<32; y++) {
                for(int x=0; x<64; x++) {
                    if(memory.ECRAN[y][x]) {
                        SDL_Rect pixel = {x * 10 * FACTEUR, y * 10 * FACTEUR, 10 * FACTEUR, 10 * FACTEUR};// Création d'un pixel 10 fois plus grand qu'un pixel
                        SDL_RenderFillRect(rendu, &pixel);                                              // Rendu du pixel à l'endroit ou il y a un 1 dans ECRAN
                    }
                }
            }
            memory.MOD_ECR = false;                                                                     // Ecran mis à jour
            SDL_RenderPresent(rendu);                                                                   // Affichage des modifs
        }



        if(memory.TIMER_S > 0) {
            SDL_PauseAudioDevice(peripherique, 0);                                                      // Marche du son
        } else {
            SDL_PauseAudioDevice(peripherique, 1);                                                      // Arret du son
        } 
        
        tick_timers(&memory);                                                                           // Décrémentation des timers

        Uint32 ecoule = SDL_GetTicks() - debut;                                                         // Temps fin d'éxecution
        if (ecoule < 16) {
            SDL_Delay(16 - ecoule);                                                                     // Délai adapté pour attendre 16ms
        }
    }

    SDL_CloseAudioDevice(peripherique);                                                                 // Fermeture de tout ce qui a été ouvert
    SDL_DestroyRenderer(rendu);
    SDL_DestroyWindow(fenetre);
    SDL_Quit();

    if(DEBUG) memory_debug(&memory);                                                                    // Affichage de l'état de la machine

    return EXIT_SUCCESS;
}
