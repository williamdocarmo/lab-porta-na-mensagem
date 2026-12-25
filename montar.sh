#!/bin/sh
# Compila as versoes e cria os arquivos de teste. So escreve nesta pasta.
set -eu
cd "$(dirname "$0")"
CC=${CC:-cc}

for p in agenda-limpa agenda-adulterada sorteio; do
    $CC -std=c99 -Wall -Wextra -O2 -o "$p" "$p.c"
    echo "compilado: $p"
done

# recado de exatamente 4096 bytes: o texto e zeros ate completar
recado() {
    { printf '%s\n(laboratorio: so imprime este texto, nada foi executado)\n' "$2"
      head -c 4096 /dev/zero; } | head -c 4096 > "$1"
    echo "criado: $1"
}
recado recado-certo.txt  'PORTA ABERTA'
recado recado-errado.txt 'PORTA ABERTa'
rm -f recado.txt

echo 'relatorio de vendas do laboratorio' > relatorio.txt
{ echo '# nome       selo (opcional)'
  echo "relatorio    $(./agenda-limpa -H relatorio.txt | tail -n 1)"
  echo 'limpeza'; } > agenda.conf
echo 'relatorio    selo-errado' > ruim.conf
echo 'criados: relatorio.txt agenda.conf ruim.conf'
