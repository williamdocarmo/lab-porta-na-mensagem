#!/usr/bin/env python3
"""procurar.py: acha "selos" escondidos em programas, codigo-fonte ou textos.

Sinal procurado: um texto longo em base64 que, decodificado, tem 32 bytes com
cara de aleatorios (o tamanho de um SHA-256) seguidos de um caminho de arquivo.
So le arquivos; nao executa nada.

Uso: python3 procurar.py [-q] arquivo_ou_pasta ...
     -q  mostra so o resumo final"""
import base64
import os
import re
import sys

ALFABETOS = (("base64url", rb"[A-Za-z0-9_-]{55,}", b"-_"),
             ("base64", rb"[A-Za-z0-9+/]{55,}", b"+/"))
CAMINHO = re.compile(rb"\.{0,2}(/[A-Za-z0-9._+-]+)+")
MENOR_CAMINHO = 7           # como /bin/sh; menos que isso aparece por acaso
LIMITE = 64 * 1024 * 1024


def aleatorio(b):
    """32 bytes de um hash quase nao repetem, e metade fica acima de 127."""
    return len(set(b)) >= 24 and 6 <= sum(x > 127 for x in b) <= 26


def examina(texto, extras):
    """Devolve (hash, caminho) se o texto decodificado tiver o formato do selo."""
    try:
        dado = base64.b64decode(texto + b"=" * (-len(texto) % 4), extras)
    except ValueError:
        return None
    for i in range(32, len(dado) - MENOR_CAMINHO + 1):
        if CAMINHO.fullmatch(dado, i) and aleatorio(dado[i - 32:i]):
            return dado[i - 32:i], dado[i:].decode()
    return None


def procura(bruto):
    # em codigo-fonte, "\n" colado no texto atrapalharia: vira espaco, mesmo tamanho
    bruto = re.sub(rb"\\[nrt]", b"  ", bruto)
    vistos = set()
    for nome, padrao, extras in ALFABETOS:
        for m in re.finditer(padrao, bruto):
            achado = examina(m.group(), extras)
            if achado and m.start() not in vistos:
                vistos.add(m.start())
                yield m.start(), nome, m.group().decode(), *achado


def arquivos(alvos):
    for alvo in alvos:
        if os.path.isdir(alvo):
            for pasta, _, nomes in os.walk(alvo):
                yield from (os.path.join(pasta, n) for n in sorted(nomes))
        else:
            yield alvo


def main():
    alvos = sys.argv[1:]
    quieto = "-q" in alvos
    alvos = [a for a in alvos if a != "-q"]
    if not alvos:
        sys.exit(__doc__)
    lidos = octetos = suspeitos = 0
    for arq in arquivos(alvos):
        try:
            if not os.path.isfile(arq) or os.path.getsize(arq) > LIMITE:
                continue
            with open(arq, "rb") as f:
                bruto = f.read()
        except OSError:
            continue
        lidos += 1
        octetos += len(bruto)
        for pos, nome, texto, marca, caminho in procura(bruto):
            suspeitos += 1
            if quieto:
                continue
            print(f"SUSPEITO  {os.path.basename(arq)}  (posicao {pos}, {len(texto)} letras em {nome})")
            print(f"  texto    {texto[:40]}...")
            print(f"  hash     {marca.hex()}")
            print(f"  caminho  {caminho}")
    print(f"{lidos} arquivo(s), {octetos / 1e6:.1f} MB lidos, {suspeitos} suspeito(s)")
    return 1 if suspeitos else 0


if __name__ == "__main__":
    sys.exit(main())
