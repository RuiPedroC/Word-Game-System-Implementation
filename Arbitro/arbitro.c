#include "library.h"


BOOL initMemAndSync(ControlData* cdata) {
    cdata->hMapFile = OpenFileMapping(FILE_MAP_ALL_ACCESS, FALSE, SHM_NAME);
    if (cdata->hMapFile == NULL) {
        cdata->hMapFile = CreateFileMapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(SharedMem), SHM_NAME);
        if (cdata->hMapFile == NULL) return FALSE;
    }

    cdata->sharedMem = (SharedMem*)MapViewOfFile(cdata->hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedMem));
    if (cdata->sharedMem == NULL) return FALSE;

    cdata->hMutex = CreateMutex(NULL, FALSE, MUTEX_NAME);
    cdata->hWriteSem = CreateSemaphore(NULL, BUFFER_SIZE, BUFFER_SIZE, SEM_WRITE_NAME);
    cdata->hReadSem = CreateSemaphore(NULL, 0, BUFFER_SIZE, SEM_READ_NAME);
    if (!cdata->hMutex || !cdata->hWriteSem || !cdata->hReadSem) return FALSE;

    WaitForSingleObject(cdata->hMutex, INFINITE);
    ReleaseMutex(cdata->hMutex);

    return TRUE;
}
BOOL initMemAndSync2(ControlData* cdata) {
    cdata->hMapFile = OpenFileMapping(FILE_MAP_ALL_ACCESS, FALSE, SHM_NAME2);
    if (cdata->hMapFile == NULL) {
        cdata->hMapFile = CreateFileMapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(SharedMem), SHM_NAME2);
        if (cdata->hMapFile == NULL) return FALSE;
    }

    cdata->sharedMem = (SharedMem*)MapViewOfFile(cdata->hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedMem));
    if (cdata->sharedMem == NULL) return FALSE;

    cdata->hMutex = CreateMutex(NULL, FALSE, MUTEX_NAME);
    cdata->hWriteSem = CreateSemaphore(NULL, BUFFER_SIZE, BUFFER_SIZE, SEM_WRITE_NAME);
    cdata->hReadSem = CreateSemaphore(NULL, 0, BUFFER_SIZE, SEM_READ_NAME);
    if (!cdata->hMutex || !cdata->hWriteSem || !cdata->hReadSem) return FALSE;

    WaitForSingleObject(cdata->hMutex, INFINITE);
    ReleaseMutex(cdata->hMutex);

    return TRUE;
}

