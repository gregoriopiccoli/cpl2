# Tasks

## 1. L'interruttore e la tabella delle opzioni

- [x] 1.1 In `interpreter.cpp`, dichiarare `static int tipocheckOpzione=0;` accanto a `benchOpzione`/`helpOpzione`/`testOpzione`/`gcOpzione` (~riga 2490) — verifica: `make interpreter` compila senza avvertimenti nuovi
- [x] 1.2 Aggiungere la riga `{"typecheck",'c',NULL,"accende il check di tipo nelle assegnazioni",CLI_OPZIONE,&tipocheckOpzione}` in coda a `tabOpzioni[]` (~riga 2498) e portare `N_OPT` da 4 a 5 — verifica: `make interpreter` compila, `./interpreter -h` mostra `--typecheck` e `-c` nell'uso generato
- [x] 1.3 Azzerare `tipocheckOpzione=0;` in `main()` accanto agli altri reset (~riga 2533) prima di `cliScansiona()` — verifica: una seconda esecuzione senza `-c` non eredita il flag (visibile nel collaudo 2.3)

## 2. La guardia nel punto unico del check

- [x] 2.1 In `contextObj::checkTipo()` (~riga 1138), metterci davanti la guardia `if (!tipocheckOpzione) return;` — verifica: `make interpreter` compila; la variabile deve essere visibile a tutte le classi del file (nessuna passata di parametri)
- [x] 2.2 `make` completo e `./runtest`: il parco test esistente resta verde, in particolare `type_check.cpl` (assegnazioni tutte compatibili) e `q2`/`import_stack` (il check dei moduli passa dallo stesso varco) — verifica: `./runtest` esce 0
- [x] 2.3 Collaudo a mano della modalita' accesa, con le attese gia' scritte nei commenti di `test/type_check.cpl`: compilare `test/type_check_err.cpl` in `tmp/` ed eseguire con `./interpreter -c tmp/type_check_err` — la prima assegnazione incompatibile produce il messaggio `i: il valore pippo non e' compatibile con il tipo int` su stdout e il processo si interrompe, mentre lo stesso `.pcd` eseguito senza `-c` non emette alcun messaggio di rifiuto e prosegue finche' il programma non finisce — verifica: output a schermo nei due casi

## 3. La prova automatica del default spento

- [x] 3.1 Verificato il fixture `test/typecheck_spento.cpl` (esistente): senza `-c` esegue e stampa `vissuto`, quindi il default e' spento. Nota: `runtest` passa `--typecheck` ai test completi (modalita' rigorosa) e questo fixture e' progettato per fallire sotto `-c`; percio' resta un collaudo manuale e **non** ha `.out` nel parco `runtest`.
- [x] 3.2 Prova manuale che il fixture discrimina la forma accesa: `./compiler test/typecheck_spento.cpl` e `./interpreter -c test/typecheck_spento.pcd` — verifica: il messaggio di rifiuto compare e il marcatore `vissuto` NON compare, quindi lo stesso `.out` fallirebbe se il check fosse acceso di default

## 4. Documenti

- [x] 4.1 AGENTS.md, sezione "Running a program": aggiungere `--typecheck`/`-c` alle opzioni (due grafie, prima o dopo il percorso, combinabile con `-b`), con la nota che il check di tipo resta spento senza l'opzione e che il collaudo manuale dei rifiuti (commenti dei fixture, voce 11 di `todo.md`) richiede da oggi `-c` nella riga — verifica: la sezione letta da sola descrive esattamente la command line di `./interpreter`
- [x] 4.2 `todo.md`: voce FATTO 11 aggiornata (check attivo solo con `-c`/`--typecheck`, default spento) — verifica: nessuna voce della lista resta che dichiara un check sempre acceso

## 5. Integrazione

- [x] 5.1 `make` completo e `./runtest` finale: tutti i test verdi (66/0). `typecheck_spento` verificato a mano (default spento vs `-c`); non in `runtest` perche' `runtest` forza `--typecheck`.
- [x] 5.2 Collaudo finale delle combinazioni: `./interpreter -c -- tmp/type_check_err` (terminatore `--`), `./interpreter tmp/type_check_err -c` (opzione in coda), `./interpreter -c=on tmp/type_check_err.pcd` (rifiuto del valore), `./interpreter -typecheck tmp/type_check_err.pcd` (grafia sconosciuta) — verifica: comportamento coerente con la spec `interpreter-cli` di questo change

## Workflow follow-up

- Archivio della change dopo che i requisiti di revisione del progetto sono soddisfatti (la spec `type-checking` vale poi come modificata in `openspec/specs/type-checking/`).
- Verificare il risultato archiviato.
