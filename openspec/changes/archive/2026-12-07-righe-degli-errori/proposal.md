# Proposta: gli errori citano la riga giusta

## Why

La conversione dei casi d'errore in test (change errori-nei-test) ha fatto vedere due cose sulle righe
degli errori a runtime.

1. Il compilatore emette il `LINE` di una riga appena la legge, ma una regola della grammatica che
   finisce con `EOL` si riduce solo quando lemon vede il primo token della riga **seguente**: il
   p-code della sua azione finisce sotto il `LINE` sbagliato. Un errore di `IF_FALSE` in `if`,
   `elseif`, `while` e nel `with` di `for each`, o di `FOR_TEST` in `for`, cita la riga dopo
   (`if 1` alla riga 1 -> `m:2: ...`). Il `catch` è stato corretto a mano con una toppa; la prossima
   regola con `EOL` ripresenterebbe il problema.
2. Un errore nell'espressione di default di un parametro cita la riga dell'intestazione della
   funzione, non quella della chiamata. È giusto (è codice della funzione, e indica quale espressione
   è sbagliata), ma AGENTS.md dice soltanto "un errore di binding cita la riga della chiamata".

Inoltre `IF_FALSE` dice sempre `if with a non boolean expression`, anche quando la condizione è di un
`while`, di un `until` o del `with` di un `for each` o di una comprensione.

## What Changes

- Il compilatore emette il `LINE` di una riga **dopo** aver passato a lemon il primo token della riga:
  le riduzioni che quel token provoca emettono prima il codice della riga precedente. Si toglie la
  toppa di `catchApri`. Le righe senza token (vuote, solo commenti) non emettono più un `LINE`.
- La regola delle posizioni si precisa: un errore nel calcolo di un default cita la riga del default.
- Il messaggio di una condizione non booleana diventa `la condizione non e' un bool: <valore>`, uguale
  per ogni costrutto (la riga dice quale).

## Capabilities

### Modified Capabilities

- `runtime-errors`: le righe delle condizioni e dei default, il messaggio della condizione.

## Impact

- `parser.c`: il ciclo di `parse()`; `catchApri` perde la toppa (e `catchRiga`).
- `interpreter.cpp`: il messaggio di `IF_FALSE` (in `ciclo()` e in `pcodeIfFalse::exec`), lanciato da
  una funzione fuori linea.
- `test/righe_errori.cpl`/`.out` (nuovo); `test/foreach.out` (riga e messaggio del caso `with`).
- Il p-code di ogni sorgente cambia (posizione dei `LINE`, nessun `LINE` per le righe vuote); i
  `.pcd` vecchi girano invariati.
- `AGENTS.md`: la regola delle posizioni, l'emissione dei `LINE`, il paragrafo delle eccezioni.
