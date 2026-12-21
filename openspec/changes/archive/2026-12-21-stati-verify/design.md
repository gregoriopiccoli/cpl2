# Design: gli stati delle classi in verify

## Context

Vedi proposal.md - Why. Quello che c'è già in `verify.cpp`:

- ogni funzione nascosta `with.<k>` di una classe è un'unità (`C.with.<k>`), verificata come un metodo
  con `result` di tipo `bool`; `CLASS_WITH "<k> <genitore> <riga> [Nome]"` e `GUARD "<k> <nomi>"` sono
  no-op in `passo()`, `STATE_PRE "<Classe> <k> <metodo>"` ha solo una riga in `effetto()` (opaco) ed è
  parte della testa (`testaFine`);
- `leggiClassi` registra il nome di uno stato come un attributo costante e `guardato` sugli attributi;
- i valori degli attributi sono funzioni dell'identità e della versione (attributi-verify); in un
  metodo `this` è `thisLegato`; `chiamataRisolta(g, arg, qui, targs, &ricevente)` riesegue testa e coda
  di un metodo con `this` legato;
- le leggi si eseguono su una copia (`istanziaLeggi`, `modoLegge`: nessun obbligo registrato).

L'interprete: `classObj::statoVale(k, ist)` valuta la catena dalla più esterna e dà il primo `k` falso;
`STATE_PRE` controlla solo all'ingresso (messaggio sulla riga della dichiarazione del metodo); una
ridefinizione protetta di un metodo ereditato è un errore a `ENDCLASS`, una non protetta è sempre
ammessa; `statoType::contieneValore` = la classe più la catena; un attributo protetto si scrive solo
nello stato del suo `GUARD`.

## Goals / Non-Goals

**Goals:** le cinque cose della proposta, con la garanzia di `proved` (con `--typecheck`) intatta.

**Non-Goals:** classi generiche e di altri moduli, vincoli dei generici, transizioni dichiarate,
metodi presi come valori, `inherited`, il restringimento del tipo delle variabili.

## Decisions

### D1. La tabella degli stati

`leggiClassi` legge da `CLASS_WITH` per ogni classe gli stati `k -> {genitore, riga, nome, unità
C.with.<k>}`; il nome diventa un membro di genere **stato** (non più un attributo: niente `atK`, niente
`type of`); da `STATE_PRE` il `k` di ogni metodo protetto; da `GUARD` il `k` di ogni attributo
protetto. `tabellaClasse` porta tutto con l'`origine` (gli stati si ereditano: il nome di uno stato di
`A` letto su una `B` è lo stato di `A`). `VERIFY_UNITA=1` stampa gli stati.

### D2. Valutare la catena

`catena(cls, k, ricevente)` dà un `Val` `bool` (con `approx`): per ogni stato dalla radice a `k`
esegue il corpo dell'unità `with.<j>` in un `Esec` figlio (come le leggi: `modoLegge`, nessun obbligo
registrato; un errore certo chiude il cammino) con `haThis`/`thisLegato` = ricevente, lo stato del
padre copiato (versione, attributi, variabili del modulo), e prende `result` come `ite` sui cammini
vivi; la catena è l'`and` dei risultati. Si assume che la condizione non dia errori: i suoi errori sono
gli obblighi della sua unità, e a runtime fermerebbero il programma prima del punto che ci interessa.

- Se il figlio chiama `effetti()` (una chiamata opaca nella condizione), il padre subisce gli stessi
  effetti dopo la valutazione e il risultato è approssimato.
