#include <chip8.h>


void init_memory(MEMORY_Type * memory) {
    memory->PC = 0x200;
    init_police(memory->MEM);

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
        0xF0, 0x10, 0xF0, 0x90, 0x90, // A
        0XE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };
    memcpy(&mem[0x050], police, sizeof(police));
}


void load_ROM(char * nom_rom, MEMORY_Type * memory) {
    unsigned char octet;
    int i = 0x200;
    int nb_octet = 0;
    FILE * rom;
    rom = fopen(nom_rom, "rb");
    if(rom != NULL) {
        do {
            fread(&octet, 1, 1, rom);
            if(!feof(rom)) {
                memory->MEM[i] = octet;
                if(DEBUG && i<0x220) printf("0x%X : 0x%X \n", i, (memory->MEM)[i]);
                nb_octet +=1;
                i+=1;
            }
        } while(!feof(rom) && nb_octet < 3584);

        if(nb_octet >= 3584) printf("ROM trop grande, pas entièrement chargée \n");

        fclose(rom);

    } else printf("Impossible d'ouvrir la ROM \n");
}



int fetch_decode(MEMORY_Type * memory) {
    unsigned short instru;                  // Instruction sur 2 octets
    unsigned char famille;                  // Famille 4 bits de poids fort
    unsigned char X;                        // Numéro registre
    unsigned char Y;                        // Numéro registre
    unsigned char N;                        // Petite valeur (ex ligne dessin)
    unsigned char NN;                       // Valeur 0 à 255
    unsigned short NNN;                     // Adresse mémoire
    unsigned int res;
    unsigned char temp;
    unsigned char flag;
    int i;

    if((memory->PC) > 0xFFE) {
        fprintf(stderr, "Erreur PC=0x%X pointe hors de la mémoire \n", memory->PC);
        return 0;
    } else {
        instru = (unsigned short)((memory->MEM[memory->PC] << 8) | (memory->MEM[memory->PC+1]));
        memory->PC += 2;
        famille = (instru >> 12) & 0xF;
        X = (instru >> 8) & 0xF;
        Y = (instru >> 4) & 0xF;
        N = instru & 0xF;
        NN = (unsigned char)(instru & 0xFF);
        NNN = instru & 0xFFF;


        switch(famille) {
            case 0x0 :
                switch(NNN) {
                    case 0x0EE :
                        if(memory->SP != 0) {
                            memory->SP -=1;
                            memory->PC = memory->PILE[memory->SP];
                        } else {
                            fprintf(stderr, "Stack empty, 0x%X : %X \n", memory->PC -2, instru);
                            return 0;
                        }
                        break;
                    case 0x0E0 :
                        memset(memory->ECRAN, 0, sizeof(memory->ECRAN));
                        memory->MOD_ECR = true;
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction 0x%X inexistante à l'adresse %hu\n", instru, memory->PC);
                        return 0;
                }
                break;
            case 0x1 : 
                memory->PC = NNN;
                break;
            case 0x2 :
                if(memory->SP < 16) {
                    memory->PILE[memory->SP] = memory->PC;
                    memory->SP +=1;
                    memory->PC = NNN;
                } else {
                    fprintf(stderr, "Stack overflow, 0x%X : %X \n", memory->PC -2, instru);
                    return 0;
                }
                break;
            case 0x3 : 
                if(memory->V[X] == NN) {
                    memory->PC += 2;
                }
                break;
            case 0x4 : 
                if(memory->V[X] != NN) {
                    memory->PC += 2;
                }
                break;
            case 0x5 :
                switch(N) {
                    case 0x0 :
                        if(memory->V[X] == memory->V[Y]) {
                            memory->PC += 2;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction 0x%X inexistante à l'adresse %hu\n", instru, memory->PC);
                        return 0;
                }
                break;
            case 0x6 :
                memory->V[X] = NN;
                break;
            case 0x7 :
                memory->V[X] += NN;
                break;
            case 0x8 :
                switch(N) {
                    case 0x0 :
                        memory->V[X] = memory->V[Y];
                        break;
                    case 0x1 :
                        memory->V[X] |= memory->V[Y];
                        break;
                    case 0x2 :
                        memory->V[X] &= memory->V[Y];
                        break;
                    case 0x3 :
                        memory->V[X] ^= memory->V[Y];
                        break;
                    case 0x4 :
                        res = memory->V[X] + memory->V[Y];
                        memory->V[X] = (unsigned char) (res & 0xFF);
                        memory->V[0xF] = (unsigned char )((res >> 8) & 1);
                        break;
                    case 0x5 :
                        temp = memory->V[X] - memory->V[Y];
                        flag = memory->V[X] >= memory->V[Y];
                        memory->V[X] = temp;
                        memory->V[0xF] = flag;
                        break;
                    case 0x6 :
                        temp = memory->V[X];              // Sauvegarde de VX car X peut écraser V[0xF]
                        memory->V[X] = memory->V[X] >> 1;
                        memory->V[0xF] = (unsigned char) (temp & 1);
                        break;
                    case 0x7 :
                        temp = memory->V[Y] - memory->V[X];
                        flag = memory->V[Y] >= memory->V[X];
                        memory->V[X] = temp;
                        memory->V[0xF] = flag;
                        break;
                    case 0xE :
                        res = (unsigned int) (memory->V[X] << 1);
                        memory->V[X] = (unsigned char) (res);
                        memory->V[0xF] = (unsigned char) ((res >> 8) & 1);
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction 0x%X inexistante à l'adresse %hu\n", instru, memory->PC);
                        return 0;

                }
                break;
            case 0x9 :
                switch(N) {
                    case 0 :
                        if(memory->V[X] != memory->V[Y]) {
                            memory->PC += 2;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction 0x%X inexistante à l'adresse %hu\n", instru, memory->PC);
                        return 0;
                }
                break;
            case 0xA :
                memory->I = NNN;
                break;
            case 0xB : 
                memory->PC = NNN + memory->V[0];
                break;
            case 0xC :
                memory->V[X] = (unsigned char)((rand() % 256) & NN);
                break;
            case 0xD :
                unsigned char coo_x_og;
                unsigned char coo_y;
                unsigned char coo_y_og;
                unsigned short add;
                unsigned short add_og;

                if(memory->I <= (0xFFF - N)) {
                    coo_x_og = memory->V[X] % 64;
                    coo_y_og = memory->V[Y] % 32;
                    add_og = memory->I;
                    memory->V[0xF] = 0;

                    for(i=1; i<=N; i++) {
                        coo_y = (unsigned char) (coo_y_og + i -1);
                        add = (unsigned short) (add_og + i -1);
                        if(coo_y<32) dessine(memory, add, coo_x_og, coo_y);
                    }
                } else {
                    fprintf(stderr, "Erreur addresse sprites dépasse de la mémoire \n");
                    return 0;
                }
                break;
            case 0xE :
                switch(NN) {
                    case 0x9E :
                        if(memory->CLAVIER[(memory->V[X]) & 0xF]) {
                            memory->PC += 2;
                        }
                        break;
                    case 0xA1 :
                        if(!(memory->CLAVIER[(memory->V[X]) & 0xF])) {
                            memory->PC += 2;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction 0x%X inexistante à l'adresse %hu\n", instru, memory->PC);
                        return 0;
                }
                break;
            case 0xF :
                switch(NN) {
                    case 0x07 :
                        memory->V[X] = memory->TIMER_D;
                        break;
                    case 0x15 :
                        memory->TIMER_D = memory->V[X];
                        break;
                    case 0x18 :
                        memory->TIMER_S = memory->V[X];
                        break;
                    case 0x0A :
                        i=0;
                        while (i<16 && memory->CLAVIER[i]==0) {
                            i+=1;
                        }
                        if(i!=16) memory->V[X] = (unsigned char) i;
                        else memory->PC -= 2;
                        break;
                    case 0x1E :
                        memory->I += memory->V[X];
                        break;
                    case 0x29 :
                        memory->I = (unsigned short) (0x050 + (memory->V[X] & 0xF) * 5);
                        break;
                    case 0x33 :
                        if(memory->I +2 <= 0xFFF) {
                            temp = memory->V[X];
                            memory->MEM[memory->I] = temp / 100;
                            memory->MEM[memory->I+1] = (temp/10) % 10;
                            memory->MEM[memory->I+2] = temp %10;
                        } else {
                            fprintf(stderr, "Erreur, écriture BCD hors de la mémoire \n");
                            return 0;
                        }
                        break;
                    case 0x55 :
                        if(memory->I <= 0xFFF - X) {
                            for(i=0; i<=X; i++) {
                                memory->MEM[memory->I+i] = memory->V[i];
                            }
                        } else {
                            fprintf(stderr, "Erreur, sauvegarde des registres vers hors de la mémoire \n");
                            return 0;
                        }
                        break;
                    case 0x65 :
                        if(memory->I < 0xFFF - X) {
                            for(i=0; i<=X; i++) {
                                memory->V[i] = memory->MEM[memory->I+i];
                            }
                        } else {
                            fprintf(stderr, "Erreur, chargements des registres despuis hors de la mémoire \n");
                            return 0;
                        }
                        break;
                    default :
                        fprintf(stderr, "Erreur, instruction 0x%X inexistante à l'adresse %hu\n", instru, memory->PC);
                        return 0;
                }
                break;
            default :
                fprintf(stderr, "Erreur, instruction 0x%X inexistante à l'adresse %hu\n", instru, memory->PC);
                return 0;
        }
        return 1;
    }
}


void memory_debug(MEMORY_Type * memory) {
    for(int i=0; i<4096; i++) {
        if(i%13 == 0) printf("\n");
        printf("0x%X : %X  ", i, memory->MEM[i]);
    }
    printf("\n");
    for(int i=0; i<16; i++) {
        if(i%10 == 0) printf("\n");
        printf("V[0x%X] : %X  ", i, memory->V[i]);
    }
    printf("\n I = 0x%X \n", memory->I);
    printf("PC = 0x%X \n", memory->PC);
    for(int i=0; i<16; i++) {
        if(i%8 == 0) printf("\n");
        printf("PILE[0x%X] : %X  ", i, memory->V[i]);
    }
    printf("\n SP = %X \n", memory->SP);
    for(int y=0; y<32; y++) {
        for(int x=0; x<64; x++) {
            if(memory->ECRAN[y][x]) printf("#");
            else printf(" ");
        }
        printf("\n");
    }
}


void dessine(MEMORY_Type * memory, unsigned short add, unsigned char coo_x, unsigned char coo_y) {
    unsigned char i;
    unsigned char octet = memory->MEM[add];
    unsigned char b;
    unsigned char old;
    for(i=0; i<8; i++) {
        if(coo_x + i < 64) {
            b = (octet >> (8-i-1)) & 1;
            old = memory->ECRAN[coo_y][coo_x + i];
            memory->ECRAN[coo_y][coo_x + i] ^= b;
            memory->V[0xF] |= (old==1) && (b==1);
        }
    }
}



void tick_timers(MEMORY_Type * memory) {
    if(memory->TIMER_D != 0) memory->TIMER_D -= 1;
    if(memory->TIMER_S != 0) memory->TIMER_S -= 1;
}