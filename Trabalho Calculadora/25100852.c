#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include "calculadora.h"



#define MAX_PILHA  256
#define MAX_EXPR   1024  
#define MAX_TOKEN  64

typedef struct {
    float dados[MAX_PILHA];
    int   topo;
} PilhaFloat;

static void pf_init  (PilhaFloat *p)           { p->topo = -1; }
static int  pf_vazia (PilhaFloat *p)           { return p->topo < 0; }
static int  pf_push  (PilhaFloat *p, float v)  { if (p->topo >= MAX_PILHA-1) return 0; p->dados[++p->topo] = v; return 1; }
static int  pf_pop   (PilhaFloat *p, float *v) { if (pf_vazia(p)) return 0; *v = p->dados[p->topo--]; return 1; }



static int eh_operador(const char *tok) {
    return (strcmp(tok,"+") == 0 || strcmp(tok,"-") == 0 ||
            strcmp(tok,"*") == 0 || strcmp(tok,"/") == 0 ||
            strcmp(tok,"%") == 0 || strcmp(tok,"^") == 0);
}

static int eh_funcao(const char *tok) {
    return (strcmp(tok,"raiz") == 0 || strcmp(tok,"sen") == 0 ||
            strcmp(tok,"cos")  == 0 || strcmp(tok,"tg")  == 0 ||
            strcmp(tok,"log")  == 0);
}

static int eh_numero(const char *tok) {
    if (*tok == '\0') return 0;
    int i = 0;
    if (tok[i] == '-') i++;
    if (tok[i] == '\0') return 0;
    int tem_ponto = 0;
    for (; tok[i] != '\0'; i++) {
        if (tok[i] == '.') {
            if (tem_ponto) return 0;
            tem_ponto = 1;
        } else if (!isdigit((unsigned char)tok[i])) {
            return 0;
        }
    }
    return 1;
}

static int precedencia(const char *op) {
    if (strcmp(op,"+") == 0 || strcmp(op,"-") == 0) return 1;
    if (strcmp(op,"*") == 0 || strcmp(op,"/") == 0 || strcmp(op,"%") == 0) return 2;
    if (strcmp(op,"^") == 0) return 3;
    return 0;
}


static int assoc_esq(const char *op) {
    return strcmp(op, "^") != 0;
}


