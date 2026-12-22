# test-graphs

Contiene i grafi di test scaricati da SNAP e lo script per convertirli nel formato binario CSR usato da tutte le implementazioni BFS del progetto.

## Struttura

- `SNAP/` — file testuali originali in formato lista di archi.
- `CSR/` — file binari convertiti (`num_nodes`, `num_edges`, `row_ptr`, `column_idx` come interi `int32_t`).
- `snap-to-csr.cpp` — convertitore che compatta gli ID da `0` a `num_nodes - 1`, rimuove duplicati e self-loop e salva il grafo in CSR.
- `Makefile` — automatizza compilazione e conversione di tutti i grafi.

## Comandi rapidi

```bash
make snap-to-csr   # compila il convertitore
make all           # converte tutti i grafi presenti in SNAP/
make clean         # rimuove eseguibile e file .bin in CSR/
```

## Perché esistono versioni `oriented` e `transposed`

I grafi **non orientati** (`email-Enron`, `roadNet-CA`, `com-orkut`) hanno un solo file `.bin` generato con `--symmetrize`: archi entranti e uscenti coincidono.

I grafi **orientati** (`web-Google`, `cit-Patents`) hanno due file distinti:

- `*-oriented.bin` — memorizza gli archi uscenti (*out-neighbors*), usati dalla BFS **push-based**.
- `*-transposed.bin` — memorizza gli archi invertiti (`--transpose`), cioè gli archi entranti (*in-neighbors*), usati dalla BFS **pull-based** e dallo switching dinamico push–pull.

Questa scelta evita il formato **CSC**, vietato dalle convenzioni del corso in quanto non trattato a lezione.
