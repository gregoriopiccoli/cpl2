# Design: nomi dichiarati costanti

## Context

Motivazione: `proposal.md`. Requisiti: `specs/constant-variables/spec.md`. Il meccanismo è quello di
`variabili-const` (`openspec/specs/constant-variables/spec.md`, `AGENTS.md` "Constants run"): bit
per posizione nel `layout` (`marcaCostante`, `costanteSlot`), lista `scope::cost` nel compilatore,
controlli a runtime solo sui percorsi per nome, `STOREX` (anche sul colpo di cache), `LOADREF`,
`FROM`. L'invariante è che nessuna scrittura per posizione raggiunge una costante.

Dove si dichiarano oggi i nomi:
- interprete: `makeProcOrFunc` (`context->add(value,ft,q)`, per `FUNC`/`PROC`, anche nel corpo di
  una classe), `pcodeClass` (`context->add(value,theNil,c)`), `pcodeTypeDecl`, `pcodeEnum`,
  `pcodeImport` (il simbolo); `classObj::expandBaseClasses` copia i membri della base con
  `aggiungi`;
- compilatore: `funcname`/`procname`/`classname` (`scopeDichiara`), `emitTipoAlias`, `emitEnum`,
  `importid_list`.

Un percorso di scrittura che `variabili-const` non toccava: `instanceObj::storeDirect`, usato
quando un metodo scrive un nome nudo che è un membro (`methVars::store` → `inst->storeDirect`). Va
dritto a `storeSlot`. Prima non serviva un controllo, perché una classe non può avere attributi
`const`.

## Goals / Non-Goals

**Goals:**
- Stesse regole e stessi messaggi di `const`, nessun pcode nuovo, p-code invariato.
- `fib(22)` e le chiamate di metodo invariati.

**Non-Goals:**
- Attributi costanti, `event`, `abstract`.
- Errori di compilazione per i metodi ereditati da un'altra classe (il compilatore non conosce le
  basi): li copre il runtime.

## Decisions

### D1. I pcode di dichiarazione marcano da sé

Dopo `add`, `makeProcOrFunc`, `pcodeClass`, `pcodeTypeDecl`, `pcodeEnum` e `pcodeImport` chiamano
`marcaCostanteNome(intern)` (= `marcaCostante(posizioneDi(intern))`). Una prima versione con un
aiuto `dichiaraCostante` che chiamava `add` lasciava `add` con meno chiamanti diretti, e gcc lo
inlinava in `initParms`: +0,7% di `Ir` su `fib(22)` (misurato). Per questo le chiamate ad `add`
restano nei pcode. Nessun
`CONST` emesso: il nome di una dichiarazione è sempre costante, quindi lo sa il pcode stesso.
Questo vale anche per i `.pcd` vecchi, ed è il BREAKING della proposta.

*Alternativa scartata:* far emettere al compilatore un `CONST f` dopo ogni dichiarazione. Cambia
il p-code di tutte le fixture e non aggiunge informazione.

### D2. Ereditarietà: il bit segue il membro

Il corpo di una classe gira nel contesto della classe, quindi `FUNC m` marca la posizione di `m`
nel layout proprio della classe. Le istanze usano quel layout (`prepara(c->layoutProprio())`),
quindi il bit vale per ogni istanza senza fare altro. In `expandBaseClasses` un membro ereditato
(`aggiungi(k, ...)` per un nome nuovo) copia il bit della base:
`if (d->costanteSlot(i)) marcaCostante(posizioneDi(k))`. Un metodo ridefinito nella derivata è
già costante per D1.

### D3. Il controllo in `instanceObj::storeDirect`

`m := nil` in un metodo di una classe derivata, con `m` ereditato, passa da `storeDirect`. Il
controllo `if (costanteSlot(pos)) erroreCostante(intern)` va lì, dopo la posizione e prima di
`storeSlot`. `storeDirect` è anche il percorso di `x := x + d` sugli attributi: si paga una lettura
di byte per ogni scrittura di attributo per nome, che fa già una ricerca nella mappa. Si misura
(spec) e si documenta. Le chiamate non passano da qui.

*Alternativa considerata:* controllare solo alla materializzazione. Non basta: anche una lettura
materializza lo slot di un metodo, quindi una scrittura successiva non passerebbe più di lì.

### D4. Compilatore: le dichiarazioni entrano in `scope::cost`

`funcname`, `procname`, `classname`, `emitTipoAlias`, `emitEnum` e `importid_list` chiamano, oltre
a `scopeDichiara`, l'aggiunta a `cost` dello scope in cima. Al livello del modulo e nei corpi le
regole di `controllaAssegnabile`/`controllaStoreX` valgono così come sono. In uno scope di classe
(metodi, enum di classe) `cost` raccoglie i membri costanti, e `controllaAssegnabile` impara un
caso in più: in un metodo (`scopeInMetodo`), un nome che non è locale e che è nella `cost` della
classe che contiene il metodo è un errore. Il nome è un membro della classe stessa: i nomi
bloccati impediscono che sia un nome del modulo.

Nota: oggi `funcname` dichiara il nome **prima** di aprire lo scope della funzione, quindi nel
corpo di `f` il nome `f` è dello scope esterno. Va bene: `f := ...` nel corpo di `f` è un errore,
come deve essere.

## Risks / Trade-offs

- [Un programma che usava una func come variabile (callback riassegnata) smette di funzionare] →
  Nessuna fixture lo fa. La forma giusta è `var (int: int) cb := f`, poi si riassegna `cb`.
- [Il controllo in `storeDirect` rallenta la scrittura degli attributi] → Misurato e
  documentato. Se pesa, si può evitare portando i metodi fuori dagli slot assegnabili, ma è
  un'altra change.
- [`inserisciClassUse`/nomi bloccati e il nuovo caso del compilatore nei metodi] → Il caso guarda
  solo i membri costanti della classe stessa, quindi un nome di modulo non c'entra.

## Migration Plan

Nessuna per i sorgenti delle fixture. Un `.pcd` vecchio che riassegna uno di questi nomi fallisce
a runtime con `f: a constant cannot be assigned`.
