#!/usr/bin/env python3
"""
quickselect.py -- Problema 1: Quickselect (Selección de Hoare, algoritmo FIND)

Uso: python3 quickselect.py <bits: 32|64> <n> [k]
     python3 quickselect.py --header
Si no se da k se usa la mediana: k = (n+1)//2.

Se usa el módulo estándar `array` para tener enteros REALMENTE de 32 bits
(código 'i') o de 64 bits (código 'q'); una lista normal de Python no
distingue entre 32 y 64 bits.
"""
import sys
import time
import random
import resource
from array import array


def generar(bits, n, semilla):
    """Permutación pseudoaleatoria de 1..n (Fisher-Yates) en un array tipado."""
    a = array('i' if bits == 32 else 'q', range(1, n + 1))
    rng = random.Random(semilla)
    rnd = rng.random
    for i in range(n - 1, 0, -1):
        j = int(rnd() * (i + 1))
        a[i], a[j] = a[j], a[i]
    return a


def seleccionar(a, n, k):
    """Selección de Hoare (FIND). k es 1-based: devuelve el k-ésimo menor."""
    kk = k - 1
    izq, der = 0, n - 1
    while izq < der:
        x = a[kk]            # pivote = elemento en la posición k
        i, j = izq, der
        while True:          # partición de Hoare
            while a[i] < x:
                i += 1
            while x < a[j]:
                j -= 1
            if i <= j:
                a[i], a[j] = a[j], a[i]
                i += 1
                j -= 1
            if i > j:
                break
        if j < kk:
            izq = i          # k está en la parte derecha
        if kk < i:
            der = j          # k está en la parte izquierda
    return a[kk]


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
        print("lenguaje,bits,n,k,resultado,correcto,tiempo_ms_prom,repeticiones,mem_arreglo_MB,maxrss_MB")
        return
    if len(sys.argv) < 3:
        sys.exit("Uso: python3 quickselect.py <32|64> <n> [k]")
    bits, n = int(sys.argv[1]), int(sys.argv[2])
    k = int(sys.argv[3]) if len(sys.argv) >= 4 else (n + 1) // 2
    reps = 10 if n <= 100000 else (3 if n <= 1000000 else 1)

    total, correcto, resultado, bytes_arr = 0.0, True, 0, 0
    for r in range(reps):
        a = generar(bits, n, 12345 + 7919 * r)
        bytes_arr = a.itemsize * len(a)
        t0 = time.perf_counter()
        resultado = seleccionar(a, n, k)
        t1 = time.perf_counter()
        total += t1 - t0
        if resultado != k:   # en una permutación de 1..n, el k-ésimo menor es k
            correcto = False
        del a
    maxrss_mb = pico_mb()
    print(f"Python,{bits},{n},{k},{resultado},{'SI' if correcto else 'NO'},"
          f"{total / reps * 1000:.4f},{reps},{bytes_arr / 1048576:.2f},{maxrss_mb:.2f}")


if __name__ == "__main__":
    main()
