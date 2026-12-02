#ifndef TP2_ATRIBUTO_H
#define TP2_ATRIBUTO_H

#include <string>

using namespace std;

struct Atributo {
    int id;
    string nome;

    Atributo(int identificador, const string& nome_recebido);
};

#endif
