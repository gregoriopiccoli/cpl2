# Proposta: uguaglianza con nil

## Why

In cpl2 ogni slot senza `!` ammette `nil`, ma oggi non si può confrontare un valore con `nil` in
modo affidabile. Lo ha fatto emergere il verificatore (`verificatore-contratti`):
- `x = nil` è un errore runtime quando `x` è un int (`int op = with a non int`), una stringa, una
  data, un array…;
- `x <> nil` è un errore **per ogni** `x`: `int op < with a non int` per un int, `ne not
  implemented` quando `x` è nil;
- funziona solo `nil = x`.

Inoltre i messaggi di `<>`, `<=`, `>=`, `>` fra int dicono `<` (`int op < with a non int`), copiati
da `lt`.

## What Changes

- **BREAKING** (ciò che era un errore ora ha un valore): `=` e `<>` con almeno un operando `nil`
  sono definiti per **ogni** valore. `x = nil` è `true` solo se `x` è nil, `x <> nil` il contrario,
  qualunque sia il tipo di `x` (int, str, bool, date, array, istanza, funzione, tipo…). La regola sta
  nei pcode `EQ` e `NE`, prima di chiedere l'operazione al valore.
- `x <> y` vale `not (x = y)` per i valori che non definiscono un proprio `<>`. Oggi quei valori
  danno `ne not implemented`. I tipi che hanno un `<>` proprio (int, float, str, bool, date,
  datetime, clocktime, enum) lo tengono, con lo stesso risultato di `not (x = y)`.
- Fra due valori non nil di tipi incompatibili (`1 = "1"`, `true = 1`, `"a" <> 1`) `=` e `<>`
  restano un errore runtime: con i tipi dichiarati è quasi sempre un bug.
- I messaggi degli int nominano l'operatore vero: `int op <> with a non int`, `int op <= …`, `int op
  >= …`, `int op > …`. `int op = …` e `int op < …` sono già giusti.
- `verify` segue la nuova semantica: `x = nil` e `x <> nil` non danno più obblighi `operand`, e
  `x <> nil` esclude nil in un `pre`.

## Capabilities

### New Capabilities
- `comparison-operators`: la semantica di `=` e `<>` (nil, default di `<>`, tipi incompatibili) e
  i messaggi d'errore dei confronti fra int.

### Modified Capabilities
- `contract-verifier`: il requisito "Obblighi sugli operandi nil" descrive le regole di `=`/`<>`
  dell'interprete, che cambiano.

## Impact

- `interpreter.cpp`: `pcodeEq::exec`, `pcodeNe::exec`.
- `cplobject.h`: il default di `obj::ne`.
- `basetypes.cpp`: quattro messaggi di `intObj`.
- `verify.cpp`: `Esec::uguale`.
- Fixture: una nuova `test/uguaglianza.cpl`; `test/verifica/operandi.cpl`, `.ver` e
  `controesempi.cpl`/`.out` aggiornati.
- `AGENTS.md`: il paragrafo di `verify` su `=`/`<>` e una riga sulla semantica.
- Il p-code non cambia: nessun pcode nuovo, i `.pcd` esistenti girano uguali salvo i casi che
  prima erano errori.
