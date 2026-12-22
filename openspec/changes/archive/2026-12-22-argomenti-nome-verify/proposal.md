# Proposta: verify risolve le chiamate con argomenti per nome, referenze e variadici

## Why

`verify` risolve una chiamata a una funzione del modulo solo se è posizionale (`CALL <n>` senza i flag
`N`/`S`), non ha più argomenti dei parametri e la funzione non ha parametri `@` né variadici
(`verify.cpl` 5.4 e 5.5). Tutte le altre chiamate sono opache: nessun `pre of f`, nessun `type of`,
nessun `post` come ipotesi, e nessun controllo degli errori che l'interprete dà sempre, anche senza
`-c`:

- `parameter 'c' not found calling p`, `parameter 'a' passed twice calling p`, `too many parameters
  calling p` (oggi una chiamata con troppi argomenti è semplicemente non risolta);
- `parameter 'v' is by reference: pass @name calling r`, `parameter 'x' is not by reference calling
  p`, `parameter 'v' is int@, @ff is float calling r` (i tipi di una referenza devono essere uguali);
- `parameter 'a' is variadic calling pa` (un variadico passato per nome).

Gli argomenti per nome e le referenze sono comuni (`divmod(17, 5, @q)`, `At("a", s, occurrence:=2)`):
la verifica di un programma che li usa perde ogni informazione alla prima chiamata.

## What Changes

- **L'abbinamento degli argomenti** ai parametri si fa come l'interprete (`abbinaArgomenti`,
  `procParm::initParmsPerNome`): gli argomenti senza nome riempiono i parametri dal primo, quelli con
  nome il loro parametro, i variadici raccolgono gli avanzi, i parametri non passati prendono il default
  o `nil`.
- **L'obbligo `arguments of f`**, deciso senza solver, per gli errori di abbinamento (nome che non c'è,
  passato due volte, troppi argomenti, referenza mancante o di troppo, tipi di referenza diversi,
  variadico per nome), con il messaggio dell'interprete nel rapporto (`error: ...`) come `class C`.
- **La chiamata risolta** anche con argomenti per nome, referenze `@v` e variadici: `pre of f`, `type
  of` sugli argomenti, `post` come ipotesi; dopo la chiamata la variabile passata con `@v` è un valore
  qualunque del suo tipo (il corpo la può scrivere), legata ai `post` che nominano il parametro.
- **I built-in** chiamati per nome (`At("a", s, occurrence:=2)`): gli obblighi `argument p of f` e
  `arguments of f` di oggi, con l'abbinamento per nome.

**Fuori:** lo spread `x!` (il numero di argomenti dipende dal valore), le referenze a un attributo o a
un elemento (non esistono nel linguaggio), un default che non è un letterale (il parametro è un valore
qualunque del suo tipo, approssimato).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: l'abbinamento degli argomenti, l'obbligo `arguments of f` per le funzioni del
  modulo, le chiamate risolte con nomi, referenze e variadici.

## Impact

- `verify.cpp`: `NAMEDPARM` (oggi un valore opaco) diventa un marcatore sulla pila; `LOADREF` porta già
  `Val::rif`; una funzione di abbinamento comune a funzioni del modulo, metodi e built-in;
  `chiamataRisolta` lega i parametri `@` (lettura e scrittura della variabile del chiamante) e i
  variadici (`#array`/`#dict` con la lunghezza nota); i default letterali dei parametri
  (`PARM_DEFAULT` ... `ENDPARM_DEFAULT`).
- Fixture nuova `test/verifica/argomenti_nome.cpl`, casi in `controesempi.cpl`; cambiano i `.ver` con
  chiamate per nome o con `@` (da rivedere: `chiamate`, `chiamate_builtin`, `referenze`...).
- `docs/verify in cpl2.md` (tabella degli obblighi, 5.4, 8), `verify.cpl` 5.4 e 5.5, `AGENTS.md`.
