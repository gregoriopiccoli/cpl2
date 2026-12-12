# Design: Asc e Chr

## Context

- I built-in sempre visibili si scrivono con `BUILTIN_FUNC(<ritorno>, <nome>, (<parametri>))` ...
  `END_BUILTIN(<nome>)` a livello di file (entrano in `theBuiltIn`); `P_NOTSTR`/`P_NOTINT` danno nel
  corpo `const string&` e `int` gia' controllati.
- Le stringhe sono UTF-8: `utf8Carattere(s, i, cp)` decodifica il carattere che inizia al byte `i`
  (0 se non valido: sequenza troncata, forma troppo lunga, oltre `0x10FFFF`, surrogato) ed e' gia'
  usato da `At`, `Left`, `Len`, ...

## Goals / Non-Goals

**Goals:** il codice di un carattere e il carattere di un codice, coerenti con la gestione UTF-8
esistente.

**Non-Goals:** sequenze di escape nei letterali; `Asc` come metodo di `str` (`s.Asc()`); funzioni
per categorie di caratteri.

## Decisions

### D1. Code point Unicode, non byte

Il nome dice ASCII, ma con stringhe UTF-8 un "carattere" e' un code point: `Asc` decodifica il primo
carattere con `utf8Carattere` e `Chr` codifica in UTF-8. Per i codici 0-127 il risultato e' identico
all'ASCII. *Alternativa scartata:* restituire il primo byte (`Asc("è")` = 195) o limitare `Chr` a
0-255: darebbe stringhe UTF-8 non valide, che poi `At`/`Left`/`Len` rifiutano.

### D2. Codifica

Una funzione `utf8Codifica(char32_t)` (1-4 byte, accanto a `utf8Carattere`). `Chr` valida prima il
codice: `< 0`, `> 0x10FFFF`, `0xD800-0xDFFF` -> `Chr: invalid code: <n>`. `Chr(0)` e' la stringa di un
byte 0, ammessa (`std::string` la tiene).

### D3. Nomi dei parametri

`Asc(text)`, `Chr(code)`: parole inglesi, come richiesto per i built-in (si usano nelle chiamate per
nome).
