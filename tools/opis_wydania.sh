#!/bin/sh
# Tresc wydania na GitHubie dla podanej wersji; nic nie wypisuje, gdy wersji nie ma w ZMIANY.md
Z=$("$(dirname "$0")/zmiany.sh" "$1")
[ -n "$Z" ] || exit 0
printf '### Co się zmieniło\n%s\n\n' "$Z"
echo '**Aktualizacja:** na panelu BOOT → Sprawdź → Aktualizuj.'
echo '**Nowa płytka:** https://lector81.github.io/SuplaWatch/ (kasuje ustawienia).'
cat "$(dirname "$0")/../.github/wsparcie.md"
