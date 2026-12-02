#include "indice.h"

#include "cliente.h"
#include "mapa.h"
#include "fila_prioridade.h"
#include "relogio.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <climits>
#include <cstdint>

using namespace std;

class Gerador {
    uint64_t estado;
public:

    // guarda a semente usada para repetir a mesma sequência de dados nos experimentos
    explicit Gerador(uint64_t semente) : estado(semente) {}
    // atualiza a sequência do gerador e devolve um número abaixo do limite pedido
    unsigned int numero(unsigned int limite) {
        estado = estado * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
        return static_cast<unsigned int>((estado >> 32) % limite);
    }
};
static volatile unsigned long long descarte = 0;

struct Registro {
    string ensaio;
    string configuracao;
    string modo;
    string operacao;
    int repeticao = 0;
    unsigned int semente = 0;
    int etapa = 0;
    int clientes_inicio = 0;
    int clientes_fim = 0;
    int poderes = 0;
    int regioes = 0;
    int rotas = 0;
    int operacoes = 0;
    double tempo = 0;
    unsigned long long resultados = 0;
    Estatisticas estatisticas;
    int altura = 0;
    unsigned long long memoria = 0;
    unsigned long long auxiliar = 0;
    size_t baldes = 0;
};

// calcula as médias do lote e grava seus parâmetros, tempos e contagens em uma linha do arquivo de resultados
static void escrever(ofstream& csv, const Registro& r) {
    double media = 0;
    double densidade = 0;
    if (r.operacoes > 0) {
        media = r.tempo / r.operacoes;
    }
    if (r.regioes > 1) {
        densidade = 2.0 * r.rotas / (static_cast<double>(r.regioes) * (r.regioes - 1));
    }
    const Estatisticas& e = r.estatisticas;
    csv << r.ensaio << ',' << r.configuracao << ',' << r.repeticao << ',' << r.semente
        << ',' << r.modo << ',' << r.operacao << ',' << r.etapa << ',' << r.operacoes
        << ',' << r.tempo << ',' << media << ',' << r.clientes_inicio << ',' << r.clientes_fim
        << ',' << r.poderes << ',' << r.regioes << ',' << r.rotas << ',' << densidade
        << ',' << r.resultados << ',' << e.comparacoes << ',' << e.comparacoes_ordenacao
        << ',' << e.rotacoes << ',' << e.colisoes << ',' << e.realocacoes << ',' << e.nos_visitados
        << ',' << e.regioes_visitadas << ',' << e.arestas_examinadas << ',' << e.passos_representante
        << ',' << r.altura << ',' << r.memoria << ',' << r.auxiliar << ',' << r.baldes << '\n';
}

// copia as contagens, a altura e a memória do índice para o registro do experimento
static void estado_indice(Registro& r, const Indice& indice) {
    r.estatisticas = indice.get_estatisticas();
    r.altura = indice.get_altura();
    r.memoria = indice.memoria_estimada();
    r.baldes = indice.get_baldes();
}
// calcula um poder para o cliente conforme a distribuição escolhida no experimento
static long long poder(int id, int distintos) {
    if (distintos == 0) {
        return 2LL * id - 100000;
    }
    return id % distintos - distintos / 2;
}

// embaralha os identificadores usando a sequência do gerador para variar a ordem de inserção
static void permutar(Vetor<int>& ids, Gerador& gerador) {
    for (size_t i = ids.tamanho(); i > 1; i = i - 1) {
        size_t p = gerador.numero(static_cast<unsigned int>(i));
        int temp = ids[i - 1];
        ids[i - 1] = ids[p];
        ids[p] = temp;
    }
}

