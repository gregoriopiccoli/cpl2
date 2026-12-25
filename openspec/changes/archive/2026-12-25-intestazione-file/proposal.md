# Proposta: l'intestazione dei file, `SaveHeader`, `RetrieveHeader`, `QueryHeader`

## Why

Un programma che cambia nel tempo deve sapere quale versione di file sta leggendo. Il vecchio cpl mette in testa al file una riga con un nome e due
numeri, `* --- Magazzino Vers. 2.1`, e la controlla prima di leggere. In cpl2 mancano; `SaveTerm` e `RetrieveTerm` ci sono gia'.

## What Changes

Tre metodi di `File` (e `MemFile`), con nomi, parametri, default e formato della riga del vecchio cpl:

- `proc SaveHeader(str! header := "Header", int! major := 1, int! minor := 0)` scrive la riga;
- `func bool RetrieveHeader(str! header := "Header", int! major := 1, int! minor := 0, bool! raiseerror := true)` la legge e controlla che il nome sia quello
  e che la versione del file non sia piu' nuova di quella del programma; se non va bene e' un errore, o `false` con `raiseerror := false`;
- `func bool QueryHeader(str@ header, int@ major, int@ minor)` guarda la prima riga del file senza spostare la lettura e mette nome e numeri nelle variabili.

`QueryHeader` chiede una cosa nuova: **un built-in con parametri per riferimento** (`f.QueryHeader(@h, @ma, @mi)`), con le regole delle proc.

## Impact

- `interpreter.cpp`, `verify.cpp`, `nativi/file.cpl`, test, manuali. Niente nel compilatore, nessun pcode.
