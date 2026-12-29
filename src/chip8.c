#include <chip8.h>


// Initialisation de la mémoire (PC + police)

void init_memory(MEMORY_Type * memory) {
    memory->PC = 0x200;                         // PC = 0x200
    init_police(memory->MEM);                   // Chargement de la police de base
    memory->MOD_ECR = true;                     // Imprimer l'écran
    memory->KEY_PRESSED = -1;                   // Aucune touche pressée

    if(DEBUG) {
        int i;
        printf("PC = 0x%X \n", memory->PC);
        for(i=80; i<160; i++) {
            if(i%5==0) printf("\n");
            printf("0x%X ", (memory->MEM)[i]);
        }
        printf("\n");
    }
}

// Ecriture de la police de base en mémoire

void init_police(unsigned char * mem) {
    const unsigned char police[80] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0XE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };
    memcpy(&mem[0x050], police, sizeof(police));
}


// Charge la ROM dans la mémoire de la machine

int load_ROM(char * nom_rom, MEMORY_Type * memory) {
    int i = 0x200;                                  // Début de la partie programme dans la mémoire
    int nb_octet = 0;                               // Nombre d'octet écrit dans la mémoire
    unsigned char octet;                            // Octet à écrire
    FILE * rom;
    rom = fopen(nom_rom, "rb");                     // Ouverture du fichier en binaire
    if(rom != NULL) {
        do {
            fread(&octet, 1, 1, rom);               // Lecture de l'octet
            if(!feof(rom)) {
                memory->MEM[i] = octet;             // Ecriture de l'ocet en mémoire
                if(DEBUG && i<0x220) printf("0x%X : 0x%X \n", i, (memory->MEM)[i]);
                nb_octet +=1;
                i+=1;
            }
        } while(!feof(rom) && nb_octet < 3584);     // Vérif fin du fichier ou fin de mémoire

        fread(&octet, 1, 1, rom);
        if(nb_octet >= 3584 && !feof(rom)) {
            fprintf(stderr, "ROM trop grande, pas entièrement chargée \n");
            fclose(rom);
            return 0;
        }
        fclose(rom);
        return 1;

    } else {
        fprintf(stderr, "Impossible d'ouvrir la ROM \n");
        return 0;
    }
}



// Lecture, décodage et éxecution d'une instruction

