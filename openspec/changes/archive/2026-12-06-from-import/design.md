## Context

Oggi `from a.b import x, f` produce:

```
IMPORTID a / IMPORTIDX b    <- il modulo (stringa "a.b")
IMPORTID x                  <- i nomi, in ordine
IMPORTID f
FROM 2                      <- operando = numero dei nomi
```

e l'azione della grammatica chiama `scopeDichiara` per ogni nome, quindi `x` e `f` hanno le
posizioni 0 e 1 del modulo che importa (gli usi sono `LOAD_LOCAL x 0`, e `CLASSUSE` li blocca
come ogni nome del modulo). `IMPORT` (`pcodeImport::exec`) carica con `theSys.loadModule` e
dichiara il simbolo con `context->add`.

## Goals / Non-Goals

**Goals:** eseguire `FROM` con la semantica della copia; nomi semplici nella lista.

**Non-Goals:** legame vivo con la variabile del modulo, `as`, `*`, `from` fuori dal livello
esterno (come `import`, resta in `cmd`).

## Decisions

- **Copia, non legame.** Il nome importato e' uno slot normale: `LOAD_LOCAL`, la cache inline di
  `LOADX`/`STOREX`, `--typecheck` e la promozione int->float non cambiano. Func, proc, classi,
  enum e tipi sono oggetti che portano con se' il loro modulo (`guardiaChiamata` imposta `prg`,
  `thismodule` resta lessicale), quindi `f(2)` vede la `x` del modulo `a`. Scartato il legame
  vivo: servirebbe un tipo di slot "riferimento" da seguire in `LOAD_LOCAL`/`STORE_LOCAL`/
  `slotDichiarato`, il percorso caldo di ogni nome locale, per un caso che `a.x` copre gia'.
- **Valore e tipo dichiarato.** Per ogni nome: `pos=mod->posizioneDi(nome)` (ignora gli slot non
  dichiarati e non guarda il `superlevel`, quindi niente built-in), poi `slot(pos)` e
  `tipoSlot(pos)`; un valore `theUninit` (dichiarato ma non ancora assegnato, es. import ciclico
  con il modulo ancora in esecuzione) conta come assente. La dichiarazione nell'importatore usa
  `context->add(nome, tipo, valore)`, che da' gia' `name already in context` per un doppione.
  Con `-c` il valore copiato e' gia' compatibile con il suo tipo, il check non puo' fallire.
- **Moduli nativi.** `nativeModuleObj` e' un `contextObj` con gli slot dichiarati da `add`,
  quindi lo stesso percorso funziona (`from time import Date`).
- **Ordine.** Prima si verificano le N+1 stringhe sullo stack, poi si carica il modulo, poi si
  aggiungono i nomi nell'ordine della lista (lo stesso dello scope del compilatore: le posizioni
  coincidono), infine si tolgono gli N+1 elementi. Un nome mancante interrompe a meta': i nomi
  gia' aggiunti restano, come per un `import` multiplo che fallisce al secondo modulo; l'errore
  ferma comunque il programma.
- **Grammatica.** `import ::= FROM importid(I) IMPORT fromid_list(N)` con
  `fromid_list ::= ID | fromid_list COMMA ID`, ciascuno `emit_s(P_IMPORTID, nome)` +
  `scopeDichiara`. Il p-code resta identico per le liste di nomi semplici; `from a import b.c`
  diventa un errore di sintassi.
- **Messaggio del nome assente:** `from <modulo>: name '<nome>' not found`, sul modello di
  `name 'a4' not found in enum alfa`, con il nome completo del modulo.

## Risks / Trade-offs

- [La copia sorprende chi si aspetta un legame] -> e' la semantica di Python; documentata con
  uno scenario (`a.x := 7` non cambia `x`).
- [Import ciclici: un nome non ancora assegnato e' "not found"] -> come il "partially initialized
  module" di Python; il messaggio nomina modulo e nome.
