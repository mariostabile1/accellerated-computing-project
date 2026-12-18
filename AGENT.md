# AGENT.md — Accelerated Computing Project (A.A. 2026/2027)

> **Riferimento Obbligatorio**: Prima di iniziare o modificare qualsiasi codice, leggere attentamente sia [GUIDELINES.md](./GUIDELINES.md) (specifiche tecniche, convenzioni C++17, API del corso, target hardware `node09` / NVIDIA A30 `sm_80`, raccomandazioni del docente e regole di consegna/presentazione) sia [CONVENTIONS.md](./CONVENTIONS.md) (regole di stile, commenti, naming, struttura del codice e conformità stretta al corso).  
> **Vincolo**: `GUIDELINES.md` è un documento di riferimento in sola lettura e **non deve mai essere modificato**.

---

## Struttura del Repository
- `baseline/` — Implementazione sequenziale BFS in C++ (`-std=c++17`)
- `openmp/` — Implementazione parallela CPU in C++ con OpenMP
- `cuda/` — Implementazioni CUDA naïve (push-based e pull-based) in C++ (`-x cu`, `sm_80`) e profiling iniziale
- `optimized-cuda/` — Kernel CUDA ottimizzati e tecniche avanzate in C++ (`-x cu`, `sm_80`)
- `GUIDELINES.md` — Specifiche tecniche, convenzioni del corso, raccomandazioni del docente e istruzioni finali (sola lettura)
- `CONVENTIONS.md` — Convenzioni di stile C++, commenti, naming, struttura del codice e conformità stretta al corso
- `README.md` — Istruzioni complete di compilazione ed esecuzione degli esperimenti

---

## Task Obbligatori

### 1. Sequential Baseline (`baseline/`)
- [ ] Implementare una **BFS sequenziale basata su coda (*queue-based*)** in C++ (`-std=c++17`).
- [ ] Restituire la distanza minima (in numero di archi) dal nodo sorgente a ogni nodo raggiungibile del grafo.
- [ ] Utilizzare questa implementazione come:
  - **oracolo di correttezza** per validare tutte le versioni parallele;
  - **baseline single-thread** per i confronti prestazionali;
  - **riferimento** per grafi piccoli e unit test.

### 2. Implementazione Multicore OpenMP (`openmp/`)
- [ ] Implementare una **BFS parallela su CPU con OpenMP**, processando in parallelo i nodi della frontiera corrente a ogni iterazione.
- [ ] Affrontare e documentare le tre sfide principali:
  1. Garantire che ogni nodo non visitato venga scoperto **una sola volta**.
  2. Costruire la frontiera per l'iterazione successiva **senza serializzare l'accesso a una coda globale** (evitando colli di bottiglia di scalabilità).
  3. Studiare l'impatto di **diverse policy di scheduling** per `parallel-for` sul bilanciamento del carico, soprattutto su grafi con gradi dei nodi altamente variabili.
- [ ] Ingegnerizzare l'implementazione affinché rappresenti una solida baseline parallela CPU per il confronto con la GPU.

### 3. Implementazioni CUDA Naïve (`cuda/`)
- [ ] **Push-based BFS (level-synchronous)**:
  - Assegnare **1 thread CUDA per nodo**.
  - Procedere livello per livello partendo dal livello `0` (che contiene solo la sorgente).
  - Ogni thread verifica se il proprio nodo è al livello corrente e, in caso affermativo, scorre la sua lista di adiacenza per raggiungere i vicini non visitati.
  - Effettuare profiling e analisi delle prestazioni per identificare i principali colli di bottiglia.
- [ ] **Pull-based BFS**:
  - Assegnare **1 thread CUDA a ciascun nodo non visitato** e verificare se è raggiungibile da almeno un nodo del livello corrente.
- [ ] Analizzare e identificare le **rappresentazioni del grafo** più adatte a ciascun approccio (push vs pull) e determinare sperimentalmente le condizioni in cui un approccio supera l'altro.

### 4. Ottimizzazioni dei Kernel CUDA (`optimized-cuda/`)
Implementare **il maggior numero possibile** delle seguenti ottimizzazioni (proponendone eventualmente anche altre oltre a quelle elencate):

- [ ] **a. Warp-centric processing**:
  - Assegnare un intero *warp* a ciascun nodo, permettendo ai thread del warp (*lanes*) di processare in parallelo la lista di adiacenza del nodo (push) oppure la lista degli *in-neighbors* (pull).