int fetch_decode_exe(MEMORY_Type * memory) {
    unsigned short instru;                  // Instruction sur 2 octets
    unsigned char famille;                  // Famille 4 bits de poids fort
    unsigned char X;                        // Numéro registre
    unsigned char Y;                        // Numéro registre
    unsigned char N;                        // Petite valeur (ex ligne dessin)
    unsigned char NN;                       // Valeur 0 à 255
    unsigned short NNN;                     // Adresse mémoire
    unsigned int res;                       // Variable servant pour les éxecutions
    unsigned char temp;                     // Variable servant pour les éxecutions
    unsigned char flag;                     // Variable servant pour les éxecutions
    int i;

    if((memory->PC) > 0xFFE) {                                                                      // Taille instruction dépasse de la mémoire
        fprintf(stderr, "Erreur PC=0x%X pointe hors de la mémoire \n", memory->PC);
        return 0;
    } else {                                                                                        // Récupération de l'instruction
        instru = (unsigned short)((memory->MEM[memory->PC] << 8) | (memory->MEM[memory->PC+1]));    // instrution = 2 octets 
        memory->PC += 2;                                                                            // PC pointe sur l'instruction suivante
        famille = (instru >> 12) & 0xF;                                                             // Famille de l'instruction
        X = (instru >> 8) & 0xF;                                                                    // Registre 1
        Y = (instru >> 4) & 0xF;                                                                    // Registre 2
        N = instru & 0xF;                                                                           // Argument
        NN = (unsigned char)(instru & 0xFF);                                                        // Varleur brute
        NNN = instru & 0xFFF;                                                                       // Adresse


        switch(famille) {
            case 0x0 :                                                                              // Famille 0
                switch(NNN) {
                    case 0x0EE :                                                                    // Dépilement de l'adresse dans la pile
                        if(memory->SP != 0) {
                            memory->SP -=1;
                            memory->PC = memory->PILE[memory->SP];
                        } else {
                            fprintf(stderr, "Stack empty, 0x%X : %X \n", memory->PC -2, instru);
                            return 0;
                        }
                        break;
                    case 0x0E0 :                                                                    // Efface l'écran
                        memset(memory->ECRAN, 0, sizeof(memory->ECRAN));
                        memory->MOD_ECR = true;                                                     // Ecran à mettre à jour
                        break;
                    default :                                                                       // Instruction 0NNN
                        break;
                }
                break;
            case 0x1 :                                                                              // Branchement PC sur NNN sans retour
                memory->PC = NNN;
                break;
            case 0x2 :                                                                              // Appel à une sous fonction NNN avec enmpilement de PC
                if(memory->SP < 16) {
                    memory->PILE[memory->SP] = memory->PC;
                    memory->SP +=1;
                    memory->PC = NNN;
                } else {
                    fprintf(stderr, "Stack overflow, 0x%X : %X \n", memory->PC -2, instru);
                    return 0;
                }
                break;
            case 0x3 :                                                                              // Saut si VX == NN
                if(memory->V[X] == NN) {
                    memory->PC += 2;
                }
                break;
            case 0x4 :                                                                              // Saut si VX != NN
                if(memory->V[X] != NN) {
                    memory->PC += 2;
                }
                break;
            case 0x5 :
                switch(N) {   
                    case 0x0 :                                                                      // Saut si VX == VY
                        if(memory->V[X] == memory->V[Y]) {
                            memory->PC += 2;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction %X inexistante à l'adresse 0x%X \n", instru, memory->PC -2);
                        return 0;
                }
                break;
            case 0x6 :                                                                              // VX = NN
                memory->V[X] = NN;
                break;
            case 0x7 :                                                                              // VX = VX + NN
                memory->V[X] += NN;
                break;
            case 0x8 :                                                                              // Opérations entre registres
                switch(N) {
                    case 0x0 :                                                                      // VX = VY
                        memory->V[X] = memory->V[Y];
                        break;
                    case 0x1 :                                                                      // VX = VX OU VY
                        memory->V[X] |= memory->V[Y];
                        break;
                    case 0x2 :                                                                      // VX = VX ET VY
                        memory->V[X] &= memory->V[Y];
                        break;
                    case 0x3 :                                                                      // VX = VX XOR VY
                        memory->V[X] ^= memory->V[Y];
                        break;
                    case 0x4 :                                                                      // VX = VX + VY + retenue dans VF
                        res = memory->V[X] + memory->V[Y];
                        memory->V[X] = (unsigned char) (res & 0xFF);                                // Ecriture VX avant VF car risque d'écrasement d'autres registres
                        memory->V[0xF] = (unsigned char )((res >> 8) & 1);                          // Mise à jour du flag
                        break;
                    case 0x5 :                                                                      // VX = VX - VY + emprunt dans VF
                        temp = memory->V[X] - memory->V[Y];
                        flag = memory->V[X] >= memory->V[Y];
                        memory->V[X] = temp;                                                        // Ecriture VX avant VF car risque d'écrasement d'autres registres
                        memory->V[0xF] = flag;                                                      // Mise à jour du flag
                        break;
                    case 0x6 :                                                                      // VX = VX >> 1 + retenue dans VF
                        temp = memory->V[X];                                                        // Sauvegarde de VX car VX>>1 peut écraser V[0xF]
                        memory->V[X] = memory->V[X] >> 1;
                        memory->V[0xF] = (unsigned char) (temp & 1);                                // Mise à jour du flag
                        break;
                    case 0x7 :                                                                      // VX = VY - VX
                        temp = memory->V[Y] - memory->V[X];
                        flag = memory->V[Y] >= memory->V[X];
                        memory->V[X] = temp;                                                        // Ecriture VX avant VF car risque d'écrasement d'autres registres
                        memory->V[0xF] = flag;                                                      // Mise à jour du flag
                        break;
                    case 0xE :                                                                      // VX = VX << 1
                        res = (unsigned int) (memory->V[X] << 1);
                        memory->V[X] = (unsigned char) (res);                                       // Ecriture VX avant VF car risque d'écrasement d'autres registres
                        memory->V[0xF] = (unsigned char) ((res >> 8) & 1);                          // Mise à jour du flag
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction %X inexistante à l'adresse 0x%X \n", instru, memory->PC -2);
                        return 0;

                }
                break;
            case 0x9 :
                switch(N) {
                    case 0 :                                                                        //  Saut si VX != VY
                        if(memory->V[X] != memory->V[Y]) {
                            memory->PC += 2;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction %X inexistante à l'adresse 0x%X \n", instru, memory->PC -2);
                        return 0;
                }
                break;
            case 0xA :                                                                              // On place I sur l'adresse NNN
                memory->I = NNN;
                break;
            case 0xB :                                                                              // PC = NNN + V0
                memory->PC = NNN + memory->V[0];
                break;
            case 0xC :                                                                              // VX = nb aléatoire dans [0;255] masqué avec NN
                memory->V[X] = (unsigned char)((rand() % 256) & NN);
                break;
            case 0xD :                                                                              // Dessine un sprite de N lignes présent à partir de l'adresse I
                unsigned char coo_x_og;
                unsigned char coo_y;
                unsigned char coo_y_og;
                unsigned short add;
                unsigned short add_og;

                if(memory->I <= (0xFFF - N)) {                                                      // Pas de débordement de la mémoire
                    coo_x_og = memory->V[X] % 64;
                    coo_y_og = memory->V[Y] % 32;
                    add_og = memory->I;
                    memory->V[0xF] = 0;                                                            // VF = 0 si aucun pixel passe de 1 à 0 (collision)
                    memory->MOD_ECR = true;

                    for(i=1; i<=N; i++) {
                        coo_y = (unsigned char) (coo_y_og + i -1);                                  // coordonnée y de l'octet à dessiner
                        add = (unsigned short) (add_og + i -1);                                     // coordonnée x de l'octet à dessiner
                        if(coo_y<32) dessine(memory, add, coo_x_og, coo_y);                         // Rognage si sortie de l'écran
                    }
                } else {
                    fprintf(stderr, "Erreur addresse sprites dépasse de la mémoire %X, PC=0x%X, I=0x%X\n", instru, memory->PC-2, memory->I);
                    return 0;
                }
                break;
            case 0xE :                                                                              // Gestion clavier
                switch(NN) {
                    case 0x9E :                                                                     // Saut si la touche contenue dans VX est pressée
                        if(memory->CLAVIER[(memory->V[X]) & 0xF]) {
                            memory->PC += 2;
                        }
                        break;
                    case 0xA1 :                                                                     // Saut si la touche contenue dans VX n'est pas pressée
                        if(!(memory->CLAVIER[(memory->V[X]) & 0xF])) {
                            memory->PC += 2;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction %X inexistante à l'adresse 0x%X \n", instru, memory->PC -2);
                        return 0;
                }
                break;
            case 0xF :                                                                              // Timers, attente touche, police, BCD, mémoire
                switch(NN) {
                    case 0x07 :                                                                     // VX = valeur dans TIMER de délai
                        memory->V[X] = memory->TIMER_D;
                        break;
                    case 0x15 :                                                                     // TIMER de délai = VX
                        memory->TIMER_D = memory->V[X];
                        break;
                    case 0x18 :                                                                     // TIMER sonore = VX
                        memory->TIMER_S = memory->V[X];
                        break;
                    case 0x0A :                                                                     // Attente touche appuyée et on la place dans VX
                        i=0;
                        while (i<16 && memory->CLAVIER[i]==0) {                                     // Recherche d'une touche appuyée
                            i+=1;
                        }
                        
                        if(memory->KEY_PRESSED == i) memory->PC -= 2;                                       // Si toujours appuyée on reboucle
                        else if(memory->KEY_PRESSED != -1 && i>=16) {                               // Si la touche viens d'être lachée on continu
                            memory->V[X] = (unsigned char) (memory->KEY_PRESSED & 0xF);
                            memory->KEY_PRESSED = -1;
                        } else if(memory->KEY_PRESSED == -1 && i<16) {                              // Si la touche viens d'être pressée
                            memory->KEY_PRESSED = (unsigned char) i;
                            memory->PC -= 2;
                        } else {                                                                    // Sinon aucune touche pressée
                            memory->PC -= 2;
                        }
                        break;
                    case 0x1E :                                                                     // I = I + VX
                        memory->I += memory->V[X];
                        break;
                    case 0x29 :                                                                     // On place I sur le caractère présent dans VX
                        memory->I = (unsigned short) (0x050 + (memory->V[X] & 0xF) * 5);
                        break;
                    case 0x33 :                                                                     // On décompose VX en base 3 et on place les résultats à partir de I
                        if(memory->I +2 <= 0xFFF) {                                                 // Vérification pas d'écriture hors de la mémoire
                            temp = memory->V[X];
                            memory->MEM[memory->I] = temp / 100;                                    // Centaines en I
                            memory->MEM[memory->I+1] = (temp/10) % 10;                              // Dizaines en I+1
                            memory->MEM[memory->I+2] = temp %10;                                    // Unités en I+2
                        } else {
                            fprintf(stderr, "Erreur, écriture BCD hors de la mémoire %X, PC=0x%X, I=0x%X \n", instru, memory->PC, memory->I);
                            return 0;
                        }
                        break;
                    case 0x55 :                                                                     // Sauvegarde des registres 0 à X inclus dans la mémoire à partir de I
                        if(memory->I <= 0xFFF - X) {                                                // Vérification pas d'écriture hors mémoire
                            for(i=0; i<=X; i++) {
                                memory->MEM[memory->I+i] = memory->V[i];
                            }
                        } else {
                            fprintf(stderr, "Erreur, sauvegarde des registres vers hors de la mémoire %X, PC=0x%X, I=0x%X\n", instru, memory->PC, memory->I);
                            return 0;
                        }
                        break;
                    case 0x65 :                                                                     // Chargement de X+1 valeurs dans la mémoire à partir de I dans les registres 0 à X
                        if(memory->I <= 0xFFF - X) {
                            for(i=0; i<=X; i++) {
                                memory->V[i] = memory->MEM[memory->I+i];
                            }
                        } else {
                            fprintf(stderr, "Erreur, chargements des registres depuis hors de la mémoire %X, PC=0x%X, I=0x%X\n", instru, memory->PC, memory->I);
                            return 0;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction %X inexistante à l'adresse 0x%X \n", instru, memory->PC -2);
                        return 0;
                }
                break;
            default :
                fprintf(stderr, "Erreur, instruction %X inexistante à l'adresse 0x%X \n", instru, memory->PC -2);
                return 0;
        }
        return 1;
    }
}


// Affiche tout le contenu de la machine

void memory_debug(MEMORY_Type * memory) {
    for(int i=0; i<4096; i++) {                         // Affichage de la mémoire
        if(i%13 == 0) printf("\n");
        printf("0x%X : %X  ", i, memory->MEM[i]);
    }
    printf("\n");
    for(int i=0; i<16; i++) {                           // Affichage des registres
        if(i%10 == 0) printf("\n");
        printf("V[0x%X] : %X  ", i, memory->V[i]);
    }
    printf("\n I = 0x%X \n", memory->I);                // Affichage de I
    printf("PC = 0x%X \n", memory->PC);                 // Affichage de PC
    for(int i=0; i<16; i++) {                           // Affichage de la pile
        if(i%8 == 0) printf("\n");
        printf("PILE[0x%X] : %X  ", i, memory->PILE[i]);
    }
    printf("\n SP = %X \n TIMER_D = %hhu, TIMER_S = %hhu \n", memory->SP, memory->TIMER_D, memory->TIMER_S);   // Affichage de SP + timers
    for(int y=0; y<32; y++) {                           // Affichage de l'écran
        for(int x=0; x<64; x++) {
            if(memory->ECRAN[y][x]) printf("#");
            else printf(" ");
        }
        printf("\n");
    }
    for(int i=0; i<16; i++) {                           // Affichage de la clavier
        if(i%8 == 0) printf("\n");
        printf("CLAVIER[0x%X] : %X  ", i, memory->CLAVIER[i]);
    }
    printf("\n MOD_ECR = %b, KEY_PRESSED = %d \n", memory->MOD_ECR, memory->KEY_PRESSED);
}


// Dessine sur l'écran en coordonnées (x,y) l'octet à l'addresse add

void dessine(MEMORY_Type * memory, unsigned short add, unsigned char coo_x, unsigned char coo_y) {
    unsigned char i;                                            // Numéro du bit
    unsigned char octet = memory->MEM[add];                     // Octet à dessiner
    unsigned char b;                                            // Bit de l'octet
    unsigned char old;                                          // Ancien bit présent sur l'écran
    for(i=0; i<8; i++) {
        if(coo_x + i < 64) {                                    // Rognage si sortie de l'écran
            b = (octet >> (8-i-1)) & 1;                         // Récupération du 8-i ème bit
            old = memory->ECRAN[coo_y][coo_x + i];              // Récupération du bit actuel sur l'emplacement
            memory->ECRAN[coo_y][coo_x + i] ^= b;               // XOR sur le bit de l'écran et le nouveau (si les 2 à 1 => 0)
            memory->V[0xF] |= (old==1) && (b==1);               // Mise à jour du flag si collision
        }
    }
}


// Décrémente les timers de 1 si ils sont non nul

void tick_timers(MEMORY_Type * memory) {
    if(memory->TIMER_D != 0) memory->TIMER_D -= 1;
    if(memory->TIMER_S != 0) memory->TIMER_S -= 1;
}


// Sauvegarde l'etat de la machine dans un fichier dans le dossier ./saves

void sauvegarde(char * source, MEMORY_Type memory) {
    FILE * save;
    char * buffer1 = strrchr(source, '/');                                              // récupération de /NomDuFichier
    char buffer2[64];
    snprintf(buffer2, 64, "saves%s.sav", buffer1);                                      // Création du nom de la sauvegarde saves/NomDuFichier.sav
    save = fopen(buffer2, "wb");
    if(save != NULL) {
        if(fwrite(&memory, sizeof(MEMORY_Type), 1, save) != 1) {                        // Ecriture de la structure dans le fichier
            fprintf(stderr, "Erreur lors de l'écriture de la sauvegarde \n");
        }
        fclose(save);
    } else fprintf(stderr, "Impossible de faire une sauvegarde, echec de création du fichier \n");
}

// Charge une sauvegarde de l'etat de la machine si elle existe

void chargement_save(char * source, MEMORY_Type * memory) {
    FILE * save;
    char * buffer1 = strrchr(source, '/');                                              // récupération de /NomDuFichier
    char buffer2[64];
    snprintf(buffer2, 64, "saves%s.sav", buffer1);                                      // Création du nom de la sauvegarde saves/NomDuFichier.sav
    save = fopen(buffer2, "rb");
    if(save != NULL) {
        MEMORY_Type temp = {0};
        if(fread(&temp, sizeof(MEMORY_Type), 1, save) == 1) {                           // Lecture du fichier
            unsigned char CLAV[16] = {0};                                               
            *memory = temp;
            memory->MOD_ECR = true;                                                     // Mise à jour de l'écran à faire
            memcpy(&(memory->CLAVIER), CLAV, 16*sizeof(unsigned char));                 // Mise à 0 du clavier pour éviter les touches bloquées
        } else fprintf(stderr, "Erreur lors de la lecture de la sauvegarde \n");
        fclose(save);
    } else fprintf(stderr, "Impossible d'ouvrir une sauvegarde \n");
}