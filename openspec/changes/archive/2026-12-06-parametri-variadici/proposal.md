# Proposal

## Why

La grammatica accetta già i parametri variadici (`int a ...` e `int d*`, vedi `parms.cpl`) ed emette
`PARM_VA`/`PARM_VD`, ma l'interprete li rifiuta con `pcode not implemented`. Oggi una proc che deve
accettare un numero variabile di valori, o opzioni per nome non previste, non si può scrivere se non
passando a mano un array o un dict.

## What Changes

- `T nome ...` (variadico posizionale): raccoglie in un array marcato `array[T]` i valori posizionali
  oltre i parametri regolari; `[]` se non ce ne sono, mai `nil`.
- `T nome*` (variadico nominato): raccoglie in un dict marcato `dict[T]` i parametri per nome che non
  sono parametri regolari; la chiave è il nome (`str`); `{}` se non ce ne sono, mai `nil`.
- Gli elementi seguono le regole dei contenitori tipizzati: promozione int -> float sempre, check
  di tipo sotto `--typecheck` con il messaggio del contenitore.
- Regole sull'ordine, controllate dal compilatore con diagnostica posizionata (in inglese): al
  massimo un `...` e un `*`; `...` dopo tutti i parametri regolari; `*` per ultimo. I variadici non
  hanno default (già oggi è un errore di sintassi).
- Il nome di un parametro variadico non si può passare per nome (`pa(a:=[1,2])` è un errore a
  runtime): i valori ci arrivano solo come extra.
- Con `...` i valori posizionali in più non sono più `too many parameters`; con `*` un nome
  sconosciuto non è più `parameter 'x' not found`.
- La firma stampa i variadici (`<proc m.pc(int i, str s, any a ..., any d*) -- pcode>`); il
  sottotipo tra firme considera solo i parametri regolari (le regole per i variadici sono rinviate).
- Le chiamate posizionali a proc senza variadici non eseguono istruzioni in più.

## Capabilities

### New Capabilities
- `variadic-parameters`: dichiarazione, regole d'ordine, raccolta dei valori extra posizionali e per
  nome, tipi dei contenitori risultanti, stampa nella firma, errori.

### Modified Capabilities
- `named-parameters`: un nome sconosciuto e i valori posizionali in più non sono errori quando la
  proc ha rispettivamente un variadico nominato o posizionale; nominare un variadico è un errore.

## Impact

- `interpreter.cpp`: nuovi pcode `pcodeParmVA`/`pcodeParmVD` in `makePCode()`, `procParm`
  (posizioni dei variadici, limite dei posizionali), `initParms`/`initParmsPerNome`/
  `abbinaArgomenti`, `makeProcOrFunc` (firma), `firmaType` (stampa), `procParm::print`.
- `parser.c`/`cpl2.gram`: controllo dell'ordine dei parametri (nessuna nuova sintassi, nessun nuovo
  pcode; `cpl2.c` da rigenerare solo se si tocca la grammatica).
- `AGENTS.md`: `PARM_VA`/`PARM_VD` escono dall'elenco dei pcode non implementati (106 -> 108).
- Nuove fixture `test/variadici.cpl`/`.out` e `test/variadici_err.cpl` (compile-only); gli errori d'ordine del compilatore si verificano a mano.
