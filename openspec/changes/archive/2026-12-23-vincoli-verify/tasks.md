# Tasks

## 1. La tabella dei template e il sottotipo a tre valori

- [x] 1.1 In `verify.cpp` aggiungere `templateModulo` (design D1) riempita in `dividiInUnita` per ogni
  `GENERIC_FUNC`/`GENERIC_CLASS` del modulo, aggiunta a `Tabelle`; `leggiParametriValore` la usa;
  `VERIFY_UNITA=1` stampa ogni template con i vincoli (`template q T<array[any]>`). Verifica: su
  `pf.cpl` la riga di `q` mostra il vincolo risolto dall'alias.
- [x] 1.2 Aggiungere `sottotipo3(S, T)` (D2) e la stampa `nomeArgomento` dei tipi (classi `m.C`,
  `tuple[int,int]`). Verifica: con `VERIFY_UNITA=1` (o un test temporaneo) `dict[any]`/`array[any]` dà
  no, `array[int]`/`array[any]` sì, `int`/`m.ordinabile` no, `m.numero`/`m.ordinabile` sì.

## 2. Istanziazioni scritte

- [x] 2.1 In `GENERIC_INST`/`MULTISLICE` e in `SLICE` su un template della tabella: gli obblighi
  `type arguments of f` e `constraint T of f` (D3), poi `istanziata` solo se tutti proved. Verifica:
  `q[dict[any]]({})` dà `constraint T of q refuted` + `error:` uguale all'interprete; `pila[numero, int]`
  e `q[5]` danno `type arguments of ...`.
- [x] 2.2 Estendere `funcGeneriche` alle generiche con vincoli e senza parametri valore (D1, requisito
  modificato). Verifica: `assert conta[numero](numero()) = 1` con `post result = 1` è `proved`.
- [x] 2.3 Creare `test/verifica/vincoli/` con un caso per messaggio certo (vincolo di una func, di una
  proc, di una classe, con un argomento solo e con più argomenti, numero di argomenti, non un tipo) e
  in `verify_test.sh` il confronto del primo `refuted` + `error:` con lo stderr dell'interprete (come
  `argomenti/`). Verifica: `make && ./verify_test.sh` passa i nuovi casi.

## 3. Chiamate inferite

- [x] 3.1 In `chiamata()`, per un template della tabella chiamato senza argomenti di tipo, l'obbligo
  `constraint T of f` con la formula di D4 e la deduzione dal valore. Verifica: `pf.cpl` dà `pf:37:
  constraint T of q refuted`; `q([1,2])` e `q(a)` con `array[int] a` proved; `q(v)` con `any v` not
  proved; `q(nil)` nessun obbligo.
- [x] 3.2 La risoluzione inferita (D5). Verifica: `assert conta(numero()) = 1` con `post result = 1` è
  `proved`; `q(v)` con `int|array[int] v` refuted con un controesempio intero.
- [x] 3.3 Scrivere `test/verifica/vincoli.cpl` (i casi delle spec dentro func e proc) e generare
  `vincoli.ver`; rileggerla contro le spec. Aggiungere i `refuted` con controesempio a
  `controesempi.cpl` (in fondo, con l'`import`) e le righe dell'interprete a `controesempi.out`.
  Verifica: l'interprete fallisce su ognuno con `does not satisfy the constraint`.
- [x] 3.4 Eseguire `make && ./verify_test.sh`: rileggere ogni `.ver` cambiata (le generiche esistenti),
  aggiornarla solo dopo aver controllato ogni riga nuova o cambiata; i nuovi `refuted` delle fixture
  esistenti vanno in `controesempi.cpl`. Verifica: tutti passati.

## 4. Documentazione

- [x] 4.1 `docs/verify in cpl2.md`: le righe `constraint T of f` e `type arguments of f` nella tabella
  della sezione 3, un esempio in 5.4 (con l'output reale di `verify` e dell'interprete su `q({})`), la
  sezione 8 aggiornata (fuori: metodi generici, parametri valore, tipi dei parametri, `cannot infer`).
  `docs/generici in cpl2.md` se dice che `verify` non controlla i vincoli. Verifica: gli esempi,
  estratti dal file ed eseguiti, danno l'output scritto.
- [x] 4.2 `verify.cpl` (voce 5.7), `AGENTS.md` (paragrafo e conteggio di `verify_test.sh`). Verifica:
  rilettura.
- [x] 4.3 `openspec validate vincoli-verify --strict` passa.

## Workflow follow-up

- Archiviare la change solo quando lo chiede il proprietario, poi `openspec validate --specs --strict`.
