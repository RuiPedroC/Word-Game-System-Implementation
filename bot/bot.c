#include "libraryBot.h"

#define PIPE_NAME _T("\\\\.\\pipe\\jg")



DWORD WINAPI MostraLetrasThread(LPVOID p) {
    Thread* tdata = (Thread*)p;
    HANDLE hMapFile = OpenFileMapping(FILE_MAP_READ, FALSE, SHM_NAME);
    if (!hMapFile) return 1;

    SharedMem* shared = (SharedMem*)MapViewOfFile(hMapFile, FILE_MAP_READ, 0, 0, sizeof(SharedMem));
    if (!shared) return 1;

    TCHAR letrasAntigas[MAX_LETRAS] = { 0 };

    while (WaitForSingleObject(tdata->hStopEvent, 100) == WAIT_TIMEOUT) {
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

int lerpalavras(palavras* palavras[]) {
    FILE* f;
    errno_t err = _wfopen_s(&f, NOMEFICHEIRO, _T("r"));
    if (err != 0) {
        return -1;
    }

    int i = 0;
    while (i < QNTPALAVRAS && _fgetts(palavras[i]->palavra, MAX_LETRAS, f) != NULL) {
        size_t len = wcslen(palavras[i]->palavra);
        if (len > 0 && palavras[i]->palavra[len - 1] == L'\n') {
            palavras[i]->palavra[len - 1] = L'\0';
        }
        i++;
    }
    fclose(f);
    return 0;
}

DWORD WINAPI respondeBOT(LPVOID p) {
    Thread* Tdata = (Thread*)p;
    DWORD n;

    while (WaitForSingleObject(Tdata->hStopEvent, 0) == WAIT_TIMEOUT) {
        Sleep(Tdata->tempoReacao * 1000);
        int i = rand() % QNTPALAVRAS;
        OVERLAPPED ovWrite = { 0 };
        ovWrite.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        BOOL ok = WriteFile(Tdata->hpipe, Tdata->palavraA[i]->palavra, (DWORD)_tcslen(Tdata->palavraA[i]->palavra) * sizeof(TCHAR), &n, &ovWrite);
        if (!ok && GetLastError() == ERROR_IO_PENDING) {
            WaitForSingleObject(ovWrite.hEvent, INFINITE);
            GetOverlappedResult(Tdata->hpipe, &ovWrite, &n, FALSE);
        }
        else if (!ok && GetLastError() == ERROR_BROKEN_PIPE) {
            _tprintf(_T("[Bot] Pipe encerrado pelo árbitro.\n"));
            SetEvent(Tdata->hStopEvent);
            CloseHandle(ovWrite.hEvent);
            break;
        }
        CloseHandle(ovWrite.hEvent);
        _tprintf(_T("[Bot] Resposta enviada: %s\n"), Tdata->palavraA[i]->palavra);
    }
    return 0;
}

int _tmain(int argc, LPTSTR argv[]) {
    TCHAR buf[256];
    BOOL ret;
    DWORD n;
    Thread Tdata;

#ifdef UNICODE
    _setmode(_fileno(stdin), _O_WTEXT);
    _setmode(_fileno(stdout), _O_WTEXT);
    _setmode(_fileno(stderr), _O_WTEXT);
#endif

    Tdata.hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!Tdata.hStopEvent) {
        _tprintf(_T("[ERRO] Criar evento de paragem.\n"));
        return -1;
    }

    for (int i = 0; i < QNTPALAVRAS; i++) {
        Tdata.palavraA[i] = (palavras*)malloc(sizeof(palavras));
        if (!Tdata.palavraA[i]) return -1;
        Tdata.palavraA[i]->palavra = (TCHAR*)malloc(sizeof(TCHAR) * MAX_LETRAS);
        if (!Tdata.palavraA[i]->palavra) return -1;
    }

    if (lerpalavras(Tdata.palavraA) == -1) {
        _tprintf(_T("[ERRO] Não foi possível abrir o ficheiro %s\n"), NOMEFICHEIRO);
        return -1;
    }

    if (!WaitNamedPipe(PIPE_NAME, NMPWAIT_WAIT_FOREVER)) {
        _tprintf(_T("[ERRO] Esperar pelo pipe '%s'\n"), PIPE_NAME);
        exit(-1);
    }

    Tdata.hpipe = CreateFile(PIPE_NAME, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (Tdata.hpipe == INVALID_HANDLE_VALUE) {
        _tprintf_s(_T("[ERRO] Ligar ao pipe '%s'! (CreateFile)\n"), PIPE_NAME);
        exit(-1);
    }

    _tprintf_s(_T("Ligado ao árbitro!\n"));

    if (argc < 3) {
        _tprintf(_T("[ERRO] Falta indicar o nome do bot!\n"));
        CloseHandle(Tdata.hpipe);
        return -1;
    }

    Tdata.tempoReacao = _ttoi(argv[2]);

    WriteFile(Tdata.hpipe, argv[1], (DWORD)_tcslen(argv[1]) * sizeof(TCHAR), &n, NULL);

    HANDLE hMostraThread = CreateThread(NULL, 0, MostraLetrasThread, &Tdata, 0, NULL);
    HANDLE hrespondeBOT = CreateThread(NULL, 0, respondeBOT, &Tdata, 0, NULL);

    while (WaitForSingleObject(Tdata.hStopEvent, 0) == WAIT_TIMEOUT) {
        OVERLAPPED ov = { 0 };
        ov.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        if (!ov.hEvent) break;

        ret = ReadFile(Tdata.hpipe, buf, sizeof(buf) - sizeof(TCHAR), &n, &ov);
        if (!ret && GetLastError() == ERROR_IO_PENDING) {
            if (WaitForSingleObject(ov.hEvent, INFINITE) == WAIT_OBJECT_0) {
                if (!GetOverlappedResult(Tdata.hpipe, &ov, &n, FALSE)) {
                    DWORD err = GetLastError();
                    if (err == ERROR_BROKEN_PIPE) {
                        _tprintf(_T("[INFO] Pipe foi fechado.\n"));
                        SetEvent(Tdata.hStopEvent);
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
        else {
            DWORD err = GetLastError();
            _tprintf(_T("[ERRO] ReadFile falhou (%d).\n"), err);
            SetEvent(Tdata.hStopEvent);
            break;
        }

        CloseHandle(ov.hEvent);
        Sleep(100);
    }

    WaitForSingleObject(hMostraThread, INFINITE);
    WaitForSingleObject(hrespondeBOT, INFINITE);
    CloseHandle(hMostraThread);
    CloseHandle(hrespondeBOT);
    CloseHandle(Tdata.hpipe);
    CloseHandle(Tdata.hStopEvent);
    return 0;
}
