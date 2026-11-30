#include <stdio.h>
#include "cpu.h"

static const MicroPrograma CICLO_FETCH = {
    .opcode = OP_NOP,
    .mnemonico = "FETCH (Busca)",
    .num_micro_ops = 4,
    .micro_ops = {
        { MICRO_MAR_FROM_PC,   "MAR <- PC",         "Envia o endereco de PC ao Registrador de Enderecos de Memoria (MAR)" },
        { MICRO_MBR_FROM_PROG, "MBR <- PROG[MAR]",  "Busca a instrucao na memoria de programa" },
        { MICRO_IR_FROM_MBR,   "IR <- MBR",         "Carrega a instrucao no Registrador de Instrucao (IR)" },
        { MICRO_PC_INC,        "PC <- PC + 1",      "Incrementa o Contador de Programa para a proxima instrucao" }
    }
};

static const MicroPrograma TABELA_MICROPROGRAMAS[] = {
    {
        .opcode = OP_MOV,
        .mnemonico = "MOV Rd, val",
        .num_micro_ops = 1,
        .micro_ops = {
            { MICRO_REG_FROM_IMM, "Rd <- ULA(val) / Rs", "Transfere o valor imediato (ou registrador fonte) para Rd" }
        }
    },
    {
        .opcode = OP_ADD,
        .mnemonico = "ADD Rd, Rs",
        .num_micro_ops = 1,
        .micro_ops = {
            { MICRO_ULA_ADD, "Rd <- ULA_ADD(Rd, Rs)", "ULA soma Rd e Rs, atualiza flags e grava em Rd" }
        }
    },
    {
        .opcode = OP_SUB,
        .mnemonico = "SUB Rd, Rs",
        .num_micro_ops = 1,
        .micro_ops = {
            { MICRO_ULA_SUB, "Rd <- ULA_SUB(Rd, Rs)", "ULA subtrai Rs de Rd, atualiza flags e grava em Rd" }
        }
    },
    {
        .opcode = OP_AND,
        .mnemonico = "AND Rd, Rs",
        .num_micro_ops = 1,
        .micro_ops = {
            { MICRO_ULA_AND, "Rd <- ULA_AND(Rd, Rs)", "ULA executa AND bit a bit entre Rd e Rs e grava em Rd" }
        }
    },
    {
        .opcode = OP_OR,
        .mnemonico = "OR Rd, Rs",
        .num_micro_ops = 1,
        .micro_ops = {
            { MICRO_ULA_OR, "Rd <- ULA_OR(Rd, Rs)", "ULA executa OR bit a bit entre Rd e Rs e grava em Rd" }
        }
    },
    {
        .opcode = OP_LOAD,
        .mnemonico = "LOAD Rd, addr",
        .num_micro_ops = 3,
        .micro_ops = {
            { MICRO_MAR_FROM_IR_ADDR, "MAR <- IR.addr",  "Coloca o endereco de memoria da instrucao no MAR" },
            { MICRO_MBR_FROM_MEM,     "MBR <- MEM[MAR]", "Le o byte de dados da memoria para o MBR" },
            { MICRO_REG_FROM_MBR,     "Rd <- MBR",       "Transfere o dado lido do MBR para o registrador Rd" }
        }
    },
    {
        .opcode = OP_STORE,
        .mnemonico = "STORE Rs, addr",
        .num_micro_ops = 3,
        .micro_ops = {
            { MICRO_MAR_FROM_IR_ADDR, "MAR <- IR.addr",  "Coloca o endereco de destino da instrucao no MAR" },
            { MICRO_MBR_FROM_REG,     "MBR <- Rs",       "Copia o valor do registrador Rs para o MBR" },
            { MICRO_MEM_FROM_MBR,     "MEM[MAR] <- MBR", "Grava o conteudo do MBR na posicao de memoria MAR" }
        }
    },
    {
        .opcode = OP_JMP,
        .mnemonico = "JMP addr",
        .num_micro_ops = 1,
        .micro_ops = {
            { MICRO_PC_FROM_IR_ADDR, "PC <- IR.addr", "Carrega o endereco de desvio diretamente no PC" }
        }
    },
    {
        .opcode = OP_HLT,
        .mnemonico = "HLT",
        .num_micro_ops = 1,
        .micro_ops = {
            { MICRO_HALT, "ESTADO <- HALT", "Sinaliza fim de execucao e interrompe o ciclo da CPU" }
        }
    }
};

static const size_t NUM_MICROPROGRAMAS =
    sizeof(TABELA_MICROPROGRAMAS) / sizeof(TABELA_MICROPROGRAMAS[0]);

