# Design: verify legge i moduli importati

## Context

`verify.cpp` oggi: un solo programma in tabelle globali (`prg`, `posLabel` per numero di etichetta,
`saltiVerso`, `fineDi`, `inBlocco`, `unita`, `classiLette`/`tabClassi`, `nomiModulo`, `tipiModulo`,
`costModulo`, `aliasModulo`, `enumModulo`, `funzPure`, `leggi`...). `IMPORT`/`FROM` tolgono i nomi
dalla pila ("si assume che i moduli ci siano"); `IMPORTID` dà un valore opaco; `nativiImportati`
riconosce `import math` per la tabella dei built-in. Le etichette sono numeri per sorgente, quindi due
moduli hanno etichette uguali.

L'interprete: `sys::loadModule(nome)` guarda la cache, poi i moduli nativi, poi
`modulePathFor()` (il nome con `.` -> `/` più `.pcd`, relativo alla directory del `.pcd` che importa);
`import failed: q` se non si carica; `from q: name 'x' not found` per un nome che il modulo non dichiara
(nemmeno re-esportato); `q.x` su un nome `local` è `x is local to module q`, su una costante `x: a
constant cannot be assigned`; un nome dichiarato (func, class...) è una costante.

## Goals / Non-Goals

**Goals:** chiamate, nomi e tipi di altri moduli come quelli del modulo; gli obblighi `import q` e `name
x of q`; `proved` mai sbagliato.

**Non-Goals:** verificare i moduli importati, i moduli nativi, la stabilità delle variabili di un altro
modulo, le leggi di un altro modulo come ipotesi.

## Decisions

### D1. Un modulo è una struttura

Le tabelle globali che descrivono un programma (`prg`, `posLabel`, `saltiVerso`, `fineDi`, `inBlocco`,
`unita`, `classiLette`, `tabClassi`, le tabelle del modulo, le memo) **restano globali** e valgono per
il modulo corrente `static Modulo* M`; ogni altro modulo le tiene in `struct Tabelle` (un campo per
tabella, dichiarato con `decltype` della globale), e `attiva(m)` / la guardia RAII `InModulo` le
scambiano con `std::swap`. Così nessuna funzione che legge `prg[...]` cambia. `struct Modulo` (in alto
nel file) tiene ciò che non si scambia: il nome qualificato (`nomeQ`, quello dell'`import`), il
percorso, l'esito della lettura, gli `import` e i `from` (`importi`, `perNome`, `simboli`, `presi`), gli
insiemi dei nomi del codice di modulo. Un `Val` che nomina una funzione o un metodo di un altro modulo
porta `Val::modF`; una classe o un enum di un altro modulo hanno il nome qualificato (`q.C`, `#e:q.colore`).

Eseguire la testa o la coda di una funzione di `q` (`chiamataRisolta`) cambia `M` per la durata
dell'esecuzione, ognuna nel suo `Esec`: gli slot `m:x` delle variabili del modulo sono di quell'`Esec`,
quindi non si mescolano con quelli del chiamante. `Esec::casa` è il modulo del codice che esegue: gli
effetti della chiamata sulle variabili del chiamante si applicano nel suo modulo.

Alternativa scartata: accodare il p-code dei moduli importati in un solo `prg` con le etichette
rinumerate. Meno codice da toccare, ma ogni tabella "del modulo" dovrebbe comunque distinguere a quale
modulo appartiene un nome, e un errore di rinumerazione sarebbe silenzioso.

Alternativa scartata: lanciare `verify` sui moduli e leggerne un riassunto. Servono i corpi delle teste
e delle code (le condizioni sono p-code), non un riassunto.

### D2. Trovare e leggere i moduli

Da ogni `IMPORTID`/`IMPORTIDX ... IMPORT` e `FROM` del programma (anche dentro i corpi), il nome si
risolve come l'interprete: prima i moduli nativi (`math`, `file`, `time`: restano alla tabella dei
built-in), poi `<dir>/<nome con . -> />.pcd`, con `<dir>` la directory del `.pcd` che importa.
Ricorsivo, ogni modulo una volta (per percorso), i cicli di import ammessi. Ogni modulo letto passa per
la stessa lettura del principale (versioni note del p-code, `PCODEEND`), poi `dividiInUnita`,
`leggiClassi`, e il codice di modulo eseguito in silenzio per i tipi delle sue variabili, le costanti
portabili, gli alias, gli enum (come `riassunti()` fa per il principale).

