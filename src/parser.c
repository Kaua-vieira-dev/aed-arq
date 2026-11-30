#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu.h"

static void str_to_upper(char *s) {
    while (*s) {
        *s = (char)toupper((unsigned char)*s);
        s++;
    }
}

static char *trim_whitespace(char *s) {
    while (*s && isspace((unsigned char)*s)) {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

static void remover_comentario(char *s) {
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] == ';' || s[i] == '#') {
            s[i] = '\0';
            break;
        }
        if (s[i] == '/' && s[i + 1] == '/') {
            s[i] = '\0';
            break;
        }
    }
}

static bool parse_registrador(const char *tok, uint8_t *reg_out) {
    if (tok == NULL) {
        return false;
    }
    if ((tok[0] == 'R' || tok[0] == 'r') &&
        tok[1] >= '0' && tok[1] <= '3' &&
        tok[2] == '\0') {
        *reg_out = (uint8_t)(tok[1] - '0');
        return true;
    }
    return false;
}

static bool parse_byte(const char *tok, uint8_t *val_out) {
    if (tok == NULL || *tok == '\0') {
        return false;
    }
    char *end = NULL;
    errno = 0;
    long val = strtol(tok, &end, 0); /* Suporta decimal e hexadecimal (0x..) */
    if (errno != 0 || end == tok || *end != '\0') {
        return false;
    }
    if (val < 0 || val > 255) {
        return false;
    }
    *val_out = (uint8_t)val;
    return true;
}

const char *opcode_str(Opcode op) {
    switch (op) {
        case OP_NOP:   return "NOP";
        case OP_MOV:   return "MOV";
        case OP_ADD:   return "ADD";
        case OP_SUB:   return "SUB";
        case OP_AND:   return "AND";
        case OP_OR:    return "OR";
        case OP_LOAD:  return "LOAD";
        case OP_STORE: return "STORE";
        case OP_JMP:   return "JMP";
        case OP_HLT:   return "HLT";
        default:       return "INVALIDO";
    }
}

