## Decisions
- **D1. La cartella e' di chi importa**, non del programma: un modulo vede solo i suoi import, come prima.
- **D2. Il modulo `geo` si avvolge, non si modifica**: aggiungere `base` al suo contesto lo farebbe vedere a tutti.
- **D3. Uno scontro e' un errore**, non una precedenza silenziosa. Conta solo un nome non `local` di `geo`.
- **D4. Nuova versione del p-code** con gli stessi pcode: `IMPORT` con un nome puntato ha cambiato significato. Il file di prima si rifiuta solo se ha un import puntato.
- **D5. Accesso per nome**: la cartella non usa la cache in linea di `LOADX`; il modulo dentro si'. Costo: una ricerca in piu' per `geo.base.x`.
- **D6. Un modulo interno** dentro la cartella lo raggiunge solo il codice di chi l'ha importato (`prg->modulo`): marcare `local` la cartella nasconderebbe anche i moduli pubblici.
