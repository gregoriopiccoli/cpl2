# Tasks

## 1. Compilatore

- [x] 1.1 `=?` come prima istruzione del corpo di una classe; messaggio di posizione con `class`; errore nel `with` e alla seconda (D1)
- [x] 1.2 `-?` come unica riga del corpo, `TODO` in `campi.init`, errore accanto ad altri membri; lemon senza conflitti (D2)
- [x] 1.3 `domande.c`: impronta di una classe, metodi con domanda, basi, `CLASSUSE` escluso (D4)
- [x] 1.4 I `.pcd` delle fixture esistenti sono identici a prima

## 2. Interprete e verify

- [x] 2.1 `eseguiTest`: soggetto classe generica (D7)
- [x] 2.2 `verify`, `traduci.c` e `misto.c` con un `QUESTION` nel corpo di una classe, anche generica e `native auto` (D3)
- [x] 2.3 Callgrind su `fib(22)` e sul ciclo di metodi: solo avvio

## 3. elaborate

- [x] 3.1 La classe come unita' in `analizza` (D9); i casi esistenti di `elaborate_test.sh` passano senza modifiche
- [x] 3.2 `--list`, `--code` e `-?` di classe svolto
- [x] 3.3 Voci nuove: `head invariant`, `at <riga> pre|post`, `after law` con corpo (D6)
- [x] 3.4 Regole degli esiti per una classe (D5) e richieste all'assistente (D8)

## 4. Test

- [x] 4.1 `test/domande_classi.cpl` e casi in `test/domande_err.cpl`; `-?` di classe: il programma gira finche' non si costruisce
- [x] 4.2 `domande_test.sh`: che cosa fa scadere l'impronta di una classe e che cosa no
- [x] 4.3 `elaborate_test.sh`: classe svolta (generica e no), `ok` senza test rifiutato, `ko`, legge con corpo, voci rifiutate
- [x] 4.4 `test/leggi.cpl`: legge e `test` su una classe generica; `test/verifica/domande.cpl` con una classe
- [x] 4.5 Tutte le suite

## 5. Documentazione

- [x] 5.1 `docs/elaborazione in cpl2.md` (sezioni 2, 3, 5, 7), `docs/leggi in cpl2.md`, `docs/cpl2 per LLM.md`
- [x] 5.2 La skill `cpl2-elaborate`
- [x] 5.3 `AGENTS.md`
