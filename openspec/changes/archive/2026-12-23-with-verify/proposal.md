# Proposal

## Why

`verify` tratta ogni tipo `with` come un tipo sconosciuto: ne butta via sia la base sia il predicato.
In `pf.cpl`, con `type int! with this>=0 pos` e `func int f(pos i)` con `post result>=0`, `verify`
dice `operand not proved` con `i = nil`, `post not proved` con `i` negativo e `type of result
refuted` con `i = false`. L'ultimo è un falso allarme, perché con `-c` l'interprete rifiuta `false`
all'ingresso di `f`. Un `refuted` deve essere riproducibile con `-c`, quindi questo è un errore di
`verify`, non soltanto un limite.

## What Changes

- Un tipo `with` del modulo (`type <base> with <predicato> <nome>`, oppure scritto direttamente in un
  parametro, in una variabile o nel risultato) conserva la sua **base** (`int!`, `str`, una classe...)
  e ricorda il suo **predicato** (l'intervallo di p-code fra `WITH_TYPE` ed `ENDWITH`).
- Il predicato si valuta come fa l'interprete, con `this` uguale al valore controllato, e vede i nomi
  del modulo. Vale soltanto se la base accetta il valore. Se il predicato chiama codice opaco il
  risultato è approssimato. Un errore nel predicato (per esempio `nil > 0`) fa fallire il controllo.
- **Ipotesi**: un parametro di tipo `with` all'ingresso dell'unità, una variabile del modulo di tipo
  `with` letta in una funzione, e il risultato `with` di una chiamata risolta valgono base e
  predicato, perché con `-c` l'interprete li ha controllati.
- **Obblighi**: `type of x` su uno slot di tipo `with` controlla base e predicato. Vale per `var`,
  assegnazioni, argomenti di una chiamata risolta, `result :=` e `type of result` alla fine. Così
  `f(-1)` diventa `refuted`.
- `is` e `switch type` con un tipo `with` del modulo si decidono con la base (regole di `is`) e il
  predicato.
- Restano non modellati, come oggi: un tipo `with` dentro un'unione o un contenitore (`array[pos]`),
  gli attributi di tipo `with`, i tipi `with` di altri moduli, quelli negli argomenti dei generici e i
  vincoli.

## Capabilities

### New Capabilities

### Modified Capabilities
- `contract-verifier`: gli slot di tipo `with` non sono più "non modellati". Nuovi requisiti per la
  base e il predicato come ipotesi e come obbligo, e per `is`/`switch type`.

## Impact

- `verify.cpp`: `TipoS` (un campo per il predicato), `valutaTipi` e il caso `WITH_TYPE` di `passo`,
  una valutazione del predicato simile a `condizioneUnita`, `entra`/`controllaTipo1`,
  `appartieneS`, `preparaUnita`, la lettura delle variabili del modulo, i risultati delle chiamate
  risolte. Va rivisto ogni punto che usa solo il `Ty` di uno slot e non il tipo completo, perché lì il
  predicato andrebbe perso.
- Le `.ver` delle fixture che usano tipi `with` possono cambiare (`costanti_modulo`, `unioni_alias_enum`);
  quelle dei `with` di classe (`stati_classi`, `stati_verify`, `attributi_valori`) no.
- Nessuna modifica all'interprete né al p-code.
- Manuali: `docs/verify in cpl2.md`, `docs/tipi con with.md` (sezione su `verify`); `verify.cpl`
  (voce 2.2); `AGENTS.md`.
