#!/bin/sh
# rifa' cliente.cpl (la parte generata e quella a mano) e lo esegue: docs/crud/crea.sh
cd "$(dirname "$0")" || exit 1
qui=../..
"$qui/cpl2-comp" modelli.cpl genera.cpl || exit 1
"$qui/cpl2" -c genera > cliente.nuovo && cat cliente.nuovo cliente_mano.cpl > cliente.cpl || { rm -f cliente.nuovo; exit 1; }
rm -f cliente.nuovo
"$qui/cpl2-comp" cliente.cpl && "$qui/cpl2" -c cliente
