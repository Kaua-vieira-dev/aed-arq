#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu.h"

static bool ler_linha(char *buf, size_t tam) {
    if (fgets(buf, (int)tam, stdin) == NULL) {
        return false;
    }
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
    return true;
}

static void menu_carregar_programa(CPU *cpu) {
    char linha[256];
    char erro[256] = {0};

    printf("\n--- Carregar Programa ---\n");
    printf("1 - Carregar exemplo padrao (Slide 4: MOV/ADD/STORE/HLT)\n");
    printf("2 - Carregar a partir de arquivo (.asm)\n");
    printf("3 - Digitar instrucoes Assembly manualmente\n");
    printf("Escolha: ");

    if (!ler_linha(linha, sizeof(linha))) {
        return;
    }

    int op = atoi(linha);
    if (op == 1) {
        parser_carregar_exemplo_padrao(cpu);
        printf("Programa de exemplo carregado com sucesso (%d instrucoes):\n",
               cpu->num_instrucoes);
        for (int i = 0; i < cpu->num_instrucoes; i++) {
            printf("  [%d] %s\n", i, cpu->programa[i].texto);
        }
    } else if (op == 2) {
        printf("Caminho do arquivo (ex: examples/exemplo.asm): ");
        if (!ler_linha(linha, sizeof(linha))) {
            return;
        }
        if (parser_carregar_arquivo(cpu, linha, erro, sizeof(erro))) {
            printf("Arquivo '%s' carregado com sucesso (%d instrucoes).\n",
                   linha, cpu->num_instrucoes);
        } else {
            printf("Erro ao carregar arquivo: %s\n", erro);
        }
    } else if (op == 3) {
        printf("Digite as instrucoes Assembly (uma por linha). Digite FIM para concluir:\n");
        char codigo[8192];
        codigo[0] = '\0';
        int n = 0;

        while (1) {
            printf("  [%d]> ", n);
            if (!ler_linha(linha, sizeof(linha))) {
                break;
            }
            if (strcmp(linha, "FIM") == 0 || strcmp(linha, "fim") == 0) {
                break;
            }
            if (strlen(codigo) + strlen(linha) + 2 >= sizeof(codigo)) {
                printf("Buffer de entrada cheio.\n");
                break;
            }
            strcat(codigo, linha);
            strcat(codigo, "\n");
            if (linha[0] != '\0' && linha[0] != ';' && linha[0] != '#') {
                n++;
            }
        }

        if (parser_carregar_texto(cpu, codigo, erro, sizeof(erro))) {
            printf("Programa carregado com sucesso (%d instrucoes).\n",
                   cpu->num_instrucoes);
        } else {
            printf("Erro ao analisar programa: %s\n", erro);
        }
    } else {
        printf("Opcao invalida.\n");
    }
}

static void menu_passo_a_passo(CPU *cpu) {
    if (!cpu->programa_carregado) {
        printf("\nNenhum programa carregado! Use a opcao 1 primeiro.\n");
        return;
    }

    if (cpu->estado == CPU_HALT || cpu->estado == CPU_ERRO) {
        printf("\nPrograma ja finalizado (%s). Reiniciando estado da CPU para nova execucao passo a passo...\n",
               cpu_estado_str(cpu->estado));
        cpu_resetar_estado(cpu);
    }

    char entrada[32];
    printf("\nModo passo a passo iniciado (pressione ENTER para avancar ou 'q' para voltar ao menu).\n");

    while (cpu->estado != CPU_HALT && cpu->estado != CPU_ERRO) {
        if (!cpu_executar_passo(cpu, true)) {
            break;
        }
        if (cpu->estado == CPU_HALT) {
            cpu_exibir_estado_final(cpu);
            break;
        }
        printf("\n[ENTER] proximo passo | [q] voltar ao menu: ");
        if (!ler_linha(entrada, sizeof(entrada))) {
            break;
        }
        if (entrada[0] == 'q' || entrada[0] == 'Q') {
            break;
        }
    }
}

static void exibir_menu(void) {
    printf("\n=========================================\n");
    printf("          SIMULADOR CPU 8 BITS\n");
    printf("=========================================\n\n");
    printf("1 - Carregar programa\n");
    printf("2 - Executar programa\n");
    printf("3 - Executar passo a passo\n");
    printf("4 - Exibir registradores\n");
    printf("5 - Exibir memoria\n");
    printf("6 - Exibir microinstrucoes\n");
    printf("0 - Sair\n\n");
    printf("Escolha: ");
}

int main(int argc, char *argv[]) {
    CPU cpu;
    cpu_inicializar(&cpu);

    /* Suporte a execucao direta via linha de comando para testes/automacao */
    if (argc >= 2) {
        char erro[256] = {0};
        if (strcmp(argv[1], "--demo") == 0) {
            parser_carregar_exemplo_padrao(&cpu);
            cpu_executar_programa(&cpu, true);
            cpu_exibir_estado_final(&cpu);
            return (cpu.estado == CPU_HALT) ? 0 : 1;
        }

        const char *caminho = argv[1];
        if (strcmp(argv[1], "--run") == 0 && argc >= 3) {
            caminho = argv[2];
        }

        if (!parser_carregar_arquivo(&cpu, caminho, erro, sizeof(erro))) {
            fprintf(stderr, "Erro ao carregar '%s': %s\n", caminho, erro);
            return 1;
        }
        bool ok = cpu_executar_programa(&cpu, true);
        cpu_exibir_estado_final(&cpu);
        return ok ? 0 : 1;
    }

    char entrada[64];
    while (1) {
        exibir_menu();
        if (!ler_linha(entrada, sizeof(entrada))) {
            printf("\nEncerrando simulador.\n");
            break;
        }

        if (entrada[0] == '\0') {
            continue;
        }

        char *end = NULL;
        long escolha = strtol(entrada, &end, 10);
        if (*end != '\0') {
            printf("Opcao invalida. Digite um numero de 0 a 6.\n");
            continue;
        }

        switch (escolha) {
            case 1:
                menu_carregar_programa(&cpu);
                break;

            case 2:
                if (cpu_executar_programa(&cpu, true)) {
                    cpu_exibir_estado_final(&cpu);
                } else if (cpu.estado == CPU_ERRO) {
                    cpu_exibir_estado_final(&cpu);
                }
                break;

            case 3:
                menu_passo_a_passo(&cpu);
                break;

            case 4:
                cpu_exibir_registradores(&cpu);
                break;

            case 5:
                cpu_exibir_memoria(&cpu, true);
                break;

            case 6:
                uc_exibir_todas_microinstrucoes();
                break;

            case 0:
                printf("Saindo do simulador. Ate logo!\n");
                return 0;

            default:
                printf("Opcao invalida. Escolha entre 0 e 6.\n");
                break;
        }
    }

    return 0;
}
