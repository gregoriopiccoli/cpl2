# Design: le scritture nei contenitori in verify

## Context

L'interprete (vedi `AGENTS.md`, "Type model" e "Constants"): un array o un dict ha un `marchio`,
`nullptr` = aperto; un contenitore aperto è marcato **una volta per sempre** quando incontra uno slot
tipizzato (`adattaTipo`: nomi, parametri, `result`, argomenti e risultati dei built-in) con il primo
candidato in cui entrano tutti i suoi elementi; un contenitore già marcato memorizzato in uno slot più
largo **resta** con il suo marchio. Un costruttore tipizzato (`array[int](...)`) costruisce un
contenitore marcato. Le scritture passano per `elemento()`: con `-c` l'elemento deve entrare nel tipo
del marchio (`array[int]: value x is not compatible with type int`). Il `const` profondo (`CONST`,
`STORE_INIT` di un attributo costante) congela il valore e tutto ciò che contiene; un contenitore
congelato non si marca più; le scritture sono errori anche senza `-c`.

`verify.cpp`: `Val::dich` (un limite superiore del marchio: il tipo dello slot da cui il valore è
stato letto), `Val::elementi` per un letterale appena costruito (lasciati cadere da `segnaClasse` quando
il valore si memorizza), `indicizza` per `SLICE`/`STORESLICE` (indice, lunghezza, chiavi),
`chiamataBuiltin` per `Append`/`Insert`/`Remove`/`Clear` (versione dello stato, lunghezze), le ipotesi
segnalate sugli attributi (`Ctx::ipotesiAttributi`, `proved assuming attributes`).

## Goals / Non-Goals

**Goals:** gli obblighi `type of element` e `modifiable`, con `refuted` solo per errori certi e
`proved` solo con ipotesi segnalate quando il marchio o il congelamento non sono noti.

**Non-Goals:** il valore degli elementi, i contenitori aperti, le tuple, `MULTISTORESLICE`, la
marcatura nelle unioni.

## Decisions

### D1. Il marchio di un valore

`Val` porta `marchio` (un `TipoS`, vuoto se ignoto) e `marchioEsatto`:

- un letterale (`ARRAY`, `DICT`) o una comprensione: aperto; memorizzato in uno slot tipizzato con un
  tipo contenitore del suo genere (`VAR_STORE`, `STORE*`, argomento di una chiamata risolta, `result`),
  il suo marchio diventa **esattamente** il primo candidato del tipo dello slot (in un'unione: il primo
  candidato in cui entrano gli elementi noti; se non si decide, ignoto). La stessa identità (`Val::id`)
  memorizzata in più slot porta lo stesso marchio: si registra per identità (`Ctx::marchi[id]`), così una
  copia locale lo conosce;
- un costruttore tipizzato (`ARRAY_TYPE ... CALL`): esatto, il tipo del costruttore;
- un valore letto da uno slot di tipo `array[T]`/`dict[T]` di cui non si sa altro: marchio `array[T]` o
  un sottotipo (limite superiore, `dich` di oggi);
- `Keys()` è `array[str]`, `Values()`/`ToArray()` `array[any]`: esatti (l'interprete li marca).

### D2. L'obbligo `type of element`

Su una scrittura di un elemento (`STORESLICE` su `#array`/`#dict`, `Append(v)`, `Insert(i, v)`, e
`d[k] := v`) l'obbligo, solo con un marchio noto (esatto o limite):

- **esatto**: `ok` = il valore entra nel tipo degli elementi (`entra`, con la promozione int -> float);
  confutabile;
- **limite superiore `array[T]`**: `cattivo` = il valore non entra in `T` (non entra in nessun
  sottotipo: certo); `ok` = entra in `T`, ma come **ipotesi segnalata** (il marchio è `T`): senza
  ipotesi `not proved`, con le ipotesi sui contenitori `proved assuming containers`.

Nessun obbligo su un contenitore aperto o di marchio ignoto (l'interprete non controlla un aperto;
uno ignoto resta un buco, scritto in "Cosa non c'è ancora").

Il nome dell'obbligo è `type of element` (il messaggio dell'interprete nomina il tipo del marchio, non
una variabile).

### D3. Il congelamento

`Val::congelato`: sì, no, ignoto.

- **sì**: il valore di uno slot dopo `CONST` (una costante locale, di modulo, `costModulo`), un
  attributo costante (`STORE_INIT` di un nome dichiarato con `const`), un elemento letto (`SLICE`) da un
  contenitore congelato, un attributo letto da un'istanza congelata;
- **no**: un valore costruito nell'unità (letterale, costruttore, comprensione, `C()`, `Clone()`) che non
  è passato da `CONST`/`STORE_INIT`: registrato per identità (`Ctx::congelati[id]`), perché congelare
  un'identità congela tutti gli alias;
- **ignoto**: tutto il resto (parametri, risultati di chiamate, attributi non costanti, letture da un
  contenitore non congelato).

### D4. L'obbligo `modifiable`

Su ogni scrittura in un contenitore (`STORESLICE`, `Append`, `Insert`, `Remove`, `Clear`) e su `o.x :=
v` / `STOREX` su un'istanza: `congelato` sì -> `refuted` (certo); no -> ovvio (non elencato); ignoto ->
`ok` come **ipotesi segnalata** (`proved assuming containers`). L'obbligo si registra prima di `type of
element`, come l'interprete controlla prima il congelamento.

### D5. Le ipotesi sui contenitori

Un terzo insieme di ipotesi segnalate, accanto a leggi e attributi: `Ctx::ipotesiContenitori`. Si
interroga come gli altri (prima senza, poi con), e il riepilogo diventa `verify: <p> proved (<l>
assuming laws, <a> assuming attributes, <c> assuming containers), ...` (solo le parti non zero); le righe
`proved assuming containers` sono nascoste senza `--all`.

Alternativa scartata: `not proved` visibile per marchio e congelamento ignoti (come `index` e `key`).
Ogni `a.Append(x)` su un parametro darebbe due righe `not proved`, in quasi ogni programma: rumore che
nasconde le righe utili. Un `refuted` resta sempre visibile. **Da confermare con il proprietario.**

Alternativa scartata: mettere queste ipotesi in `assuming attributes`. Non riguardano gli attributi, e
chi legge il riepilogo deve sapere che cosa è stato assunto.

## Risks / Trade-offs

- [Un'ipotesi falsa] → un `proved assuming containers` può essere sbagliato (un parametro congelato,
  un marchio più stretto): lo dice il nome, come per le leggi.
- [Rumore nei `.ver`] → le nuove righe sono soprattutto `proved assuming containers`, nascoste senza
  `--all`; i `.ver` (fatti con `--all`) cambiano molto: si rivedono con il `verify` di prima.
