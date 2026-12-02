#include "tabela_hash.h"

#include "ordenacao.h"
#include <cstdint>
#include <limits>
#include <cstdlib>
#include <iostream>

using namespace std;

namespace {
struct CompararResposta {
    Estatisticas* estatisticas;
    // compara os clientes por poder e identificador e conta as comparações usadas na ordenação
    bool operator()(const EntradaIndice& a, const EntradaIndice& b) const {
        contar(estatisticas->comparacoes_ordenacao);
        return entrada_antes(a, b);
    }
};
}

int TabelaHash::contar_poder(long long poder) {
    int clientes = 0;
    for(int i = 0; i < capacidade; i++) {
        No* atual = baldes[i];
        while(atual != nullptr) {
            if(atual->entrada.poder == poder) {
                clientes++;
            }
            atual = atual->proximo;
        }
    }
    return clientes;
}

int TabelaHash::contar_baldes_ocupados() {
    int qt = 0;
    for(int i = 0; i < capacidade; i++) {
        if(baldes[i] != nullptr) qt++;
    }
    return qt;
}

int TabelaHash::contar_no_balde(size_t indice) {
    No* atual = baldes[indice];
    int qt = 0;
    while(atual != nullptr) {
        qt++;
        atual = atual->proximo;
    }
    return qt;
}

// cria a tabela vazia, ainda sem reservar o vetor de baldes
TabelaHash::TabelaHash() : baldes(nullptr), capacidade(0), quantidade(0) {}

// libera os nós e o vetor de baldes antes de destruir a tabela
TabelaHash::~TabelaHash() {
    limpar();
}

// mistura os bits do poder e calcula em qual balde o cliente deve ficar
size_t TabelaHash::posicao(long long poder, size_t tamanho) {
    uint64_t x = static_cast<uint64_t>(poder);
    x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
    x = x ^ (x >> 31);
    return static_cast<size_t>(x % tamanho);
}

// cria um vetor maior de baldes e redistribui os nós que já estavam na tabela
void TabelaHash::redimensionar(size_t tamanho) {
    contar(estatisticas.realocacoes);
    No** novos = new No*[tamanho]();
    for (size_t i = 0; i < capacidade; i = i + 1) {
        No* atual = baldes[i];
        while (atual != nullptr) {
            No* proximo = atual->proximo;
            size_t p = posicao(atual->entrada.poder, tamanho);
            atual->proximo = novos[p];
            novos[p] = atual;
            atual = proximo;
        }
    }
    delete[] baldes;
    baldes = novos;
    capacidade = tamanho;
}

// aumenta a tabela quando precisa e coloca o cliente no início da lista do seu balde
void TabelaHash::inserir(const EntradaIndice& entrada) {
    if (capacidade == 0) {
        redimensionar(16);
    }

    if (quantidade + 1 > capacidade - capacidade / 4) {
        if (capacidade > numeric_limits<size_t>::max() / 2) {
            cerr << "Tabela hash muito grande." << '\n';
            exit(EXIT_FAILURE);
        }
        redimensionar(capacidade * 2);
    }
    size_t p = posicao(entrada.poder, capacidade);

    if (baldes[p] != nullptr) {
        contar(estatisticas.colisoes);
    }
    No* novo = new No{entrada, baldes[p]};
    baldes[p] = novo;
    quantidade = quantidade + 1;
}

// procura o cliente no balde do seu poder e retira só o nó correspondente
void TabelaHash::remover(const EntradaIndice& entrada) {
    if (capacidade == 0) {
        return;
    }
    size_t p = posicao(entrada.poder, capacidade);
    No* anterior = nullptr;
    No* atual = baldes[p];
    while (atual != nullptr) {
        contar(estatisticas.nos_visitados);
        contar(estatisticas.comparacoes);
        if (atual->entrada.id == entrada.id && atual->entrada.poder == entrada.poder) {
            if (anterior == nullptr) {
                baldes[p] = atual->proximo;
            }
            else {
                anterior->proximo = atual->proximo;
            }
            delete atual;
            quantidade = quantidade - 1;
            return;
        }
        anterior = atual;
        atual = atual->proximo;
    }
}

// procura no balde do poder pedido e ordena os clientes encontrados pelo identificador
void TabelaHash::exato(long long poder, Vetor<EntradaIndice>& resultado) const {
    resultado.limpar();
    if (capacidade == 0) {
        return;
    }
    size_t p = posicao(poder, capacidade);
    No* atual = baldes[p];
    while (atual != nullptr) {
        contar(estatisticas.nos_visitados);
        contar(estatisticas.comparacoes);
        if (atual->entrada.poder == poder) {
            resultado.adicionar(atual->entrada);
        }
        atual = atual->proximo;
    }
    ordenar(resultado, CompararResposta{&estatisticas});
}

// percorre os baldes, separa os clientes da faixa e ordena a resposta por poder e identificador
void TabelaHash::faixa(long long minimo, long long maximo, Vetor<EntradaIndice>& resultado) const {
    resultado.limpar();
    if (minimo > maximo) {
        return;
    }
    for (size_t i = 0; i < capacidade; i = i + 1) {
        No* atual = baldes[i];
        while (atual != nullptr) {
            contar(estatisticas.nos_visitados);
            contar(estatisticas.comparacoes);
            if (atual->entrada.poder >= minimo) {
                contar(estatisticas.comparacoes);
                if (atual->entrada.poder <= maximo) {
                    resultado.adicionar(atual->entrada);
                }
            }
            atual = atual->proximo;
        }
    }
    ordenar(resultado, CompararResposta{&estatisticas});
}

// libera todas as listas e o vetor de baldes e deixa a tabela vazia
void TabelaHash::limpar() {
    for (size_t i = 0; i < capacidade; i = i + 1) {
        No* atual = baldes[i];
        while (atual != nullptr) {
            No* proximo = atual->proximo;
            delete atual;
            atual = proximo;
        }
    }
    delete[] baldes;
    baldes = nullptr;
    capacidade = 0;
    quantidade = 0;
}

// confere se cada cliente está no balde certo e se a quantidade de nós bate com o total guardado
bool TabelaHash::validar() const {
    size_t contagem = 0;
    for (size_t i = 0; i < capacidade; i = i + 1) {
        No* atual = baldes[i];
        while (atual != nullptr) {
            if (posicao(atual->entrada.poder, capacidade) != i) {
                return false;
            }
            contagem = contagem + 1;
            atual = atual->proximo;
        }
    }
    return contagem == quantidade;
}

// devolve uma cópia das contagens acumuladas pela estrutura
Estatisticas TabelaHash::get_estatisticas() const {
    return estatisticas;
}

// zera as contagens para começar uma nova medição
void TabelaHash::zerar_estatisticas() {
    estatisticas = Estatisticas();
}
// estima o espaço reservado pelo vetor de baldes e pelos nós da tabela
unsigned long long TabelaHash::memoria_dinamica() const {
    return static_cast<unsigned long long>(capacidade) * sizeof(No*)
        + static_cast<unsigned long long>(quantidade) * sizeof(No);
}

// devolve quantas posições existem no vetor de baldes
size_t TabelaHash::get_capacidade() const {
    return capacidade;
}
