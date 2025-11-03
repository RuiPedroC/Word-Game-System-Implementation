#include <windows.h>
#include <tchar.h>
#include <stdio.h>
#include "painel.h"

HANDLE hMapFile = NULL;
SharedMem* shared = NULL;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        HFONT hFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            VARIABLE_PITCH, TEXT("Segoe UI"));
        SelectObject(hdc, hFont);

        RECT rect;
        GetClientRect(hwnd, &rect);

        TCHAR displayText[2048] = _T("[PAINEL DE JOGO]\n\n");
        if (shared != NULL) {
            _tcscat_s(displayText, 2048, _T("Jogadores ativos:\n"));
            for (int i = 0; i < BUFFER_SIZE; i++) {
                if (shared->buffer[i].id == -1) break;

                _stprintf_s(displayText + _tcslen(displayText), 2048 - _tcslen(displayText),
                    _T("ID: %d | Nome: %s | Pontos: %d\n"),
                    shared->buffer[i].id,
                    shared->buffer[i].nome,
                    shared->buffer[i].pontos);
            }

            _tcscat_s(displayText, 2048, _T("\nLetras visíveis: "));
            for (int i = 0; i < shared->maxletras; i++) {
                TCHAR letra[4];
                _stprintf_s(letra, 4, _T("%c "), shared->letrasVisiveis[i]);
                _tcscat_s(displayText, 2048, letra);
            }

            TCHAR info[128];
            _stprintf_s(info, 128, _T("\n\nMáx Letras: %d | Ritmo: %d\n"), shared->maxletras, shared->Ritmo);
            _tcscat_s(displayText, 2048, info);
        }

        DrawText(hdc, displayText, -1, &rect, DT_LEFT | DT_TOP | DT_WORDBREAK);
        DeleteObject(hFont);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_TIMER:
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
    const TCHAR CLASS_NAME[] = _T("PainelJogoClasse");

    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    if (!RegisterClass(&wc)) {
        MessageBox(NULL, _T("Erro ao registar a classe da janela!"), _T("Erro"), MB_OK);
        return 0;
    }

    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        _T("Painel de Jogo"),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 600, 400,
        NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) {
        DWORD err = GetLastError();
        TCHAR msg[256];
        _stprintf_s(msg, 256, _T("Erro ao criar a janela. Código: %lu"), err);
        MessageBox(NULL, msg, _T("Erro"), MB_OK);
        return 0;
    }

    hMapFile = OpenFileMapping(FILE_MAP_READ, FALSE, SHM_NAME);
    if (hMapFile != NULL) {
        shared = (SharedMem*)MapViewOfFile(hMapFile, FILE_MAP_READ, 0, 0, sizeof(SharedMem));
    }
    else {
        MessageBox(NULL, _T("Falha ao abrir memória partilhada!"), _T("Erro"), MB_OK);
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    SetTimer(hwnd, 1, 1000, NULL); 

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    if (shared != NULL) {
        UnmapViewOfFile(shared);
    }
    if (hMapFile != NULL) {
        CloseHandle(hMapFile);
    }

    return 0;
}
