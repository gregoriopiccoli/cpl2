## Decisioni

### 1. Un testo sbagliato da' `nil`, non `0`
Nel vecchio cpl `IntVal("abc")` era `0` e `IntVal("12abc")` era `12`: un dato sbagliato diventava un numero credibile. Qui il testo deve essere tutto un numero, a parte gli spazi all'inizio e alla fine; altrimenti il risultato e' `nil`, o `fallback`. Per avere lo zero si scrive `IntVal(s, 0)`. Resta diverso `"12abc"`, che da' `fallback` e non `12`.

Anche un `text` `nil` da' `fallback`: cosi' `IntVal(s.Recv())` non e' un errore quando la connessione e' finita.

| testo | `IntVal` | `FloatVal` | `Val` |
|---|---|---|---|
| `"12"`, `" 12 "`, `"+12"` | `12` | `12.0` | `12` |
| `"-3.5"` | `nil` | `-3.5` | `-3.5` |
| `".5"`, `"5."` | `nil` | `0.5`, `5.0` | `0.5`, `5.0` |
| `"1e3"` | `nil` | `1000.0` | `1000.0` |
| `"3,5"`, `"1.000,00"`, `"12abc"`, `""` | `nil` | `nil` | `nil` |
| `"9223372036854775808"` (non sta in un `int`) | `nil` | `9223372036854775808.0` | `nil` |
| `"inf"`, `"nan"`, `"1e999"`, `"0x1F"` | `nil` | `nil` | `nil` |

Il separatore e' sempre il punto, qualunque sia la lingua del sistema.

### 2. `LongVal` non c'e'
Gli `int` di cpl2 sono gia' a 64 bit: e' `IntVal`.

### 3. `Max` e `Min` sono built-in, `math.Max` e `math.Min` restano
Quelle di `math` prendono due numeri e la loro firma dice che danno un numero: servono ancora, e i programmi compilati le usano. Quelle nuove prendono valori di ogni tipo confrontabile, quindi il risultato e' `any`. Regole:
- i `nil` si saltano; senza valori, o con soli `nil`, il risultato e' `nil`;
- fra due valori uguali resta il primo: `Max(1, 1.0)` e' `1`;
- un `int` e un `float` si confrontano come numeri, e il risultato e' il valore com'era;
- valori non confrontabili (`Max(1, "a")`) sono l'errore di `<`; nel vecchio cpl davano `nil`, che nasconde l'errore;
- un `nan` vince, come in `math.Max` e `math.Min`;
- gli elementi di un array si passano con `Max(a!)`.

### 4. `mod` con i `float`
`a mod b` con un operando `float` e' il resto della divisione troncata, con il segno di `a`, come fra `int`: `7.5 mod 2` e' `1.5`, `-7.5 mod 2` e' `-1.5`. Con divisore zero segue IEEE come `/`: `nan`. Fra due `int` non cambia niente. `div` con un `float` resta un errore: nel vecchio cpl non era definita.

### 5. Built-in con un parametro variadico
Le macro hanno un parametro nuovo, che raccoglie gli argomenti in piu' in un array come per una func. La firma stampata e' `func any builtin.Max(any values ...)`. Passarlo per nome e' lo stesso errore di una func (`parameter 'values' is variadic calling Max`).

### 6. `verify` e C++
- `verify`: `IntVal` e `Val` danno un valore che puo' essere `nil`; con un `fallback` non `nil` il risultato di `IntVal` e `FloatVal` non e' `nil`. `Max` e `Min` fra `int` hanno il valore esatto.
- `native auto`: `mod` fra `float` diventa C++; le conversioni e `Max`/`Min` restano istruzioni eseguite dall'interprete, quindi ogni corpo resta traducibile. Tradurle si puo' fare dopo, se serve la velocita'.
