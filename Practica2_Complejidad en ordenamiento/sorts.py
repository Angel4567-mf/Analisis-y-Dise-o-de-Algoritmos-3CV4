"""Practica 2 - Complejidad en ordenamiento (Python)
Uso: python3 sorts.py <bubble|merge|tree|heap|counting> <n>
Imprime CSV: algoritmo,n,tiempo_s,memoria_MB
"""
import sys, time, random, resource

MAXVAL, SCALE = 1000.0, 100
K = int(MAXVAL * SCALE)

# ---------- 1. Bubble sort: O(n^2) ----------
def bubble_sort(a):
    n = len(a)
    for i in range(n - 1):
        swapped = False
        for j in range(n - 1 - i):
            if a[j] > a[j + 1]:
                a[j], a[j + 1] = a[j + 1], a[j]
                swapped = True
        if not swapped:
            break

# ---------- 2. Mergesort: O(n log n), memoria extra O(n) ----------
def merge_sort(a):
    n = len(a)
    if n < 2:
        return a
    mid = n // 2
    left, right = merge_sort(a[:mid]), merge_sort(a[mid:])
    out, i, j = [], 0, 0
    while i < len(left) and j < len(right):
        if left[i] <= right[j]:
            out.append(left[i]); i += 1
        else:
            out.append(right[j]); j += 1
    out.extend(left[i:]); out.extend(right[j:])
    return out

# ---------- 3. Tree sort (ABB): O(n log n) promedio ----------
def tree_sort(a):
    n = len(a)
    val, lft, rgt = a[:], [-1] * n, [-1] * n  # arbol en listas paralelas (indices)
    for i in range(1, n):
        c, x = 0, val[i]
        while True:
            if x < val[c]:
                if lft[c] == -1: lft[c] = i; break
                c = lft[c]
            else:
                if rgt[c] == -1: rgt[c] = i; break
                c = rgt[c]
    out, stack, cur = [], [], 0 if n else -1  # recorrido inorden iterativo
    while cur != -1 or stack:
        while cur != -1:
            stack.append(cur); cur = lft[cur]
        cur = stack.pop()
        out.append(val[cur])
        cur = rgt[cur]
    return out

# ---------- 4. Heapsort: O(n log n), in-place ----------
def _sift_down(a, i, n):
    while True:
        l = 2 * i + 1; r = l + 1; big = i
        if l < n and a[l] > a[big]: big = l
        if r < n and a[r] > a[big]: big = r
        if big == i: return
        a[i], a[big] = a[big], a[i]
        i = big

def heap_sort(a):
    n = len(a)
    for i in range(n // 2 - 1, -1, -1):
        _sift_down(a, i, n)
    for end in range(n - 1, 0, -1):
        a[0], a[end] = a[end], a[0]
        _sift_down(a, 0, end)

# ---------- 5. Counting sort: O(n + k) ----------
def counting_sort(a):
    cnt = [0] * K
    for x in a:
        cnt[int(x * SCALE + 0.5)] += 1
    out = []
    for k in range(K):
        if cnt[k]:
            out.extend([k / SCALE] * cnt[k])
    return out

def main():
    alg, n = sys.argv[1], int(sys.argv[2])
    random.seed(12345)
    a = [random.randrange(K) / SCALE for _ in range(n)]

    t0 = time.perf_counter()
    if alg == "bubble": bubble_sort(a)
    elif alg == "merge": a = merge_sort(a)
    elif alg == "tree": a = tree_sort(a)
    elif alg == "heap": heap_sort(a)
    elif alg == "counting": a = counting_sort(a)
    else: sys.exit("algoritmo desconocido")
    t = time.perf_counter() - t0

    mem = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss / 1024.0  # MB (pico)
    assert all(a[i - 1] <= a[i] for i in range(1, len(a))), "no quedo ordenado"
    print(f"{alg},{n},{t:.4f},{mem:.1f}")

if __name__ == "__main__":
    main()
