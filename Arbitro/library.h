#pragma once

#include <windows.h>
#include <stdio.h>
#include <conio.h>
#include <tchar.h>
#include <process.h>
#include <fcntl.h>
#include <io.h>

#define QNTPALAVRAS 3

#define DEFAULT_MAX_LETRAS 6
#define DEFAULT_RITMO 3
#define MAX_LETRAS 12
#define MAXJOGADORES 5


#define REG_PATH "Software\\TrabSO2"
#define SHM_NAME TEXT("SHM_PC") 
#define SHM_NAME2 TEXT("SHM_PAINEL")  
#define MUTEX_NAME TEXT("MUTEX")          
#define SEM_WRITE_NAME TEXT("SEM_WRITE")  
#define SEM_READ_NAME TEXT("SEM_READ")    
#define BUFFER_SIZE 10

#define PIPE_NAME _T("\\\\.\\pipe\\jg")
#define NOMEFICHEIRO _T("palavras.txt")

    typedef struct _Jogador {
        int pontos;
        TCHAR nome[20];
        int id;
        BOOL registado;
    } jogador;

    typedef struct letrasqueue{
        TCHAR letras[12];  // até 12, como definido no enunciado
        int indice;        // próximo índice de escrita
        int total;         // total de letras visíveis atualmente
        int max;           // máximo de letras visíveis (MAXLETRAS)
    } LetrasQueue;

    typedef struct _jogadorarray {
        jogador* array[MAXJOGADORES];
        int total;
    } arrayj;

    typedef struct palavras {
        TCHAR *palavra;
        BOOL adivinhada;
    }palavras;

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

    int maxletras;
    int Ritmo;
} SharedMem;






    typedef struct _ControlData {
        unsigned int shutdown;
        unsigned int id;
        HANDLE hMapFile;
        SharedMem* sharedMem;
        HANDLE hMutex;
        HANDLE hWriteSem;
        HANDLE hReadSem;
    } ControlData;

    typedef struct pipes {
        arrayj* jogadoresA;
        HANDLE hPipes[MAXJOGADORES];
        HANDLE hThreads[MAXJOGADORES];
        int clientCount;
        //int conectado;
        HANDLE hMutex; 
        palavras* palavras[QNTPALAVRAS];
        int maxLetras, ritmo;
        LetrasQueue filaLetras;
        BOOL START;
        HANDLE hEventStop;  
        ControlData* cdata;
        ControlData* cdataP;
    } pipes;

    typedef struct _ThreadData {
        pipes* pipe;
        int i;
    } ThreadData;
//letras.c
int palavrasPede(TCHAR* palavras[]);
void imprimir_letras(TCHAR letras[], int MAXLETRAS);
int contar_ocorrencias_na_palavra(const TCHAR* palavra, TCHAR letra, int MAXLETRAS);
int palavra_adivinhada(const TCHAR* palavra, const TCHAR letras[], int MAXLETRAS);
TCHAR gerar_letra(const TCHAR* palavras[], const TCHAR letras_visiveis[], int num_palavras, int MAXLETRAS);
void remover_letras(TCHAR letras[], const TCHAR* palavra, int MAXLETRAS);
void inicializar_letras_queue(LetrasQueue* q, int max);
void adicionar_letra_queue(LetrasQueue* q, TCHAR nova);
int contar_letra_na_palavra(const TCHAR* palavra);
BOOL letras_visiveis(const TCHAR* palavra, const TCHAR letras_visiveis[], int maxLetras);
void guardarpalavras(palavras* palavras[]);
void atualizar_shared_mem(pipes* pipe);

//Reg.c
int eliminaParametrosDoRegistry();
void lerParametrosDoRegistry(int* maxLetras, int* ritmo);

//Comandos.c
BOOL UserComand(TCHAR* buff, pipes* pipe, int i);
void remover_jogador_e_reorganizar(pipes* pipe, int indiceRemover);

//arbitro.h
DWORD WINAPI ComandoAdministradorThread(LPVOID p);


