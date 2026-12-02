#include "atributo.h"

using namespace std;

// cria o atributo guardando o identificador e o nome recebidos
Atributo::Atributo(int identificador, const string& nome_recebido)
    : id(identificador), nome(nome_recebido) {}
