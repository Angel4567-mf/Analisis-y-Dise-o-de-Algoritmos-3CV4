/*
 * quickselect.c -- Problema 1: Quickselect (Selección de Hoare, algoritmo FIND)
 *
 * Uso: ./quickselect <bits: 32|64> <n> [k]
 * (si no se da k, se usa la mediana: k = (n+1)/2)
 * Salida: una línea CSV (ver encabezado con: ./quickselect --header)
 *
 * Compilar: gcc -O2 -o quickselect quickselect.c
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/resource.h>

/* ---------- Generador pseudoaleatorio (splitmix64) ---------- */
static uint64_t estado;
static uint64_t rnd64(void) {
    uint64_t z = (estado += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* Pico de memoria residente (MB). Se reinicia al inicio para no heredar el pico del proceso padre. */
static void reiniciar_pico(void) {
    FILE *f = fopen("/proc/self/clear_refs", "w");
    if (f) { fputs("5", f); fclose(f); }
}

static double pico_mb(void) {
    FILE *f = fopen("/proc/self/status", "r");
    char l[256]; long kb;
    if (f) {
        while (fgets(l, sizeof l, f))
            if (sscanf(l, "VmHWM: %ld kB", &kb) == 1) { fclose(f); return kb / 1024.0; }
        fclose(f);
    }
    struct rusage ru; getrusage(RUSAGE_SELF, &ru); /* alternativa (macOS: bytes) */
#ifdef __APPLE__
    return ru.ru_maxrss / 1048576.0;
#else
    return ru.ru_maxrss / 1024.0;
#endif
}

/* ---------- Tiempo (segundos, alta resolución) ---------- */
static double ahora(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

/*
 * Se define el mismo código para int32_t y para int64_t usando una macro,
 * así la ÚNICA diferencia entre los dos datasets es el tamaño del tipo.
 */
#define DEFINIR(NOMBRE, T) \
/* Llena a[0..n-1] con una permutación pseudoaleatoria de 1..n (Fisher-Yates) */\
static void NOMBRE##_generar(T *a, long n) { \
    for (long i = 0; i < n; i++) a[i] = (T)(i + 1); \
    for (long i = n - 1; i > 0; i--) { \
        long j = (long)(rnd64() % (uint64_t)(i + 1)); \
        T t = a[i]; a[i] = a[j]; a[j] = t; \
    } \
} \
/* Selección de Hoare (FIND). k es 1-based: devuelve el k-ésimo menor. */ \
static T NOMBRE##_seleccionar(T *a, long n, long k) { \
    long kk = k - 1, izq = 0, der = n - 1; \
    while (izq < der) { \
        T x = a[kk];                 /* pivote = elemento en la posición k */ \
        long i = izq, j = der; \
        do {                         /* partición de Hoare */ \
            while (a[i] < x) i++; \
            while (x < a[j]) j--; \
            if (i <= j) { T t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; } \
        } while (i <= j); \
        if (j < kk) izq = i;         /* k está en la parte derecha */ \
        if (kk < i) der = j;         /* k está en la parte izquierda */ \
    } \
    return a[kk]; \
}

DEFINIR(b32, int32_t)
DEFINIR(b64, int64_t)

int main(int argc, char **argv) {
    reiniciar_pico();
    if (argc == 2 && !strcmp(argv[1], "--header")) {
        puts("lenguaje,bits,n,k,resultado,correcto,tiempo_ms_prom,repeticiones,mem_arreglo_MB,maxrss_MB");
        return 0;
    }
    if (argc < 3) { fprintf(stderr, "Uso: %s <32|64> <n> [k]\n", argv[0]); return 1; }
    int bits = atoi(argv[1]);
    long n = atol(argv[2]);
    long k = (argc >= 4) ? atol(argv[3]) : (n + 1) / 2;
    if ((bits != 32 && bits != 64) || n < 1 || k < 1 || k > n) {
        fprintf(stderr, "Parámetros inválidos\n"); return 1;
    }
    int reps = (n <= 100000) ? 20 : (n <= 1000000 ? 10 : 5);
    size_t bytes = (size_t)n * (bits / 8);
    void *buf = malloc(bytes);
    if (!buf) { fprintf(stderr, "Sin memoria para %zu bytes\n", bytes); return 2; }

    double total = 0; int correcto = 1; long long resultado = 0;
    for (int r = 0; r < reps; r++) {
        estado = 12345ULL + 7919ULL * r; /* semilla distinta por repetición */
        double t0, t1;
        if (bits == 32) {
            b32_generar((int32_t *)buf, n);
            t0 = ahora(); resultado = b32_seleccionar((int32_t *)buf, n, k); t1 = ahora();
        } else {
            b64_generar((int64_t *)buf, n);
            t0 = ahora(); resultado = b64_seleccionar((int64_t *)buf, n, k); t1 = ahora();
        }
        total += (t1 - t0);
        /* Como el arreglo es una permutación de 1..n, el k-ésimo menor ES k */
        if (resultado != k) correcto = 0;
    }
    double maxrss = pico_mb();
    printf("C,%d,%ld,%ld,%lld,%s,%.4f,%d,%.2f,%.2f\n", bits, n, k, resultado,
           correcto ? "SI" : "NO", total / reps * 1000.0, reps,
           bytes / 1048576.0, maxrss);
    free(buf);
    return 0;
}
