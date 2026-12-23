# Design: verify controlla i vincoli delle generiche

## Context

Motivazione e perimetro: `proposal.md`; comportamento richiesto: `specs/contract-verifier/spec.md`.
Lo stato da cui si parte:

- **Interprete** (`templateObj::istanzia`): nell'ordine il numero degli argomenti (`takes 1 type
  arguments, got 2`), per ogni parametro un argomento che non è un tipo (`5 is not a type`, `any` è un
  tipo), poi `sottotipo(argomento, vincolo)` per ogni vincolo, con `nomeArgomento` nei messaggi (le
  classi `m.C`, una tupla `tuple[int,int]`, un alias già risolto). Nelle chiamate inferite
  (`inferisci`, `legamiTipo`) il tipo di un parametro scritto `T` è `tipoDi()` del valore: un
  letterale aperto `array[any]`/`dict[any]`, un contenitore marcato il suo marchio, una tupla la tupla
  dei tipi degli elementi, un'istanza la sua classe; `nil` non deduce niente; due deduzioni diverse
  sono `cannot infer` (int e float danno float). Poi `istanzia` con i tipi dedotti: stessi vincoli.
- **`verify`**: `funcGeneriche` contiene solo le generiche senza vincoli (`vincoliGenerico == 0`),
  risolte in `chiamata()` quando sono istanziate (`GENERIC_INST`/`MULTISLICE` danno `istanziata`,
  `targs`). Le classi generiche sono `classiGeneriche` (nome -> parametri valore) e `GENERIC_INST` su
  di loro dà un tipo con `istTempl`/`istArgs`. `SLICE` su un template (`f[punto]`, un argomento che è
  un nome) è opaco. `leggiParametriValore` legge già i tipi prima di `GENERIC_CLASS` con `valutaTipi`
  (i vincoli e i tipi valore, `k` oggetti per parametro). `sottotipoCerto(S, T)` dice "certamente sì";
  non c'è un "certamente no". `stampaTipoS` stampa come `stampaTipo` (`<class m.C>`), non come
  `nomeArgomento` (`m.C`).

## Goals / Non-Goals

**Goals:**
- Gli obblighi `constraint T of f` e `type arguments of f` con gli stessi esiti dell'interprete.
- Risolvere le chiamate di generiche vincolate quando i vincoli valgono certamente.

**Non-Goals:**
- `cannot infer T` come obbligo; la deduzione attraverso tipi composti (`array[T]`, `pila[T]`); i
  vincoli dei metodi generici e quelli scritti nei tipi dei parametri (valutati alla dichiarazione).

## Decisions

**D1. Una tabella dei template.** `templateModulo`: nome -> `{genere (func/proc/class), parametri
(nomi), valore[] (parametro valore), vincoli[] (vector<TipoS> per parametro)}`, riempita in
`dividiInUnita` per ogni `GENERIC_FUNC`/`GENERIC_CLASS` del modulo (non dei metodi), con `valutaTipi`
sui pcode fra il `LINE` e il pcode, come `leggiParametriValore` (che la può usare). Un vincolo che
`valutaTipi` non sa valutare è `T_UNK`: l'obbligo sarà `not proved`. Va in `Tabelle` (change
moduli-verify) come ogni tabella del modulo. `funcGeneriche` diventa "senza parametri valore" invece di
"senza vincoli". *Alternativa:* rileggere i vincoli a ogni istanziazione. Scartata: il p-code dei
vincoli si valuta una volta, nel contesto del modulo, come fa l'interprete alla dichiarazione.

**D2. Sottotipo a tre valori.** `sottotipo3(S, T)` -> sì / no / non so: sì con `sottotipoCerto`; no
quando entrambi sono tipi strutturali che `verify` modella per intero (`int`, `bool`, i generi `#`,
`any`, contenitori e tuple di questi, classi del modulo con `derivaDa` = no, unioni per alternativa,
`!`), con le regole dell'interprete (`any` sta solo in `any`; `int` non sta in `float`; `array`
covariante; tuple per posizione e lunghezza); altrimenti non so. È la stessa logica di `tipoStrutturale`
(change argomenti-nome-verify), estesa.

