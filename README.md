# Compilador Julia em C

Compilador desenvolvido em linguagem C (C99) para um subconjunto da linguagem **Julia**, como trabalho da disciplina de **Compiladores (AAI)**.

## Integrantes
* Gabriel Andrade Martins Aguiar
* Gabrielle de Souza Costa
* Julia Vitoria Silva
* Taylor Junio Ferreira Almeida

## Arquitetura do Compilador
O projeto implementa as três fases iniciais de um compilador de forma manual:

1. **Análise Léxica (`src/Lexico/`)**: implementada com Autômato Finito Determinístico (AFD), suporte a comentários de linha (`#`) e bloco (`#= ... =#`), tabela de símbolos com tabela hash e registro de erros léxicos.
2. **Análise Sintática (`src/Sintatico/`)**: parser descendente recursivo (LL) com construção e impressão da Árvore Sintática Abstrata (AST) e recuperação de erros em modo pânico.
3. **Análise Semântica (`src/Semantico/`)**: tabela de símbolos por escopo (`global`, `function`, `for`, `while`), verificação de declaração antes do uso, redeclaração no mesmo escopo, compatibilidade de tipos, aridade e tipos de argumentos em chamadas de função, além de validação de `break`, `continue` e `return`.

## Estrutura de Pastas
```text
Compilador_Julia_C/
├── Makefile
├── README.md
├── src/
│   ├── main.c
│   ├── Lexico/      (entrada, erros, lexico, simbolos, token)
│   ├── Sintatico/   (ast, parser)
│   └── Semantico/   (escopo, semantic)
└── tests/
    ├── valido.jl
    ├── erro_sintatico.jl
    └── erro_semantico.jl
```

## Como Compilar

Com `make` (Linux/macOS ou Windows com Make):
```bash
make
```

Ou diretamente com `gcc`:
```bash
gcc -std=c99 -Wall -Wextra -Wpedantic -o compilador src/main.c src/Lexico/*.c src/Sintatico/*.c src/Semantico/*.c
```

## Como Executar os Testes

No Linux/macOS:
```bash
./compilador tests/valido.jl
./compilador tests/erro_sintatico.jl
./compilador tests/erro_semantico.jl
```

No Windows (PowerShell):
```powershell
.\compilador tests\valido.jl
.\compilador tests\erro_sintatico.jl
.\compilador tests\erro_semantico.jl
```

* **`tests/valido.jl`**: programa válido em Julia (conclui sem erros, exibindo tokens, AST e tabelas de símbolos).
* **`tests/erro_sintatico.jl`**: demonstra a detecção e recuperação de erros léxicos e sintáticos.
* **`tests/erro_semantico.jl`**: demonstra a detecção dos erros semânticos (tipos, escopos, aridade e comandos fora de contexto).
