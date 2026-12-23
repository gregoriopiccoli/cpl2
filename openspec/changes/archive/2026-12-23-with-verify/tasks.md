# Tasks

## 1. Rappresentazione e valutazione del predicato

- [x] 1.1 `TipoS::with`, `valutaTipi` e `passo` (`WITH_TYPE`) con base e predicato; `ugualiTipi`,
  `sottotipoCerto`, `sottotipo3` come in D1; `T_UNK` nei casi di D6. Verifica: `VERIFY_UNITA=1` (o
  una stampa temporanea) mostra per `f(pos i)` di `pf.cpl` un parametro `int!` con il predicato.
- [x] 1.2 Le unità nascoste `with@<k>` e `predicatoWith` (D3), con il memo. Verifica: un predicato
  `this>=0`, uno che legge una variabile del modulo e uno che chiama una func opaca danno
  rispettivamente un termine, un termine sullo slot del modulo e un booleano approssimato.

## 2. Ipotesi e obblighi

- [x] 2.1 Le ipotesi (D5): parametri, variabili del modulo lette in una funzione, risultati delle
  chiamate risolte. Verifica: `pf.cpl` non ha più `refuted` né `not proved` in `f`, e il `post` è
  `proved`.
- [x] 2.2 Gli obblighi (D4): `entra` con il predicato, `controllaTipo1`, `risultatoAllaFine`, gli
  argomenti delle chiamate risolte; rivedere ogni punto che registra `type of x` con il solo `Ty`
  (D2). Verifica: `f(-1)`, `var pos x := n`, `result := k` in `func pos g`, `var pz y := nil` sono
  `refuted`, e l'interprete con `-c` si ferma sulla stessa riga.
- [x] 2.3 `is`/`switch type` (D7). Verifica: `assert (n is pos)` con `pre n > 3` è `proved`, con
  `pre n > -3` è `not proved` o `refuted`.

## 3. Test

- [x] 3.1 `test/verifica/tipi_with.cpl` con gli scenari delle spec (anche il predicato che legge una
  variabile del modulo, in una proc e nel codice del modulo, che allora va in un file a parte come
  `rifiutato.cpl`, oppure si tiene solo il caso della proc) e `tipi_with.ver`; i `refuted` con
  controesempio in `controesempi.cpl`/`.out`, controllati con l'interprete.
- [x] 3.2 `make && ./verify_test.sh` e `./runtest`: rileggere ogni `.ver` cambiata (`costanti_modulo`,
  `unioni_alias_enum`) riga per riga prima di aggiornarla. Verifica: tutto passa.

## 4. Documentazione

- [x] 4.1 `docs/tipi con with.md` sezione 7 (`with` e `verify`), con esempi rieseguiti;
  `docs/verify in cpl2.md` (sezioni 3.1, 5.5, 8). Verifica: gli esempi estratti danno l'output
  scritto.
- [x] 4.2 `verify.cpl` (voce 2.2), `AGENTS.md` (paragrafo e conteggio di `verify_test.sh`).
- [x] 4.3 `openspec validate with-verify --strict`.

## Workflow follow-up

- Archiviare la change solo quando lo chiede il proprietario, poi `openspec validate --specs --strict`.
