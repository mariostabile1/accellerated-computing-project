// uso: ./snap-to-csr input.txt output.bin [--symmetrize | --transpose]
// formato binario salvato: num_nodes (4 byte), num_edges (4 byte), row_ptr (num_nodes + 1 interi), column_idx (num_edges interi)
// usa interi a 32 bit con segno per restare allineato agli array csr delle slide del corso

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <utility>
#include <vector>
#include <time.h>

// -------------------------------------------------------------------------
// sezione 1: strutture dati di base e cronometro del corso
// -------------------------------------------------------------------------

// struct semplice al posto di std::pair per leggere subito source e target al posto di first e second
struct Edge {
    uint32_t source;
    uint32_t target;
};

// raccoglie tutte le opzioni da riga di comando in un solo oggetto da passare alle funzioni
struct ConversionOptions {
    const char* input_path = nullptr;
    const char* output_path = nullptr;
    bool symmetrize_edges = false;
    bool transpose_edges = false;
};

// funzione di tempo usata negli esempi del corso, inline per evitare chiamate ripetute pesanti
inline uint64_t current_time_nsecs() {
    struct timespec timestamp;
    clock_gettime(CLOCK_REALTIME, &timestamp);
    return static_cast<uint64_t>(timestamp.tv_sec) * 1000000000ULL + static_cast<uint64_t>(timestamp.tv_nsec);
}

// -------------------------------------------------------------------------
// sezione 2: lettura argomenti da riga di comando
// -------------------------------------------------------------------------

// passa options per riferimento (&) cosi la funzione aggiorna direttamente la struct del main senza copiarla
bool parse_arguments(int argc, char** argv, ConversionOptions& options) {
    if (argc < 3 || argc > 4) {
        std::cerr << "uso: " << argv[0] << " <input.txt> <output.bin> [--symmetrize | --transpose]\n";
        return false;
    }

    options.input_path = argv[1];
    options.output_path = argv[2];

    if (argc == 4) {
        // std::strcmp restituisce 0 quando le due stringhe sono identiche
        if (std::strcmp(argv[3], "--symmetrize") == 0) {
            options.symmetrize_edges = true;
        } else if (std::strcmp(argv[3], "--transpose") == 0) {
            options.transpose_edges = true;
        } else {
            std::cerr << "opzione non riconosciuta: " << argv[3] << "\n";
            std::cerr << "opzioni ammesse: --symmetrize oppure --transpose\n";
            return false;
        }
    }

    return true;
}

// -------------------------------------------------------------------------
// sezione 3: lettura degli archi dal file testuale snap
// -------------------------------------------------------------------------

// usa const char* per il percorso cosi non si modifica la stringa e si evitano copie inutili
bool read_snap_edge_list(const char* input_path, std::vector<Edge>& edge_list, uint32_t& max_original_id) {
    // apre in modalita binaria ("rb") per evitare conversioni di fine riga e leggere piu veloce
    std::FILE* input_file = std::fopen(input_path, "rb");
    // usa nullptr invece di null perche in c++ indica in modo esplicito un puntatore vuoto
    if (input_file == nullptr) {
        std::perror("errore apertura file di input");
        return false;
    }

    char line_buffer[1024]; // buffer che conterrà la riga letta dal file
    max_original_id = 0;

    // legge una riga per volta con fgets perche su file enormi e molto piu veloce degli stream c++
    while (std::fgets(line_buffer, sizeof(line_buffer), input_file) != nullptr) {
        // controlla se la riga letta e stata tagliata prima del carattere di a capo
        bool line_was_truncated = (std::strchr(line_buffer, '\n') == nullptr);

        char* cursor = line_buffer;
        // salta eventuali spazi o tabulazioni all'inizio della riga
        while (*cursor == ' ' || *cursor == '\t') {
            ++cursor;
        }

        // ignora righe vuote e righe di commento che nei file snap iniziano con #
        if (*cursor == '#' || *cursor == '\n' || *cursor == '\r' || *cursor == '\0') {
            if (line_was_truncated) {
                int extra_char = 0;
                // svuota la parte restante della riga lunga per non leggerla come riga nuova al giro dopo
                while ((extra_char = std::fgetc(input_file)) != '\n' && extra_char != EOF) {
                }
            }
            continue;
        }

        // rifiuta righe che non partono con una cifra (evita segni negativi o testo spurio)
        if (*cursor < '0' || *cursor > '9') {
            continue;
        }

        // usa strtoul al posto di sscanf perche legge i numeri molto piu velocemente
        errno = 0;
        char* end_after_source = nullptr;
        unsigned long parsed_source = std::strtoul(cursor, &end_after_source, 10);
        if (end_after_source == cursor || errno == ERANGE || parsed_source > UINT32_MAX) {
            continue;
        }

        // sposta il cursore dopo eventuali spazi tra il primo e il secondo numero
        char* target_start = end_after_source;
        while (*target_start == ' ' || *target_start == '\t') {
            ++target_start;
        }
        if (*target_start < '0' || *target_start > '9') {
            continue;
        }

        errno = 0;
        char* end_after_target = nullptr;
        unsigned long parsed_target = std::strtoul(target_start, &end_after_target, 10);
        if (end_after_target == target_start || errno == ERANGE || parsed_target > UINT32_MAX) {
            continue;
        }

        // static_cast rende esplicita e controllata la conversione da unsigned long a uint32_t
        uint32_t source_node = static_cast<uint32_t>(parsed_source);
        uint32_t target_node = static_cast<uint32_t>(parsed_target);

        edge_list.push_back(Edge{source_node, target_node});
        max_original_id = std::max(max_original_id, std::max(source_node, target_node));
    }

    std::fclose(input_file);
    return true;
}

