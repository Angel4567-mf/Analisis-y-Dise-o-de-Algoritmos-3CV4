/*
 * strassen.c -- Problema 2: multiplicación de matrices
 * Algoritmos:     trad (tradicional, 3 ciclos) | stras (Strassen recursivo)
 * Representación: 1d (un solo arreglo contiguo, a[i*n+j])
 *                 2d (arreglo de punteros a filas, a[i][j]; filas separadas en memoria)
 *
 * Uso: ./strassen <n> <trad|stras> <1d|2d> [corte=64] [reps]
 *      ./strassen --header
 * n debe ser potencia de 2. "corte": cuando el bloque es <= corte, Strassen
 * usa la multiplicación tradicional (corte=1 => Strassen "puro").
 *
 * Compilar: gcc -O2 -o strassen strassen.c
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/resource.h>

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

static double ahora(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

/* ======================= REPRESENTACIÓN 1D (contigua) ======================= */
static void mul1(const int *A, const int *B, int *C, int n) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            int s = 0;
            for (int k = 0; k < n; k++) s += A[i * n + k] * B[k * n + j];
            C[i * n + j] = s;
        }
}

static void sum1(const int *A, const int *B, int *C, int m) { for (int i = 0; i < m * m; i++) C[i] = A[i] + B[i]; }
static void res1(const int *A, const int *B, int *C, int m) { for (int i = 0; i < m * m; i++) C[i] = A[i] - B[i]; }

static void strassen1(const int *A, const int *B, int *C, int n, int corte) {
    if (n <= corte) { mul1(A, B, C, n); return; }
    int h = n / 2; size_t hh = (size_t)h * h;
    int *mem = malloc(17 * hh * sizeof(int));
    if (!mem) { fprintf(stderr, "Sin memoria\n"); exit(2); }
    int *A11 = mem, *A12 = A11 + hh, *A21 = A12 + hh, *A22 = A21 + hh;
    int *B11 = A22 + hh, *B12 = B11 + hh, *B21 = B12 + hh, *B22 = B21 + hh;
    int *M1 = B22 + hh, *M2 = M1 + hh, *M3 = M2 + hh, *M4 = M3 + hh, *M5 = M4 + hh, *M6 = M5 + hh, *M7 = M6 + hh;
    int *T1 = M7 + hh, *T2 = T1 + hh;

    /* 1) dividir en cuadrantes (copia) */
    for (int i = 0; i < h; i++)
        for (int j = 0; j < h; j++) {
            A11[i*h+j] = A[i*n+j];       A12[i*h+j] = A[i*n+j+h];
            A21[i*h+j] = A[(i+h)*n+j];   A22[i*h+j] = A[(i+h)*n+j+h];
            B11[i*h+j] = B[i*n+j];       B12[i*h+j] = B[i*n+j+h];
            B21[i*h+j] = B[(i+h)*n+j];   B22[i*h+j] = B[(i+h)*n+j+h];
        }
    /* 2) las 7 multiplicaciones */
    sum1(A11, A22, T1, h); sum1(B11, B22, T2, h); strassen1(T1, T2, M1, h, corte);  /* M1=(A11+A22)(B11+B22) */
    sum1(A21, A22, T1, h); strassen1(T1, B11, M2, h, corte);                        /* M2=(A21+A22)B11 */
    res1(B12, B22, T2, h); strassen1(A11, T2, M3, h, corte);                        /* M3=A11(B12-B22) */
    res1(B21, B11, T2, h); strassen1(A22, T2, M4, h, corte);                        /* M4=A22(B21-B11) */
    sum1(A11, A12, T1, h); strassen1(T1, B22, M5, h, corte);                        /* M5=(A11+A12)B22 */
    res1(A21, A11, T1, h); sum1(B11, B12, T2, h); strassen1(T1, T2, M6, h, corte);  /* M6=(A21-A11)(B11+B12) */
    res1(A12, A22, T1, h); sum1(B21, B22, T2, h); strassen1(T1, T2, M7, h, corte);  /* M7=(A12-A22)(B21+B22) */
    /* 3) combinar */
    for (int i = 0; i < h; i++)
        for (int j = 0; j < h; j++) {
            int p = i * h + j;
            C[i*n+j]         = M1[p] + M4[p] - M5[p] + M7[p];  /* C11 */
            C[i*n+j+h]       = M3[p] + M5[p];                  /* C12 */
            C[(i+h)*n+j]     = M2[p] + M4[p];                  /* C21 */
            C[(i+h)*n+j+h]   = M1[p] - M2[p] + M3[p] + M6[p];  /* C22 */
        }
    free(mem);
}

