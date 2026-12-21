# Tasks

## 1. Gli stati nella tabella delle classi

- [x] 1.1 `leggiClassi`/`tabellaClasse`: gli stati da `CLASS_WITH` (k, genitore, riga, nome, unità `C.with.<k>`), il nome come membro di genere stato, il `k` dei metodi protetti (`STATE_PRE`) e degli attributi protetti (`GUARD`), ereditati con l'`origine` (D1); `VERIFY_UNITA=1` li stampa; verifica: le tabelle di `test/verifica/stati_classi.cpl` e degli esempi di `docs/stati nelle classi.md`

## 2. La catena e l'ipotesi all'ingresso

- [x] 2.1 `catena(cls, k, ricevente)`: esecuzione delle unità `with.<j>` in un `Esec` figlio su una copia dello stato, `result` come `ite` sui cammini, effetti delle chiamate opache al padre, profondità e ricorsione, memorizzazione per versione (D2); verifica: `VERIFY_UNITA=1` o una stampa di prova sul valore della catena di `Porta.Libera`
- [x] 2.2 `STATE_PRE` in `passo()`: in `M_UNITA` ipotesi su `thisLegato` (D3), la riga in `effetto()` tolta; verifica: lo scenario "un indice protetto dallo stato" (`index proved`)

## 3. Obblighi `state of`

- [x] 3.1 Ricevente esatto: `STATE_PRE` nella testa rieseguita (`M_TESTA`) registra `state of C.m` (D4); verifica: gli scenari "un metodo chiamato fuori dallo stato" (`refuted`) e "nello stato" (`proved`)
- [x] 3.2 Ricevente non esatto (parametri, attributi, `this`, `m()` nudo): l'obbligo con `cattivo` falso prima degli effetti della chiamata opaca (D4); verifica: gli scenari "un parametro qualunque" (`not proved`) e "un parametro controllato" (`proved`)

## 4. Predicato e tipo

- [x] 4.1 `LOADX Nome` su un'istanza e `LOAD Nome` nudo in un metodo danno la catena, senza effetti (D5); verifica: gli scenari del predicato e "le transizioni con la freccia" (`pre of riempi proved`)
- [x] 4.2 `C.Nome` come tipo: `LOADX` sulla classe, `valutaTipi`, `entra`, `appartieneS`, `sottotipoCerto`, l'ipotesi sui parametri (D6); verifica: gli scenari "una variabile di tipo stato", "un parametro di tipo stato", "uno stato annidato in uno più largo", e `is`/`switch type` su una `Pila`

## 5. Attributi protetti

- [x] 5.1 `state for x` sulle scritture (`STOREX`, `STORE` nudo) e la scrittura precisa quando la catena non esegue chiamate opache (D7); verifica: gli scenari "un attributo scritto fuori dallo stato" (`refuted`) e "lettura dopo una scrittura protetta" (`proved`)
- [x] 5.2 Una condizione con una chiamata opaca (D2, D7); verifica: lo scenario "una condizione che chiama un metodo di un attributo" (`not proved`)

## 6. Fixture e confronto

- [x] 6.1 `test/verifica/stati_verify.cpl` + `.ver` con tutti gli scenari della spec (gli esempi `Pila`, `Porta`, `Rubinetto` di `docs/stati nelle classi.md`), i casi `refuted` eseguiti in `controesempi.cpl` con i messaggi dell'interprete; verifica: `./verify --all` coincide con il `.ver`, `controesempi` passa
- [x] 6.2 Confronto vecchio/nuovo `verify --all` su tutte le fixture di `test/verifica` e di `test/` (nessun `proved` perso; ogni nuovo `refuted` controllato con l'interprete); `.ver` rigenerati dopo il controllo (`stati_classi.ver`); verifica: `./verify_test.sh` tutto passato

## 7. Documentazione

- [x] 7.1 `docs/stati nelle classi.md` sezione 8 (cosa dimostra `verify` sugli stati, con un esempio e l'output reale) e sezione 9; `docs/verify in cpl2.md` (gli obblighi `state of C.m`, `state for x` nella tabella, i valori in 5.5, "Cosa non c'è ancora"); verifica: gli esempi danno l'output scritto
- [x] 7.2 `verify.cpl` (6.5 e le voci sugli stati), `AGENTS.md` (sezione `verify`: D1-D8 in breve, il conteggio di `verify_test.sh`); `openspec validate stati-verify --strict`; verifica: valido

## 8. Integrazione

- [x] 8.1 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; tempo di `verify` su tutte le fixture prima e dopo; verifica: tutti passati, tempo annotato se cresce molto

## Workflow follow-up

- Archiviare la change solo quando lo chiede il responsabile del progetto (`openspec archive stati-verify --yes`), poi `openspec validate --specs --strict`.
