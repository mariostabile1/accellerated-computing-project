CXX = g++
CXXFLAGS = -std=c++17 -g -O3 -Wall

TARGET = baseline-bfs

.PHONY: help compile clean

help:
	@echo "Opzioni disponibili:"
	@echo "  make compile   compila il sorgente"
	@echo "  make clean     cancella l'eseguibile"
	@echo "  make help      mostra i comandi disponibili"

compile: $(TARGET)

$(TARGET): $(TARGET).cpp
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -f $(TARGET)
