#include "arvore_avl.h"

long long ArvoreAVL::maior_poder() {
    No* atual = raiz;
    while(atual->direita != nullptr) {
        atual = atual->direita;
    }
    return atual->entrada.poder;
}

bool ArvoreAVL::existe_poder(long long poder) {
    No* atual = raiz;
    while(atual != nullptr) {
        if(poder == atual->entrada.poder) return true;
        if(poder > atual->entrada.poder) {
            atual = atual->direita;
        }
        else atual = atual->esquerda;
    }
    return false;
}

long long ArvoreAVL::menor_poder() {
    No* atual = raiz;
    while(atual->esquerda != nullptr) {
        atual = atual->esquerda;
    }
    return atual->entrada.poder;
}

// cria um nó com os dados do cliente, sem filhos e com altura inicial igual a um
ArvoreAVL::No::No(const EntradaIndice& valor)
    : entrada(valor), esquerda(nullptr), direita(nullptr), altura(1) {}

// cria a árvore vazia, sem nenhum cliente na raiz
ArvoreAVL::ArvoreAVL() : raiz(nullptr) {}

// libera todos os nós antes de destruir a árvore
ArvoreAVL::~ArvoreAVL() {
    limpar();
}

// devolve a altura do nó ou zero quando ele não existe
int ArvoreAVL::altura(No* no) {
    if (no == nullptr) {
        return 0;
    }
    return no->altura;
}

// recalcula a altura do nó usando a maior altura entre seus filhos
void ArvoreAVL::atualizar_altura(No* no) {
    int maior = altura(no->esquerda);
    if (altura(no->direita) > maior) {
        maior = altura(no->direita);
    }
    no->altura = maior + 1;
}

// subtrai as alturas dos filhos para saber de que lado o nó está mais pesado
int ArvoreAVL::equilibrio(No* no) {
    if (no == nullptr) {
        return 0;
    }
    return altura(no->esquerda) - altura(no->direita);
}

// sobe o filho esquerdo e ajusta as ligações e alturas sem mudar a ordem dos clientes
ArvoreAVL::No* ArvoreAVL::girar_direita(No* no) {
    contar(estatisticas.rotacoes);
    No* nova_raiz = no->esquerda;
    no->esquerda = nova_raiz->direita;
    nova_raiz->direita = no;
    atualizar_altura(no);
    atualizar_altura(nova_raiz);
    return nova_raiz;
}

// sobe o filho direito e ajusta as ligações e alturas sem mudar a ordem dos clientes
ArvoreAVL::No* ArvoreAVL::girar_esquerda(No* no) {
    contar(estatisticas.rotacoes);
    No* nova_raiz = no->direita;
    no->direita = nova_raiz->esquerda;
    nova_raiz->esquerda = no;
    atualizar_altura(no);
    atualizar_altura(nova_raiz);
    return nova_raiz;
}

// confere a diferença de altura dos filhos e faz as rotações necessárias para equilibrar o nó
ArvoreAVL::No* ArvoreAVL::balancear(No* no) {
    if (no == nullptr) {
        return nullptr;
    }
    atualizar_altura(no);
    if (equilibrio(no) > 1) {
        if (equilibrio(no->esquerda) < 0) {
            no->esquerda = girar_esquerda(no->esquerda);
        }
        return girar_direita(no);
    }
    if (equilibrio(no) < -1) {
        if (equilibrio(no->direita) > 0) {
            no->direita = girar_direita(no->direita);
        }
        return girar_esquerda(no);
    }
    return no;
}

// procura o lugar do cliente, cria o nó e equilibra os nós no caminho de volta
ArvoreAVL::No* ArvoreAVL::inserir_no(No* no, const EntradaIndice& entrada) {
    if (no == nullptr) {
        No* novo = new No(entrada);
        quantidade = quantidade + 1;
        return novo;
    }
    contar(estatisticas.nos_visitados);
    if (antes(entrada, no->entrada)) {
        no->esquerda = inserir_no(no->esquerda, entrada);
    } else if (antes(no->entrada, entrada)) {
        no->direita = inserir_no(no->direita, entrada);
    }
    return balancear(no);
}

