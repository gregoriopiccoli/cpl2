## Decisioni
- **Un pcode nuovo invece di cambiare `DIV`**: i programmi gia' compilati devono comportarsi come quando furono compilati.
- **`1 / 0` fra due `int` resta un errore**, come nel vecchio cpl; con un operando `float` segue IEEE come prima.
- **`Round` arrotonda le cifre con cui il numero si stampa**, non `x * 10^digits`: `Round(2.675, 2)` e' `2.68`. La meta' si allontana da zero, come in `Round(x)` (nel vecchio cpl andava verso l'alto: `Round(-2.5)` era `-2`).
- **`Rand` e `Randomize` stanno in `math`** con le altre funzioni numeriche; con `from math import` si scrivono come nel vecchio cpl. Non sono pure.
- **Un generatore proprio** (splitmix64): con lo stesso seme la stessa serie su ogni sistema. Non e' adatto alla crittografia.
