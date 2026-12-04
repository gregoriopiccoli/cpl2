# Design

## Context

Il check di tipo esiste gia' e gira a ogni esecuzione, sempre: la change `type-checking` lo
ha messo in `contextObj::checkTipo()` (`interpreter.cpp`), chiamata da `add(intern,type,value)`
(`VAR_STORE` e legatura dei parametri) e da `store()` (`STORE` e `STOREX`); il rifiuto stampa
il messaggio su stdout (`nome: il valore X non e' compatibile con il tipo T`) e lancia
`domain_error`, che nessuno riprende: esce dal `run()` e disfa il processo. `tipoCompatibile()`
in fondo al file e' l'unica regola, e ci arrivano tutti i rami per lo stesso unico varco.

La command line dell'interprete e' una tabella: `cliOpzione tabOpzioni[N_OPT]` (4 voci:
`bench`, `help`, `test`, `gc`) letta da `cliScansiona()` (`cli.c`, inclusa da due unita' di
compilazione). Ogni riga punta una variabile statica fuori da `main()`, azzerata in
`main()` prima della scansione; l'uso e' generato dalla stessa tabella come D8. Il flag
nuovo non chiede niente a `cli.c` (shape `CLI_OPZIONE` gia' gestita) ne' alla grammatica.

Vedi `proposal.md` per la motivazione e le spec delta per il contratto.

## Goals / Non-Goals

**Goals:**

- Un solo interruttore globale in `interpreter.cpp`, letto dall'unico varco del check;
  tutte le forme delle grafie arrivano gratis dalla scansione di `cli.c`.
- Modifica minima: una variabile, una riga di tabella, un reset in `main()`, una guardia
  in `checkTipo()`. Nessuna classe p-code, nessun p-code nuovo, nessuna rigenerazione
  da grammatica.
- Il comportamento col flag acceso e' byte per byte quello di oggi (stesso messaggio,
  stessa interruzione): la verifica manuale dei rifiuti resta fatta come in
  `test/type_check.cpl`, aggiungendo `-c` alla riga.

**Non-Goals:**

- Nessun check statico nel compilatore, nessuna novita' nel formato `.pcd`.
- Nessun messaggio nuovo, nessun codice di uscita dedicato al rifiuto: con l'opzione,
  il rifiuto continua a stampare su stdout e a lanciare `domain_error` senza catch.
- Nessun modo di spegnere il check una volta acceso tramite opzione (niente
  `--no-typecheck`). La sola eccezione arriva dalla change successiva `builtin-functions`:
  il suo built-in `typecheck(false)` spegne il flag da sorgente, restituendo il valore
  precedente, e si appoggia a `tipocheckOpzione` introdotto qui.
- Le opzioni con valore restano fuori: `cli.c` le segnala gia' come errore per una
  `CLI_OPZIONE` (`-c=on` -> "non accetta un valore").
- Niente cambiamenti nella deduzione del percorso, nella modalita' bench quando `-c` manca,
  ne' nel GC: il ramo `-b` chiama le stesse funzioni.

## Decisions

1. **Un flag globale, non un parametro di contesto.** `static int tipocheckOpzione=0;`
   a fianco di `benchOpzione`/`helpOpzione`/`testOpzione`/`gcOpzione`, azzerato in
   `main()` prima della scansione. `checkTipo()` e' un metodo `const` di `contextObj`,
   nel mezzo della gerarchia dei container: passargli il flag per puntatore o per campo
   obbligherebbe a toccare `add()`, `store()`, i container dei moduli e le firme —
   alternativa rifiutata perche' il check ha un solo varco (`checkTipo()`), la variabile
   statica e' lo schema gia' usato per le altre opzioni e `cli.c` non alloca nulla.
   Nome `tipocheckOpzione`, aggregato a "Opzione" come la famiglia; la descrizione nella
   tabella resta in italiano, di fila con le altre.

2. **La guardia dentro `checkTipo()`, non nei chiamanti.**
   `void checkTipo(...) const { if (!tipocheckOpzione) return; if (!tipoCompatibile(...))
   {...} }` — un solo punto aggiunto, copre `STORE`, `STOREX`, `VAR_STORE`, la legatura
   dei parametri e ogni chiamante futuro che passera' dallo stesso varco, senza toccare i
   chiamanti che continuano a portare il tipo in stack per scopi non di controllo.
   Alternativa: filtrare nei chiamanti — rifiutata: ripeterebbe le stesse guardie in piu'
   punti e basterebbe una dimenticanza (i moduli passano per container propri).

