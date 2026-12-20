# Design

## Context

I moduli nativi si dichiarano fra `NATIVE_MODULE(nome)` e `END_NATIVE_MODULE` con le macro
`BUILTIN_FUNC`/`BUILTIN_PROC`; le fabbriche girano al primo `import`. `NATIVE_MODULE` ridichiara
`bi_puro=false` (change funzioni-pure: `time` e `file` hanno effetti). Le macro dei parametri
conoscono `int`, `str`, `bool`, `any`, le date, ma non `float`; i tipi del risultato lo stesso. Non
esiste un built-in che porti un `float` a `int`. Un nome di modulo nativo puo' essere un oggetto
qualunque (il modulo `file` registra il tipo `File` con una fabbrica scritta a mano).

## Goals / Non-Goals

**Goals:**
- Le funzioni matematiche principali, con le regole dei built-in (argomenti per posizione e per
  nome, controllo di tipo sempre acceso, firma stampata).
- Pure: usabili nelle func `pure`, nei contratti, nelle leggi.
- Errori chiari dove il risultato non e' un numero reale; IEEE dove e' infinito.

**Non-Goals:**
- Numeri casuali (hanno uno stato: un modulo `random` a parte, non puro).
- Modellare le funzioni in `verify` (restano chiamate opache).
- Un tipo `decimal`, i complessi, le funzioni statistiche su array.

## Decisions

### D1. Il nome del modulo: `math`, minuscolo
I moduli nativi e i moduli in generale hanno nomi minuscoli (`time`, `file`); le funzioni hanno
l'iniziale maiuscola (`AddDays`, `Open`). Quindi `import math` e `math.Sqrt(x)`. (Se il proprietario
preferisce `Math` basta cambiare il nome nella macro.)

### D2. Tipi: float, con gli interi che restano interi dove ha senso
- `P_NOTFLOAT(x)`: il tipo `float!`; un `int` si promuove (lo fa gia' `adattaTipo` nei parametri dei
  built-in), nel corpo arriva un `double`.
- `P_NOTNUM(x)`: il tipo `(int|float)!`; nel corpo un `const obj*` letto con `eIntero(o)` /
  `comeDouble(o)`.
- Risultato `float` (`BI_RIT_float`) per le funzioni reali; `int|float` (`BI_RIT_num`, un `orType`
  costruito una volta) per `Abs`, `Sqr`, `Min`, `Max`, `Clamp`, `Pow`: con argomenti tutti `int` il
  risultato e' `int` (overflow = `integer overflow`, `erroreTrabocco`), altrimenti `float`. `Pow`
  resta intera solo con esponente intero >= 0 (`Pow(2, 10)` e' `1024`, `Pow(2, -1)` e' `0.5`,
  `Pow(0, 0)` e' `1`). `Sign`, `Floor`, `Ceil`, `Round`, `Trunc`, `Gcd`, `Lcm` danno `int`;
  `IsNan`, `IsInf`, `IsFinite` danno `bool`.
Alternativa scartata: tutto `float` (allora `Abs(-3)` darebbe `3.0`, scomodo per gli indici).

### D3. Errori
- **Dominio**: un risultato `nan` con argomenti che non sono `nan` e' l'errore
  `<Nome>: argument out of domain: <x>` (`arguments ... : <x>, <y>` con due argomenti): `Sqrt(-1.0)`,
  `Ln(-1.0)`, `Arcsin(2.0)`, `Pow(-8.0, 0.5)`, `Sin(math.Inf)`. Un controllo solo, generale
  (`dominio(nome, r, args)`), invece di una regola per funzione.
- **Infinito**: da argomenti finiti segue IEEE, come `1.0 / 0.0`: `Exp(1000.0)` e' `inf`, `Ln(0.0)` e'
  `-inf`. Un `nan` passato propaga (`Sqrt(nan)` e' `nan`).
- **Verso `int`**: `Floor`, `Ceil`, `Round`, `Trunc`, `Sign` su `nan`, e i primi quattro su un valore
  fuori da `int` a 64 bit, sono `<Nome>: the value does not fit an int: <x>`.
- `Gcd`/`Lcm`: interi; `Lcm` che trabocca e' `integer overflow`; `Gcd(0, 0)` e' `0`.

### D4. Le funzioni
| gruppo | funzioni |
|---|---|
| costanti | `Pi`, `E`, `Inf` (valori `float`, nomi del modulo non assegnabili) |
| esponenziali | `Exp(x)`, `Ln(x)`, `Log(x, base:=10.0)`, `Log2(x)`, `Pow(base, exponent)` |
| potenze | `Sqr(x)`, `Sqrt(x)`, `Cbrt(x)`, `Hypot(x, y)` |
| trigonometria | `Sin`, `Cos`, `Tan`, `Arcsin`, `Arccos`, `Arctan`, `Arctan2(y, x)`, `Sinh`, `Cosh`, `Tanh`, `Radians(degrees)`, `Degrees(radians)` |
| numeri | `Abs(x)`, `Sign(x)`, `Min(a, b)`, `Max(a, b)`, `Clamp(x, low, high)`, `Gcd(a, b)`, `Lcm(a, b)` |
| verso int | `Floor(x)`, `Ceil(x)`, `Round(x)` (meta' lontano da zero), `Trunc(x)` |
| classificazione | `IsNan(x)`, `IsInf(x)`, `IsFinite(x)` |
`Log` con `base`: `ln(x)/ln(base)` (`base` 1, negativa o zero: dominio); con la base di default
`log10`, esatto sulle potenze di 10. `Clamp` con `low > high` e' `Clamp: low is greater than high`.
Le funzioni usano `<cmath>` (portabile, anche MinGW); `Pi` non viene da `M_PI` (non standard) ma da
un letterale.

### D5. Purezza
`NATIVE_MODULE_PURO(math)` apre il namespace come `NATIVE_MODULE` ma lascia `bi_puro=true`: le
`cppFunc` di `math` hanno `pura=true` e passano il controllo di `pcodeCallPura`. Il nome `math` e' il
simbolo di un `import`, costante: una func pura lo legge.

### D6. Nessun p-code nuovo
`import math` e `math.Sqrt(x)` sono `IMPORT`, `LOADX`, `CALL` di oggi: un `.pcd` di una versione
precedente non usa `math` (prima del cambio `import math` cercava `math.pcd`), quindi niente da
tradurre e niente `PCODE_VERSIONE`.

## Risks / Trade-offs

- **`int|float` come risultato**: con `-c`, `var int a := math.Abs(x)` passa solo se a runtime e' un
  `int`; la firma lo dice (`int|float`).
- **Precisione**: i risultati sono quelli della libreria C del sistema; possono differire nell'ultima
  cifra fra piattaforme, quindi gli esempi della fixture usano valori esatti.
- **Un modulo `math` scritto dall'utente** (`math.cpl`) non si importa piu': il nativo ha la
  precedenza (regola di `native-modules`).

## Open Questions

(nessuna)