// insere no índice os clientes iniciais com os poderes da distribuição escolhida
static void carregar(Indice& indice, const Vetor<int>& ids, int distintos) {
    for (size_t i = 0; i < ids.tamanho(); i = i + 1) {
        indice.inserir(ids[i], poder(ids[i], distintos));
    }
}
// combina os identificadores e poderes em um valor usado para comparar as respostas dos modos
static unsigned long long assinatura(const Vetor<EntradaIndice>& resposta) {
    unsigned long long valor = resposta.tamanho();
    for (size_t i = 0; i < resposta.tamanho(); i = i + 1) {
        valor = valor * 131 + static_cast<unsigned long long>(resposta[i].poder);
        valor = valor * 131 + static_cast<unsigned long long>(resposta[i].id);
    }
    return valor;
}

// monta o registro inicial com os parâmetros e a semente de uma configuração experimental
static Registro base(const string& ensaio, int n, int d, int repeticao) {
    Registro r;
    r.ensaio = ensaio;
    r.configuracao = "n" + to_string(n) + "_d" + to_string(d);
    r.repeticao = repeticao;
    r.semente = 29017U + static_cast<unsigned int>(repeticao * 101);
    r.clientes_inicio = n;
    r.clientes_fim = n;
    r.poderes = d;
    if (d == 0) {
        r.poderes = n;
    }
    return r;
}

// mede inserções, remoções, consultas e migrações nos dois modos e confere se as respostas coincidem
static void indices(ofstream& csv, int repeticao) {
    const int tamanhos[] = {256, 2048, 8192};
    const int distribuicoes[] = {0, 32, 1};
    const char modos[] = "AH";
    for (int t = 0; t < 3; t = t + 1) {
        for (int d = 0; d < 3; d = d + 1) {
            int n = tamanhos[t];
            int distintos = distribuicoes[d];
            Registro modelo = base("indice", n, distintos, repeticao);
            Gerador gerador(modelo.semente);
            Vetor<int> ids;
            for (int i = 0; i < n; i = i + 1) {
                ids.adicionar(i);
            }
            permutar(ids, gerador);
            unsigned long long verificacao[2] = {};
            for (int ordem = 0; ordem < 2; ordem = ordem + 1) {
                int m = (ordem + repeticao) % 2;
                Indice indice;
                indice.mudar_modo(modos[m]);
                carregar(indice, ids, distintos);
                Registro r = modelo;
                r.modo = string(1, modos[m]);
                int lote = n / 2;
                if (lote > 512) {
                    lote = 512;
                }
                indice.zerar_estatisticas();
                double inicio = marcar();
                for (int j = 0; j < lote; j = j + 1) {
                    indice.inserir(n + j, poder(n + j, distintos));
                }
                r.tempo = marcar() - inicio;
                r.operacao = "inserir";
                r.operacoes = lote;
                r.clientes_fim = n + lote;
                estado_indice(r, indice);
                escrever(csv, r);
                indice.zerar_estatisticas();
                inicio = marcar();
                for (int j = 0; j < lote; j = j + 1) {
                    indice.remover(ids[j], poder(ids[j], distintos));
                }
                r.tempo = marcar() - inicio;
                r.operacao = "remover";
                r.clientes_inicio = n + lote;
                r.clientes_fim = n;
                estado_indice(r, indice);
                escrever(csv, r);
                Vetor<EntradaIndice> resposta;

                indice.buscar_faixa(LLONG_MIN, LLONG_MAX, resposta);
                for (int consulta = 0; consulta < 4; consulta = consulta + 1) {
                    indice.zerar_estatisticas();
                    unsigned long long resultados = 0;
                    inicio = marcar();
                    for (int q = 0; q < 64; q = q + 1) {
                        if (consulta == 0) {
                            indice.buscar_poder(poder(n + q % lote, distintos), resposta);
                        } else if (consulta == 1) {
                            indice.buscar_poder(LLONG_MAX, resposta);
                        } else if (consulta == 2) {
                            long long centro = poder(n, distintos);
                            indice.buscar_faixa(centro, centro + 3, resposta);
                        } else {
                            indice.buscar_faixa(LLONG_MIN, LLONG_MAX, resposta);
                        }
                        resultados = resultados + resposta.tamanho();
                    }
                    r.tempo = marcar() - inicio;
                    const char* nomes[] = {"BP_presente", "BP_ausente", "BF_estreita", "BF_total"};
                    r.operacao = nomes[consulta];
                    r.operacoes = 64;
                    r.clientes_inicio = n;
                    r.resultados = resultados;
                    r.auxiliar = sizeof(resposta) + resposta.memoria_dinamica();
                    estado_indice(r, indice);
                    escrever(csv, r);
                    verificacao[m] = verificacao[m] * 131 + assinatura(resposta) + resultados;
                    descarte = verificacao[m];
                }
                if (!indice.validar()) {
                    cerr << "Indice invalido no ensaio isolado." << '\n';
                    exit(EXIT_FAILURE);
                }
                Registro migracao = modelo;
                migracao.ensaio = "migracao";
                migracao.modo = r.modo;
                char destino = 'H';
                if (modos[m] == 'H') {
                    destino = 'A';
                }
                migracao.operacao = string("para_") + destino;
                migracao.operacoes = 1;

                Indice origem;
                origem.mudar_modo(modos[m]);
                carregar(origem, ids, distintos);
                origem.buscar_faixa(LLONG_MIN, LLONG_MAX, resposta);
                unsigned long long antes = assinatura(resposta);
                inicio = marcar();
                origem.mudar_modo(destino);
                migracao.tempo = marcar() - inicio;
                migracao.memoria = origem.memoria_estimada();
                migracao.altura = origem.get_altura();
                migracao.baldes = origem.get_baldes();
                escrever(csv, migracao);
                origem.buscar_faixa(LLONG_MIN, LLONG_MAX, resposta);
                if (assinatura(resposta) != antes || !origem.validar()) {
                    cerr << "Migracao alterou os clientes." << '\n';
                    exit(EXIT_FAILURE);
                }
            }
            if (verificacao[0] != verificacao[1]) {
                cerr << "Respostas A/H diferentes." << '\n';
                exit(EXIT_FAILURE);
            }
        }
    }
}

