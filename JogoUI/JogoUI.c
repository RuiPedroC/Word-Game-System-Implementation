#include <windows.h>
#include <tchar.h>
#include <stdio.h>
#include <io.h>
#include <fcntl.h>

#define REG_PATH "Software\\TrabSO2"
#define SHM_NAME TEXT("SHM_PC")
#define MUTEX_NAME TEXT("MUTEX")
#define SEM_WRITE_NAME TEXT("SEM_WRITE")
#define SEM_READ_NAME TEXT("SEM_READ")
#define BUFFER_SIZE 10
#define MAXLETRAS 12
#define PIPE_NAME _T("\\\\.\\pipe\\jg")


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
    TCHAR letrasVisiveis[MAXLETRAS];
    int maxLetras;
} SharedMem;

typedef struct ThreadData {
    HANDLE hStopEvent;
    HANDLE hPipe;
}ThreadData;

DWORD WINAPI MostraLetrasThread(LPVOID p) {
    ThreadData* tdata=(ThreadData*)p;

    HANDLE hMapFile = OpenFileMapping(FILE_MAP_READ, FALSE, SHM_NAME);
    if (!hMapFile) return 1;

    SharedMem* shared = (SharedMem*)MapViewOfFile(hMapFile, FILE_MAP_READ, 0, 0, sizeof(SharedMem));
    if (!shared) return 1;

    TCHAR letrasAntigas[MAXLETRAS] = { 0 };

    while (WaitForSingleObject(tdata->hStopEvent, 100) == WAIT_TIMEOUT ) {
        BOOL alterou = FALSE;
        for (int i = 0; i < shared->maxLetras; i++) {
            if (shared->letrasVisiveis[i] != letrasAntigas[i]) {
                alterou = TRUE;
                break;
            }
        }

        if (alterou) {
            memcpy(letrasAntigas, shared->letrasVisiveis, sizeof(TCHAR) * shared->maxLetras);
            _tprintf(_T("Letras: "));
            for (int i = 0; i < shared->maxLetras; i++) {
                TCHAR c = shared->letrasVisiveis[i];
                _tprintf(_T("%c "), c ? c : '_');
            }
            fflush(stdout);
            _tprintf(_T("\n"));
        }
        Sleep(200);
    }
    UnmapViewOfFile(shared);
    CloseHandle(hMapFile);
    return 0;
}

DWORD WINAPI EnviaArbitroThread(LPVOID p) {
    ThreadData* tdata = (ThreadData*)p;
    TCHAR buf[256];
    DWORD n;

    while (WaitForSingleObject(tdata->hStopEvent, 0) == WAIT_TIMEOUT) {
        _fgetts(buf, 256, stdin);
        buf[_tcslen(buf) - 1] = '\0';

        if (_tcsicmp(buf, _T("fim")) == 0) {
            _tprintf(_T("[Jogador] Fim do jogo.\n"));
            SetEvent(tdata->hStopEvent);
            break;
        }

        OVERLAPPED ovWrite = { 0 };
        ovWrite.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        if (!ovWrite.hEvent) break;

        BOOL success = WriteFile(tdata->hPipe, buf, (DWORD)_tcslen(buf) * sizeof(TCHAR), &n, &ovWrite);
        if (!success && GetLastError() == ERROR_IO_PENDING) {
            if (WaitForSingleObject(ovWrite.hEvent, INFINITE) == WAIT_OBJECT_0) {
                if (!GetOverlappedResult(tdata->hPipe, &ovWrite, &n, FALSE)) {
                    if (GetLastError() == ERROR_BROKEN_PIPE) {
                        _tprintf(_T("[ERRO] O árbitro fechou a ligação.\n"));
                        SetEvent(tdata->hStopEvent);
                        break;
                    }
                }
            }
        }
        else if (!success && GetLastError() == ERROR_BROKEN_PIPE) {
            _tprintf(_T("[ERRO] O árbitro fechou a ligação.\n"));
            SetEvent(tdata->hStopEvent);
            break;
        }

        CloseHandle(ovWrite.hEvent);
    }

    return 0;
}

int _tmain(int argc, TCHAR* argv[]) {
    TCHAR buf[256];
    DWORD n;
    ThreadData tdata;
    

    _setmode(_fileno(stdin), _O_U16TEXT);
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stderr), _O_U16TEXT);

    if (argc < 2) {
        _tprintf(_T("[ERRO] Nome de utilizador não especificado.\n"));
        return -1;
    }

    if (!WaitNamedPipe(PIPE_NAME, NMPWAIT_WAIT_FOREVER)) {
        _tprintf(_T("[ERRO] Esperar pelo pipe '%s'\n"), PIPE_NAME);
        return -1;
    }

    tdata.hPipe = CreateFile(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (tdata.hPipe == INVALID_HANDLE_VALUE) {
        _tprintf(_T("[ERRO] Ligar ao pipe '%s'! (CreateFile)\n"), PIPE_NAME);
        return -1;
    }

    tdata.hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!tdata.hStopEvent) {
        _tprintf(_T("[ERRO] Criar evento de paragem.\n"));
        CloseHandle(tdata.hPipe);
        return -1;
    }

    // Enviar nome
    WriteFile(tdata.hPipe, argv[1], (DWORD)_tcslen(argv[1]) * sizeof(TCHAR), &n, NULL);

    HANDLE hMostra = CreateThread(NULL, 0, MostraLetrasThread, &tdata, 0, NULL);
    HANDLE hEnvia = CreateThread(NULL, 0, EnviaArbitroThread, &tdata, 0, NULL);

    while (WaitForSingleObject(tdata.hStopEvent, 0) == WAIT_TIMEOUT) {
        OVERLAPPED ov = { 0 };
        ov.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        if (!ov.hEvent) break;

        BOOL ret = ReadFile(tdata.hPipe, buf, sizeof(buf) - sizeof(TCHAR), &n, &ov);
        if (!ret && GetLastError() == ERROR_IO_PENDING) {
            if (WaitForSingleObject(ov.hEvent, INFINITE) == WAIT_OBJECT_0) {
                if (!GetOverlappedResult(tdata.hPipe, &ov, &n, FALSE)) {
                    DWORD err = GetLastError();
                    if (err == ERROR_BROKEN_PIPE) {
                        _tprintf(_T("[INFO] O árbitro encerrou a ligação.\n"));
                        SetEvent(tdata.hStopEvent);
                        CloseHandle(ov.hEvent);
                        break;
                    }
                }
                else {
                    buf[n / sizeof(TCHAR)] = '\0';
                    _tprintf(_T("[Árbitro]: %s\n"), buf);
                }
            }
        }
        else if (ret && n > 0) {
            buf[n / sizeof(TCHAR)] = '\0';
            _tprintf(_T("[Árbitro]: %s\n"), buf);
        }
        else if (!ret) {
            DWORD err = GetLastError();
            _tprintf(_T("[Info]Jogo Encerrado\n"), err);
            SetEvent(tdata.hStopEvent);
            break;
        }

        CloseHandle(ov.hEvent);
        Sleep(100);
    }

    WaitForSingleObject(hMostra, INFINITE);
    WaitForSingleObject(hEnvia, INFINITE);

    CloseHandle(hMostra);
    CloseHandle(hEnvia);
    CloseHandle(tdata.hStopEvent);
    CloseHandle(tdata.hPipe);
    return 0;
}
