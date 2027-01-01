# Una sintassi per l'architettura (proposta, in prova)

La guida completa, con tutti gli esempi, è `docs/Guida architetture.md`. Qui ci sono i file e le note di lavoro. Per i soli concetti c'è `docs/Guida concetti.md`, con l'esempio in `studio/`. Per eseguire tutti i controlli: `controlla.sh`, e `docs/Guida controlli.md`.

Mette in ordine i tentativi di `t.cpl` e `architetture.cpl`. Non è cpl2: è una lingua accanto, con le stesse abitudini.

| file | che cos'è |
|---|---|
| `gestionale.arch` | l'architettura di `t.cpl`, riscritta tutta con questa sintassi |
| `leggi.cpl` (con `lettore.cpl`) | la legge, controlla quello che si può controllare senza il codice, e mostra che cosa ne segue per un'occorrenza |
| `design.arch`, `design/` | Singleton, Decorator, Observer, Abstract Factory, MVC e MVP nella stessa sintassi, con il codice cpl2, giusto e sbagliato |
| `schema.cpl` | confronta le occorrenze con le tabelle vere di un database SQLite (guida, 9.3). `schema_prova.cpl` crea un database di esempio |
| `verifica.cpl` (con `fatti.cpl` e `modifiche.cpl`) | controlla le `rule` sul codice compilato, che legge con `cpl2-asm` |

```sh
./cpl2 -c --jit docs/architettura/leggi docs/architettura/gestionale.arch Articoli
./cpl2 -c --jit docs/architettura/design/prova                                        # il codice, e le sue crepe
./cpl2 -c --jit docs/architettura/design/prova_ascolto                                # observer: event e lista
./cpl2 -c --jit docs/architettura/design/prova_famiglie                               # abstract factory
./cpl2 -c --jit docs/architettura/design/prova_mvc                                    # mvc: piu' view, gerarchie parallele
./cpl2 -c --jit docs/architettura/design/prova_mvp                                    # mvp: una finestra vera e una finta
./cpl2 -c --jit docs/architettura/verifica docs/architettura/design.arch docs/architettura/design [tutti]
```

## L'idea

**La stessa riga chiede e risponde.** Nel pattern `role BO class {Name}BO` chiede una classe; nell'occorrenza `role BO class ClientBO`
risponde. Nel pattern `field key` chiede una chiave; nell'occorrenza `field key := codice` risponde. Chi sa leggere un pattern sa già
scrivere un'occorrenza.

**Le parole del gestionale non sono parole della lingua.** Master, Detail, Weak, transazione, chiave, gruppo le definisce l'architettura.
La lingua ne ha dieci, più quelle prese da cpl2. Un'altra azienda, o un altro genere di programmi, definisce le sue.

## Le dieci parole

Quattro contenitori, chiusi da `end`:

| | |
|---|---|
| `architecture Gestionale` | contiene pattern e concetti |
| `pattern Master(Entity)` | una forma: chi partecipa e che regole ci sono. Le basi fra parentesi, come le classi; `pattern [Entity owner] Weak` ha un parametro, come i generici |
| `concept "progressivo fiscale" (field numero, ...) for MasterDetail` | un significato che attraversa i ruoli. `for` dice a che cosa si applica: un pattern, `field`, `operation` |
| `occurrence Taglie of Detail, Weak[Articoli]` | un caso vero. Più pattern insieme, separati da virgole. `occurrence CasiDUso(DocumentiDiItem) of ...` deriva da un'altra: una famiglia di classi che ne specializza una, e i ruoli non riscritti restano quelli |

Sei istruzioni, che stanno dentro:

| | nel pattern | nel concetto | nell'occorrenza |
|---|---|---|---|
| `role` | chi serve, e come si chiama di solito | che cosa tocca a quel ruolo | chi è, se il nome non è il solito |
| `field` | che campi servono | di che parti è fatto | quali sono, e che concetti portano |
| `operation` | che cosa si può fare, e che cosa modifica | | |
| `rule` | che cosa il codice non può fare | lo stesso | |
| `law` | che cosa vale sui dati | lo stesso | |
| `term` | | le altre parole per dirlo: sinonimi, un ruolo, un'altra lingua | |

