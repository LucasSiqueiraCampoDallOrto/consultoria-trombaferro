#ifndef TP2_SISTEMA_CONSULTORIA_H
#define TP2_SISTEMA_CONSULTORIA_H

#include <iosfwd>

#include "atributo.h"
#include "cliente.h"
#include "indice.h"
#include "mapa.h"
#include "fila_prioridade.h"

using namespace std;

class SistemaConsultoria {
private:
    Vetor<Atributo*> atributos;
    Vetor<Cliente*> clientes;
    Indice indice;
    Mapa mapa;
    FilaPrioridade fila;

    void cadastrar_atributo(istream& entrada, ostream& saida);

    void cadastrar_cliente(istream& entrada, ostream& saida);

    void encerrar_cliente(istream& entrada, ostream& saida);

    void buscar_poder(istream& entrada, ostream& saida) const;

    void buscar_faixa(istream& entrada, ostream& saida) const;

    void atender(istream& entrada, ostream& saida);

public:

    SistemaConsultoria() = default;

    ~SistemaConsultoria();

    SistemaConsultoria(const SistemaConsultoria&) = delete;

    SistemaConsultoria& operator=(const SistemaConsultoria&) = delete;

    void executar_linha(const string& linha, ostream& saida);
};

#endif
