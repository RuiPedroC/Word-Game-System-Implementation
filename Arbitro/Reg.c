#include "library.h"



int eliminaParametrosDoRegistry() {
    HKEY hKey;

    // Tenta abrir a chave do registry
    if (RegOpenKeyExA(HKEY_CURRENT_USER, REG_PATH, 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS) {
        // Elimina os valores "MAXLETRAS" e "RITMO"
        RegDeleteValueA(hKey, "MAXLETRAS");
        RegDeleteValueA(hKey, "RITMO");

        RegCloseKey(hKey);

        

    }
    else {
        printf("Não foi possível abrir a chave do registry.\n");
        return -1;
    }
    return 0;
}


void lerParametrosDoRegistry(int* maxLetras, int* ritmo) {
    HKEY hKey;
    DWORD disp;
    DWORD value;

    if (RegCreateKeyExA(HKEY_CURRENT_USER, REG_PATH, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, &disp) == ERROR_SUCCESS) {
        if (disp == REG_CREATED_NEW_KEY) {
            value = DEFAULT_MAX_LETRAS;
            RegSetValueExA(hKey, "MAXLETRAS", 0, REG_DWORD, (const BYTE*)&value, sizeof(DWORD));
            *maxLetras = DEFAULT_MAX_LETRAS;

            value = DEFAULT_RITMO;
            RegSetValueExA(hKey, "RITMO", 0, REG_DWORD, (const BYTE*)&value, sizeof(DWORD));
            *ritmo = DEFAULT_RITMO;
        }
        else {
            // MAXLETRAS
            DWORD tamanho = sizeof(DWORD);
            if (RegGetValueA(hKey, NULL, "MAXLETRAS", RRF_RT_REG_DWORD, NULL, &value, &tamanho) != ERROR_SUCCESS)
                value = DEFAULT_MAX_LETRAS;

            if (value > MAX_LETRAS)
                value = MAX_LETRAS;

            *maxLetras = value;
            RegSetValueExA(hKey, "MAXLETRAS", 0, REG_DWORD, (const BYTE*)&value, sizeof(DWORD));

            // RITMO
            tamanho = sizeof(DWORD);
            if (RegGetValueA(hKey, NULL, "RITMO", RRF_RT_REG_DWORD, NULL, &value, &tamanho) != ERROR_SUCCESS)
                value = DEFAULT_RITMO;

            *ritmo = value;
            RegSetValueExA(hKey, "RITMO", 0, REG_DWORD, (const BYTE*)&value, sizeof(DWORD));
        }
        RegCloseKey(hKey);
    }
}


//int main() {
//    int maxLetras, ritmo;
//
//    lerParametrosDoRegistry(&maxLetras, &ritmo);
//
//    printf("=== Teste dos parâmetros no Registry ===\n");
//    printf("MAXLETRAS: %d\n", maxLetras);
//    printf("RITMO: %d\n", ritmo);
//
//    return 0;
//}
