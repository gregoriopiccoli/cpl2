#!/bin/sh
# compila la libreria nativa di SQLite: serve il pacchetto di sviluppo (libsqlite3-dev); per usarla basta la libreria installata
cd "$(dirname "$0")" && ../../cpl2-comp --build sqlite.cpl
