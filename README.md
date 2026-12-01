# Simulador de CPU de 8 bits em C

Simulador educacional de um processador de 8 bits desenvolvido em C, capaz de interpretar e executar um conjunto mínimo de instruções Assembly, demonstrando na prática o funcionamento dos registradores, da ULA, da memória e da Unidade de Controle microprogramada. **Alunos: Kauã Vieira Porto, Lorenzzo Freitas Pagotti, Izabela Ferreira**

## Arquitetura Implementada

- **Palavra de dados**: 8 bits (`uint8_t`, valores de `0` a `255`)
- **Registradores de propósito geral**: `R0`, `R1`, `R2`, `R3`
- **Registradores especiais**: `PC` (Contador de Programa), `IR` (Registrador de Instrução), `MAR` (Registrador de Endereço de Memória), `MBR` (Registrador de Buffer de Memória) e flags da ULA (`Z`, `C`, `N`)
- **ULA (Unidade Lógica e Aritmética)**: soma (`ADD`), subtração (`SUB`), operações lógicas bit a bit (`AND`, `OR`) e transferência (`PASS_A`, `PASS_B`)
- **Memória**: `256` posições de 8 bits (`0` a `255`)
- **Unidade de Controle**: microprogramada, executando cada instrução como sequência de micro-operações (Ciclo de Busca + Ciclo de Execução)

## Conjunto de Instruções Suportadas

| Instrução | Descrição |
| :--- | :--- |
| `MOV Rx, val` | Carrega o valor imediato `0..255` (ou registrador `Ry`) em `Rx` |
| `ADD Rx, Ry` | Soma `Rx` e `Ry`, armazenando o resultado em `Rx` |
| `SUB Rx, Ry` | Subtrai `Ry` de `Rx`, armazenando o resultado em `Rx` |
| `AND Rx, Ry` | Executa `AND` bit a bit entre `Rx` e `Ry`, armazenando em `Rx` |
| `OR Rx, Ry` | Executa `OR` bit a bit entre `Rx` e `Ry`, armazenando em `Rx` |
| `LOAD Rx, addr` | Carrega em `Rx` o conteúdo da posição de memória `addr` |
| `STORE Rx, addr` | Armazena o conteúdo de `Rx` na posição de memória `addr` |
| `JMP addr` | Desvia a execução (`PC <- addr`) |
| `HLT` | Encerra a execução (`Estado = HALT`) |

## Como Compilar e Executar

### Pré-requisitos
- Compilador `gcc` (suporte a C11)
- `make`

### Compilação e Execução Interativa

```bash
make all
./cpu_sim
```

No menu interativo:
1. `Carregar programa` (permite carregar o exemplo padrão, um arquivo `.asm` ou digitar manualmente)
2. `Executar programa` (executa até `HLT` e mostra o estado final da CPU)
3. `Executar passo a passo` (executa instrução por instrução mostrando cada micro-operação)
4. `Exibir registradores`
5. `Exibir memoria`
6. `Exibir microinstrucoes`
0. `Sair`

### Execução Direta via Linha de Comando

```bash
# Executa o programa de exemplo padrão (MOV/ADD/STORE/HLT)
make demo

# Ou passando um arquivo .asm diretamente
./cpu_sim --run examples/operacoes_completas.asm
```

### Executar Testes Automatizados

```bash
make test
```

## Estrutura do Projeto

- `include/cpu.h` — Estruturas da CPU, ULA, Unidade de Controle e assinaturas de funções
- `src/ula.c` — Implementação da Unidade Lógica e Aritmética (`ula_executar`)
- `src/microcode.c` — Tabela de microcódigo e execução das micro-operações da Unidade de Controle
- `src/parser.c` — Interpretador textual de instruções Assembly
- `src/cpu.c` — Ciclo de execução da CPU e exibição de estado/memória
- `src/main.c` — Menu interativo de terminal e interface CLI
- `examples/` — Programas Assembly de exemplo (`exemplo.asm`, `operacoes_completas.asm`)
- `tests/test_cpu.c` — Bateria de testes unitários e de integração
- `docs/relatorio_tecnico.md` — Relatório técnico com diagrama da arquitetura, componentes e microinstruções
- `docs/apresentacao_pratica.md` — Roteiro de apresentação prática com caminho dos dados passo a passo