3. **`N_OPT` passa da 4 a 5, riga in coda alla tabella.**
   `{"typecheck",'c',NULL,"accende il check di tipo nelle assegnazioni",CLI_OPZIONE,&tipocheckOpzione}`
   dopo `{"gc",'g',...}`. La posizione in tabella decide solo l'ordine dell'uso generato:
   arrivare in coda e' la cosa meno invasiva e lascia lo storico leggibile in ordine di
   aggiunta. Nota: `main()` usa `N_OPT` come capienza di `percorsi[]`, che puo' solo
   crescere — non e' un problema.
   
4. **Default spento.** Senza flag il runtime assegna senza controllare: e' il senso
   letterale della richiesta ("abilitato dall'opzione") e il pezzo che rende il flag utile;
   viene col costo di un cambio di comportamento per i programmi che stavano sul rifiuto —
   accettabile perche' l'unico uso documentato del rifiuto e' la verifica manuale
   descritta nei commenti di `test/type_check.cpl`, che da oggi si fa con `-c`.

5. **La prova automatica della modalita' spenta sfrutta `runtest`.** `type_check.cpl` e
   stato scritto sotto il check sempre acceso, ma tutte le sue assegnazioni sono compatibili e
   passano anche senza check, quindi il suo `.out` resta valido. Un fixture nuovo
   (`test/typecheck_spento.cpl` + `.out`: assegna una stringa a una variabile `int` e poi
   stampa un marcatore) passa il run di `runtest` solo se il check e' davvero spento di
   default: cosi' la guardia spenta resta coperta dal parco test che gira senza opzioni.
   Per la modalita' accesa `runtest` non passa opzioni (nessun meccanismo per fixture):
   resta manuale, con `-c`, come i rifiuti di oggi.

6. **Nessuna entrata in `pcodejump[]` e nessun tocco ai pcodes.** Il check decide in
   `checkTipo()`, fuori dal dispatch: il fast path del computed goto e il ramo virtuale
   restano esattamente com'erano, e col flag spento il costo e' un solo confronto su un
   `int` per assegnazione, invece della chiamata a `tipoCompatibile()`.

7. **Documenti: AGENTS.md e todo.md nella stessa change.** Il progetto tiene la
   sezione "Running a program" di AGENTS.md coerente con le opzioni a ogni change
   (`interpreter-cli`, `interpreter-bench-flag`); tocca farlo pure qui: la riga
   "each with two spellings" cita sole bench e help, e `todo.md` FATTO 11 descrive un
   check che gira sempre — entrambe vanno aggiornate, compresa la nota che il collaudo
   manuale dei rami di rifiuto richiede da oggi `-c`.

## Risks / Trade-offs

- [Programmi che contavano sul rifiuto ora proseguono senza flag] → Illustrato e
  documentato nelle spec (`type-checking`); chi vuole il rifiuto tornera' ad averlo
  aggiungendo `-c` alla riga: nessun fixture `.out` di `test/` dipende dal rifiuto
  (controllato: tutti partono da assegnazioni compatibili), quindi il parco test non
  si regredisce.
- [Test automatico solo della modalita' spenta] → `runtest` non ha parametri per fixture e
  non si estende qui (perimetro di `test-suite`); la modalita' accesa si collauda a mano
  con `-c`, col discorso del punto 5, e il costo e' limitato perche' le assegnazioni da
  rifiutare sono gia' scritte nei commenti di `test/type_check.cpl`.
- [Un flag globale vale per tutto il processo, import compreso: ogni modulo caricato
  gira con lo stesso interruttore] → Lettura semplice e non sorprende: se un sorgente
  vuole il check dei moduli che importa, lo lancia con `-c` e basta; una per-modulo non
  e' di oggi.
- [Il costo del test su `int` resta anche col flag acceso, dove si somma al check] →
  trascurabile rispetto al costo del check e alle epoche di nanobench: l'utente accende
  `-c` solo quando gli serve il collaudo, quindi il costo paga solo chi ha chiesto il
  controllo.

## Migration Plan

Un'interruzione di comportamento (default del rifiuto), non di formato ne' di API: basta
ricompilare e, se un collaudo manuale voleva i rifiuti, aggiungere `-c` alla riga. Nessuna
migrazione del `.pcd`; il parco test di `test/` passa come sopra. Nessun tocco alla
grammatica e ai pcodes, quindi `cpl2.c`/`cpl2.h` restano come sono.

## Open Questions

(nessuno)
