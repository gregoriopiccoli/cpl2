# Design

## Contesto

- Il compilatore ha la pila degli scope in `parserState` (`parser.c`): in fondo lo scope del
  modulo (`SCOPE_MODULO`, i nomi in ordine di testo), sopra lo scope di classe
  (`SCOPE_CLASSE`, che oggi **non registra nulla**: `scopeDichiara` esce subito) e, dentro un
  metodo, lo scope di funzione. Tutti gli accessi a un nome nudo passano da
  `emitAccessoNome` (`ref ::= ID`, `dottedid ::= ID`, test del `for`, `aexpr ::= ID ASSIGN
  expr`).
- Il p-code non va subito su file: si accumula nel buffer di `emit.c` e `parse()` lo scrive
  alla fine con `emit_flush()`. `emit_rotate(from,mid)` sposta un blocco in fondo.
- A runtime `pcodeClass` crea il `classObj` e lo mette in `interpreter.pending_class`,
  `pcodeInherit` registra le basi, il corpo dichiara i membri nella classe, `pcodeEndClass`
  chiama `expandBaseClasses()` (eredita i membri e controlla i conflitti, errori su stdout +
  `domain_error`) e `checkImplementClasses()`.
- Le classi stanno solo al livello del modulo: niente classi annidate, niente classi nei corpi.

## Obiettivi / Non obiettivi

**Obiettivi:**
- Tabella dei nomi bloccati per classe, controllata una volta alla creazione della classe.
- Nessun costo sugli accessi e sulle chiamate a runtime.
- P-code invariato per le classi che non usano nomi di modulo.

**Non obiettivi:**
- Rendere lessicale la lettura dei builtin nei metodi (17.3): oggi un metodo di `B` che gira
  su un'istanza di `D` con un membro `hello` trova ancora quel membro. Il blocco toglie
  l'ambiguità per i nomi di modulo, non per i builtin.
- Prenotazione esplicita (17.5), membri `local` di classe (17.2 c), metodo e riga del primo
  uso, controllo a compile time contro l'interfaccia della base.

## Decisioni

### D1. Raccolta nel compilatore: candidati nello scope di classe

`emitAccessoNome`, quando la pila è `[modulo, classe, funzione]` (un metodo) e il nome non è
nello scope della funzione, aggiunge il nome all'elenco dei **candidati** dello scope di classe
(senza ripetizioni, in ordine di primo uso). Lo scope di classe impara anche a registrare i
**membri** (`scopeDichiara` non esce più per `SCOPE_CLASSE`, ma gli accessi posizionali restano
esclusi perché `scopePosizione` continua a dare -1 per la classe). Le due liste sono separate:
uno scope di classe ha `nomi` (i membri) e `usati` (i candidati).

Alla chiusura della classe (azione di `classdecl`, prima di `emit(P_ENDCLASS)`) i candidati che
sono membri della classe si scartano (un membro può essere dichiarato dopo il metodo che lo
usa) e il resto, con la posizione nel buffer (`emit_pos()`), passa in un elenco di **classi in
sospeso** in `parserState`.

Alternativa scartata: filtrare subito con lo scope del modulo a fine classe. Perderebbe i nomi
dichiarati dopo la classe (una func di supporto scritta più in basso), che a runtime il metodo
legge dal modulo come gli altri.

### D2. Inserimento a fine sorgente con `emit_rotate`

Prima di `scopeLibera` (lo scope del modulo è ancora aperto e completo), `parse()` scorre le
classi in sospeso **dall'ultima alla prima**: tiene solo i candidati dichiarati nello scope del
modulo e, se ne resta qualcuno, emette `CLASSUSE nomi` in fondo al buffer e lo porta alla
posizione salvata con `emit_rotate(pos, lunghezzaPrima)` (il blocco `[pos, fine)` va dopo la
nuova riga). Procedendo all'indietro, l'inserimento non sposta le posizioni ancora da usare.
Una classe senza nomi non lascia traccia: p-code identico a oggi.

