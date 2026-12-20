# Proposta: verify controlla unioni, alias ed enum in type of x

## Why

`verify` controlla l'obbligo `type of x` per `int`, `bool`, i tipi base, le classi del modulo e i
contenitori, ma per un'unione, un alias o un enum lo slot e' "sconosciuto": la scrittura da' un
valore qualunque, nessun obbligo, e conta come una chiamata (rende arbitrarie le variabili del
modulo). Quindi `var int|str u := x` con `x = 1.5`, `var colore c := n` con un intero, `var ia v :=
"a"` con `type array[int] ia` sono errori di `./interpreter -c` su cui `verify` tace (voci 2.1, 2.3,
2.4 di `verify.cpl`, seconda nella priorita' del file).

## What Changes

- **Unioni**: un'unione le cui alternative sono tutte tipi modellati (`int`, `bool`, i tipi base, le
  classi del modulo, i contenitori, gli enum, altre unioni, con o senza `!`) e' un tipo modellato:
  un valore la soddisfa se soddisfa una alternativa con le regole dell'assegnazione (nil ammesso se
  un'alternativa lo ammette, un int in un'alternativa `float`), e `(T1|T2)!` esclude nil. Una
  scrittura non e' piu' una chiamata. Un'unione con un'alternativa non modellata (un `with`, una
  firma, una classe di un altro modulo) resta sconosciuta come oggi; con `any` fra le alternative
  accetta tutto.
- **Alias**: `type <tipo> <nome>` a livello di modulo e' risolto al suo tipo, ovunque il nome sia
  usato come tipo (dichiarazioni, parametri, risultati, elementi di contenitori, alternative di
  unioni, altri alias). Un alias di un tipo non modellato resta sconosciuto.
- **Enum**: `enum colore rosso, verde` del modulo e' un tipo modellato i cui valori sono
  `colore.rosso`, `colore.verde`: `type of x` su uno slot `colore` e' dimostrato per un suo valore,
  confutato per un intero, una stringa, un valore di un altro enum; `colore.rosso` non e' piu' un
  accesso opaco (nessun effetto).
- **`is` e `switch type`**: con le regole di `is` (nil solo per `any`, nessuna promozione), anche
  per i tipi base, gli enum, le unioni e gli alias, senza effetti; oggi danno un booleano
  sconosciuto con gli effetti di una chiamata.
- Fuori: i tipi `with` (codice: voce 2.2), gli enum di una classe (`C.colore`), gli alias e gli enum
  di altri moduli (`q.colore`), un membro inesistente (`colore.blu`), la marcatura di un contenitore
  scritto in uno slot di unione (quale alternativa sceglie: il contenitore resta di tipo ignoto).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: `type of x`, `is` e `switch type` per unioni, alias ed enum del modulo.

## Impact

- `verify.cpp`: il tipo completo `TipoS` di un'unione (genere `|`, le alternative in `args`), il
  genere `#e:<enum>` per gli enum, le tabelle `aliasModulo`/`enumModulo` lette in `dividiInUnita`,
  `valutaTipi` e `passo` (`LOAD*`, `OR_TYPE`, `NOT_TYPE`, `LOADX` su un enum), `entra`,
  `sottotipoCerto`, `appartiene`, `adatta` (la promozione dentro un'unione).
- Test: `test/verifica/unioni_alias_enum.cpl` + `.ver`, i casi confutati con ingressi in
  `controesempi.cpl`; i `.ver` esistenti con unioni o enum cambiano.
- Interprete, compilatore e p-code invariati.
- Manuale `docs/verify in cpl2.md`; `verify.cpl` (2.1, 2.3, 2.4).
