#ifndef TP2_FILA_PRIORIDADE_H
#define TP2_FILA_PRIORIDADE_H

#include "vetor.h"

using namespace std;

struct Atendimento {
    int id_cliente;
    long long prioridade;
};

class FilaPrioridade {
private:
    Vetor<Atendimento> heap;

    static bool vem_antes(const Atendimento& a, const Atendimento& b);

    void trocar(size_t a, size_t b);

public:

    int menor_id_cliente();

    int contar_acima(long long limite);

    int contar_ocorrencias(int cliente);

    void inserir(int cliente, long long prioridade);

    bool retirar(Atendimento& resultado);

    size_t tamanho() const;

    bool validar() const;
    unsigned long long memoria_estimada() const;
};

#endif
