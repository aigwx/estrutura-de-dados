#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "caminho.h"


static Posicao * CriarPosicao(int x, int y) {
    Posicao *p = (Posicao *) malloc(sizeof(Posicao));
    if (p == NULL) return NULL;
    p->X       = x;
    p->Y       = y;
    p->Proximo = NULL;
    return p;
}

static void LiberarListaPosicao(Posicao *p) {
    while (p != NULL) {
        Posicao *prox = p->Proximo;
        free(p);
        p = prox;
    }
}

static void LiberarListaComando(Comando *c) {
    while (c != NULL) {
        Comando *prox = c->Proximo;
        free(c);
        c = prox;
    }
}

static int ComandoValido(char dir) {
    return (dir == 'N' || dir == 'S' || dir == 'L' || dir == 'O');
}

Caminho * InicializarCaminho(const char *Sequencia, int xInicial, int yInicial) {
    if (Sequencia == NULL) return NULL;


    Caminho *C = (Caminho *) malloc(sizeof(Caminho));
    if (C == NULL) return NULL;

    C->Inicio    = NULL;
    C->Fim       = NULL;
    C->Historico = NULL;
    C->Instrucoes = NULL;
    C->N         = 0;

    Comando *cabeca  = NULL;
    Comando *ultimo  = NULL;
    int      total   = 0;

    for (int i = 0; Sequencia[i] != '\0'; i++) {
        if (!ComandoValido(Sequencia[i])) {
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

    C->Historico = NULL;

    return C;
}

void DestruirCaminho(Caminho *C) {
    if (C == NULL) return;

    if (C->Inicio != NULL) {
        free(C->Inicio);
        C->Inicio = NULL;
    }

    if (C->Fim != NULL) {
        free(C->Fim);
        C->Fim = NULL;
    }

    if (C->Historico != NULL) {
        LiberarListaPosicao(C->Historico);
        C->Historico = NULL;
    }

    if (C->Instrucoes != NULL) {
        LiberarListaComando(C->Instrucoes);
        C->Instrucoes = NULL;
    }

    free(C);
}
Posicao * DeterminarFim(Caminho *C) {
    if (C == NULL) return NULL;
    return C->Fim;
}

Posicao * HistoricoPosicoes(Caminho *C) {
    if (C == NULL || C->Inicio == NULL) return NULL;
    if (C->Historico != NULL) {
        LiberarListaPosicao(C->Historico);
        C->Historico = NULL;
    }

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

int CalcularDistanciaTotal(Caminho *C) {
    if (C == NULL) return -1;
    return C->N;
}

double CalcularDistanciaGeometrica(Caminho *C) {
    if (C == NULL || C->Inicio == NULL || C->Fim == NULL) return -1.0;

    double dx = (double)(C->Fim->X - C->Inicio->X);
    double dy = (double)(C->Fim->Y - C->Inicio->Y);

    return sqrt(dx * dx + dy * dy);
}

int CalcularDistanciaManhattan(Caminho *C) {
    if (C == NULL || C->Inicio == NULL || C->Fim == NULL) return -1;

    int dx = abs(C->Fim->X - C->Inicio->X);
    int dy = abs(C->Fim->Y - C->Inicio->Y);

    return dx + dy;
}

int ContarInstrucoes(Caminho *C) {
    if (C == NULL) return -1;
    return C->N;
}
