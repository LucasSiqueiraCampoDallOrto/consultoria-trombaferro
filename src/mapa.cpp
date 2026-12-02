#include "mapa.h"

#include <limits>
#include <cstdlib>
#include <iostream>

using namespace std;

long long Mapa::somar_custos(int regiao) {
    Rota* r = regioes[regiao]->rotas;
    long long soma = 0;
    while(r != nullptr) {
        soma += r->custo;
        r = r->proxima;
    }
    return soma;

}

int Mapa::vizinho_mais_barato(int regiao) {
    Rota* r = regioes[regiao]->rotas;
    if(r == nullptr) return -1;
    long long menor_custo = r->custo;
    int id = r->destino;
    while(r != nullptr) {
        if(r->custo < menor_custo) {
            menor_custo = r->custo;
            id = r->destino;
        }
        if(r->custo == menor_custo && r->destino < id) {
            id = r->destino;
        }
        r = r->proxima;
    }
    return id;
}

int Mapa::contar_vizinhos(int regiao) {
    Rota* atual = regioes[regiao]->rotas;
    int vizinhos = 0;
    while(atual != nullptr) {
        vizinhos++;
        atual = atual->proxima;
    }
    return vizinhos;
}

// cria o mapa vazio e define se a conectividade também será mantida em conjuntos disjuntos
Mapa::Mapa(bool usar_componentes) : manter_componentes(usar_componentes) {}

// percorre as regiões e libera suas listas de rotas e seus cadastros
Mapa::~Mapa() {
    for (size_t i = 0; i < regioes.tamanho(); i = i + 1) {
        Rota* atual = regioes[i]->rotas;
        while (atual != nullptr) {
            Rota* proxima = atual->proxima;
            delete atual;
            atual = proxima;
        }
        delete regioes[i];
    }
}

// cria a região com um novo identificador e, quando habilitado, seu grupo de conectividade
int Mapa::cadastrar_regiao(const string& nome) {
    int id = static_cast<int>(regioes.tamanho());
    Regiao* nova = new Regiao{id, nome, nullptr};
    regioes.adicionar(nova);
    if (manter_componentes) {
        componentes.adicionar();
    }
    return id;
}

// guarda a rota nos dois sentidos e une os grupos das regiões quando esse controle está habilitado
void Mapa::cadastrar_rota(int primeira, int segunda, long long custo) {
    Rota* ida = new Rota{segunda, custo, regioes[primeira]->rotas};
    Rota* volta;
    volta = new Rota{primeira, custo, regioes[segunda]->rotas};
    regioes[primeira]->rotas = ida;
    regioes[segunda]->rotas = volta;
    quantidade_rotas = quantidade_rotas + 1;
    if (manter_componentes) {
        componentes.unir(primeira, segunda);
    }
}

// consulta os representantes das regiões para saber se existe ligação entre elas
bool Mapa::conectadas(int primeira, int segunda) {
    if (!manter_componentes) {
        cerr << "Mapa sem conjuntos disjuntos." << '\n';
        exit(EXIT_FAILURE);
    }
    return componentes.conectados(primeira, segunda);
}

// devolve o nome da região usando seu identificador
const string& Mapa::nome_regiao(int id) const {

    return regioes[id]->nome;

}

// devolve o início da lista de rotas da região para permitir sua leitura
const Rota* Mapa::rotas_regiao(int id) const {
    return regioes[id]->rotas;
}

// aumenta os vetores de fila e marcações para que caibam todas as regiões
void AuxiliarBusca::preparar(size_t regioes) {
    while (marcas.tamanho() < regioes) {
        marcas.adicionar(0);
        fila.adicionar(0);
    }
}
// estima a memória auxiliar somando o objeto e os vetores usados na busca
unsigned long long AuxiliarBusca::memoria_estimada() const {
    return sizeof(*this) + marcas.memoria_dinamica() + fila.memoria_dinamica();
}

// busca o destino em largura, guardando os próximos passos na fila e marcando as regiões já vistas
bool Mapa::conectadas_por_percurso(int primeira, int segunda, AuxiliarBusca& auxiliar) const {
    auxiliar.preparar(regioes.tamanho());
    if (auxiliar.geracao == numeric_limits<unsigned long long>::max()) {
        for (size_t i = 0; i < auxiliar.marcas.tamanho(); i = i + 1) {
            auxiliar.marcas[i] = 0;
        }
        auxiliar.geracao = 0;
    }
    auxiliar.geracao = auxiliar.geracao + 1;
    auxiliar.marcas[primeira] = auxiliar.geracao;
    auxiliar.fila[0] = primeira;
    size_t inicio = 0;
    size_t fim = 1;
    contar(estatisticas.regioes_visitadas);
    if (primeira == segunda) {
        return true;
    }
    while (inicio < fim) {
        int atual = auxiliar.fila[inicio];
        inicio = inicio + 1;
        const Rota* rota = regioes[atual]->rotas;
        while (rota != nullptr) {
            contar(estatisticas.arestas_examinadas);
            int vizinho = rota->destino;
            if (auxiliar.marcas[vizinho] != auxiliar.geracao) {
                auxiliar.marcas[vizinho] = auxiliar.geracao;
                contar(estatisticas.regioes_visitadas);
                if (vizinho == segunda) {
                    return true;
                }
                auxiliar.fila[fim] = vizinho;
                fim = fim + 1;
            }
            rota = rota->proxima;
        }
    }
    return false;
}

// reúne as contagens do percurso no mapa e das buscas por representantes
Estatisticas Mapa::get_estatisticas() const {
    Estatisticas resultado = estatisticas;
    resultado.passos_representante = componentes.get_estatisticas().passos_representante;
    return resultado;
}

// zera as contagens do mapa e dos conjuntos disjuntos para começar outra medição
void Mapa::zerar_estatisticas() {
    estatisticas = Estatisticas();
    componentes.zerar_estatisticas();
}
// devolve o espaço reservado pelos grupos de conectividade
unsigned long long Mapa::memoria_componentes() const {
    return componentes.memoria_dinamica();
}
// estima a memória do mapa somando o objeto, as regiões, os nomes, as rotas e os grupos
unsigned long long Mapa::memoria_estimada() const {
    unsigned long long bytes = sizeof(*this) + regioes.memoria_dinamica()
        + componentes.memoria_dinamica() + 2ULL * quantidade_rotas * sizeof(Rota);
    for (size_t i = 0; i < regioes.tamanho(); i = i + 1) {
        bytes = bytes + sizeof(Regiao) + regioes[i]->nome.capacity() + 1;
    }
    return bytes;
}
