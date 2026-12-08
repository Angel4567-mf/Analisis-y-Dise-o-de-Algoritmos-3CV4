#!/usr/bin/env python3
"""
ejecutar_todo.py -- Corre TODOS los experimentos y guarda los resultados en CSV.

Cada experimento se ejecuta en un PROCESO NUEVO, para que el pico de memoria
(maxrss) que se reporta corresponda solo a esa configuración.

Antes: compilar los programas en C
    gcc -O2 -o quickselect quickselect.c
    gcc -O2 -o strassen strassen.c

Uso:
    python3 ejecutar_todo.py            # todo (Python n=512 puede tardar varios minutos)
    python3 ejecutar_todo.py --rapido   # omite lo más pesado de Python (n>=512 Strassen, n=10^7 Quickselect)
"""
import subprocess
import sys
import os

RAPIDO = "--rapido" in sys.argv
EXE = ".exe" if os.name == "nt" else ""

QS_N = [1000, 5000, 10000, 50000, 100000, 500000, 1000000, 5000000, 10000000]
ST_N = [16, 32, 64, 128, 256, 512]


def correr(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print("ERROR:", " ".join(cmd), "\n", r.stderr)
        return None
    return r.stdout.strip()


def cabecera(cmd):
    return correr(cmd + ["--header"])


def main():
    # ---------------- Problema 1: Quickselect ----------------
    with open("resultados_quickselect.csv", "w") as f:
        f.write(cabecera(["./quickselect" + EXE]) + "\n")
        for bits in (32, 64):
            for n in QS_N:
                for prog in (["./quickselect" + EXE], [sys.executable, "quickselect.py"]):
                    es_py = prog[0] == sys.executable
                    if RAPIDO and es_py and n >= 5000000:
                        continue
                    print("Quickselect", "Python" if es_py else "C", bits, "bits n =", n, flush=True)
                    linea = correr(prog + [str(bits), str(n)])
                    if linea:
                        f.write(linea + "\n"); f.flush()

    # ---------------- Problema 2: Strassen ----------------
    with open("resultados_strassen.csv", "w") as f:
        f.write(cabecera(["./strassen" + EXE]) + "\n")
        for n in ST_N:
            for alg in ("trad", "stras"):
                for rep in ("1d", "2d"):
                    for prog in (["./strassen" + EXE], [sys.executable, "strassen.py"]):
                        es_py = prog[0] == sys.executable
                        if RAPIDO and es_py and n >= 512:
                            continue
                        print("Matrices", "Python" if es_py else "C", n, alg, rep, flush=True)
                        linea = correr(prog + [str(n), alg, rep])
                        if linea:
                            f.write(linea + "\n"); f.flush()
    print("Listo: resultados_quickselect.csv y resultados_strassen.csv")


if __name__ == "__main__":
    main()
