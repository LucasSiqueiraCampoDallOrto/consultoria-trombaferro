#include "sistema_consultoria.h"
#include <iostream>
#include <string>

using namespace std;

// cria a consultoria e lê cada linha para executar os comandos até terminar a entrada
int main() {
    ios::sync_with_stdio(false);
    SistemaConsultoria sistema;
    string linha;
    bool primeira_linha = true;
    while (getline(cin, linha)) {
        if (primeira_linha) {
            if (linha.compare(0, 3, "\xEF\xBB\xBF") == 0) {
                linha.erase(0, 3);
            }
            primeira_linha = false;
        }
        sistema.executar_linha(linha, cout);
    }
    return 0;
}
