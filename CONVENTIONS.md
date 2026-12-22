# CONVENTIONS.md — Convenzioni di Scrittura del Codice

> **Regola d'Uso per Agenti AI e Sviluppatori**: Questo file definisce le convenzioni obbligatorie di stile, commenti, naming, organizzazione visiva e conformità stretta al corso per tutto il codice sorgente del repository.  
> Prima di scrivere o modificare qualsiasi file C++ o CUDA, leggere obbligatoriamente sia [GUIDELINES.md](./GUIDELINES.md) *(sola lettura, da non modificare mai)* sia questo documento.

---

## 1. Conformità Stretta al Corso (Strict Course-Only)

- **Solo tecniche e formati del corso**: utilizzare **esclusivamente** strutture dati, API e strategie presentate nelle slide del corso o richieste nella traccia [Project-AC-2026-2027.pdf](./Project-AC-2026-2027.pdf).
- **Formati ammessi per i grafi**:
  - **CSR** (*Compressed Sparse Row*): `row_ptr` e `column_idx` (e varianti simmetrizzate `--symmetrize` per grafi non orientati);
  - **CSR del grafo trasposto**: stessa struttura CSR costruita invertendo gli archi (es. `--transpose`) per l'accesso agli *in-neighbors* nel modello *pull-based* sui grafi orientati;
  - **COO in formato SoA** (*Structure of Arrays*): array separati per sorgenti e destinazioni, adatto alla parallelizzazione *full-edge centric*;
  - Opzionalmente **ELL**, **COO+ELL** o **JDS** (trattati nelle slide sui formati sparsi).
  - **Vietato introdurre il formato CSC** o qualsiasi altra struttura/libreria non coperta dal corso.
- **Linguaggio e compilazione**:
  - Tutto il software deve essere scritto in **C++17** (`-std=c++17`), con estensione `.cpp` anche per i sorgenti CUDA (compilati con `-x cu`).
  - Usare sempre il prefisso esplicito `std::` (non usare `using namespace std;`).
  - Compilare senza warning (`-Wall` su `g++`).
  - Mantenere il target CUDA uniforme `--gpu-architecture=compute_80 --gpu-code=sm_80` sia nei test preliminari locali (RTX 3050 `sm_86`, compatibile nella famiglia Ampere) sia su `node09` (NVIDIA A30 `sm_80`).

---

## 2. Regole sui Commenti (Obbligatorie)

Ogni file sorgente deve poter essere letto e compreso con immediatezza anche da chi non ha scritto il codice. Tutti i commenti devono rispettare **tutte** le quattro regole seguenti:

### 2.1 Commenti corti e frequenti (niente blocchi giganti)
- Commentare spesso i singoli passaggi con note brevi (1–6 righe al massimo).
- Evitare lunghi paragrafi introduttivi o spiegazioni pesanti da leggere.

**Corretto:**
```cpp
// apre il file in lettura binaria
std::FILE* input_file = std::fopen(input_path, "rb");
```

**Errato:**
```cpp
// Questa funzione si occupa dell'intero processo di apertura dello stream
// binario su disco tramite le API POSIX/C standard, gestendo la lettura riga
// per riga dei record separati da tabulazioni, la validazione dei caratteri
// e il salvataggio incrementale in memoria dinamica...
```

### 2.2 Iniziale sempre minuscola
- Ogni commento di testo deve iniziare **sempre con la lettera minuscola** (inclusi i titoli delle sezioni, le intestazioni in cima ai file e i commenti che iniziano con sigle o nomi di tipo).

**Corretto:**
```cpp
// il formato csr usa due soli array
// uso: ./snap-to-csr input.txt output.bin
// std::strcmp restituisce 0 quando le due stringhe sono identiche
```

**Errato:**
```cpp
// Il formato CSR usa due soli array
// Uso: ./snap-to-csr input.txt output.bin
// CSR costruito qui
```