// mede o índice ao longo de etapas com somente entradas ou com entradas e saídas na mesma proporção
static void rotatividade(ofstream& csv, int repeticao) {
    const int tamanhos[] = {256, 4096};
    const int distribuicoes[] = {0, 32, 1};
    const char modos[] = "AH";
    for (int t = 0; t < 2; t = t + 1) {
        for (int d = 0; d < 3; d = d + 1) {
            for (int regime = 0; regime < 2; regime = regime + 1) {
                Registro modelo = base("rotatividade", tamanhos[t], distribuicoes[d], repeticao);
                if (regime == 0) {
                    modelo.configuracao = modelo.configuracao + "_entradas";
                } else {
                    modelo.configuracao = modelo.configuracao + "_equilibrada";
                }
                for (int ordem = 0; ordem < 2; ordem = ordem + 1) {
                    Indice indice;
                    char modo = modos[(ordem + repeticao) % 2];
                    indice.mudar_modo(modo);
                    Vetor<int> ids;
                    for (int i = 0; i < tamanhos[t]; i = i + 1) {
                        ids.adicionar(i);
                    }
                    Gerador gerador(modelo.semente);
                    permutar(ids, gerador);
                    carregar(indice, ids, distribuicoes[d]);
                    int proximo = tamanhos[t];
                    int primeiro = 0;
                    int ativos = tamanhos[t];
                    for (int etapa = 0; etapa < 8; etapa = etapa + 1) {
                        Registro r = modelo;
                        r.modo = string(1, modo);
                        r.etapa = etapa;
                        int insercoes = 256;
                        if (regime == 1) {
                            insercoes = 128;
                            r.clientes_inicio = ativos;
                            indice.zerar_estatisticas();
                            double inicio = marcar();
                            for (int i = 0; i < 128; i = i + 1) {
                                indice.remover(primeiro, poder(primeiro, distribuicoes[d]));
                                primeiro = primeiro + 1;
                            }
                            r.tempo = marcar() - inicio;
                            ativos = ativos - 128;
                            r.clientes_fim = ativos;
                            r.operacao = "remover";
                            r.operacoes = 128;
                            estado_indice(r, indice);
                            escrever(csv, r);
                        }
                        r.clientes_inicio = ativos;
                        indice.zerar_estatisticas();
                        double inicio = marcar();
                        for (int i = 0; i < insercoes; i = i + 1) {
                            indice.inserir(proximo, poder(proximo, distribuicoes[d]));
                            proximo = proximo + 1;
                        }
                        r.tempo = marcar() - inicio;
                        ativos = ativos + insercoes;
                        r.clientes_fim = ativos;
                        r.operacao = "inserir";
                        r.operacoes = insercoes;
                        if (distribuicoes[d] == 0) {
                            r.poderes = ativos;
                        }
                        estado_indice(r, indice);
                        escrever(csv, r);
                    }
                    Vetor<EntradaIndice> resposta;
                    indice.buscar_faixa(LLONG_MIN, LLONG_MAX, resposta);
                    if (resposta.tamanho() != static_cast<size_t>(ativos) || !indice.validar()) {
                        cerr << "Rotatividade alterou o total esperado." << '\n';
                        exit(EXIT_FAILURE);
                    }
                }
            }
        }
    }
}

