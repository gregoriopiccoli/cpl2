# Disegno

- **D1. Chi deduce.** Il compilatore non conosce i tipi dei valori; `verify` si'. Durante l'esecuzione simbolica, a ogni dichiarazione il cui tipo e'
  un `ANY_TYPE`, il valore si traduce in un tipo scritto come nel sorgente: le etichette possibili le dice il solver, il resto i campi del valore
  (classe, genere, marchio, istanziazione). Nessun obbligo cambia.
- **D2. `?` e `any`.** Nel p-code sono uguali: li distingue `elaborate`, che guarda il sorgente. `any` e' una scelta, `?` una domanda.
- **D3. nil.** Il tipo e' senza `!` (`var int x`), anche se il valore non e' mai nil: accetta tutto quello che la variabile riceveva. `?!` diventa
  `int!`. Il `!` degli elementi di un contenitore marcato si conserva: e' il suo tipo.
- **D4. Contenitori.** Un letterale prende il tipo comune degli elementi (`[1, 2]` e' `array[int]`), `any` se sono diversi. `[]` e `nil` non dicono
  niente: il `?` resta.
- **D5. Metodi.** Il risultato di un metodo su un ricevente che puo' essere di una classe derivata ha il tipo dichiarato, come il tipo statico di altri
  linguaggi. Una ridefinizione puo' cambiarlo: `verify` lo dice `not proved` e il rapporto lo riporta.
- **D6. Un tipo sbagliato non si scrive.** Dopo la sostituzione il programma deve compilarsi e `verify` non confutare niente di nuovo (una scrittura
  successiva di un altro tipo). Dopo un ciclo il cammino e' approssimato e l'obbligo sarebbe solo `not proved`:
  `verify --types` segnala con `mismatch` una scrittura che non puo' riuscire con nessun valore. Si provano tutti insieme; se qualcosa non va si dimezza il gruppo.
- **D7. Giri.** Il tipo di una variabile ne fa conoscere altri: si ripete finche' non se ne trovano piu'.
- **D8. Prima dei segni.** Cambiare un tipo cambia l'impronta delle domande: i `?` si fanno prima dei `=?`.

Fuori: parametri, risultati, `array[?]`, `catch (? e)`, unioni con `?`; i valori che sono func, tipi o moduli; il tipo dalle scritture successive.