// -------------------------------------------------------------------------
// sezione 4: compattazione degli id dei nodi da 0 a num_nodes - 1
// -------------------------------------------------------------------------

// restituisce il numero di nodi compattati, oppure -1 in caso di superamento limite a 32 bit
int32_t remap_node_ids_to_contiguous(std::vector<Edge>& edge_list, uint32_t max_original_id) {
    if (edge_list.empty()) {
        return 0;
    }

    // soglia di 50 milioni di celle (circa 200 mb con int32_t) per scegliere la tabella diretta
    constexpr uint32_t max_direct_table_id = 50000000U;
    int32_t num_nodes = 0;

    if (max_original_id <= max_direct_table_id) {
        // usa std::size_t per sommare 1 senza rischiare overflow su numeri grandi
        std::size_t table_size = static_cast<std::size_t>(max_original_id) + 1;
        // usa int32_t invece di int64_t per occupare meta memoria nella tabella di traduzione
        std::vector<int32_t> old_to_new_id(table_size, -1);

        // segna con 0 tutti gli id che compaiono almeno una volta negli archi
        for (const Edge& edge : edge_list) {
            old_to_new_id[edge.source] = 0;
            old_to_new_id[edge.target] = 0;
        }

        // assegna i nuovi id progressivi mantenendo lo stesso ordine degli id originali
        for (int32_t& mapped_id : old_to_new_id) {
            if (mapped_id == 0) {
                if (num_nodes == INT32_MAX) {
                    std::cerr << "errore: numero di nodi oltre il limite di int32_t\n";
                    return -1;
                }
                mapped_id = num_nodes++;
            }
        }

        // sostituisce ogni vecchio id dentro la lista degli archi con il nuovo id compatto
        for (Edge& edge : edge_list) {
            edge.source = static_cast<uint32_t>(old_to_new_id[edge.source]);
            edge.target = static_cast<uint32_t>(old_to_new_id[edge.target]);
        }
        // all'uscita da questo blocco old_to_new_id viene distrutto e libera subito la memoria
    } else {
        // ramo di riserva per id molto sparsi: evita di allocare gigabyte di celle vuote
        std::vector<uint32_t> unique_ids;
        // reserve prealloca lo spazio in una volta sola evitando continue copie durante push_back
        unique_ids.reserve(edge_list.size() * 2);

        for (const Edge& edge : edge_list) {
            unique_ids.push_back(edge.source);
            unique_ids.push_back(edge.target);
        }

        std::sort(unique_ids.begin(), unique_ids.end());
        // std::unique sposta i duplicati in fondo e erase li elimina dal vettore
        unique_ids.erase(std::unique(unique_ids.begin(), unique_ids.end()), unique_ids.end());

        if (unique_ids.size() > static_cast<std::size_t>(INT32_MAX)) {
            std::cerr << "errore: numero di nodi oltre il limite di int32_t\n";
            return -1;
        }
        num_nodes = static_cast<int32_t>(unique_ids.size());

        // cerca la posizione di ciascun id originale nel vettore ordinato tramite ricerca binaria
        for (Edge& edge : edge_list) {
            auto source_pos = std::lower_bound(unique_ids.begin(), unique_ids.end(), edge.source);
            auto target_pos = std::lower_bound(unique_ids.begin(), unique_ids.end(), edge.target);
            edge.source = static_cast<uint32_t>(source_pos - unique_ids.begin());
            edge.target = static_cast<uint32_t>(target_pos - unique_ids.begin());
        }
        // anche unique_ids viene liberato automaticamente alla chiusura di questo blocco
    }

    return num_nodes;
}