const MicroPrograma *uc_obter_ciclo_fetch(void) {
    return &CICLO_FETCH;
}

const MicroPrograma *uc_obter_microprograma(Opcode op) {
    for (size_t i = 0; i < NUM_MICROPROGRAMAS; i++) {
        if (TABELA_MICROPROGRAMAS[i].opcode == op) {
            return &TABELA_MICROPROGRAMAS[i];
        }
    }
    return NULL;
}

bool uc_executar_micro_op(CPU *cpu, MicroOpTipo tipo, bool verboso) {
    if (cpu == NULL) {
        return false;
    }

    cpu->micro_ciclos++;

    switch (tipo) {
        case MICRO_MAR_FROM_PC:
            cpu->mar = cpu->pc;
            if (verboso) {
                printf("    [uOp] MAR <- PC (%u)\n", cpu->mar);
            }
            break;

        case MICRO_MBR_FROM_PROG:
            if (!cpu->programa[cpu->mar].valida) {
                if (verboso) {
                    printf("    [uOp] ERRO: Nenhuma instrucao valida no endereco %u\n", cpu->mar);
                }
                cpu->estado = CPU_ERRO;
                return false;
            }
            /* Simula leitura do codigo da instrucao para o MBR */
            cpu->mbr = (uint8_t)cpu->programa[cpu->mar].opcode;
            if (verboso) {
                printf("    [uOp] MBR <- PROG[%u] (\"%s\")\n",
                       cpu->mar, cpu->programa[cpu->mar].texto);
            }
            break;

        case MICRO_IR_FROM_MBR:
            cpu->ir = cpu->programa[cpu->mar];
            if (verboso) {
                printf("    [uOp] IR <- MBR (\"%s\")\n", cpu->ir.texto);
            }
            break;

        case MICRO_PC_INC:
            cpu->pc = (uint8_t)(cpu->pc + 1);
            if (verboso) {
                printf("    [uOp] PC <- PC + 1 (%u)\n", cpu->pc);
            }
            break;

        case MICRO_REG_FROM_IMM:
            if (cpu->ir.src_is_reg) {
                return uc_executar_micro_op(cpu, MICRO_ULA_MOV, verboso);
            }
            cpu->reg[cpu->ir.reg_dest] =
                ula_executar(0, cpu->ir.valor, ULA_PASS_B, &cpu->flags);
            if (verboso) {
                printf("    [uOp] R%u <- %u (via ULA PASS_B)\n",
                       cpu->ir.reg_dest, cpu->reg[cpu->ir.reg_dest]);
            }
            break;

        case MICRO_ULA_MOV: {
            uint8_t val_src = cpu->reg[cpu->ir.reg_src];
            cpu->reg[cpu->ir.reg_dest] =
                ula_executar(val_src, 0, ULA_PASS_A, &cpu->flags);
            if (verboso) {
                printf("    [uOp] R%u <- ULA_PASS_A(R%u=%u) = %u\n",
                       cpu->ir.reg_dest, cpu->ir.reg_src, val_src,
                       cpu->reg[cpu->ir.reg_dest]);
            }
            break;
        }

        case MICRO_ULA_ADD: {
            uint8_t a = cpu->reg[cpu->ir.reg_dest];
            uint8_t b = cpu->reg[cpu->ir.reg_src];
            uint8_t res = ula_executar(a, b, ULA_ADD, &cpu->flags);
            cpu->reg[cpu->ir.reg_dest] = res;
            if (verboso) {
                printf("    [uOp] R%u <- ULA_ADD(R%u=%u, R%u=%u) = %u [Z=%u C=%u N=%u]\n",
                       cpu->ir.reg_dest, cpu->ir.reg_dest, a,
                       cpu->ir.reg_src, b, res,
                       cpu->flags.zero, cpu->flags.carry, cpu->flags.negativo);
            }
            break;
        }

        case MICRO_ULA_SUB: {
            uint8_t a = cpu->reg[cpu->ir.reg_dest];
            uint8_t b = cpu->reg[cpu->ir.reg_src];
            uint8_t res = ula_executar(a, b, ULA_SUB, &cpu->flags);
            cpu->reg[cpu->ir.reg_dest] = res;
            if (verboso) {
                printf("    [uOp] R%u <- ULA_SUB(R%u=%u, R%u=%u) = %u [Z=%u C=%u N=%u]\n",
                       cpu->ir.reg_dest, cpu->ir.reg_dest, a,
                       cpu->ir.reg_src, b, res,
                       cpu->flags.zero, cpu->flags.carry, cpu->flags.negativo);
            }
            break;
        }

        case MICRO_ULA_AND: {
            uint8_t a = cpu->reg[cpu->ir.reg_dest];
            uint8_t b = cpu->reg[cpu->ir.reg_src];
            uint8_t res = ula_executar(a, b, ULA_AND, &cpu->flags);
            cpu->reg[cpu->ir.reg_dest] = res;
            if (verboso) {
                printf("    [uOp] R%u <- ULA_AND(R%u=%u, R%u=%u) = %u [Z=%u N=%u]\n",
                       cpu->ir.reg_dest, cpu->ir.reg_dest, a,
                       cpu->ir.reg_src, b, res,
                       cpu->flags.zero, cpu->flags.negativo);
            }
            break;
        }

        case MICRO_ULA_OR: {
            uint8_t a = cpu->reg[cpu->ir.reg_dest];
            uint8_t b = cpu->reg[cpu->ir.reg_src];
            uint8_t res = ula_executar(a, b, ULA_OR, &cpu->flags);
            cpu->reg[cpu->ir.reg_dest] = res;
            if (verboso) {
                printf("    [uOp] R%u <- ULA_OR(R%u=%u, R%u=%u) = %u [Z=%u N=%u]\n",
                       cpu->ir.reg_dest, cpu->ir.reg_dest, a,
                       cpu->ir.reg_src, b, res,
                       cpu->flags.zero, cpu->flags.negativo);
            }
            break;
        }

        case MICRO_MAR_FROM_IR_ADDR:
            cpu->mar = cpu->ir.valor;
            if (verboso) {
                printf("    [uOp] MAR <- IR.addr (%u)\n", cpu->mar);
            }
            break;

        case MICRO_MBR_FROM_MEM:
            cpu->mbr = cpu->memoria[cpu->mar];
            if (verboso) {
                printf("    [uOp] MBR <- MEM[%u] (%u)\n", cpu->mar, cpu->mbr);
            }
            break;

        case MICRO_REG_FROM_MBR:
            cpu->reg[cpu->ir.reg_dest] = cpu->mbr;
            if (verboso) {
                printf("    [uOp] R%u <- MBR (%u)\n",
                       cpu->ir.reg_dest, cpu->reg[cpu->ir.reg_dest]);
            }
            break;

        case MICRO_MBR_FROM_REG:
            cpu->mbr = cpu->reg[cpu->ir.reg_src];
            if (verboso) {
                printf("    [uOp] MBR <- R%u (%u)\n", cpu->ir.reg_src, cpu->mbr);
            }
            break;

        case MICRO_MEM_FROM_MBR:
            cpu->memoria[cpu->mar] = cpu->mbr;
            cpu->mem_modificada[cpu->mar] = true;
            if (verboso) {
                printf("    [uOp] MEM[%u] <- MBR (%u)\n", cpu->mar, cpu->mbr);
            }
            break;

        case MICRO_PC_FROM_IR_ADDR:
            cpu->pc = cpu->ir.valor;
            if (verboso) {
                printf("    [uOp] PC <- IR.addr (%u)\n", cpu->pc);
            }
            break;

        case MICRO_HALT:
            cpu->estado = CPU_HALT;
            if (verboso) {
                printf("    [uOp] ESTADO <- HALT\n");
            }
            break;
    }

    return true;
}

void uc_exibir_todas_microinstrucoes(void) {
    printf("\n=====================================================================\n");
    printf("        UNIDADE DE CONTROLE MICROPROGRAMADA - TABELA DE MICROCODIGO\n");
    printf("=====================================================================\n\n");

    printf("1) %s (executado antes de toda instrucao):\n", CICLO_FETCH.mnemonico);
    for (int i = 0; i < CICLO_FETCH.num_micro_ops; i++) {
        printf("   T%d: %-22s | %s\n",
               i + 1,
               CICLO_FETCH.micro_ops[i].rtl,
               CICLO_FETCH.micro_ops[i].descricao);
    }

    printf("\n2) Ciclo de Decodificacao e Execucao por instrucao:\n");
    for (size_t idx = 0; idx < NUM_MICROPROGRAMAS; idx++) {
        const MicroPrograma *mp = &TABELA_MICROPROGRAMAS[idx];
        printf("\n  [%s]\n", mp->mnemonico);
        for (int j = 0; j < mp->num_micro_ops; j++) {
            printf("   E%d: %-22s | %s\n",
                   j + 1,
                   mp->micro_ops[j].rtl,
                   mp->micro_ops[j].descricao);
        }
    }
    printf("=====================================================================\n");
}