**D3. Istanziazione scritta: deciso senza solver.** In `GENERIC_INST`, `MULTISLICE` e `SLICE` (su un
valore `generica` o `modello` con un indice che è un tipo) su un template della tabella: prima
`type arguments of f` (numero; un valore che non è un tipo: tag 1/2 noti, o un genere `#` non tipo,
stampato come l'interprete, `5`), poi per ogni parametro di tipo con vincoli `obbligoFisso("constraint
T of f", esito, messaggio)` con `sottotipo3` (1 proved, 0 refuted, -1 not proved). Il messaggio usa
`nomeArgomento`, una variante di `stampaTipoS` con le classi `m.C` e senza `<class>`; se un tipo non si
sa stampare il `refuted` resta, senza `error:`. Un'istanziazione resta `istanziata` (risolvibile) solo
quando tutti gli obblighi sono 1.

**D4. Chiamata inferita: una formula.** In `chiamata()`, per un `callee.generica` non istanziato della
tabella: per ogni argomento posizionale (dopo `preparaLegame`) il cui parametro ha `Parm::par = k`
(scritto `T` o `T!`), la condizione "il tipo del valore sta nei vincoli di `T_k`" è `obbligo("constraint
T of f", ok, cattivo)` con `ok = tag0 ∨ (tag1 ∧ [int ≤ C]) ∨ (tag2 ∧ [bool ≤ C]) ∨ (tag3 ∧ X)`, dove
le parentesi quadre sono costanti decise da `sottotipo3` e `X` viene dal valore: tipo esatto (un genere
`#` esatto, un letterale con `elementi` = `array[any]`/`dict[any]`, una tupla letterale, un contenitore
`marchioEsatto`, un'istanza `esatta`) -> `sottotipo3`; limite superiore (`dich`, un'istanza non esatta
di `di`) -> `true` se il limite sta nel vincolo, altrimenti non so; niente -> non so. "Non so" è un
booleano nuovo in `ok` e falso in `cattivo` (come `ignotoSe`). Il tag 0 (nil) è escluso: è l'errore
`cannot infer`, fuori. Così `q(v)` con `int|array[int] v` è confutato con `v` intero. Più argomenti per
lo stesso `T`: un obbligo per argomento (l'interprete controlla il tipo unito, che con tipi diversi è
già un errore `cannot infer`).

**D5. Risoluzione inferita.** La chiamata si risolve (`chiamataRisolta` con `targs`) quando ogni
parametro di tipo ha una deduzione esatta (D4) da almeno un argomento, le deduzioni dello stesso
parametro sono uguali (`ugualiTipi`; int e float danno float), e ogni obbligo `constraint` ha `ok`
letteralmente `true`. Altrimenti resta non risolta come oggi (effetti, risultato sconosciuto).
*Alternativa:* risolvere con il limite superiore. Scartata per ora: `type of` sugli argomenti e il
risultato `T` richiederebbero un tipo esatto.

**D6. Dopo un errore certo** la verifica prosegue (regola degli errori certi): l'istanziazione dà un
valore opaco come oggi, la chiamata non si risolve.

## Risks / Trade-offs

- [Le `.ver` di `funzioni_generiche`, `classi_generiche`, `inferenza_funzioni`, `metodi_generici`
  cambiano] → nuove righe `constraint ... proved` e chiamate risolte; si rileggono una per una e i
  nuovi `refuted` vanno in `controesempi.cpl`.
- [Il messaggio di `verify` diverso da quello dell'interprete (stampa dei tipi)] → la directory
  `test/verifica/vincoli/` confronta ogni messaggio certo con lo stderr dell'interprete, come
  `argomenti/` e `dichiarazioni/`.
- [`tipoDi` di un valore che `verify` crede esatto ma non lo è (un float da una promozione, un enum)]
  → la deduzione esatta si limita ai casi elencati in D4; tutto il resto è "non so".
- [Costo] → la tabella si costruisce una volta per modulo; gli obblighi fissi non chiamano il solver.

## Open Questions

- I vincoli dei metodi generici (`templateLegato`) e di classi generiche di altri moduli: una change
  successiva, se servono.
