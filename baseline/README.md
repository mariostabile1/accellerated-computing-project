# baseline

Implementazione sequenziale *queue-based* della BFS usata come oracolo di correttezza e baseline single-thread.

## Compilazione ed esecuzione

```bash
make compile
./baseline-bfs <grafo.bin> <nodo_sorgente> [distanze_out.bin]
```

## Come sono state testate le sorgenti

Test su tutti i grafi convertiti con sorgente `0`:

```bash
for f in ../test-graphs/CSR/*.bin; do
  echo "=== $f ==="
  ./baseline-bfs "$f" 0
done
```

Su `cit-Patents` il nodo `0` raggiunge solo 1 nodo in versione `oriented`, perché il grafo è quasi aciclico con ID ordinati temporalmente (brevetti vecchi hanno ID bassi, brevetti nuovi hanno ID alti). Per trovare sorgenti più significative:

1. **Test su ID alti per `cit-Patents-oriented.bin`** (dalle citazioni dei brevetti più recenti si raggiunge la componente più grande):

```bash
for s in 3500000 3700000 3750000 3770000 3774000 3774760; do
  echo "--- sorgente $s ---"
  ./baseline-bfs ../test-graphs/CSR/cit-Patents-oriented.bin "$s"
done
```

2. **Ricerca dei nodi di grado massimo per `cit-Patents-transposed.bin`** (legge `row_ptr` del binario CSR per trovare i 5 brevetti più citati):

```bash
python3 -c '
import struct, numpy as np
with open("../test-graphs/CSR/cit-Patents-transposed.bin", "rb") as f:
    n, m = struct.unpack("<ii", f.read(8))
    rp = np.fromfile(f, dtype=np.int32, count=n+1)
deg = rp[1:] - rp[:-1]
for u in np.argsort(deg)[-5:][::-1]:
    print(f"node={u} deg={deg[u]}")
'
```

3. **Test della baseline sui 5 nodi trovati**:

```bash
for s in 2514765 2256202 2532356 2138653 2350701; do
  echo "--- sorgente $s ---"
  ./baseline-bfs ../test-graphs/CSR/cit-Patents-transposed.bin "$s"
done
```

Tra questi, `2256202` (grado `716`) ha raggiunto il maggior numero di nodi (`13373`, `max_distance = 17`).

## Sorgenti consigliate

| Grafo (`../test-graphs/CSR/`) | Sorgente | Nodi raggiunti | `max_distance` | Tempo baseline |
| :--- | :---: | :---: | :---: | :---: |
| `email-Enron.bin` | `0` | 33696 | 9 | 0.84 ms |
| `roadNet-CA.bin` | `0` | 1957027 | 554 | 39.09 ms |
| `web-Google-oriented.bin` | `0` | 600493 | 32 | 24.70 ms |
| `web-Google-transposed.bin` | `0` | 615720 | 28 | 20.38 ms |
| `com-orkut.bin` | `0` | 3072441 | 7 | 468.38 ms |
| `cit-Patents-oriented.bin` | `3774000` | 113245 | 21 | 6.64 ms |
| `cit-Patents-transposed.bin` | `2256202` | 13373 | 17 | 3.64 ms |
