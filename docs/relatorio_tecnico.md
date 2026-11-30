# Relatório Técnico — Simulador de CPU de 8 bits em C

## 1. Visão Geral e Diagrama da Arquitetura

O simulador modela uma CPU didática de **8 bits** estruturada segundo o modelo de **Unidade de Controle Microprogramada**, separando de forma clara o caminho de dados (*datapath*) dos sinais de controle que coordenam cada transferência entre registradores, memória e ULA.

```mermaid
flowchart TB
    subgraph UC["Unidade de Controle Microprogramada"]
        ROM["Memória de Microcódigo\n(Fetch + Micro-operações)"]
        PC["PC\n(Contador de Programa - 8 bits)"]
        IR["IR\n(Registrador de Instrução)"]
    end

    subgraph DATAPATH["Caminho de Dados (8 bits)"]
        REGS["Banco de Registradores\nR0 | R1 | R2 | R3"]
        ULA["ULA\nADD, SUB, AND, OR, PASS\nFlags: Z, C, N"]
        MAR["MAR\n(End. Memória - 8 bits)"]
        MBR["MBR\n(Buffer Memória - 8 bits)"]
    end

    MEM["Memória Principal\n256 posições de 8 bits\n(0x00 .. 0xFF)"]

    PC -->|"MAR <- PC"| MAR
    MEM <-->|"Leitura / Escrita (8 bits)"| MBR
    MAR -->|"Endereço"| MEM
    MBR -->|"IR <- MBR"| IR
    IR -->|"Decodificação / Microprograma"| ROM
    ROM -->|"Sinais de Controle"| DATAPATH
    REGS <-->|"Operandos / Resultado"| ULA
    REGS <-->|"LOAD / STORE"| MBR
    IR -->|"Imediato / Endereço"| ULA
    IR -->|"IR.addr"| MAR
    IR -->|"JMP addr"| PC
```

---

## 2. Descrição dos Componentes

### 2.1 Palavra de Dados (8 bits)
Toda informação manipulada pela CPU (valores em registradores, resultados da ULA, endereços de memória e conteúdo da memória principal) utiliza o tipo inteiro sem sinal de 8 bits (`uint8_t`), representando valores de `0` a `255` (`0x00` a `0xFF`).

### 2.2 Banco de Registradores (`R0`, `R1`, `R2`, `R3`)
Quatro registradores de propósito geral de 8 bits (`cpu->reg[0..3]`) utilizados para armazenar operandos intermediários, resultados da ULA e dados transferidos de/para a memória.

### 2.3 Registradores de Controle e Interface de Memória
- **PC (`Program Counter`)**: armazena o endereço (8 bits) da próxima instrução a ser buscada. É incrementado a cada ciclo de busca (`PC <- PC + 1`) ou sobrescrito por instruções de desvio (`JMP`).
- **IR (`Instruction Register`)**: mantém a instrução atualmente em decodificação e execução, preservando seu opcode, registradores envolvidos, valor imediato/endereço e representação textual.
- **MAR (`Memory Address Register`)**: recebe o endereço de 8 bits que será acessado na memória (`PC` durante o *Fetch* ou `IR.addr` durante `LOAD`/`STORE`).
- **MBR (`Memory Buffer Register`)**: atua como buffer bidirecional para dados lidos da memória ou gravados nela.

### 2.4 Unidade Lógica e Aritmética (ULA)
Implementada em [`ula_executar`](file:///home/antigravity/Kaua-vieira-dev/aed-arq/src/ula.c), recebe dois operandos de 8 bits (`op1`, `op2`) e um código de operação (`UlaOp`), retornando o resultado em 8 bits e atualizando o registrador de estado (`UlaFlags`):
- `ULA_ADD`: soma `op1 + op2` com detecção de estouro de 8 bits (`Carry`).
- `ULA_SUB`: calcula `op1 - op2` sinalizando empréstimo (`Carry`).
- `ULA_AND`: operação lógica bit a bit (`op1 & op2`).
- `ULA_OR`: operação lógica bit a bit (`op1 | op2`).
- `ULA_PASS_A` / `ULA_PASS_B`: repassa um dos operandos para cargas imediatas e cópias entre registradores.
- **Flags**: `Z` (Zero, `resultado == 0`), `C` (Carry/Borrow) e `N` (Negativo, bit mais significativo `0x80` ativo).

### 2.5 Memória Principal
Vetor de `256` posições de 8 bits (`uint8_t memoria[256]`), endereçável de `0` a `255` por meio de `LOAD` e `STORE`, além do espaço de instruções textuais indexado pelo `PC` (`0..255`).

### 2.6 Unidade de Controle Microprogramada
Implementada em [`src/microcode.c`](file:///home/antigravity/Kaua-vieira-dev/aed-arq/src/microcode.c), converte cada instrução de máquina em uma sequência ordenada de **micro-operações** (`MicroInstrucao`) executadas ciclo a ciclo por [`uc_executar_micro_op`](file:///home/antigravity/Kaua-vieira-dev/aed-arq/src/microcode.c).

---

## 3. Explicação das Microinstruções

Cada ciclo completo de instrução na CPU é dividido em duas etapas:

### 3.1 Ciclo de Busca (*Fetch*) — comum a todas as instruções
1. `T1: MAR <- PC` — copia o endereço atual do `PC` para o `MAR`.
2. `T2: MBR <- PROG[MAR]` — acessa a memória de programa na posição apontada por `MAR`.
3. `T3: IR <- MBR` — transfere a instrução obtida para o `IR`.
4. `T4: PC <- PC + 1` — avança o `PC` para a próxima instrução sequencial.

### 3.2 Ciclo de Execução por Instrução

| Instrução | Micro-operações (`E1..En`) | Comportamento |
| :--- | :--- | :--- |
| `MOV Rd, val` | `E1: Rd <- ULA(val) / Rs` | Transfere o imediato (ou registrador) pela ULA para `Rd` |
| `ADD Rd, Rs` | `E1: Rd <- ULA_ADD(Rd, Rs)` | ULA soma `Rd + Rs`, atualiza `Z, C, N` e grava em `Rd` |
| `SUB Rd, Rs` | `E1: Rd <- ULA_SUB(Rd, Rs)` | ULA subtrai `Rd - Rs`, atualiza `Z, C, N` e grava em `Rd` |
| `AND Rd, Rs` | `E1: Rd <- ULA_AND(Rd, Rs)` | ULA calcula `Rd & Rs` bit a bit e grava em `Rd` |
| `OR Rd, Rs` | `E1: Rd <- ULA_OR(Rd, Rs)` | ULA calcula `Rd \| Rs` bit a bit e grava em `Rd` |
| `LOAD Rd, addr` | `E1: MAR <- IR.addr`<br>`E2: MBR <- MEM[MAR]`<br>`E3: Rd <- MBR` | Endereça a memória via `MAR`, lê para `MBR` e carrega em `Rd` |
| `STORE Rs, addr` | `E1: MAR <- IR.addr`<br>`E2: MBR <- Rs`<br>`E3: MEM[MAR] <- MBR` | Endereça via `MAR`, coloca `Rs` no `MBR` e grava na memória |
| `JMP addr` | `E1: PC <- IR.addr` | Sobrescreve o `PC` com o endereço de salto |
| `HLT` | `E1: ESTADO <- HALT` | Coloca a CPU no estado `HALT`, encerrando a execução |
