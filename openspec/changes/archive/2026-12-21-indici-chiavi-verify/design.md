# Design: verify controlla indici e chiavi

## Context

`SLICE` (`[c, i] -> [v]`) e `STORESLICE` (`[c, i, v] -> [v]`) non hanno un caso in `passo()`: il
ramo opaco assume il ricevente un oggetto (`riceventeOggetto`), chiama `effetti()` (un'istanza puo'
avere `Slice`, che esegue codice) e da' un valore qualunque. Un valore sa il suo genere (`Val::di`:
`#array`, `#dict`, `#tuple`, `#str`...), la sua identita' (`Val::id`, un nome per ogni valore opaco;
una fusione di oggetti diversi la cancella) e, se e' un letterale appena costruito, i suoi elementi
(`Val::elementi`). `Stato::stato` e' la versione dello stato degli oggetti: `effetti()`, `havoc` e i
built-in che mutano (`muta`) la cambiano. `LOADX Len` sui generi contenitore da' un intero nuovo
`>= 0`. L'interprete: `arrayObj::slice` (`indiceValido`: un `intObj`, `0 <= i < size`, altrimenti i
due messaggi), `tupleObj` uguale, `dictObj::slice` (la chiave e' `print()` del valore: assente =
`<k>: key not found in dict`), `obj::slice` per gli altri (`slice not implemented`).

## Goals / Non-Goals

**Goals:** gli errori di `proposal.md` come obblighi; `a[i]` dentro `if i >= 0 and i < a.Len` e `d[k]` dentro
`if d.Has(k)` dimostrati.

**Non-Goals:** il valore degli elementi, `MULTISLICE`, `Slice` delle istanze, il `const` profondo.

## Decisions

### 1. Lunghezza

Funzione SMT non interpretata `(lun Int Int) Int` su `(id, stato)`, dichiarata solo se usata (come
le applicazioni delle func pure), con l'assioma `0 <= lun <= 2^62` per ogni termine usato. L'`id` e'
un intero per nome (`Ctx::dichiara` gia' da' un nome a ogni identita'); un valore senza `id` ha una
lunghezza nuova a ogni uso (come oggi). Un letterale (`elementi`) ha lunghezza costante; una tupla
di tipo con `args` noti anche. `LOADX Len` su `#str` resta un intero nuovo (le stringhe non hanno
identita' utile: sono immutabili ma senza `id` stabile).

La lunghezza dipende dallo stato: dopo un effetto (una chiamata, `Append`) `lun(a, stato')` e' un
altro termine, quindi non si sa piu'. `a[i] := v` su un array non chiama `effetti()` ma cambia lo
stato, e aggiunge l'assioma `lun(a, s') = lun(a, s)` per lo stesso `a`.

### 2. `index`

A `SLICE`/`STORESLICE` con ricevente di genere `#array`/`#tuple` (tag 3 dopo `riceventeOggetto`):
`ok` = `i` int (tag 1) e `0 <= i.i < lun`. `cattivo` = non int certo (un tag diverso da 1, o un
genere noto) o `i < 0`, o `i >= lun` quando la lunghezza e' costante. `negato` vero quando la
lunghezza e' simbolica con `id` (l'unica incognita e' la lunghezza, ma `refuted` richiede che il
risolutore trovi una lunghezza che fallisce: va bene, gli ingressi la determinano); con una lunghezza
nuova (nessun `id`) `negato` falso: solo `cattivo`. Il risultato di `SLICE` e' un valore qualunque
(`nuovoDi(T_UNK)`), approssimato, senza effetti.

Ricevente di genere noto non indicizzabile (`#str`, `#date`..., un int o bool certo, `nil` certo):
`ok` falso (`index`, certo). Ricevente di genere ignoto (tag 3 opaco senza `di`) o un'istanza: come
oggi (opaco, effetti).

### 3. `key`

A `SLICE` su `#dict`: chiave come termine `(chiave tag i b testo id)`: il valore stampato e'
determinato da questi; due termini uguali hanno la stessa stampa, quindi le implicazioni sono sound
(il contrario, `1` e `"1"` con la stessa stampa ma termini diversi, perde solo dimostrazioni). Funzione
non interpretata `(ha Int Int Chiave) Bool` su `(id, stato, chiave)`:

- `d.Has(k)` (un built-in puro gia' modellato in `chiamataBuiltin`) restituisce `ha(d, stato, k)`;
- `d[k] := v` (`STORESLICE`) cambia lo stato e aggiunge `ha(d, s', k)` e, per ogni altra chiave
  usata, `ha(d, s', k2) <= ha(d, s, k2)` (si scrive solo `k`) — quanto basta: un'implicazione per le
  chiavi gia' viste nell'unita';
- un letterale `{"a": 1}` appena costruito con chiavi costanti (stringhe con `testo`, interi
  letterali: le chiavi si ricordano accanto agli `elementi`) decide la chiave quando e' costante.

`ok` = `ha(...)`; `cattivo` = falso, tranne sul letterale con chiave costante assente. Un dict senza
`id`: `ok` un booleano nuovo, `not proved`.

### 3b. Metodi che cambiano la lunghezza

`Append`/`Insert`/`Remove`/`Clear` di un array cambiano lo stato (`muta`); il callee ricorda il
ricevente (`Val::ric`), e alla chiamata la lunghezza prima `l0` e quella dopo `l1` sono legate
(`l1 = l0 + 1`, `l0 - 1`, `0`). Il legame e' un **fatto del cammino** (`assumi`), non un assioma:
dopo un errore certo il cammino prosegue senza assumere il `pre`, e un assioma `lun = 0 - 1`
renderebbe contraddittoria tutta l'unita' (trovato nel confronto: ogni obbligo diventava `proved`);
per `Remove` e' anche condizionato a `l0 > 0`. Un termine legato a una lunghezza esatta e' esatto
(`lunEsatte`). Gli elementi di un letterale valgono per la lunghezza solo nella versione dello stato
in cui e' stato costruito (`letterali`), non nel ricevente salvato.

### 4. Niente effetti

Sui generi `#array`/`#tuple`/`#dict` `SLICE`/`STORESLICE` non chiamano `effetti()`: nessun codice
eseguito. Questo cambia gli esiti di altri obblighi (piu' `proved`): si controllano nel confronto.

## Risks / Trade-offs

- [Molte righe `not proved` nuove] -> `d[k]` su un dict qualunque e `a[i]` con `i` qualunque sono
  davvero errori possibili; con `--all` si vedono anche i `proved`. Il confronto su tutti i sorgenti
  dira' quante: se sono troppe si puo' decidere di elencare solo i `refuted` (decisione del
  proprietario, da chiedere dopo il confronto).
- [`Val::id` perso nelle fusioni] -> dopo un `if` che assegna oggetti diversi la lunghezza non si
  sa: `not proved`, mai sbagliato.
