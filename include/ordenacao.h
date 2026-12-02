#ifndef TP2_ORDENACAO_H
#define TP2_ORDENACAO_H

#include "vetor.h"

using namespace std;

template <class T, class Comparador>

void intercalar_partes(Vetor<T>& valores, T* auxiliar, size_t inicio,
                      size_t fim, Comparador antes) {
    if (fim - inicio <= 1) {
        return;
    }
    size_t meio = inicio + (fim - inicio) / 2;
    intercalar_partes(valores, auxiliar, inicio, meio, antes);
    intercalar_partes(valores, auxiliar, meio, fim, antes);
    size_t esquerda = inicio;
    size_t direita = meio;
    for (size_t p = inicio; p < fim; p = p + 1) {
        if (esquerda == meio) {
            auxiliar[p] = valores[direita];
            direita = direita + 1;
        } else if (direita == fim || !antes(valores[direita], valores[esquerda])) {
            auxiliar[p] = valores[esquerda];
            esquerda = esquerda + 1;
        } else {
            auxiliar[p] = valores[direita];
            direita = direita + 1;
        }
    }
    for (size_t p = inicio; p < fim; p = p + 1) {
        valores[p] = auxiliar[p];
    }
}

template <class T, class Comparador>

void ordenar(Vetor<T>& valores, Comparador antes) {
    if (valores.tamanho() < 2) {
        return;
    }
    T* auxiliar = new T[valores.tamanho()];
    intercalar_partes(valores, auxiliar, 0, valores.tamanho(), antes);
    delete[] auxiliar;
}

#endif
