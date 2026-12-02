#include "conjuntos_disjuntos.h"

size_t ConjuntosDisjuntos::tamanho_grupo(int regiao) {
    int indice = representante(regiao);
    return grupos[indice].tamanho;
}

int ConjuntosDisjuntos::contar_isoladas() {
    int qt = 0;
    for(size_t i = 0; i < grupos.tamanho(); i++) {
        if(grupos[i].pai == i && grupos[i].tamanho == 1) qt++;
    }
    return qt;
}

int ConjuntosDisjuntos::contar_grupos() {
    int qtd = 0;
    for(size_t i = 0; i < grupos.tamanho(); i++) {
        if(grupos[i].pai == i) {
            qtd++;
        }
    }
    return qtd;
}


// cria um grupo para a nova região, que começa isolada e representa a si mesma
void ConjuntosDisjuntos::adicionar() {
    int id = static_cast<int>(grupos.tamanho());
    grupos.adicionar(Grupo{id, 1});
}

// encontra o representante da região e encurta o caminho para as próximas buscas
int ConjuntosDisjuntos::representante(int regiao) {
    int raiz = regiao;
    while (grupos[raiz].pai != raiz) {
        contar(estatisticas.passos_representante);
        raiz = grupos[raiz].pai;
    }
    while (grupos[regiao].pai != regiao) {
        contar(estatisticas.passos_representante);
        int antigo_pai = grupos[regiao].pai;
        grupos[regiao].pai = raiz;
        regiao = antigo_pai;
    }
    return raiz;
}

// liga o grupo menor ao maior quando as duas regiões ainda estão em grupos diferentes
void ConjuntosDisjuntos::unir(int primeira, int segunda) {
    int a = representante(primeira);
    int b = representante(segunda);
    if (a == b) {
        return;
    }
    if (grupos[a].tamanho < grupos[b].tamanho) {
        int temporario = a;
        a = b;
        b = temporario;
    }
    grupos[b].pai = a;
    grupos[a].tamanho = grupos[a].tamanho + grupos[b].tamanho;
}

// compara os representantes para saber se as regiões pertencem ao mesmo grupo
bool ConjuntosDisjuntos::conectados(int primeira, int segunda) {
    return representante(primeira) == representante(segunda);
}

// devolve uma cópia das contagens acumuladas pela estrutura
Estatisticas ConjuntosDisjuntos::get_estatisticas() const {
    return estatisticas;
}

// zera as contagens para começar uma nova medição
void ConjuntosDisjuntos::zerar_estatisticas() {
    estatisticas = Estatisticas();
}
// devolve o espaço reservado no vetor que guarda os grupos das regiões
unsigned long long ConjuntosDisjuntos::memoria_dinamica() const {
    return grupos.memoria_dinamica();
}