// -------------------------------------------------------------------------
// sezione 5: gestione direzione degli archi
// -------------------------------------------------------------------------

// usa const ConversionOptions& per leggere le opzioni senza fare copie
void apply_edge_direction_mode(std::vector<Edge>& edge_list, const ConversionOptions& options) {
    if (options.transpose_edges) {
        // per il grafo trasposto inverte ogni arco sul posto senza allocare memoria extra
        for (Edge& edge : edge_list) {
            std::swap(edge.source, edge.target);
        }
    } else if (options.symmetrize_edges) {
        std::size_t original_edge_count = edge_list.size();
        // prealloca lo spazio esatto per il doppio degli archi evitando riallocazioni nel ciclo
        edge_list.reserve(original_edge_count * 2);

        // per ogni arco (source, target) aggiunge l'arco opposto (target, source)
        for (std::size_t idx = 0; idx < original_edge_count; ++idx) {
            edge_list.push_back(Edge{edge_list[idx].target, edge_list[idx].source});
        }
    }
}

// -------------------------------------------------------------------------
// sezione 6: costruzione degli array csr grezzi
// -------------------------------------------------------------------------

bool build_raw_csr_arrays(int32_t num_nodes, const std::vector<Edge>& edge_list, std::vector<int32_t>& row_ptr, std::vector<int32_t>& column_idx) {
    if (edge_list.size() > static_cast<std::size_t>(INT32_MAX)) {
        std::cerr << "errore: numero di archi grezzi oltre il limite di int32_t\n";
        return false;
    }

    // passo 1: conta quanti archi escono da ogni nodo salvando il conto nella cella successiva
    row_ptr.assign(static_cast<std::size_t>(num_nodes) + 1, 0);
    for (const Edge& edge : edge_list) {
        row_ptr[static_cast<std::size_t>(edge.source) + 1]++;
    }

    // passo 2: trasforma i conteggi in posizioni di partenza tramite somma progressiva
    for (int32_t node_id = 0; node_id < num_nodes; ++node_id) {
        row_ptr[node_id + 1] += row_ptr[node_id];
    }

    // passo 3: copia gli inizi riga in cursori mobili per inserire i vicini al posto giusto
    column_idx.resize(edge_list.size());
    std::vector<int32_t> write_cursors(row_ptr.begin(), row_ptr.begin() + num_nodes);

    for (const Edge& edge : edge_list) {
        int32_t insert_pos = write_cursors[edge.source]++;
        column_idx[insert_pos] = static_cast<int32_t>(edge.target);
    }

    return true;
}

// -------------------------------------------------------------------------
// sezione 7: ordinamento vicini, rimozione duplicati e self-loop sul posto
// -------------------------------------------------------------------------