- Un `.pcd` che non c'è o non si legge: il modulo è **sconosciuto** (tutto opaco come oggi) e l'obbligo
  `import q` è `not proved` (con `--jit` l'interprete lo compilerebbe dal `.cpl`; senza, fallirebbe);
  `refuted` solo quando non c'è né il `.pcd` né il `.cpl` accanto.
- Un `.pcd` più vecchio del suo `.cpl`: una nota su stderr (`verify: note: q.pcd is older than q.cpl`),
  e si usa il `.pcd`, come fa l'interprete senza `--jit`.
- Un `.pcd` con errori (`PCODEEND <n>`): il modulo è sconosciuto, e `import q` è `refuted` (l'interprete
  si ferma con `q.pcd has errors!`).

### D3. Le chiamate

Un valore che nomina una funzione di un altro modulo (`LOADX f` su un simbolo di modulo, o un nome preso
con `from`) porta `Val::func` qualificato e si risolve con le stesse regole delle funzioni del modulo
(niente `N`/`S`, niente `@`/variadici, profondità < 3), cambiando `M` per testa e coda. L'obbligo si
chiama `pre of q.f`. Dopo la chiamata, oltre agli effetti di oggi, le variabili di `q` sono un valore
qualunque del loro tipo. Le classi: `q.C()` segue le regole di `C()` (classe semplice o `costruzioneNota`
nella classe di `q`), e un'istanza esatta di `q.C` risolve i metodi come per le classi del modulo
(`pre of q.C.m`).

### D4. I nomi

- `q.x` letto: un valore qualunque del tipo dichiarato in `q` (`tipiModulo` del modulo), approssimato,
  nuovo a ogni lettura (le func di `q` lo possono cambiare); una costante portabile il suo valore.
  Leggere non esegue codice: niente effetti. Scrivere `q.x := v` controlla `type of x` con il tipo di
  `q`; un tipo che `verify` non modella (`with`: il predicato esegue codice) dà gli effetti di una
  chiamata.
- L'obbligo `name x of q` (certo: deciso senza solver) per `q.x := v` (il nome deve esistere, non
  essere `local`, costante o dichiarato), per `q.x` letto (esiste, non `local`) e per `from q import x`
  (esiste e non è `local`). Un nome che il modulo dichiara solo dentro un blocco di modulo non eseguito
  non conta come mancante (`nomiModulo` di quel modulo, come per `name x`).
- `import q` è un obbligo con `--all`: `proved` quando il `.pcd` si è letto.

### D5. I tipi

`valutaTipi` e l'esecuzione risolvono `LOAD q` + `LOADX T` negli alias, negli enum e nelle classi del
modulo `q` (`tipoDiAltroModulo`); il genere di un enum di `q` è `#e:q.colore`, una classe è `q.C` in
`Val::di`. `derivaDa` attraversa i moduli: una classe di `q` si confronta nelle tabelle di `q`, con
l'altro nome visto da `q`; una base scritta `q.A` si risolve con i simboli del modulo. `tabellaClasse`
prende la tabella di una base `q.A` dal modulo `q`, con le origini qualificate, così l'obbligo
`class C` con una base di un altro modulo si decide con i messaggi dell'interprete (`attribute 'n'
already defined in base class q.punto`). I membri presi da un altro modulo hanno il p-code di quel
modulo: la tabella ha il flag `altri`, e per ogni altro uso (membri, attributi, metodi, nomi nei
metodi) resta incerta, come prima.

Un obbligo `type of x` approssimato solo per ciò che non si sa del tipo (una classe di un altro modulo,
un'istanza di classe ignota) si ricalcola con ogni incognita vera (`ottimista`): se resta falso,
l'errore è certo (`var q.punto v := x` con `x = 0`).

Non fatto: un nome di tipo preso con `from` nei tipi dei parametri (`valutaTipi`), le generiche, gli
stati, gli invarianti e gli attributi delle classi di altri moduli.

## Risks / Trade-offs

- [Rifattorizzazione delle tabelle globali] → è la parte grossa e la più rischiosa: si fa per prima
  (gruppo 1 dei task) senza cambiare comportamento, e si controlla che ogni `.ver` resti identico prima
  di aggiungere la lettura dei moduli.
- [Moduli grandi] → leggere e riassumere i moduli costa tempo: misurato su tutte le fixture.
- [Un `.pcd` vecchio] → `verify` ragiona su ciò che l'interprete eseguirebbe senza `--jit`; la nota lo
  dice.