// retira o cliente, usa o próximo da ordem quando há dois filhos e reequilibra o caminho
ArvoreAVL::No* ArvoreAVL::remover_no(No* no, const EntradaIndice& entrada) {
    if (no == nullptr) {
        return nullptr;
    }
    contar(estatisticas.nos_visitados);
    if (antes(entrada, no->entrada)) {
        no->esquerda = remover_no(no->esquerda, entrada);
    } else if (antes(no->entrada, entrada)) {
        no->direita = remover_no(no->direita, entrada);
    } else {
        if (no->esquerda == nullptr || no->direita == nullptr) {
            No* filho = no->esquerda;
            if (filho == nullptr) {
                filho = no->direita;
            }
            delete no;
            quantidade = quantidade - 1;
            return filho;
        }
        No* sucessor = no->direita;
        while (sucessor->esquerda != nullptr) {
            contar(estatisticas.nos_visitados);
            sucessor = sucessor->esquerda;
        }
        no->entrada = sucessor->entrada;
        no->direita = remover_no(no->direita, sucessor->entrada);
    }
    return balancear(no);
}

// percorre os clientes em ordem e pula os ramos que ficam fora da faixa de poder
void ArvoreAVL::coletar(No* no, long long minimo, long long maximo,
                       Vetor<EntradaIndice>& resultado) const {
    if (no == nullptr) {
        return;
    }
    contar(estatisticas.nos_visitados);
    contar(estatisticas.comparacoes);
    if (no->entrada.poder >= minimo) {
        coletar(no->esquerda, minimo, maximo, resultado);
    }
    contar(estatisticas.comparacoes);
    if (no->entrada.poder >= minimo) {
        contar(estatisticas.comparacoes);
        if (no->entrada.poder <= maximo) {
            resultado.adicionar(no->entrada);
        }
    }
    contar(estatisticas.comparacoes);
    if (no->entrada.poder <= maximo) {
        coletar(no->direita, minimo, maximo, resultado);
    }
}

// insere o cliente na árvore e guarda a raiz que resulta do balanceamento
void ArvoreAVL::inserir(const EntradaIndice& entrada) {
    raiz = inserir_no(raiz, entrada);
}

// remove o cliente da árvore e atualiza a raiz depois do balanceamento
void ArvoreAVL::remover(const EntradaIndice& entrada) {
    raiz = remover_no(raiz, entrada);
}

// limpa a resposta anterior e reúne os clientes dentro da faixa em ordem de poder e identificador
void ArvoreAVL::faixa(long long minimo, long long maximo, Vetor<EntradaIndice>& resultado) const {
    resultado.limpar();
    if (minimo <= maximo) {
        coletar(raiz, minimo, maximo, resultado);
    }
}

// libera primeiro os filhos e depois o próprio nó até esvaziar aquele ramo
void ArvoreAVL::liberar(No* no) {
    if (no == nullptr) {
        return;
    }
    liberar(no->esquerda);
    liberar(no->direita);
    delete no;
}

// libera os nós e deixa a árvore vazia para ser usada novamente
void ArvoreAVL::limpar() {
    liberar(raiz);
    raiz = nullptr;
    quantidade = 0;
}

// confere a ordem dos clientes, as alturas e o equilíbrio de cada ramo da árvore
int ArvoreAVL::conferir(No* no, const EntradaIndice* inferior,
                       const EntradaIndice* superior, bool& correto) {
    if (no == nullptr) {
        return 0;
    }
    if (inferior != nullptr && !entrada_antes(*inferior, no->entrada)) {
        correto = false;
    }
    if (superior != nullptr && !entrada_antes(no->entrada, *superior)) {
        correto = false;
    }
    int esquerda = conferir(no->esquerda, inferior, &no->entrada, correto);
    int direita = conferir(no->direita, &no->entrada, superior, correto);
    int maior = esquerda;
    if (direita > maior) {
        maior = direita;
    }
    if (no->altura != maior + 1 || esquerda - direita > 1 || direita - esquerda > 1) {
        correto = false;
    }
    return maior + 1;
}

// percorre a árvore para conferir se a ordem, as alturas e o balanceamento estão corretos
bool ArvoreAVL::validar() const {
    bool correto = true;
    conferir(raiz, nullptr, nullptr, correto);
    return correto;
}

// compara dois clientes por poder e identificador e registra a comparação quando a contagem está ligada
bool ArvoreAVL::antes(const EntradaIndice& a, const EntradaIndice& b) {
    contar(estatisticas.comparacoes);
    return entrada_antes(a, b);
}

// devolve uma cópia das contagens acumuladas pela estrutura
Estatisticas ArvoreAVL::get_estatisticas() const {
    return estatisticas;
}

// zera as contagens para começar uma nova medição
void ArvoreAVL::zerar_estatisticas() {
    estatisticas = Estatisticas();
}

// devolve a altura da árvore a partir da raiz
int ArvoreAVL::get_altura() const {
    return altura(raiz);
}
// estima os bytes ocupados pelos nós que estão na árvore
unsigned long long ArvoreAVL::memoria_dinamica() const {
    return static_cast<unsigned long long>(quantidade) * sizeof(No);
}
