# Proposta: verify controlla gli errori di dominio dei built-in

## Why

Con la change `argomenti-builtin-verify` `verify` controlla il **tipo** degli argomenti dei
built-in, ma non il loro **valore**: `Chr(-1)`, `"casa".Left(n)` con `n` negativo,
`MakeDate(2026, 2, 30)`, `math.Sqrt(-1)`, `a.Remove(i)` fuori dai limiti, `d.AddDays(n)` oltre
l'anno 9999 sono errori a runtime dell'interprete (sempre, anche senza `-c`) su cui `verify` tace.
E' il seguito indicato in `verify.cpl` (voci 3.3-3.5) e il passo successivo della sua priorita'.

## What Changes

- Per ogni built-in con un errore di dominio, la condizione che l'interprete controlla nel corpo
  diventa un obbligo alla chiamata: **`pre of <f>`** (`pre of Chr`, `pre of str.Left`, `pre of
  math.Sqrt`, `pre of array.Insert`), e **`overflow`** per gli interi che traboccano (`math.Abs`,
  `math.Sqr`, `math.Pow` con argomenti interi, `math.Gcd`, `math.Lcm`).
- Le condizioni sugli **interi** si decidono come gli altri obblighi (dimostrate, confutate con
  controesempio): `Chr` (codice valido), `Left`/`Right`/`Substr` (non negativi), `At`/`RAt`
  (`occurrence >= 1`), `MakeDate`/`MakeDateTime`/`MakeClockTime` (data e ora valide, anno bisestile
  compreso), `math.Clamp` (`low <= high`), le funzioni di `math` con argomenti interi (`Sqrt`,
  `Ln`, `Log`, `Log2` di un negativo, `Arcsin`/`Arccos` fuori da [-1, 1]).
- Le condizioni su **valori che `verify` non modella** (la lunghezza di un array, il valore di una
  data, il contenuto di una stringa, un float, la presenza di una chiave) danno l'obbligo comunque
  (decisione del proprietario): **confutato** quando l'errore e' certo qualunque sia il valore non
  modellato (`a.Insert(-1, x)`, `d.AddDays(5000000)`), altrimenti **`not proved`**.
- `verify` conosce il testo delle **costanti stringa** e la lunghezza degli **array letterali**:
  `At("", s)` e `d.Format("[YYYY")` sono confutati, `At("a", s)` dimostrato, `[1,2].Remove(5)`
  confutato.
- Fuori: la validita' UTF-8 delle stringhe, i contenitori congelati da un `const` (`Append: the
  value is constant`), gli errori del modulo `file` e dei metodi di `File` (file aperti, fine del
  file): restano in `verify.cpl`.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: gli obblighi `pre of <f>` e `overflow` alle chiamate dei built-in, il testo
  delle costanti stringa e la lunghezza degli array letterali.

## Impact

- `verify.cpp`: una funzione delle condizioni per built-in (accanto a `testiFirme`), `Val::testo`
  per le costanti stringa, la lunghezza degli `elementi` di un array letterale.
- Test: `test/verifica/domini_builtin.cpl` + `.ver`, le confutazioni con ingressi in
  `controesempi.cpl`; i `.ver` con chiamate a quei built-in cambiano (obblighi nuovi, spesso `not
  proved`).
- Interprete, compilatore e p-code invariati; un commento presso i `throw` dei built-in ricorda la
  condizione in `verify.cpp`.
- Manuale `docs/verify in cpl2.md` 5.4; `verify.cpl` (3.3-3.5).
