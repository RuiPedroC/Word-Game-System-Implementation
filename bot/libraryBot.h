#pragma once

#include <windows.h>
#include <stdio.h>
#include <conio.h>
#include <tchar.h>
#include <process.h>
#include <fcntl.h>
#include <io.h>

#define QNTPALAVRAS 3
#define MAX_LETRAS 12


#define REG_PATH "Software\\TrabSO2"
#define SHM_NAME TEXT("SHM_PC")           
#define MUTEX_NAME TEXT("MUTEX")          
#define SEM_WRITE_NAME TEXT("SEM_WRITE")  
#define SEM_READ_NAME TEXT("SEM_READ")    
#define BUFFER_SIZE 10

#define PIPE_NAME _T("\\\\.\\pipe\\jg")
#define NOMEFICHEIRO _T("palavras.txt")

typedef struct _BufferCell {
    unsigned int id;
    TCHAR nome[100];
    int pontos;
    TCHAR letras[100];
} BufferCell;

typedef struct _SharedMem {
    unsigned int Jid;
    unsigned int wP;
    unsigned int rP;
    BufferCell buffer[BUFFER_SIZE];
    TCHAR letrasVisiveis[MAX_LETRAS];
    int maxLetras;
} SharedMem;

typedef struct palavras {
    TCHAR* palavra;
    BOOL adivinhada;
}palavras;
 
typedef struct Thread{
    palavras* palavraA[QNTPALAVRAS];
    int tempoReacao;
    HANDLE hpipe;
    HANDLE hStopEvent;
} Thread;


#pragma once