DWORD WINAPI EnviaJogoThread(LPVOID p) {
    pipes* pipe = (pipes*)p;
    TCHAR buf[256];
    DWORD n;

    inicializar_letras_queue(&pipe->filaLetras, pipe->maxLetras);

    while (pipe->clientCount == 0 && WaitForSingleObject(pipe->hEventStop, 0) != WAIT_OBJECT_0) {
        Sleep(500);
    }

    while (WaitForSingleObject(pipe->hEventStop, 0) != WAIT_OBJECT_0) {
        TCHAR letra = gerar_letra((const TCHAR**)pipe->palavras, pipe->filaLetras.letras, QNTPALAVRAS, pipe->maxLetras);
        adicionar_letra_queue(&pipe->filaLetras, letra);

        TCHAR linhaLetras[256] = _T("Letras: ");
        for (int i = 0; i < pipe->filaLetras.max; i++) {
            TCHAR tmp[4];
            _stprintf_s(tmp, 4, _T("%c "), pipe->filaLetras.letras[i]);
            _tcscat_s(linhaLetras, 256, tmp);
        }

        WaitForSingleObject(pipe->cdata->hMutex, INFINITE);
        memcpy(pipe->cdata->sharedMem->letrasVisiveis, pipe->filaLetras.letras, sizeof(TCHAR) * pipe->maxLetras);
        pipe->cdata->sharedMem->maxletras = pipe->maxLetras;
        pipe->cdata->sharedMem->Ritmo = pipe->ritmo;
        ReleaseMutex(pipe->cdata->hMutex);

        Sleep(pipe->ritmo * 1000);
    }

    return 0;
}
BOOL VerificaNome(TCHAR* nome, arrayj* jogadores) {
    for (int i = 0; i < jogadores->total; i++) {
        if (_tcsicmp(nome, jogadores->array[i]->nome) == 0) {
            return TRUE;
        }
    }

    return FALSE;
}
BOOL CONECTOU(pipes* pipe) {
    TCHAR msg[256];
    DWORD written;
    _stprintf_s(msg, 256, _T("INFO: Jogador %s juntou-se ao jogo."), pipe->jogadoresA->array[pipe->jogadoresA->total-1]->nome);
    //_tprintf(_T("%s"), pipe->jogadoresA->array[pipe->jogadoresA->total-1]->nome);

    for (int i = 0; i < pipe->clientCount - 1; ++i) {
        if (pipe->hPipes[i] != INVALID_HANDLE_VALUE) {
            WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &written, NULL);
        }
    }
    atualizar_shared_mem(pipe);
}
BOOL REMOVIDO(pipes* pipe, TCHAR* nomeRemovido) {
    TCHAR msg[256];
    DWORD written;
    _stprintf_s(msg, 256, _T("INFO: Jogador %s foi removido.\n"), nomeRemovido);

    for (int i = 0; i < pipe->clientCount; ++i) {
        if (pipe->hPipes[i] != INVALID_HANDLE_VALUE) {
            WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &written, NULL);
        }
    }
    atualizar_shared_mem(pipe);
    return TRUE;
}



