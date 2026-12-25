/* selo.h: SHA-256 (norma FIPS 180-4) e base64url, escritos para este laboratorio. */
#ifndef SELO_H
#define SELO_H
#include <stdint.h>
#include <string.h>

typedef struct { uint32_t h[8]; uint64_t total; unsigned char bloco[64]; } sha256;

static const uint32_t sha_k[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

static uint32_t sha_gira(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

static void sha_bloco(sha256 *s)
{
    uint32_t w[64], v[8], a, b;
    int i;
    for (i = 0; i < 16; i++)
        w[i] = (uint32_t)s->bloco[4*i] << 24 | (uint32_t)s->bloco[4*i+1] << 16
             | (uint32_t)s->bloco[4*i+2] << 8 | s->bloco[4*i+3];
    for (; i < 64; i++) {
        a = w[i-15]; b = w[i-2];
        w[i] = w[i-16] + w[i-7] + (sha_gira(a, 7) ^ sha_gira(a, 18) ^ a >> 3)
             + (sha_gira(b, 17) ^ sha_gira(b, 19) ^ b >> 10);
    }
    memcpy(v, s->h, sizeof v);
    for (i = 0; i < 64; i++) {
        a = v[7] + (sha_gira(v[4], 6) ^ sha_gira(v[4], 11) ^ sha_gira(v[4], 25))
          + ((v[4] & v[5]) ^ (~v[4] & v[6])) + sha_k[i] + w[i];
        b = (sha_gira(v[0], 2) ^ sha_gira(v[0], 13) ^ sha_gira(v[0], 22))
          + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 7 * sizeof *v);
        v[4] += a;
        v[0] = a + b;
    }
    for (i = 0; i < 8; i++) s->h[i] += v[i];
}

static void sha256_inicio(sha256 *s)
{
    static const uint32_t h0[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                                    0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
    memcpy(s->h, h0, sizeof h0);
    s->total = 0;
}

static void sha256_soma(sha256 *s, const void *p, size_t n)
{
    const unsigned char *c = p;
    while (n--) {
        s->bloco[s->total++ % 64] = *c++;
        if (s->total % 64 == 0) sha_bloco(s);
    }
}

static void sha256_fim(sha256 *s, unsigned char saida[32])
{
    uint64_t bits = s->total * 8;
    unsigned char fim[8], um = 0x80, zero = 0;
    int i;
    for (i = 0; i < 8; i++) fim[i] = (unsigned char)(bits >> (56 - 8 * i));
    sha256_soma(s, &um, 1);
    while (s->total % 64 != 56) sha256_soma(s, &zero, 1);
    sha256_soma(s, fim, 8);
    for (i = 0; i < 32; i++) saida[i] = (unsigned char)(s->h[i / 4] >> (24 - 8 * (i % 4)));
}

static const char b64_letras[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

/* texto -> bytes. Devolve quantos bytes, ou -1 se alguma letra nao for base64url. */
static int b64_le(const char *s, unsigned char *saida, int max)
{
    uint32_t v = 0;
    int bits = 0, n = 0;
    for (; *s; s++) {
        const char *p = strchr(b64_letras, *s);
        if (!p) return -1;
        v = v << 6 | (uint32_t)(p - b64_letras);
        bits += 6;
        if (bits >= 8) {
            if (n == max) return -1;
            bits -= 8;
            saida[n++] = (unsigned char)(v >> bits);
        }
    }
    return n;
}

/* bytes -> texto, sem '=' no fim. */
static void b64_escreve(const unsigned char *b, int n, char *saida)
{
    uint32_t v = 0;
    int i, bits = 0;
    for (i = 0; i < n; i++) {
        v = v << 8 | b[i];
        for (bits += 8; bits >= 6; bits -= 6) *saida++ = b64_letras[v >> (bits - 6) & 63];
    }
    if (bits) *saida++ = b64_letras[v << (6 - bits) & 63];
    *saida = 0;
}
#endif
