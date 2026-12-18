# GUIDELINES.md — Linee Guida del Progetto (Sola Lettura)

> **REGOLA DI IMMUTABILITÀ**: Questo file contiene le linee guida ufficiali del progetto e le convenzioni tecniche del corso. **Deve essere utilizzato esclusivamente come riferimento e non deve MAI essere modificato.**

---

## 1. Contesto del Progetto
- **Titolo**: Parallel Graph Traversal on GPU
- **Corso**: Accelerated Computing — Laurea Magistrale in Computer Science, Università di Pisa (A.A. 2026/2027)
- **Docente**: Prof. Gabriele Mencagli
- **Obiettivo**: Implementare, ottimizzare e analizzare sperimentalmente algoritmi di graph analytics su sistemi eterogenei (CPU multicore e GPU NVIDIA), con focus principale su **Breadth-First Search (BFS)** per grafi non pesati (calcolo della distanza minima, in numero di archi, da un nodo sorgente a tutti i nodi raggiungibili).
- **Fattori critici di performance da affrontare**: accessi irregolari in memoria, variabilità dei gradi dei nodi, load imbalance, branch/warp divergence, contesa sulle operazioni atomiche e kernel launch overhead.

---

## 2. Specifiche Tecniche e Convenzioni del Corso (Compliance C++ / Slide / Codice Prof.)

Tutto il software deve essere scritto in **C++ (`-std=c++17`)** seguendo fedelmente lo stile, le API, i flag di compilazione e i pattern mostrati nelle lezioni e negli esempi del docente:

- **Convenzioni file e Build (`Makefile`)**:
  - **CPU / OpenMP**: file `.cpp` compilati con `g++ -std=c++17 -g -O3 -fopenmp -Wall ... -pthread` (`<omp.h>`).
  - **CUDA**: file `.cpp` (o sorgenti CUDA C++) compilati con `nvcc -std=c++17 -x cu -w -O3 --gpu-architecture=compute_80 --gpu-code=sm_80` (aggiungere `-lineinfo` durante il profiling).
  - Il target `--gpu-architecture=compute_80 --gpu-code=sm_80` corrisponde alla GPU **NVIDIA A30 (Ampere, CC 8.0)** presente su `node09` (evitare istruzioni specifiche esclusivamente di CC 9.0/12.x come DSMEM nei kernel destinati a `node09`).
- **Piattaforma Hardware Target (`node09` su SLURM)**:
  - **CPU**: 2x AMD EPYC 7301 (32 core fisici totali / 64 SMT @ 2.2 GHz, architettura NUMA, 256 GiB DDR4 RAM).
  - **GPU**: NVIDIA A30 (56 SM, 24 GiB HBM2, Compute Capability 8.0).
  - **Esecuzione via SLURM** (dopo login su `spmcluster.unipi.it`):
    - Compilazione/debug condiviso: `srun -p gpu-shared <cmd>`
    - Benchmark e analisi prestazionale dedicata: `srun -p gpu-excl <cmd>`
