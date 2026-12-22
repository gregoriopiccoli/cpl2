# Design: gli invarianti di classe in verify

## Context

L'interprete (change invarianti): `classObj::invarianti` = gli invarianti di ogni base senza ripetizioni,
poi i propri; `invariantiValgono(ist, in, chi)` li chiama in ordine e si ferma al primo falso (`<chi>:
the invariant of line <n> of <m>.<C> is false`, o `<chi>: invariant: <msg>`). Si controlla:

- dopo la costruzione (dopo `Init`, o dopo gli inizializzatori senza `Init`), `chi` = la classe;
- all'uscita normale di un metodo chiamato quando `this` del chiamante non è l'istanza (`methObjInv`),
  `chi` = il metodo; un'uscita per eccezione non controlla;
- dopo una scrittura di un attributo non costante fatta da fuori, `chi` = l'attributo.

Una classe con invarianti marca ogni posizione non costante con `FLAG_INVARIANTE`.

In `verify.cpp`: `ClasseLetta::invarianti` (da `CLASS_INVARIANT`, change attributi-verify) e
`gerarchiaInvarianti(cls)` esistono già, usati solo per escludere le scritture precise; le funzioni
nascoste `invariant.<k>` sono unità `C.invariant.<k>`; `condizione`/`catena` (change stati-verify)
eseguono una funzione nascosta su un ricevente in un `Esec` figlio.

## Goals / Non-Goals

**Goals:** obblighi `invariant of C` nei punti in cui l'interprete controlla, l'invariante come
ipotesi segnalata, `proved` mai sbagliato.

**Non-Goals:** classi generiche e di altri moduli, il messaggio dell'invariante (`invariant: <msg>`) nel
rapporto, invarianti che mutano lo stato.

## Decisions

### D1. Valutare l'invariante

`invarianteDi(cls, r)` dà un `bool` come `catena`: per ogni invariante della gerarchia, nell'ordine
dell'interprete (`calcolaInvarianti`: basi senza ripetizioni, poi i propri), esegue `C.invariant.<k>`
con `condizione` (stesso `Esec` figlio, `modoLegge`, memorizzazione per ricevente e versione); il
valore è l'`and`. Una chiamata opaca dentro dà gli effetti al chiamante e un valore approssimato, come
per gli stati.

### D2. Gli obblighi

Il nome è `invariant of C`, con `C` la classe dell'istanza controllata (il messaggio dell'interprete
nomina la classe che dichiara l'invariante falso: il controesempio lo mostra).

- **Fine di un metodo.** Nell'unità di un metodo non `local` di una classe con invarianti (non `Init`,
  non `campi.init`, non le funzioni nascoste), sulla riga dell'`end`, se il cammino arriva in fondo:
  l'invariante su `this`. È più forte del controllo dell'interprete (che controlla solo le chiamate da
  fuori), ma ogni metodo non `local` si può chiamare da fuori con un'istanza che rispetta l'invariante
  all'ingresso (l'ipotesi D3): un controesempio è riproducibile, quindi `refuted` resta un errore vero.
  Un metodo `local` non ha l'obbligo.
- **Metodi ereditati.** L'unità `A.m` vede `this` di classe `A` o derivata: l'obbligo è per gli
  invarianti di `A` (quelli di una derivata non li conosce: per una derivata si controllano nelle sue
  ridefinizioni). Un metodo di `A` chiamato su una `B` con invarianti propri resta un buco: annotato.
- **Init**: alla fine dell'unità `C.Init`, l'invariante di `C`.
- **Costruzione senza Init**: a `C()` con `costruzioneNota` (valori iniziali letterali) l'invariante si
  valuta sull'oggetto nuovo: decidibile; con inizializzatori che eseguono codice la costruzione resta
  opaca (gli effetti di una chiamata) e l'obbligo `not proved`.
- **Scrittura da fuori.** Dopo `o.x := v` con `o` diverso da `this` (o fuori da un metodo) su
  un'istanza di una classe con invarianti: l'invariante su `o` dopo la scrittura, che ora è precisa
  (D4).

### D3. L'ipotesi

L'interprete garantisce l'invariante quando nessun metodo dell'istanza è in corso, salvo due buchi: le
scritture nel contenuto di un attributo contenitore condiviso (`a.Append` su un array che è anche un
attributo) e un metodo chiamato dall'interno (`this.m()` a metà di una modifica). Quindi è
un'**ipotesi segnalata**, nello stesso insieme delle ipotesi sugli attributi (`Ctx::ipotesiAttributi`):
un obbligo che vale solo grazie a lei è `proved assuming attributes`.

- All'ingresso di un metodo (non `Init`, non `campi.init`, non le funzioni nascoste): l'invariante su
  `this` alla versione d'ingresso.
- Su un'istanza letta da un parametro, da una variabile o da un attributo, alla versione corrente,
  fuori dai metodi della sua classe (in un metodo, solo per un ricevente diverso da `this`): come le
  ipotesi `T!` degli attributi, aggiunta alla prima lettura di un attributo dell'istanza.

Alternativa scartata: un'ipotesi pura (non segnalata). Il buco dei contenitori condivisi la rende
falsa in programmi reali.

Alternativa scartata: un insieme nuovo (`proved assuming invariants`). Il riepilogo crescerebbe di
un'altra voce per una differenza che a chi legge non serve: sono entrambe ipotesi sugli attributi.
**Da confermare con il proprietario.**

### D4. Le scritture precise

Oggi una scrittura su un'istanza la cui gerarchia ha invarianti fa `effetti()` (un invariante di una
derivata potrebbe eseguire codice). Con D1 l'invariante si valuta: la scrittura diventa precisa quando
la valutazione non esegue chiamate opache e la gerarchia è nota (classe esatta o, per `this`, la
classe del metodo); altrimenti resta come oggi.

Su un ricevente non esatto (un parametro `C! c`, `c.x := -1`) la scrittura resta imprecisa, ma prima di
`effetti()` si valutano gli invarianti noti di `C` su una versione con la scrittura: una derivata li ha
tutti (`calcolaInvarianti`), quindi violarli è un errore certo se la scrittura è da fuori (`c` non è
`this`). L'obbligo si può confutare, non dimostrare (una derivata può averne altri).

### D5. Controesempi

Un controesempio dà i valori degli attributi d'ingresso (`this.x = 0`). `controesempi.cpl` li riproduce
costruendo l'istanza e scrivendo gli attributi **prima** di renderla incoerente: l'ipotesi D3 dice che
i valori d'ingresso rispettano l'invariante, quindi le scritture da fuori passano il controllo.

## Risks / Trade-offs

- [Obblighi nuovi nei `.ver`] → ogni classe con invarianti dà righe nuove: si rivedono una per una con
  il `verify` di prima (come per attributi-verify).
- [Metodi ereditati su derivate con invarianti propri] → non controllati (D2): scritto in "Cosa non
  c'è ancora".
- [Costo] → ogni metodo di una classe con invarianti esegue le funzioni nascoste una volta in più;
  misurato su tutte le fixture.
