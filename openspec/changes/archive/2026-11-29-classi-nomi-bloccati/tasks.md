# Tasks

## 1. P-code

- [x] 1.1 `pcodes.h`: `P_CLASSUSE 122`, `MAX_PCODE 122`; `pcodes.c`: `pcodetxt[P_CLASSUSE]="CLASSUSE"`; `touch asm.c && make` verde

## 2. Compilatore

- [x] 2.1 Lo scope di classe registra i membri (`scopeDichiara` non esce più per `SCOPE_CLASSE`, `scopePosizione` resta -1) e ha una lista `usati`; `emitAccessoNome` vi aggiunge (senza ripetizioni) i nomi non locali usati con la pila `[modulo, classe, funzione]`; liberazione in `scopeChiudi`; verificare con `./asm` che gli accessi emessi da `test/` restino identici (stesso p-code per i sorgenti senza classi)
- [x] 2.2 Azione di `classdecl`: scarta i candidati che sono membri, salva posizione e nomi tra le classi in sospeso di `parserState` (D1); `parse()` prima di `scopeLibera` filtra con lo scope del modulo e inserisce `CLASSUSE` dall'ultima classe alla prima con `emit_rotate` (D2); rigenerare `cpl2.c`/`cpl2.h` se tocca la grammatica; verificare con `./asm` su un sorgente con due classi, nomi dichiarati prima e dopo la classe, parametri, `var` del metodo, membri dichiarati dopo il metodo, un builtin e un simbolo di `import`: `CLASSUSE` solo dove serve, nomi giusti e nell'ordine del primo uso, subito prima di `ENDCLASS`

## 3. Interprete

- [x] 3.1 `pcodeClassUse` (nomi internati nel costruttore) e `case P_CLASSUSE` in `makePCode()`; tabella `bloccati` in `classObj` tracciata in `trace`; `CLASSUSE` la riempie per `pending_class`; `make` verde
- [x] 3.2 `classObj::checkNomiBloccati()` chiamato da `pcodeEndClass` dopo `expandBaseClasses()` (D4): unione delle tabelle delle basi, i due messaggi d'errore su stdout + `domain_error`; verificare a mano i casi d'errore della spec (riuso di un nome bloccato come attributo e come metodo, antenato indiretto, ereditarietà multipla in entrambe le forme, membro della base usato come nome di modulo dalla derivata)

## 4. Test

- [x] 4.1 `test/nomi_bloccati.cpl` + `.out`: gerarchia senza conflitti (base che usa una var di modulo, una func dichiarata dopo la classe, un assegnamento a variabile di modulo; derivata con altri membri), derivata che ridefinisce un builtin usato dalla base, accesso al nome di modulo dopo un assegnamento (riferimento, non copia); output atteso verificato a mano
- [x] 4.2 `test/nomi_bloccati_err.cpl` (solo compilazione) con i casi d'errore commentati e il p-code atteso di una classe con `CLASSUSE` nel commento; verifica a mano dei messaggi come in 3.2
- [x] 4.3 Un `.pcd` compilato prima della modifica con una cattura (derivata che riusa il nome) gira ancora senza errori con il nuovo interprete

## 5. Verifica complessiva e documentazione

- [x] 5.1 `make && ./runtest` verde (se un test esistente cade per un conflitto, fermarsi e riportarlo)
- [x] 5.2 `AGENTS.md`: Wiring (scope di classe, classi in sospeso e inserimento di `CLASSUSE`, tabella `bloccati` e controllo a `ENDCLASS`, builtin ancora catturabili), conteggio dei p-code definiti/implementati

## Workflow follow-up

- Archiviare il change (sync della nuova spec `class-blocked-names`) e poi committare.
- Possibili passi successivi: prenotazione esplicita (17.5), membri `local` di classe, metodo e riga del primo uso nel messaggio.
