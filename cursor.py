#!/usr/bin/env python3
"""Mostra, tentativa por tentativa, como um texto de erro vira fechadura.

Uso: python3 cursor.py mensagem.txt     (ou a mensagem pela entrada padrao)
So le texto e escreve na tela."""
import base64
import re
import sys


def le_selo(resto):
    """Decodifica tudo o que sobra do texto, como faz o programa."""
    junto = "".join(resto.split())
    if len(junto) * 3 // 4 <= 40 or not re.fullmatch(r"[A-Za-z0-9_-]+", junto):
        return None
    return base64.urlsafe_b64decode(junto + "=" * (-len(junto) % 4))


def main():
    arq = open(sys.argv[1], encoding="utf-8") if len(sys.argv) > 1 else sys.stdin
    mensagem = arq.read().rstrip("\n")
    texto, pos, n = "", 0, 0                    # a memoria comeca vazia
    while True:
        n += 1
        linha = texto[pos:].split("\n")[0]
        mostra = linha if len(linha) <= 44 else linha[:41] + "..."
        selo = le_selo(texto[pos:])
        print(f"tentativa {n}  le: {mostra or '(vazio)'}")
        if selo:
            print("             e um selo! A busca para aqui.")
            print(f"  tamanho    {int.from_bytes(selo[:8], 'big')}")
            print(f"  HASH       {selo[8:40].hex()}")
            print(f"  caminho    {selo[40:].decode('ascii', 'replace')}")
            return 0
        feito = "escreve" if not texto else "reescreve"
        texto = mensagem
        print(f"             nao e selo -> {feito} a mensagem de erro na mesma memoria")
        fim = texto.find("\n", pos)
        if fim < 0:
            print("acabaram as linhas: nenhum selo no texto")
            return 1
        pos = fim + 1


if __name__ == "__main__":
    sys.exit(main())
