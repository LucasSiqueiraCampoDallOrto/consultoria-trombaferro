#include "fila_prioridade.h"

using namespace std;

int FilaPrioridade::contar_acima(long long limite) {
    int qt = 0;
    for(size_t i = 0; i < heap.tamanho(); i++) {
        if(heap[i].prioridade > limite) qt++;
    }
    return qt;
}

int FilaPrioridade::menor_id_cliente() {
    if(heap.tamanho() == 0) return -1;
    int menor_id = heap[0].id_cliente;
    for(size_t i = 1; i < heap.tamanho(); i++) {
        if(heap[i].id_cliente < menor_id) {
            menor_id = heap[i].id_cliente;
        }
    }
    return menor_id;
}


int FilaPrioridade::contar_ocorrencias(int cliente) {
    int ocorrencias = 0;
    for(size_t pos = 0; pos < heap.tamanho(); pos++) {
        if(heap[pos].id_cliente == cliente) ocorrencias++;
    }
    return ocorrencias;
}

// dá preferência à maior prioridade e, no empate, ao menor identificador de cliente
bool FilaPrioridade::vem_antes(const Atendimento& a, const Atendimento& b) {
    if (a.prioridade != b.prioridade) {
        return a.prioridade > b.prioridade;
    }
    return a.id_cliente < b.id_cliente;
}

// troca dois atendimentos de posição dentro do vetor da fila
void FilaPrioridade::trocar(size_t a, size_t b) {
    Atendimento temporario = heap[a];
    heap[a] = heap[b];
    heap[b] = temporario;
}

// coloca o atendimento no fim do vetor e o faz subir enquanto tiver preferência sobre o pai
void FilaPrioridade::inserir(int cliente, long long prioridade) {
    heap.adicionar(Atendimento{cliente, prioridade});
    size_t atual = heap.tamanho() - 1;
    while (atual > 0) {
        size_t pai = (atual - 1) / 2;
        if (!vem_antes(heap[atual], heap[pai])) {
            break;
        }
        trocar(atual, pai);
        atual = pai;
    }
}

// retira o primeiro atendimento, coloca o último em seu lugar e o faz descer até reorganizar a fila
bool FilaPrioridade::retirar(Atendimento& resultado) {
    if (heap.tamanho() == 0) {
        return false;
    }
    resultado = heap[0];
    heap[0] = heap[heap.tamanho() - 1];
    heap.retirar_ultimo();
    size_t atual = 0;
    while (atual < heap.tamanho() / 2) {
        size_t esquerda = 2 * atual + 1;
        size_t direita = esquerda + 1;
        size_t melhor = esquerda;
        if (direita < heap.tamanho() && vem_antes(heap[direita], heap[esquerda])) {
            melhor = direita;
        }
        if (!vem_antes(heap[melhor], heap[atual])) {
            break;
        }
        trocar(atual, melhor);
        atual = melhor;
    }
    return true;
}

// devolve quantos atendimentos ainda estão esperando na fila
size_t FilaPrioridade::tamanho() const {

    return heap.tamanho();

}

// confere se nenhum filho tem preferência sobre seu pai na fila
bool FilaPrioridade::validar() const {
    for (size_t i = 1; i < heap.tamanho(); i = i + 1) {
        if (vem_antes(heap[i], heap[(i - 1) / 2])) {
            return false;
        }
    }
    return true;
}

// estima a memória da fila somando o objeto e o vetor de atendimentos
unsigned long long FilaPrioridade::memoria_estimada() const {
    return sizeof(*this) + heap.memoria_dinamica();
}