- [ ] **b. Frontier-based solutions**:
  - Progettare varianti che sfruttino esplicitamente la frontiera riducendo il numero di thread lanciati per evitare lavoro inutile.
  - Studiare diverse rappresentazioni della frontiera e ridurre la contesa causata dalle istruzioni atomiche usando **frontiere private in Shared Memory (SMEM)**.
- [ ] **c. Dynamic push–pull switching**:
  - Commutare dinamicamente tra approccio *push-based* e *pull-based* in base alla dimensione della frontiera corrente, al numero di nodi non visitati, ecc.
  - Analizzare sia i benefici prestazionali sia il costo aggiuntivo richiesto dall'implementazione.
- [ ] **d. Graph reordering**:
  - Investigare tecniche di pre-processing del grafo (es. riordinamento dei nodi in base al grado) per ridurre *warp divergence* e sbilanciamento del carico.
  - Determinare sperimentalmente **quanti attraversamenti BFS** (partendo da sorgenti diverse) sono necessari per **ammortizzare il costo** del pre-processing.
- [ ] **e. Edge-centric parallelization**:
  - Assegnare i thread CUDA agli **archi** invece che ai nodi, verificando per ogni arco se la sorgente appartiene alla frontiera corrente e la destinazione non è visitata.
  - Prototipare entrambe le varianti:
    - **Full-edge centric**: thread assegnati a tutti gli archi esistenti.
    - **Frontier edge-centric**: lavoro parallelo assegnato solo agli archi il cui nodo sorgente appartiene alla frontiera corrente.
  - Capire quale data layout è più appropriato per memorizzare il grafo e quali proprietà strutturali favoriscono l'approccio *edge-centric* rispetto a quello *node-centric*.
- [ ] **f. Mitigazione del Launching Overhead**:
  - Ridurre l'overhead di lanci multipli dei kernel *level-synchronous* (critico nei primi livelli, quando la frontiera è piccola) esplorando e valutando:
    - **Persistent kernel**: eseguire l'intera BFS in un unico lancio di kernel (es. tramite sincronizzazione *grid-wide* con **CUDA Cooperative Groups**), oppure un approccio ibrido (persistent kernel nei livelli iniziali, passaggio a level-synchronous quando la frontiera diventa abbastanza grande).
    - **CUDA Graphs con nodi condizionali `while`**: eseguire l'intera traversata BFS su GPU senza intervento della CPU tra un livello e il successivo.

### 5. Dataset, Strutture dei Grafi e Piattaforma Sperimentale
- [ ] Costruire un testbed sperimentale con **grafi dalle strutture deliberatamente diverse** (grafi reali di riferimento, ad es. dallo **Stanford Large Network Dataset Collection — SNAP**, o dataset proposti dallo studente) per mettere in luce i diversi regimi di funzionamento di ogni algoritmo/ottimizzazione.
- [ ] Eseguire **test preliminari in locale** tenendo conto dei limiti hardware della macchina di sviluppo:
  - **GPU locale**: NVIDIA GeForce RTX 3050 6GB Laptop GPU (Ampere, Compute Capability **8.6** / `sm_86`, **6144 MiB** VRAM, max SM clock 2100 MHz, driver 620.73.04).
  - **CPU locale**: Intel Core i7-12650H (10 core / 16 thread), `g++` 16.2.1.
  - **Toolchain CUDA locale**: `/opt/cuda/bin/nvcc` (CUDA 13.5), profiler `/usr/bin/nsys` e `/usr/bin/ncu`.
  - Mantenere la compilazione uniforme `--gpu-architecture=compute_80 --gpu-code=sm_80` (come in `GUIDELINES.md`, compatibile in esecuzione anche sulla RTX 3050 `sm_86` della stessa famiglia Ampere) e dimensionare i grafi dei test preliminari locali entro i 6 GiB di VRAM.
- [ ] Eseguire **tutti gli esperimenti ufficiali su `node09` del cluster SLURM** del corso (seguendo le modalità di esecuzione in `GUIDELINES.md`, con `compute_80` / `sm_80` sulla NVIDIA A30 da 24 GiB).
- [ ] Mantenere nel repository tutti gli script/file necessari per compilare ed eseguire gli eseguibili e documentare chiaramente nel `README.md` le istruzioni di build ed esecuzione degli esperimenti.

---

## Task Opzionali

Estendere un sottoinsieme delle tecniche e delle idee sviluppate per la BFS ad altri algoritmi di elaborazione su grafi:
- [ ] **Single-Source Shortest Paths (SSSP)**
- [ ] **Graph coloring**
- [ ] **PageRank**
- [ ] **Connected components**