DWORD WINAPI RecebeJogadorIndividualThread(LPVOID p) {
    ThreadData* tdata = (ThreadData*)p;
    pipes* pipe = tdata->pipe;
    int i = tdata->i;
    free(tdata);
    TCHAR buf[256];
    DWORD n, written;
    jogador* jog = pipe->jogadoresA->array[i];
    jogador* novoLider = NULL;
    int ultimoLiderId = -1;
    TCHAR msg[256];



    _tprintf(_T("%d \n"), i);
    while (WaitForSingleObject(pipe->hEventStop, 0) != WAIT_OBJECT_0 && pipe->hPipes[i] != INVALID_HANDLE_VALUE) {
        OVERLAPPED ov = { 0 };
        ov.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        if (!ov.hEvent) break;

        BOOL ret = ReadFile(pipe->hPipes[i], buf, sizeof(buf) - sizeof(TCHAR), &n, &ov);
        if (!ret && GetLastError() == ERROR_IO_PENDING) {
            if (WaitForSingleObject(ov.hEvent, INFINITE) == WAIT_OBJECT_0) {
                if (!GetOverlappedResult(pipe->hPipes[i], &ov, &n, FALSE)) {
                    CloseHandle(ov.hEvent);
                    continue;
                }
            }
        }
        else if (!ret) {
            DWORD err = GetLastError();
            if (err == ERROR_BROKEN_PIPE || err == ERROR_OPERATION_ABORTED) {
                _tprintf(_T("[INFO] Pipe fechado do jogador %s.\n"),jog->nome);
                remover_jogador_e_reorganizar(pipe, i);
                pipe->clientCount--;
                CloseHandle(pipe->hPipes[i]);
                pipe->hPipes[i] = INVALID_HANDLE_VALUE;
                CloseHandle(ov.hEvent);
                return 0;
            }
        }


        buf[n / sizeof(TCHAR)] = '\0';
       
        if (!jog->registado && n>0) {
            if (!VerificaNome(buf, pipe->jogadoresA)) {
                _tcsncpy_s(jog->nome, 20, buf, _TRUNCATE);
                jog->registado = TRUE;
                _tprintf(_T("[INFO] Jogador %d registado como '%s'\n"), i, jog->nome);
                CONECTOU(pipe);
                
            }
            else {
                _tprintf(_T("[INFO] Nome '%s' já está em uso. Escolha outro.\n"), buf);
                TCHAR msg[] = _T("ERRO: Nome já registado. Envia outro nome.");
                WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &written, NULL);
            }
        }
        else if(n > 0){
            int vezes;
            BOOL existe = FALSE;
            _tprintf(_T("[Jogador %s]: %s\n"), jog->nome, buf);

            if (buf[0] == _T(':')) {
                UserComand(buf, pipe, i);
            }
            else {
                for (int j = 0; j < QNTPALAVRAS; j++) {
                    if (_tcsicmp(buf, pipe->palavras[j]->palavra) == 0 &&
                        letras_visiveis(pipe->palavras[j]->palavra, pipe->filaLetras.letras, pipe->maxLetras)) {
                        existe = TRUE;
                        vezes = contar_letra_na_palavra(pipe->palavras[j]->palavra);
                        jog->pontos += vezes;
                        remover_letras(pipe->filaLetras.letras, pipe->palavras[j]->palavra, pipe->maxLetras);

                        for (int k = 0; k < pipe->jogadoresA->total; k++) {
                            _stprintf_s(msg, 256, _T("Jogador %s adivinhou a palavra\n"), jog->nome);
                            if (pipe->hPipes[k] != INVALID_HANDLE_VALUE) {
                                WriteFile(pipe->hPipes[k], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &written, NULL);
                            }
                        }
                        atualizar_shared_mem(pipe);
                    }
                }

                if (!existe) {
                    vezes = contar_letra_na_palavra(buf);
                    jog->pontos -= vezes;
                    _stprintf_s(msg, 256, _T("Jogador %s errou: %d pontos\n"), jog->nome, jog->pontos);
                    WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &written, NULL);
                }

                for (int j = 0; j < pipe->jogadoresA->total; j++) {
                    if (novoLider == NULL || pipe->jogadoresA->array[j]->pontos > novoLider->pontos) {
                        novoLider = pipe->jogadoresA->array[j];
                    }
                }

                if (novoLider != NULL && novoLider->id != ultimoLiderId) {
                    _stprintf_s(msg, 256, _T("Novo líder: %s com %d pontos\n"), novoLider->nome, novoLider->pontos);
                    ultimoLiderId = novoLider->id;
                    for (int k = 0; k < pipe->jogadoresA->total; k++) {
                        if (pipe->hPipes[k] != INVALID_HANDLE_VALUE) {
                            WriteFile(pipe->hPipes[k], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &written, NULL);
                        }
                    }
                    atualizar_shared_mem(pipe);
                }
            }
        }

        CloseHandle(ov.hEvent);
        Sleep(100);
    }

    
    return 0;
} 




void cleanup(ControlData* cdata, pipes* pipe) {
    if (cdata->sharedMem) UnmapViewOfFile(cdata->sharedMem);
    if (cdata->hMapFile) CloseHandle(cdata->hMapFile);
    if (cdata->hMutex) CloseHandle(cdata->hMutex);
    if (cdata->hWriteSem) CloseHandle(cdata->hWriteSem);
    if (cdata->hReadSem) CloseHandle(cdata->hReadSem);
    if (pipe->hMutex) CloseHandle(pipe->hMutex);
    if (pipe->hEventStop) CloseHandle(pipe->hEventStop);
}