float getValor(char *Str) {
    if (Str == NULL) return NAN;

    PilhaFloat pilha;
    pf_init(&pilha);

    char buf[512];
    strncpy(buf, Str, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';

    char *tok = strtok(buf, " \t");
    while (tok != NULL) {

        if (eh_numero(tok)) {
            if (!pf_push(&pilha, (float)atof(tok))) return NAN;

        } else if (eh_operador(tok)) {
            float b, a;
            if (!pf_pop(&pilha, &b) || !pf_pop(&pilha, &a)) return NAN;

            float r;
            if      (strcmp(tok,"+") == 0) r = a + b;
            else if (strcmp(tok,"-") == 0) r = a - b;
            else if (strcmp(tok,"*") == 0) r = a * b;
            else if (strcmp(tok,"/") == 0) { if (b == 0.0f) return NAN; r = a / b; }
            else if (strcmp(tok,"%") == 0) { if (b == 0.0f) return NAN; r = fmodf(a, b); }
            else                           r = powf(a, b);

            if (!pf_push(&pilha, r)) return NAN;

        } else if (eh_funcao(tok)) {
            float a;
            if (!pf_pop(&pilha, &a)) return NAN;

            float r;
            if      (strcmp(tok,"raiz") == 0) { if (a < 0.0f)  return NAN; r = sqrtf(a); }
            else if (strcmp(tok,"sen")  == 0) r = sinf (a * (float)M_PI / 180.0f);
            else if (strcmp(tok,"cos")  == 0) r = cosf (a * (float)M_PI / 180.0f);
            else if (strcmp(tok,"tg")   == 0) r = tanf (a * (float)M_PI / 180.0f);
            else /* log */                    { if (a <= 0.0f) return NAN; r = log10f(a); }

            if (!pf_push(&pilha, r)) return NAN;

        } else {
            return NAN; 
        }

        tok = strtok(NULL, " \t");
    }

    float resultado;
    if (!pf_pop(&pilha, &resultado)) return NAN; 
    if (!pf_vazia(&pilha))           return NAN; 
    return resultado;
}



typedef struct {
    char expr[MAX_EXPR];  
    char op[MAX_TOKEN];   
    int  eh_binario;      
} NoInFixa;

typedef struct {
    NoInFixa dados[MAX_PILHA];
    int topo;
} PilhaNo;

static void pn_init  (PilhaNo *p)              { p->topo = -1; }
static int  pn_vazia (PilhaNo *p)              { return p->topo < 0; }
static int  pn_push  (PilhaNo *p, NoInFixa *n) { if (p->topo >= MAX_PILHA-1) return 0; p->dados[++p->topo] = *n; return 1; }
static int  pn_pop   (PilhaNo *p, NoInFixa *d) { if (pn_vazia(p)) return 0; *d = p->dados[p->topo--]; return 1; }


static void montar_filho(char *dest, size_t dest_sz,
                          const NoInFixa *filho,
                          const char *op_pai, int eh_direito) {
    if (!filho->eh_binario) {
        strncpy(dest, filho->expr, dest_sz-1);
        dest[dest_sz-1] = '\0';
        return;
    }

    int prec_f = precedencia(filho->op);
    int prec_p = precedencia(op_pai);
    int precisa_parens = 0;

    if (prec_f < prec_p) {
        precisa_parens = 1;
    } else if (prec_f == prec_p) {
        if ( assoc_esq(op_pai) &&  eh_direito) precisa_parens = 1;
        if (!assoc_esq(op_pai) && !eh_direito) precisa_parens = 1;
    }

    if (precisa_parens) {
        snprintf(dest, dest_sz, "(%s)", filho->expr);
    } else {
        strncpy(dest, filho->expr, dest_sz-1);
        dest[dest_sz-1] = '\0';
    }
}


static char resultado_infixa[MAX_EXPR * 2];


char *getInFixa(char *Str) {
    if (Str == NULL) return NULL;

    PilhaNo pilha;
    pn_init(&pilha);

    char buf[512];
    strncpy(buf, Str, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';

    char *tok = strtok(buf, " \t");
    while (tok != NULL) {
        NoInFixa no;
        memset(&no, 0, sizeof(no));

        if (eh_numero(tok)) {
            strncpy(no.expr, tok, sizeof(no.expr)-1);
            no.eh_binario = 0;
            if (!pn_push(&pilha, &no)) return NULL;

        } else if (eh_operador(tok)) {
            NoInFixa dir, esq;
            if (!pn_pop(&pilha, &dir) || !pn_pop(&pilha, &esq)) return NULL;

            char str_esq[MAX_EXPR];
            char str_dir[MAX_EXPR];
            montar_filho(str_esq, sizeof(str_esq), &esq, tok, 0);
            montar_filho(str_dir, sizeof(str_dir), &dir, tok, 1);

            snprintf(no.expr, sizeof(no.expr), "%s%s%s", str_esq, tok, str_dir);
            strncpy(no.op, tok, sizeof(no.op)-1);
            no.eh_binario = 1;
            if (!pn_push(&pilha, &no)) return NULL;

        } else if (eh_funcao(tok)) {
            NoInFixa arg;
            if (!pn_pop(&pilha, &arg)) return NULL;

            snprintf(no.expr, sizeof(no.expr), "%s(%s)", tok, arg.expr);
            no.eh_binario = 0;
            if (!pn_push(&pilha, &no)) return NULL;

        } else {
            return NULL; 
        }

        tok = strtok(NULL, " \t");
    }

    NoInFixa final;
    if (!pn_pop(&pilha, &final)) return NULL; 
    if (!pn_vazia(&pilha))       return NULL; 

    strncpy(resultado_infixa, final.expr, sizeof(resultado_infixa)-1);
    resultado_infixa[sizeof(resultado_infixa)-1] = '\0';
    return resultado_infixa;
}
