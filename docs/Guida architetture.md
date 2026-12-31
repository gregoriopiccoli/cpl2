# Guida: descrivere un'architettura

Un linguaggio di programmazione controlla bene le regole vicine: il tipo di una variabile, il contratto di una funzione, l'invariante di una classe. Le regole
che legano pezzi lontani (chi può parlare con chi, che cosa tocca a ogni strato, quali classi vanno insieme) di solito stanno in un documento, o nella testa
di qualcuno. Un'**architettura** le scrive in un file `.arch`, in una forma che una persona legge e un programma controlla.

Non è cpl2: è una lingua accanto, con le stesse abitudini. Può descrivere anche tabelle, servlet e programmi non scritti in cpl2; il controllo sul codice, oggi,
legge moduli cpl2 compilati.

**A che punto è.** È uno strumento in prova. Quello che si controlla davvero, e quello che si scrive soltanto, è detto ogni volta, e riassunto nel capitolo 14.

## Indice

1. [La prima architettura](#1-la-prima-architettura)
2. [La lingua in una pagina](#2-la-lingua-in-una-pagina)
3. [Pattern e ruoli](#3-pattern-e-ruoli)
4. [Le regole](#4-le-regole)
5. [Campi, operazioni, leggi](#5-campi-operazioni-leggi)
6. [I concetti](#6-i-concetti)
7. [Le occorrenze](#7-le-occorrenze)
8. [Gerarchie parallele: `follows`](#8-gerarchie-parallele-follows)
9. [Gli strumenti](#9-gli-strumenti)
10. [Esempio completo: un gestionale](#10-esempio-completo-un-gestionale)
11. [Esempi: i design pattern](#11-esempi-i-design-pattern)
12. [Esempio completo: MVC, un documento e le sue view](#12-esempio-completo-mvc-un-documento-e-le-sue-view)
13. [Esempio completo: MVP, una scheda e il suo presenter](#13-esempio-completo-mvp-una-scheda-e-il-suo-presenter)
14. [Che cosa si controlla, e da chi](#14-che-cosa-si-controlla-e-da-chi)
15. [Come si progetta un'architettura](#15-come-si-progetta-unarchitettura)
16. [Cosa non c'è ancora](#16-cosa-non-cè-ancora)

Gli esempi sono in `docs/architettura/`: `gestionale.arch`, `design.arch`, e il codice in `design/`. I comandi si danno dalla cartella principale del progetto.

## 1. La prima architettura

Un decoratore è un oggetto che ne contiene un altro dello stesso genere e ne cambia un pezzo. L'idea ha tre partecipanti e qualche regola:

```arch
architecture Esempio
  pattern Decorator
    role Component   class
    role Concrete    some class
    role Decorator   some class
    rule Concrete implements Component
    rule Decorator implements Component
    rule Decorator not knows Concrete : "usa i metodi di Component, non sa quale classe c'e' dentro"
  end
end

occurrence Viste of Decorator
  role Component class vista.Vista
  role Concrete class vista.Testo
  role Decorator class vista.Bordo, class vista.SoloTesto
end
```

Il **pattern** dice chi serve e che cosa vale, senza nominare nessuna classe vera. L'**occorrenza** dice chi sono, in questo programma. Il codice è quello di
`design/vista.cpl`; `SoloTesto` è scritta male apposta, perché guarda che cosa ha dentro:

```
class SoloTesto(Decoratore)             -- sa che cosa c'e' dentro: su un'altra decorazione non fa niente
  func str! Disegna() pure
    result := iif(is(dentro, Testo), "*" + dentro.Disegna() + "*", dentro.Disegna())
  end
end
```

Il compilatore non ha niente da dire: i tipi sono giusti. L'architettura sì:

```
Viste of Decorator
   ok   Concrete implements Component
   ok   Decorator implements Component
   NO   Decorator not knows Concrete: vista.SoloTesto conosce vista.Testo -- usa i metodi di Component, non sa quale classe c'e' dentro
```

Una regola violata comincia con `NO`, dice chi la viola e perché la regola c'è.

## 2. La lingua in una pagina

**Quattro contenitori**, chiusi da `end`:

| | |
|---|---|
| `architecture Nome` | contiene pattern e concetti |
| `pattern Nome` | una forma: chi partecipa e che regole ci sono |
| `concept "nome"` | un significato che attraversa i ruoli |
| `occurrence Nome of Pattern` | un caso vero, in un programma. Sta fuori da `architecture` |

Prima dei contenitori può esserci `import`, per usare quello che è scritto in un altro file (3.5).

**Cinque istruzioni**, che stanno dentro:

| | nel pattern | nel concetto | nell'occorrenza |
|---|---|---|---|
| `role` | chi serve, e come si chiama di solito | che cosa tocca a quel ruolo | chi è |
| `field` | che campi servono | | quali sono, e che concetti portano |
| `operation` | che cosa si può fare, e che cosa modifica | | |
| `rule` | che cosa il codice deve o non deve fare | lo stesso | |
| `law` | che cosa vale sui dati | lo stesso | |

**La stessa riga chiede e risponde.** Nel pattern `role BO class {Name}BO` chiede una classe; nell'occorrenza `role BO class ClientBO` risponde. Nel pattern
`field key` chiede una chiave; nell'occorrenza `field key := codice` la dà. Chi sa leggere un pattern sa già scrivere un'occorrenza.

**Il resto è preso da cpl2**:

| | |
|---|---|
| `Master(Entity)`, `<EntityBO>`, `Weak[Articoli]` | basi, interfacce, argomenti di un generico |
| `:=` | il valore di un campo chiesto dal pattern |
| `modifies DB.Rows` | che cosa cambia un'operazione |
| `observer owner.Cancella` | parte insieme all'operazione di un altro, che non lo sa |
| `: "testo"` | il motivo, come in `pre`, `assert`, `not liskov` |
| `all`, `exists`, `implies`, `old` | dentro le `law` |
| `--` | un commento fino a fine riga |

Le parole di un certo mondo (Master, Detail, chiave, transazione, Decorator) **non** sono della lingua: le definisce l'architettura. Un'altra azienda definisce le sue.

## 3. Pattern e ruoli

### 3.1 Quanti, e come si chiamano

| nel pattern | vuol dire |
|---|---|
| `role One class` | una classe; il nome lo dà l'occorrenza |
| `role Decorator some class` | quante se ne vogliono |
| `role Controller one class` | una; con `follows` (capitolo 8), una per ogni classe che guida |
| `role ItemView one class for each sys.Item` | una per ogni classe di un altro ruolo |
| `role One module`, `role Notice event` | non solo classi: un modulo, un evento |
| `role DB table {NAME}` | una tabella (il controllo sul codice non la guarda) |
| `role BO class {Name}BO <EntityBO>` | un nome che si ricava: per `Articoli` è `ArticoliBO`, e deve implementare `EntityBO` |
| `role DB.Headers`, `role DB.Rows` | le parti di un ruolo: chi non può usare `DB` non può usare nemmeno loro |

`{Name}` è il nome dell'occorrenza, `{NAME}` lo stesso in maiuscolo. Quando i nomi seguono una regola le occorrenze non li ripetono, e quelle che li scrivono sono le
eccezioni: si vedono, e si contano.

### 3.2 Un pattern deriva da un altro

`pattern Master(Entity)` ha i ruoli, i campi e le regole di `Entity`, più i suoi. Serve in due casi.

**L'idea e la sua realizzazione.** L'idea vale in ogni linguaggio, la realizzazione dice come si fa qui:

```arch
pattern Decorator
  role Component   class
  role Concrete    some class
  role Decorator   some class
  rule Concrete implements Component
  rule Decorator implements Component
  rule Decorator not knows Concrete : "usa i metodi di Component, non sa quale classe c'e' dentro"
  rule Concrete not knows Decorator
end
pattern DelegateDecorator(Decorator)
  rule Decorator delegates Component : "a mano, un metodo aggiunto domani resta fuori"
end
```

Per Java ci sarebbe un altro pattern derivato, con altre regole. Quanto è lunga la realizzazione dice quanto lavoro il linguaggio lascia a chi programma.

**Dal generale al particolare**: `Master(Entity)`, `DocumentOfItemsMVC(DocumentMVC)`.

### 3.3 Un pattern con un parametro

Un pattern può aver bisogno di un'occorrenza già fatta:

```arch
pattern [AbstractFactory kit] Family
  role Maker       class
  role Made        some class
  rule Maker implements kit.Factory
  rule Made covers kit.Product : "ogni prodotto, una volta, in ogni famiglia"
  rule Maker knows Made
  rule only Maker knows Made : "chi ne nomina uno resta legato a questa famiglia, o la mescola con un'altra"
end
```

`kit` è il nome dell'occorrenza che si passa; `kit.Product` è il suo ruolo `Product`. Si usa con le parentesi quadre: `occurrence Web of TypeFamily[Controlli]`.

### 3.4 Aggiungere un ruolo o dividerlo?

Una tabella di righe non sta *accanto* al database: è come il database è fatto in quel caso. Se fosse un ruolo in più, "solo BO usa DB" non varrebbe per lei. Se è una parte
(`DB.Rows`) le regole arrivano da sole. Si aggiunge un ruolo quando c'è un partecipante nuovo, si divide quando lo stesso partecipante è fatto di più pezzi.

### 3.5 Usare un altro file: `import`

I pattern comuni si scrivono una volta e si usano in ogni programma. Le due forme sono quelle di cpl2, e vanno all'inizio del file:

```arch
import design                                   -- i nomi si scrivono con il punto: design.MVC
from design import DocumentMVC, EventMVP        -- questi si scrivono da soli

architecture Progetti
  pattern LinkedViews(DocumentMVC)
    role Shared class
    rule View not knows View
  end
end
occurrence Scheda of design.EventMVP
  ...
end
```

- Si importano pattern, concetti e occorrenze. Un concetto si scrive `gestionale."transaction"`, oppure `from gestionale import "transaction"`.
- Un'occorrenza importata può essere la famiglia o il parametro di una nuova: `occurrence CasiDUso(design.DocumentiDiItem) of design.DocumentOfItemsMVC`,
  `occurrence FigureCasi(design.Figure) of design.ItemViews[CasiDUso]`.
- Il file si cerca a partire dalla cartella di chi importa (`import comuni.mvc` è `comuni/mvc.arch`), poi da quella di `leggi` e `verifica`, dove sta `design.arch`.
- Un file importato può importarne altri, e i loro nomi si raggiungono passando da lui: se `uno` importa `due`, `uno.due.MVC`. Un file raggiunto per due strade è uno solo. Due file non si possono
  importare a vicenda.
- Le occorrenze importate **non si controllano**: lo si fa leggendo il loro file. `verifica` cerca però il codice di quelle da cui dipendono le nuove, nella stessa
  cartella di `.pcd`.

## 4. Le regole

```
rule Ruolo verbo Ruolo, Ruolo : "motivo"
rule Ruolo not verbo Ruolo, Ruolo : "motivo"
rule only Ruolo verbo Ruolo, Ruolo : "motivo"
```

| verbo | vero quando |
|---|---|
| `A implements B` | ogni classe di A dichiara `<B>`, o un'interfaccia che ne deriva |
| `A knows B` | ogni classe di A conosce quelle di B, cioè le nomina |
| `A delegates B` | ha un attributo `delegate` per B |
| `A observes E` | ha una proc `observer` di quell'evento |
| `A defines X, Y` | definisce i membri X e Y (a destra ci sono nomi, non ruoli); di un evento, `modifies` e `pre` |
| `A hides variables` | le variabili del modulo sono tutte `local` |
| `A covers B` | per ogni classe di B ce n'è una e una sola in A che la implementa |
| `A follows B by attributo` | le due gerarchie sono parallele: capitolo 8 |

- `A not knows B`: nessuna classe di A nomina una di B. Si può scrivere anche `not A knows B`: è la stessa regola. `not` e `only` non si usano con `hides`, `covers` e `follows`.
- `only A knows B`: nessun altro, fra i moduli letti, nomina B.
- Il **motivo** esce insieme all'errore. Vale la pena scriverlo sempre: chi viola una regola di solito non sa perché c'è.
- `knows` guarda se la classe è **nominata**, non se si chiamano i suoi metodi. `Decorator not knows Concrete` lascia chiamare tutti i metodi che servono, attraverso l'interfaccia: vieta di sapere quale classe
  c'è dietro (l'esempio della scrollbar è all'11.2). Una classe che passa da un `any` non si vede.
- Quando il controllo non può decidere esce `?`, mai `ok`: se il verbo non lo conosce (`rule View not modifies Model` si può scrivere, e resta un promemoria), e se una classe nominata non è nel codice letto
  (`? BO not knows controller , UI: non trovo ClientBO`). Che nessuno violi la regola, lì, non vorrebbe dire niente.

## 5. Campi, operazioni, leggi

Servono quando l'architettura parla di dati.

**`field`** chiede un campo; `:=` lo dà. Un campo può essere fatto di altri: con `field key := group, line`, la chiave di un `Detail` è il gruppo più la riga.

**`operation`** dice che cosa si può fare. Il parametro e `modifies` dicono *quanto* si salva insieme:

```arch
pattern Master(Entity)
  operation Salva(key) modifies DB
end
pattern Detail(Entity)
  field group, line
  field key := group, line
  operation Salva(group) modifies DB
end
pattern MasterDetail(Entity)
  role DB.Headers  table {NAME}
  role DB.Rows     table {NAME}_RIGHE
  field line
  operation Salva(key) modifies DB.Headers, DB.Rows
end
```

Un `Master` salva una riga, un `Detail` tutte le righe di un gruppo, un `MasterDetail` la testata con le sue righe.

`operation Cancella observer owner.Cancella` vuol dire: quando si cancella il padre, questa parte insieme. È scritto nel figlio, così chi aggiunge un figlio nuovo non deve
toccare il padre, né ricordarsene.

**`law`** è una frase che vale sui dati, in forma di condizione. `rule` si controlla leggendo il programma, `law` guardando i dati o con delle prove. Le `law`
oggi si leggono e basta: per eseguirle si scrivono come func `pure` (capitolo 10.4).

## 6. I concetti

Un pattern divide il programma in ruoli. Un concetto lo attraversa: "progressivo fiscale" riguarda la tabella, le regole, gli errori e la maschera, e in ogni posto dice una cosa
diversa. I pattern danno le colonne, i concetti le righe:

| | DB | BO | controller | UI |
|---|---|---|---|---|
| **progressivo fiscale** | `unique(serie, numero)` | prende il numero dentro Salva | due registrazioni insieme: la seconda riprova | sola lettura |
| **transazione** | un savepoint per livello | apre, scrive, conferma | dice che non è stato salvato niente | resta aperta |

```arch
concept "progressivo fiscale" (field numero, field serie, field data) for MasterDetail
  Un numero progressivo che non ammette salti nella numerazione.
  In tutti i documenti che usano un progressivo fiscale i numeri assegnati devono essere contigui
  e ogni documento o non ha un documento con numeri più bassi del suo (è il primo della serie)
  oppure esiste un documento con il suo numero meno uno.

  law contiguo(d) d.numero = 1 or exists e in DB : e.serie = d.serie and e.numero = d.numero - 1
  law unico(d, e) d <> e and d.serie = e.serie implies d.numero <> e.numero
  rule only BO.Salva modifies numero : "mai quando si apre la maschera"
  rule BO not defines Cancella : "si annulla: il numero resta occupato"
  role DB          "unique(serie, numero)"
  role BO          "prende il numero dentro Salva"
  role controller  "due registrazioni insieme: la seconda riprova"
  role UI          "sola lettura: assegnato alla registrazione"
end
```

Un concetto ha quattro parti:

| parte | che cosa dice | chi la usa |
|---|---|---|
| il testo | che cosa vuol dire | una persona, o un LLM |
| `law` | che cosa vale sui dati | prove, o un controllo su un archivio vero |
| `rule` | che cosa il programma non può fare | si legge il programma |
| `role` | che cosa tocca a ciascuno | chi scrive quel pezzo |

- `(field numero, ...)` sono i campi che il concetto vuole; `for` dice a che cosa si applica: un pattern, `field`, `operation`.
- Il **testo libero** va dalla riga dopo l'intestazione alla prima riga vuota.
- **Nessuna casella resta vuota per sbaglio.** Se un concetto non dice niente di un ruolo, il lettore lo segnala. Se è voluto si scrive `not role BO : "nessun controllo in piu'"`.
- Testo e `law` servono tutti e due: il testo senza `law` non si controlla, la `law` senza testo non si sa se è quella voluta.

**Una law da sola non basta sempre.** Se l'ultimo documento di una serie viene cancellato, i dati che restano sono perfetti: nessuna condizione se ne accorge. Serve una regola sulle
operazioni: un documento fiscale non si cancella, si annulla.

## 7. Le occorrenze

Un'occorrenza dà un nome vero a ogni ruolo che il pattern non sa già nominare:

```arch
occurrence Viste of DelegateDecorator
  role Component class vista.Vista
  role Concrete class vista.Testo, class scorri.Finestra
  role Decorator class vista.Bordo, class vista.Maiuscolo, class scorri.ConBarra
end
occurrence Articoli of Master
  field key := codice
end
```

- I nomi delle classi sono `modulo.Classe`, quelli degli eventi `modulo.Classe.evento`.
- **Più pattern insieme**, separati da virgole: `occurrence Taglie of Detail, Weak[Articoli]`. Le taglie sono un `Detail` per la forma, e deboli rispetto agli articoli.
- **Un'occorrenza deriva da un'altra**: `occurrence CasiDUso(DocumentiDiItem) of DocumentOfItemsMVC`. È una famiglia di classi che ne specializza un'altra. I ruoli che non riscrive restano
  quelli. La famiglia da cui si deriva deve stare prima nel file.

## 8. Gerarchie parallele: `follows`

### 8.1 Il problema

```
Documento             Item                          chi guida: scendendo aggiunge soltanto
  DocumentoDiItem       Nodo         Linea
    Diagramma             Attore, CasoUso

Vista                 ItemView                      chi segue: ognuno vuole il suo
  VistaDiItem           NodoView     LineaView
    DisegnoCasi           AttoreView, CasoUsoView
```

Un `DocumentoDiItem` è un `Documento`, e va bene ovunque ne serva uno. Una `VistaDiItem` è una `Vista`, ma **non** può stare al posto di una `Vista` qualunque: vuole un documento di item. Però, davanti
a un `DocumentoDiItem`, deve essere lei.

Chi guida rispetta il principio di Liskov, chi segue no. cpl2 lo permette, con due parole:

```
class VistaDiItem(documento.Vista) not liskov : "mostra il suo genere di documento"
  redef DocumentoDiItem doc
  redef ComandiItem comandi
end
```

`not liskov` sulla base dice che le derivate possono restringere; `redef` dà all'attributo un tipo più stretto. È un'arma pericolosa: una chiamata giusta per i tipi della base può fallire. Il
linguaggio sa *che cosa* si restringe, non *perché*. Il perché è una regola di architettura:

```
rule View follows Model by doc
```

"Le View scendono insieme ai Model, e a legarli è l'attributo `doc`."

`by doc` è una richiesta, come `role` e `field`: chi vuole essere una View deve avere un attributo `doc`. Il controllo legge il suo tipo nel codice, quindi la tabella "chi va con chi" non si
scrive da nessuna parte.

### 8.2 Che cosa controlla

| regola | se non vale |
|---|---|
| chi segue ha l'attributo, di un tipo che va bene per qualcuno che guida | `AttoreStorto.item e' items.Linea, che non va bene per nessun sys.Item` |
| le gerarchie sono parallele, senza saltare livelli | `VistaStorta segue casi.Diagramma, ma non deriva da nessuna di quelle della classe subito sopra` |
| si nomina la più precisa del suo genere | `items.Elenco e' troppo larga: ce n'e' una piu' precisa` |
| con `one`, ogni classe che guida ha chi la segue | `nessuno segue casi.Diagramma` |
| ogni `redef`, e ogni `not liskov`, è previsto da una `follows` | `redef casimale.NascostoStretto.item: nessuna follows lo prevede` |

L'ultima vale per tutto il codice letto: un `redef` di cui l'architettura non sa niente è un errore.

### 8.3 Quante view

Non lo dice `follows`, lo dice il ruolo. Su un documento si possono avere quante view si vuole:

```
role View        some class
role Controller  one class
role ItemView    one class for each sys.Item
```

La view giusta è **la più precisa del genere chiesto**:

| si chiede | per | si usa |
|---|---|---|
| `Elenco` | `Diagramma` | `ElencoCasi` |
| `Elenco` | un altro documento di item | `Elenco` |
| `Conta` | `Diagramma` | `Conta`: nessuno l'ha specializzata, quella generica va bene |

### 8.4 È la famiglia che si specializza

Presi uno alla volta, i pezzi non si sostituiscono. Tutti insieme sì: `Diagramma`, le sue view e `ComandiCasi` sono un `DocumentMVC` che funziona. Per questo derivano le occorrenze, e non solo le
classi: chi resta indietro si vede.

### 8.5 I limiti

- Il programma potrebbe formare la coppia sbagliata. Una view troppo stretta è un errore con `-c`; una troppo larga non è un errore per nessuno. Conviene formare le coppie in un posto solo, e provarlo
  eseguendo (12.4).
- `not liskov` va scritto a ogni livello che ha ancora derivate. Dove manca, la catena si chiude e il `redef` sotto è rifiutato quando il modulo si carica.
- Un parametro ristretto senza un attributo (`Animal.Mangia(Cibo)`) oggi non si può descrivere.

## 9. Gli strumenti

### 9.1 `leggi`: l'architettura da sola

```sh
./cpl2 -c --jit docs/architettura/leggi docs/architettura/gestionale.arch Articoli
```

Controlla quello che si può controllare senza il codice, e per un'occorrenza mostra che cosa ne segue. Da tre righe:

```
5 pattern, 4 concetti, 8 occorrenze
nessun errore
== Articoli of Master   chiave (codice)
   role BO: class ArticoliBO < EntityBO >
   role DB: table ARTICOLI
   role UI: class ArticoliUI
   role controller: class ArticoliServlet
   operation CambiaChiave 
   operation Cancella 
   operation Salva ( key ) modifies DB
   concept "transaction"
      DB: un savepoint per ogni livello
      BO: apre, scrive, conferma
      controller: se fallisce, dice che non e' stato salvato niente
      UI: resta aperta con quello che si e' scritto
   3 regole
   cancellare:
      Articoli.Cancella
          Taglie.Cancella
              Barre.Cancella
```

Se l'architettura ne importa altre, dopo la prima riga c'è che cosa viene da ognuna: `da design: 18 pattern, 0 concetti, 22 occorrenze`.

Gli errori hanno il numero di riga, e il nome del file se è uno importato (`design, riga 12: ...`):

| errore | messaggio |
|---|---|
| un pattern che non esiste | `il pattern Mastro non c'e'` |
| un ruolo che il pattern non ha | `Master non ha il ruolo Bo` |
| un ruolo a cui nessuno ha dato un nome | `Contatore: il ruolo One e' vuoto` |
| due classi dove ne va una | `Viste: il ruolo Component e' uno solo` |
| un campo chiesto e non dato | `Taglie: manca line` |
| un campo dato e non chiesto | `nessun pattern chiede codice` |
| la chiave di un figlio non ha posto per quella del padre | `Barre: la chiave di Taglie e' (articolo, taglia), 2 campi, qui 1` |
| l'occorrenza passata come parametro non esiste | `DatiSanitari: Persone non c'e'` |
| la famiglia da cui si deriva non esiste | `CasiDUso: la famiglia DocumentiDItem non c'e' prima di qui` |
| un concetto sulla cosa sbagliata | `"progressivo fiscale" e' per MasterDetail, ma DatiSanitari e' Master, Weak[Pazienti]` |
| un concetto con i campi sbagliati | `"progressivo fiscale" vuole 3 campi, qui sono 2` |
| un concetto che non dice niente di un ruolo | `"sensibile" / BO: nessuno ha detto che cosa fare (DatiSanitari)` |
| la riga vuota dopo il testo di un concetto | `'law' dentro il testo: manca una riga vuota prima?` |
| un file che non c'è | `import comuni: non trovo docs/progetti/comuni.arch, ne' .../docs/architettura/comuni.arch` |
| un nome che il file non ha | `design non ha MCV` |
| un nome di un file non importato qui | `design.MVC: manca import design` |
| due file che si importano | `import a: i due file si importano a vicenda` |
| un `end` dimenticato | `occurrence dentro pattern Z: manca end?` |

### 9.2 `verifica`: le regole sul codice

```sh
for f in docs/architettura/design/*.cpl; do ./cpl2-comp "$f"; done
./cpl2 -c --jit docs/architettura/verifica docs/architettura/design.arch docs/architettura/design
```

Il secondo argomento è la cartella dei `.pcd`: il controllo legge il codice **compilato**, quindi prima si compila. Per ogni occorrenza e ogni regola esce una riga:

| | |
|---|---|
| `ok` | vale |
| `NO` | non vale: chi la viola, e il motivo della regola |
| `?` | il controllo non può decidere: non conosce il verbo, o non trova una delle classi |

Con `tutti` in fondo si leggono tutti i moduli della cartella, anche quelli che l'architettura non nomina. Serve a `only`: chi scavalca una regola di solito non si è dichiarato. In cambio
segnala anche i programmi di prova, che nominano tutto.

## 10. Esempio completo: un gestionale

Il file è `docs/architettura/gestionale.arch`.

### 10.1 Gli strati

```arch
pattern Entity
  role DB          table {NAME}
  role BO          class {Name}BO <EntityBO>
  role controller  class {Name}Servlet
  role UI          class {Name}UI
  field key
  operation Salva, Cancella, CambiaChiave "transaction"
  rule only BO knows DB : "nessuno scavalca i controlli"
  rule BO not knows controller, UI : "le regole non sanno come si presentano"
  rule UI not knows BO : "la maschera passa dal controller"
end
```

Quattro ruoli e tre regole. La terza è quella che si viola più spesso: un controllo scritto solo nella maschera non vale per chi passa dalle API.

### 10.2 La forma e la forza

Di ogni entità si fanno due domande indipendenti:

- **La forma**: che cosa si salva insieme? Una riga (`Master`), un gruppo di righe (`Detail`), una testata con le sue righe (`MasterDetail`): capitolo 5.
- **La forza**: da dove viene la chiave? È sua, o comincia con quella di un'altra entità? Nel secondo caso è **debole**: senza il padre non esiste.

```arch
pattern [Entity owner] Weak
  field key := owner.key, ...
  law vive(e) exists o in owner : o.key = e.owner.key
  operation Cancella observer owner.Cancella
  operation CambiaChiave observer owner.CambiaChiave
end
```

Sono due pattern che si combinano, invece di sei casi con sei nomi:

| | forte | debole |
|---|---|---|
| **Master** | clienti, articoli | i dati sanitari di un paziente |
| **Detail** | un listino | le taglie di un articolo |
| **MasterDetail** | una fattura | le schede di una macchina, ognuna con le sue righe |

```arch
occurrence Taglie of Detail, Weak[Articoli]
  field group := articolo
  field line := taglia
end
occurrence Barre of Detail, Weak[Taglie]
  field group := articolo, taglia
  field line := barra
end
occurrence Listini of Detail
  field group := codice
  field line := articolo
end
occurrence DatiSanitari of Master, Weak[Pazienti]
  field key := id
  field diagnosi "sensibile"
end
```

Taglie e listini nello schema hanno la stessa forma, una chiave di due campi. Che uno sia debole e l'altro no lo sa solo chi ha disegnato: per questo va dichiarato. Dalla forza segue il resto. Cancellare un articolo
cancella taglie e codici a barre (9.1); un listino invece *cita* gli articoli, e la cancellazione si rifiuta.

Per decidere: "se sparisce il padre, questo ha ancora senso?" No: è debole. Sì: è forte, con un riferimento.

### 10.3 La transazione

```arch
concept "transaction" for operation
  Un'operazione riesce tutta, o non e' successo niente.
  Vale anche quando e' dentro un'altra.

  law intera(op) failed(op) implies DB = old.DB
  role DB          "un savepoint per ogni livello"
  role BO          "apre, scrive, conferma"
  role controller  "se fallisce, dice che non e' stato salvato niente"
  role UI          "resta aperta con quello che si e' scritto"
end
```

È un concetto applicato alle operazioni di `Entity`, quindi vale per tutte le entità, qualunque cosa salvino. Provato con SQLite, facendo fallire il secondo record:

| | senza | con |
|---|---|---|
| `Master` | niente di scritto: è già tutto o niente | niente |
| `MasterDetail` | una fattura con una riga su due | niente |
| `Detail` | del listino di prima resta una riga su tre | il listino di prima, intero |

"Vale anche quando è dentro un'altra" non è un dettaglio. Una pulizia cancella molti articoli e, se uno non si può, va avanti. Se le transazioni si fondono in una sola, l'articolo che ha rifiutato resta senza metà delle
sue taglie; con un savepoint per livello resta intero.

### 10.4 Il progressivo fiscale

Il concetto è al capitolo 6. La sua prima formulazione, "ogni documento è il primo o ne esiste uno con il numero meno uno", è stata tradotta in una func `pure` ed eseguita:

| numeri | la frase com'era | completata |
|---|---|---|
| 1 2 3 | vera | vera |
| 1 2 4 | falsa | falsa |
| 1 2 2 3 (un doppione) | **vera** | falsa |
| 5 6 7 (comincia da 5) | **vera** | falsa |
| A: 1 2 3, B: 2 | **vera** | falsa |
| il 3 è datato prima del 2 | **vera** | falsa |
| il numero preso aprendo la maschera, e una maschera lasciata | **vera** | falsa |
| il 3 registrato, poi cancellato | vera | **vera** |

Scriverla a parole è bastato per capirsi, eseguirla per vedere che cosa mancava. L'ultima riga è il motivo della `rule` sulla cancellazione.

### 10.5 La privacy

Pazienti e DatiSanitari sono due `Master`, il secondo debole del primo: chi porta via una tabella sola non deve sapere di chi è una malattia.

```arch
concept "identifica" (field f) for field
  Dice chi e' la persona.

  role DB          "mai nella stessa tabella di un dato sensibile"
  not role BO : "nessun controllo in piu'"
  not role controller : "nessun controllo in piu'"
  role UI          "si vede solo con il permesso"
end
concept "sensibile" (field f) for field
  Un dato sulla salute, sulle idee, sulla vita privata.

  role DB          "mai nella stessa tabella di un dato che identifica"
  role BO          "chi lo legge resta scritto"
  role controller  "un permesso a parte"
  role UI          "si chiede, non arriva da solo"
end
```

Rubata una tabella, di quanti pazienti su quattro si conosce la malattia (chi ruba ha anche un elenco pubblico con nome, codice fiscale, nascita e cap):

| | |
|---|---|
| tutto in una tabella | 4 |
| divise, ma la tabella sensibile ha il codice fiscale | 4 |
| divise, con un codice senza significato | 0 |
| come sopra, con nascita e cap fra i dati sensibili | 2 |

Dividere non basta: un debole eredita la chiave del padre, e se la chiave dice chi è la persona se la porta dietro.

### 10.6 Gli esperimenti

| file in `docs/concetti/` | che cosa prova |
|---|---|
| `progressivo.cpl` | la tabella di 10.4 |
| `transazione.cpl` | salvataggi interrotti, e due persone sullo stesso listino |
| `composizione.cpl` | cancellare padre e figli, savepoint, nomi ricavati dal pattern |
| `occorrenze.cpl` | che cosa si vede dallo schema, e le occorrenze controllate su tabelle e classi vere |
| `privacy.cpl` | la tabella di 10.5, e le frasi SQL che riuniscono i dati |

```sh
./cpl2 -c --jit docs/concetti/progressivo
```

Gli altri quattro usano la libreria `sqlite`.

## 11. Esempi: i design pattern

Il file è `docs/architettura/design.arch`, il codice è in `design/`. Per ognuno: l'idea, la realizzazione in cpl2, un'occorrenza giusta e una sbagliata.

### 11.1 Singleton

```arch
pattern Singleton
  role One
  law uno(a, b) a in One and b in One implies a = b
end
pattern ModuleSingleton(Singleton)
  role One         module
  rule One hides variables : "lo stato si cambia solo con le sue func"
end
pattern ObjectSingleton(Singleton)
  role One         class
  role Home        module
  rule Home hides variables : "chi la vede la puo' sostituire"
  rule One defines Init, Clone : "Init rifiuta il secondo, Clone rende se stesso"
end
```

In cpl2 un modulo si carica una volta sola, quindi è già un singleton:

```
-- singleton come modulo: ce n'e' gia' uno solo
var int! n := 0 local
func int! Prossimo()
  n := n + 1
  result := n
end
```

L'oggetto serve quando va passato a qualcuno o sta dietro un'interfaccia, e va difeso in tre posti:

```
-- singleton come oggetto: serve quando va passato, o sta dietro un'interfaccia
class Registro
  var array[str]! righe := []
  proc Init()
    if unico <> nil
      raise("Registro: ce n'e' gia' uno")
    end
  end
  proc Scrivi(str! s)
    righe.Append(s)
  end
  func Registro! Clone()
    result := this
  end
end
var Registro unico local
unico := Registro()
func Registro! Istanza()
  result := unico
end
```

`aperto.cpl` non lo difende:

```
RegistroAperto of ObjectSingleton
   NO   Home hides variables: aperto.unico si vede da fuori -- chi la vede la puo' sostituire
   NO   One defines Init , Clone: aperto.Registro non definisce Init, aperto.Registro non definisce Clone -- Init rifiuta il secondo, Clone rende se stesso
```

| | modulo | oggetto |
|---|---|---|
| ce n'è uno solo | sempre | va difeso: `Init` che rifiuta, `Clone` che rende se stesso, variabile `local` |
| si passa a chi vuole un'interfaccia | no | sì |
| che cosa resta scoperto | niente di trovato | riletto con `Retrieve` è un altro oggetto: non passa da `Init` |

### 11.2 Decorator

I pattern sono al 3.2. In cpl2 `delegate` inoltra da solo tutto quello che non si ridefinisce:

```
class Decoratore <Vista>
  var Vista! dentro delegate
  proc Init(Vista! dentro)
    this.dentro := dentro
  end
end
class Bordo(Decoratore)
  func str! Disegna() pure
    result := "[" + dentro.Disegna() + "]"
  end
end
```

```
VisteSbagliate of DelegateDecorator
   ok   Concrete implements Component
   ok   Decorator implements Component
   NO   Decorator not knows Concrete: vista.SoloTesto conosce vista.Testo -- usa i metodi di Component, non sa quale classe c'e' dentro
   ok   Concrete not knows Decorator
   NO   Decorator delegates Component: vista.AMano non delega a vista.Vista -- a mano, un metodo aggiunto domani resta fuori
```

`AMano` inoltra a mano ogni metodo: funziona oggi, e il giorno in cui `Vista` ne avrà uno in più resterà indietro.

**Un decoratore che ha bisogno di più metodi.** Una scrollbar deve spostare l'origine della finestra e sapere quante righe ha: `Vista` non le basta. La strada sbagliata è chiedere una `Finestra`; quella giusta è dare un
nome a quello che serve, con un'interfaccia più ricca:

```
class Scorribile(vista.Vista)
  proc Sposta(int! riga) abstract
  func int! Righe() pure abstract
end
class ConBarra <Scorribile>
  var Scorribile! dentro delegate             -- Sposta, Righe e Riga le inoltra
  var int! riga := 0
  proc Init(Scorribile! dentro)
    this.dentro := dentro
  end
  proc Giu()
    if riga < dentro.Righe() - 1
      riga := riga + 1
      dentro.Sposta(riga)
    end
  end
  func str! Disegna() pure
    result := dentro.Disegna() + " |" + Str(riga + 1) + "/" + Str(dentro.Righe())
  end
end
```

```arch
occurrence Scorrevoli of DelegateDecorator
  role Component class scorri.Scorribile
  role Concrete class scorri.Finestra
  role Decorator class scorri.ConBarra
end
```

`ConBarra` usa i metodi della finestra senza nominarla, quindi va bene anche per un elenco o per un editor, purché siano `Scorribile`. E l'ordine delle decorazioni lo controllano i tipi:

| | |
|---|---|
| `Bordo(ConBarra(Finestra))` | `[due \|2/4]` |
| `ConBarra(Bordo(Finestra))` | rifiutato: un `Bordo` è solo una `Vista`, non sa scorrere |

Un pezzo che serve davvero a una classe sola può nominarla, ma non è un decoratore, e non si dichiara con questo pattern.

**Che cosa resta scoperto.** `Testo.Disegna` chiama `Riga`. Decorando `Riga` in maiuscolo, `Riga` dà `CIAO` ma `Disegna` dà ancora `[ciao]`: chi sta dentro non sa di essere decorato. È un limite dell'idea, non di cpl2.

### 11.3 Observer

```arch
pattern Observer
  role Subject     class
  role Observer    some class
  rule Subject not knows Observer : "chi avvisa non sa chi ascolta"
end
pattern EventObserver(Observer)
  role Notice      event
  rule Observer observes Notice
  rule Notice defines modifies : "senza, chi ascolta puo' cambiare chi avvisa"
  rule Notice defines pre : "si avvisa a cose fatte: il pre dice che cosa e' gia' vero"
end
pattern ListObserver(Observer)
  role Listener    class
  rule Observer implements Listener
  rule Subject defines Registra, Togli
end
```

In cpl2 è `event`, e il collegamento è la variabile:

```
class Conto
  var int! saldo := 0
  event movimento(int! importo, int! prima) modifies nil saldo = prima + importo >>
  proc Versa(int! n)
    var int! prima := saldo
    saldo := saldo + n
    movimento(n, prima)
  end
  proc VersaMale(int! n)                 -- avvisa prima di aver finito
    movimento(n, saldo)
    saldo := saldo + n
  end
end
class Registro
  var str! nome := ""
  var array[str]! righe := []
  var Conto c
  var bool! unaVolta := false
  proc Init(str! nome, Conto c)
    this.nome := nome
    this.c := c                          -- per ultima: da qui puo' essere chiamato
  end
  proc scrivi(int! importo) observer c.movimento
    righe.Append(Str(importo) + "/" + Str(c.saldo))
    if unaVolta
      c := nil
    end
  end
end
```

```arch
occurrence Movimenti of EventObserver
  role Subject class ascolto.Conto
  role Observer class ascolto.Registro
  role Notice event ascolto.Conto.movimento
end
```

`ContoSpia` conosce chi lo ascolta, e il suo evento non promette niente:

```
MovimentiSpia of EventObserver
   NO   Subject not knows Observer: ascolto.ContoSpia conosce ascolto.RegistroSpia -- chi avvisa non sa chi ascolta
   ok   Observer observes Notice
   NO   Notice defines modifies: ascolto.ContoSpia.movimento non definisce modifies -- senza, chi ascolta puo' cambiare chi avvisa
   NO   Notice defines pre: ascolto.ContoSpia.movimento non definisce pre -- si avvisa a cose fatte: il pre dice che cosa e' gia' vero
```

Gli stessi casi con `event` e con la lista a mano dei libri (`ListObserver`):

| | `event` | lista |
|---|---|---|
| il primo si toglie mentre è avvisato | gli altri ricevono tutto | il secondo salta un avviso |
| collegato due volte | un avviso | due avvisi |
| si avvisa prima di aver finito | il `pre` lo ferma | chi ascolta vede il saldo vecchio |

**Che cosa resta scoperto**, anche con `event`: chi avvisa tiene in vita chi ascolta, e un ascoltatore che sbaglia fa fallire l'operazione quando i dati sono già cambiati.

### 11.4 Abstract Factory

Una maschera chiede "un bottone" e "una casella" senza sapere se sono per il web o per il terminale, ma devono essere **della stessa famiglia**. Servono due pattern: il kit, e una famiglia del kit (`Family` è al 3.3).

```arch
pattern AbstractFactory
  role Factory     class
  role Product     some class
  role Client      some class
  rule Client knows Factory
end
pattern GenericFactory(AbstractFactory)
  role Template    class
  rule Template implements Factory
end
pattern [GenericFactory kit] TypeFamily(Family)
  rule Maker knows kit.Template : "scritta a mano, ogni famiglia ripete le stesse func"
end
```

Nei libri c'è una fabbrica per famiglia, tutte uguali. In cpl2 un tipo si può passare, quindi la fabbrica è una classe generica sola, e una famiglia è una riga:

```
class [B<Bottone>, C<Casella>] Famiglia <Fabbrica>
  func B! NuovoBottone()
    result := B()
  end
  func C! NuovaCasella()
    result := C()
  end
end
type controlli.Famiglia[BottoneWeb, CasellaWeb] Web
```

```arch
occurrence Controlli of GenericFactory
  role Factory class controlli.Fabbrica
  role Product class controlli.Bottone, class controlli.Casella
  role Client class controlli.Maschera
  role Template class controlli.Famiglia
end
occurrence Web of TypeFamily[Controlli]
  role Maker class web.Web
  role Made class web.BottoneWeb, class web.CasellaWeb
end
occurrence Testo of TypeFamily[Controlli]
  role Maker class testo.Testo
  role Made class testo.BottoneTesto, class testo.CasellaTesto
end
```

La stessa maschera, con due famiglie:

```
<input type=checkbox checked> <button>Salva</button>
[x] [ Salva ]
```

Una famiglia mescolata, `controlli.Famiglia[testo.BottoneTesto, web.CasellaWeb]`, gira senza un errore: per i tipi va tutto bene, perché che siano di due famiglie non c'è scritto da nessuna parte. L'architettura lo dice, con `tutti`:

```
NO   only Maker knows Made: mista.Mista conosce testo.BottoneTesto, mista.MistaAMano conosce testo.BottoneTesto
     -- chi ne nomina uno resta legato a questa famiglia, o la mescola con un'altra
```

E un prodotto nuovo aggiunto al kit fa dire a `covers` quali famiglie non ce l'hanno: è l'elenco dei posti da toccare.

## 12. Esempio completo: MVC, un documento e le sue view

| | |
|---|---|
| **Model** | il documento: che cosa contiene, come si modifica, come si annulla |
| **View** | lo mostra, e dice al Controller che cosa vuole l'utente. Ce ne possono essere tante |
| **Controller** | decide (si può abbandonare senza salvare?), modifica il Model e avvisa le View |

### 12.1 I pattern

```arch
pattern MVC
  role Model       class
  role View        some class
  role Controller  one class
  role Notified    class                         -- la View, vista da chi la avvisa
  rule Model not knows View, Controller : "si prova, si salva e si rilegge senza uno schermo"
  rule Controller not knows View
  rule View implements Notified : "una View che nessuno avvisa resta indietro"
  rule Notified defines UpdateView
  rule Controller defines UpdateViews : "un posto solo, dove finisce ogni operazione"
end
pattern DocumentMVC(MVC)
  role Questions   class                         -- "lo salvo?", "con che nome?"
  role Dialogs     class
  rule View follows Model by doc
  rule Controller follows Model by doc
  rule View follows Controller by comandi
  rule Dialogs implements Questions
  rule Model not knows Dialogs
  rule Controller not knows Dialogs : "altrimenti senza terminale non si prova"
end
pattern DocumentOfItemsMVC(DocumentMVC)
  role Item        some class                    -- tutta la gerarchia
  role ItemEditor  class                         -- le proprieta' di un item
  role ItemDialogs some class
  rule ItemDialogs implements ItemEditor
  rule Item not knows Model, View, Controller, ItemDialogs : "un item non sa dove sta, ne' come si mostra"
  rule Controller not knows ItemDialogs
end
```

- `MVC` è l'idea: le frecce vanno in un verso solo, View → Controller → Model. Il Controller avvisa le View attraverso un'interfaccia, `Notified`.
- `DocumentMVC` aggiunge le domande sul **documento intero**: "lo salvo?", "con che nome?".
- `DocumentOfItemsMVC` è per un documento fatto di pezzi che si scelgono e si aprono uno alla volta: un diagramma, un'agenda, una presentazione. Aggiunge i dialog con le proprietà di **un item**.

Come una View mostra i singoli item è un pattern a parte, perché dipende dalla View: nel disegno un attore è un omino, in un elenco è una riga di testo.

```arch
pattern [DocumentOfItemsMVC sys] ItemViews
  role Owner       class
  role ItemView    one class for each sys.Item
  rule ItemView follows sys.Item by item
  rule ItemView not knows Owner : "si prova da sola"
  rule sys.Item not knows ItemView
end
```

### 12.2 Le famiglie, un livello alla volta

```arch
occurrence Documenti of DocumentMVC
  role Model class documento.Documento
  role View class documento.Vista
  role Controller class documento.Comandi
  role Notified class documento.Avvisata
  role Questions class documento.Domande
  role Dialogs class dialoghi.Risposte
end
occurrence DocumentiDiItem(Documenti) of DocumentOfItemsMVC
  role Model class items.DocumentoDiItem
  role View class items.VistaDiItem, class items.Disegno, class items.Elenco, class items.Conta
  role Controller class items.ComandiItem
  role Item class items.Item, class items.Nodo, class items.Linea
  role ItemEditor class items.Proprieta
  role ItemDialogs class dialoghi.ProprietaPronte
end
occurrence CasiDUso(DocumentiDiItem) of DocumentOfItemsMVC
  role Model class casi.Diagramma
  role View class casi.DisegnoCasi, class casi.ElencoCasi, class items.Conta
  role Controller class casi.ComandiCasi
  role Item class casi.Attore, class casi.CasoUso
end
occurrence Figure of ItemViews[DocumentiDiItem]
  role Owner class items.Disegno
  role ItemView class items.ItemView, class items.NodoView, class items.LineaView
end
occurrence FigureCasi(Figure) of ItemViews[CasiDUso]
  role Owner class casi.DisegnoCasi
  role ItemView class casi.AttoreView, class casi.CasoUsoView
end
```

`CasiDUso` ha tre View: il disegno e l'elenco sono i suoi, `items.Conta` è generica e va bene com'è. `Conta` non mostra i singoli item, quindi non ha un'occorrenza di `ItemViews`.

### 12.3 Il codice

Il Controller, scritto una volta per ogni documento (`design/documento.cpl`):

```
class Comandi not liskov : "comanda il suo genere di documento"
  var Documento doc
  var Domande chiede
  var array[Avvisata]! viste := []
  proc Init(Documento! doc, Domande! chiede)
    this.doc := doc
    this.chiede := chiede
  end
  proc AddView(Avvisata! v)
    viste.Append(v)
    v.UpdateView(nil)
  end
  proc UpdateViews(any cosa)                  -- ogni operazione finisce qui
    for each Avvisata! v in viste
      v.UpdateView(cosa)
    end
  end
  proc Nuovo()
    if not doc.Cambiato() or chiede.Scegli("Il documento è cambiato. Lo abbandono?", ["Sì", "No"]) = 0
      doc.Vuota()
      UpdateViews(nil)
    end
  end
  proc Annulla()
    if doc.Annulla()
      UpdateViews(nil)
    end
  end
end
```

Un livello sotto, con le operazioni sugli item (`design/items.cpl`):

```
class ComandiItem(documento.Comandi) not liskov : "comanda il suo genere di documento"
  redef DocumentoDiItem doc
  var Proprieta proprieta
  proc Init(DocumentoDiItem! doc, documento.Domande! chiede, Proprieta! proprieta)
    inherited(doc, chiede)
    this.proprieta := proprieta
  end
  proc Aggiungi(Item! i)
    doc.Aggiungi(i)
    UpdateViews(i)
  end
  proc Modifica(Item! i)
    var dict[any] v := proprieta.Modifica(i)
    if v <> nil
      doc.Cambia(i, v)
      UpdateViews(i)
    end
  end
end
```

L'omino sta nella View dell'attore, non nell'attore (`design/casi.cpl`):

```
class Attore(items.Nodo)
end
class AttoreView(items.NodoView)
  redef Attore item
  func str! Disegna()
    result := "\o/ " + item.testo
  end
end
```

**Chi aggiorna le View.** Il Model non avvisa nessuno. La View si presenta con `AddView`; ogni operazione del Controller finisce con `UpdateViews(cosa)`, e ogni View rilegge il Model. In cambio tutte le modifiche devono passare
dal Controller: una fatta di nascosto non si vede.

**Le proprietà di un item.** La View riconosce il click e chiama `Modifica(item)`. Il dialog rende i valori nuovi, o `nil` se si rinuncia, e non tocca l'item. Il Model li applica come una modifica sola, che si annulla. Il dialog rende dei valori e non
un item copiato, perché copiare una linea copierebbe anche le due forme che collega.

### 12.4 Provarlo

```sh
./cpl2 -c --jit docs/architettura/design/prova_mvc
```

Il programma usa due View vere e una generica sullo stesso diagramma, e domande con le risposte già pronte: niente schermo. In fondo controlla la coppia, che il codice da solo non può garantire:

```
func bool! giusta(any v, str! per)
  result := Str(v.AttrType(per)).Substr(7) = Str(v.LoadAttr(per)).Substr(13)      -- <class m.C>, <instance of m.C>
end
```

`AttrType` dà il tipo con cui la View ha dichiarato l'attributo, e deve essere proprio la classe del documento:

```
la coppia: [true,true,false]      (la terza e' generica)
gli item: [true,true,true]
troppo larga: false
troppo stretta: doc: value <instance of items.DocumentoDiItem> is not compatible with type <class casi.Diagramma>
```

### 12.5 Quando qualcosa è sbagliato

`design/casimale.cpl` contiene gli errori tipici:

```
CasiSbagliati of DocumentOfItemsMVC
   NO   View follows Model by doc: items.Elenco e' troppo larga: ce n'e' una piu' precisa, casimale.VistaStorta segue casi.Diagramma, ma non deriva da nessuna di quelle della classe subito sopra
   NO   Controller follows Model by doc: nessuno segue casi.Diagramma
   NO   View follows Controller by comandi: casi.ElencoCasi.comandi e' casi.ComandiCasi, che non va bene per nessun Controller, casimale.VistaStorta.comandi e' casi.ComandiCasi, che non va bene per nessun Controller
FigureSbagliate of ItemViews[CasiSbagliati]
   NO   ItemView follows sys.Item by item: casimale.AttoreStorto.item e' items.Linea, che non va bene per nessun sys.Item, nessuno segue casi.Attore, nessuno segue casimale.CasoFurbo
   NO   sys.Item not knows ItemView: casimale.CasoFurbo conosce casi.CasoUsoView
```

`CasiSbagliati` non ha riscritto il Controller, quindi ha ancora quello di sopra: il documento si è ristretto e il Controller no. Le ultime due righe riguardano tutto il codice letto.

## 13. Esempio completo: MVP, una scheda e il suo presenter

In MVC la View legge il Model. In **Model-View-Presenter** no: la View è passiva, e in mezzo c'è un Presenter che fa tutto il lavoro.

| | |
|---|---|
| **Model** | i dati e le loro regole |
| **View** | mostra quello che le si dice, e racconta che cosa fa l'utente. Non decide niente |
| **Screen** | l'interfaccia della View: tutto quello che il Presenter ne sa |
| **Presenter** | ascolta i gesti, legge e scrive il Model, dice alla View che cosa mostrare |

### 13.1 I pattern

```arch
pattern MVP
  role Model       some class
  role Screen      class                         -- la View, vista dal Presenter
  role View        some class
  role Presenter   one class
  rule View implements Screen
  rule Presenter follows Screen by view : "uno per schermo, e conosce solo l'interfaccia"
  rule Presenter not knows View : "si prova con uno schermo finto"
  rule View not knows Model : "riceve testi gia' pronti, e non fa controlli suoi"
  rule Screen not knows Model
  rule Model not knows Presenter, Screen, View
end
pattern EventMVP(MVP)
  role Gesture     some event
  rule View not knows Presenter
  rule Screen not knows Presenter
  rule Presenter observes Gesture : "un gesto che nessuno ascolta e' un bottone che non fa niente"
end
```

- `View not knows Model` è la differenza da MVC. Un controllo scritto solo nella maschera, che chi passa da un'altra parte non fa, qui non ha i dati su cui stare.
- `Presenter follows Screen by view` dice due cose: ogni schermo ha un presenter, e l'attributo `view` ha il tipo dell'interfaccia, non quello di una finestra. Se domani una scheda ne specializza un'altra, le due gerarchie devono
  scendere insieme.
- `EventMVP` è la realizzazione in cpl2: i gesti sono eventi, quindi la View non conosce nemmeno il Presenter. Altrove servirebbe un'interfaccia anche in quel verso.
- `Presenter observes Gesture` vuole che ogni gesto abbia chi lo ascolta.

### 13.2 Il codice

L'interfaccia (`design/scheda.cpl`) è fatta di eventi, di testi da leggere e di cose da mostrare. Non nomina né tasti né clienti:

```
class Schermo
  event cambiato()                            -- quello che fa l'utente
  event salvare()
  event lasciare()
  func str! Nome() pure abstract              -- quello che ha scritto, com'e'
  func str! Sconto() pure abstract
  proc Mostra(str! nome, str! sconto) abstract
  proc Avviso(str! testo) abstract
  proc Chiudi() abstract
end
```

Il presenter conosce i clienti e lo schermo, e non sa se è una finestra:

```
class Presenter
  var clienti.Archivio! archivio
  var clienti.Cliente! cliente
  var Schermo! view
  proc Init(clienti.Archivio! archivio, clienti.Cliente! cliente, Schermo! view)
    this.archivio := archivio
    this.cliente := cliente
    this.view := view
    view.Mostra(cliente.nome, Str(cliente.sconto))
  end
  proc controlla() observer view.cambiato
    var int n := IntVal(view.Sconto())
    if n = nil
      view.Avviso("lo sconto è un numero")
    else
      cliente.nome := view.Nome()
      cliente.sconto := n
      view.Avviso(cliente.Errore())
    end
  end
  proc salva() observer view.salvare
    controlla()
    if IntVal(view.Sconto()) <> nil and cliente.Errore() = ""
      archivio.Salva(cliente.Clone())
      view.Chiudi()
    end
  end
  proc lascia() observer view.lasciare
    view.Chiudi()
  end
end
```

La regola dello sconto è nel Model (`Cliente.Errore`, in `design/clienti.cpl`): il presenter la chiede e ne mostra la risposta. La View è una finestra di `tui` (`design/schermi.cpl`): dispone i campi, e traduce i
suoi eventi in gesti. Di un cliente non sa niente.

```
class Finestra(tui.Window) <scheda.Schermo>
  event cambiato()
  event salvare()
  event lasciare()
  var tui.Field! nome := tui.Field(12)
  var tui.Field! sconto := tui.Field(4)
  var tui.Label! avviso := tui.Label()
  var tui.Button! ok := tui.Button("Salva")
  var tui.Button! no := tui.Button("Lascia")
  proc Init()
    title := "Cliente"
    Add(tui.Columns([tui.Label("Nome  "), nome]))
    Add(tui.Columns([tui.Label("Sconto"), sconto]))
    Add(avviso)
    Add(tui.Columns([ok, no]))
  end
  proc scritto1(str! text) observer nome.changed
    cambiato()
  end
  proc scritto2(str! text) observer sconto.changed
    cambiato()
  end
  proc premuto1() observer ok.pressed
    salvare()
  end
  proc premuto2() observer no.pressed
    lasciare()
  end
  func str! Nome() pure
    result := nome.text
  end
  func str! Sconto() pure
    result := sconto.text
  end
  proc Mostra(str! nome, str! sconto)
    this.nome.text := nome
    this.sconto.text := sconto
  end
  proc Avviso(str! testo)
    avviso.text := testo
  end
  proc Chiudi()
    Close()
  end
end
```

### 13.3 Provarlo senza schermo

È il motivo per cui si sceglie MVP. `schermi.Finto` implementa la stessa interfaccia, e scrive in un elenco quello che il presenter gli chiede:

```
=== schermo finto
  lo sconto è un numero
  lo sconto va da 0 a 50
  lo sconto va da 0 a 50
  (va bene)
  (va bene)
  chiuso
  salvati: [Rossi]
=== finestra: si scrive 80 al posto di 0, e si preme Salva
                              
  ┌─ Cliente ──────────────┐  
  │ Nome   Verdi           │  
  │ Sconto 80              │  
  │ lo sconto va da 0 a 50 │  
  │ [ Salva ] [ Lascia ]   │  
  └────────────────────────┘  
                              
  salvati: [Rossi]
```

Il primo pezzo prova tutte le decisioni della scheda senza un terminale. Il secondo usa la finestra vera, e deve provare solo che i campi e i bottoni siano collegati.

```sh
./cpl2 -c --jit docs/architettura/design/prova_mvp
```

### 13.4 L'occorrenza, e quella sbagliata

```arch
occurrence SchedaCliente of EventMVP
  role Model class clienti.Cliente, class clienti.Archivio
  role Screen class scheda.Schermo
  role View class schermi.Finestra, class schermi.Finto
  role Presenter class scheda.Presenter
  role Gesture event scheda.Schermo.cambiato, event scheda.Schermo.salvare, event scheda.Schermo.lasciare
end
```

In `design/schedamale.cpl`, `Furbo` è uno schermo che controlla lo sconto da sé, e `Legato` un presenter che guarda quale finestra ha davanti e si è dimenticato del bottone "Lascia":

```
SchedaSbagliata of EventMVP
   NO   Presenter not knows View: schedamale.Legato conosce schermi.Finestra -- si prova con uno schermo finto
   NO   View not knows Model: schedamale.Furbo conosce clienti.Cliente -- riceve testi gia' pronti, e non fa controlli suoi
   NO   Presenter observes Gesture: schedamale.Legato non osserva scheda.Schermo.lasciare -- un gesto che nessuno ascolta e' un bottone che non fa niente
   NO   not liskov casimale.Nascosto: non segue nessuno
   NO   redef casimale.NascostoStretto.item: nessuna follows lo prevede
```

**Che cosa resta scoperto.** Uno schermo che confronta il *testo* dello sconto con 30, senza nominare `Cliente`, fa lo stesso danno e non si vede: per i tipi è una stringa. E l'interfaccia dello schermo cresce con la scheda: ogni campo sono due o tre
righe in più.

### 13.5 MVC o MVP?

| | MVC | MVP |
|---|---|---|
| chi legge il Model | la View | il Presenter |
| quante View insieme | tante, sullo stesso documento | una per presenter |
| dopo una modifica | `UpdateViews`: ogni View rilegge | il presenter dice alla sua View che cosa mostrare |
| si prova senza schermo | il Controller | tutto quello che la scheda decide |
| costa | le View vanno avvisate | un'interfaccia per ogni schermo |
| adatto a | documenti: un testo, un disegno | schede, dialog, maschere di un gestionale |

La domanda da farsi: **la View deve rileggere molti dati ogni volta che si disegna?** Un diagramma sì: passare ogni forma attraverso il presenter vorrebbe dire ricopiare il documento nella View. Una scheda no: sono pochi campi, e quello che conta sono
le decisioni.

I due pattern stanno bene insieme. Nel disegnatore di casi d'uso il diagramma è MVC, e la finestra con le proprietà di un item (`ItemDialogs`, capitolo 12) può essere fatta con MVP.

Un programma completo costruito così è `docs/progetti/`: l'albero delle attività di un progetto e il suo Gantt sono due View in MVC, la scheda di un'attività è MVP. Il suo `progetti.arch` importa quelli di `design.arch` e aggiunge un pattern, `LinkedViews`, per due View che si
muovono insieme: hanno in comune che cosa si guarda, e non si conoscono.

## 14. Che cosa si controlla, e da chi

| | chi | |
|---|---|---|
| nomi, ruoli vuoti, campi, chiavi dei deboli, caselle dei concetti | `leggi` | sempre |
| `rule` con uno degli otto verbi, fra classi, moduli ed eventi | `verifica` | sul codice compilato |
| `redef` e `not liskov` non previsti | `verifica` | sul codice compilato |
| `rule` su tabelle (`only BO knows DB`) o con altri verbi (`modifies`) | nessuno | con `verifica` esce `?` |
| `law` | nessuno, da sola | si scrive come func `pure` e si esegue |
| la coppia giusta di `follows` nel programma che gira | nessuno, da sola | si prova con `AttrType` (12.4) |
| che gli ascoltatori rispettino il `modifies` di un evento | `cpl2-verify` | dimostrato |
| i contratti di un'interfaccia nominata da un ruolo | `cpl2 -c`, `cpl2-verify` | chi la implementa ne mantiene i `post` |
| il testo di un concetto | una persona, o un LLM | |

Un `ok` di `verifica` vuol dire che la forma è giusta, non che il codice fa la cosa giusta: `defines Init, Clone` vede che ci sono, non che cosa fanno.

## 15. Come si progetta un'architettura

1. **Partire dai casi veri.** Si prendono due o tre pezzi di programma che si somigliano e si dà un nome a chi partecipa: sono i ruoli.
2. **Per ogni ruolo, chi non deve conoscere.** Le regole più utili sono quasi tutte `A not knows B`.
3. **Scrivere il motivo.** Se non si trova, forse la regola non serve.
4. **Scrivere anche l'occorrenza sbagliata**, con il codice sbagliato, e guardare che la regola dica `NO`. Una regola che non ha mai detto `NO` può non controllare niente. Nel preparare MVC una regola che sembrava ovvia, "il Controller usa il Model", è
   risultata falsa proprio nel caso buono, dove il Controller conosce solo l'interfaccia.
5. **Separare l'idea dalla realizzazione**, con due pattern, quando la seconda dipende dal linguaggio.
6. **Un ruolo, o un concetto?** Se è un pezzo di programma è un ruolo. Se in ogni pezzo dice una cosa diversa è un concetto.
7. **Combinare invece di moltiplicare.** Se servono "debole" e "dettaglio", sono due pattern e non un `DettaglioDebole`.
8. **Davanti a un `redef`, chiedersi chi guida.** Se c'è una gerarchia che ne segue un'altra si scrive `follows`; se non c'è, il `redef` è sospetto.
9. **Scrivere che cosa resta scoperto.** Ogni pattern ha i suoi limiti, e chi lo sceglie deve saperli.

## 16. Cosa non c'è ancora

- Controllare `only A knows B` quando B è una tabella: vuol dire guardare le frasi SQL.
- `modifies` fra ruoli: "la View non modifica il Model" e "solo Salva scrive il numero" si scrivono, ma nessuno le controlla.
- Eseguire le `law` senza riscriverle in cpl2.
- `follows` su un parametro invece che su un attributo.
- Generare il codice che forma le coppie giuste, invece di scriverlo e provarlo.
- Un posto nel pattern per i limiti conosciuti, accanto alle regole.
- I fatti con cui due concetti si parlano (`identifica` e `sensibile` non devono stare nella stessa tabella): oggi sono solo testo.
- Il controllo sul codice per programmi non scritti in cpl2.
