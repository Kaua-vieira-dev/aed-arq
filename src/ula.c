#include "cpu.h"

uint8_t ula_executar(uint8_t op1, uint8_t op2, UlaOp operacao, UlaFlags *flags) {
    uint8_t resultado = 0;
    uint8_t carry = 0;

    switch (operacao) {
        case ULA_PASS_A:
            resultado = op1;
            break;

        case ULA_PASS_B:
            resultado = op2;
            break;

        case ULA_ADD: {
            uint16_t soma = (uint16_t)op1 + (uint16_t)op2;
            resultado = (uint8_t)(soma & 0xFF);
            carry = (soma > 0xFF) ? 1 : 0;
            break;
        }

        case ULA_SUB: {
            uint16_t diff = (uint16_t)op1 - (uint16_t)op2;
            resultado = (uint8_t)(diff & 0xFF);
            carry = (op1 < op2) ? 1 : 0; /* Emprestimo (borrow) */
            break;
        }

        case ULA_AND:
            resultado = (uint8_t)(op1 & op2);
            break;

        case ULA_OR:
            resultado = (uint8_t)(op1 | op2);
            break;
    }

    if (flags != NULL) {
        flags->zero = (resultado == 0) ? 1 : 0;
        flags->carry = carry;
        flags->negativo = ((resultado & 0x80) != 0) ? 1 : 0;
    }

    return resultado;
}

const char *ula_op_str(UlaOp op) {
    switch (op) {
        case ULA_PASS_A: return "PASS_A";
        case ULA_PASS_B: return "PASS_B";
        case ULA_ADD:    return "ADD";
        case ULA_SUB:    return "SUB";
        case ULA_AND:    return "AND";
        case ULA_OR:     return "OR";
        default:         return "DESCONHECIDA";
    }
}
