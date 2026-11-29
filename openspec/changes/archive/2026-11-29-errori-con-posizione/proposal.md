# Proposta

## Perché

Un errore a runtime oggi non dice dove è avvenuto: una parte degli errori stampa il messaggio
su stdout nel punto in cui nasce (mescolato all'output del programma), poi l'eccezione non è
catturata da nessuno e `terminate` ripete il testo su stderr e chiude con abort (exit 134). In
un programma con più moduli e funzioni, trovare la riga che ha fallito richiede di indovinare.

## Cosa cambia

- Ogni errore a runtime viene riportato con **una sola riga su stderr** nel formato
  `<modulo>:<riga>: <messaggio>`: il modulo e la riga del sorgente dell'istruzione che ha
  fallito, anche se è dentro una func/proc/metodo o in un modulo importato. Se la riga non è
  nota (p-code senza `LINE`) il formato è `<modulo>: <messaggio>`.
- L'interprete cattura l'errore e termina con **exit 1** (come per un file non caricabile),
  invece dell'abort con exit 134; vale anche con `--bench`.
- Le stampe su stdout nei punti in cui nasce l'errore vengono tolte: lo stdout contiene solo
  l'output del programma. I dettagli che oggi esistono solo nella stampa (pcode non
  implementato, `ToDo`) passano nel messaggio.
- **BREAKING** per chi legge gli errori da stdout o si aspetta l'exit 134.
- Nessun costo sul percorso senza errori: la posizione si ricava dal `pc` solo quando un errore
  avviene (verifica con callgrind).

Fuori da questo change: la catena delle chiamate (traceback), la colonna, il testo dei messaggi
esistenti (resta quello di oggi, solo prefissato).

## Capacità

### Nuove capacità
- `runtime-errors`: come l'interprete riporta un errore a runtime: posizione (modulo e riga),
  formato, stream e codice di uscita.

### Capacità modificate
- `class-blocked-names`: i due requisiti che dicono "stampato su stdout" passano alla regola
  generale (una riga su stderr con modulo e riga).

## Impatto

- `interpreter.cpp`: `interp::run()` (cattura e posizione al primo passaggio), `pcodeProgram`
  (nome del modulo), `sys::loadModule`, `main` (stampa e exit 1), i 10 punti con `cout << err`,
  `pcodeNotImpl`/`pcodeToDo`.
- `AGENTS.md` (le frasi "errors print on stdout and throw `domain_error`").
- Test: casi d'errore verificati a mano (runtest confronta solo lo stdout e considera fallita
  un'esecuzione con exit diverso da 0).
