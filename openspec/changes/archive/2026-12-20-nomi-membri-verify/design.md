# Design: verify controlla i nomi nei metodi e i membri con il punto

## Context

`maiDichiarato(n)` esclude i metodi (`u->metodo`). `leggiClassi()` legge ogni `CLASS` del modulo in
`classiLette` e `tabellaClasse(nome)` costruisce il layout (propri, poi ereditati) ripetendo
`expandBaseClasses`; `TabClasse::incerto` dice che una base o un'interfaccia non e' del modulo. Un
valore sa la sua classe in `Val::di` (`esatta` se costruito con `C()`), una classe letta come valore
in `Val::classe`. `LOADX`/`STOREX` (fuori dai casi modellati: built-in, enum, `Len`) sono opachi.

## Goals / Non-Goals

**Goals:** i quattro errori di `proposal.md`, con i messaggi dell'interprete, per le classi non
generiche del modulo.

**Non-Goals:** moduli importati (`q.x`), attributi guardati, il valore dei campi, classi generiche e
di altri moduli, `this.x` con una classe incerta.

## Decisions

### 1. La classe dell'unita'

`dividiInUnita` sa gia' la classe che contiene la funzione (`nomeClasse`): la si salva in
`Unita::classe` (vuota fuori dalle classi e per le classi generiche). Le funzioni nascoste (`campi.init`,
`with.<k>`, `invariant.<k>`) sono gia' unita' della classe.

### 2. `name x` in un metodo

`maiDichiarato(n)`, se `u->metodo`: falso se la classe e' vuota (generica), la tabella e' `incerto`,
o `n` e' nella tabella (un membro qualunque, anche un parametro di tipo); altrimenti la regola di
fuori (modulo, nomi della funzione). I built-in restano esclusi per la lettura come oggi; una
scrittura di un built-in mai dichiarato resta l'obbligo (l'interprete: `cannot be assigned`). Gli
accessori **non** valgono per un nome nudo (come nell'interprete).

### 3. `member x of C`

Prima del ramo opaco di `LOADX`/`STOREX`, se il ricevente ha `di` = una classe del modulo con tabella
non `incerto` (o `classe` = una tale classe):

- cerca `x` nel layout. Assente: su un'istanza, un accessore (`get_x` per `LOADX`, `set_x` per
  `STOREX`; l'altra meta' sola da' `read-only`/`write-only`, sempre errore); su una classe, errore;
- presente e `local`: errore (`x is local to class m.C`), anche dalla classe stessa: l'interprete lo
  controlla su ogni accesso con il punto, `this.x` compreso;
- `STOREX` su un membro costante (metodo, template, `const`, enum, stato): errore.

L'obbligo e' `ok`=`false` quando il ricevente e' esatto (o una classe), altrimenti, se `x` manca, un
booleano nuovo con `cattivo` falso (`not proved`); se `x` c'e' (e non e' locale/costante) non si
registra niente. L'errore certo non chiude il cammino (`erroreCerto`, come gli altri). Il ricevente
`nil` e' gia' assunto escluso (`riceventeOggetto`).

Il layout dell'istanza di una derivata contiene quello della base, quindi un membro trovato in `C`
c'e' in ogni derivata; i flag `local`/costante di un membro ereditato vengono dalla dichiarazione, e
una derivata non puo' ridichiarare un attributo (errore di dichiarazione). Una derivata puo'
ridefinire un metodo, che resta costante.

### 4. I flag nella tabella

`MembroClasse` guadagna `locale` e `costante`: `LOCAL "<nomi>"` nel corpo marca i nomi gia' letti;
`CONST k` marca `k`; metodi, template, enum e stati sono costanti per regola (nomi dichiarati).
`expandBaseClasses` li copia gia' con il membro.

## Risks / Trade-offs

- [Un nome nudo in un metodo che e' un membro di una derivata] -> l'interprete cerca nel layout
  dell'istanza, che per un'istanza di una derivata ha anche i membri della derivata: un metodo di `C`
  che usa `y` dichiarato solo in `D` funziona su un `D`. Il compilatore pero' lo tratta come nome di
  modulo (`CLASSUSE`) e l'interprete lo rifiuta se il modulo lo dichiara; se nessuno lo dichiara,
  su un'istanza di `C` fallisce. Quindi un nome che ne' `C` ne' il modulo hanno e' `not proved` se una
  classe del modulo derivata da `C` lo dichiara (o una base incerta potrebbe), `refuted` solo se
  nessuna.
- [Righe nuove nei `.ver`] -> si controllano una per una.