struct ArestaTeste { int a; int b; };
struct ConsultaTeste { int a; int b; };

// cria rotas sem repetição para formar um mapa conectado ou dividido em dois componentes
static void gerar_mapa(int n, int alvo, bool separado, Gerador& gerador, Vetor<ArestaTeste>& arestas) {

    bool* presente = new bool[static_cast<size_t>(n) * n]();
    for (int i = 1; i < n; i = i + 1) {
        if (separado && i == n / 2) {
            continue;
        }
        arestas.adicionar(ArestaTeste{i - 1, i});
        presente[static_cast<size_t>(i - 1) * n + i] = true;
    }
    while (arestas.tamanho() < static_cast<size_t>(alvo)) {
        int a = gerador.numero(n);
        int b = gerador.numero(n);
        if (a == b || (separado && (a < n / 2) != (b < n / 2))) {
            continue;
        }
        if (a > b) {
            int temp = a;
            a = b;
            b = temp;
        }
        size_t p = static_cast<size_t>(a) * n + b;
        if (!presente[p]) {
            presente[p] = true;
            arestas.adicionar(ArestaTeste{a, b});
        }
    }
    delete[] presente;
}

// cadastra as regiões e as rotas geradas no mapa usado pelo experimento
static void montar_mapa(Mapa& mapa, int n, const Vetor<ArestaTeste>& arestas) {
    for (int i = 0; i < n; i = i + 1) {
        mapa.cadastrar_regiao("Regiao");
    }
    for (size_t i = 0; i < arestas.tamanho(); i = i + 1) {
        mapa.cadastrar_rota(arestas[i].a, arestas[i].b, 1);
    }
}

