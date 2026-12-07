# Design

## Context

- `CATCH` lega la variabile con `aggiungi` se il nome non è dichiarato nel contesto corrente,
  altrimenti con `contextObj::ridichiara` (valore e tipo nuovi, senza check), qualunque cosa abbia
  dichiarato quello slot.
- I frame sono preparati per chiamata (`prepara`): aggiungere uno stato per slot ai contesti
  costerebbe a ogni chiamata.
- I contratti usano già un nome nascosto con un punto (`old.x`), che il sorgente non può scrivere,
  dichiarato dal compilatore nello scope e presente nel layout del frame.
- `runtest` esegue i test completi sempre con `--typecheck` e confronta lo stdout con il `.out`.
- Esperimento sulla categoria A (11 file, 111 casi avvolti in `try`): tutti presi, nessun crash,
  109 messaggi uguali al commento. I due diversi erano proprio il difetto del `catch` sopra.

## Goals / Non-Goals

**Goals:** il `catch` che non sovrascrive una `var`; ogni caso di categoria A eseguito da
`runtest` con messaggio e riga controllati; costo nullo per chiamata.

**Non-Goals:**
- un `.err` in `runtest` per stderr ed exit (B, C, D restano manuali);
- `try` che contiene dichiarazioni;
- variabile del catch locale al blocco;
- duplicare i casi per provarli anche senza `-c`.

## Decisions

### D1. Il nome nascosto catch.e
`catch (T e)` dichiara, alla prima esecuzione nel contesto, `e` e il nome nascosto `catch.e`
(senza tipo, valore `nil`). Alle esecuzioni successive:
- `e` già dichiarato e `catch.e` dichiarato: lo slot è di un catch e `ridichiara` lo riassegna
  come oggi;
- `e` già dichiarato e `catch.e` no: `e` viene da `var`, parametro, `for each`, import...,
  quindi `CATCH` lancia `name already in context` (stesso testo di `var` ripetuto), alla riga del
  `catch`.

Il nome nascosto si interna una volta al caricamento (`pcodeCatch` tiene i due interni).
`makeProcOrFunc` mette nel layout `e` e poi `catch.e`. Il compilatore (`catchApri`) li dichiara
nello scope nello stesso ordine, così le posizioni coincidono.

Il caso opposto, una `var e` dopo un `catch (T e)` allo stesso livello, è già `name already in
context`: lo slot è dichiarato.

Il controllo è solo a runtime, come per `var` ripetuto: la decisione dipende da quali
dichiarazioni sono state eseguite. Il percorso senza `try` non cambia.

Alternative scartate:
- un insieme di slot "del catch" in `contextObj`: andrebbe azzerato a ogni `prepara`/`svuota`,
  quindi costo per chiamata;
- un tipo involucro nello slot: cambierebbe il tipo dichiarato visto da `STORE` e `-c`.

### D2. La forma di un caso nel file base
In fondo al file base, sotto un commento `-- errori a runtime (prima in x_err.cpl)`, un blocco per
caso:

```
try
  <istruzione che deve fallire>
  ? "NON FALLITO"
catch (error err)
  ? err.Line(), ": ", err.Message()
end
```

- `err.Line()` collauda la posizione: la riga della chiamata per un errore di binding, quella
  nel corpo per un errore nel corpo. Oggi è scritta solo nei commenti.
- La sentinella fa vedere nel diff un caso che smette di fallire.
- `err` non deve essere già un nome del file (D1). Con il catch rieseguito allo stesso livello
  non serve un nome per caso.
- Un caso che è un ciclo (`for`, `for each`) o una chiamata con un corpo si avvolge intero; le
  proc/func/class che servono ai casi si dichiarano prima, fuori dai `try`.
- Le righe commentate da attivare a mano (`referenza_err`, `variadici_err`, `contratti_err`,
  `metodi_speciali_err`, ...) diventano casi attivi.

### D3. Cosa resta in x_err.cpl
Il file resta compile-only, con il commento di testa aggiornato, e contiene solo:
- B: dichiarazioni che falliscono a runtime (`class`, `type`, `enum`, `import`/`from`), come oggi;
- C: gli errori del compilatore, nei commenti come oggi;
- D: un caso rappresentativo non preso, con l'uscita attesa su stderr e l'exit 1 nel commento.

Un file che dopo la conversione avrebbe solo D tiene solo quel caso.

### D4. La verifica della conversione
Il `.out` non si accetta così com'è: ogni messaggio prodotto si confronta con l'attesa scritta nel
commento del vecchio `x_err.cpl`. Le differenze sono:
- cambi attesi, da annotare: il nome del modulo nei messaggi (`class_types_err.Px` ->
  `class_types.Px`) e le righe;
- altrimenti difetti, da segnalare prima di continuare.

## Risks / Trade-offs

- [I casi allungano i file base e spostano le righe di `Line()` quando si modifica la parte sopra]
  → i casi stanno in fondo al file; un cambio di riga si vede nel diff del `.out` ed è innocuo.
- [Un caso fallito lascia effetti parziali (nomi già aggiunti, slot dichiarati)] → l'ordine dei
  casi resta quello del vecchio file; il risultato è deterministico.
- [Il percorso di stampa di un errore non preso resta manuale] → un caso D per file in `x_err.cpl`.
- [Il nome nascosto compare nella stampa di un contesto che elenca i nomi] → come `old.x`; nessuna
  stampa di un modulo o frame dal sorgente lo mostra oggi (`? thismodule` è `<module m>`).
