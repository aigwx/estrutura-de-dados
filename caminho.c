#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "caminho.h"

/* -----------------------------------------------------------------------
   Funcoes auxiliares internas
   ----------------------------------------------------------------------- */

/* Cria e retorna um novo no Posicao com as coordenadas dadas. */
static Posicao * CriarPosicao(int x, int y) {
    Posicao *p = (Posicao *) malloc(sizeof(Posicao));
    if (p == NULL) return NULL;
    p->X       = x;
    p->Y       = y;
    p->Proximo = NULL;
    return p;
}

/* Libera todos os nos de uma lista de Posicao. */
static void LiberarListaPosicao(Posicao *p) {
    while (p != NULL) {
        Posicao *prox = p->Proximo;
        free(p);
        p = prox;
    }
}

/* Libera todos os nos de uma lista de Comando. */
static void LiberarListaComando(Comando *c) {
    while (c != NULL) {
        Comando *prox = c->Proximo;
        free(c);
        c = prox;
    }
}

/* Verifica se um caractere e um comando valido. */
static int ComandoValido(char dir) {
    return (dir == 'N' || dir == 'S' || dir == 'L' || dir == 'O');
}

/* -----------------------------------------------------------------------
   1. InicializarCaminho
   ----------------------------------------------------------------------- */
Caminho * InicializarCaminho(const char *Sequencia, int xInicial, int yInicial) {
    if (Sequencia == NULL) return NULL;

    /* Aloca o Caminho */
    Caminho *C = (Caminho *) malloc(sizeof(Caminho));
    if (C == NULL) return NULL;

    C->Inicio    = NULL;
    C->Fim       = NULL;
    C->Historico = NULL;
    C->Instrucoes = NULL;
    C->N         = 0;

    /* --- Monta a lista de Comandos e valida cada caractere --- */
    Comando *cabeca  = NULL;
    Comando *ultimo  = NULL;
    int      total   = 0;

    for (int i = 0; Sequencia[i] != '\0'; i++) {
        if (!ComandoValido(Sequencia[i])) {
            /* Comando invalido: libera o que ja foi alocado e retorna NULL */
            LiberarListaComando(cabeca);
            free(C);
            return NULL;
        }

        Comando *novo = (Comando *) malloc(sizeof(Comando));
        if (novo == NULL) {
            LiberarListaComando(cabeca);
            free(C);
            return NULL;
        }
        novo->Direcao = Sequencia[i];
        novo->Proximo = NULL;

        if (cabeca == NULL) {
            cabeca = novo;
            ultimo = novo;
        } else {
            ultimo->Proximo = novo;
            ultimo = novo;
        }
        total++;
    }

    C->Instrucoes = cabeca;
    C->N          = total;

    /* --- Calcula posicao inicial e final percorrendo os comandos --- */
    C->Inicio = CriarPosicao(xInicial, yInicial);
    if (C->Inicio == NULL) {
        LiberarListaComando(C->Instrucoes);
        free(C);
        return NULL;
    }

    int x = xInicial;
    int y = yInicial;

    Comando *cmd = C->Instrucoes;
    while (cmd != NULL) {
        switch (cmd->Direcao) {
            case 'N': y++; break;
            case 'S': y--; break;
            case 'L': x++; break;
            case 'O': x--; break;
        }
        cmd = cmd->Proximo;
    }

    C->Fim = CriarPosicao(x, y);
    if (C->Fim == NULL) {
        free(C->Inicio);
        LiberarListaComando(C->Instrucoes);
        free(C);
        return NULL;
    }

    /* Historico e preenchido apenas quando HistoricoPosicoes for chamada */
    C->Historico = NULL;

    return C;
}

/* -----------------------------------------------------------------------
   2. DestruirCaminho
   ----------------------------------------------------------------------- */
void DestruirCaminho(Caminho *C) {
    if (C == NULL) return;

    /* Libera posicao inicial (alocada independentemente) */
    if (C->Inicio != NULL) {
        free(C->Inicio);
        C->Inicio = NULL;
    }

    /* Libera posicao final (alocada independentemente) */
    if (C->Fim != NULL) {
        free(C->Fim);
        C->Fim = NULL;
    }

    /* Libera historico (lista encadeada de Posicao) */
    if (C->Historico != NULL) {
        LiberarListaPosicao(C->Historico);
        C->Historico = NULL;
    }

    /* Libera lista de comandos */
    if (C->Instrucoes != NULL) {
        LiberarListaComando(C->Instrucoes);
        C->Instrucoes = NULL;
    }

    free(C);
}

/* -----------------------------------------------------------------------
   3. DeterminarFim
   ----------------------------------------------------------------------- */
Posicao * DeterminarFim(Caminho *C) {
    if (C == NULL) return NULL;
    return C->Fim;
}

/* -----------------------------------------------------------------------
   4. HistoricoPosicoes
   ----------------------------------------------------------------------- */
Posicao * HistoricoPosicoes(Caminho *C) {
    if (C == NULL || C->Inicio == NULL) return NULL;

    /* Se o historico ja foi gerado, libera antes de regenerar */
    if (C->Historico != NULL) {
        LiberarListaPosicao(C->Historico);
        C->Historico = NULL;
    }

    /* Reconstroi o historico simulando os movimentos */
    int x = C->Inicio->X;
    int y = C->Inicio->Y;

    Posicao *cabeca = CriarPosicao(x, y);
    if (cabeca == NULL) return NULL;

    Posicao *ultimo = cabeca;

    Comando *cmd = C->Instrucoes;
    while (cmd != NULL) {
        switch (cmd->Direcao) {
            case 'N': y++; break;
            case 'S': y--; break;
            case 'L': x++; break;
            case 'O': x--; break;
        }

        Posicao *nova = CriarPosicao(x, y);
        if (nova == NULL) {
            LiberarListaPosicao(cabeca);
            return NULL;
        }
        ultimo->Proximo = nova;
        ultimo = nova;

        cmd = cmd->Proximo;
    }

    C->Historico = cabeca;
    return C->Historico;
}

/* -----------------------------------------------------------------------
   5. CalcularDistanciaTotal
   ----------------------------------------------------------------------- */
int CalcularDistanciaTotal(Caminho *C) {
    if (C == NULL) return -1;
    /* Cada comando e um deslocamento unitario, entao a distancia total
       e simplesmente o numero de instrucoes. */
    return C->N;
}

/* -----------------------------------------------------------------------
   6. CalcularDistanciaGeometrica
   ----------------------------------------------------------------------- */
double CalcularDistanciaGeometrica(Caminho *C) {
    if (C == NULL || C->Inicio == NULL || C->Fim == NULL) return -1.0;

    double dx = (double)(C->Fim->X - C->Inicio->X);
    double dy = (double)(C->Fim->Y - C->Inicio->Y);

    return sqrt(dx * dx + dy * dy);
}

/* -----------------------------------------------------------------------
   7. CalcularDistanciaManhattan
   ----------------------------------------------------------------------- */
int CalcularDistanciaManhattan(Caminho *C) {
    if (C == NULL || C->Inicio == NULL || C->Fim == NULL) return -1;

    int dx = abs(C->Fim->X - C->Inicio->X);
    int dy = abs(C->Fim->Y - C->Inicio->Y);

    return dx + dy;
}

/* -----------------------------------------------------------------------
   8. ContarInstrucoes
   ----------------------------------------------------------------------- */
int ContarInstrucoes(Caminho *C) {
    if (C == NULL) return -1;
    return C->N;
}
