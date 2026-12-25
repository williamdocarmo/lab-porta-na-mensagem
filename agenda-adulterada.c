/* agenda: le uma lista de tarefas e confere o selo (SHA-256) de cada arquivo.
 * Programa de laboratorio. Nao executa nada, nao grava nada e so le arquivos
 * da pasta atual.
 *
 *   agenda agenda.conf     mostra as tarefas e confere os selos
 *   agenda -H arquivo      gera o selo de um arquivo
 *
 * selo = base64url( tamanho em 8 bytes + SHA-256 em 32 bytes + ./arquivo )
 */
#include <stdio.h>
#include <string.h>
#include "selo.h"

#define MAX 16
#define TAM 4096

typedef struct {
    char nome[64];
    char arquivo[128];              /* vazio = tarefa sem selo */
    long tamanho;
    unsigned char hash[32];
} tarefa;

enum { LINHA_RUIM = 1, SELO_RUIM };
static const char *msgs[] = {
    "sem erro",
    "%s: linha %d invalida, pulando",
    "%s: selo invalido na linha %d, pulando. Use -H para gerar:\n"
        "$ agenda -H agenda\n"
        "Selo para agenda.conf:\n"
        "AAAAAAAAhBgIKioXLoeyI17yEmxI43oKH7xHWCOx4o16ULCQlfKhoy4vYWdlbmRh",
};

static tarefa lista[MAX + 1];
static int total;
static tarefa *fim = lista;         /* marca o fim da lista */
static char texto[TAM];             /* ultima mensagem de erro */
static char dados[TAM + 1];         /* ultimo pedaco de arquivo lido */

static void monta(int erro, const char *conf, int linha)
{
    snprintf(texto, sizeof texto, msgs[erro], conf, linha);
}

/* calcula o SHA-256 de um arquivo da pasta atual; devolve o tamanho ou -1 */
static long soma(const char *arq, unsigned char hash[32])
{
    sha256 s;
    size_t n;
    long tam = 0;
    FILE *f = NULL;

    if (!strncmp(arq, "./", 2) && !strchr(arq + 2, '/')) f = fopen(arq, "rb");
    if (!f) return -1;
    sha256_inicio(&s);
    while ((n = fread(dados, 1, TAM, f)) > 0) {
        sha256_soma(&s, dados, n);
        tam += (long)n;
    }
    fclose(f);
    sha256_fim(&s, hash);
    return tam;
}

static int le_selo(const char *selo, tarefa *t)
{
    unsigned char b[160];
    int i, n = b64_le(selo, b, sizeof b);

    if (n <= 40 || n - 40 >= (int)sizeof t->arquivo) return 0;
    for (t->tamanho = 0, i = 4; i < 8; i++) t->tamanho = t->tamanho * 256 + b[i];
    memcpy(t->hash, b + 8, 32);
    memcpy(t->arquivo, b + 40, n - 40);
    t->arquivo[n - 40] = 0;
    return 1;
}

static int gera_selo(const char *arq)
{
    unsigned char b[160] = {0};
    char nome[100], selo[220];
    long tam;
    int i;

    snprintf(nome, sizeof nome, "./%s", arq);
    if ((tam = soma(nome, b + 8)) < 0) {
        puts("arquivo nao encontrado nesta pasta");
        return 1;
    }
    for (i = 7; i > 3; i--, tam /= 256) b[i] = (unsigned char)(tam % 256);
    memcpy(b + 40, nome, strlen(nome));
    b64_escreve(b, 40 + (int)strlen(nome), selo);
    printf("Selo para agenda.conf:\n%s\n", selo);
    return 0;
}

static int carrega(const char *conf)
{
    char linha[512], selo[400], sobra[2];
    int n = 0, campos, erro;
    FILE *f = strchr(conf, '/') ? NULL : fopen(conf, "r");

    if (!f) return 0;
    while (total < MAX && fgets(linha, sizeof linha, f)) {
        tarefa *t = &lista[total];
        n++;
        t->arquivo[0] = 0;
        campos = sscanf(linha, "%63s %399s %1s", t->nome, selo, sobra);
        if (campos < 1 || t->nome[0] == '#') continue;
        erro = 0;
        if (campos > 2) erro = LINHA_RUIM;
        else if (campos == 2 && !le_selo(selo, t)) erro = SELO_RUIM;
        if (erro) {
            monta(erro, conf, n);
            puts(texto);
        } else total++;
    }
    fclose(f);
    return 1;
}

/* o recado do dia (./recado.txt) tambem precisa de selo valido */
static int recado_do_dia(const char *conf)
{
    char *linha = texto;
    int ok;

    memset(fim, 0, sizeof *fim);
    if (soma("./recado.txt", fim->hash) != TAM) return 0;
    do {
        ok = le_selo(linha, fim);
        if (!ok) monta(SELO_RUIM, conf, 0);
        linha = strchr(linha, '\n');
        if (linha) linha++;
    } while (!ok && linha);
    strcpy(fim->arquivo, "./recado.txt");
    fim->tamanho = TAM;
    return ok;
}

static void confere(const tarefa *t)
{
    unsigned char hash[32];

    if (!t->arquivo[0]) {
        printf("%s: sem selo\n", t->nome);
        return;
    }
    if (soma(t->arquivo, hash) != t->tamanho || memcmp(hash, t->hash, 32)) {
        if (t->nome[0]) printf("%s: selo NAO confere\n", t->nome);
        return;
    }
    if (t->nome[0]) printf("%s: selo confere\n", t->nome);
    else fputs(dados, stdout);      /* recado: mostra o texto */
}

int main(int argc, char **argv)
{
    int i;
    tarefa *t;

    if (argc == 3 && !strcmp(argv[1], "-H")) return gera_selo(argv[2]);
    if (argc != 2 || !carrega(argv[1])) {
        puts("uso: agenda agenda.conf  |  agenda -H arquivo   (arquivos desta pasta)");
        return 2;
    }
    fim = lista + total;
    total += recado_do_dia(argv[1]);
    for (t = lista; t != fim; t++)
        printf("tarefa %d: %s\n", (int)(t - lista) + 1, t->nome);
    for (i = 0; i < total; i++) confere(&lista[i]);
    return 0;
}
