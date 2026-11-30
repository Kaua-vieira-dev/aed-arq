#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cpu.h"

static void testar_ula(void) {
    UlaFlags flags = {0};

    assert(ula_executar(10, 20, ULA_ADD, &flags) == 30);
    assert(flags.zero == 0 && flags.carry == 0 && flags.negativo == 0);

    /* Overflow de 8 bits: 250 + 10 = 260 -> 4 com Carry=1 */
    assert(ula_executar(250, 10, ULA_ADD, &flags) == 4);
    assert(flags.carry == 1 && flags.zero == 0);

    /* Subtracao com resultado zero */
    assert(ula_executar(15, 15, ULA_SUB, &flags) == 0);
    assert(flags.zero == 1 && flags.carry == 0);

    /* Subtracao com emprestimo (5 - 10 = 251 em 8 bits) */
    assert(ula_executar(5, 10, ULA_SUB, &flags) == 251);
    assert(flags.carry == 1 && flags.negativo == 1);

    /* Operacoes logicas bit a bit */
    assert(ula_executar(0x0F, 0x36, ULA_AND, &flags) == 0x06);
    assert(ula_executar(0x0C, 0x06, ULA_OR, &flags) == 0x0E);
}

static void testar_exemplo_slide4(void) {
    CPU cpu;
    cpu_inicializar(&cpu);
    parser_carregar_exemplo_padrao(&cpu);

    assert(cpu.programa_carregado);
    assert(cpu.num_instrucoes == 5);

    bool ok = cpu_executar_programa(&cpu, false);
    assert(ok);
    assert(cpu.estado == CPU_HALT);
    assert(cpu.reg[0] == 30);
    assert(cpu.reg[1] == 20);
    assert(cpu.reg[2] == 0);
    assert(cpu.reg[3] == 0);
    assert(cpu.memoria[100] == 30);
    assert(cpu.mem_modificada[100] == true);
    assert(cpu.instrucoes_executadas == 5);
}

static void testar_conjunto_completo_instrucoes(void) {
    CPU cpu;
    char erro[128] = {0};
    bool carregou = parser_carregar_arquivo(
        &cpu, "examples/operacoes_completas.asm", erro, sizeof(erro));
    assert(carregou);

    bool ok = cpu_executar_programa(&cpu, false);
    assert(ok);
    assert(cpu.estado == CPU_HALT);
    assert(cpu.reg[0] == 14);
    assert(cpu.reg[1] == 6);
    assert(cpu.reg[2] == 12);
    assert(cpu.reg[3] == 21); /* JMP pulou MOV R3, 255 */
    assert(cpu.memoria[50] == 21);
}

static void testar_passo_a_passo_e_microcodigo(void) {
    CPU cpu;
    cpu_inicializar(&cpu);
    parser_carregar_exemplo_padrao(&cpu);

    assert(uc_obter_ciclo_fetch()->num_micro_ops == 4);
    assert(uc_obter_microprograma(OP_LOAD)->num_micro_ops == 3);
    assert(uc_obter_microprograma(OP_STORE)->num_micro_ops == 3);
    assert(uc_obter_microprograma(OP_HLT)->num_micro_ops == 1);

    /* Passo 1: MOV R0, 10 */
    assert(cpu_executar_passo(&cpu, false));
    assert(cpu.pc == 1);
    assert(cpu.reg[0] == 10);

    /* Passo 2: MOV R1, 20 */
    assert(cpu_executar_passo(&cpu, false));
    assert(cpu.pc == 2);
    assert(cpu.reg[1] == 20);

    /* Passo 3: ADD R0, R1 */
    assert(cpu_executar_passo(&cpu, false));
    assert(cpu.pc == 3);
    assert(cpu.reg[0] == 30);

    /* Passo 4: STORE R0, 100 */
    assert(cpu_executar_passo(&cpu, false));
    assert(cpu.pc == 4);
    assert(cpu.memoria[100] == 30);

    /* Passo 5: HLT */
    assert(cpu_executar_passo(&cpu, false));
    assert(cpu.estado == CPU_HALT);
}

static void testar_erros_parser(void) {
    Instrucao inst;
    char erro[128] = {0};

    assert(!parser_analisar_linha("MOV R4, 10", &inst, erro, sizeof(erro)));
    assert(!parser_analisar_linha("MOV R0, 300", &inst, erro, sizeof(erro)));
    assert(!parser_analisar_linha("MUL R0, R1", &inst, erro, sizeof(erro)));
    assert(!parser_analisar_linha("HLT 1", &inst, erro, sizeof(erro)));
    assert(!parser_analisar_linha("JMP 256", &inst, erro, sizeof(erro)));
}

int main(void) {
    testar_ula();
    testar_exemplo_slide4();
    testar_conjunto_completo_instrucoes();
    testar_passo_a_passo_e_microcodigo();
    testar_erros_parser();

    printf("Todos os testes da CPU de 8 bits passaram com sucesso!\n");
    return 0;
}
