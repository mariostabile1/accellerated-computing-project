#include <iostream>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <cstddef>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <time.h>

// -------------------------------------------------------------------------
// sezione 1 - struttura del grafo e caricamento del binario
// -------------------------------------------------------------------------

// struct che raccoglie i dati del grafo in formato csr
struct CSRGraph
{   
    std::int32_t num_nodes = 0; // numero di nodi 
    std::int32_t num_edges = 0; // numero di archi

    // definisco i vettori che conterranno nodi e archi
    std::vector<std::int32_t> row_ptr; // num_nodes + 1 e indica dove iniziano i vicini di ogni nodo
    std::vector<std::int32_t> columns_idx; // contiene tutti i vicini messi uno dopo l'altro
};

// & passa graph per riferimento senza copiarlo
// char*, puntatore che punta al path del grafo
bool load_csr_binary_file(const char* graph_path, CSRGraph& graph) {
    // il file viene aperto in lettura binaria "rb"
    std::FILE* input_file = std::fopen(graph_path, "rb");

    // se il file punta a un puntatore nullo, manda un errore
    if (input_file == nullptr) {
        // perror restituisce il testo dell'errore seguito dall'errore reale dall'OS
        std::perror("errore di apertura del file binario");
        return false;
    }

    bool header_ok = true;
    // std::fread legge un chunk generico da una stream di dati, in questo caso leggiamo i primi 2 interi
    // del file, cioè il numero di nodi e di archi e verifica se l'header del file è ok
    header_ok = header_ok && (std::fread(&graph.num_nodes, sizeof(std::int32_t), 1, input_file) == 1);
    header_ok = header_ok && (std::fread(&graph.num_edges, sizeof(std::int32_t), 1, input_file) == 1);

    if (header_ok == false) {
        // cerr è un errore generico che stampa solo il testo che gli si è passato
        std::cerr << "errore: impossibile leggere l'header del file " << graph_path << "\n";
        // se fallisce a leggere chiude la stream di dati
        std::fclose(input_file);
        return false;
    }

    // controllo che i numeri letti non siano negativi, altrimenti errore
    if (graph.num_nodes < 0 || graph.num_edges < 0) {
        std::cerr << "errore: valori negativi nell'header del file " << graph_path << "\n";
        std::fclose(input_file);
        return false;
    }

    // faccio il resize dello spazio dei vettori che conterranno nodi e archi, per adattarli al numero di nodi e archi
    // .resize si aspetta un std::size_t (uint64) quindi faccio il cast per evitare warning
    graph.row_ptr.resize(static_cast<std::size_t>(graph.num_nodes) + 1);
    graph.columns_idx.resize(static_cast<std::size_t>(graph.num_edges));

    bool arrays_ok = true;

    // legge l'intero array row_ptr dal binario e verifica se la lettura è andata a buon fine
    // graph.row_ptr.data() l'indirizzo di memoria su cui scrivere i dati
    // sizeof(std::int32_t) grandezza di un singolo elemento da leggere
    // graph.row_ptr.size() numero di elementi da leggere (num_nodes + 1)
    // input_file nome del file aperto in lettura
    // confronta il numero di elementi letti con quelli che si aspetta, true se uguali, false se no
    arrays_ok = arrays_ok && (std::fread(graph.row_ptr.data(), sizeof(std::int32_t), graph.row_ptr.size(), input_file) == graph.row_ptr.size());

    if (graph.columns_idx.size() > 0) {
        arrays_ok = arrays_ok && (std::fread(graph.columns_idx.data(), sizeof(std::int32_t), graph.columns_idx.size(), input_file) == graph.columns_idx.size());
    }

    std::fclose(input_file);

    if (arrays_ok == false) {
        std::cerr << "errore: lettura incompleta degli array da: " << graph_path << "\n";
        return false;
    }

    return true;
}

// -------------------------------------------------------------------------
// sezione 2 - lettura argomenti da riga di comando
// -------------------------------------------------------------------------

// struct che raccoglie i parametri da terminale
struct ProgramOptions {
    const char* graph_path = nullptr;
    const char* output_distances_path = nullptr;
    std::int32_t source_node = 0;
};

