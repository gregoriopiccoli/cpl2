# Design: float, tipi e valori degli attributi in verify

## Context

Vedi proposal.md - Why. Lo stato di `verify.cpp` su cui si appoggia la change:

- un valore (`Val`) ha `tag`/`i`/`b`, il genere in `di` (`#float`, `#str`, una classe...) con
  `esatta`, e un'identità `id` (un nome SMT `Int` dichiarato solo quando serve, `idTermine`);
- `Stato::stato` è una **versione** dello stato degli oggetti: `effetti()`, `havoc()` e le unioni di
  versioni diverse ne creano una nuova senza legami; `scritturaContenitore` ne crea una nuova e
  ricollega con fatti sul cammino la lunghezza del contenitore scritto e i letterali;
- la lunghezza di un contenitore è `(lun id stato)`, esatta (ogni valore possibile) nella versione
  d'ingresso dell'unità (`statoIngresso`) per un ingresso;
- `aritmetica()` modella solo gli interi: un operando opaco dà un `operand` con `cattivo` parziale e
  un risultato opaco;
- `leggiClassi` legge i membri di ogni classe (`VAR`/`VAR_STORE`, metodi...) in `classiLette`;
  `tabellaClasse` calcola la tabella con l'ereditarietà (`origine` di ogni membro);
- il rapporto prova un obbligo senza leggi e poi con le leggi (`chiedi(..., conLeggi)`).

## Goals / Non-Goals

**Goals:** i tre livelli della proposta, senza perdere la garanzia di `proved` (con `--typecheck`) e
con l'unica eccezione segnalata (`proved assuming attributes`).

**Non-Goals:** i valori dei `float` (solo il genere), contenitori dentro gli attributi, classi
generiche e di altri moduli, invarianti come ipotesi, scritture attraverso `@x`, `Clone`/`Retrieve`
(sono chiamate: effetti).

## Decisions

### D1. Aritmetica per genere (A)

In `aritmetica()` e nei confronti, prima del ramo opaco: se ogni operando è un int (tag 1) o un valore
non opaco di genere `#float`/`#str`/`#date`/`#datetime`/`#clocktime` noto dal `di` (con `esatta` o da
una dichiarazione), si applica una tabella che ripete le regole dell'interprete (`basetypes.cpp`, i
`check_*`): `float`/`int` misti in `+ - * /` e confronti → `#float` o bool nuovo; `div`/`mod` con
`float` → errore certo; `str + str` → `#str`; confronti `str`/`str`, `date`/`datetime`,
`clocktime`/`clocktime` → bool nuovo; il resto → errore certo. L'obbligo `operand` diventa `tag ≠ 0`
degli operandi (nil resta possibile per i tipi senza `!`), `overflow` e `division by zero` non si
generano con un `float`. Un commento `verify ripete queste regole` va nei `check_*` dell'interprete.

### D2. Il tipo degli attributi (B)

`leggiClassi` registra per ogni attributo il p-code del tipo (i pcode di tipo prima del primo `VAR`
della lista, come già `tipoRis` per i metodi), se ha un valore iniziale (un `STORE x` nell'intervallo
`campi.init`), se quell'inizializzatore esegue codice (`CALL`, `LOADX`, `SLICE`... nell'intervallo),
`GUARD`, e per la classe se ha `CLASS_INVARIANT`. Il tipo si valuta una volta con `valutaTipi` (il
codice dei parametri) in un `TipoD`. `tabellaClasse` porta queste informazioni con l'`origine`.

Un attributo di tipo `T_UNK` (`with`, classi di altri moduli...) resta come oggi (opaco).

### D3. I valori come funzioni dell'identità e della versione (C)

Per ogni attributo `<origine>.<x>` tre funzioni non interpretate `(atK_t Int Int) Int`,
`(atK_i Int Int) Int`, `(atK_b Int Int) Bool` (identità, versione), dichiarate al primo uso con
`Ctx::dichiara`. Leggere `o.x` nella versione `s` dà il valore `(atK_t id s)`, ... con l'assioma del
tipo dichiarato (`vincolo`, `nelRange`), **non** approssimato se `s` è la versione d'ingresso e `o` è un
ingresso e la classe non ha invarianti (D7), approssimato altrimenti.

Alternativa scartata: tenere gli attributi come `Var` nello stato per (oggetto, nome) come le variabili
locali: non regge l'aliasing (due nomi per lo stesso oggetto) e ogni unione dovrebbe confrontare mappe
di oggetti.

### D4. La catena delle versioni

Una tabella `versioni[s]` dice come è nata la versione `s`:

- **scrittura di attributo** `(madre, K, idTermine(o), v)`;
- **scrittura di contenitore** `(madre)` (`scritturaContenitore`, `COMPR_APPEND`): trasparente per gli
  attributi;
- **nessuna** (ingresso, `effetti()`, `havoc()`, unione di versioni diverse): base.

La lettura dell'attributo `K` dell'oggetto con identità `p` nella versione `s` risale la catena:
una scrittura di un altro attributo o di un contenitore → la lettura nella madre; una scrittura
`(madre, K, o, v)` → `ite(p = o, v, lettura nella madre)` (componente per componente); una base →
l'applicazione delle funzioni `atK`. Nessun quantificatore: la catena si espande alla lettura.
Simmetricamente `lunghezza()` e `haChiave()` risalgono le versioni nate da una scrittura di attributo
(un attributo scritto non cambia lunghezze né chiavi). Le applicazioni delle func pure cambiano a ogni
versione, come oggi (una pura può leggere gli attributi).

### D5. Quali scritture sono precise

