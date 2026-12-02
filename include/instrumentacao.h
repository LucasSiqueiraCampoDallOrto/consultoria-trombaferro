#ifndef TP2_INSTRUMENTACAO_H
#define TP2_INSTRUMENTACAO_H

#ifndef TP2_CONTADORES
#define TP2_CONTADORES 0
#endif

struct Estatisticas {
    unsigned long long comparacoes = 0;
    unsigned long long comparacoes_ordenacao = 0;
    unsigned long long rotacoes = 0;
    unsigned long long colisoes = 0;
    unsigned long long realocacoes = 0;
    unsigned long long nos_visitados = 0;
    unsigned long long regioes_visitadas = 0;
    unsigned long long arestas_examinadas = 0;
    unsigned long long passos_representante = 0;
};

inline void contar(unsigned long long& contador) {
#if TP2_CONTADORES
    contador = contador + 1;
#else
    (void)contador;
#endif
}

#endif