// mede a construção e as consultas de conectividade usando conjuntos disjuntos e busca em largura
static void mapas(ofstream& csv, int repeticao) {
    const int tamanhos[] = {256, 2048};
    for (int t = 0; t < 2; t = t + 1) {
        for (int densidade = 0; densidade < 3; densidade = densidade + 1) {
            for (int separado = 0; separado < 2; separado = separado + 1) {
                Registro modelo;
                modelo.ensaio = "mapa";
                modelo.regioes = tamanhos[t];
                int fator = 2;
                if (densidade == 1) {
                    fator = 8;
                } else if (densidade == 2) {
                    fator = 32;
                }
                modelo.rotas = tamanhos[t] * fator;
                modelo.repeticao = repeticao;
                modelo.semente = 731U + static_cast<unsigned int>(repeticao * 101);
                modelo.configuracao = "r" + to_string(modelo.regioes) + "_e" + to_string(modelo.rotas);
                if (separado == 1) {
                    modelo.configuracao = modelo.configuracao + "_separado";
                } else {
                    modelo.configuracao = modelo.configuracao + "_conexo";
                }
                Gerador gerador(modelo.semente);
                Vetor<ArestaTeste> arestas;
                gerar_mapa(modelo.regioes, modelo.rotas, separado == 1, gerador, arestas);
                Vetor<ConsultaTeste> consultas;
                for (int i = 0; i < 256; i = i + 1) {
                    consultas.adicionar(ConsultaTeste{static_cast<int>(gerador.numero(modelo.regioes)),
                                                     static_cast<int>(gerador.numero(modelo.regioes))});
                }
                bool respostas[2][256] = {};

                for (int rodada = 0; rodada < 2; rodada = rodada + 1) {
                for (int ordem = 0; ordem < 2; ordem = ordem + 1) {
                    int metodo = (ordem + repeticao + rodada) % 2;
                    bool dsu = metodo == 0;
                    Mapa mapa(dsu);
                    Registro r = modelo;
                    r.etapa = rodada;
                    r.modo = "BFS";
                    if (dsu) {
                        r.modo = "DSU";
                    }
                    double inicio = marcar();
                    montar_mapa(mapa, modelo.regioes, arestas);
                    r.tempo = marcar() - inicio;
                    r.operacao = "construir";
                    r.operacoes = 1;
                    r.memoria = mapa.memoria_estimada();
                    r.estatisticas = mapa.get_estatisticas();
                    escrever(csv, r);
                    AuxiliarBusca auxiliar;
                    if (!dsu) {
                        inicio = marcar();
                        auxiliar.preparar(modelo.regioes);
                        r.tempo = marcar() - inicio;
                        r.operacao = "preparar_auxiliar";
                        r.auxiliar = auxiliar.memoria_estimada();
                        r.estatisticas = Estatisticas();
                        escrever(csv, r);
                    }
                    for (int passagem = 0; passagem < 2; passagem = passagem + 1) {
                        mapa.zerar_estatisticas();
                        unsigned long long encontrados = 0;
                        inicio = marcar();
                        for (int i = 0; i < 256; i = i + 1) {
                            bool conectado;
                            if (dsu) {
                                conectado = mapa.conectadas(consultas[i].a, consultas[i].b);
                            } else {
                                conectado = mapa.conectadas_por_percurso(consultas[i].a, consultas[i].b, auxiliar);
                            }
                            respostas[metodo][i] = conectado;
                            if (conectado) {
                                encontrados = encontrados + 1;
                            }
                        }
                        r.tempo = marcar() - inicio;
                        r.operacao = "CC_primeira";
                        if (passagem == 1) {
                            r.operacao = "CC_repetida";
                        }
                        r.operacoes = 256;
                        r.resultados = encontrados;
                        r.estatisticas = mapa.get_estatisticas();
                        escrever(csv, r);
                        descarte = encontrados;
                        for (int i = 0; i < 256; i = i + 1) {
                            bool esperado = true;
                            if (separado == 1) {
                                esperado = (consultas[i].a < modelo.regioes / 2) == (consultas[i].b < modelo.regioes / 2);
                            }
                            if (respostas[metodo][i] != esperado) {
                                cerr << "Conectividade divergente na passagem." << '\n';
                                exit(EXIT_FAILURE);
                            }
                        }
                    }
                }
                }

                ConjuntosDisjuntos conjuntos;
                Registro unioes = modelo;
                unioes.modo = "DSU";
                unioes.operacao = "construir_conjuntos";
                unioes.operacoes = 1;
                double inicio_unioes = marcar();
                for (int i = 0; i < modelo.regioes; i = i + 1) {
                    conjuntos.adicionar();
                }
                for (size_t i = 0; i < arestas.tamanho(); i = i + 1) {
                    conjuntos.unir(arestas[i].a, arestas[i].b);
                }
                unioes.tempo = marcar() - inicio_unioes;
                unioes.memoria = sizeof(ConjuntosDisjuntos) + conjuntos.memoria_dinamica();
                unioes.estatisticas = conjuntos.get_estatisticas();
                escrever(csv, unioes);
                for (int i = 0; i < 256; i = i + 1) {
                    bool esperado = true;
                    if (separado == 1) {
                        esperado = (consultas[i].a < modelo.regioes / 2) == (consultas[i].b < modelo.regioes / 2);
                    }
                    if (respostas[0][i] != esperado || respostas[1][i] != esperado) {
                        cerr << "Conectividade divergente." << '\n';
                        exit(EXIT_FAILURE);
                    }
                }
            }
        }
    }
}

