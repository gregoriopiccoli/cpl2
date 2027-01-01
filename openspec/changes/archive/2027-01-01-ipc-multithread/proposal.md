## Why
`ipc.Serve` esegue una chiamata alla volta, nel thread principale: una lenta ferma tutti i clienti. Ora che i thread girano insieme, un server puo' eseguire ogni chiamata in un thread suo.

## What Changes
- `ipc.Register(name, obj, group := "", multithread, threads)`:
  - `multithread := true`: ogni chiamata a quell'oggetto si esegue in un thread, senza un massimo;
  - `threads := n`: lo stesso, ma al massimo `n` chiamate insieme per quel server; le altre aspettano il loro turno. Basta da solo, senza `multithread`.
- Senza i due parametri non cambia niente: una chiamata alla volta, nel thread principale.
- L'oggetto registrato cosi' deve essere `const`. Quello che cambia sta in variabili `shared`, in un canale o in un database: le regole sono quelle dei thread.
- `Unregister()` si puo' chiamare anche da un thread: e' il modo in cui un metodo ferma il server.
- `verify`: l'obbligo `pre of ipc.Register`.
- Nessuna compatibilita' da mantenere: i parametri nuovi sono in fondo e facoltativi, il p-code non cambia.

## Impact
- Spec: `ipc-module`, `contract-verifier`.
- Codice: `ipc.cpp`, `rete.cpp`/`rete.h` (svegliare chi aspetta la rete), `turni.cpp` (un thread che esegue una richiesta), `verify.cpp`, `nativi/ipc.cpl`. Nessuna modifica alla grammatica, nessun pcode nuovo.
- Fuori da qui: usare un `Proxy` da un thread (ne' dal lato del cliente, ne' dentro un metodo servito in un thread), un oggetto non `const` ceduto a ogni chiamata, i server su altre macchine, chiamate servite mentre il principale calcola.
