/* sorteio: mostra que um sorteio que parte da mesma semente repete a sequencia.
 * As sementes sao fixas. So imprime na tela. */
#define _XOPEN_SOURCE 600
#include <stdio.h>
#include <stdlib.h>

static void nomes(unsigned semente)
{
    int i, j;
    srandom(semente);
    printf("semente %u:", semente);
    for (i = 0; i < 4; i++) {
        printf("  ");
        for (j = 0; j < 6; j++) putchar('a' + (int)(random() % 26));
    }
    putchar('\n');
}

int main(void)
{
    unsigned char b[6];
    int i, j;
    FILE *f = fopen("/dev/urandom", "rb");

    puts("sorteio com semente (como quem usa a hora do relogio):");
    nomes(1000);
    nomes(1000);
    nomes(1001);
    if (!f) return 1;
    puts("sorteio do sistema, sem semente que se possa adivinhar:");
    for (i = 0; i < 2; i++) {
        printf("sistema     :");
        for (j = 0; j < 4 && fread(b, 1, 6, f) == 6; j++)
            printf("  %c%c%c%c%c%c", 'a' + b[0] % 26, 'a' + b[1] % 26, 'a' + b[2] % 26,
                   'a' + b[3] % 26, 'a' + b[4] % 26, 'a' + b[5] % 26);
        putchar('\n');
    }
    fclose(f);
    return 0;
}
