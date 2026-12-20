# Proposta: verify controlla le chiamate ai built-in

## Why

L'interprete controlla gli argomenti dei built-in **sempre**, anche senza `-c` (`builtinArgs`:
`adattaTipo` + `tipoCompatibile` su ogni parametro), e rifiuta i parametri in piu'. `verify` invece
tratta una chiamata a un built-in come una chiamata qualunque: opaca, nessun obbligo sugli
argomenti, risultato qualunque, variabili di modulo rese arbitrarie. Cosi'

    proc p(int! i, str s)
      var int k := At(i, s)

e' `type of k not proved` e nient'altro, mentre l'interprete con `s = nil` o `i` intero si ferma
(`At: find: value 1 is not compatible with type str!`). E' la prima voce della priorita' di
`verify.cpl` (5.1): le chiamate ai built-in sono le piu' comuni, e le firme sono note.

## What Changes

- Una **tabella delle firme** dei built-in in `verify.cpp`, scritta come l'interprete le stampa
  (`func int builtin.At(str! find, str! source, int! occurrence:=1)`), per: i built-in di
  `builtin`, i metodi di `str`, `array`, `dict`, `tuple`, `date`, `datetime`, `clocktime`, `error`,
  le funzioni dei moduli nativi `math`, `time`, `file`.
- Una chiamata posizionale (`CALL n` senza `N` e `S`) a un built-in riconosciuto da' l'obbligo
  `argument <param> of <f>` per ogni parametro, con le regole di `builtinArgs`: un argomento
  passato appartiene al tipo del parametro dopo la promozione int -> float; un parametro `T!` non
  passato e senza default e' `nil`, quindi l'obbligo e' confutato; troppi argomenti sono l'obbligo
  `arguments of <f>`, confutato (`too many parameters calling At`).
- Riconoscere il built-in: `LOAD <nome>` di un nome di `builtin` non dichiarato dal modulo ne' dalla
  funzione; `builtin.<nome>` (`BUILTIN_MOD` + `LOADX`); `LOADX <metodo>` su un valore di genere noto
  (`#str`, `#array`, ...); `LOADX <nome>` sul simbolo di un `import` di un modulo nativo.
- Il **risultato** e' un valore del tipo dichiarato: non `nil`, tranne per i risultati `any` e per
  `file.Open` (che da' `nil` quando il file non si apre); i contenitori con il loro genere e tipo
  (`Keys()` e' un `array[str]`).
- Gli **effetti**: un built-in puro non rende arbitrarie le variabili di modulo (oggi si'); i
  metodi che modificano il ricevente (`Append`, `Insert`, `Remove`, `Clear`) gli tolgono gli
  elementi noti; i built-in non puri (`typecheck`, `time`, `file`, i metodi di `File`) restano
  chiamate con effetti.
- La lista `nomiBuiltin` (l'obbligo `name x`) si ricava dalla tabella. Un test controlla che la
  tabella sia uguale alle firme stampate dall'interprete.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: gli obblighi sugli argomenti dei built-in, il risultato e gli effetti delle
  loro chiamate.

## Impact

- `verify.cpp`: la tabella, il riconoscimento del callee, gli obblighi, il risultato; un dump della
  tabella (`VERIFY_FIRME=1`) per il test.
- `verify_test.sh` e `test/verifica/`: un test nuovo e il confronto della tabella con
  l'interprete; i `.ver` con chiamate a built-in cambiano (obblighi nuovi, risultati piu' precisi).
- Interprete, compilatore e p-code invariati; un commento presso le macro dei built-in ricorda di
  aggiornare la tabella di `verify`.
- Manuale `docs/verify in cpl2.md`; `verify.cpl` (voce 5.1).
