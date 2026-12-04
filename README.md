# Pseudo-SO Multiprogramado — Fundamentos de Sistemas Operacionais (UnB)

Simulador de um Sistema Operacional multiprogramado desenvolvido para a disciplina de **Fundamentos de Sistemas Operacionais (FSO)** da Universidade de Brasília (Profa. Aletéia Patrícia Favacho de Araújo).

O sistema gerencia o ciclo completo de admissão e execução de processos de **tempo real** e de **usuário**, integrando escalonamento por múltiplas filas com realimentação e *aging*, paginação de memória virtual com substituição **LRU local**, alocação exclusiva de dispositivos de E/S e sistema de arquivos com alocação contígua **First-Fit**.

---

## 1. Requisitos e Padronização

O projeto utiliza **exclusivamente a biblioteca padrão da linguagem (STL)**, sem dependências externas ou bibliotecas de terceiros:

- **Sistema Operacional:** Ambiente compatível com UNIX / Linux
- **Linguagem e Padrão:** **C++17** (compilado explicitamente com `-std=c++17`)
- **Compilador:** `g++` (GCC) com suporte a C++17
- **Automação de Build:** `GNU Make` (`make`)

Flags utilizadas na compilação (`Makefile`):
```text
-std=c++17 -Wall -Wextra -Wshadow -Iinclude
```

---

## 2. Estrutura do Projeto

```text
pseudo-so/
├── Makefile                     # Regras de compilação e limpeza
├── README.md                    # Guia de compilação, uso e arquitetura
├── include/                     # Cabeçalhos (.hpp) dos módulos
│   ├── process.hpp              # Estrutura de dados e estados do processo
│   ├── input_parser.hpp         # Leitura e validação dos arquivos de entrada
│   ├── process_queues.hpp       # Fila global, fila de tempo real e filas de usuário
│   ├── scheduler.hpp            # Escalonador (FIFO tempo real + MLFQ com aging)
│   ├── memory.hpp               # Gerenciador de memória virtual paginada (LRU local)
│   ├── resource_manager.hpp     # Gerenciador de dispositivos de E/S (uso exclusivo)
│   ├── file_system.hpp          # Sistema de arquivos (alocação contígua first-fit)
│   └── output_formatter.hpp     # Interface padronizada de saída do despachante
├── src/                         # Implementações (.cpp) dos módulos e ponto de entrada
│   ├── main.cpp                 # Ponto de entrada e orquestração das fases do pseudo-SO
│   ├── input_parser.cpp
│   ├── process_queues.cpp
│   ├── scheduler.cpp
│   ├── memory.cpp
│   ├── resource_manager.cpp
│   ├── file_system.cpp
│   └── output_formatter.cpp
└── tests/                       # Arquivos de entrada de exemplo e testes
    ├── processes.txt
    ├── files.txt
    └── string.txt
```

### Resumo dos Módulos
- **Processos (`process.hpp`):** armazena atributos estáticos e dinâmicos de cada processo (PID sequencial a partir de `0`, tempo de chegada, prioridade, tempo de CPU, *working set*, requisições de E/S, string de referência e contador de *page faults*).
- **Filas e Escalonador (`process_queues` / `scheduler`):** suporta até `1000` processos; aplica política **FIFO sem preempção** para tempo real (prioridade `0`) e **3 filas com realimentação** (prioridades `1`, `2` e `3`), *quantum* de `1 ms` e *aging* a cada `10 ticks` para evitar *starvation*.
- **Memória (`memory`):** memória principal fixa de `20 frames` de `1 KB` (`8 frames` exclusivos para tempo real e `12 frames` exclusivos para usuário), pré-carga de `1 página` por processo e substituição **LRU em escopo local**.
- **Recursos de E/S (`resource_manager`):** alocação atômica, exclusiva e sem preempção de `1 scanner`, `2 impressoras`, `1 modem` e `2 dispositivos SATA` (restritos a processos de usuário).
- **Sistema de Arquivos (`file_system`):** operações de criação (código `0`) e deleção (código `1`) com alocação contígua **First-Fit** a partir do bloco `0` e controle de permissão por proprietário/tempo real.
- **Interface de Entrada e Saída (`input_parser`, `output_formatter`, `main`):** validação dos três arquivos `.txt` de entrada e exibição formatada dos despachos, instruções, operações de disco e resumo de faltas de página.

---

## 3. Passo a Passo para Compilar

1. Abra um terminal em ambiente **Linux / UNIX** e acesse o diretório do projeto:
   ```bash
   cd pseudo-so
   ```

2. Execute o `make` para compilar todos os módulos e gerar o binário `dispatcher`:
   ```bash
   make
   ```

*(Opcional)* Caso deseje compilar manualmente sem o `make`:
```bash
g++ -std=c++17 -Wall -Wextra -Wshadow -Iinclude src/*.cpp -o dispatcher
```

Para remover os arquivos objetos (`build/`) e o executável gerado:
```bash
make clean
```

---

## 4. Passo a Passo para Executar

O executável `dispatcher` recebe obrigatoriamente **três arquivos `.txt`** na seguinte ordem:

```bash
./dispatcher <processes.txt> <files.txt> <string.txt>
```

### Exemplo prático com os arquivos de teste inclusos:
```bash
./dispatcher tests/processes.txt tests/files.txt tests/string.txt
```

### Formato esperado dos arquivos de entrada:
1. **`<processes.txt>`** — Um processo por linha com 8 campos inteiros separados por vírgula:
   ```text
   <tempo_chegada>, <prioridade>, <tempo_cpu>, <working_set>, <impressora>, <scanner>, <modem>, <sata>
   ```
2. **`<files.txt>`** — Estado inicial do disco e operações do sistema de arquivos:
   - Linha 1: quantidade total de blocos do disco
   - Linha 2: quantidade `n` de arquivos inicialmente residentes
   - Próximas `n` linhas: `<nome_arquivo>, <primeiro_bloco>, <quantidade_blocos>`
   - Demais linhas (operações): `<pid>, <0=criar | 1=deletar>, <nome_arquivo>[, <quantidade_blocos>]`
3. **`<string.txt>`** — Uma linha por processo (na mesma ordem de `<processes.txt>`), contendo os números das páginas referenciadas separados por vírgula:
   ```text
   1,2,3,4,1,2,5,1,2,3,4,5
   ```

---

## 5. Autores

- **WallyssonMQSilva** — Gerenciador de Recursos de E/S (`resource_manager`), Formatador de Saída (`output_formatter`) e Documentação (`README`)
- **Rafael Ghiorzi (`rafaelghiorzi`)** — Parser de Entrada (`input_parser`), Sistema de Arquivos (`file_system`), Orquestração (`main`) e `Makefile`
- **reginaEmyk** — Gerenciador de Memória Virtual / Paginação LRU (`memory`)
- **lgkpba** — Gerenciador de Filas e Escalonador (`process_queues` e `scheduler`)
