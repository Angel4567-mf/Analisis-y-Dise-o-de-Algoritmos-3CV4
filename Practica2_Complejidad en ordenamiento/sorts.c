/* Practica 2 - Complejidad en ordenamiento (C)
 * Uso: ./sorts <algoritmo> <n>
 * algoritmo: bubble | merge | tree | heap | counting
 * Imprime: algoritmo,n,tiempo_s,memoria_MB (CSV)
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/resource.h>

#define MAXVAL 1000.0 /* reales en [0, 1000) con 2 decimales */
#define SCALE 100     /* para counting sort: clave = x*100 -> 0..99999 */
#define K ((int)(MAXVAL * SCALE))

/* ---------- 1. Bubble sort: O(n^2) ---------- */
void bubble_sort(double *a, long n) {
    for (long i = 0; i < n - 1; i++) {
        int swapped = 0;
        for (long j = 0; j < n - 1 - i; j++)
            if (a[j] > a[j + 1]) {
                double t = a[j]; a[j] = a[j + 1]; a[j + 1] = t;
                swapped = 1;
            }
        if (!swapped) break;
    }
}

/* ---------- 2. Mergesort: O(n log n), memoria extra O(n) ---------- */
static void merge(double *a, double *tmp, long l, long m, long r) {
    long i = l, j = m, k = l;
    while (i < m && j < r) tmp[k++] = (a[i] <= a[j]) ? a[i++] : a[j++];
    while (i < m) tmp[k++] = a[i++];
    while (j < r) tmp[k++] = a[j++];
    memcpy(a + l, tmp + l, (r - l) * sizeof(double));
}

static void msort(double *a, double *tmp, long l, long r) {
    if (r - l < 2) return;
    long m = l + (r - l) / 2;
    msort(a, tmp, l, m);
    msort(a, tmp, m, r);
    merge(a, tmp, l, m, r);
}

void merge_sort(double *a, long n) {
    double *tmp = malloc(n * sizeof(double));
    msort(a, tmp, 0, n);
    free(tmp);
}

/* ---------- 3. Tree sort (ABB): O(n log n) promedio, O(n^2) peor ---------- */
typedef struct Node { double v; struct Node *l, *r; } Node;

static void inorder(Node *root, double *a, long *idx) {
    /* recorrido inorden iterativo con pila explicita (evita desbordar la pila) */
    long cap = 1024, top = 0;
    Node **st = malloc(cap * sizeof(Node *));
    Node *cur = root;
    while (cur || top) {
        while (cur) {
            if (top == cap) { cap *= 2; st = realloc(st, cap * sizeof(Node *)); }
            st[top++] = cur; cur = cur->l;
        }
        cur = st[--top];
        a[(*idx)++] = cur->v;
        cur = cur->r;
    }
    free(st);
}

void tree_sort(double *a, long n) {
    Node *pool = malloc(n * sizeof(Node)), *root = NULL; /* nodos en un bloque */
    for (long i = 0; i < n; i++) {
        Node *nd = &pool[i]; nd->v = a[i]; nd->l = nd->r = NULL;
        if (!root) { root = nd; continue; }
        Node *c = root;
        for (;;) {
            if (nd->v < c->v) { if (c->l) c = c->l; else { c->l = nd; break; } }
            else              { if (c->r) c = c->r; else { c->r = nd; break; } }
        }
    }
    long idx = 0;
    inorder(root, a, &idx);
    free(pool);
}

/* ---------- 4. Heapsort: O(n log n), in-place ---------- */
static void sift_down(double *a, long i, long n) {
    for (;;) {
        long l = 2 * i + 1, r = l + 1, big = i;
        if (l < n && a[l] > a[big]) big = l;
        if (r < n && a[r] > a[big]) big = r;
        if (big == i) return;
        double t = a[i]; a[i] = a[big]; a[big] = t;
        i = big;
    }
}

void heap_sort(double *a, long n) {
    for (long i = n / 2 - 1; i >= 0; i--) sift_down(a, i, n); /* max-heap */
    for (long end = n - 1; end > 0; end--) {
        double t = a[0]; a[0] = a[end]; a[end] = t;
        sift_down(a, 0, end);
    }
}

/* ---------- 5. Counting sort: O(n + k) ----------
 * Los reales tienen 2 decimales y estan en [0,1000): clave entera = round(x*100). */
void counting_sort(double *a, long n) {
    long *cnt = calloc(K, sizeof(long));
    for (long i = 0; i < n; i++) cnt[(int)(a[i] * SCALE + 0.5)]++;
    long idx = 0;
    for (int k = 0; k < K; k++)
        for (long c = cnt[k]; c > 0; c--) a[idx++] = (double)k / SCALE;
    free(cnt);
}

/* ---------- utilidades ---------- */
static double now(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static int is_sorted(const double *a, long n) {
    for (long i = 1; i < n; i++) if (a[i - 1] > a[i]) return 0;
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "uso: %s <bubble|merge|tree|heap|counting> <n>\n", argv[0]);
        return 1;
    }
    const char *alg = argv[1];
    long n = atol(argv[2]);
    double *a = malloc(n * sizeof(double));
    if (!a) { fprintf(stderr, "sin memoria\n"); return 2; }

    srand(12345); /* semilla fija: mismos datos siempre */
    for (long i = 0; i < n; i++)
        a[i] = (double)(((long)rand() * 32768L + rand()) % K) / SCALE;

    double t0 = now();
    if      (!strcmp(alg, "bubble"))   bubble_sort(a, n);
    else if (!strcmp(alg, "merge"))    merge_sort(a, n);
    else if (!strcmp(alg, "tree"))     tree_sort(a, n);
    else if (!strcmp(alg, "heap"))     heap_sort(a, n);
    else if (!strcmp(alg, "counting")) counting_sort(a, n);
    else { fprintf(stderr, "algoritmo desconocido\n"); return 1; }
    double t = now() - t0;

    struct rusage ru; getrusage(RUSAGE_SELF, &ru); /* pico de memoria residente (KB en Linux) */
    if (!is_sorted(a, n)) { fprintf(stderr, "ERROR: no quedo ordenado\n"); return 3; }
    printf("%s,%ld,%.4f,%.1f\n", alg, n, t, ru.ru_maxrss / 1024.0);
    free(a);
    return 0;
}
