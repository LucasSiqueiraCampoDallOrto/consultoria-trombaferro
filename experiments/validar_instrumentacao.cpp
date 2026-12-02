#include "indice.h"
#include "mapa.h"
#include <cassert>
#include <iostream>

// confere as contagens e compara as respostas de conectividade antes de liberar a bancada para medir
int main() {
    Indice indice;
    unsigned long long vazia = indice.memoria_estimada();
    indice.inserir(0, 3);
    indice.inserir(1, 2);
    indice.inserir(2, 1);
    assert(indice.validar());
    assert(indice.get_altura() == 2);
    assert(indice.memoria_estimada() > vazia);
#if TP2_CONTADORES
    assert(indice.get_estatisticas().rotacoes == 1);
#else
    assert(indice.get_estatisticas().rotacoes == 0);
#endif
    indice.zerar_estatisticas();
    assert(indice.get_estatisticas().comparacoes == 0);
    Indice removendo;
    removendo.inserir(0, 3);
    removendo.inserir(1, 2);
    removendo.inserir(2, 4);
    removendo.inserir(3, 1);
    removendo.zerar_estatisticas();
    removendo.remover(2, 4);
#if TP2_CONTADORES
    assert(removendo.get_estatisticas().rotacoes == 1);
#endif
    assert(removendo.validar());
    Indice hash;
    hash.mudar_modo('H');
    for (int i = 0; i < 8; i = i + 1) {
        hash.inserir(i, 0);
    }
#if TP2_CONTADORES
    assert(hash.get_estatisticas().colisoes == 7);
#endif
    hash.zerar_estatisticas();
    Vetor<EntradaIndice> resposta;
    hash.buscar_poder(0, resposta);
    assert(resposta.tamanho() == 8);
#if TP2_CONTADORES
    assert(hash.get_estatisticas().nos_visitados == 8);
    assert(hash.get_estatisticas().comparacoes_ordenacao > 0);
#endif
    Mapa mapa;
    for (int i = 0; i < 4; i = i + 1) {
        mapa.cadastrar_regiao("Local");
    }
    mapa.cadastrar_rota(0, 1, 7);
    mapa.cadastrar_rota(1, 2, 5);
    AuxiliarBusca auxiliar;
    auxiliar.preparar(4);
    mapa.zerar_estatisticas();
    assert(mapa.conectadas_por_percurso(0, 1, auxiliar));
#if TP2_CONTADORES
    assert(mapa.get_estatisticas().regioes_visitadas == 2);
    assert(mapa.get_estatisticas().arestas_examinadas == 1);
#endif
    for (int a = 0; a < 4; a = a + 1) {
        for (int b = 0; b < 4; b = b + 1) {
            assert(mapa.conectadas(a, b) == mapa.conectadas_por_percurso(a, b, auxiliar));
        }
    }

    mapa.cadastrar_regiao("Nova");
    assert(!mapa.conectadas_por_percurso(0, 4, auxiliar));
    mapa.cadastrar_rota(3, 4, 1);
    assert(mapa.conectadas_por_percurso(3, 4, auxiliar));

}
