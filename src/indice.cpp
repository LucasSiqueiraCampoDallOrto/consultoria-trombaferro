#include "indice.h"

#include <limits>
#include <cstdlib>
#include <iostream>

using namespace std;

// cria o índice vazio e começa usando a árvore balanceada
Indice::Indice() : modo('A') {}

// devolve o modo de armazenamento usado pelo índice
char Indice::get_modo() const {
    return modo;
}

// copia os clientes ativos para a nova estrutura e só libera a anterior depois que a troca dá certo
void Indice::mudar_modo(char novo_modo) {
    if (novo_modo != 'A' && novo_modo != 'H') {
        cerr << "Modo de indice invalido." << '\n';
        exit(EXIT_FAILURE);
    }
    if (novo_modo == modo) {
        return;
    }
    Vetor<EntradaIndice> clientes;
    buscar_faixa(numeric_limits<long long>::min(),
                 numeric_limits<long long>::max(), clientes);
    for (size_t i = 0; i < clientes.tamanho(); i = i + 1) {
        if (novo_modo == 'A') {
            arvore.inserir(clientes[i]);
        }
        else {
            tabela.inserir(clientes[i]);
        }
    }
    if (modo == 'A') {
        arvore.limpar();
    }
    else {
        tabela.limpar();
    }
    modo = novo_modo;
}

// encaminha o identificador e o poder do cliente para a estrutura que está em uso
void Indice::inserir(int id, long long poder) {
    EntradaIndice entrada{poder, id};
    if (modo == 'A') {
        arvore.inserir(entrada);
    }
    else {
        tabela.inserir(entrada);
    }
}

// retira o cliente da estrutura que está em uso usando seu poder e identificador
void Indice::remover(int id, long long poder) {
    EntradaIndice entrada{poder, id};
    if (modo == 'A') {
        arvore.remover(entrada);
    }
    else {
        tabela.remover(entrada);
    }
}

// busca os clientes com o poder pedido na estrutura atual e devolve a resposta ordenada
void Indice::buscar_poder(long long poder, Vetor<EntradaIndice>& resultado) const {
    if (modo == 'A') {
        arvore.faixa(poder, poder, resultado);
    }
    else {
        tabela.exato(poder, resultado);
    }
}

// busca os clientes dentro da faixa na estrutura atual e devolve a resposta ordenada
void Indice::buscar_faixa(long long minimo, long long maximo, Vetor<EntradaIndice>& resultado) const {
    if (modo == 'A') {
        arvore.faixa(minimo, maximo, resultado);
    }
    else {
        tabela.faixa(minimo, maximo, resultado);
    }
}

// confere se a árvore e a tabela continuam com suas estruturas corretas
bool Indice::validar() const {

    return arvore.validar() && tabela.validar();

}

// devolve as contagens da estrutura que está em uso no índice
Estatisticas Indice::get_estatisticas() const {
    if (modo == 'A') {
        return arvore.get_estatisticas();
    }
    return tabela.get_estatisticas();
}

// zera as contagens da árvore e da tabela para começar outra medição
void Indice::zerar_estatisticas() {
    arvore.zerar_estatisticas();
    tabela.zerar_estatisticas();
}

// devolve a altura da árvore mantida pelo índice
int Indice::get_altura() const {
    return arvore.get_altura();
}

// devolve quantas posições estão reservadas no vetor de baldes da tabela
size_t Indice::get_baldes() const {
    return tabela.get_capacidade();
}
// estima a memória do índice somando o objeto e os espaços alocados pela árvore e pela tabela
unsigned long long Indice::memoria_estimada() const {
    return sizeof(*this) + arvore.memoria_dinamica() + tabela.memoria_dinamica();
}