void sort_and_clean_csr_in_place(int32_t num_nodes, std::vector<int32_t>& row_ptr, std::vector<int32_t>& column_idx) {
    // lavora direttamente dentro column_idx per non creare un secondo array di vicini in ram
    int32_t write_position = 0;
    int32_t original_row_start = 0;

    for (int32_t node_id = 0; node_id < num_nodes; ++node_id) {
        // salva la fine originale della riga prima di aggiornare row_ptr[node_id]
        int32_t original_row_end = row_ptr[node_id + 1];
        row_ptr[node_id] = write_position;

        // ordina i vicini del nodo corrente cosi eventuali duplicati finiscono adiacenti
        std::sort(column_idx.begin() + original_row_start, column_idx.begin() + original_row_end);

        // memorizza l'ultimo vicino tenuto in una variabile separata per evitare confronti su celle gia riscritte
        int32_t last_written_neighbor = -1;

        for (int32_t idx = original_row_start; idx < original_row_end; ++idx) {
            int32_t neighbor_id = column_idx[idx];

            // scarta archi che tornano sullo stesso nodo (self-loop) o duplicati gia scritti
            if (neighbor_id == node_id || neighbor_id == last_written_neighbor) {
                continue;
            }

            column_idx[write_position++] = neighbor_id;
            last_written_neighbor = neighbor_id;
        }

        // avanza all'inizio della riga successiva nei dati non ancora compattati
        original_row_start = original_row_end;
    }

    // aggiorna l'ultima cella di row_ptr con il numero finale di archi puliti
    row_ptr[num_nodes] = write_position;

    // riduce il vettore alla dimensione reale e rilascia al sistema operativo lo spazio avanzato
    column_idx.resize(static_cast<std::size_t>(write_position));
    column_idx.shrink_to_fit();
}

// -------------------------------------------------------------------------
// sezione 8: salvataggio del grafo csr in file binario
// -------------------------------------------------------------------------

bool write_csr_binary_file(const char* output_path,int32_t num_nodes, const std::vector<int32_t>& row_ptr, const std::vector<int32_t>& column_idx) {
    // apre il file in scrittura binaria controllando sempre che l'apertura riesca
    std::FILE* output_file = std::fopen(output_path, "wb");
    if (output_file == nullptr) {
        std::perror("errore apertura file di output");
        return false;
    }

    int32_t num_edges = static_cast<int32_t>(column_idx.size());

    // verifica che ogni scrittura su disco completi tutti gli elementi attesi
    bool write_ok = true;
    write_ok = write_ok && (std::fwrite(&num_nodes, sizeof(int32_t), 1, output_file) == 1);
    write_ok = write_ok && (std::fwrite(&num_edges, sizeof(int32_t), 1, output_file) == 1);
    write_ok = write_ok && (std::fwrite(row_ptr.data(), sizeof(int32_t), row_ptr.size(), output_file) == row_ptr.size());

    if (num_edges > 0) {
        write_ok = write_ok && (std::fwrite(column_idx.data(), sizeof(int32_t), column_idx.size(), output_file) == column_idx.size());
    }

    std::fclose(output_file);

    if (!write_ok) {
        std::cerr << "errore durante la scrittura del file binario: " << output_path << "\n";
        return false;
    }

    return true;
}

// -------------------------------------------------------------------------
// sezione 9: funzione principale
// -------------------------------------------------------------------------

int main(int argc, char** argv) {
    ConversionOptions options;
    if (!parse_arguments(argc, argv, options)) {
        return 1;
    }

    // avvia il cronometro del corso per misurare l'intera conversione
    uint64_t start_time_ns = current_time_nsecs();

    std::vector<Edge> edge_list;
    uint32_t max_original_id = 0;
    if (!read_snap_edge_list(options.input_path, edge_list, max_original_id)) {
        return 1;
    }

    int32_t num_nodes = remap_node_ids_to_contiguous(edge_list, max_original_id);
    if (num_nodes < 0) {
        return 1;
    }

    apply_edge_direction_mode(edge_list, options);

    std::vector<int32_t> row_ptr;
    std::vector<int32_t> column_idx;
    if (!build_raw_csr_arrays(num_nodes, edge_list, row_ptr, column_idx)) {
        return 1;
    }

    // svuota e libera subito la lista degli archi prima di ordinare il csr, dimezzando il picco di ram
    edge_list.clear();
    edge_list.shrink_to_fit();

    sort_and_clean_csr_in_place(num_nodes, row_ptr, column_idx);

    if (!write_csr_binary_file(options.output_path, num_nodes, row_ptr, column_idx)) {
        return 1;
    }

    uint64_t end_time_ns = current_time_nsecs();
    double elapsed_ms = static_cast<double>(end_time_ns - start_time_ns) / 1000000.0;

    std::cout << "nodi = " << num_nodes
                << ", archi = " << column_idx.size()
                << ", tempo = " << elapsed_ms << " ms\n";

    return 0;
}
