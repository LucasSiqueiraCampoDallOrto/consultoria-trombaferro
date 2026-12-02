#ifndef TP2_VETOR_H
#define TP2_VETOR_H

#include <cstddef>

#include <limits>
#include <cstdlib>
#include <iostream>

using namespace std;

template <class T>
class Vetor {
private:
    T* dados;
    size_t quantidade;
    size_t capacidade;

    void reservar(size_t minimo) {
        if (minimo <= capacidade) {
            return;
        }
        size_t nova = capacidade;
        if (nova == 0) {
            nova = 4;
        }
        while (nova < minimo) {
            if (nova > numeric_limits<size_t>::max() / 2) {
                cerr << "Vetor muito grande." << '\n';
                exit(EXIT_FAILURE);
            }
            nova = nova * 2;
        }
        T* novos = new T[nova];
        for (size_t i = 0; i < quantidade; i = i + 1) {
            novos[i] = dados[i];
        }
        delete[] dados;
        dados = novos;
        capacidade = nova;
    }

public:

    Vetor() : dados(nullptr), quantidade(0), capacidade(0) {}

    Vetor(const Vetor&) = delete;

    Vetor& operator=(const Vetor&) = delete;

    ~Vetor() {
        delete[] dados;
    }

    void adicionar(const T& elemento) {
        T copia = elemento;
        reservar(quantidade + 1);
        dados[quantidade] = copia;
        quantidade = quantidade + 1;
    }

    void retirar_ultimo() {
        if (quantidade > 0) {
            quantidade = quantidade - 1;
        }
    }

    void limpar() {
        quantidade = 0;
    }

    unsigned long long memoria_dinamica() const {
        return static_cast<unsigned long long>(capacidade) * sizeof(T);
    }

    size_t tamanho() const {
        return quantidade;
    }

    T& operator[](size_t posicao) {
        return dados[posicao];
    }

    const T& operator[](size_t posicao) const {
        return dados[posicao];
    }
};

#endif
