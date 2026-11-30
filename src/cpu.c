#include <stdio.h>
#include <string.h>
#include "cpu.h"

void cpu_inicializar(CPU *cpu) {
    if (cpu == NULL) {
        return;
    }
    memset(cpu, 0, sizeof(*cpu));
    cpu->estado = CPU_PRONTO;
}

void cpu_resetar_estado(CPU *cpu) {
    if (cpu == NULL) {
        return;
    }
    memset(cpu->reg, 0, sizeof(cpu->reg));
    cpu->pc = 0;
    memset(&cpu->ir, 0, sizeof(cpu->ir));
    cpu->mar = 0;
    cpu->mbr = 0;
    memset(cpu->memoria, 0, sizeof(cpu->memoria));
    memset(cpu->mem_modificada, 0, sizeof(cpu->mem_modificada));
    memset(&cpu->flags, 0, sizeof(cpu->flags));
    cpu->instrucoes_executadas = 0;
    cpu->micro_ciclos = 0;
    cpu->estado = CPU_PRONTO;
}

const char *cpu_estado_str(CpuEstado estado) {
    switch (estado) {
        case CPU_PRONTO:     return "PRONTO";
        case CPU_EXECUTANDO: return "EXECUTANDO";
        case CPU_HALT:       return "HALT";
        case CPU_ERRO:       return "ERRO";
        default:             return "DESCONHECIDO";
    }
}

bool cpu_executar_passo(CPU *cpu, bool verboso) {
    if (cpu == NULL || !cpu->programa_carregado) {
        printf("Nenhum programa carregado!\n");
        return false;
    }

    if (cpu->estado == CPU_HALT) {
        printf("CPU ja esta em estado HALT. Reinicie ou recarregue o programa para executar novamente.\n");
        return false;
    }

    if (cpu->estado == CPU_ERRO) {
        printf("CPU em estado de ERRO. Recarregue ou reinicie o programa.\n");
        return false;
    }

    cpu->estado = CPU_EXECUTANDO;

    if (verboso) {
        printf("\n--- Passo %lu (PC=%u) ---\n",
               cpu->instrucoes_executadas + 1, cpu->pc);
        printf("  [Ciclo de Busca - FETCH]\n");
    }

    /* 1. Executa micro-operacoes do Ciclo de Busca */
    const MicroPrograma *fetch = uc_obter_ciclo_fetch();
    for (int i = 0; i < fetch->num_micro_ops; i++) {
        if (!uc_executar_micro_op(cpu, fetch->micro_ops[i].tipo, verboso)) {
            return false;
        }
    }

    /* 2. Decodifica e obtem o microprograma da instrucao em IR */
    const MicroPrograma *exec = uc_obter_microprograma(cpu->ir.opcode);
    if (exec == NULL) {
        if (verboso) {
            printf("  [ERRO] Microprograma nao encontrado para opcode %d\n", cpu->ir.opcode);
        }
        cpu->estado = CPU_ERRO;
        return false;
    }

    if (verboso) {
        printf("  [Ciclo de Execucao - %s]\n", cpu->ir.texto);
    }

    /* 3. Executa as micro-operacoes da instrucao */
    for (int i = 0; i < exec->num_micro_ops; i++) {
        if (!uc_executar_micro_op(cpu, exec->micro_ops[i].tipo, verboso)) {
            return false;
        }
    }

    cpu->instrucoes_executadas++;

    if (cpu->estado != CPU_HALT && cpu->estado != CPU_ERRO) {
        cpu->estado = CPU_PRONTO;
    }

    if (verboso) {
        printf("  Registradores: R0=%u  R1=%u  R2=%u  R3=%u | PC=%u | Flags(Z=%u C=%u N=%u) | Estado=%s\n",
               cpu->reg[0], cpu->reg[1], cpu->reg[2], cpu->reg[3],
               cpu->pc,
               cpu->flags.zero, cpu->flags.carry, cpu->flags.negativo,
               cpu_estado_str(cpu->estado));
    }

    return true;
}

bool cpu_executar_programa(CPU *cpu, bool verboso) {
    if (cpu == NULL || !cpu->programa_carregado) {
        printf("Nenhum programa carregado! Use a opcao 1 primeiro.\n");
        return false;
    }

    if (cpu->estado == CPU_HALT || cpu->estado == CPU_ERRO) {
        cpu_resetar_estado(cpu);
    }

    unsigned long passos = 0;
    while (cpu->estado != CPU_HALT && cpu->estado != CPU_ERRO) {
        if (passos >= MAX_EXEC_STEPS) {
            printf("\n[AVISO] Limite de %d ciclos atingido (possivel laco infinito).\n",
                   MAX_EXEC_STEPS);
            cpu->estado = CPU_ERRO;
            return false;
        }
        if (!cpu_executar_passo(cpu, verboso)) {
            return false;
        }
        passos++;
    }

    return (cpu->estado == CPU_HALT);
}