// acumula as contagens recebidas nas estatísticas do lote
static void somar(Estatisticas& a, const Estatisticas& b) {
    a.comparacoes = a.comparacoes + b.comparacoes;
    a.comparacoes_ordenacao = a.comparacoes_ordenacao + b.comparacoes_ordenacao;
    a.rotacoes = a.rotacoes + b.rotacoes;
    a.colisoes = a.colisoes + b.colisoes;
    a.realocacoes = a.realocacoes + b.realocacoes;
    a.nos_visitados = a.nos_visitados + b.nos_visitados;
    a.regioes_visitadas = a.regioes_visitadas + b.regioes_visitadas;
    a.arestas_examinadas = a.arestas_examinadas + b.arestas_examinadas;
    a.passos_representante = a.passos_representante + b.passos_representante;
}
struct ComandoTeste { int tipo; int id; long long valor; };

// monta uma build de quatro atributos cuja soma dá o poder pedido e cria o cliente
static Cliente* criar_cliente(int id, long long valor, Vetor<ValorAtributo>& pares) {
    pares.limpar();
    for (int a = 0; a < 3; a = a + 1) {
        pares.adicionar(ValorAtributo{a, valor / 4});
    }
    pares.adicionar(ValorAtributo{3, valor - 3 * (valor / 4)});
    return new Cliente(id, "Cliente", pares);
}