DWORD WINAPI ComandoAdministradorThread(LPVOID p) {
    pipes* pipe = (pipes*)p;
    TCHAR cmd[256];

    while (WaitForSingleObject(pipe->hEventStop, 0) != WAIT_OBJECT_0) {

        _fgetts(cmd, 256, stdin);

        size_t len = _tcslen(cmd);
        if (len > 0 && cmd[len - 1] == '\n') cmd[len - 1] = '\0'; 



        //ENCERRAR
        if (_tcsicmp(cmd, _T("encerrar")) == 0) {
            _tprintf(_T("[Admin] Jogo encerrado!\n"));
            SetEvent(pipe->hEventStop); 

            for (int i = 0; i < pipe->clientCount; ++i) {
                if (pipe->hPipes[i] != INVALID_HANDLE_VALUE) {
                    FlushFileBuffers(pipe->hPipes[i]);
                    DisconnectNamedPipe(pipe->hPipes[i]);
                    CloseHandle(pipe->hPipes[i]);
                    pipe->hPipes[i] = INVALID_HANDLE_VALUE;
                }
            }
            break;
        }



        //LISTAR
        else if (_tcsicmp(cmd, _T("listar")) == 0) {
            _tprintf(_T("Lista de jogadores:\n"));
            for (int i = 0; i < pipe->clientCount; i++) {
                jogador* j = pipe->jogadoresA->array[i];
                if (j->registado) {
                    _tprintf(_T("ID: %d | Nome: %s | Pontos: %d\n"), j->id, j->nome, j->pontos);
                }
            }
        }


        //EXCLUIR
        else if (_tcsnicmp(cmd, _T("excluir "), 8) == 0) {
            TCHAR* username = cmd + 8;
            BOOL encontrado = FALSE;

            for (int i = 0; i < pipe->clientCount; i++) {
                jogador* j = pipe->jogadoresA->array[i];
                if (j->registado && _tcsicmp(j->nome, username) == 0) {
                    _tprintf(_T("[Admin] Jogador '%s' será removido.\n"), username);
                    j->registado = FALSE;
                    encontrado = TRUE;
                    TCHAR msg[] = _T("INFO: Foste removido do jogo pelo administrador.");
                    DWORD written;
                    WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &written, NULL);
                    TCHAR nomeRemovido[20];
                    _tcscpy_s(nomeRemovido,sizeof(nomeRemovido), j->nome); // guarda o nome antes de remover
                    remover_jogador_e_reorganizar(pipe, i);
                    pipe->clientCount--;
                    REMOVIDO(pipe, nomeRemovido);

                }
            }

            if (!encontrado) {
                _tprintf(_T("[Admin] Jogador '%s' não encontrado.\n"), username);
            }
            
        }


        //INICIARBOT
        else if (_tcsnicmp(cmd, _T("iniciarbot "), 11) == 0) {
            TCHAR* parametros = cmd + 11;
            int tempo;
            BOOL existe = FALSE;
            TCHAR* espaco = _tcschr(parametros, _T(' '));
            if (espaco != NULL) {
                // Separar o nome e o tempo
                *espaco = _T('\0');  
                TCHAR* username = parametros;
                TCHAR* tempo_str = espaco + 1;

                
                int tempo = _ttoi(tempo_str);

                
                _tprintf(_T("[Admin] A tentar iniciar bot '%s' com tempo %d...\n"), username, tempo);

                if (pipe->clientCount < MAXJOGADORES)
                {
                    for (int i = 0; i < pipe->clientCount; i++) {
                        jogador* j = pipe->jogadoresA->array[i];
                        if (_tcsicmp(username, j->nome) == 0)
                        {
                            existe = TRUE;
                        }
                    }
                }

                if (!existe)
                {
                    TCHAR comando[256];
                    _stprintf_s(comando, sizeof(comando), _T("bot.exe %s %s"), username, tempo_str);

                    STARTUPINFO si = { sizeof(si) };
                    PROCESS_INFORMATION pi;

                    BOOL sucesso = CreateProcess(
                        NULL,            // Aplicação (NULL porque já está na linha de comando)
                        comando,         // Comando completo (caminho do bot + argumentos)
                        NULL,             // Segurança de processo
                        NULL,             // Segurança de thread
                        FALSE,           // Não herda handles
                        CREATE_NEW_CONSOLE, // Cria uma nova janela de consola
                        NULL,            // Ambiente
                        NULL,            // Diretório de trabalho
                        &si,             // Info de startup
                        &pi              // Info do processo criado
                    );

                    if (sucesso) {
                        _tprintf(_T("Bot iniciado numa nova janela com sucesso!\n"));
                        CloseHandle(pi.hProcess);
                        CloseHandle(pi.hThread);
                    }
                    else {
                        _tprintf(_T("Erro ao iniciar o bot.\n"));
                    }

                }
                else
                {
                    _tprintf(_T("NOME JÁ EXISTE\n"));
                }
            }
        }

        //ACELERAR
        else if (_tcsicmp(cmd, _T("acelerar")) == 0) {
            if (pipe->ritmo > 1) {
                pipe->ritmo--;
                _tprintf(_T("[Admin] Ritmo acelerado. Novo valor: %d segundos\n"), pipe->ritmo);
            }
            else {
                _tprintf(_T("[Admin] Ritmo já no mínimo (1 segundo).\n"));
            }
        }

        //TRAVAR
        else if (_tcsicmp(cmd, _T("travar")) == 0) {
            pipe->ritmo++;
            _tprintf(_T("[Admin] Ritmo travado. Novo valor: %d segundos\n"), pipe->ritmo);
        }
        else {
            _tprintf(_T("[Admin] Comando desconhecido: %s\n"), cmd);
        }


        //Sleep(100);
    }
 return 0;
}
void removerFicheiro() {
    if (remove(NOMEFICHEIRO) != 0) {
        _tprintf(_T("[ERRO] Não foi possível remover o ficheiro %s\n"), NOMEFICHEIRO);
    }
    else {
        _tprintf(_T("Ficheiro %s removido com sucesso.\n"), NOMEFICHEIRO);
    }
}


