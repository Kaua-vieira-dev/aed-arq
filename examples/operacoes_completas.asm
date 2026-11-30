; Demonstracao completa do conjunto minimo de instrucoes
; Endereco 0..10

MOV R0, 15       ; [0] R0 = 15 (0b00001111)
MOV R1, 6        ; [1] R1 = 6  (0b00000110)
ADD R0, R1       ; [2] R0 = 21
STORE R0, 50     ; [3] MEM[50] = 21
SUB R0, R1       ; [4] R0 = 15
MOV R2, 12       ; [5] R2 = 12 (0b00001100)
AND R0, R2       ; [6] R0 = 15 & 12 = 12
OR R0, R1        ; [7] R0 = 12 | 6 = 14
LOAD R3, 50      ; [8] R3 = MEM[50] = 21
JMP 11           ; [9] Desvia para a instrucao 11 (pula a instrucao 10)
MOV R3, 255      ; [10] Nao deve ser executada por causa do JMP 11
HLT              ; [11] Encerra a execucao
