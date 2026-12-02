#ifndef ANALISE_TP2_RELOGIO_H
#define ANALISE_TP2_RELOGIO_H
#include <atomic>

using namespace std;

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

inline double frequencia_relogio() {
    LARGE_INTEGER valor;
    QueryPerformanceFrequency(&valor);
    return static_cast<double>(valor.QuadPart);
}

inline double agora_ns() {
    static const double frequencia = frequencia_relogio();
    LARGE_INTEGER valor;
    QueryPerformanceCounter(&valor);
    return static_cast<double>(valor.QuadPart) * 1000000000.0 / frequencia;
}

inline const char* nome_relogio() {
    return "QueryPerformanceCounter";
}
#else
#include <chrono>

inline double agora_ns() {
    static const chrono::steady_clock::time_point origem = chrono::steady_clock::now();
    return chrono::duration<double, nano>(chrono::steady_clock::now() - origem).count();
}

inline const char* nome_relogio() {
    return "steady_clock";
}
#endif

inline double marcar() {
    atomic_signal_fence(memory_order_seq_cst);
    double valor = agora_ns();
    atomic_signal_fence(memory_order_seq_cst);
    return valor;
}
#endif
