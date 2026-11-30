# Apresentação Prática — Demonstração e Caminho dos Dados

## 1. Programa Assembly Demonstrado

Programa de referência ([`examples/exemplo.asm`](file:///home/antigravity/Kaua-vieira-dev/aed-arq/examples/exemplo.asm)):

```asm
MOV R0, 10
MOV R1, 20
ADD R0, R1
STORE R0, 100
HLT
```

Para executar esta demonstração diretamente no simulador:

```bash
make demo
```

Ou no modo interativo passo a passo:

```bash
./cpu_sim
# Escolha: 1 (Carregar programa) -> 1 (Exemplo padrao)
# Escolha: 3 (Executar passo a passo)
```

---

## 2. Explicação Passo a Passo do Caminho dos Dados (*Datapath*)

Estado inicial antes do primeiro ciclo: `PC = 0`, `R0 = 0`, `R1 = 0`, `R2 = 0`, `R3 = 0`, `Memoria[100] = 0`.

### Passo 1 — `MOV R0, 10` (Endereço 0)
1. **Busca (Fetch)**:
   - `MAR <- PC` (`0`)
   - `MBR <- PROG[0]` (`"MOV R0, 10"`)
   - `IR <- MBR`
   - `PC <- PC + 1` (`1`)
2. **Execução**:
   - O campo imediato (`10`) sai de `IR` e passa pela ULA (`ULA_PASS_B`), sendo gravado em `R0`.
   - **Estado após passo 1**: `R0 = 10`, `PC = 1`.

### Passo 2 — `MOV R1, 20` (Endereço 1)
1. **Busca (Fetch)**:
   - `MAR <- PC` (`1`), `MBR <- PROG[1]`, `IR <- MBR`, `PC <- 2`.
2. **Execução**:
   - O imediato `20` sai de `IR`, atravessa a ULA (`ULA_PASS_B`) e é armazenado em `R1`.
   - **Estado após passo 2**: `R0 = 10`, `R1 = 20`, `PC = 2`.

### Passo 3 — `ADD R0, R1` (Endereço 2)
1. **Busca (Fetch)**:
   - `MAR <- PC` (`2`), `MBR <- PROG[2]`, `IR <- MBR`, `PC <- 3`.
2. **Execução**:
   - O banco de registradores fornece `R0 = 10` e `R1 = 20` às duas entradas da ULA.
   - A Unidade de Controle envia o código `ULA_ADD`.
   - A ULA calcula `10 + 20 = 30`, atualiza as flags (`Z=0, C=0, N=0`) e devolve `30` ao registrador destino `R0`.
   - **Estado após passo 3**: `R0 = 30`, `R1 = 20`, `PC = 3`.

### Passo 4 — `STORE R0, 100` (Endereço 3)
1. **Busca (Fetch)**:
   - `MAR <- PC` (`3`), `MBR <- PROG[3]`, `IR <- MBR`, `PC <- 4`.
2. **Execução (3 micro-operações)**:
   - `MAR <- IR.addr` (`100`) — define o endereço destino no barramento de endereços.
   - `MBR <- R0` (`30`) — coloca o dado de `R0` no buffer de memória.
   - `MEM[MAR] <- MBR` — grava `30` na posição `100` da memória principal.
   - **Estado após passo 4**: `Memoria[100] = 30`, `PC = 4`.

### Passo 5 — `HLT` (Endereço 4)
1. **Busca (Fetch)**:
   - `MAR <- PC` (`4`), `MBR <- PROG[4]`, `IR <- MBR`, `PC <- 5`.
2. **Execução**:
   - A Unidade de Controle executa `ESTADO <- HALT`, interrompendo o ciclo de busca/execução.

---

## 3. Resultado Final Apresentado pelo Simulador

- `R0`: **30**
- `R1`: **20**
- `R2`: **0**
- `R3`: **0**
- `Memória[100]`: **30**
- `Estado`: **HALT**
