#ifndef TP2_MAPA_H
#define TP2_MAPA_H

#include <string>

#include "vetor.h"
#include "conjuntos_disjuntos.h"

using namespace std;

struct Rota {
    int destino;
    long long custo;
    Rota* proxima;
};

struct Regiao {
    int id;
    string nome;
    Rota* rotas;
};

struct AuxiliarBusca {
    Vetor<unsigned long long> marcas;
    Vetor<int> fila;
    unsigned long long geracao = 0;

    void preparar(size_t regioes);
    unsigned long long memoria_estimada() const;
};

class Mapa {
private:
    Vetor<Regiao*> regioes;
    ConjuntosDisjuntos componentes;
    bool manter_componentes;
    size_t quantidade_rotas = 0;
    mutable Estatisticas estatisticas;

public:

    int vizinho_mais_barato(int regiao);
    long long somar_custos(int regiao);
    int contar_vizinhos(int regiao);

    explicit Mapa(bool usar_componentes = true);

    bool conectadas_por_percurso(int primeira, int segunda, AuxiliarBusca& auxiliar) const;

    Estatisticas get_estatisticas() const;

    void zerar_estatisticas();
    unsigned long long memoria_estimada() const;
    unsigned long long memoria_componentes() const;

    ~Mapa();

    Mapa(const Mapa&) = delete;

    Mapa& operator=(const Mapa&) = delete;

    int cadastrar_regiao(const string& nome);

    void cadastrar_rota(int primeira, int segunda, long long custo);

    bool conectadas(int primeira, int segunda);

    const string& nome_regiao(int id) const;

    const Rota* rotas_regiao(int id) const;
};

#endif