- Profondità: la valutazione conta come un livello di chiamata (limite 3 condiviso); un'unità
  `with.<j>` già in valutazione sulla pila dà un `bool` nuovo approssimato (l'interprete non termina).
- Memorizzazione per (classe, k, id del ricevente, versione) dentro un cammino, perché la stessa catena
  si valuta spesso più volte (pre, predicato, tipo).

Alternativa scartata: tradurre la condizione in una formula una volta per classe (una funzione SMT
dello stato). Le condizioni chiamano funzioni pure e leggono attributi attraverso versioni diverse:
rieseguire il codice riusa tutto quello che c'è.

### D3. L'ipotesi all'ingresso

In `M_UNITA`, `STATE_PRE` nella testa del metodo assume la catena su `thisLegato` come fatto del
cammino (`assumi`). È corretto: l'interprete la controlla prima di eseguire il corpo, comunque il
metodo sia chiamato. In `M_TESTA` (la testa rieseguita a una chiamata risolta) `STATE_PRE` è
l'obbligo D4.

### D4. L'obbligo `state of C.m`

`C` è la classe che dichiara il metodo (`origine`), come per `pre of`. `ok` = la catena; il messaggio
dei controesempi è quello dell'interprete, `m: the instance is not in state m.C.Nome` (o `the with
state of line <n>`).

- **Ricevente esatto** (`LOADX m` su un'istanza esatta, già risolto da chiamate-metodi-verify): la testa
  rieseguita incontra `STATE_PRE` e registra l'obbligo; può essere `refuted`.
- **Ricevente non esatto** (un parametro, un attributo, `this`, `m()` nudo): la chiamata resta opaca
  (decisione di chiamate-metodi-verify), ma prima degli effetti si registra lo stesso obbligo con
  `cattivo` = `false`. Corretto: le versioni del metodo raggiungibili sono quella della classe
  dichiarante (stessa catena) o una ridefinizione non protetta (nessun controllo), perché una
  ridefinizione protetta è vietata; quindi catena vera = la chiamata passa (`proved`), catena falsa =
  forse no (`not proved`).
- Un metodo preso come valore, `inherited`, la chiamata qualificata: opachi come oggi.

### D5. Il predicato

`LOADX Nome` su un'istanza (esatta o no) di una classe del modulo con tabella certa, dove `Nome` è uno
stato, dà la catena (non nil, nessun effetto proprio); `LOAD Nome` nudo in un metodo la dà su
`thisLegato`. `o.Nome := v` è già `member Nome of C refuted` (costante).

### D6. Il tipo

`LOADX Nome` su una classe (`Val::classe`) e la sua valutazione in `valutaTipi` danno un tipo `T_CLS`
della classe con `TipoS::stato = k` (genere `stato`). Il controllo (`entra`, `appartieneS`) è quello
della classe più la catena; un valore di classe ignota ma non esclusa resta sconosciuto come oggi.
Usi: `type of x` (con `-c` l'interprete esegue la catena), `is` e `switch type` (regola di `is`: nil
no), un parametro (ipotesi all'ingresso: nil o nella classe e nella catena), `sottotipoCerto` (`C.S1 ≤
C.S2` se `S1` è annidato in `S2`, `C.S ≤ C`, e verso le basi della classe). Gli stati nei vincoli dei
generici restano fuori (i generici con vincoli non sono risolti).

### D7. Gli attributi protetti

Una scrittura di un attributo con `GUARD k` (`STOREX`, `STORE` nudo in un metodo) registra l'obbligo
`state for x` con `ok` = la catena di `k` sul ricevente **prima** della scrittura (come
`instanceObj::controllaGuardia`), messaggio `x: the instance is not in state ...`. Poi la scrittura
segue le regole di attributi-verify, ma un attributo protetto non è più per questo una scrittura "come
una chiamata": è precisa se il ricevente lo permette e la valutazione della catena non ha eseguito
chiamate opache. `STORE_INIT` non riguarda gli attributi protetti (non hanno inizializzatori).

### D8. Esattezza e controesempi

Gli obblighi di stato seguono le regole comuni: `refuted` solo su un cammino e valori non
approssimati (catena esatta: attributi d'ingresso esatti, nessuna chiamata opaca); il controesempio
mostra gli attributi letti (`p.dati = ...`, `this.aperto = false`). `controesempi.cpl` esegue ogni
caso `refuted` e deve fermarsi con il messaggio dell'interprete.

### D9. Quello che è servito oltre il piano

- **Costruzione nota.** Senza i valori iniziali un'istanza appena costruita ha attributi qualunque e
  nessuno scenario `refuted` si poteva confutare. `C()` di una classe senza `Init` (nemmeno nelle basi)
  i cui valori iniziali sono tutti letterali scalari scrive quei valori con precisione. Gli scenari
  `refuted` usano quindi `Conto` (`var int saldo := 0`) invece di `Pila` (`dati := []` non è un
  letterale scalare).
- **Il post di una proc** vale dopo una chiamata risolta (prima solo quello delle func): serve per la
  freccia `proc apri() >> Aperto`.
- **Gli attributi scritti con precisione sono esatti**: un attributo il cui valore viene tutto da
  scritture precise sul cammino non è più approssimato (così `assert p.ospite <> nil` dopo la
  scrittura è dimostrato, e alcune fixture di `test/` hanno guadagnato `refuted` veri).
- **`leggiClassi` prima delle unità**: i tipi dei parametri (`Pila.Piena! a`) si valutano in
  `dividiInUnita`, quando la tabella degli stati deve già esserci.

## Risks / Trade-offs

- [Una condizione costosa valutata spesso] → memorizzazione per versione (D2); le condizioni sono
  espressioni brevi.
- [Un `pre` implicito assunto su un ricevente non esatto] → mai: su un ricevente non esatto lo stato è
  solo un obbligo (`proved`/`not proved`), mai un'ipotesi né una ripetizione del corpo.
- [Le funzioni pure possono modificare oggetti (`Append` su un parametro)] → la valutazione gira su una
  copia; se esegue effetti, il chiamante li subisce (D2).

## Migration Plan

Solo `verify`: nessun cambio di p-code, compilatore o interprete. `stati_classi.ver` cambia (lo stato
`C.Pronto` e il metodo protetto `metti`): confronto vecchio/nuovo su tutte le fixture, `.ver` rigenerati dopo il
controllo.

## Open Questions

Nessuna: i nomi degli obblighi (`state of C.m`, `state for x`) e `not proved` sui riceventi non esatti
sono stati decisi dal responsabile del progetto (2026-12-21).