bool parser_analisar_linha(const char *linha, Instrucao *inst, char *erro, size_t erro_tam) {
    if (linha == NULL || inst == NULL) {
        return false;
    }

    memset(inst, 0, sizeof(*inst));

    char buf[256];
    snprintf(buf, sizeof(buf), "%s", linha);
    remover_comentario(buf);
    char *limpa = trim_whitespace(buf);

    if (*limpa == '\0') {
        /* Linha vazia ou apenas comentario */
        inst->opcode = OP_NOP;
        inst->valida = false;
        return true;
    }

    /* Normaliza virgulas para espacos na copia de tokenizacao */
    char work[256];
    snprintf(work, sizeof(work), "%s", limpa);
    for (size_t i = 0; work[i] != '\0'; i++) {
        if (work[i] == ',') {
            work[i] = ' ';
        }
    }

    char *tokens[4] = { NULL, NULL, NULL, NULL };
    int ntok = 0;
    char *p = work;
    while (*p != '\0' && ntok < 4) {
        while (*p && isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        tokens[ntok++] = p;
        while (*p && !isspace((unsigned char)*p)) {
            p++;
        }
        if (*p != '\0') {
            *p++ = '\0';
        }
    }

    if (ntok == 0) {
        inst->opcode = OP_NOP;
        inst->valida = false;
        return true;
    }

    char mnem[32];
    snprintf(mnem, sizeof(mnem), "%s", tokens[0]);
    str_to_upper(mnem);

    if (strcmp(mnem, "HLT") == 0) {
        if (ntok != 1) {
            snprintf(erro, erro_tam, "HLT nao aceita operandos");
            return false;
        }
        inst->opcode = OP_HLT;
        inst->valida = true;
        snprintf(inst->texto, sizeof(inst->texto), "HLT");
        return true;
    }

    if (strcmp(mnem, "JMP") == 0) {
        if (ntok != 2 || !parse_byte(tokens[1], &inst->valor)) {
            snprintf(erro, erro_tam, "JMP exige endereco valido (0..255)");
            return false;
        }
        inst->opcode = OP_JMP;
        inst->valida = true;
        snprintf(inst->texto, sizeof(inst->texto), "JMP %u", inst->valor);
        return true;
    }

    if (strcmp(mnem, "MOV") == 0) {
        if (ntok != 3 || !parse_registrador(tokens[1], &inst->reg_dest)) {
            snprintf(erro, erro_tam, "Uso esperado: MOV Rx, <valor 0..255 ou Ry>");
            return false;
        }
        if (parse_registrador(tokens[2], &inst->reg_src)) {
            inst->src_is_reg = true;
            snprintf(inst->texto, sizeof(inst->texto), "MOV R%u, R%u",
                     inst->reg_dest, inst->reg_src);
        } else if (parse_byte(tokens[2], &inst->valor)) {
            inst->src_is_reg = false;
            snprintf(inst->texto, sizeof(inst->texto), "MOV R%u, %u",
                     inst->reg_dest, inst->valor);
        } else {
            snprintf(erro, erro_tam, "Operando de origem invalido em MOV (esperado 0..255 ou R0..R3)");
            return false;
        }
        inst->opcode = OP_MOV;
        inst->valida = true;
        return true;
    }

    if (strcmp(mnem, "ADD") == 0 || strcmp(mnem, "SUB") == 0 ||
        strcmp(mnem, "AND") == 0 || strcmp(mnem, "OR") == 0) {
        if (ntok != 3 ||
            !parse_registrador(tokens[1], &inst->reg_dest) ||
            !parse_registrador(tokens[2], &inst->reg_src)) {
            snprintf(erro, erro_tam, "Uso esperado: %s Rx, Ry (R0..R3)", mnem);
            return false;
        }
        if (strcmp(mnem, "ADD") == 0) inst->opcode = OP_ADD;
        else if (strcmp(mnem, "SUB") == 0) inst->opcode = OP_SUB;
        else if (strcmp(mnem, "AND") == 0) inst->opcode = OP_AND;
        else inst->opcode = OP_OR;

        inst->src_is_reg = true;
        inst->valida = true;
        snprintf(inst->texto, sizeof(inst->texto), "%s R%u, R%u",
                 mnem, inst->reg_dest, inst->reg_src);
        return true;
    }

    if (strcmp(mnem, "LOAD") == 0) {
        if (ntok != 3 ||
            !parse_registrador(tokens[1], &inst->reg_dest) ||
            !parse_byte(tokens[2], &inst->valor)) {
            snprintf(erro, erro_tam, "Uso esperado: LOAD Rx, <endereco 0..255>");
            return false;
        }
        inst->opcode = OP_LOAD;
        inst->valida = true;
        snprintf(inst->texto, sizeof(inst->texto), "LOAD R%u, %u",
                 inst->reg_dest, inst->valor);
        return true;
    }

    if (strcmp(mnem, "STORE") == 0) {
        if (ntok != 3 ||
            !parse_registrador(tokens[1], &inst->reg_src) ||
            !parse_byte(tokens[2], &inst->valor)) {
            snprintf(erro, erro_tam, "Uso esperado: STORE Rx, <endereco 0..255>");
            return false;
        }
        inst->opcode = OP_STORE;
        inst->valida = true;
        snprintf(inst->texto, sizeof(inst->texto), "STORE R%u, %u",
                 inst->reg_src, inst->valor);
        return true;
    }

    snprintf(erro, erro_tam, "Instrucao desconhecida: '%s'", tokens[0]);
    return false;
}

bool parser_carregar_texto(CPU *cpu, const char *codigo, char *erro, size_t erro_tam) {
    if (cpu == NULL || codigo == NULL) {
        snprintf(erro, erro_tam, "Parametros invalidos");
        return false;
    }

    cpu_inicializar(cpu);

    char *copia = malloc(strlen(codigo) + 1);
    if (copia == NULL) {
        snprintf(erro, erro_tam, "Falha de alocacao de memoria");
        return false;
    }
    strcpy(copia, codigo);

    int num_linha = 0;
    int endereco = 0;
    char *cursor = copia;

    while (cursor != NULL && *cursor != '\0') {
        num_linha++;
        char *nova_linha = strchr(cursor, '\n');
        if (nova_linha != NULL) {
            *nova_linha = '\0';
        }

        Instrucao inst;
        char err_linha[128] = {0};
        if (!parser_analisar_linha(cursor, &inst, err_linha, sizeof(err_linha))) {
            snprintf(erro, erro_tam, "Linha %d: %s", num_linha, err_linha);
            free(copia);
            cpu_inicializar(cpu);
            return false;
        }

        if (inst.valida) {
            if (endereco >= MEM_SIZE) {
                snprintf(erro, erro_tam, "Programa excede o limite de %d posicoes", MEM_SIZE);
                free(copia);
                cpu_inicializar(cpu);
                return false;
            }
            cpu->programa[endereco++] = inst;
        }

        if (nova_linha != NULL) {
            cursor = nova_linha + 1;
        } else {
            break;
        }
    }

    free(copia);

    if (endereco == 0) {
        snprintf(erro, erro_tam, "Nenhuma instrucao valida encontrada");
        return false;
    }

    cpu->num_instrucoes = endereco;
    cpu->programa_carregado = true;
    cpu->estado = CPU_PRONTO;
    return true;
}

bool parser_carregar_arquivo(CPU *cpu, const char *caminho, char *erro, size_t erro_tam) {
    if (caminho == NULL || *caminho == '\0') {
        snprintf(erro, erro_tam, "Caminho de arquivo vazio");
        return false;
    }

    FILE *f = fopen(caminho, "r");
    if (f == NULL) {
        snprintf(erro, erro_tam, "Nao foi possivel abrir o arquivo '%s'", caminho);
        return false;
    }

    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (tam < 0 || tam > 1024 * 1024) {
        fclose(f);
        snprintf(erro, erro_tam, "Tamanho de arquivo invalido");
        return false;
    }

    char *conteudo = malloc((size_t)tam + 1);
    if (conteudo == NULL) {
        fclose(f);
        snprintf(erro, erro_tam, "Sem memoria para ler o arquivo");
        return false;
    }

    size_t lidos = fread(conteudo, 1, (size_t)tam, f);
    conteudo[lidos] = '\0';
    fclose(f);

    bool ok = parser_carregar_texto(cpu, conteudo, erro, erro_tam);
    free(conteudo);
    return ok;
}

void parser_carregar_exemplo_padrao(CPU *cpu) {
    const char *exemplo =
        "MOV R0, 10\n"
        "MOV R1, 20\n"
        "ADD R0, R1\n"
        "STORE R0, 100\n"
        "HLT\n";
    char erro[128] = {0};
    parser_carregar_texto(cpu, exemplo, erro, sizeof(erro));
}
