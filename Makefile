CXX = g++
CXXFLAGS = -std=c++17 -Iinclude -Wall -Wextra -pedantic -g

SRC = main.cpp \
      src/arbol_avl.cpp \
      src/tabla_hash_listas.cpp \
      src/tabla_hash_bst.cpp

RAYLIB_SRC = src/raylib_gui.cpp

OBJ = $(SRC:.cpp=.o)
OUT = hablacamba.exe

.PHONY: all cli clean run

all: LDFLAGS = $(shell pkg-config --libs raylib 2>nul || echo "-lraylib -lgdi32 -lwinmm")
all: CXXFLAGS += $(shell pkg-config --cflags raylib 2>nul || echo "")
all: $(SRC) $(RAYLIB_SRC)
	$(CXX) $(CXXFLAGS) -o $(OUT) $^ $(LDFLAGS)

cli: CXXFLAGS += -DMODO_CONSOLA
cli: $(SRC)
	$(CXX) $(CXXFLAGS) -o hablacamba_cli.exe $^

$(OUT): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(OUT) hablacamba_cli.exe

run: $(OUT)
	./$(OUT)

run-cli: cli
	./hablacamba_cli.exe