bool parse_arguments(int argc, char** argv, ProgramOptions& options) {
    
    // grafo e nodo sorgente come parametri obbligatori + il file do output opzionale
    if (argc < 3 || argc > 4) {
        std::cerr << "uso: " << argv[0] << " <grafo.bin> <nodo_sorgente> [distanze_out.bin]\n";
        return false;
    }

    // salva il valore del primo parametro nello struct delle opzioni (argv[0] è il nome del programma) che in questo caso
    // è il path del file binario del grafo
    // quindi salva il parametro che indica il grafo su cui si dovrà lavorare
    options.graph_path = argv[1];

    errno = 0;
    char* end_after_source = nullptr; // variabile che conterrà l'indirizzo dove std::strtol si ferma

    // std::strtol legge carattere per carattere in base 10, si ferma quando il caratttere letto non è una cifra e salva l'indirizzo dove si è fermato
    // dentro end_after_source
    // quindi converte il secondo parametro (il nodo sorgente) da stringa a valore numerico
    // in ordine: <la stringa da convertire>, <il puntatore che indica dove finisce la conversione>, <la base della stringa da convertire>
    long parsed_source = std::strtol(argv[2], &end_after_source, 10);

    // controlla se: <controlla se sia stato inserito qualcosa> || <controlla se la stringa si conclude dopo lo spazio> || <controlla se il numero è troppo grande
    // per il tipo long> || <verifica che il valore non sia negativo> || <controlla se il numero è più grande di un int32>
    // l'ultimo controllo è per evitare che in generale sia inserito un numero più grande di un int32 quando verrà svolto il cast da long a int32
    if (end_after_source == argv[2] || *end_after_source != '\0' || errno == ERANGE || parsed_source < 0 || parsed_source > INT32_MAX) {
        std::cerr << "errore: nodo sorgente non valido (" << argv[2] << ")\n";
        return false;
    }

    // fa il cast a int32 e salva il valore nello struct options
    options.source_node = static_cast<std::int32_t>(parsed_source);

    // nel caso si inserisse anche il file do output, viene registrato
    if (argc == 4) {
        options.output_distances_path = argv[3];
    }
    
    return true;
}

// -------------------------------------------------------------------------
// sezione 3 - queue based BFS
// -------------------------------------------------------------------------

std::vector<std::int32_t> run_bfs_sequential(const CSRGraph& graph, std::int32_t source_node) {
    std::size_t node_count = static_cast<std::size_t>(graph.num_nodes);

    // crea un vettore grande equanto il numero di nodi riempito tutto con -1 chiamato distances
    std::vector<std::int32_t> distances(node_count, -1);  

    // se il nodo sorgente è fuori dal range di distances esce resttituendo tutti -1
    if (source_node < 0 || source_node >= graph.num_nodes) {
        return distances;
    }

    // definisco un vettore lungo quanto il numero di nodi che fungerà da coda della bfs
    std::vector<std::int32_t> bfs_queue(node_count);
    std::size_t queue_head = 0; // indica di esce per primo dalla coda
    std::size_t queue_tail = 0; // indica chi entra nella coda

    // assegna 0 al valore di distances nella posizione con indice il nodo di partenza
    // quindi assegna al nodo sorgente distanza 0
    distances[static_cast<std::size_t>(source_node)] = 0;
    // incrementa l'indice di queue_tail indicando che il nodo sorgente è stato aggiunto alla coda
    bfs_queue[queue_tail++] = source_node;

    // ripete in loop fino a che la coda non è vuota
    while (queue_head < queue_tail) {
        // assegna il nodo uscente dalla coda come nodo corrente
        std::int32_t current_node = bfs_queue[queue_head++];
        // incrementa la distanza del nodo corrente di 1, perchè ogni passo lungo un arco aggiunge 1 di distanza
        std::int32_t next_distance = distances[static_cast<std::size_t>(current_node)] + 1;

        // legge dal grafo dove iniziano e dove finiscono i vicini di current node
        std::int32_t row_start = graph.row_ptr[static_cast<std::size_t>(current_node)];
        std::int32_t row_end = graph.row_ptr[static_cast<std::size_t>(current_node) + 1];

        // scorre tutti i vicini di current node
        for (std::int32_t edge_idx = row_start; edge_idx < row_end; edge_idx++) {
            // legge l'id del vicino corrente
            std::int32_t neighbour_node = graph.columns_idx[static_cast<std::size_t>(edge_idx)];
            // cast da neighbour_node int32 a neighbour size_t
            std::size_t neighbour_pos = static_cast<std::size_t>(neighbour_node);

            // se il nodo attuale non è stato scoperto (quindi nel vettore delle distanze il valore in quella posizione è -1)   
            if (distances[neighbour_pos] == -1) {
                // salva la distanza del nodo scoperto
                distances[neighbour_pos] = next_distance;
                // aggiunge il nodo scoperto alla fine della coda   
                bfs_queue[queue_tail++] = neighbour_node;
            }
        }
    }

    return distances;
}

