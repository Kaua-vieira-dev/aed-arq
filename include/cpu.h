#ifndef CPU_H
#define CPU_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MEM_SIZE 256
#define NUM_REGS 4
#define MAX_TEXT_LEN 64
#define MAX_MICRO_OPS 8
#define MAX_EXEC_STEPS 10000

typedef enum {
    OP_NOP = 0,
    OP_MOV,
    OP_ADD,
    OP_SUB,
    OP_AND,
    OP_OR,
    OP_LOAD,
    OP_STORE,
    OP_JMP,
    OP_HLT
} Opcode;

typedef enum {
    ULA_PASS_A = 0,
    ULA_PASS_B,
    ULA_ADD,
    ULA_SUB,
    ULA_AND,
    ULA_OR
} UlaOp;

typedef enum {
    CPU_PRONTO = 0,
    CPU_EXECUTANDO,
    CPU_HALT,
    CPU_ERRO
} CpuEstado;

typedef enum {
    MICRO_MAR_FROM_PC = 0,
    MICRO_MBR_FROM_PROG,
    MICRO_IR_FROM_MBR,
    MICRO_PC_INC,
    MICRO_REG_FROM_IMM,
    MICRO_ULA_MOV,
    MICRO_ULA_ADD,
    MICRO_ULA_SUB,
    MICRO_ULA_AND,
    MICRO_ULA_OR,
    MICRO_MAR_FROM_IR_ADDR,
    MICRO_MBR_FROM_MEM,
    MICRO_REG_FROM_MBR,
    MICRO_MBR_FROM_REG,
    MICRO_MEM_FROM_MBR,
    MICRO_PC_FROM_IR_ADDR,
    MICRO_HALT
} MicroOpTipo;

typedef struct {
    uint8_t zero;
    uint8_t carry;
    uint8_t negativo;
} UlaFlags;

typedef struct {
    Opcode opcode;
    uint8_t reg_dest;
    uint8_t reg_src;
    uint8_t valor;        /* Valor imediato ou endereco de memoria/salto (0..255) */
    bool src_is_reg;      /* Diferencia MOV Rx, imm de MOV Rx, Ry */
    bool valida;
    char texto[MAX_TEXT_LEN];
} Instrucao;

typedef struct {
    MicroOpTipo tipo;
    const char *rtl;        /* Representacao RTL da micro-operacao */
    const char *descricao;  /* Descricao didatica */
} MicroInstrucao;

typedef struct {
    Opcode opcode;
    const char *mnemonico;
    int num_micro_ops;
    MicroInstrucao micro_ops[MAX_MICRO_OPS];
} MicroPrograma;

typedef struct {
    uint8_t reg[NUM_REGS];         /* Registradores de proposito geral R0..R3 (8 bits) */
    uint8_t pc;                    /* Program Counter (8 bits) */
    Instrucao ir;                  /* Instruction Register */
    uint8_t mar;                   /* Memory Address Register (8 bits) */
    uint8_t mbr;                   /* Memory Buffer Register (8 bits) */
    uint8_t memoria[MEM_SIZE];     /* Memoria principal de 256 posicoes de 8 bits */
    bool mem_modificada[MEM_SIZE]; /* Marca posicoes escritas pelo programa */

    Instrucao programa[MEM_SIZE];  /* Memoria de instrucoes (representacao textual) */
    int num_instrucoes;
    bool programa_carregado;

    UlaFlags flags;
    CpuEstado estado;
    unsigned long instrucoes_executadas;
    unsigned long micro_ciclos;
} CPU;

/* === Nucleo da CPU === */
void cpu_inicializar(CPU *cpu);
void cpu_resetar_estado(CPU *cpu);
bool cpu_executar_passo(CPU *cpu, bool verboso);
bool cpu_executar_programa(CPU *cpu, bool verboso);
void cpu_exibir_registradores(const CPU *cpu);
void cpu_exibir_estado_final(const CPU *cpu);
void cpu_exibir_memoria(const CPU *cpu, bool completa);
const char *cpu_estado_str(CpuEstado estado);

/* === Unidade Logica e Aritmetica (ULA) === */
uint8_t ula_executar(uint8_t op1, uint8_t op2, UlaOp operacao, UlaFlags *flags);
const char *ula_op_str(UlaOp op);

/* === Unidade de Controle Microprogramada === */
const MicroPrograma *uc_obter_ciclo_fetch(void);
const MicroPrograma *uc_obter_microprograma(Opcode op);
bool uc_executar_micro_op(CPU *cpu, MicroOpTipo tipo, bool verboso);
void uc_exibir_todas_microinstrucoes(void);

/* === Parser / Carregador Assembly === */
bool parser_analisar_linha(const char *linha, Instrucao *inst, char *erro, size_t erro_tam);
bool parser_carregar_arquivo(CPU *cpu, const char *caminho, char *erro, size_t erro_tam);
bool parser_carregar_texto(CPU *cpu, const char *codigo, char *erro, size_t erro_tam);
void parser_carregar_exemplo_padrao(CPU *cpu);
const char *opcode_str(Opcode op);

#endif /* CPU_H */
