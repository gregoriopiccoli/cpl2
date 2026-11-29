# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copia del binario `interpreter` attuale; scrivere un micro-benchmark a oggetti nello scratchpad (ciclo che crea istanze di una classe con 3-4 campi e 2 metodi, legge e assegna campi e chiama metodi) e misurarne il tempo (7 esecuzioni) insieme a `fib(32)`

## 2. Layout della classe nelle istanze

- [x] 2.1 `contextObj`: `layoutProprio()`, `posizioneNelLayout(nome)`, `materializza(pos,tipo,valore)` e il controllo dei limiti di D3 in `posizioneDi`, `slotDichiarato`, `aggiungi`, `materializza`; `make` e `./runtest` verdi (nessun comportamento cambiato)
- [x] 2.2 `instanceObj`: costruttore con `prepara(c->layoutProprio())`, `loadDirect` e `storeDirect` per posizione (D2), `print` invariato (`printNomi` gia' salta gli slot non dichiarati); verificare a mano gli scenari della spec con `./interpreter` (stampa di `P`, stampa della classe derivata `D(A)`, due istanze con accessi in ordine diverso, valori indipendenti, metodo legato)

## 3. Test

- [x] 3.1 Aggiornare `test/istanza_print.out` all'ordine della classe e verificare con `./runtest`
- [x] 3.2 `test/istanza_layout.cpl` + `.out`: classe derivata con override (scenario di stampa della spec), due istanze con accessi in ordine diverso stampate, assegnamento su un'istanza che non tocca l'altra, metodo che legge e assegna campi, campo con tipo `float` assegnato con un int (promozione); confrontare l'output con il binario di riferimento salvo le righe di stampa delle istanze, controllate a mano
- [x] 3.3 Errori invariati, verificati a mano contro il binario di riferimento: lettura e assegnamento di un nome che non e' della classe (`name 'k' not found in istance of class ...`); `./runtest` verde

## 4. Verifica complessiva e documentazione

- [x] 4.1 `./interpreter --gc` su `test/q2.pcd` e sul micro-benchmark senza oggetti persi rispetto al riferimento
- [x] 4.2 Micro-benchmark a oggetti e `fib(32)` con il nuovo binario contro il riferimento (7 esecuzioni ciascuno); riportare i numeri
- [x] 4.3 `AGENTS.md` ("Wiring"): le istanze usano il layout della classe, materializzazione pigra per posizione, stampa in ordine di classe; togliere "Instances and modules still use their own layout"

## Workflow follow-up

- Archiviare il change (con sync della spec `interpreter-contexts`) e poi committare.
- Passo successivo: inline cache di `LOADX`/`STOREX` (`purelexical.cpl` 13.3).
