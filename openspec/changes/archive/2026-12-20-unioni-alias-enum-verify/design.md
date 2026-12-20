# Design: verify controlla unioni, alias ed enum in type of x

## Context

Un tipo dichiarato arriva a `verify` in due modi: sulla pila di `passo()` come `Val` con `tipo`
(per `VAR_STORE`, `STORE`, `IS`, `CASE_TYPE`) e da `valutaTipi()` come `TipoD` (parametri,
risultati, i tipi di modulo visti dalle func). Entrambi portano un `Ty` e, per i tipi base e i
contenitori, il tipo completo `TipoS` (`cls` = genere `#str`, `#array`..., `args` = elementi). Il
controllo e' `entra(TipoS, Val)` (regole dell'assegnazione), lo slot e' `Var{t, tv, cls, ts}`.
`OR_TYPE` e `WITH_TYPE` danno `T_UNK`; uno slot `T_UNK` riceve un valore nuovo e la scrittura fa
`effetti()` (un predicato `with` esegue codice). `ENUM` e `TYPEDECL` non producono niente.

## Goals / Non-Goals

**Goals:** le stesse risposte dell'interprete con `-c` per unioni, alias ed enum del modulo; mai
`proved` sbagliato; nessun effetto finto per tipi che non eseguono codice.

**Non-Goals:** i `with` (2.2), gli enum di classe e di altri moduli, gli alias di altri moduli, la
scelta dell'alternativa con cui si marca un contenitore (2.8), `type of result` a fine func per un
risultato unione (2.9).

## Decisions

### 1. L'unione e' un TipoS di genere "|"

`TipoS{t=T_OTHER (o T_OTHERN per (..)!), cls="|", args=alternative}`. Le alternative sono i tipi
completi degli operandi di `OR_TYPE` (unioni annidate appiattite). Se un'alternativa e' `T_UNK` il
tipo resta `T_UNK` (come oggi); se una e' `T_ANY` l'unione e' `T_ANY`. Lo slot ha `t = T_ANY` per i
valori (un'unione ammette tag diversi) e `ts` = l'unione per il controllo, quindi nessun
`effetti()`. Alternativa: un nuovo `Ty` `T_OR`; scartata perche' ogni `switch` su `Ty` (`nonNil`,
`conNil`, `vincolo`, `nuovoDi`, `sottotipoCerto`...) dovrebbe saperlo, mentre il genere passa gia'
per i rami di `T_OTHER` con `cls`.

`entra(unione, v)` = OR di `entra(alternativa, v)`, e `not nil` per `T_OTHERN`: e' la regola di
`staIn` per l'assegnazione (ogni alternativa con la propria regola su nil, la promozione di un int
in un'alternativa `float`). `sottotipoCerto(S, T)`: `S` unione, ogni alternativa sotto `T`; `T`
unione, `S` sotto una alternativa (come `sottotipo` dell'interprete), poi il `!`.

**Promozione**: se l'unione ha un'alternativa `#float` e nessuna che accetti un int (`int`, `any`),
un int scritto diventa un float (`adattaTipo`): il valore nello slot e' allora un valore nuovo,
approssimato, quando quello scritto puo' essere un int. Altrimenti il valore resta quello scritto.
Un contenitore scritto in un'unione perde `elementi` e non ha `dich` (la marcatura sceglie la
prima alternativa che va bene: non modellata).

### 2. Gli alias si risolvono in valutaTipi

`dividiInUnita` raccoglie ogni `TYPEDECL n` del codice di modulo con l'intervallo dei pcode del suo
tipo (dal `LINE` precedente). `valutaTipi`, a un `LOAD`/`LOAD_LOCAL`/`LOAD_MODULE` di un alias,
valuta quell'intervallo (memorizzato, con una guardia contro la ricorsione) e mette il `TipoD`
risultante. In `passo` il caricamento di un alias mette il tipo corrispondente come `Val` (`vTipo`,
`di`, `tipoS`): `LOAD_MODULE` sempre, `LOAD_LOCAL` solo nell'unita' di modulo (in una func e'
sempre un locale), `LOAD` per nome solo se l'unita' non dichiara il nome e non e' un metodo (come
i simboli dei moduli nativi). Un alias di un'istanziazione o di un `with` resta `T_UNK`.

### 3. L'enum e' un genere "#e:<nome>"

`ENUM "colore rosso verde"` del codice di modulo riempie `enumModulo` (nome -> valori). Il tipo e'
`TipoS{T_OTHER, "#e:colore"}`: come gli altri generi `#`, non e' un'istanza (`istanzaDi` falso, `=`
senza effetti) e `delGenere` lo confronta per nome, quindi `entra` e `sottotipoCerto` funzionano
senza codice nuovo. In `passo` il caricamento di `colore` mette quel tipo; `LOADX rosso` su di lui,
se `rosso` e' un suo valore, mette un valore esatto, non nil, di genere `#e:colore`, senza effetti.
Un nome che non e' un valore resta l'accesso opaco di oggi.

### 4. is e switch type

`appartiene(v, t)` con il tipo completo: `T_ANY` vero; `int`/`bool` il tag; una classe come oggi;
un genere `tag 3 and delGenere` (un contenitore solo se `dich` lo prova, altrimenti sconosciuto:
gli elementi seguono le regole di `is`, non quelle dell'assegnazione); un'unione l'OR delle
alternative; nessuna promozione, nil appartiene solo ad `any`. Nessun `effetti()` per questi tipi;
gli altri (with, firme) restano come oggi.

## Risks / Trade-offs

- [Un alias usato prima della sua dichiarazione] -> a runtime e' `name not found`; `verify` lo
  tratterebbe come il tipo. Raro, e l'obbligo `name x` non lo copriva neppure prima.
- [Nuovi obblighi nei `.ver` esistenti] -> ogni riga nuova si controlla; le confutazioni si
  eseguono con l'interprete (`controesempi.cpl`).
- [Le regole di unione e promozione divergono dall'interprete] -> casi di test per `int|float`,
  `float|str`, `int!|str`, `(int|str)!`, unioni con classi, enum e contenitori, confrontati con `-c`.
