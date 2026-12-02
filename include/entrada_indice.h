#ifndef TP2_ENTRADA_INDICE_H
#define TP2_ENTRADA_INDICE_H

struct EntradaIndice {
    long long poder;
    int id;
};

inline bool entrada_antes(const EntradaIndice& a, const EntradaIndice& b) {
    if (a.poder != b.poder) {
        return a.poder < b.poder;
    }
    return a.id < b.id;
}

#endif
