#include "cliente.h"

#include "ordenacao.h"
#include <limits>
#include <cstdlib>
#include <iostream>

using namespace std;

namespace {

// compara os identificadores dos atributos para organizar os pares da build
bool atributo_antes(const ValorAtributo& a, const ValorAtributo& b) {
    return a.atributo < b.atributo;
}
}

int Cliente::atributo_mais_forte() {
    if(build.tamanho() == 0) return -1;
    int maior = build[0].valor;
    int id_forte = build[0].atributo;
    for(int i = 1; i < build.tamanho(); i++) {
        if(build[i].valor > maior) {
            maior = build[i].valor;
            id_forte = build[i].atributo;
        }
        if(build[i].valor == maior && build[i].atributo < id_forte) {
            id_forte = build[i].atributo;
        }
    }
    return id_forte;
}

int Cliente::contar_atributos_negativos() {
    int qt = 0;
    for(int i = 0; i < build.tamanho(); i++) {
        if(build[i].valor < 0) {
            qt++;
        }
    }
    return qt;

}

int Cliente::contar_atributos_positivos() {
    int qt = 0;
    for(int i = 0; i < build.tamanho(); i++) {
        if(build[i].valor > 0) qt++;
    }
    return qt;
}

// organiza a build, mantém o último valor de cada atributo e soma os valores finais para calcular o poder
Cliente::Cliente(int identificador, const string& nome_recebido,
                 Vetor<ValorAtributo>& valores)
    : id(identificador), nome(nome_recebido), poder(0), ativo(true) {
    ordenar(valores, atributo_antes);
    size_t posicao = 0;
    while (posicao < valores.tamanho()) {
        ValorAtributo ultimo = valores[posicao];
        posicao = posicao + 1;
        while (posicao < valores.tamanho() && valores[posicao].atributo == ultimo.atributo) {
            ultimo = valores[posicao];
            posicao = posicao + 1;
        }

        if (ultimo.valor != 0) {
            build.adicionar(ultimo);
        }
    }

    size_t positivo = 0;
    size_t negativo = 0;
    while (true) {
        while (positivo < build.tamanho() && build[positivo].valor < 0) {
            positivo = positivo + 1;
        }
        while (negativo < build.tamanho() && build[negativo].valor > 0) {
            negativo = negativo + 1;
        }
        bool tem_positivo = positivo < build.tamanho();
        bool tem_negativo = negativo < build.tamanho();
        if (!tem_positivo && !tem_negativo) {
            break;
        }
        long long valor;
        if (tem_negativo && (poder >= 0 || !tem_positivo)) {
            valor = build[negativo].valor;
            negativo = negativo + 1;
        } else {
            valor = build[positivo].valor;
            positivo = positivo + 1;
        }
        if (valor > 0 && poder > numeric_limits<long long>::max() - valor) {
            cerr << "Poder fora do intervalo de long long." << '\n';
            exit(EXIT_FAILURE);
        }
        if (valor < 0 && poder < numeric_limits<long long>::min() - valor) {
            cerr << "Poder fora do intervalo de long long." << '\n';
            exit(EXIT_FAILURE);
        }
        poder = poder + valor;
    }
}

// devolve o identificador cadastrado para este cliente
int Cliente::get_id() const {

    return id;

}

// devolve o nome do cliente sem criar outra cópia do texto
const string& Cliente::get_nome() const {
    return nome;
}
// devolve o poder calculado quando o cliente foi cadastrado
long long Cliente::get_poder() const {
    return poder;
}

// informa se o cliente ainda está ativo na consultoria
bool Cliente::esta_ativo() const {
    return ativo;
}

// marca o cliente como encerrado sem apagar seu cadastro
void Cliente::encerrar() {
    ativo = false;
}

// procura o atributo na build por busca binária e devolve zero se ele não estiver lá
long long Cliente::valor_atributo(int atributo) const {
    size_t inicio = 0;
    size_t fim = build.tamanho();
    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        if (build[meio].atributo < atributo) {
            inicio = meio + 1;
        } else {
            fim = meio;
        }
    }
    if (inicio < build.tamanho() && build[inicio].atributo == atributo) {
        return build[inicio].valor;
    }
    return 0;
}

// estima a memória do cliente somando o objeto e o espaço reservado para a build e o nome
unsigned long long Cliente::memoria_estimada() const {

    return sizeof(*this) + build.memoria_dinamica() + nome.capacity() + 1;
}