int _tmain(int argc, TCHAR* argv[]) {
    ControlData cdata;
    ThreadData* tdata;
    ControlData cdataP;

    pipes pipe;
    arrayj jogadoresA;
    pipe.START = FALSE;
    pipe.cdata = &cdata;
    pipe.cdataP = &cdataP;
    pipe.clientCount = 0;
    for (int i = 0; i < MAXJOGADORES; i++) {
        jogadoresA.array[i] = (jogador*)malloc(sizeof(jogador));
        jogadoresA.array[i]->nome[0] = _T('\0');
        jogadoresA.array[i]->pontos = 0;
        jogadoresA.array[i]->id = -1;
        jogadoresA.array[i]->registado = FALSE;

    }
    jogadoresA.total = 0;
    pipe.jogadoresA = &jogadoresA;
   
#ifdef UNICODE
    _setmode(_fileno(stdin), _O_WTEXT);
    _setmode(_fileno(stdout), _O_WTEXT);
    _setmode(_fileno(stderr), _O_WTEXT);
#endif

    lerParametrosDoRegistry(&pipe.maxLetras, &pipe.ritmo);
    for (int i = 0; i < QNTPALAVRAS; i++) {
        pipe.palavras[i] = (palavras*)malloc(100 * sizeof(palavras));  
        if (pipe.palavras[i] == NULL) {
            _tprintf(_T("[ERRO] Falha ao alocar memória para palavras[%d].\n"), i);
            return -1;  // Falhou na alocação
        }
        pipe.palavras[i]->palavra = (TCHAR*)malloc(sizeof(TCHAR) * pipe.maxLetras); 
        if (pipe.palavras[i]->palavra == NULL) {
            _tprintf(_T("[ERRO] Falha ao alocar memória para palavra[%d]\n"), i);
            return -1;
        }
    }

    inicializar_letras_queue(&pipe.filaLetras, pipe.maxLetras);
    
    palavrasPede(&pipe.palavras);
    guardarpalavras(&pipe.palavras);


    // Inicializar estrutura dos pipes
    pipe.clientCount = 0;
    pipe.hMutex = CreateMutex(NULL, FALSE, NULL);
    if (pipe.hMutex == NULL) {
        _tprintf_s(_T("[ERRO] Criar mutex para pipes!\n"));
        return -1;
    }

    // Inicializar memória partilhada e sincronização
    if (!initMemAndSync(&cdata)) {
        _tprintf_s(_T("[ERRO] criar/abrir memória partilhada e mecanismos de sincronização.\n"));
        CloseHandle(pipe.hMutex);
        return -1;
    }
    if (!initMemAndSync2(&cdataP)) {
        _tprintf_s(_T("[ERRO] criar/abrir memória partilhada e mecanismos de sincronização.\n"));
        CloseHandle(pipe.hMutex);
        return -1;
    }

   

    pipe.hEventStop = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (pipe.hEventStop == NULL) {
        _tprintf(_T("[ERRO] Criar evento de paragem!\n"));
        return -1;
    }

   

    // Criar thread principal que envia mensagens por pipe
    HANDLE hThread = CreateThread(NULL, 0, EnviaJogoThread, &pipe, 0, NULL);
    if (hThread == NULL) {
        _tprintf_s(_T("[ERRO] Criar ao thread EnviaJogo!\n"));
        CloseHandle(pipe.hMutex);
        return -1;
    }

    

    HANDLE hCmdThread = CreateThread(NULL, 0, ComandoAdministradorThread, &pipe, 0, NULL);
    if (hCmdThread == NULL) {
        _tprintf(_T("[ERRO] Criar thread de comandos!\n"));
        return -1;
    }

    

    // Loop principal de aceitação de jogadores
    while (WaitForSingleObject(pipe.hEventStop, 0) != WAIT_OBJECT_0 && pipe.jogadoresA->total < MAXJOGADORES) {
        TCHAR pipeNameFull[256];
        _stprintf_s(pipeNameFull, 256, PIPE_NAME);

        HANDLE hPipe = CreateNamedPipe(pipeNameFull,
            PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
            PIPE_UNLIMITED_INSTANCES,
            512, 512, 1000, NULL);

        if (hPipe == INVALID_HANDLE_VALUE) {
            _tprintf_s(_T("[ERRO] Criar Named Pipe!\n"));
            break;
        }

        BOOL connected = ConnectNamedPipe(hPipe, NULL) ? TRUE : (GetLastError() == ERROR_PIPE_CONNECTED);
        if (connected) {
            WaitForSingleObject(pipe.hMutex, INFINITE);
            pipe.hPipes[pipe.clientCount] = hPipe;
            pipe.jogadoresA->array[pipe.clientCount]->id = pipe.clientCount;
            
            
            ReleaseMutex(pipe.hMutex);

            tdata = malloc(sizeof(ThreadData));
            tdata->pipe = &pipe;
            tdata->i = pipe.clientCount;
            pipe.jogadoresA->total++;
            
            pipe.hThreads[pipe.clientCount]= CreateThread(NULL, 0, RecebeJogadorIndividualThread, tdata, 0, NULL);
            if (!hThread) {
                _tprintf(_T("[ERRO] Criar thread para jogador %d\n"), pipe.clientCount);
            }
        }
        else {
            CloseHandle(hPipe);
        }
        pipe.clientCount++;
    }

   
    WaitForSingleObject(hThread, INFINITE);
    
    WaitForSingleObject(hCmdThread,INFINITE);
    for (int i = 0; i < pipe.clientCount; i++) {
        if (pipe.hThreads[i] != NULL) {
            WaitForSingleObject(pipe.hThreads[i], INFINITE);
            CloseHandle(pipe.hThreads[i]);
        }
    }

    for (int i = 0; i < pipe.clientCount; i++) {
        if (pipe.hPipes[i] != INVALID_HANDLE_VALUE) {
            CloseHandle(pipe.hPipes[i]);
            pipe.hPipes[i] = INVALID_HANDLE_VALUE;
        }
    }
    CloseHandle(hThread);
   
    CloseHandle(hCmdThread);
    CloseHandle(pipe.hMutex);
    CloseHandle(pipe.hEventStop);
    cleanup(&cdata,&pipe);
    for (int i = 0; i < QNTPALAVRAS; i++) {
        free(pipe.palavras[i]);
    }
    removerFicheiro();
    return 0;
}