/* ======================= REPRESENTACIÓN 2D (punteros a filas) ======================= */
static int **nueva2(int n) {
    int **m = malloc(n * sizeof(int *));
    if (!m) { fprintf(stderr, "Sin memoria\n"); exit(2); }
    for (int i = 0; i < n; i++) {
        m[i] = malloc(n * sizeof(int));
        if (!m[i]) { fprintf(stderr, "Sin memoria\n"); exit(2); }
    }
    return m;
}
static void libera2(int **m, int n) { for (int i = 0; i < n; i++) free(m[i]); free(m); }

static void mul2(int **A, int **B, int **C, int n) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            int s = 0;
            for (int k = 0; k < n; k++) s += A[i][k] * B[k][j];
            C[i][j] = s;
        }
}
static void sum2(int **A, int **B, int **C, int m) { for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) C[i][j] = A[i][j] + B[i][j]; }
static void res2(int **A, int **B, int **C, int m) { for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) C[i][j] = A[i][j] - B[i][j]; }

static void strassen2(int **A, int **B, int **C, int n, int corte) {
    if (n <= corte) { mul2(A, B, C, n); return; }
    int h = n / 2;
    int **A11 = nueva2(h), **A12 = nueva2(h), **A21 = nueva2(h), **A22 = nueva2(h);
    int **B11 = nueva2(h), **B12 = nueva2(h), **B21 = nueva2(h), **B22 = nueva2(h);
    int **M1 = nueva2(h), **M2 = nueva2(h), **M3 = nueva2(h), **M4 = nueva2(h);
    int **M5 = nueva2(h), **M6 = nueva2(h), **M7 = nueva2(h), **T1 = nueva2(h), **T2 = nueva2(h);
    for (int i = 0; i < h; i++)
        for (int j = 0; j < h; j++) {
            A11[i][j] = A[i][j];     A12[i][j] = A[i][j+h];
            A21[i][j] = A[i+h][j];   A22[i][j] = A[i+h][j+h];
            B11[i][j] = B[i][j];     B12[i][j] = B[i][j+h];
            B21[i][j] = B[i+h][j];   B22[i][j] = B[i+h][j+h];
        }
    sum2(A11, A22, T1, h); sum2(B11, B22, T2, h); strassen2(T1, T2, M1, h, corte);
    sum2(A21, A22, T1, h); strassen2(T1, B11, M2, h, corte);
    res2(B12, B22, T2, h); strassen2(A11, T2, M3, h, corte);
    res2(B21, B11, T2, h); strassen2(A22, T2, M4, h, corte);
    sum2(A11, A12, T1, h); strassen2(T1, B22, M5, h, corte);
    res2(A21, A11, T1, h); sum2(B11, B12, T2, h); strassen2(T1, T2, M6, h, corte);
    res2(A12, A22, T1, h); sum2(B21, B22, T2, h); strassen2(T1, T2, M7, h, corte);
    for (int i = 0; i < h; i++)
        for (int j = 0; j < h; j++) {
            C[i][j]     = M1[i][j] + M4[i][j] - M5[i][j] + M7[i][j];
            C[i][j+h]   = M3[i][j] + M5[i][j];
            C[i+h][j]   = M2[i][j] + M4[i][j];
            C[i+h][j+h] = M1[i][j] - M2[i][j] + M3[i][j] + M6[i][j];
        }
    int **todas[] = {A11,A12,A21,A22,B11,B12,B21,B22,M1,M2,M3,M4,M5,M6,M7,T1,T2};
    for (int q = 0; q < 17; q++) libera2(todas[q], h);
}

