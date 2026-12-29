#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#ifndef DEBUG
#define DEBUG 0
#endif


typedef struct{unsigned char MEM[4096]; unsigned char V[16]; unsigned short I; unsigned short PC;
         unsigned short PILE[16]; unsigned char SP; unsigned char TIMER_D; unsigned char TIMER_S; 
         unsigned char ECRAN[32][64]; unsigned char CLAVIER[16]; bool MOD_ECR; int KEY_PRESSED;} MEMORY_Type;



void init_memory(MEMORY_Type *);
void init_police(unsigned char *);
int load_ROM(char *, MEMORY_Type *);
int fetch_decode_exe(MEMORY_Type *);
void memory_debug(MEMORY_Type *);
void dessine(MEMORY_Type *, unsigned short, unsigned char, unsigned char);
void tick_timers(MEMORY_Type *);
void sauvegarde(char *, MEMORY_Type);
void chargement_save(char *, MEMORY_Type *);