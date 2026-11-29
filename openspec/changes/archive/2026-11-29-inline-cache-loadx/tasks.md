# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copia del binario `interpreter`; nello scratchpad un micro-benchmark di accessi ripetuti (un'istanza fissa: `p.x := p.x+1` e `p.somma()` in un ciclo; un modulo importato letto e scritto in un ciclo) e misura (7 esecuzioni) insieme al benchmark a oggetti precedente (`ob.cpl`) e a `fib(32)`

## 2. Cache in LOADX/STOREX

- [x] 2.1 `cplobject.h`: dichiarazione anticipata di `contextObj` e `virtual contextObj* contestoPosizionale()` in `obj` (`nullptr`); `contextObj` restituisce `this`, `classObj` e `builtInContainer` `nullptr` (D2); `make` verde
- [x] 2.2 `pcodeLoadX`/`pcodeStoreX`: `mutable int cachePos`, `exec` con colpo via `slotDichiarato` (lettura dello slot / `storeSlot`) e mancato colpo per nome con aggiornamento della cache (D1, D3); `./runtest` verde
- [x] 2.3 Verificare a mano gli scenari della spec contro il binario di riferimento (moduli in una directory dello scratchpad: nome di modulo, builtin tramite modulo, metodo di classe, nome assente, assegnamento e promozione su un modulo, assegnamento rifiutato, stessa riga con classi diverse, istanze nuove, istanza e classe)

## 3. Test

- [x] 3.1 `test/qualified_cache.cpl` + `.out` (con un modulo di supporto in `test/`, compilato da `runtest` come gli altri): stessa riga con istanze di classi diverse alternate, istanze nuove in un ciclo, stessa riga con istanza e classe, modulo letto/scritto in un ciclo, promozione su un campo e su un nome di modulo, builtin tramite modulo; output identico al binario di riferimento
- [x] 3.2 Il caso rifiutato `p.x := "a"` aggiunto a `test/type_check_err.cpl` (compile-only) e verificato a mano: stesso messaggio del binario di riferimento

## 4. Verifica complessiva e documentazione

- [x] 4.1 `make && ./runtest` verde; `--gc` su `test/q2.pcd` e sul micro-benchmark senza oggetti persi rispetto al riferimento
- [x] 4.2 Micro-benchmark di accessi ripetuti, benchmark a oggetti e `fib(32)` contro il riferimento (7 esecuzioni ciascuno); riportare i numeri e decidere su `pcodejump[]` (Open Questions): se `LOADX`/`STOREX` nel percorso veloce danno un guadagno misurabile, aggiungerli e rimisurare
- [x] 4.3 `AGENTS.md`: la cache di `LOADX`/`STOREX` (verifica per nome nello slot, `contestoPosizionale()`, chi lo ridefinisce a `nullptr` e perche')

## Workflow follow-up

- Archiviare il change (con sync della nuova spec `qualified-access`) e poi committare.