// executa cargas com mais atualizações ou mais consultas e compara os custos e as respostas dos modos
static void perfis(ofstream& csv, int repeticao) {
    const int tamanhos[] = {512, 4096};
    const int distribuicoes[] = {0, 32};
    const char modos[] = "AH";
    const char* nomes[] = {"C", "D", "F", "Z", "BP", "BF", "CC"};
    const int frequencias[2][7] = {{30, 25, 25, 10, 4, 3, 3}, {5, 4, 4, 7, 30, 30, 20}};
    for (int t = 0; t < 2; t = t + 1) {
        for (int d = 0; d < 2; d = d + 1) {
            for (int perfil = 0; perfil < 2; perfil = perfil + 1) {
                int n = tamanhos[t];
                int distintos = distribuicoes[d];
                Registro modelo = base("perfil", n, distintos, repeticao);
                modelo.regioes = 512;
                modelo.rotas = 2048;
                if (perfil == 0) {
                    modelo.configuracao = modelo.configuracao + "_atualizacoes";
                } else {
                    modelo.configuracao = modelo.configuracao + "_consultas";
                }
                Gerador gerador(modelo.semente);
                Vetor<ComandoTeste> comandos;
                int proximo = n;
                int primeiro = n / 4;

                for (int bloco = 0; bloco < 20; bloco = bloco + 1) {
                    Vetor<int> tipos;
                    for (int op = 0; op < 7; op = op + 1) {
                        for (int j = 0; j < frequencias[perfil][op]; j = j + 1) {
                            tipos.adicionar(op);
                        }
                    }
                    permutar(tipos, gerador);
                    for (size_t i = 0; i < tipos.tamanho(); i = i + 1) {
                        ComandoTeste c{tipos[i], 0, 0};
                        if (c.tipo == 0) {
                            c.id = proximo;
                            c.valor = poder(proximo, distintos);
                            proximo = proximo + 1;
                        } else if (c.tipo == 1) {
                            c.id = primeiro;
                            primeiro = primeiro + 1;
                        } else if (c.tipo == 2) {
                            c.id = gerador.numero(n / 4);
                            c.valor = static_cast<int>(gerador.numero(100)) - 50;
                        } else if (c.tipo == 3) {
                            c.valor = 4;
                        } else if (c.tipo == 4 || c.tipo == 5) {
                            c.valor = poder(gerador.numero(proximo), distintos);
                        } else {
                            c.id = gerador.numero(512);
                            c.valor = gerador.numero(512);
                        }
                        comandos.adicionar(c);
                    }
                }
                Vetor<ArestaTeste> arestas;
                gerar_mapa(512, 2048, true, gerador, arestas);
                unsigned long long verificacao[2] = {};
                for (int ordem = 0; ordem < 2; ordem = ordem + 1) {
                    int m = (ordem + repeticao) % 2;
                    Indice indice;
                    indice.mudar_modo(modos[m]);
                    Mapa mapa;
                    montar_mapa(mapa, 512, arestas);
                    FilaPrioridade fila;
                    Vetor<Cliente*> clientes;
                    Vetor<ValorAtributo> pares;
                    for (int i = 0; i < n; i = i + 1) {
                        Cliente* cliente = criar_cliente(i, poder(i, distintos), pares);
                        clientes.adicionar(cliente);
                        indice.inserir(i, cliente->get_poder());
                    }
                    Vetor<EntradaIndice> resposta;
                    indice.buscar_faixa(LLONG_MIN, LLONG_MAX, resposta);
                    Registro medidas[7];
                    for (int op = 0; op < 7; op = op + 1) {
                        medidas[op] = modelo;
                        medidas[op].modo = string(1, modos[m]);
                        medidas[op].operacao = nomes[op];
                    }
                    int ativos = n;
                    unsigned long long soma = 0;
                    for (size_t i = 0; i < comandos.tamanho(); i = i + 1) {
                        const ComandoTeste& c = comandos[i];
                        Registro& r = medidas[c.tipo];
                        indice.zerar_estatisticas();
                        mapa.zerar_estatisticas();
                        unsigned long long resultado = 0;
                        double inicio = marcar();
                        if (c.tipo == 0) {
                            Cliente* cliente = criar_cliente(c.id, c.valor, pares);
                            clientes.adicionar(cliente);
                            indice.inserir(c.id, cliente->get_poder());
                            ativos = ativos + 1;
                        } else if (c.tipo == 1) {
                            indice.remover(c.id, clientes[c.id]->get_poder());
                            clientes[c.id]->encerrar();
                            ativos = ativos - 1;
                        } else if (c.tipo == 2) {
                            fila.inserir(c.id, c.valor);
                            resultado = fila.tamanho();
                        } else if (c.tipo == 3) {
                            Atendimento a;
                            for (int j = 0; j < c.valor; j = j + 1) {
                                if (!fila.retirar(a)) {
                                    break;
                                }
                                resultado = resultado * 131 + static_cast<unsigned long long>(a.prioridade);
                                resultado = resultado * 131 + static_cast<unsigned long long>(a.id_cliente);
                            }
                        } else if (c.tipo == 4) {
                            indice.buscar_poder(c.valor, resposta);
                        } else if (c.tipo == 5) {
                            indice.buscar_faixa(c.valor, c.valor + 3, resposta);
                        } else {
                            resultado = mapa.conectadas(c.id, static_cast<int>(c.valor));
                        }
                        r.tempo = r.tempo + marcar() - inicio;
                        r.operacoes = r.operacoes + 1;

                        if (c.tipo == 4 || c.tipo == 5) {
                            resultado = assinatura(resposta);
                            r.resultados = r.resultados + resposta.tamanho();
                        }
                        soma = soma * 131 + resultado;
                        somar(r.estatisticas, indice.get_estatisticas());
                        somar(r.estatisticas, mapa.get_estatisticas());
                    }
                    if (!indice.validar() || !fila.validar()) {
                        cerr << "Estrutura invalida no perfil." << '\n';
                        exit(EXIT_FAILURE);
                    }
                    indice.buscar_faixa(LLONG_MIN, LLONG_MAX, resposta);
                    soma = soma * 131 + assinatura(resposta);
                    verificacao[m] = soma;
                    descarte = soma;
                    unsigned long long memoria = indice.memoria_estimada() + mapa.memoria_estimada()
                        + fila.memoria_estimada() + sizeof(clientes) + clientes.memoria_dinamica();
                    for (size_t i = 0; i < clientes.tamanho(); i = i + 1) {
                        memoria = memoria + clientes[i]->memoria_estimada();
                    }
                    Registro total = modelo;
                    total.modo = string(1, modos[m]);
                    total.operacao = "TOTAL_soma";
                    for (int op = 0; op < 7; op = op + 1) {
                        Registro& r = medidas[op];
                        r.clientes_fim = ativos;
                        r.altura = indice.get_altura();
                        r.baldes = indice.get_baldes();
                        r.memoria = memoria;
                        r.auxiliar = sizeof(resposta) + resposta.memoria_dinamica();
                        escrever(csv, r);
                        total.tempo = total.tempo + r.tempo;
                        total.operacoes = total.operacoes + r.operacoes;
                    }
                    total.clientes_fim = ativos;
                    total.memoria = memoria;
                    escrever(csv, total);
                    for (size_t i = 0; i < clientes.tamanho(); i = i + 1) {
                        delete clientes[i];
                    }
                }
                if (verificacao[0] != verificacao[1]) {
                    cerr << "Perfis A/H produziram resultados diferentes." << '\n';
                    exit(EXIT_FAILURE);
                }
            }
        }
    }
}