`rule` si controlla leggendo il programma, `law` guardando i dati o con delle prove.

Prima di tutto il resto possono esserci `import design` e `from design import MVC`, con le regole di cpl2 (guida, 3.5).

## Preso da cpl2

| | |
|---|---|
| `Master(Entity)`, `<EntityBO>`, `Weak[Articoli]` | basi, interfacce, argomenti di un generico |
| `:=` | il valore di un campo chiesto dal pattern |
| `modifies DB.Rows` | che cosa cambia un'operazione |
| `observer owner.Cancella` | parte insieme all'operazione di un altro, che non lo sa |
| `not role UI : "motivo"` | qui non serve, e perché (come `not liskov : "motivo"`) |
| `: "testo"` | il messaggio, come in `pre` e `assert` |
| `all`, `exists`, `implies`, `old` | dentro le `law` |

Di nuovo ci sono solo due cose: `{Name}` e `{NAME}`, il nome dell'occorrenza dentro un altro nome, e il **testo libero** di un concetto, che
va dall'intestazione alla prima riga vuota (o a `end`). Se la riga vuota manca, il lettore se ne accorge.

## Dove sono finite le parole di prima

| era | adesso |
|---|---|
| `strength weak of Articoli` | un pattern qualunque: `Weak[Articoli]`. Strong è chi non ce l'ha |
| `unit` | il parametro dell'operazione e `modifies`: `Salva(group) modifies DB` sono tutte le righe del gruppo |
| `atomic` | il concetto `"transaction"`, applicato alle operazioni di Entity |
| `includes` | `observer owner.Cancella` |
| `key (articolo) taglia` | `field group := articolo` e `field line := taglia` |
| `in DB ...` | `role DB "..."`: la stessa parola del pattern |
| `role DB is ... end` | `role DB.Headers`, `role DB.Rows` |
| `one`, `some` | un ruolo è uno; `some` se possono essere tanti (tolto, e tornato con Decorator); `one class for each Item`, uno per ogni classe di un altro ruolo |
| `plays`, `family`, `layer`, `meet`, `usually`, `may`, `fact` | non ci sono. Vedi sotto |

## Che cosa controlla il lettore

- nomi che non esistono: pattern, concetti, ruoli (anche dentro le `rule`), il padre di un weak
- un campo chiesto da un pattern e non dato (`Taglie: manca line`)
- un concetto sulla cosa sbagliata (`"progressivo fiscale" e' per MasterDetail, ma DatiSanitari e' Master, Weak[Pazienti]`) o con i campi sbagliati
- un weak la cui chiave non ha lo spazio per quella del padre
- una casella vuota: un concetto che non dice niente di un ruolo (`"sensibile" / controller: nessuno ha detto che cosa fare`). Questa l'ha
  trovata davvero, in `gestionale.arch`

E fa vedere quello che segue da poche righe: per `Articoli`, due righe più l'intestazione e `end`, i nomi delle quattro parti, le
operazioni, i concetti, e che cancellarlo cancella taglie e codici a barre.

**`leggi` non controlla** se `rule` e `law` sono vere (delle `rule` guarda che i ruoli nominati esistano, e segnala i verbi che nessuno controlla), né se le classi e le tabelle nominate esistono. Per tabelle e classi c'è una prova in
`docs/concetti/occorrenze.cpl`; per una parte delle `rule` c'è `verifica.cpl` (sotto).

## I design pattern: Singleton, Decorator, Observer, Abstract Factory

La sintassi li regge senza parole nuove, tranne `some`, che avevo tolto: di decorazioni ce ne sono tante. E mostra una cosa che nei
libri si confonde: **l'idea e la sua realizzazione sono due pattern**, uno derivato dall'altro.

