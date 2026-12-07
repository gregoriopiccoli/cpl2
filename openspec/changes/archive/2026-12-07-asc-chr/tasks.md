# Tasks

## 1. Interprete

- [x] 1.1 `utf8Codifica(char32_t)` accanto a `utf8Carattere`
- [x] 1.2 `BUILTIN_FUNC(int, Asc, (P_NOTSTR(text)))` e `BUILTIN_FUNC(str, Chr, (P_NOTINT(code)))` con i messaggi della spec

## 2. Test

- [x] 2.1 `test/asc_chr.cpl` + `.out`: ASCII, non ASCII (2, 3 e 4 byte), solo il primo carattere, `Chr(10)` in una stringa, andata e ritorno `Asc(Chr(n))` su un campione (0, 127, 128, 2047, 2048, 65535, 65536, 1114111), per nome (`Chr(code:=65)`), stampa delle firme; errori in `try`: stringa vuota, codice -1, 1114112, 55296, 57343, `nil`
- [x] 2.2 `test/nomi_dict.out`: `builtin.Dict` ora contiene `Asc` e `Chr`
- [x] 2.3 `make && ./runtest`

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: `Asc` e `Chr` nell'elenco dei built-in
