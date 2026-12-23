## 1. Descrizioni

- [x] 1.1 `nativi/math.cpl`, `nativi/time.cpl`, `nativi/file.cpl`, `nativi/builtin.cpl`: una firma per ogni built-in, con il commento dopo; verifica: 139 firme uguali a `VERIFY_FIRME=1 ./verify` (piu' `instance.Clone`), nessuna mancante, 228 esempi eseguiti con l'interprete (ora in `nativi_test.sh`)

## 2. Compilatore

- [x] 2.1 `cpl2.gram`, scanner e `testiToken[]`: `TOK_MODULE`, `TOK_NATIVE`, intestazione, firme e costanti `native`, `class <tipo>`; rigenerare `cpl2.c`/`cpl2.h`; verifica: lemon esce con 0
- [x] 2.2 `tracciaBlocchi`/`testaCorpo`: `native` chiude il blocco aperto dalla firma, come `abstract`; verifica: nessun falso `has no matching 'end'` in una classe di sole firme
- [x] 2.3 Controlli: intestazione prima istruzione e nome valido, solo dichiarazioni, `native` e `class <tipo>` solo con l'intestazione; verifica: i messaggi della spec
- [x] 2.4 Nessun `.pcd` e niente su stdout per una descrizione; nota per `file`/`math`/`time` senza intestazione; verifica: scenari della spec, anche con `--jit` e da stdin
- [x] 2.5 P-code e diagnostica invariati per i sorgenti esistenti; verifica: confronto dei `.pcd` e di stderr di `test/`, `test/verifica/` e della radice, prima e dopo

## 3. Test

- [x] 3.1 `nativi_test.sh`: compila le descrizioni, confronta firme e default, nomi mancanti o in piu', lista dei moduli di `parser.c`, parametri e ritorno descritti, esempi eseguiti; verifica: esce con 0, e con 1 dopo aver alterato in una copia una firma, un esempio, un parametro
- [x] 3.2 `test/moduli_descrittivi.cpl` (accettato, nessun `.pcd`) e `test/moduli_descrittivi_err.cpl`: gli errori di compilazione nei commenti; verifica: a mano, uno per uno
- [x] 3.3 Giro completo: `runtest`, `verify_test.sh`, `repl_test.sh`; verifica: tutti passati

## 4. Documentazione

- [x] 4.1 `docs/moduli in cpl2.md` sezione 4: dove si leggono le firme, `builtin module`, `native`; verifica: esempi eseguiti
- [x] 4.2 `AGENTS.md`: paragrafo sulla change, `nativi_test.sh`, e la regola che un built-in nuovo o cambiato va anche in `nativi/`; lo stesso avviso nel commento a `BUILTIN_FUNC`
