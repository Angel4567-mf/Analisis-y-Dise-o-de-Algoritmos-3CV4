#!/usr/bin/env python3
"""
strassen.py -- Problema 2: multiplicación de matrices (Python puro)
  Algoritmos:     trad (tradicional) | stras (Strassen recursivo)
  Representación: 1d (una sola lista plana, a[i*n+j]) | 2d (lista de listas, a[i][j])

Uso: python3 strassen.py <n> <trad|stras> <1d|2d> [corte=64] [reps]
     python3 strassen.py --header
n debe ser potencia de 2. Cuando el bloque es <= corte, Strassen usa la
multiplicación tradicional (corte=1 => Strassen "puro").
OJO: Python puro es MUY lento; n=512 puede tardar minutos por corrida.
"""
import sys
import time
import random
import resource


# ======================= REPRESENTACIÓN 1D (lista plana) =======================
def mul1(A, B, n):
    C = [0] * (n * n)
    for i in range(n):
        for j in range(n):
            s = 0
            for k in range(n):
                s += A[i * n + k] * B[k * n + j]
            C[i * n + j] = s
    return C


def strassen1(A, B, n, corte):
    if n <= corte:
        return mul1(A, B, n)
    h = n // 2
    m = h * h
    A11 = [0] * m; A12 = [0] * m; A21 = [0] * m; A22 = [0] * m
    B11 = [0] * m; B12 = [0] * m; B21 = [0] * m; B22 = [0] * m
    for i in range(h):          # 1) dividir
        for j in range(h):
            p = i * h + j
            A11[p] = A[i * n + j];       A12[p] = A[i * n + j + h]
            A21[p] = A[(i + h) * n + j]; A22[p] = A[(i + h) * n + j + h]
            B11[p] = B[i * n + j];       B12[p] = B[i * n + j + h]
            B21[p] = B[(i + h) * n + j]; B22[p] = B[(i + h) * n + j + h]
    suma = lambda X, Y: [x + y for x, y in zip(X, Y)]
    resta = lambda X, Y: [x - y for x, y in zip(X, Y)]
    M1 = strassen1(suma(A11, A22), suma(B11, B22), h, corte)   # 2) 7 multiplicaciones
    M2 = strassen1(suma(A21, A22), B11, h, corte)
    M3 = strassen1(A11, resta(B12, B22), h, corte)
    M4 = strassen1(A22, resta(B21, B11), h, corte)
    M5 = strassen1(suma(A11, A12), B22, h, corte)
    M6 = strassen1(resta(A21, A11), suma(B11, B12), h, corte)
    M7 = strassen1(resta(A12, A22), suma(B21, B22), h, corte)
    C = [0] * (n * n)           # 3) combinar
    for i in range(h):
        for j in range(h):
            p = i * h + j
            C[i * n + j] = M1[p] + M4[p] - M5[p] + M7[p]
            C[i * n + j + h] = M3[p] + M5[p]
            C[(i + h) * n + j] = M2[p] + M4[p]
            C[(i + h) * n + j + h] = M1[p] - M2[p] + M3[p] + M6[p]
    return C


# ======================= REPRESENTACIÓN 2D (lista de listas) =======================
def mul2(A, B, n):
    C = [[0] * n for _ in range(n)]
    for i in range(n):
        for j in range(n):
            s = 0
            for k in range(n):
                s += A[i][k] * B[k][j]
            C[i][j] = s
    return C


def sum2(X, Y, h):
    return [[X[i][j] + Y[i][j] for j in range(h)] for i in range(h)]


def res2(X, Y, h):
    return [[X[i][j] - Y[i][j] for j in range(h)] for i in range(h)]


