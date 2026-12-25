## Decisioni
- **I nomi vecchi si aggiungono**, non sostituiscono quelli di cpl2: i `.pcd` e i sorgenti esistenti li usano. Gli errori portano il nome chiamato.
- **`Root` si calcola come nel vecchio cpl**, `base` elevata a `1/exponent`: `Root(-8, 3)` e' un errore di dominio (per i negativi c'e' `Cbrt`), con `exponent` 0 e' la potenza infinita.
- **`Log` non cambia**: con la base naturale un programma gia' compilato darebbe un altro risultato senza nessun errore.