/* ======================= PROGRAMA PRINCIPAL ======================= */
int main(int argc, char **argv) {
    reiniciar_pico();
    if (argc == 2 && !strcmp(argv[1], "--header")) {
        puts("lenguaje,n,algoritmo,representacion,corte,tiempo_ms_prom,repeticiones,mem_matrices_MB,maxrss_MB,correcto");
        return 0;
    }
    if (argc < 4) { fprintf(stderr, "Uso: %s <n> <trad|stras> <1d|2d> [corte=64] [reps]\n", argv[0]); return 1; }
    int n = atoi(argv[1]);
    int stras = !strcmp(argv[2], "stras");
    int es2d = !strcmp(argv[3], "2d");
    int corte = (argc >= 5) ? atoi(argv[4]) : 64;
    if (n < 1 || (n & (n - 1))) { fprintf(stderr, "n debe ser potencia de 2\n"); return 1; }
    long long ops = (long long)n * n * n;
    int reps = (argc >= 6) ? atoi(argv[5]) : (int)((1LL << 28) / ops);
    if (reps < 3) reps = 3;
    if (reps > 200) reps = 200;

    /* Matrices A, B con enteros 0..9 (semilla fija => mismos datos en todas las corridas) */
    srand(2024);
    int *A1 = malloc((size_t)n * n * sizeof(int)), *B1 = malloc((size_t)n * n * sizeof(int));
    int *C1 = malloc((size_t)n * n * sizeof(int));
    for (long i = 0; i < (long)n * n; i++) { A1[i] = rand() % 10; B1[i] = rand() % 10; }
    int **A2 = NULL, **B2 = NULL, **C2 = NULL;
    if (es2d) {
        A2 = nueva2(n); B2 = nueva2(n); C2 = nueva2(n);
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { A2[i][j] = A1[i*n+j]; B2[i][j] = B1[i*n+j]; }
        free(A1); free(B1); free(C1); A1 = B1 = C1 = NULL; /* no dejar copias 1D que alteren la memoria medida */
    }

    double total = 0;
    for (int r = 0; r < reps; r++) {
        double t0 = ahora();
        if (es2d) { if (stras) strassen2(A2, B2, C2, n, corte); else mul2(A2, B2, C2, n); }
        else      { if (stras) strassen1(A1, B1, C1, n, corte); else mul1(A1, B1, C1, n); }
        total += ahora() - t0;
    }
    double maxrss = pico_mb(); /* se lee ANTES de verificar */

    /* Verificación contra la multiplicación tradicional 1D */
    int ok = 1;
    int *a = malloc((size_t)n*n*sizeof(int)), *b = malloc((size_t)n*n*sizeof(int)), *ref = malloc((size_t)n*n*sizeof(int));
    srand(2024);
    for (long i = 0; i < (long)n * n; i++) { a[i] = rand() % 10; b[i] = rand() % 10; }
    mul1(a, b, ref, n);
    for (int i = 0; i < n && ok; i++)
        for (int j = 0; j < n; j++) {
            int v = es2d ? C2[i][j] : C1[i*n+j];
            if (v != ref[i*n+j]) { ok = 0; break; }
        }
    printf("C,%d,%s,%s,%d,%.4f,%d,%.3f,%.2f,%s\n", n, stras ? "strassen" : "tradicional",
           es2d ? "2D" : "1D", stras ? corte : 0, total / reps * 1000.0, reps,
           3.0 * n * n * sizeof(int) / 1048576.0, maxrss, ok ? "SI" : "NO");
    return 0;
}