Alternativa scartata: emettere tutti i candidati e filtrare a runtime. A `ENDCLASS` il modulo
non ha ancora eseguito le dichiarazioni successive, quindi il runtime non saprebbe più del
compilatore; e il p-code cambierebbe per ogni classe che chiama un builtin.

### D3. Formato di `CLASSUSE`

`P_CLASSUSE` 122 (`MAX_PCODE` 122), operando stringa: i nomi separati da uno spazio. Solo nomi,
niente metodo o riga: il messaggio dice quale classe blocca il nome e perché, che è quanto
serve per correggere; metodo e riga si possono aggiungere più avanti allargando l'operando.
`pcodeClassUse` interna i nomi nel costruttore (una volta, al caricamento).

### D4. Tabella in `classObj` e controllo a `ENDCLASS`

`classObj` riceve `ankerl::unordered_dense::map<int,classObj*> bloccati` (nome internato ->
classe che lo blocca), tracciata in `trace`. `CLASSUSE` la riempie con `pending_class` come
classe; poiché precede `ENDCLASS`, a quel punto contiene solo i nomi propri.

In `pcodeEndClass`, dopo `expandBaseClasses()` (così il layout contiene membri propri ed
ereditati) e prima di `checkImplementClasses()`, un nuovo `classObj::checkNomiBloccati()`:
1. ricorda quali nomi sono propri (bloccati da `this`);
2. unisce le tabelle delle basi, transitivamente già complete perché ogni base ha fatto lo
   stesso alla propria creazione (`emplace`: vince il primo, quindi i nomi propri e poi le basi
   nell'ordine di dichiarazione);
3. per ogni nome bloccato con `posizioneDi(nome)>=0` (membro proprio o ereditato): se lo blocca
   un antenato, errore `name '<n>' is blocked by class <antenato> (module name used in its
   methods)`; se lo blocca la classe stessa, il membro è per forza ereditato (il compilatore ha
   scartato i membri propri), errore `name '<n>' is a module name used in its methods and a
   member of base class <origine>`, con l'origine presa come in `expandBaseClasses` (`origini`
   per gli attributi, `getCtx()` per i metodi).

Se un nome è bloccato sia dalla classe sia da un antenato vince la classe (inserita per prima):
il messaggio cambia ma l'errore resta, ed è il caso in cui la classe stessa usa il nome.

Alternativa scartata: controllare dentro `expandBaseClasses()`. È già lunga e si occupa di
conflitti fra membri; il blocco è una regola separata, con un messaggio suo.

### D5. Compatibilità

Un `.pcd` senza `CLASSUSE` crea classi con tabella vuota: nessun blocco proprio. Una classe
nuova che deriva da una classe di un `.pcd` vecchio eredita una tabella vuota. Un `.pcd` nuovo
su un interprete vecchio si ferma su `not impl!` solo se contiene `CLASSUSE`.

## Rischi / Compromessi

- [Un programma che oggi gira viene rifiutato] → È lo scopo: era una cattura. I test esistenti
  si fanno girare tutti; se uno cade, lo si guarda caso per caso prima di toccare la regola.
- [Un nome usato nel metodo prima della sua `var` locale e dichiarato anche dal modulo viene
  bloccato] → Corretto: in quel punto il metodo legge davvero il nome di modulo.
- [Il nome della classe stessa usato nei suoi metodi (`B()`) è bloccato] → Coerente con la
  regola: è un nome di modulo; una derivata non può avere un membro `B`.
- [I builtin restano catturabili da un membro della derivata] → Fuori obiettivo (17.3 chiede la
  lettura lessicale dei builtin, cioè accessi classificati nei metodi): annotato in `AGENTS.md`.
- [`emit_rotate` copia il resto del buffer a ogni classe] → Costo O(classi × dimensione) a
  compile time, trascurabile per i sorgenti attuali.