```
pattern Decorator                          -- l'idea, uguale in ogni linguaggio
  role Component   class
  role Concrete    some class
  role Decorator   some class
  rule Decorator implements Component
  rule Decorator not knows Concrete : "usa i metodi di Component, non sa quale classe c'e' dentro"
end
pattern DelegateDecorator(Decorator)       -- in cpl2
  rule Decorator delegates Component : "a mano, un metodo aggiunto domani resta fuori"
end
```

Per Java ci sarebbe un altro pattern derivato, con altre regole. Quanto è lungo il pattern derivato dice quanto lavoro il linguaggio lascia a
chi programma.

**Singleton** in cpl2 ha due realizzazioni:

| | modulo | oggetto |
|---|---|---|
| ce n'è uno solo | sempre: un modulo si carica una volta | va difeso: `Init` che rifiuta, `Clone` che rende se stesso, variabile `local` |
| le regole | una: le variabili sono `local` | due |
| si passa a chi vuole un'interfaccia | no | sì |
| le crepe | nessuna trovata | riletto con `Retrieve` **è un altro**: non passa da `Init` |

**Decorator** in cpl2 è `delegate`: si scrive solo quello che cambia. Resta una crepa che nessuna regola qui vede. `Testo.Disegna` chiama
`Riga`; decorando `Riga` in maiuscolo, `Riga` dà `CIAO` ma `Disegna` dà ancora `ciao`, perché chi sta dentro non sa di essere decorato.
È un limite dell'idea, non di cpl2.

**Observer** in cpl2 è `event`, e la variabile fa da collegamento. Gli stessi casi, con la lista a mano dei libri:

| | `event` | lista |
|---|---|---|
| il primo si toglie mentre è avvisato | gli altri ricevono tutto | il secondo salta un avviso |
| collegato due volte | un avviso | due avvisi |
| si avvisa prima di aver finito | il `pre` lo ferma | chi ascolta vede il saldo vecchio |

Restano due crepe: chi avvisa tiene in vita chi ascolta, e un ascoltatore che sbaglia fa fallire l'operazione quando i dati in memoria sono già
cambiati. Le regole chiedono che l'evento abbia `modifies` e `pre`; che gli ascoltatori rispettino `modifies` lo dimostra `cpl2-verify`.

