CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wshadow -Iinclude

SRC = $(wildcard src/*.cpp)
OBJ = $(SRC:src/%.cpp=build/%.o)
BIN = dispatcher

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build $(BIN)

.PHONY: clean

TEST_DIR ?= scenarios

# make run X para rodar o teste X (ex: make run 1)
ifeq (run,$(firstword $(MAKECMDGOALS)))
  TEST := $(word 2,$(MAKECMDGOALS))
  $(eval $(TEST):;@:)
endif

run: $(BIN)
	@test -n "$(TEST)" || (echo "uso: make run <número do teste>" && exit 1)
	./$(BIN) $(TEST_DIR)/processes$(TEST).txt $(TEST_DIR)/files$(TEST).txt $(TEST_DIR)/string$(TEST).txt

run-all: $(BIN)
	@for file in $(TEST_DIR)/processes*.txt; do \
		n=$${file#$(TEST_DIR)/processes}; n=$${n%.txt}; \
		echo "################ teste $$n"; \
		./$(BIN) $(TEST_DIR)/processes$$n.txt $(TEST_DIR)/files$$n.txt $(TEST_DIR)/string$$n.txt; \
		echo; \
	done

.PHONY: run run-all