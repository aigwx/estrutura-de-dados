/*
 * main.c - Testes do avaliador de expressoes pos-fixas
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "calculadora.h"

#define TOL 0.001f

static void testar(int num, const char *posfixa, const char *infixa_esperada, float valor_esperado) {
    char buf[512];
    strncpy(buf, posfixa, 511);
    buf[511] = '\0';

    char *infixa = getInFixa(buf);

    /* recarrega buf pois strtok o destroi dentro de getInFixa/getValor */
    strncpy(buf, posfixa, 511);
    float valor = getValor(buf);

    int ok_val = (isnan(valor_esperado) && isnan(valor)) ||
                 (!isnan(valor_esperado) && !isnan(valor) && fabsf(valor - valor_esperado) <= TOL);

    int ok_inf = (infixa_esperada == NULL && infixa == NULL) ||
                 (infixa_esperada != NULL && infixa != NULL &&
                  strcmp(infixa, infixa_esperada) == 0);

    printf("Teste %2d: %s\n", num, posfixa);
    printf("  Infixa  : obtida=%-35s esperada=%s  [%s]\n",
           infixa ? infixa : "NULL",
           infixa_esperada ? infixa_esperada : "NULL",
           ok_inf ? "OK" : "FALHOU");
    printf("  Valor   : obtido=%-12.6f esperado=%-12.6f  [%s]\n",
           valor, valor_esperado,
           ok_val ? "OK" : "FALHOU");
    printf("\n");
}

static void testar_invalido(int num, const char *descricao, const char *posfixa) {
    char buf[512];
    strncpy(buf, posfixa, 511);
    char *infixa = getInFixa(buf);

    strncpy(buf, posfixa, 511);
    float valor = getValor(buf);

    printf("Teste %2d (invalido - %s): %s\n", num, descricao, posfixa);
    printf("  getInFixa => %s  [%s]\n", infixa ? infixa : "NULL", infixa == NULL ? "OK (NULL)" : "FALHOU (deveria ser NULL)");
    printf("  getValor  => %f  [%s]\n\n", valor, isnan(valor) ? "OK (NAN)" : "FALHOU (deveria ser NAN)");
}

int main(void) {
    printf("=== Testes obrigatorios do enunciado ===\n\n");

    /* Enunciado usa espacos na posfixa da tabela */
    testar(1, "3 4 + 5 *",        "(3+4)*5",        35.0f);
    testar(2, "7 2 * 4 +",        "7*2+4",          18.0f);
    testar(3, "8 5 2 4 + * +",    "8+5*(2+4)",      38.0f);
    testar(4, "6 2 / 3 + 4 *",    "(6/2+3)*4",      24.0f);
    testar(5, "9 5 2 8 * 4 + * +","9+5*(2*8+4)",   109.0f);
    testar(6, "2 3 + log 5 /",    "log(2+3)/5",     0.13979f);
    testar(7, "10 log 3 ^ 2 +",   "log(10)^3+2",    3.0f);
    testar(8, "45 60 + 30 cos *",  "(45+60)*cos(30)", 90.9327f);
    testar(9, "0.5 45 sen 2 ^ +",  "0.5+sen(45)^2",  1.0f);

    printf("=== Testes extras do aluno ===\n\n");

    /* Operadores basicos extras */
    testar(10, "10 3 %",           "10%3",           1.0f);
    testar(11, "2 10 ^",           "2^10",           1024.0f);
    testar(12, "3 4 - 2 *",       "(3-4)*2",        -2.0f);
    testar(13, "5 1 2 + 4 * + 3 -","5+(1+2)*4-3", 14.0f);

    /* Funcoes unarias */
    testar(14, "9 raiz",           "raiz(9)",        3.0f);
    testar(15, "90 sen",           "sen(90)",        1.0f);
    testar(16, "0 cos",            "cos(0)",         1.0f);
    testar(17, "45 tg",            "tg(45)",         1.0f);
    testar(18, "100 log",          "log(100)",       2.0f);

    /* Associatividade de ^ (direita) */
    testar(19, "2 3 4 ^ ^",       "2^3^4",          (float)pow(2, pow(3,4)));   /* 2^(3^4) */
    testar(20, "4 2 3 ^ /",       "4/2^3",          0.5f);                       /* 4/(2^3) */

    /* Expressao com numero negativo */
    testar(21, "0 5 -",            "0-5",            -5.0f);

    printf("=== Testes de entradas invalidas ===\n\n");
    printf("Nota: getInFixa so retorna NULL para erros estruturais (token desconhecido,\n");
    printf("operandos insuficientes, pilha nao zerada). Erros semanticos (div/0, log<=0,\n");
    printf("raiz<0) sao detectados apenas em getValor, que retorna NAN.\n\n");

    /* Erros estruturais: ambos devem falhar */
    testar_invalido(22, "operandos insuficientes",   "3 +");
    testar_invalido(23, "sobra operando",            "3 4 5 +");
    testar_invalido(24, "operador desconhecido",     "3 4 ?");
    testar_invalido(25, "expressao vazia",           "");

    /* Erros semanticos: getInFixa converte normalmente; getValor retorna NAN */
    printf("Teste 26 (semantico - divisao por zero): 8 0 /\n");
    {
        char b[64] = "8 0 /"; char *inf = getInFixa(b);
        printf("  getInFixa => %s  [%s]\n", inf ? inf : "NULL",
               inf && strcmp(inf,"8/0")==0 ? "OK (estrutura valida)" : "diferente");
        strcpy(b, "8 0 /"); float v = getValor(b);
        printf("  getValor  => %f  [%s]\n\n", v, isnan(v) ? "OK (NAN)" : "FALHOU");
    }
    printf("Teste 27 (semantico - log de zero): 0 log\n");
    {
        char b[64] = "0 log"; char *inf = getInFixa(b);
        printf("  getInFixa => %s  [%s]\n", inf ? inf : "NULL",
               inf && strcmp(inf,"log(0)")==0 ? "OK (estrutura valida)" : "diferente");
        strcpy(b, "0 log"); float v = getValor(b);
        printf("  getValor  => %f  [%s]\n\n", v, isnan(v) ? "OK (NAN)" : "FALHOU");
    }
    printf("Teste 28 (semantico - log negativo): -5 log\n");
    {
        char b[64] = "-5 log"; char *inf = getInFixa(b);
        printf("  getInFixa => %s  [%s]\n", inf ? inf : "NULL",
               inf && strcmp(inf,"log(-5)")==0 ? "OK (estrutura valida)" : "diferente");
        strcpy(b, "-5 log"); float v = getValor(b);
        printf("  getValor  => %f  [%s]\n\n", v, isnan(v) ? "OK (NAN)" : "FALHOU");
    }
    printf("Teste 29 (semantico - raiz negativa): -4 raiz\n");
    {
        char b[64] = "-4 raiz"; char *inf = getInFixa(b);
        printf("  getInFixa => %s  [%s]\n", inf ? inf : "NULL",
               inf && strcmp(inf,"raiz(-4)")==0 ? "OK (estrutura valida)" : "diferente");
        strcpy(b, "-4 raiz"); float v = getValor(b);
        printf("  getValor  => %f  [%s]\n\n", v, isnan(v) ? "OK (NAN)" : "FALHOU");
    }

    return 0;
}