## 1. Preparazione

- [x] 1.1 `grep` di `Init`, `Slice`, `Storeslice` come nomi di membro in `test/*.cpl` e nei `.cpl` della radice; verifica: nessun conflitto, o elenco dei sorgenti da adattare
- [x] 1.2 Salvare nello scratchpad l'output di `./runtest` e il tempo di `./interpreter fib.pcd` (riferimento: costruzione e indicizzazione non devono cambiare i percorsi esistenti); verifica: i file ci sono

## 2. Controllo alla chiusura della classe

- [x] 2.1 `posInit`/`posSlice`/`posStoreslice` in `classObj`, calcolate in `pcodeEndClass` dopo `expandBaseClasses()` con il controllo di forma (D1, D2, D6); verifica: scenari "Init come func", "Slice con due parametri", "attributo con il nome di un metodo speciale" a mano, `./runtest` verde

## 3. Costruttore

- [x] 3.1 `classObj::call` con `Init` e con l'errore senza `Init` (D3, D4); verifica: scenari "costruttore con un argomento", "parametro con default", "errore nel corpo di Init", "nessun argomento", "argomento senza Init", "Init ereditato", "stampa dell'istanza"; `C(5)` non finisce piu' nell'asserzione
- [x] 3.2 `classObj::callPerNome` (D4); verifica: scenari "per nome" e "nome sconosciuto"

## 4. Indicizzazione

- [x] 4.1 `instanceObj::slice`/`storeslice` via `interpCorrente` (D3, D5) ed errori senza metodo; verifica: scenari "lettura", "indice tupla", "scrittura", "lettura senza Slice", e la scrittura senza `Storeslice`

## 5. Fixture, documenti, verifica

- [x] 5.1 `test/metodi_speciali.cpl` + `.out` (costruttore posizionale, default, per nome, ereditato, chiamata diretta, stampa, `Slice`/`Storeslice` con un `vector` alla `deptypes.cpl`, indice tupla); verifica: `./runtest` lo passa
- [x] 5.2 `test/metodi_speciali_err.cpl` di sola compilazione, con nei commenti l'errore atteso di ogni riga (forme sbagliate, `C(1)` senza `Init`, indicizzazione senza metodo, nome sconosciuto per nome); verifica: ogni riga provata a mano con `./interpreter -c` da' il messaggio del commento
- [x] 5.3 `AGENTS.md`: i metodi speciali (quando si attivano, controllo a `ENDCLASS`, legame senza materializzare, `interpCorrente`), il fatto che `C(args)` senza `Init` e' un errore, `named parameters` verso le classi; verifica: lettura
- [x] 5.4 `make && ./runtest`, `./interpreter -t`, tempo di `fib.pcd` confrontato con 1.2; verifica: tutto verde, tempo nel rumore
- [x] 5.5 `openspec validate metodi-speciali --strict`; verifica: valido

## Workflow follow-up

- Commit a cura dell'utente.
- Archiviare la change dopo la revisione.
- Change successive: `Multislice` (piu' indici), parametri delle classi (`deptypes.cpl`),
  `inherited` per chiamare l'`Init` della base.
