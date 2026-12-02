#ifndef TP2_TABELA_HASH_H
#define TP2_TABELA_HASH_H

#include "entrada_indice.h"

#include "vetor.h"
#include "instrumentacao.h"

using namespace std;

class TabelaHash {
private:
    struct No {
        EntradaIndice entrada;
        No* proximo;
    };
    mutable Estatisticas estatisticas;
    No** baldes;
    size_t capacidade;
    size_t quantidade;

    static size_t posicao(long long poder, size_t tamanho);

    void redimensionar(size_t tamanho);

public:

    int contar_poder(long long poder);
    int contar_baldes_ocupados();
    int contar_no_balde(size_t indice);

    TabelaHash();

    ~TabelaHash();

    TabelaHash(const TabelaHash&) = delete;

    TabelaHash& operator=(const TabelaHash&) = delete;

    void inserir(const EntradaIndice& entrada);

    void remover(const EntradaIndice& entrada);

    void exato(long long poder, Vetor<EntradaIndice>& resultado) const;

    void faixa(long long minimo, long long maximo, Vetor<EntradaIndice>& resultado) const;

    void limpar();

    bool validar() const;

    Estatisticas get_estatisticas() const;

    void zerar_estatisticas();
    unsigned long long memoria_dinamica() const;

    size_t get_capacidade() const;
};

#endif
