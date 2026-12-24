# Proposta: `=?` e `-?` sulle classi

## Why

`-?` chiede di scrivere codice solo dentro un corpo: nel corpo di una classe e' un errore di sintassi. Chi vuole farsi scrivere una classe deve
prima scriverne lo scheletro, un `-?` per metodo:

```
class [int dim] fvector
  -? "vettore di float di dimensioni fisse"      -- oggi: syntax error: unexpected '-'
end
```

Per accettarlo serve anche `=?` in testa a una classe: un `-?` svolto lascia la sua frase come domanda aperta, e oggi una classe non puo' averne.

## What Changes

- `=? "frase"` come **prima riga del corpo di una classe**: una domanda sull'intera classe, con esito e impronta come per una func.
- `-? "frase"` come **unica riga del corpo di una classe**: `elaborate` lo sostituisce con attributi, metodi e invarianti, e la frase va in testa come
  `=?` aperto. Finche' non e' svolto, il programma si ferma quando costruisce un'istanza.
- `elaborate` esamina la domanda di una classe con leggi e `test` sulla classe, invarianti e contratti dei metodi. **`ok` richiede un `test`
  eseguito**: un `post` su un metodo solo non dice abbastanza su una classe.
- `test C for each [...]` accetta anche una **classe generica**: la legge sceglie gli argomenti, `var C[3] a := C[3]()`. Oggi e' `test C: not a func,
  proc or class`, quindi la classe dell'esempio non potrebbe mai avere un `ok`.
- La skill `cpl2-elaborate` impara il caso delle classi: una frase che non dice quali operazioni servono si chiarisce prima di scrivere.

Risultato di un `-?` svolto ed esaminato:

```
class [int dim] fvector
  =? "vettore di float di dimensioni fisse, a zero, con lettura e scrittura per indice" ok #3f2a91c0
  var array[float]! v := []
  ...
end
law fvector.scrive(int! i, float! x)
  var fvector[3] a := fvector[3]()
  a[i] := x
  post a[i] = x
end
test fvector for each [0, 2, 1.5]
```

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `code-questions`: `=?` e `-?` nel corpo di una classe, l'impronta di una classe.
- `elaborate-tool`: svolgere un `-?` di classe, le prove e l'esito di un `=?` di classe.
- `elaborate-skill`: la frase che non dice l'interfaccia.
- `law-tests`: una classe generica come soggetto.

## Impact

- `cpl2.gram`, `parser.c`, `domande.c`: posizione, p-code e impronta. Nessun pcode nuovo e nessun cambio di `PCODE_VERSIONE`: `QUESTION` e `TODO` ci
  sono gia', cambia solo dove possono stare.
- `interpreter.cpp`: `eseguiTest`, solo con `--laws`. Le chiamate non cambiano (si controlla con callgrind).
- `elaborate.cpp`: la classe come unita', le voci della risposta, le richieste.
- `verify.cpp`: i lettori dei corpi di classe ignorano `QUESTION`; l'elenco delle domande non cambia.
- Il messaggio di posizione di `=?` diventa `'=?' must be the first statement of a func, proc, method, class or begin block`.
- Documenti: `docs/elaborazione in cpl2.md`, `docs/leggi in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`, la skill.