- **Idiomi e API dal codice del corso**:
  - **Error checking CUDA**: utilizzare `gpuAssert` + macro `gpuErrchk(...)`, con `cudaPeekAtLastError()` e `cudaDeviceSynchronize()` dopo il lancio dei kernel.
  - **Misurazione tempi e Profiling**: `current_time_nsecs()` (`clock_gettime(CLOCK_REALTIME, ...)`) per tempi end-to-end/host, **CUDA Events** (`cudaEventRecord` / `cudaEventElapsedTime`) per tempi su GPU, e **NVIDIA Nsight Systems** (`nsys profile --stats=true ...`) per analisi di colli di bottiglia, trasferimenti e launch overhead.
  - **Analisi Occupancy**: uso di `cudaGetDeviceProperties` e `cudaOccupancyMaxActiveBlocksPerMultiprocessor` per dimensionamento blocchi e calcolo occupancy teorica/effettiva.
  - **Gestione Memoria**: `cudaMalloc`/`cudaMemcpy`, **Pinned Memory** (`cudaMallocHost` / `cudaHostAlloc`) per trasferimenti asincroni su stream, **Unified Memory** ove utile, e **Shared Memory (SMEM)** statica o dinamica (`extern __shared__`).
  - **Cooperative Groups (`<cooperative_groups.h>`, `namespace cg = cooperative_groups;`)**:
    - `cg::thread_block` e `cg::tiled_partition<TILE_SIZE>` con primitive warp/tile (`shfl_down`, ballot/sync) per elaborazione *warp-centric*;
    - `cg::grid_group` (`cg::this_grid()`, `grid.sync()`) + `cudaLaunchCooperativeKernel` (previa verifica `prop.cooperativeLaunch` e calcolo griglia massima via `cudaOccupancyMaxActiveBlocksPerMultiprocessor`) per i *persistent kernel*.
  - **CUDA Graphs**: costruzione tramite Stream Capture (`cudaStreamBeginCapture` / `cudaStreamEndCapture`) o Graph API nativa (`cudaGraphCreate`, `cudaGraphAddNode`, `cudaGraphInstantiate`, `cudaGraphLaunch`), estesa con nodi condizionali `while` per eseguire l'intera BFS senza intervento CPU tra i livelli.
  - **OpenMP**: costrutti `#pragma omp parallel`, `#pragma omp parallel for` (testando `schedule(static)`, `schedule(dynamic, ...)`, `schedule(guided)`), `#pragma omp single`, `#pragma omp critical` / atomiche e buffer privati per thread per costruire la frontiera senza serializzare su coda globale.

---

## 3. Raccomandazioni del Professore

- **Uso consapevole di AI/LLM e padronanza del codice**: lo sviluppo deve essere svolto in autonomia (con l'ausilio legittimo di strumenti AI/LLM), ma è indispensabile saper **commentare, spiegare e giustificare ogni singola parte del codice** presente nel repository e tutte le scelte implementative effettuate.
- **Interazione obbligatoria e continua con il docente**: comunicare regolarmente con il Prof. Mencagli (almeno via email, con una frequenza proporzionata all'avanzamento del lavoro) per:
  - verificare che il progetto stia procedendo nella direzione corretta;
  - controllare che la qualità del codice sia adeguata all'esame;
  - effettuare un **pre-screening** dei risultati sperimentali e della relativa analisi.
- **Rigore sperimentale**: eseguire tutte le campagne sperimentali finali su `node09` del cluster SLURM, confrontando sistematicamente baseline sequenziale, OpenMP, CUDA naïve e tutte le varianti CUDA ottimizzate su grafi eterogenei.

---

## 4. Istruzioni Finali di Consegna e Presentazione del Progetto

1. **Repository GitHub**:
   - Condividere il repository GitHub con il Prof. Mencagli.
   - Assicurarsi che contenga tutto il software sviluppato, tutto il necessario per compilare ed eseguire gli eseguibili e un `README.md` chiaro con le istruzioni di build ed esecuzione degli esperimenti.
2. **Approvazione pre-esame**:
   - Iscriversi a un appello sul portale d'esame UniPI **solo dopo aver ricevuto conferma esplicita dal professore** che il progetto è pronto per essere valutato.
3. **Presentazione d'esame (45 minuti)**:
   - Preparare una **presentazione di 45 minuti** da esporre durante una sessione d'esame ufficiale dedicata esclusivamente al progetto.
   - La presentazione deve fornire:
     - una descrizione dettagliata dell'architettura software e delle ottimizzazioni implementate;
     - un'analisi sperimentale approfondita che valuti e confronti le prestazioni delle diverse implementazioni.
4. **Criteri di valutazione**:
   - Qualità del software e delle ottimizzazioni implementate;
   - Qualità della presentazione (**fattore molto importante**);
   - Profondità dell'analisi sperimentale.
