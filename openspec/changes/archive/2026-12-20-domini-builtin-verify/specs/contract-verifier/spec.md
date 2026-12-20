## ADDED Requirements

### Requirement: Le condizioni di dominio dei built-in sugli interi

Una chiamata a un built-in riconosciuto SHALL dare l'obbligo `pre of <f>` per ogni condizione che
l'interprete controlla nel corpo del built-in e che dipende solo da argomenti interi. L'obbligo
SHALL essere deciso come gli altri: dimostrato o confutato con controesempio.

#### Scenario: codice di Chr
- **WHEN** una `proc p(int! n)` esegue `? Chr(n)`
- **THEN** il rapporto contiene `pre of Chr refuted` con un controesempio fuori da 0..1114111 o nell'intervallo 55296..57343

#### Scenario: data non valida
- **WHEN** il modulo esegue `? MakeDate(2026, 2, 29)`
- **THEN** il rapporto contiene `pre of MakeDate refuted`

#### Scenario: count protetto (str.Left)
- **WHEN** una `proc q(str! s, int! n)` ha `pre n >= 0` ed esegue `? s.Left(n)`, e si verifica con `--all`
- **THEN** l'obbligo `pre of str.Left` e' `proved`

### Requirement: I built-in con condizioni sugli interi

Le condizioni sugli interi SHALL essere quelle di `Chr` (codice valido), `str.Left`/`str.Right`/
`str.Substr` (non negativi), `At`/`RAt` (`occurrence >= 1`), `MakeDate`/`MakeDateTime`/
`MakeClockTime` (data e ora valide), `math.Clamp` (`low <= high`) e delle funzioni di `math` con un
argomento intero fuori dominio (`Sqrt`, `Ln`, `Log`, `Log2`, `Arcsin`, `Arccos`).

#### Scenario: Sqrt di un negativo
- **WHEN** il modulo esegue soltanto `? math.Sqrt(-1)` dopo `import math`
- **THEN** il rapporto contiene `pre of math.Sqrt refuted`

### Requirement: Gli interi che traboccano nei built-in di math

`math.Abs`, `math.Sqr`, `math.Gcd`, `math.Lcm` e `math.Pow` con argomenti interi SHALL dare
l'obbligo `overflow` quando il risultato intero puo' uscire dal range a 64 bit, come gli operatori.

#### Scenario: Abs del minimo
- **WHEN** una `proc r(int! x)` esegue `? math.Abs(x)`
- **THEN** il rapporto contiene `overflow refuted` con controesempio `x = -9223372036854775808`

### Requirement: Le condizioni su valori non modellati

Una condizione di dominio che dipende da un valore che `verify` non modella (la lunghezza di un
array non letterale, il valore di una data, il contenuto di una stringa non costante, un float, la
presenza di una chiave) SHALL dare l'obbligo `pre of <f>`: confutato quando l'errore e' certo
qualunque sia quel valore, altrimenti `not proved`, mai `proved`.

#### Scenario: indice negativo
- **WHEN** una `proc s(array[int]! a)` esegue `a.Insert(-1, 5)`
- **THEN** il rapporto contiene `pre of array.Insert refuted`

#### Scenario: indice qualunque
- **WHEN** una `proc t(array[int]! a, int! i)` ha `pre i >= 0` ed esegue `? a.Remove(i)`
- **THEN** l'obbligo `pre of array.Remove` e' `not proved`

#### Scenario: spostamento enorme
- **WHEN** una `proc u(date! d)` esegue `? d.AddDays(5000000)`
- **THEN** il rapporto contiene `pre of date.AddDays refuted`

### Requirement: Il testo delle costanti stringa e gli array letterali

Per le condizioni sulle stringhe (`find` di `At`/`RAt` non vuoto, `text` di `Asc` non vuoto, il
pattern di `Format` con ogni `[` chiuso) `verify` SHALL usare il testo di una costante stringa; per
`Insert`/`Remove` di un array letterale la sua lunghezza.

#### Scenario: find vuoto
- **WHEN** una `proc v(str! s)` esegue `? At("", s)`
- **THEN** il rapporto contiene `pre of At refuted`

#### Scenario: find costante
- **WHEN** una `proc w(str! s)` esegue `? At("a", s)` e si verifica con `--all`
- **THEN** il rapporto non contiene un obbligo `pre of At` per quella chiamata (vale per costruzione e non si elenca)

### Requirement: Gli errori di dominio esclusi

`verify` SHALL non dare obblighi di dominio per la validita' UTF-8 delle stringhe, per i
contenitori congelati da un `const` e per gli errori del modulo `file` e dei metodi di `File`.

#### Scenario: metodo di una stringa letta da file
- **WHEN** una `proc x(str! s)` esegue `? s.Upper()`
- **THEN** il rapporto non contiene obblighi per quella chiamata
