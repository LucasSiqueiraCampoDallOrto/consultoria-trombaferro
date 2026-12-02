#ifndef TP2_CONJUNTOS_DISJUNTOS_H
#define TP2_CONJUNTOS_DISJUNTOS_H

#include "vetor.h"

#include "instrumentacao.h"

using namespace std;

class ConjuntosDisjuntos {
private:
    struct Grupo {
        int pai;
        size_t tamanho;
    };
    Vetor<Grupo> grupos;
    Estatisticas estatisticas;

public:

    int contar_isoladas();

    size_t tamanho_grupo(int regiao);

    int contar_grupos();

    Estatisticas get_estatisticas() const;

    void zerar_estatisticas();
    unsigned long long memoria_dinamica() const;

    void adicionar();

    int representante(int regiao);

    void unir(int primeira, int segunda);

    bool conectados(int primeira, int segunda);
};

#endif
