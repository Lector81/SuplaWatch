#!/bin/sh
# Wypisuje z ZMIANY.md opis podanej wersji, np. tools/zmiany.sh 1.3.0
awk -v v="## $1" '$0 == v {t=1; next} /^## / {t=0} t' "$(dirname "$0")/../ZMIANY.md" | sed '/./,$!d'
