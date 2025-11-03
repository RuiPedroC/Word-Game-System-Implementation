#pragma once
#pragma once
#include <windows.h>
#include <tchar.h>
#include <stdio.h>

#define SHM_NAME TEXT("SHM_PAINEL") 
#define BUFFER_SIZE 5
#define MAX_LETRAS 12

typedef struct _BufferCell {
    int id;
    TCHAR nome[100];
    int pontos;
} BufferCell;
typedef struct _SharedMem {
    unsigned int Jid;
    unsigned int wP;
    unsigned int rP;
    BufferCell buffer[BUFFER_SIZE];
    TCHAR letrasVisiveis[MAX_LETRAS];
    int numJogadores;
    int maxletras;
    int Ritmo;
} SharedMem;

#include "resource.h"
