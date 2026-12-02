#ifndef TP2_ARVORE_AVL_H
#define TP2_ARVORE_AVL_H

#include "entrada_indice.h"

#include "vetor.h"
#include "instrumentacao.h"

using namespace std;

class ArvoreAVL {
private:
    struct No {
        EntradaIndice entrada;
        No* esquerda;
        No* direita;
        int altura;

        explicit No(const EntradaIndice& valor);
    };
    No* raiz;
    size_t quantidade = 0;
    mutable Estatisticas estatisticas;

    bool antes(const EntradaIndice& a, const EntradaIndice& b);

    static int altura(No* no);

    static void atualizar_altura(No* no);

    static int equilibrio(No* no);

    No* girar_direita(No* no);

    No* girar_esquerda(No* no);

    No* balancear(No* no);

    No* inserir_no(No* no, const EntradaIndice& entrada);

    No* remover_no(No* no, const EntradaIndice& entrada);

    void coletar(No* no, long long minimo, long long maximo,
                        Vetor<EntradaIndice>& resultado) const;

    static void liberar(No* no);

    static int conferir(No* no, const EntradaIndice* inferior,
                        const EntradaIndice* superior, bool& correto);

public:

    bool existe_poder(long long poder);

    long long maior_poder();

    long long menor_poder();

    ArvoreAVL();

    ~ArvoreAVL();

    ArvoreAVL(const ArvoreAVL&) = delete;

    ArvoreAVL& operator=(const ArvoreAVL&) = delete;

    void inserir(const EntradaIndice& entrada);

    void remover(const EntradaIndice& entrada);

    void faixa(long long minimo, long long maximo, Vetor<EntradaIndice>& resultado) const;

    void limpar();

    bool validar() const;

    Estatisticas get_estatisticas() const;

    void zerar_estatisticas();

    int get_altura() const;
    unsigned long long memoria_dinamica() const;
};

#endif