def strassen2(A, B, n, corte):
    if n <= corte:
        return mul2(A, B, n)
    h = n // 2
    A11 = [[A[i][j] for j in range(h)] for i in range(h)]
    A12 = [[A[i][j + h] for j in range(h)] for i in range(h)]
    A21 = [[A[i + h][j] for j in range(h)] for i in range(h)]
    A22 = [[A[i + h][j + h] for j in range(h)] for i in range(h)]
    B11 = [[B[i][j] for j in range(h)] for i in range(h)]
    B12 = [[B[i][j + h] for j in range(h)] for i in range(h)]
    B21 = [[B[i + h][j] for j in range(h)] for i in range(h)]
    B22 = [[B[i + h][j + h] for j in range(h)] for i in range(h)]
    M1 = strassen2(sum2(A11, A22, h), sum2(B11, B22, h), h, corte)
    M2 = strassen2(sum2(A21, A22, h), B11, h, corte)
    M3 = strassen2(A11, res2(B12, B22, h), h, corte)
    M4 = strassen2(A22, res2(B21, B11, h), h, corte)
    M5 = strassen2(sum2(A11, A12, h), B22, h, corte)
    M6 = strassen2(res2(A21, A11, h), sum2(B11, B12, h), h, corte)
    M7 = strassen2(res2(A12, A22, h), sum2(B21, B22, h), h, corte)
    C = [[0] * n for _ in range(n)]
    for i in range(h):
        for j in range(h):
            C[i][j] = M1[i][j] + M4[i][j] - M5[i][j] + M7[i][j]
            C[i][j + h] = M3[i][j] + M5[i][j]
            C[i + h][j] = M2[i][j] + M4[i][j]
            C[i + h][j + h] = M1[i][j] - M2[i][j] + M3[i][j] + M6[i][j]
    return C


# ======================= PROGRAMA PRINCIPAL =======================
def pico_mb():
    """Pico de memoria residente (MB). Lee VmHWM de /proc (Linux); si no existe, usa getrusage."""
    try:
        with open("/proc/self/status") as f:
            for linea in f:
                if linea.startswith("VmHWM:"):
                    return int(linea.split()[1]) / 1024
    except OSError:
        pass
    r = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    return r / (1024 * 1024) if sys.platform == "darwin" else r / 1024


def reiniciar_pico():
    """Reinicia el pico (Linux) para no heredar el del proceso padre."""
    try:
        with open("/proc/self/clear_refs", "w") as f:
            f.write("5")
    except OSError:
        pass


def main():
    reiniciar_pico()
    if len(sys.argv) == 2 and sys.argv[1] == "--header":
        print("lenguaje,n,algoritmo,representacion,corte,tiempo_ms_prom,repeticiones,mem_matrices_MB,maxrss_MB,correcto")
        return
    if len(sys.argv) < 4:
        sys.exit("Uso: python3 strassen.py <n> <trad|stras> <1d|2d> [corte=64] [reps]")
    n = int(sys.argv[1])
    stras = sys.argv[2] == "stras"
    es2d = sys.argv[3] == "2d"
    corte = int(sys.argv[4]) if len(sys.argv) >= 5 else 64
    if n < 1 or n & (n - 1):
        sys.exit("n debe ser potencia de 2")
    reps = int(sys.argv[5]) if len(sys.argv) >= 6 else max(1, min(50, (1 << 22) // (n ** 3)))

    rng = random.Random(2024)
    plano_A = [rng.randrange(10) for _ in range(n * n)]   # enteros 0..9
    plano_B = [rng.randrange(10) for _ in range(n * n)]
    if es2d:
        A = [plano_A[i * n:(i + 1) * n] for i in range(n)]
        B = [plano_B[i * n:(i + 1) * n] for i in range(n)]
    else:
        A, B = plano_A, plano_B

    total = 0.0
    for _ in range(reps):
        t0 = time.perf_counter()
        if es2d:
            C = strassen2(A, B, n, corte) if stras else mul2(A, B, n)
        else:
            C = strassen1(A, B, n, corte) if stras else mul1(A, B, n)
        total += time.perf_counter() - t0
    maxrss_mb = pico_mb()   # se lee ANTES de verificar

    # Verificación contra la multiplicación tradicional 1D
    ref = mul1(plano_A, plano_B, n)
    plano_C = [x for fila in C for x in fila] if es2d else C
    ok = plano_C == ref

    # Memoria teórica de las 3 matrices (8 bytes por puntero en una lista; no incluye los objetos int)
    mem_mb = 3 * n * n * 8 / 1048576
    print(f"Python,{n},{'strassen' if stras else 'tradicional'},{'2D' if es2d else '1D'},"
          f"{corte if stras else 0},{total / reps * 1000:.4f},{reps},{mem_mb:.3f},{maxrss_mb:.2f},"
          f"{'SI' if ok else 'NO'}")


if __name__ == "__main__":
    main()
