#include "library.h"



int palavrasPede(palavras* palavras[]) {
    _tprintf(_T("Que palavras quer que existam no jogo:\n"));

    int i = 0;
    while (i < QNTPALAVRAS) {
        _tprintf(_T("Palavra %d: "), i + 1);
        _fgetts(palavras[i]->palavra,MAX_LETRAS, stdin);
        if (palavras[i]->palavra!= NULL) {
            
            size_t len = _tcslen(palavras[i]->palavra);
            if (len > 0 && palavras[i]->palavra[len - 1] == '\n') {
                palavras[i]->palavra[len - 1] = '\0';
                palavras[i]->adivinhada = FALSE;
            }

            
            if (_tcslen(palavras[i]->palavra) == 0) {
                _tprintf(_T("Não introduziu nenhuma palavra! Tente outra vez.\n"));
                continue;
            }

            i++;
        }
    }

    return 0;
}   

void inicializar_letras_queue(LetrasQueue* q, int max) {
    for (int i = 0; i < max; i++) q->letras[i] = _TEXT('_');
    q->indice = 0;
    q->total = 0;
    q->max = max;
}

void adicionar_letra_queue(LetrasQueue* q, TCHAR nova) {
    if (nova == _TEXT('_')) return;

    // Tenta preencher primeiro um espaço vazio
    for (int i = 0; i < q->max; i++) {
        if (q->letras[i] == _TEXT('_')) {
            q->letras[i] = nova;
            if (q->total < q->max) q->total++;
            return;
        }
    }

   
    q->letras[q->indice] = nova;
    q->indice = (q->indice + 1) % q->max;
}



void imprimir_letras_queue(LetrasQueue* q) {
    _tprintf(_T("Letras visíveis: "));
    for (int i = 0; i < q->max; i++) {
        _tprintf(_T("%c "), q->letras[i]);
    }
    _tprintf(_T("\n"));
}

// Verifica quantas vezes uma letra aparece no vetor de letras
int contar_letras(const TCHAR letras[], TCHAR letra, int MAXLETRAS) {
    int count = 0;
    for (int i = 0; i < MAXLETRAS; i++) {
        if (letras[i] == letra) {
            count++;
        }
    }
    return count;
}

// Verifica quantas vezes uma letra aparece na palavra
int contar_ocorrencias_na_palavra(const TCHAR* palavra, TCHAR letra, int MAXLETRAS) {
    int count = 0;
    for (int i = 0; palavra[i] != _TEXT('\0'); i++) {
        if (palavra[i] == letra) {
            count++;
        }
    }
    return count;
}

 
BOOL palavra_adivinhada(palavras* palavras[], const TCHAR letras[], int MAXLETRAS,int i) {
    if (palavras[i]->adivinhada)
    {
        return TRUE;
    }
    return FALSE;
}

// Sorteia uma letra de um vetor de palavras
TCHAR gerar_letra(palavras* palavras[], const TCHAR letras_visiveis[], int num_palavras, int MAXLETRAS) {
    int tentativas = 0;

    while (tentativas < num_palavras) {
        
        int index = rand() % num_palavras;
        const TCHAR* palavra = palavras[index]->palavra;

        
        if (palavra_adivinhada(palavras,letras_visiveis,MAXLETRAS,index)) {
            continue; //Dá skip se ja foi adivinhada
        }
        
        // Sorteia uma letra dessa palavra
        TCHAR c = palavra[rand() % lstrlen(palavra)];

        
        if (contar_letras(letras_visiveis, c,MAXLETRAS) < contar_ocorrencias_na_palavra(palavra, c,MAXLETRAS)) {
            return c; 
        }

        tentativas++;
    }

    return _TEXT('_');  
}



// Remove letras que formam uma palavra
void remover_letras(TCHAR letras[], const TCHAR* palavra, int MAXLETRAS) {
    int len = lstrlen(palavra);

    for (int i = 0; i < len; i++) {
        for (int j = 0; j < MAXLETRAS; j++) {
            if (letras[j] == palavra[i]) {
                letras[j] = _TEXT('_');
                break;
            }
        }
    }
}

int contar_letra_na_palavra(const TCHAR* palavra) {
    return _tcslen(palavra);
}
BOOL letras_visiveis(const TCHAR* palavra, const TCHAR letras_visiveis[], int maxLetras) {
    int comprimento = _tcslen(palavra);

    for (int i = 0; i < comprimento; i++) {
        TCHAR letra = palavra[i];

        int ocorrencias_na_palavra = contar_ocorrencias_na_palavra(palavra, letra, comprimento);
        int ocorrencias_visiveis = contar_ocorrencias_na_palavra(letras_visiveis, letra, maxLetras);

        if (ocorrencias_visiveis < ocorrencias_na_palavra) {
            return FALSE; 
        }
    }

    return TRUE; 
}
void guardarpalavras(palavras* palavras[]) {
    FILE* f;
    errno_t err= _wfopen_s(&f,NOMEFICHEIRO, _T("w"));
    if (err != 0) {
        _tprintf(_T("[ERRO] Não foi possível criar o ficheiro %s\n"), NOMEFICHEIRO);
        return;
    }

    for (int i = 0; i < QNTPALAVRAS; i++) {
        _ftprintf(f, _T("%s\n"), palavras[i]->palavra);
    }
    fclose(f);
}
