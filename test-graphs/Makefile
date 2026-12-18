CXX = g++
CXXFLAGS = -std=c++17 -g -O3 -Wall

# nomi base dei grafi in SNAP/ (non orientati e orientati)
NON_ORIENTED = email-Enron roadNet-CA com-orkut
ORIENTED = cit-Patents web-Google

NON_ORIENTED_BINS = $(NON_ORIENTED:%=CSR/%.bin)
ORIENTED_BINS = $(ORIENTED:%=CSR/%-oriented.bin)
TRANSPOSED_BINS = $(ORIENTED:%=CSR/%-transposed.bin)

.PHONY: help all clean

help:
	@echo "Opzioni disponibili:"
	@echo "  make snap-to-csr              compila snap-to-csr.cpp"
	@echo "  make all                      compila e converte tutti i grafi in CSR/"
	@echo "  make CSR/NOME.bin             converte un grafo non orientato (es. make CSR/email-Enron.bin)"
	@echo "  make CSR/NOME-oriented.bin    converte un grafo orientato (es. make CSR/web-Google-oriented.bin)"
	@echo "  make CSR/NOME-transposed.bin  converte un grafo orientato trasposto (es. make CSR/web-Google-transposed.bin)"
	@echo "  make clean                    cancella eseguibile e file .bin in CSR/"
	@echo ""
	@echo "Grafi non orientati (SNAP/*.txt): $(NON_ORIENTED)"
	@echo "Grafi orientati (SNAP/*.txt):     $(ORIENTED)"

all: $(NON_ORIENTED_BINS) $(ORIENTED_BINS) $(TRANSPOSED_BINS)

snap-to-csr: snap-to-csr.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

$(NON_ORIENTED_BINS): CSR/%.bin: SNAP/%.txt snap-to-csr
	@mkdir -p CSR
	./snap-to-csr $< $@ --symmetrize

$(ORIENTED_BINS): CSR/%-oriented.bin: SNAP/%.txt snap-to-csr
	@mkdir -p CSR
	./snap-to-csr $< $@

$(TRANSPOSED_BINS): CSR/%-transposed.bin: SNAP/%.txt snap-to-csr
	@mkdir -p CSR
	./snap-to-csr $< $@ --transpose

clean:
	rm -f snap-to-csr CSR/*.bin
