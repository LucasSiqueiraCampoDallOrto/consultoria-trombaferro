#include "sistema_consultoria.h"

#include <iostream>
#include <sstream>
#include <cstdlib>

using namespace std;

// libera os atributos e clientes cadastrados quando a consultoria é encerrada
SistemaConsultoria::~SistemaConsultoria() {
    for (size_t i = 0; i < atributos.tamanho(); i = i + 1) {
        delete atributos[i];
    }
    for (size_t i = 0; i < clientes.tamanho(); i = i + 1) {
        delete clientes[i];
    }
}

// lê o nome, cadastra o atributo com o próximo identificador e imprime esse identificador
void SistemaConsultoria::cadastrar_atributo(istream& entrada, ostream& saida) {
    string nome;
    if (!(entrada >> nome)) {
        return;
    }
    int id = static_cast<int>(atributos.tamanho());
    Atributo* novo = new Atributo(id, nome);
    atributos.adicionar(novo);
    saida << "A " << id << '\n';
}

// lê a build, cria o cliente, coloca seu poder no índice e imprime os dados do cadastro
void SistemaConsultoria::cadastrar_cliente(istream& entrada, ostream& saida) {
    string nome;
    int quantidade;
    if (!(entrada >> nome >> quantidade)) {
        return;
    }
    if (quantidade < 0) {
        return;
    }
    Vetor<ValorAtributo> valores;
    for (int i = 0; i < quantidade; i = i + 1) {
        ValorAtributo par;
        if (!(entrada >> par.atributo >> par.valor)) {
            return;
        }
        valores.adicionar(par);
    }
    int id = static_cast<int>(clientes.tamanho());
    Cliente* novo = new Cliente(id, nome, valores);
    clientes.adicionar(novo);
    indice.inserir(id, novo->get_poder());
    saida << "C " << id << ' ' << novo->get_poder() << '\n';
}

// retira o cliente do índice, marca seu cadastro como encerrado e imprime seu nome e poder
void SistemaConsultoria::encerrar_cliente(istream& entrada, ostream& saida) {
    int id;
    if (!(entrada >> id)) {
        return;
    }
    Cliente* cliente = clientes[id];
    indice.remover(id, cliente->get_poder());
    cliente->encerrar();
    saida << "D " << cliente->get_nome() << ' ' << cliente->get_poder() << '\n';
}

// lê o poder procurado e imprime os clientes encontrados em ordem de identificador
void SistemaConsultoria::buscar_poder(istream& entrada, ostream& saida) const {
    long long poder;
    if (!(entrada >> poder)) {
        return;
    }
    Vetor<EntradaIndice> resultado;
    indice.buscar_poder(poder, resultado);
    saida << "BP " << poder;
    if (resultado.tamanho() == 0) {
        saida << " VAZIO";
    }
    for (size_t i = 0; i < resultado.tamanho(); i = i + 1) {
        saida << " cliente_" << i + 1 << ' ' << resultado[i].id;
    }
    saida << '\n';
}

// lê os limites e imprime os clientes da faixa em ordem de poder e identificador
void SistemaConsultoria::buscar_faixa(istream& entrada, ostream& saida) const {
    long long minimo;
    long long maximo;
    if (!(entrada >> minimo >> maximo)) {
        return;
    }
    Vetor<EntradaIndice> resultado;
    indice.buscar_faixa(minimo, maximo, resultado);
    saida << "BF " << minimo << ' ' << maximo;
    if (resultado.tamanho() == 0) {
        saida << " VAZIO";
    }
    for (size_t i = 0; i < resultado.tamanho(); i = i + 1) {
        saida << " cliente_" << i + 1 << ' ' << resultado[i].id << ' ' << resultado[i].poder;
    }
    saida << '\n';
}

// retira até a quantidade pedida de atendimentos por prioridade e imprime a ordem em que foram atendidos
void SistemaConsultoria::atender(istream& entrada, ostream& saida) {
    long long k;
    if (!(entrada >> k)) {
        return;
    }
    if (k <= 0) {
        return;
    }
    size_t quantidade = fila.tamanho();
    if (static_cast<unsigned long long>(k) < quantidade) {
        quantidade = static_cast<size_t>(k);
    }
    saida << "Z " << quantidade << '\n';
    for (size_t i = 0; i < quantidade; i = i + 1) {
        Atendimento atendimento;
        fila.retirar(atendimento);
        if (i > 0) {
            saida << ' ';
        }
        saida << "atendimento_" << i + 1 << ' ' << atendimento.id_cliente << ' ' << atendimento.prioridade;
    }
    if (quantidade > 0) {
        saida << '\n';
    }
}

// executa o comando da linha recebida e deixa de lado linhas vazias ou sem comando conhecido
void SistemaConsultoria::executar_linha(const string& linha, ostream& saida) {
    istringstream parametros(linha);
    string comando;
    if (!(parametros >> comando)) {
        return;
    }
    if (comando == "E") {
        char modo;
        if (!(parametros >> modo)) {
            return;
        }
        if (modo != 'A' && modo != 'H') {
            return;
        }
        indice.mudar_modo(modo);
        saida << "E " << modo << '\n';
    } else if (comando == "A") {
        cadastrar_atributo(parametros, saida);
    } else if (comando == "C") {
        cadastrar_cliente(parametros, saida);
    } else if (comando == "D") {
        encerrar_cliente(parametros, saida);
    } else if (comando == "BP") {
        buscar_poder(parametros, saida);
    } else if (comando == "BF") {
        buscar_faixa(parametros, saida);
    } else if (comando == "R") {
        string nome;
        if (!(parametros >> nome)) {
            return;
        }
        int id = mapa.cadastrar_regiao(nome);
        saida << "R " << id << '\n';
    } else if (comando == "T") {
        int primeira;
        int segunda;
        long long custo;
        if (!(parametros >> primeira >> segunda >> custo)) {
            return;
        }
        mapa.cadastrar_rota(primeira, segunda, custo);
        saida << "T " << mapa.nome_regiao(primeira) << ' ' << mapa.nome_regiao(segunda) << ' ' << custo << '\n';
    } else if (comando == "CC") {
        int primeira;
        int segunda;
        if (!(parametros >> primeira >> segunda)) {
            return;
        }
        saida << "CC " << mapa.nome_regiao(primeira) << ' ' << mapa.nome_regiao(segunda);
        if (mapa.conectadas(primeira, segunda)) {
            saida << " SIM\n";
        } else {
            saida << " NAO\n";
        }
    } else if (comando == "F") {
        int id;
        long long prioridade;
        if (!(parametros >> id >> prioridade)) {
            return;
        }
        fila.inserir(id, prioridade);
        saida << "F " << fila.tamanho() << '\n';
    } else if (comando == "Z") {
        atender(parametros, saida);
    }
}
