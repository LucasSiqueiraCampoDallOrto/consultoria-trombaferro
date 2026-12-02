#ifndef TP2_CLIENTE_H
#define TP2_CLIENTE_H

#include <string>

#include "vetor.h"

using namespace std;

struct ValorAtributo {
    int atributo;
    long long valor;
};

class Cliente {
private:
    int id;
    string nome;
    Vetor<ValorAtributo> build;
    long long poder;
    bool ativo;

public:

    int atributo_mais_forte();
    int contar_atributos_negativos();
    int contar_atributos_positivos();

    Cliente(int identificador, const string& nome_recebido,
            Vetor<ValorAtributo>& valores);

    int get_id() const;

    const string& get_nome() const;
    long long get_poder() const;
    long long valor_atributo(int atributo) const;

    bool esta_ativo() const;

    void encerrar();
    unsigned long long memoria_estimada() const;
};

#endif