**Abstract Factory** ha due pattern: il kit (`AbstractFactory`: la fabbrica, i prodotti, chi li usa) e `[AbstractFactory kit] Family`, con
un'occorrenza per famiglia. In cpl2 le fabbriche spariscono: ne basta una generica, e una famiglia è una riga,
`type controlli.Famiglia[BottoneWeb, CasellaWeb] Web`. Una famiglia mescolata, `Famiglia[testo.BottoneTesto, web.CasellaWeb]`, gira senza
errori: i tipi e i contratti non la vedono, `rule only Maker knows Made` sì (con `tutti`, che legge ogni modulo della cartella: chi sbaglia di
solito non è nominato nell'architettura).

**MVC** ha tre pattern, uno derivato dall'altro (`MVC`, `DocumentMVC`, `DocumentOfItemsMVC`), e ha portato la parola `follows`.

**MVP** (`MVP`, e `EventMVP` con gli eventi di cpl2) è per le schede: la View è passiva e non conosce i dati. Il confronto con MVC è nella guida, al 13.5.

## Gerarchie parallele: `follows`

Un documento di item è un documento, e va bene ovunque ne serva uno. La sua view no: `VistaDiItem` vuole un `DocumentoDiItem`, quindi non può stare al posto
di una `Vista` qualunque. È il caso in cui una classe deve essere `not liskov`, e il suo attributo un `redef`. Il linguaggio lo permette ma non sa perché;
l'architettura lo dice:

```
rule View follows Model by doc             -- le View scendono insieme ai Model, e a legarli e' l'attributo doc
```

`by doc` è una richiesta, come `role` e `field`: chi vuole essere una View deve avere un attributo `doc`. Il controllo legge il suo tipo nel codice, quindi
nessuno scrive la tabella «chi va con chi». Trova:

| | |
|---|---|
| chi segue non si è ristretto, o manca | `nessuno segue casi.Diagramma` |
| le gerarchie non sono parallele | `VistaStorta segue Diagramma, ma non deriva da nessuna di quelle della classe subito sopra` |
| si nomina una view generica quando ce n'è una apposta | `items.Elenco e' troppo larga: ce n'e' una piu' precisa` |
| un `redef`, o un `not liskov`, che nessuna `follows` prevede | `redef casimale.NascostoStretto.item: nessuna follows lo prevede` |

**Quante** view ci sono non lo dice `follows` ma il ruolo: `role View some class`, `role Controller one class`, `role ItemView one class for each sys.Item`. Un documento
ha quante view si vuole; quella giusta è la più precisa del genere chiesto (l'elenco dei casi d'uso, non l'elenco generico), e una generica va bene finché
nessuno la specializza.

**Che cosa non vede.** Un parametro ristretto senza attributo (`Animal.Mangia(Cibo)`: servirebbe `by Mangia.c`). E che il programma formi la coppia giusta: una view troppo
stretta è un errore con `-c`, una troppo larga non è un errore per nessuno. `design/prova_mvc.cpl` lo controlla eseguendo, con `AttrType`: è una prova, non una
dimostrazione.

## Sul codice

`verifica.cpl` controlla le regole sul codice vero:

```
RegistroAperto of ObjectSingleton
   NO   Home hides variables: aperto.unico si vede da fuori -- chi la vede la puo' sostituire
   NO   One defines Init , Clone: aperto.Registro non definisce Init, aperto.Registro non definisce Clone -- ...
VisteSbagliate of DelegateDecorator
   NO   Decorator not knows Concrete: vista.SoloTesto conosce vista.Testo -- usa i metodi di Component, non sa quale classe c'e' dentro
   NO   Decorator delegates Component: vista.AMano non delega a vista.Vista -- a mano, un metodo aggiunto domani resta fuori
```

I verbi sono nove: `implements`, `delegates`, `knows`, `defines`, `observes`, `covers` (a ogni elemento di là ne corrisponde uno di qua), `follows` e
`hides variables`, e `modifies` (il codice di A cambia un oggetto di B; guida, capitolo 4). `not` va prima del verbo, `only` prima del ruolo. `kit.Factory` è un ruolo dell'occorrenza passata come parametro. `knows` vuol dire «nomina la classe», non «chiama i suoi metodi»: quello che passa da
un `any` non si vede. `A not knows B` e `not A knows B` sono la stessa regola. Una regola con un altro verbo esce con `?`, non con `ok`. Lo stesso se una
delle classi nominate non è fra il codice letto. `defines Init, Clone` vede che ci sono, non che facciano
la cosa giusta: quella è la `law uno`, che nessuno controlla.

## Che cosa resta aperto

- **I concetti che si incontrano.** La regola della privacy ora si controlla (`rule "dice chi e'" not with "sensibile"`, guida 6.1 e 6.2), con tre relazioni:
  «è un» (`concept "a"("b")`), «parte di» (`field` nel concetto), «fa da» (`for Entity`). `term` trova i campi che nessuno ha descritto (6.3), fra quelli nominati
  nelle occorrenze e, con `schema.cpl`, fra le colonne vere. Mancano gli altri modi di incontrarsi: il posto di `fact`.
- **Le caselle sono testo.** Solo `role DB "unique(serie, numero)"` lo capisce anche `schema.cpl`; le altre le capisce una persona. Per generare o controllare servirebbe una forma per
  ogni ruolo.
- **Le frasi delle `rule`.** `only A knows B` si controlla fra classi, non ancora quando B è una tabella; `A modifies B` fra classi sì, `only A modifies campo` no. I verbi bastano? Poche forme fisse si
  controllano, una lingua libera no.
- **`observer` o `includes`?** `observer` esiste già in cpl2 e dice la cosa giusta (il padre non sa del figlio), ma negli eventi il legame
  si crea assegnando una variabile; qui c'è sempre.
- **Un file a parte o dentro cpl2?** Così com'è l'architettura descrive anche tabelle, servlet e programmi non scritti in cpl2.
