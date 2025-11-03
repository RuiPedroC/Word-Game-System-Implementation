#include "library.h"

BOOL UserComand(TCHAR *buff,pipes* pipe,int i) {
	jogador* jog = pipe->jogadoresA->array[i];
	TCHAR msg[256];
	DWORD n;

	if (i < 0 || i >= pipe->jogadoresA->total) return FALSE;
	if (jog == NULL || !jog->registado) return FALSE;
	
	if (_tcsicmp(buff ,_T(":pont"))==0) {
		_stprintf_s(msg,256, _T("Pontuação:%d"), pipe->jogadoresA->array[i]->pontos);
		WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &n, NULL);	
	}
	else if(_tcsicmp(buff, _T(":jogs")) == 0)
	{
		for (int j = 0; j < pipe->jogadoresA->total; j++)
		{
			_stprintf_s(msg, 256, _T("Jogador:%s Pontos:%d\n"),pipe->jogadoresA->array[j]->nome, pipe->jogadoresA->array[j]->pontos);
			WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &n, NULL);
		}
	}
	else if(_tcsicmp(buff, _T(":sair")) == 0)
	{
		_stprintf_s(msg, 256, _T("A sair do jogo"));
		remover_jogador_e_reorganizar(pipe,i);
		pipe->clientCount--;
		CloseHandle(pipe->hPipes[i]);
	}
	else {
		_stprintf_s(msg, 256, _T("Comando Desconhecido"));
		WriteFile(pipe->hPipes[i], msg, (DWORD)_tcslen(msg) * sizeof(TCHAR), &n, NULL);
	}
}



void remover_jogador_e_reorganizar(pipes* pipe, int i) {
	if (i < 0 || i >= pipe->jogadoresA->total) return;

	// Fechar o handle do pipe
	if (pipe->hPipes[i] != INVALID_HANDLE_VALUE) {
		CloseHandle(pipe->hPipes[i]);
		pipe->hPipes[i] = INVALID_HANDLE_VALUE;
	}

	// Libertar memória do jogador
	if (pipe->jogadoresA->array[i]) {
		free(pipe->jogadoresA->array[i]);
		pipe->jogadoresA->array[i] = NULL;
	}

	// Reorganizar jogadores e pipes
	for (int j = i; j < pipe->jogadoresA->total - 1; j++) {
		pipe->jogadoresA->array[j] = pipe->jogadoresA->array[j + 1];
		pipe->jogadoresA->array[j]->id = j;
		pipe->hPipes[j] = pipe->hPipes[j + 1];
	}

	
	pipe->jogadoresA->array[pipe->jogadoresA->total - 1] = NULL;
	pipe->hPipes[pipe->jogadoresA->total - 1] = INVALID_HANDLE_VALUE;

	pipe->jogadoresA->total--;
	pipe->clientCount--;
}
void atualizar_shared_mem(pipes* pipe) {
	for (int i = 0; i < MAXJOGADORES; i++) {
		if (i < pipe->jogadoresA->total) {
			jogador* jog = pipe->jogadoresA->array[i];
			_tcsncpy_s(pipe->cdataP->sharedMem->buffer[i].nome, 100, jog->nome, _TRUNCATE);
			pipe->cdataP->sharedMem->buffer[i].pontos = jog->pontos;
			pipe->cdataP->sharedMem->buffer[i].id = jog->id;
		}
		else {
			pipe->cdataP->sharedMem->buffer[i].id = -1; 
		}
	}

	for (int i = 0; i < pipe->maxLetras; i++) {
		pipe->cdataP->sharedMem->letrasVisiveis[i] = pipe->filaLetras.letras[i];
	}
	pipe->cdataP->sharedMem->maxletras = pipe->maxLetras;
	pipe->cdataP->sharedMem->Ritmo = pipe->ritmo;

	
	return 0;
}