void cpu_exibir_registradores(const CPU *cpu) {
    if (cpu == NULL) {
        return;
    }
    printf("\n=========================================\n");
    printf("          ESTADO DA CPU (8 BITS)         \n");
    printf("=========================================\n");
    printf("  R0 : %-3u (0x%02X)   R1 : %-3u (0x%02X)\n",
           cpu->reg[0], cpu->reg[0], cpu->reg[1], cpu->reg[1]);
    printf("  R2 : %-3u (0x%02X)   R3 : %-3u (0x%02X)\n",
           cpu->reg[2], cpu->reg[2], cpu->reg[3], cpu->reg[3]);
    printf("-----------------------------------------\n");
    printf("  PC     : %-3u (0x%02X)\n", cpu->pc, cpu->pc);
    printf("  IR     : %s\n", cpu->ir.valida ? cpu->ir.texto : "(vazio)");
    printf("  MAR    : %-3u      MBR : %-3u\n", cpu->mar, cpu->mbr);
    printf("  Flags  : Z=%u  C=%u  N=%u\n",
           cpu->flags.zero, cpu->flags.carry, cpu->flags.negativo);
    printf("  Estado : %s\n", cpu_estado_str(cpu->estado));
    printf("  Ciclos : %lu instrucoes (%lu micro-ops)\n",
           cpu->instrucoes_executadas, cpu->micro_ciclos);
    printf("=========================================\n");
}

void cpu_exibir_estado_final(const CPU *cpu) {
    if (cpu == NULL) {
        return;
    }

    const char *status_badge = (cpu->estado == CPU_HALT)
                                   ? "Execucao concluida"
                                   : cpu_estado_str(cpu->estado);

    printf("\n=================================================\n");
    printf("  Estado final da CPU        [%s]\n", status_badge);
    printf("-------------------------------------------------\n");
    printf("     R0          R1          R2          R3\n");
    printf("     %-3u         %-3u         %-3u         %-3u\n",
           cpu->reg[0], cpu->reg[1], cpu->reg[2], cpu->reg[3]);
    printf("-------------------------------------------------\n");

    bool alguma_mem = false;
    for (int i = 0; i < MEM_SIZE; i++) {
        if (cpu->mem_modificada[i] || cpu->memoria[i] != 0) {
            printf("  Memoria[%d]%*s%u\n",
                   i,
                   (i < 10) ? 26 : (i < 100 ? 25 : 24),
                   "",
                   cpu->memoria[i]);
            alguma_mem = true;
        }
    }
    if (!alguma_mem) {
        printf("  Memoria modificada               (nenhuma)\n");
    }

    printf("  Estado                           %s\n", cpu_estado_str(cpu->estado));
    printf("=================================================\n");
}

void cpu_exibir_memoria(const CPU *cpu, bool completa) {
    if (cpu == NULL) {
        return;
    }

    printf("\n=====================================================================\n");
    printf("                 MEMORIA DE DADOS (256 x 8 BITS)                     \n");
    printf("=====================================================================\n");

    bool tem_dados = false;
    printf("Posicoes nao-nulas:\n");
    for (int i = 0; i < MEM_SIZE; i++) {
        if (cpu->memoria[i] != 0 || cpu->mem_modificada[i]) {
            printf("  Memoria[%3d] (0x%02X) = %-3u (0x%02X)\n",
                   i, i, cpu->memoria[i], cpu->memoria[i]);
            tem_dados = true;
        }
    }
    if (!tem_dados) {
        printf("  (Todas as 256 posicoes estao zeradas)\n");
    }

    if (completa) {
        printf("\nMapa completo (256 posicoes em hexadecimal):\n");
        printf("     ");
        for (int c = 0; c < 16; c++) {
            printf(" %02X", c);
        }
        printf("\n     ------------------------------------------------\n");
        for (int row = 0; row < 16; row++) {
            printf("%02X | ", row * 16);
            for (int col = 0; col < 16; col++) {
                printf(" %02X", cpu->memoria[row * 16 + col]);
            }
            printf("\n");
        }
    }

    if (cpu->programa_carregado) {
        printf("\nPrograma carregado (%d instrucoes):\n", cpu->num_instrucoes);
        for (int i = 0; i < cpu->num_instrucoes; i++) {
            printf("  [%3d] %s%s\n",
                   i,
                   cpu->programa[i].texto,
                   (i == cpu->pc && cpu->estado != CPU_HALT) ? "  <-- PC" : "");
        }
    }
    printf("=====================================================================\n");
}
