#!/bin/sh
# compila la libreria nativa di SQLite: usa quella installata nel sistema (anche senza il pacchetto di sviluppo)
cd "$(dirname "$0")" || exit 1
L=$(ls /usr/lib/*/libsqlite3.so* /usr/lib/libsqlite3.so* /usr/lib64/libsqlite3.so* 2>/dev/null | head -1)
[ -n "$L" ] || { echo "libsqlite3 non trovata"; exit 1; }
CPL2_CXXFLAGS="$L" ../../cpl2-comp --build sqlite.cpl
