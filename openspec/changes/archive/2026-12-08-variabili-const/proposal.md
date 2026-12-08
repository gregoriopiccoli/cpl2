# Proposta: variabili const

## Why

`var int k := 10 const` compila ma non gira: `CONST` è emesso dopo la lista, senza operando, e
l'interprete lo rifiuta (`pcode not implemented`). Manca quindi un modo per dichiarare un nome che
non cambia, utile al lettore e, in prospettiva, al checker e alle funzioni pure (`purelexical.cpl`
§16.2). Il controllo deve arrivare senza rallentare le scritture delle variabili normali.

## What Changes

- Nuova forma di dichiarazione: `const <tipo> <nome> := <valore>, ...`, al posto di `var`. Ogni nome
  della lista deve avere un valore. `local` in coda resta accettato come per `var`.
- **BREAKING** — sparisce la forma `var ... const` (`const` in coda alla lista), che diventa un
  errore di sintassi. Oggi si ferma comunque a runtime, quindi nessun programma che gira si rompe.
- Una costante non si può assegnare: né con `:=`, né come variabile di `for`/`for each`, né passata
  per referenza (`@k`), né qualificata (`q1.k :=`, `thismodule.k :=`). Il `const` è
  **superficiale**: il contenuto di un array o di un dict costante si può ancora cambiare
  (`a[0] := 9`, `a.Append(1)`).
- Il **compilatore** rifiuta, contandoli nel codice d'uscita, tutti i casi che vede lessicalmente:
  assegnazione, variabile di `for`/`for each`, `@k`, `thismodule.k :=`, `const` senza valore,
  `const` nel corpo di una classe.
- L'**interprete** rifiuta i casi che il compilatore non può vedere: accessi qualificati, nomi della
  sessione interattiva dichiarati in un pezzo precedente, uso per nome prima della dichiarazione.
  Messaggio: `k: a constant cannot be assigned`.
- Una costante dichiarata in un blocco dentro un ciclo si dichiara di nuovo a ogni giro, con il
  valore nuovo.
- `from m import k` copia anche il fatto che `k` è costante.
- Il percorso veloce delle scritture (`STORE_LOCAL`, `STORE_MODULE`, `STORE_REF_LOCAL`) non cambia
  e non paga nulla.
- Fuori da questa change: le costanti come campi di classe (errore di compilazione), il `const`
  profondo, i parametri `const`, `local`.

## Capabilities

### New Capabilities

- `constant-variables`: la dichiarazione `const`, il divieto di assegnazione (a compile time e a
  runtime), le sue interazioni con blocchi, `for`, referenze, `from`, accessi qualificati e
  sessione interattiva.

### Modified Capabilities

Nessuna: la forma `var ... const` non ha una spec e non è mai girata.

## Impact

- `cpl2.gram`: `vardecl` con `CONST` in testa; via il nonterminale `const`. Rigenerare
  `cpl2.c`/`cpl2.h`.
- `parser.c`: un attributo "costante" nei nomi dello scope; errori di compilazione; emissione di
  `CONST <nome>` dopo ogni `VAR_STORE`/`BLOCK_VAR_STORE` di una costante.
- `interpreter.cpp`: `CONST` (pcode 80, già definito) diventa implementato, con il nome come
  operando; flag per posizione nel `layout`; controlli in `contextObj::store`, `STOREX`, `LOADREF`,
  `from`. I pcode implementati salgono a 130.
- `pcodes.h`/`pcodes.c`: nessun pcode nuovo.
- `test/`: fixture della feature e caso d'errore non catturabile; `AGENTS.md`; gli esempi
  `var ... const` in `classi.cpl` e `purelexical.cpl`.
- Prestazioni: callgrind su `fib(22)` e sul ciclo dei metodi, `Ir` invariati.
