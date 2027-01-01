# Guida: i concetti

Un concetto è un significato con un nome: "codice fiscale", "indirizzo", "chiave". Questa guida spiega solo quelli, con un esempio unico dall'inizio alla fine: uno studio medico, in `docs/architettura/studio/`.
La lingua completa è nella `Guida architetture.md`.

1. [A che cosa serve un concetto](#1-a-che-cosa-serve-un-concetto)
2. [Le tre relazioni](#2-le-tre-relazioni)
3. [Come si sceglie](#3-come-si-sceglie)
4. [Chi controlla che cosa](#4-chi-controlla-che-cosa)
5. [I concetti nell'architettura: `leggi`, `schema`, `verifica`](#5-i-concetti-nellarchitettura)
6. [Dal concetto al codice](#6-dal-concetto-al-codice)
7. [`cpl2 -c`: controllare mentre gira](#7-cpl2--c-controllare-mentre-gira)
8. [`cpl2-verify`: dimostrare senza eseguire](#8-cpl2-verify-dimostrare-senza-eseguire)
9. [Il giro completo](#9-il-giro-completo)

## 1. A che cosa serve un concetto

Il codice fiscale compare in molti punti di un programma, e in ognuno vuol dire una cosa da fare:

| | tabella | scheda | archivio |
|---|---|---|---|
| **codice fiscale** | non esce nelle copie di prova | sedici caratteri, si mostra solo con il permesso | niente in più |

Un concetto è quella riga, scritta una volta sola:

```arch
concept "codice fiscale"("dato personale") for field
  Quello italiano, di una persona.                            -- la definizione: non può mancare

  term cf, codfis                                             -- con che altri nomi lo si trova
  role Scheda    "sedici caratteri, e si mostra solo con il permesso"      -- una casella della riga
end
```

Poi, nelle occorrenze, si dice quali campi lo portano: `field cf "codice fiscale"`.

Le colonne della tabella sono i **ruoli** del pattern (qui `DB`, `Scheda`, `Archivio`). Una casella non può restare vuota: o si scrive `role`, o si eredita, o si scrive `not role Archivio : "motivo"`.

## 2. Le tre relazioni

"Un codice fiscale è un dato personale", "un indirizzo ha un CAP", "il codice fiscale è la chiave dei pazienti" a parole si somigliano, ma dicono tre cose diverse.

| relazione | fra chi | la frase di prova | che cosa passa |
|---|---|---|---|
| **è un** | due concetti | "**ogni** X è un Y, **sempre**" | tutto: caselle, `rule`, `law` |
| **parte di** | due concetti | "un Y **ha** un X" | niente |
| **fa da** | un concetto e un campo di **una** tabella | "**qui** X fa da Y" | niente: è una promessa su quella tabella |

### 2.1 È un

```arch
concept "dato personale" (field f and parts) for field
  Riguarda una persona precisa.

  role DB        "non esce nelle copie di prova"
  role Scheda    "si mostra solo con il permesso"
  not role Archivio : "nessun controllo in piu'"
end
concept "codice fiscale"("dato personale") for field          -- fra parentesi: di che cosa è un caso
  ...
```

È come una classe che deriva: quello che vale per il genere vale per la specie.

- Le **caselle** si ereditano. Se chi deriva riscrive la sua, vale quella nuova. `"codice fiscale"` ha riscritto `Scheda` e ha ereditato `DB` e `Archivio`.
- `rule` e `law` si **sommano**: non si può perderne una.
- Vale **sempre**, in tutte le tabelle. Se viene da dire "sì, però in quella tabella no", non è questa relazione.

### 2.2 Parte di

```arch
concept "indirizzo" (field f) for field
  Dove si trova qualcuno.

  field via, localita                                         -- le parti
  field cap "CAP"                                             -- una parte che è a sua volta un concetto
  ...
```

Un campo `casa "indirizzo"` ha quindi `casa.via`, `casa.localita`, `casa.cap`.

- Il CAP **non eredita niente** dall'indirizzo: un CAP non è un indirizzo, e "completo, o niente" per lui non vuol dire nulla. Ha le sue caselle.
- Fa eccezione chi lo chiede. Se la casa di una persona è un dato personale, lo è anche la via: lo dice `(field f and parts)` nella definizione di `"dato personale"`. Vale per quel concetto, non per tutti.

In `Pazienti` c'è scritto `field casa "indirizzo", "dato personale"`, e `leggi` ne ricava:

```
   field casa: "indirizzo", "dato personale"
   field casa.cap: "CAP", "dato personale"
   field casa.localita: "dato personale"
   field casa.via: "dato personale"
```

### 2.3 Fa da

Una chiave non è un genere di dato. È un mestiere che uno o più campi fanno in una tabella:

```arch
concept "chiave" (field f, ...) for Archiviato                -- per un'intera occorrenza, non per un campo; ... = quanti campi si vuole
  Questi campi, insieme, trovano una riga sola.

  law unica(a, b) a <> b implies a.f <> b.f
  role DB        "unique"
  not role Scheda : "una riga da sola non sa se ce n'e' un'altra"
  role Archivio  "rifiuta la seconda"
end

occurrence Pazienti of Archiviato
  field key := id
  field cf "codice fiscale", "chiave"                         -- che cos'è, e che cosa fa qui
  ...
occurrence Visite of Archiviato
  field key := numero
  field cf "codice fiscale"                                   -- lo stesso dato, ma qui non fa da chiave
```

- Il codice fiscale **resta** un codice fiscale nelle due tabelle; solo in una fa da chiave. Un paziente fa molte visite.
- La promessa può riguardare più campi insieme: `field nome "chiave"(nascita, luogo_nascita)`.
- È anche l'unica delle tre che **non si può controllare su un valore solo**: serve tutta la tabella. Per questo la casella di `Scheda` è `not role`.

## 3. Come si sceglie

Si prova la frase, e ci si fa una domanda:

1. "**Ogni** X è un Y?" Anche nelle tabelle che non ho ancora scritto? → **è un**: `concept "X"("Y")`.
2. "Un Y **ha** un X?" Tolto X, Y resta monco? → **parte di**: `field x "X"` dentro `concept "Y"`.
3. "Dipende dalla tabella?" → **fa da**: il concetto è `for` un pattern, e si scrive nell'occorrenza, accanto al campo.

| la frase | relazione | perché |
|---|---|---|
| una partita IVA è un codice | è un | sempre |
| una partita IVA identifica il cliente | fa da | fra i clienti; fra le fatture no |
| una data di nascita è un dato personale | è un | sempre |
| un periodo ha un inizio e una fine | parte di | nessuna delle due è un periodo |
| il cliente della fattura è un riferimento | fa da | è un riferimento in quella tabella |
| Pisa è in Toscana | nessuna | è fra i valori, non fra i campi: è una `law`, o una tabella |

Lo sbaglio più facile è scrivere **è un** al posto di **fa da**: `concept "codice fiscale"("dato personale", "chiave")`. Direbbe che un codice fiscale è unico dappertutto, anche fra le visite. Qui `leggi` se ne accorge, perché i due genitori
danno ordini diversi:

```
  riga 21: "codice fiscale" / Archivio: lo dicono in due, "dato personale" e "chiave": quale vale?
  riga 21: "codice fiscale" / DB: lo dicono in due, "dato personale" e "chiave": quale vale?
```

## 4. Chi controlla che cosa

I controllori sono cinque, in due gruppi. Il primo gruppo legge l'**architettura**, il secondo il **codice**:

| | legge | risponde a |
|---|---|---|
| `leggi` | il file `.arch` da solo | i concetti sono scritti bene, e non si contraddicono? |
| `schema` | il `.arch` e un database SQLite | le tabelle vere sono come dice l'architettura? |
| `verifica` | il `.arch` e il codice compilato | le classi vere rispettano le `rule`? |
| `cpl2 -c` | il programma, mentre gira | **questa** esecuzione rispetta i contratti e i tipi? |
| `cpl2-verify` | il programma, senza eseguirlo | **tutte** le esecuzioni li rispettano? |

Due cose che confondono:

- **`cpl2 -c` e `cpl2-verify` non sanno che cos'è un concetto**, e non leggono i `.arch`. Controllano `pre`, `post`, `invariant`, tipi. Un concetto arriva fino a loro solo se qualcuno lo scrive nel codice (capitolo 6).
- **`verifica` non è `cpl2-verify`.** `verifica` è un programma cpl2, in `docs/architettura`, che guarda la *forma*: chi conosce chi. `cpl2-verify` è uno strumento della lingua, che guarda i *valori*. Il `-c` nella riga
  `./cpl2 -c --jit docs/architettura/verifica ...` controlla il programma `verifica` mentre lavora, non il vostro.

## 5. I concetti nell'architettura

```sh
./cpl2 -c --jit docs/architettura/leggi docs/architettura/studio/studio.arch concetti      # l'albero
./cpl2 -c --jit docs/architettura/leggi docs/architettura/studio/studio.arch Pazienti      # un'occorrenza, con le caselle
```

```
"dato personale"
   "codice fiscale"   = cf, codfis
"indirizzo"   fatto di via, localita, cap
"CAP"
"chiave"   per Archiviato
```

Le tre relazioni si riconoscono: il rientro è **è un**, `fatto di` è **parte di**, `per` è **fa da**.

**`leggi`** controlla sempre:

| che cosa | l'errore |
|---|---|
| ogni casella è piena, ereditata o rifiutata | `"chiave" / Archivio: nessuno ha detto che cosa fare (Pazienti)` |
| due genitori non danno ordini diversi | `"codice fiscale" / DB: lo dicono in due, ...: quale vale?` |
| le parti nominate esistono | `nessun concetto ha la parte sede.nazione` |
| due concetti che non stanno insieme (`rule "a" not with "b" in DB`) | `Visite: cf ("codice fiscale") con motivo ("sensibile") -- chi ruba la tabella non deve sapere di chi e' la malattia` |
| un campo che sembra un concetto | `forse Visite.cf e' "codice fiscale", e nessuno l'ha detto` |

L'ultimo è un *forse*: un nome può ingannare. Gli altri sono errori.

**`schema`** guarda il database, senza toccarlo. `crea` ne fa uno con qualche sbaglio:

```sh
./cpl2 -c --jit docs/architettura/studio/crea studio.db
./cpl2 -c --jit docs/architettura/schema docs/architettura/studio/studio.arch studio.db
```

```
Pazienti
   in PAZIENTI manca casa.cap
   manca un indice unico su PAZIENTI (CF): e' "chiave"
Visite
   in VISITE manca cf
VISITE
   forse CODFIS e' "codice fiscale", e nessuno l'ha detto
2 tabelle, 0 senza occorrenza. 3 da guardare, 1 forse
```

La prima riga viene da **parte di**, la seconda da **fa da**: sulle visite l'indice unico non è chiesto. È il caso in cui confondere le relazioni costerebbe caro.

**`verifica`** controlla le `rule` dei pattern e quelle scritte dentro i concetti, nelle occorrenze che li usano. Una `rule` di "dato personale" vale anche dove c'è solo "codice fiscale", perché **è un** dato personale. Legge i `.pcd`, quindi prima si compila:

```sh
./cpl2-comp docs/architettura/studio/pazienti.cpl docs/architettura/studio/visite.cpl
./cpl2 -c --jit docs/architettura/verifica docs/architettura/studio/studio.arch docs/architettura/studio
```

```
Pazienti of Archiviato
   ok   Scheda not knows Archivio
   ok   Archivio defines Aggiungi
Visite of Archiviato
   ok   Scheda not knows Archivio
   ok   Archivio defines Aggiungi
```

Una regola di un concetto esce con il suo nome. Se in `"dato personale"` si scrivesse `rule Scheda not defines valore_in_chiaro`, comparirebbe sia in Pazienti sia in Visite:

```
   ok   Scheda not defines valore_in_chiaro   (da "dato personale")
```

`ok` vuol dire che `Aggiungi` c'è, non che rifiuti davvero la seconda riga. **Nessuno di questi tre controlla il testo di una casella**, tranne `"unique"`, che `schema` capisce. Per gli altri serve il codice.

## 6. Dal concetto al codice

Ogni relazione ha un suo posto naturale in cpl2:

| relazione | nel codice | nell'esempio |
|---|---|---|
| **è un** | una classe che deriva: eredita i `post` e gli invarianti | `class CodiceFiscale(DatoPersonale)` |
| **parte di** | un attributo, con un tipo suo | `var Cap cap` dentro `Indirizzo` |
| **fa da** | un `pre` di chi ha tutte le righe | `Pazienti.Aggiungi` |

```cpl2
class DatoPersonale
  var str! valore
  proc Init(str! valore)
    this.valore := valore
  end
  func str! Mostra(bool! permesso) pure
    post permesso or result = "***" : "si mostra solo con il permesso"
    result := iif(permesso, valore, "***")
  end
end
class CodiceFiscale(DatoPersonale)                -- E' UN: eredita la promessa di Mostra
  invariant valore.Len = 16 : "sedici caratteri"
end

type str! with this.Len = 5 Cap
class Indirizzo
  var str! via
  var str! localita
  var Cap cap                                     -- PARTE DI: un attributo
  invariant via <> "" and localita <> "" : "completo, o niente"
  ...
class Pazienti
  var dict[Paziente]! righe := {}
  proc Aggiungi(Paziente! p)
    pre not righe.Has(p.cf.valore) : "chiave: questo codice fiscale c'e' gia'"      -- FA DA: lo sa solo l'archivio
    righe[p.cf.valore] := p
  end
end
```

Le caselle dell'architettura sono diventate contratti, quasi con le stesse parole. È il modo di scegliere quale contratto usare:

| la casella dice | contratto |
|---|---|
| com'è fatto un valore ("cinque caratteri") | tipo con `with` |
| che cosa vale sempre per un oggetto ("completo, o niente") | `invariant` |
| che cosa serve prima di un'operazione ("rifiuta la seconda") | `pre` |
| che cosa si ottiene ("i numeri non saltano") | `post` |
| una `law` del concetto | una `law` di cpl2, con `test` (capitolo 7) |

**Il passaggio lo fa una persona, e nessuno strumento controlla che sia completo.** Nell'esempio manca qualcosa: l'architettura dice che anche `id` è una chiave, ma `Aggiungi` guarda solo `cf`. Due pazienti con lo stesso `id` passano, e nessuno dei
cinque controllori lo dice. Le caselle stampate da `leggi ... Pazienti` sono l'elenco da scorrere quando si rilegge il codice.

## 7. `cpl2 -c`: controllare mentre gira

`./cpl2 prog` esegue e basta. `./cpl2 -c prog` esegue e, in ogni punto in cui c'è una promessa, guarda se è mantenuta. Se non lo è si ferma, con la riga.

`studio/prova.cpl` prova a rompere i concetti uno alla volta:

```sh
./cpl2 -c --jit docs/architettura/studio/prova
```

```
codice fiscale corto: CodiceFiscale: invariant: sedici caratteri
cap di tre cifre: cap: value 561 is not compatible with type str! with(...)
indirizzo senza via: Indirizzo: invariant: completo, o niente
due pazienti uguali: pre: chiave: questo codice fiscale c'e' gia'
due visite dello stesso paziente: nessuno se n'e' accorto
```

L'ultima riga è giusta: fra le visite il codice fiscale non fa da chiave. Senza `-c` lo stesso programma risponde "nessuno se n'e' accorto" in tutti e cinque i casi.

| che cosa controlla | quando | solo con `-c` |
|---|---|---|
| i **tipi** dichiarati, compresi quelli con `with` | a ogni assegnazione, parametro e risultato | sì |
| una variabile `T!` letta prima di avere un valore | alla lettura; per gli attributi anche alla fine di `Init` | sì |
| `pre` | all'ingresso | sì |
| `post`, e quelli **ereditati** | all'uscita | sì |
| `assert`, `assume`, invarianti di ciclo | dove sono scritti | sì |
| `invariant` di classe | dopo la costruzione, dopo un metodo chiamato da fuori, dopo una scrittura da fuori | sì |
| gli stati (`with` nelle classi, `state`) | alla chiamata, alla scrittura | sì |
| `law` e `test` del programma principale | quando si incontra il `test` | sì |
| overflow, divisione intera per zero, indice fuori dai limiti, chiave che manca, `nil` in un conto | all'operazione | no, sempre |
| la dichiarazione di una classe: interfaccia incompleta, firma cambiata, nomi in conflitto | alla fine della classe | no, sempre |

**È un, in pratica.** Una classe `Nome(DatoPersonale)` che riscrive `Mostra` e restituisce il valore anche senza permesso si ferma sulla promessa della *base*, anche se non l'ha riscritta:

```
pazienti:8: der.Nome.Mostra does not keep the post of pazienti.DatoPersonale.Mostra: si mostra solo con il permesso
```

**Il limite**: `-c` vede solo quello che succede in quella esecuzione. Un caso che nessuno prova non esiste. `studio/numeri.cpl` è sbagliato apposta:

```cpl2
func int! Successivo(int! ultimo) pure
  pre 0 <= ultimo and ultimo < 1000000
  post result = ultimo + 1 : "i numeri non saltano"
  result := iif(ultimo = 99, 1, ultimo + 1)
end
law Successivo.cresce(int! n) Successivo(n) > n
test Successivo for each [0, 1, 7, 250]
test Successivo(41) = 42
? Successivo(7)
```

```
$ ./cpl2 -c docs/architettura/studio/numeri
8
test: 2 passed, 0 failed
```

Tutto bene. Fino alla centesima visita.

## 8. `cpl2-verify`: dimostrare senza eseguire

`cpl2-verify` legge lo stesso programma compilato e non lo esegue. Per ogni promessa si chiede: **esiste un valore con cui è falsa?**

```
$ ./cpl2-verify docs/architettura/studio/numeri
numeri:4: post refuted
  counterexample: ultimo = 99
verify: 3 proved, 1 refuted, 0 not proved
```

Ha trovato il 99 da solo. Tolto l'`iif`, risponde `4 proved, 0 refuted`: vale per tutto il milione di valori ammessi dal `pre`.

Usa le stesse promesse di `-c`, più gli errori che fermerebbero comunque il programma. Per ognuna dà un esito:

| esito | vuol dire | che cosa fare |
|---|---|---|
| `proved` | nessun valore la rompe (in un programma eseguito con `-c`) | niente; si vede solo con `--all` |
| `proved assuming ...` | vero, se valgono cose che non ha dimostrato lui: le `law`, i valori degli attributi, i contenitori | quasi niente; si vede solo con `--all` |
| `refuted` | ha trovato i valori che la rompono, e li scrive | c'è un errore: si corregge il codice, o si aggiunge il `pre` che manca |
| `not proved` | non ci riesce | **non** vuol dire sbagliato: si guarda |

Le promesse che controlla più spesso:

| riga | domanda |
|---|---|
| `post`, `assert`, `invariant of C` | quello che ho scritto è vero? |
| `pre of f` | chi chiama `f` rispetta il suo `pre`? Si controlla in ogni chiamata |
| `post of C.m`, `pre wider than C.m` | chi deriva da `C` mantiene le sue promesse? |
| `type of x`, `value of C.x`, `use of x` | il valore è del tipo giusto, e c'è? |
| `operand`, `overflow`, `division by zero`, `index`, `key` | l'operazione può fermare il programma? |
| `class C`, `import q`, `name x`, `member x of C` | i nomi e le dichiarazioni sono a posto? |

L'elenco completo è in `docs/verify in cpl2.md`, capitolo 3.

**Che cosa gli riesce.** È forte su interi, bool, `nil`, tipi, classi e stati. Il testo quasi non lo guarda, e in un concetto il testo è frequente:

```
$ ./cpl2-verify docs/architettura/studio/pazienti
pazienti:8: post not proved
  possible counterexample: permesso = false, this.valore = <other value>
pazienti:26: invariant of Indirizzo not proved
  possible counterexample: via = <other value>, localita = <other value>, cap = <other value>
verify: 17 proved (1 assuming attributes, 2 assuming containers), 0 refuted, 2 not proved
```

Sono due casi diversi:

- la prima promessa è **vera**, ma dipende dal testo `"***"`, che `verify` non segue;
- la seconda **può davvero fallire**: nessun `pre` vieta a chi costruisce un indirizzo di passare una via vuota. È la riga "indirizzo senza via" del capitolo 7.

Invece su `studio/visite.cpl`, che conta, la promessa "i numeri non saltano" è `proved`. Resta un `overflow not proved`: dopo nove miliardi di miliardi di visite.

## 9. Il giro completo

| | `cpl2 -c` | `cpl2-verify` |
|---|---|---|
| esegue il programma | sì | no |
| guarda | i valori di questa volta | tutti i valori possibili |
| se non dice niente | è andata bene questa volta | è dimostrato |
| se segnala | è un errore certo | `refuted`: errore; `not proved`: da guardare |
| testi, date, decimali, contenitori | tutto | poco |
| `chiave`, cioè "fa da" | sì, quando arriva il doppione | di solito no: dipende da che cosa c'è nell'archivio |

Si completano: quello che `verify` dimostra non serve più provarlo, quello che lascia `not proved` è l'elenco delle prove da scrivere.

1. Si scrive il concetto: definizione, relazione, caselle. → `leggi`
2. Si confronta con le tabelle. → `schema`
3. Si scrivono le classi, e ogni casella diventa un contratto. → si rilegge: questo passo non lo controlla nessuno
4. Si compila, e si guarda la forma. → `verifica`
5. Si cercano i casi che rompono le promesse. → `cpl2-verify`
6. Per i `not proved` si scrivono prove, e si eseguono. → `cpl2 -c`

| relazione | `leggi` | `schema` | `cpl2 -c` e `cpl2-verify` |
|---|---|---|---|
| **è un** | caselle ereditate, ordini diversi, `not with` | colonne che sembrano quel concetto | promesse e invarianti ereditati |
| **parte di** | le parti esistono | una colonna per parte | il tipo dell'attributo, l'invariante dell'intero |
| **fa da** | quanti campi, e su quale pattern | indice unico | il `pre` dell'archivio |