// prepara a medição, executa os experimentos e grava os resultados de cada repetição
int main(int argc, char** argv) {
    if (argc != 3) {
        cerr << "Use: bancada prefixo repeticoes" << '\n';
        exit(EXIT_FAILURE);
    }
    int repeticoes = atoi(argv[2]);
    if (repeticoes < 1) {
        cerr << "Repeticoes deve ser positivo." << '\n';
        exit(EXIT_FAILURE);
    }
    double vazio = 0;
    double menor = 0;
    for (int i = 0; i < 100000; i = i + 1) {
        double a = marcar();
        double b = marcar();
        double intervalo = b - a;
        vazio = vazio + intervalo;
        if (intervalo > 0 && (menor == 0 || intervalo < menor)) {
            menor = intervalo;
        }
    }
    cout << "Relogio: " << nome_relogio() << "; intervalo vazio medio ns=" << vazio / 100000
              << "; menor positivo ns=" << menor << "; ponteiro bytes=" << sizeof(void*)
              << "; contadores=" << TP2_CONTADORES << '\n';
    ofstream csv((string(argv[1]) + "_medidas.csv").c_str());
    if (!csv) {
        cerr << "Nao foi possivel criar CSV." << '\n';
        exit(EXIT_FAILURE);
    }
    csv << fixed << setprecision(6);
    csv << "ensaio,configuracao,repeticao,semente,modo,operacao,etapa,operacoes,tempo_ns,media_ns,clientes_inicio,clientes_fim,poderes_distintos_iniciais,regioes,rotas,densidade,resultados,comparacoes,comparacoes_ordenacao,rotacoes,colisoes,realocacoes,nos_visitados,regioes_visitadas,arestas_examinadas,passos_representante,altura,memoria_bytes,auxiliar_bytes,baldes\n";
    for (int repeticao = 0; repeticao < repeticoes; repeticao = repeticao + 1) {

        indices(csv, repeticao);

        rotatividade(csv, repeticao);

        perfis(csv, repeticao);

        mapas(csv, repeticao);
    }
    if (!csv) {
        cerr << "Falha na escrita do CSV." << '\n';
        exit(EXIT_FAILURE);
    }

    return 0;
}