### 2.3 Niente gergo ultra tecnico
- Usare un italiano semplice, diretto e pratico.
- Evitare notazioni matematiche asintotiche o termini specialistici oscuri (come `O(E)`, `invarianti di aliasing`, `RAII`, `UB`) nei commenti del codice.

**Corretto:**
```cpp
// scarta archi che tornano sullo stesso nodo
```

**Errato:**
```cpp
// rimuove i self-loop in-place in O(E) senza violare invarianti di aliasing
```

### 2.4 Giustificare le scelte sintattiche
- Sfruttare i commenti non solo per dire *cosa* fa una riga, ma anche *perché* è stata usata una determinata sintassi o struttura C++.

**Corretto:**
```cpp
// usa const & per leggere le opzioni senza copiarle in memoria
void apply_edge_direction_mode(std::vector<Edge>& edge_list, const ConversionOptions& options)

// usa nullptr invece di null perche in c++ indica in modo esplicito un puntatore vuoto
if (input_file == nullptr)

// usa static_cast per rendere esplicita e controllata la conversione tra tipi numerici
uint32_t source_node = static_cast<uint32_t>(parsed_source);
```

**Errato:**
```cpp
// controlla il file
if (input_file == nullptr)
```

---

## 3. Nomi di Variabili, Struct e Funzioni

- **Nomi autoesplicativi**: preferire identificatori chiari anche se leggermente più lunghi (`num_nodes`, `edge_list`, `input_file`, `write_position`, `last_written_neighbor`, `max_original_id`).
- **Evitare sigle criptiche**: non usare nomi di una lettera o abbreviazioni ambigue (`n`, `m`, `f`, `o`, `u`, `v`, `k`, `cur`, `sym`), salvo semplici contatori di ciclo molto brevi dove il contesto è immediato (`idx`).
- **Stile di naming**:
  - Variabili e funzioni in `snake_case` (es. `read_snap_edge_list`, `row_ptr`, `column_idx`).
  - `struct` e tipi definiti dall'utente in `PascalCase` (es. `Edge`, `ConversionOptions`, `CSRGraph`).
- **Preferire `struct` esplicite a `std::pair`**: usare piccole `struct` con nomi di campo parlanti (es. `Edge { source, target }`) al posto di `std::pair` con `.first` e `.second`.

---

## 4. Divisione Visiva delle Sezioni

- Suddividere ogni sorgente in **sezioni numerate** chiaramente distinguibili a colpo d'occhio tramite barre divisorie uniformi (ricordando sempre la lettera minuscola nel titolo):

```cpp
// -------------------------------------------------------------------------
// sezione 1: strutture dati di base e cronometro del corso
// -------------------------------------------------------------------------
```

- Estrarre le singole fasi logiche in funzioni dedicate (una per sezione) e mantenere `main()` lineare e compatto, così da mostrare subito la sequenza delle operazioni dall'inizio alla fine.

---

## 5. Memoria, I/O e Robustezza

- **Controllo errori sistematico**:
  - Su CPU/I/O verificare sempre l'apertura dei file (`== nullptr`) e il valore restituito da `std::fwrite` / `std::fread`.
  - Su GPU usare sempre `gpuAssert` / `gpuErrchk(...)`, `cudaPeekAtLastError()` e `cudaDeviceSynchronize()` come definito in [GUIDELINES.md](./GUIDELINES.md).
- **Gestione memoria attenta**:
  - Usare `reserve()` prima di riempire vettori grandi di dimensione nota per evitare riallocazioni ripetute.
  - Liberare subito i buffer temporanei pesanti non più necessari (`clear()` seguito da `shrink_to_fit()`), rispettando il limite di **6 GiB di VRAM** nei test preliminari locali.
  - Preferire elaborazioni sul posto quando evitano di duplicare interi array di archi.
- **Misurazione tempi**:
  - Usare `current_time_nsecs()` (`clock_gettime(CLOCK_REALTIME, ...)`) per i tempi su host ed end-to-end, e CUDA Events / `nsys` per i kernel GPU.