// -------------------------------------------------------------------------
// sezione 4 - cronometro e salvataggio delle istanze
// -------------------------------------------------------------------------

// timer preso direttamente dagli esempi del corso
inline std::uint64_t current_time_nsecs() {
    struct timespec timestamp;
    clock_gettime(CLOCK_REALTIME, &timestamp);
    return static_cast<std::uint64_t>(timestamp.tv_sec) * 1000000000ULL + static_cast<std::uint64_t>(timestamp.tv_nsec);
}


bool save_distances_binary_file(const char* output_path, const std::vector<std::int32_t>& distances) {
    // apre o crea il file nel percorso di output_path (scrittura binaria "wb")
    std::FILE* output_file = std::fopen(output_path, "wb");

    // verifica se fopen fallisce, se si manda un errore
    if (output_file == nullptr) {
        std::perror("errore di apertura file delle distanze");
        return false;
    }

    // legge il numero di distance (quindi il numero di nodi) e fa il cast a int32_t (perchè distances esce come size_t)
    std::int32_t num_node = static_cast<std::int32_t>(distances.size());
    bool write_ok = true; // flag di scrittura andata a buon fine
    
    // scrive in testa al file il numero totale di nodi (1 elemento da 4 byte) e verifica che solo 1 elemento sia stato scritto
    // &num_node <- dato da scrivere passato come riferimento
    // sizeoff(...) <- dimensione di un elemento
    // 1 <- numero di elementi da scrivere
    // outuput_file <- file di destinazione
    write_ok = write_ok && (std::fwrite(&num_node, sizeof(std::int32_t), 1, output_file) == 1);

    // verifica che ci siano più di 0 nodi
    if (num_node > 0) {
        // scrive in un colpo solo tutti i nodi e verifica che siano stati tutti scritti
        write_ok = write_ok && (std::fwrite(distances.data(), sizeof(std::int32_t), distances.size(), output_file) == distances.size());
    }

    // chiude il file e salva sul disco
    std::fclose(output_file);

    // se almeno una scrittura è fallita stampa un errore
    if (write_ok == false) {
        std::cerr << "errore: scrittura incompleta delle distanze su " << output_path << "\n";
        return false;
    }

    return true;
}

// -------------------------------------------------------------------------
// sezione 5 - main
// -------------------------------------------------------------------------

int main(int argc, char** argv) {
    ProgramOptions options;
    // chiama la funzione che fa il parsing degli argomenti dell'eseguibile
    if (parse_arguments(argc, argv, options) == false) {
        return 1;
    }

    CSRGraph graph;
    // chiama la funzione che carica il grafo
    if (load_csr_binary_file(options.graph_path, graph) == false) {
        return 1;
    }

    // controlla che il valore del nodo sorgente non sia fuori dal range dei nodi nel grafo
    if (options.source_node >= graph.num_nodes) {
        std::cerr << "errore: nodo sorgente" << options.source_node << "fuori intervallo (num_node = " << graph.num_nodes << ")\n";
        return 1;
    }

    // misurazione del tempo di attraversamento del grafo
    std::uint64_t start_time_ns = current_time_nsecs();
    std::vector<std::int32_t> distances = run_bfs_sequential(graph, options.source_node);
    std::uint64_t end_time_ns = current_time_nsecs();

    // conversione in millisecondi
    double elapsed_ms = static_cast<double>(end_time_ns - start_time_ns) / 1000000.0;

    std::int32_t reachable_nodes = 0;
    std::int32_t max_distance = 0;

    // calcola il numero di nodi raggiunti e la distanza massima nel grafo
    for (std::int32_t dist : distances) { // prende ogni elemento di distances e lo copia nella variabile dist
        if (dist >= 0) { // è vera solo se il numero di nodi visitati dalla bfs e > di 0
            reachable_nodes++; // incrementa il counter per ogni nodo aggiunto
            if (dist > max_distance) { // verifica se la distanza massima supera o no quella corrente
                max_distance = dist; // se si aggiorna la distanza massima
            }
        }
    }

    // nel caso di inserisca il terzo parametro, chiama la funzione che salva il file di output delle distanze
    if (options.output_distances_path != nullptr) {
        if (save_distances_binary_file(options.output_distances_path, distances) == false) {
            return 1;
        }
    }
    
    std::cout << "nodi = " << graph.num_nodes << "\n"
        << "archi = " << graph.num_edges << "\n"
        << "sorgente = " << options.source_node << "\n"
        << "nodi raggiunti = " << reachable_nodes << "\n"
        << "max_distance = " << max_distance << "\n"
        << "tempo = " << elapsed_ms << "ms\n";
    
    return 0;
}