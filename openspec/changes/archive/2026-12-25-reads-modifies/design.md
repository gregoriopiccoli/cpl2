## Context

Richiesta dell'utente (2026-12-25): le clausole dopo la dichiarazione, `\` per le liste lunghe, `?` riempito da `elaborate` come per i tipi, e un
modo per riavere la lista.

## Decisions

- **D1. Il compilatore controlla solo le liste, `verify` il codice.** Conta anche cio' che fanno le funzioni chiamate, che il compilatore non vede; un
  controllo parziale degli accessi diretti sarebbe una seconda regola, con falsi errori (metodi che ereditano un nome, variabili di una comprensione
  dichiarate dopo). A runtime niente, come per le leggi.
- **D2. Solo variabili di moduli.** `modifies q` copre lo stato di `q` e dei moduli che importa. Gli attributi e il contenuto dei parametri restano fuori.
- **D3. Modificare** e' assegnare, passare con `@`, o cambiare il contenuto attraverso il nome. Gli altri nomi dello stesso oggetto non si vedono: per
  questo il contenuto degli oggetti resta sconosciuto dopo ogni chiamata, e nessun altro `proved` dipende da questo limite.
- **D4. Le clausole sono indipendenti**; cio' che e' in `modifies` si puo' leggere; `pure` con una di loro e' un errore (vuol dire gia' nessuna).
- **D5. P-code:** `EFFECTS "f reads=a,b modifies=?"` dopo `ENDFUNC`/`ENDPROC`/`ABSTRACT`: le chiamate non lo incontrano, le impronte non cambiano. I `.pcd` di
  ogni versione precedente girano come prima: non lo contengono.
- **D6. Calcolo:** ogni unita' si esegue in silenzio registrando letture, scritture e chiamate note; poi un punto fisso. Ogni `effetti()` non
  dichiarato innocuo (`Muto`) e' codice sconosciuto: sbagliare per eccesso da' `not proved`, mai `proved`.
- **D7. Gli effetti calcolati si usano anche senza clausole**; una clausola non dimostrata non si usa mai come ipotesi.

## Risks / Trade-offs

- I metodi su un ricevente non esatto (anche `this.m()`) sono sconosciuti, perche' una derivata li puo' ridefinire. Si risolverebbe obbligando le
  ridefinizioni a rispettare le liste della base: non in questa change.
- Gli invarianti aggiunti da una classe derivata non si contano (i loro contratti chiamano solo funzioni pure).
- In testa a un ciclo e dopo un `try` con chiamate tutte le variabili restano sconosciute.
