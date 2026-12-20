# Design: le chiamate ai metodi su un ricevente esatto

## Context

Vedi proposal.md - Why. Oggi in `verify.cpp`:

- ogni metodo di una classe del modulo è un'unità `C.m` (`Unita::metodo`, `Unita::classe` la classe se
  non generica), con testa (`[corpo, testaFine)`: salvataggi `old.`, `STATE_PRE`, `pre`) e coda (i
  `post`), come una func;
- `chiamata()` risolve le func/proc del modulo lette con `LOAD_LOCAL`/`LOAD_MODULE` (il valore porta
  `func`) e le istanziazioni di generiche senza vincoli; `chiamataRisolta(g, arg, qui, targs)` dà gli
  obblighi `type of` sugli argomenti, riesegue la testa (`M_TESTA`, i `pre` diventano `pre of g`),
  applica `effetti()`, crea il risultato e riesegue la coda (`M_CODA`, i `post` come ipotesi);
- `C()` dà un'istanza **esatta** (`Val::di = C`, `esatta`); una copia del valore (variabili locali,
  anche `any`) resta esatta, perché la classe di un oggetto non cambia mai;
- `LOADX m` su un'istanza è opaco: `riceventeOggetto`, `controllaMembro` (l'obbligo `member m of C`,
  con la tabella dei membri `tabellaClasse`) e poi gli effetti di una chiamata (potrebbe essere un
  accessore);
- `THIS` in un metodo di una classe del modulo è un'istanza non esatta di `Unita::classe`.

## Goals / Non-Goals

**Goals:** la stessa garanzia delle func risolte (un `proved` mai sbagliato con `--typecheck`; un
`refuted` con ingressi che raggiungono l'errore) per le chiamate di metodo su un ricevente esatto.

**Non-Goals:** riceventi non esatti (decisione del proprietario, 2026-12-21: una ridefinizione, anche di
un altro modulo, non eredita i contratti, quindi usare `C.m` sarebbe un'assunzione); `m()` nudo e
`this.m()` in un metodo; costruttori con `Init` (5.6); metodi generici e classi generiche; invarianti di
classe dopo la chiamata (7.1: l'interprete li controlla, `verify` non li modella); il `pre` implicito
degli stati (`STATE_PRE` resta opaco nella testa); funzioni pure applicate ai metodi (`funzPure` resta
per le func del modulo).

## Decisions

### D1. `LOADX m` su un ricevente esatto dà un valore metodo

In `P_LOADX`, prima del ramo opaco: se la cima ha `di` = una classe non generica del modulo, `esatta`, e
`tabellaClasse(di)` non è `incerto` e ha `m` con `metodo`, non `generico`, non `locale` (un `local` è
già `member m of C refuted`, errore certo: lì si resta nel ramo opaco), allora si chiama
`controllaMembro` (resta l'obbligo `member`, dimostrato), si toglie il ricevente e si mette un `Val`
opaco con due campi nuovi: `metodo` = il nome dell'unità (`<origine>.<m>`, `origine` dalla tabella: la
ridefinizione più vicina, come `expandBaseClasses` dell'interprete) e il ricevente in `ric` (il campo
esiste già per i metodi dei contenitori). **Niente `effetti()`**: un membro che è un metodo non passa per
gli accessori (che valgono solo per nomi che non sono membri) e legarlo non esegue codice.

Alternativa scartata: risolvere a `CALL` guardando il p-code all'indietro (`LOADX` + argomenti): fragile
e diversa da come sono risolte le func (il valore porta il callee).

### D2. `chiamata()` risolve il valore metodo

Un ramo accanto a quello delle func: `callee.metodo` non vuoto, `CALL` senza flag di nomi/spread,
`profondita < 3`, l'unità `g` trovata per nome (`unita` con `metodo` e quel `nome`), `g.ok`, `narg <=
g.parms.size()`, nessun parametro `@` o variadico. Allora `chiamataRisolta(g, arg, qui, nullptr,
&ricevente)`. Altrimenti il callee, che è già un valore opaco, prosegue nel resto di `chiamata()`
come oggi (chiamata non risolta: risultato qualunque ed effetti).

I nomi degli obblighi vengono da `g.nome`: `pre of A.m`, anche quando il ricevente è un `B` che eredita
`m` da `A`.

### D3. `this` nella testa e nella coda

`Esec` riceve un campo opzionale `thisLegato` (un `Val`), impostato da `chiamataRisolta` sugli `Esec`
`testa` e `coda` quando c'è un ricevente. `P_THIS` lo usa se c'è, altrimenti fa come oggi. Così `pre
this is B` è deciso con le regole di `is` (`appartieneS`) sul ricevente esatto.

### D4. Gli attributi letti nella testa

Un `pre x > 0` con `x` un attributo legge per nome (`LOAD x`) o con `this.x` (`LOADX x`): restano valori
qualunque, come nell'unità del metodo oggi. Un `pre` che dipende da un attributo è quindi `not proved`
alla chiamata, mai `proved` per sbaglio. Modellare gli attributi è fuori dalla change.

### D5. I tipi del modulo letti per nome in un metodo

Emerso implementando lo scenario `pre is(this, B)`: in un metodo `LOAD B` di una classe (o di un alias,
di un enum) del modulo era un tipo ignoto, perché in un metodo un nome nudo può essere un membro. Come
per le costanti (change costanti-modulo-verify), quando la classe dell'unità ha il nome fra i suoi
`CLASSUSE` nessun membro della gerarchia può nasconderlo (l'interprete rifiuta la classe a
`ENDCLASS`), quindi il nome è il tipo del modulo: `tipoDiModulo` per alias ed enum, `leggiModulo` per
una classe (anche in una func per un nome dichiarato dopo di lei, letto con `LOAD`). Così `is`,
`switch type` e `type of` con classi del modulo funzionano nei metodi e nei loro `pre`/`post`.

## Risks / Trade-offs

- [Un `.ver` esistente cambia] → probabilmente poche righe (le fixture chiamano metodi soprattutto su
  parametri); confronto vecchio/nuovo `verify` su tutte le fixture, ogni nuova confutazione con
  ingressi eseguita in `controesempi.cpl` prima di rigenerare.
- [La tabella dei membri sbaglia il metodo scelto] → è la stessa usata per l'obbligo `class C` e per
  `member x of C`, già confrontata con l'interprete da `verify_test.sh` (`dichiarazioni/`); la fixture
  prova un metodo ereditato, uno ridefinito e un diamante.
- [Un metodo con `STATE_PRE`] → la testa lo esegue come oggi (opaco): gli effetti di una chiamata,
  sound.
- [Un metodo che chiama altri metodi su `this` nei suoi `pre`/`post`] → nella testa e nella coda di una
  chiamata risolta `this` è il ricevente esatto, quindi `this.m2()` lì è risolto anche lui (nell'unità
  del metodo `this` resta non esatto e opaco); la profondità massima 3 ferma le ricorsioni.
