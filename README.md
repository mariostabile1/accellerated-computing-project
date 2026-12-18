# Accellerated Computing Final Project

### Grafi presi da Stanford Large Network Dataset Collection
- email-Enron (email-Enron.txt)
    - **Tipo**: non orientato (rete comunicazione email Enron).
    - **Dimensione**: 36,692 nodi, 367,662 righe di archi (183,831 archi non orientati, salvati nei due sensi).
    - **Caratteristiche**: piccolo, diametro ridotto. Usato per unit test veloci e validazione correttezza.    

 - roadNet-CA (roadNet-CA.txt)
    - **Tipo**: non orientato (rete stradale della California).
    - **Dimensione**: 1,965,206 nodi, 5,533,214 righe di archi (2,766,607 archi non orientati, salvati nei due sensi).
    - **Caratteristiche**: gradi bassi e uniformi, diametro enorme (centinaia di livelli BFS), frontiere piccole. Stressa kernel launch overhead.

 - web-Google (web-Google.txt)
    - **Tipo**: orientato (grafo ipertestuale web Google 2002).
    - **Dimensione**: 875,713 nodi, 5,105,039 archi.
    - **Caratteristiche**: distribuzione power-law con hub sbilanciati e archi a senso unico. Testa scheduling OpenMP, warp-centric, graph reordering e push contro pull.

 - cit-Patents (cit-Patents txt)
    - **Tipo**: orientato (rete citazioni brevetti US).
    - **Dimensione**: ~3.77 milioni di nodi, ~16.52 milioni di archi.
    - **Caratteristiche**: grafo diretto quasi aciclico, grado medio basso (~4.4), raggiungibilità molto legata alla sorgente. Confronta frontier-based e full-edge.

- com-orkut (com-orkut.txt)
    - **Tipo**: non orientato (social network Orkut con comunità).                                                                            
    - **Dimensione**: ~3.07 milioni di nodi, ~117.18 milioni di archi (valori SNAP; intestazione non letta perché supera 100 MB).
    - **Caratteristiche**: diametro piccolo (small-world), grado medio alto, frontiere centrali enormi. Stressa banda memoria, atomiche in SMEM e dynamic push–pull switching.
