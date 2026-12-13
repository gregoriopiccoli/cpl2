# Design: costanti di classe

## Context

- Nel corpo di una classe `var T x := e` emette `VAR x` nel corpo e sposta `<e> STORE x POP` in
  `campi.init` (change inizializzatori-attributi): l'espressione gira **per istanza**, prima di
  `Init`, compilata come il corpo di un metodo (`varInitApri` apre uno scope di funzione).
- `const` emette `VAR_STORE k` + `CONST k`; `CONST` marca `FLAG_COSTANTE` nel layout del contesto
  corrente. Oggi `constApri` rifiuta `const` in uno scope di classe.
- Gli `enum` di classe e i metodi sono già "costanti di classe": il valore sta nello slot della
  classe, il bit costante nel layout della classe, condiviso dalle istanze (`prepara(c->layoutProprio())`).
  `instanceObj::loadDirect` materializza un membro copiandolo dallo slot della classe alla stessa
  posizione; `instanceObj::storeDirect`, il colpo di cache di `STOREX` e `contextObj::store` (per
  `C.k :=`) controllano già il bit. `expandBaseClasses` copia valore e bit alle derivate e rifiuta
  un attributo ridefinito.
- Nel compilatore lo scope di classe ha `cost`; `controllaAssegnabile` in un metodo rifiuta un nome
  non locale che sta nel `cost` della classe che lo racchiude (oggi metodi ed enum).

## Goals / Non-Goals

**Goals:**
- `const` nel corpo di una classe come costante della classe, valore solo nella dichiarazione.
- Nessun pcode nuovo, nessuna modifica all'interprete né a `verify`, nessun costo a runtime.

**Non-Goals:**
- Campi costanti per oggetto fissati da `Init` (la lettura B di `deptypes.cpl` §2).
- Ridefinire una costante in una classe derivata.
- `this.k :=` rifiutato dal compilatore (oggi non lo è neanche per i metodi: lo prende il runtime).
- `const` profondo.

## Decisions

### D1. Il valore si calcola nel corpo della classe, non in `campi.init`

In `varInitApri`, quando lo scope in cima è una classe e la lista è `const`, non si apre
l'intervallo dell'inizializzatore: l'espressione resta nel corpo della classe e `varInitChiudi`
prende il ramo normale, `VAR_STORE k`, `scopeDichiara`, `costanteDichiara` (`CONST k` e il nome nel
`cost` dello scope di classe). `classcmd ::= vardecl EOL` emette il `POP` come per `var`.

```
class C                      CLASS C
  const int MAX := 100       INT_TYPE, INT_CONST 100, VAR_STORE MAX, CONST MAX, POP
end                          ENDCLASS
```

A runtime `VAR_STORE` dichiara `MAX` nella classe in costruzione con valore e tipo, `CONST` marca
la posizione nel layout della classe. Le istanze leggono `100` alla materializzazione.

*Alternativa scartata:* lasciarla in `campi.init` (un valore per istanza). Ogni istanza
ricalcolerebbe lo stesso valore, il valore da `C.k` sarebbe `nil`, e la scrittura di
`campi.init` cadrebbe su uno slot già costante: servirebbe la regola "prima scrittura ammessa", che
è il caso escluso.

### D2. L'espressione si compila nello scope della classe

Senza lo scope di funzione dell'inizializzatore, i nomi si emettono come in un corpo di classe:
`LOAD` per nome (gli altri `const` della classe, i nomi del modulo: `classObj::load` sale al
`superlevel` durante la costruzione), `LOAD_PARTIPO` non serve (un parametro di tipo è un membro
della classe in costruzione). Non finiscono in `CLASSUSE` (non è un metodo: non blocca nomi).
`this` resta l'errore di compilazione del corpo di classe. Gli attributi `var` lì valgono `nil`
(lo slot della classe ha `VAR`): documentato, non rifiutato.

### D3. Le regole d'uso vengono dai meccanismi esistenti

- `MAX := 5` in un metodo, `Init` compreso: `controllaAssegnabile` (nome nel `cost` della classe).
- senza valore: `varSenzaValore` (`constant 'k' needs a value`), come al modulo.
- `c.MAX :=`, `this.MAX :=`, `D().MAX :=`, `C.MAX :=`: bit nel layout, `MAX: a constant cannot be
  assigned`.
- `local`: `varLocaleChiudi` emette `LOCAL` dopo `CONST`, come per `var`.
- una derivata con lo stesso nome: l'errore esistente di `expandBaseClasses` per gli attributi.

### D4. Dentro un `with` di classe è un errore con un messaggio suo

`varInitApri` dà già un errore per un attributo inizializzato dentro un `with`; per una `const` il
messaggio diventa `a class constant cannot be inside a with` (una costante non dipende dallo stato
e non ha scritture da guardare).

### D5. Nessun cambio di versione del p-code

Il p-code nuovo usa `VAR_STORE`/`CONST` già esistenti, in una posizione (corpo di classe) dove un
`.pcd` di una versione precedente non li contiene mai, perché il compilatore lo rifiutava. I
sorgenti che compilavano danno lo stesso p-code.

## Risks / Trade-offs

- [Un `VAR_STORE` nel corpo di classe non è mai stato provato] → Il prototipo gira: lettura da
  classe, istanza, metodo, derivata, generica, `Dict`, `local`, scritture rifiutate. Le fixture lo
  fissano.
- [Una costante che legge un attributo `var` vale `nil`] → Documentato; rifiutarlo richiederebbe
  di distinguere nel compilatore attributi e costanti nelle espressioni del corpo.
- [Costanti per oggetto chieste più avanti] → Restano possibili come forma diversa (un `const`
  senza valore assegnato in `Init`), che oggi è un errore: nessuna ambiguità introdotta adesso.
