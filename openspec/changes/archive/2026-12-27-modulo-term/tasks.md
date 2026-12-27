# Tasks

## 1. Decisioni
- [x] 1.1 Rivedere con il proprietario D5, D6b, D7, D9

## 2. Il terminale
- [x] 2.1 `terminale.h`, `terminale.cpp`: apertura, ripristino, segnali, Ctrl-Z (D1, D3, D4, D7)
- [x] 2.2 Tasti: UTF-8, sequenze, modificatori, `esc`, `resize`, `timeout`, mouse (D6, D6b)
- [x] 2.3 Celle, differenza, stili, cursore; larghezze e `Fit` (D8, D9, D10)

## 3. Il modulo
- [x] 3.1 `term` in `interpreter.cpp`, `parser.c`, `nativi/term.cpl`; `Makefile` e gli altri comandi che compilano l'interprete
- [x] 3.2 `?` e stderr trattenuti (D5); errori, `-b`, `-i`
- [x] 3.3 Firme e condizioni in `verify.cpp`, liste dei moduli nativi; `elaborate` (D11)

## 4. Prove
- [x] 4.1 `test/term_mod.cpl` (quello che non chiede un terminale), `test/verifica/`
- [x] 4.2 `term_test.sh` con uno pseudo-terminale: tasti, `Draw` a caso, ogni modo di uscire (D12)
- [x] 4.3 Tempo di un `Draw` su 200x50 celle, senza e con differenze; callgrind su codice senza `term`
- [x] 4.4 Controlli di memoria, GC a ogni allocazione, tutte le suite
- [x] 4.5 Prova a mano su un terminale vero (dal proprietario, 2026-12-27, con docs/orologio con tui.cpl)
- [ ] 4.6 Prova su Windows

## 5. Documentazione
- [x] 5.1 `docs/term in cpl2.md`, `docs/moduli in cpl2.md`, `docs/verify in cpl2.md`, `docs/elaborazione in cpl2.md`, `cpl2 per LLM`, `AGENTS.md`
