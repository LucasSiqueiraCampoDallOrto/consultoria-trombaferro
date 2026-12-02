#ifndef TP2_INDICE_H
#define TP2_INDICE_H

#include "arvore_avl.h"

#include "tabela_hash.h"

using namespace std;

class Indice {
private:
    char modo;
    ArvoreAVL arvore;
    TabelaHash tabela;

public:

    Indice();

    char get_modo() const;

    void mudar_modo(char novo_modo);

    void inserir(int id, long long poder);

    void remover(int id, long long poder);

    void buscar_poder(long long poder, Vetor<EntradaIndice>& resultado) const;

    void buscar_faixa(long long minimo, long long maximo, Vetor<EntradaIndice>& resultado) const;

    bool validar() const;

    Estatisticas get_estatisticas() const;

    void zerar_estatisticas();

    int get_altura() const;

    size_t get_baldes() const;
    unsigned long long memoria_estimada() const;
};

#endif