`STOREX x` (e `STORE x` nudo in un metodo, D8) crea una versione "scrittura di attributo" quando:
il ricevente è il `this` dell'unità di un metodo della classe (l'interprete non controlla gli
invarianti su una scrittura dell'istanza stessa), oppure è un'istanza esatta di una classe del modulo
senza invarianti in tutta la gerarchia; e l'attributo non ha `GUARD`. Altrimenti: la stessa versione
seguita da `effetti()` (decisione del proprietario, 2026-12-21: una derivata, anche di un altro modulo,
può avere un invariante il cui controllo esegue codice, e una pura oggi può ancora modificare oggetti).
L'obbligo `type of x` sulla scrittura usa il tipo dichiarato (D2).

### D6. Gli oggetti nuovi

`C()` con `classeSemplice` (già esistente: niente `Init` né inizializzatori nella gerarchia) dà un'
identità nuova `idN` con i fatti `idN ≠ id` per ogni identità dei valori nello stato (variabili, pila,
ricevente dei valori metodo, valori di attributi già letti: tutto ciò che esisteva prima) e una versione
"creazione" `(madre, idN)` in cui ogni attributo di `idN` è `nil` (nella catena: `ite(p = idN, nil,
lettura nella madre)`). Un oggetto ottenuto dopo (da una chiamata, da un attributo) può essere lui.

### D7. Gli attributi come ingressi

Un attributo letto nella versione base d'ingresso (`statoIngresso`, base: nessuna scrittura prima) di un
ingresso (un valore in `ingressi`: parametro, `this`, variabile del modulo letta) si aggiunge agli
ingressi con il nome `<ingresso>.<x>` (`this.x` in un metodo), così il controesempio lo stampa. È esatto
(un obbligo può essere `refuted`) se la classe del ricevente (`di`) e le sue basi non hanno invarianti:
con un invariante non ogni combinazione di valori è raggiungibile. Una derivata di un altro modulo può
avere invarianti, ma limita solo le sue istanze: un'istanza della classe del ricevente con quei valori
esiste. Due ingressi possono essere lo stesso oggetto (anche di classi diverse: un'altra classe può
derivare da entrambe), e il risolutore è libero di sceglierlo: è un'esecuzione possibile.

### D8. I nomi nudi nei metodi

In un'unità di metodo di una classe non generica del modulo, `LOAD x`/`STORE x` di un nome che non è
dichiarato dall'unità (parametri, `var`, `old.`) e che nella tabella della classe è un attributo (non un
metodo, non un tipo) è `this.x`. È quello che fa `methVars` dell'interprete (locali, poi membri
dell'istanza, poi modulo). Gli inizializzatori (`campi.init`) e le condizioni nascoste (`with.<k>`,
`invariant.<k>`) sono metodi come gli altri.

### D9. "Non nil" come fatto o come ipotesi

Un attributo `T!` (il `TipoD` esclude nil) con valore iniziale:
- dentro le unità `campi.init` della classe e delle sue derivate: nessuna informazione (può essere ancora
  nil);
- letto da un'istanza **esatta** di una classe del modulo con tabella certa e nessun inizializzatore che
  esegue codice nella gerarchia: `tag ≠ 0` è un **assioma**;
- altrimenti: `tag ≠ 0` va in un nuovo insieme `Ctx::ipotesiAttributi` (come `Ctx::leggi`), usato solo
  dalle query con le ipotesi.

### D10. Il rapporto

`chiedi` prende quali ipotesi aggiungere (leggi, attributi). Un obbligo non dimostrato senza ipotesi si
riprova: con gli attributi (se l'unità ne ha) → `proved assuming attributes`; con le leggi (se ne ha) →
`proved assuming laws`; con entrambe (se le ha entrambe) → `proved assuming laws and attributes`. Il
controesempio di un obbligo che resta non dimostrato viene dall'ultima query fatta. Il riepilogo:
`verify: <p> proved (<l> assuming laws, <a> assuming attributes), ...` con le sole parti non nulle (un
obbligo con entrambe conta in tutte e due). `verify_test.sh` nasconde senza `--all` ogni riga `proved
assuming ...` e accetta il nuovo riepilogo nella regola del codice d'uscita.

## Risks / Trade-offs

- [Molti `.ver` cambiano] → confronto vecchio/nuovo su tutte le fixture; ogni differenza spiegata;
  nessun `proved` diventa `not proved`/`refuted` senza un motivo (un attributo prima opaco può dare un
  obbligo nuovo, come `type of`); ogni nuovo `refuted` con ingressi eseguito in `controesempi.cpl`.
- [La catena delle versioni cresce in un'unità lunga] → la profondità è il numero di scritture dopo
  l'ultima base; `effetti()` la tronca. Se serve, un limite (oltre N scritture: base nuova, approssimato).
- [Una regola di D1 diversa dall'interprete] → la fixture `aritmetica_generi.cpl` esegue ogni
  combinazione con l'interprete (`controesempi.cpl` per gli errori certi).
- [L'ipotesi di D9 è falsa in un programma vero] → è segnalata nell'esito e nel manuale con il caso che
  esclude; `proved` senza ipotesi resta sempre corretto.
- [Un controesempio con due ingressi che sono lo stesso oggetto] → è possibile davvero (aliasing, o una
  classe di un altro modulo che deriva da entrambe le classi), quindi non si aggiungono fatti di
  distinzione fra ingressi. Gli oggetti si stampano `<other value>`, quindi nel controesempio
  l'aliasing si riconosce solo dagli attributi (`a.n` e `b.n` uguali dopo una scrittura): il manuale
  lo spiega.
