# Design: verificatore dei contratti

## Context

Motivazione: `proposal.md`. Requisiti: `specs/contract-verifier/spec.md`. Il progetto della
verifica graduale è in `typedhole.cpl` §0 e §7.

Il p-code di una funzione con contratti, compilato oggi (righe `LINE` tolte):

```
FUNC maxi / INT_TYPE PARM a / INT_TYPE PARM b / ENDPARM
LOAD_LOCAL a 0, LOAD_LOCAL b 1, GT, IF_OR 1, LOAD_LOCAL a 0, LOAD_LOCAL b 1, EQ, LABEL 1,
IF_FALSE 2, LOAD_LOCAL a 0, STORE_RESULT, POP, GOTO 3,
LABEL 2, LOAD_LOCAL b 1, STORE_RESULT, POP, LABEL 3,
LOAD_RESULT, LOAD_LOCAL a 0, GE, IF_AND 0, LOAD_RESULT, LOAD_LOCAL b 1, GE, LABEL 0, POST 1
ENDFUNC
```

E un ciclo: `LABEL 4, <cond>, IF_FALSE 5, <corpo>, GOTO 4, LABEL 5`. Proprietà utili:
- senza `return`/`break` ogni salto in avanti va a una `LABEL` che chiude un costrutto
  strutturato, e l'unico salto all'indietro è quello di un ciclo verso la sua testa;
- `IF_AND`/`IF_OR` sono salti che **lasciano il valore sulla pila**;
- i `PRE` sono in testa al corpo, i `POST` in fondo;
- il tipo dichiarato di uno slot è il pcode di tipo che precede `PARM`/`VAR_STORE`.

Dipendenze: `interi-64-bit` e `interi-senza-trabocco` (semantica degli `int`) e `nomi-dichiarati-costanti` (un nome
di func risolto è quella func).

## Goals / Non-Goals

**Goals:**
- Soundness: mai `proved` per un obbligo violabile (requisito "Le dimostrazioni sono corrette").
- Un frammento utile da subito: contratti e aritmetica su `int`/`bool`, chiamate nello stesso
  modulo.
- Un'architettura che regga i passi successivi: `invariant`, `with`, verifica fra moduli,
  rimozione dei controlli dimostrati.

**Non-Goals:**
- `invariant` dei cicli e delle classi, predicati `with`, stringhe, contenitori, campi, float,
  date.
- Moduli importati (chiamate non risolte), parametri per nome, `!` (spread), variadici.
- Riscrivere il `.pcd` senza i controlli dimostrati.

## Decisions

### D1. Un binario standalone che legge il `.pcd`

`verify.cpp` include `pcodes.h`/`pcodes.c` (codici e nomi) e `cli.c` (opzioni), e non dipende
dall'interprete (GC, contesti, classi di runtime) né dal compilatore (che non ha AST). Il loader
legge il formato già documentato: una riga per pcode, primo carattere `codice + 31`, poi
l'operando; l'intestazione deve essere `#cpl20.0.1` e l'ultima riga `PCODEEND`. Divide il
programma in **unità**: ogni `FUNC`/`PROC` fino a `ENDFUNC`/`ENDPROC` (anche dentro una classe,
come metodo) e il codice di livello modulo (tutto il resto, saltando i corpi).

*Alternativa scartata:* integrarlo nell'interprete riusando `loadPcd`. Porterebbe il GC e
l'esecuzione dentro uno strumento che non deve eseguire nulla.

### D2. I valori: una terna con un'etichetta

Ogni valore simbolico è `(tag, i, b)`: `tag` intero SMT (0 = `nil`, 1 = int, 2 = bool, 3 =
opaco), `i` di sorta `Int`, `b` di sorta `Bool`. Così un valore `int` che può essere `nil`, o una
variabile `any`, si rappresentano senza casi speciali:
- uno slot `int` ha `tag ∈ {0,1}`, `int!` ha `tag = 1`, `bool` `tag ∈ {0,2}`;
- un valore di un altro tipo è opaco (`tag = 3`);
- un intero ha sempre `-9223372036854775808 <= i <= 9223372036854775807`.

Le operazioni producono termini:
- `PLUS` dà gli obblighi `operand` (`tag = 1` per entrambi, se uno dei due può essere `nil`) e
  `overflow` (la somma matematica sta nell'intervallo), poi `(1, i1+i2, _)`;
- `EQ` segue l'interprete (verificato in applicazione): `nil = x` vale `x = nil`, `x = nil` con
  `x` int o bool è un errore, così come `x <> nil` per ogni `x`; questi casi danno un obbligo
  `operand`; un opaco a sinistra dà un `Bool` nuovo;
- `NOT`, `IF_FALSE`, `ASSERT` vogliono `tag = 2`. Un valore che può non essere bool è un errore
  runtime: obbligo `operand`.

Un pcode che il verificatore non modella mette sulla pila un opaco nuovo, e consuma quello che
consumerebbe (il numero di operandi viene dalla tabella dei pcode o dall'operando, come `CALL n`).

### D3. Esecuzione simbolica con fusione alle etichette

Si scorre l'unità **in ordine**, con uno stato = (variabili → valore, pila, condizione di
percorso, flag `approssimato`):
- `IF_FALSE L`: lo stato "falso" si accoda come predecessore di `L`, e si prosegue con
  `cond = true`. `IF_AND`/`IF_OR` fanno lo stesso tenendo il valore sulla pila.
- `GOTO L` in avanti accoda lo stato a `L`; il seguito è irraggiungibile fino alla prossima
  `LABEL`.
- `LABEL L` fonde i predecessori: per ogni variabile e posizione della pila,
  `ite(pc_k, v_k, ...)`; la condizione di percorso è l'`or` delle condizioni; `approssimato` è
  l'`or` dei flag.

Niente esplosione dei percorsi: le fusioni rendono la dimensione lineare nei costrutti.

**Cicli.** Un pre-scan trova le `LABEL` bersaglio di un `GOTO` all'indietro (teste di ciclo) e
l'insieme delle variabili scritte fra la testa e il `GOTO`. Alla testa quelle variabili diventano
valori nuovi del loro tipo dichiarato (havoc) e lo stato diventa approssimato. Il `GOTO`
all'indietro scarta il suo stato. L'uscita è il ramo falso dell'`IF_FALSE` del ciclo. `for` e
`for each` (`FOR_TO`/`FOR_TEST`/`FOR_NEXT`, `FOREACH_*`) seguono lo stesso schema, con la
variabile del ciclo fra quelle scritte; `FOR_TEST` dà nel corpo `i <= fine` (o `>=` per `downto`).

**Errori.** Dopo ogni obbligo implicito (`overflow`, `operand`, `division by zero`, `type`) e dopo
un `pre` di una chiamata, la condizione si aggiunge al percorso: se fosse falsa, l'esecuzione si
sarebbe fermata lì.

**`try`.** Gli obblighi nel corpo si dimostrano con lo stato corrente. Dopo `ENDFINALLY` le
variabili scritte nel `try` sono havoc e lo stato è approssimato. I `catch` si verificano con le
variabili scritte nel corpo havoc.

### D4. Ingresso e uscita di un'unità

All'ingresso:
- ogni parametro è un valore nuovo con il vincolo del suo tipo;
- un parametro `@` è havoc anche dopo ogni chiamata;
- `old.x` è il valore d'ingresso di `x` (il compilatore lo salva già in una variabile nascosta:
  `ANY_TYPE ... VAR_STORE old.x`);
- i `PRE` diventano ipotesi;
- le variabili di modulo lette da una funzione sono valori nuovi del loro tipo, e lo stato è
  approssimato. I tipi vengono da un pre-scan del codice di modulo: il tipo che precede ogni
  `VAR_STORE` del livello modulo.

I `POST` sono obblighi. Per il codice di modulo, le variabili partono non dichiarate e sono
esatte finché non le tocca una chiamata.

### D5. Le chiamate

`LOAD_LOCAL f`/`LOAD_MODULE f`, dove `f` è una `func`/`proc` del modulo e non una variabile locale
dell'unità, seguito (alla stessa profondità di pila) da `CALL n` con `n < 1000000`, è una
**chiamata risolta**:
- obblighi `type` sugli argomenti, contro i tipi dei parametri di `f`;
- un obbligo `pre of f` per ogni `PRE` di `f`, valutato riapplicando il p-code del `PRE` con i
  parametri legati agli argomenti (un `PRE` che legge altro che parametri e costanti è
  `not proved`);
- poi `result` è un valore nuovo del tipo di ritorno, e i `POST` di `f` che leggono solo
  parametri, `result`, `old.` dei parametri e costanti diventano ipotesi;
- le variabili di modulo diventano havoc.

Ogni altra `CALL`, e le chiamate di metodo, danno un opaco, rendono havoc le variabili di modulo
e approssimano lo stato. I default dei parametri non passati sono valori nuovi del tipo del
parametro.

*Ricorsione:* una chiamata ricorsiva è risolta come le altre. Usare il contratto della funzione
stessa è corretto per la correttezza parziale, che è quella che si dimostra qui (la terminazione
non si dimostra).

### D6. Il solver

Un obbligo è la domanda `pc ∧ ipotesi ∧ ¬obiettivo` in SMT-LIB2 (logica `QF_LIA`, più `ite` e
`Bool`). La si scrive in un file temporaneo e si lancia `z3 -T:10 <file>` con `std::system`, con
l'uscita rediretta:
- `unsat` → `proved`;
- `sat` → `refuted`, oppure `not proved` se lo stato è approssimato; il modello si chiede con
  `(get-value ...)` sugli ingressi dell'unità (parametri, variabili di modulo lette), stampati
  come `x = 5`, `x = nil`, `b = true`;
- `unknown`/timeout → `not proved`.

Un processo per obbligo è semplice e basta per le fixture. Se diventa lento, si passa a un solo
processo con `(push)`/`(pop)`, senza cambiare il resto. Il solver si trova come `z3` nel `PATH`
(`--solver` per un altro percorso o per cvc5, che parla lo stesso SMT-LIB). Se manca:
`verify: solver not found: <nome>`, exit 2.

### D7. Il rapporto

Ogni obbligo registra il modulo, la riga (l'ultimo `LINE` incontrato) e il nome (`assert`,
`post`, `pre of f`, `overflow`, `division by zero`, `operand`, `type of x`). Il rapporto è ordinato
per riga e poi per posizione nel p-code. I nomi nascosti si stampano con `nomeVisibile` (`x.3` →
`x`), come nell'interprete.

### D8. Test

`test/verifica/*.cpl` con `*.ver` (lo stdout atteso di `verify --all`). `verify_test.sh` compila
ogni sorgente in una directory temporanea, esegue `./verify --all`, confronta byte per byte e
controlla il codice d'uscita. Per la soundness, `test/verifica/controesempi.cpl` chiama ogni
funzione con un obbligo `refuted` usando i valori del controesempio, ciascuna in un `try`, e il
suo `.out` atteso contiene il messaggio runtime corrispondente (`integer overflow`, `integer
division by zero`, `assert failed`, `post failed`...). Lo script lo esegue con l'interprete
(`-c`). Se Z3 manca, lo script lo dice ed esce con 2: non passa in silenzio.

## Risks / Trade-offs

- [Un bug di modellazione dà `proved` falsi] → La fixture dei controesempi confronta con
  l'interprete. Ogni pcode non modellato produce un opaco (sound per costruzione). La lista dei
  pcode modellati è esplicita in `verify.cpp`: un pcode nuovo resta opaco finché qualcuno non lo
  modella.
- [Troppi `not proved` (rumore)] → Senza `--all` si stampano solo i non dimostrati. Ci saranno:
  è il "non so" della verifica graduale, e indica dove scrivere un `pre` o un `invariant`.
- [I `post` in fondo dipendono dal compilatore] → È già garantito (`contrattiChiudi`).
  `verify` si appoggia a quella forma e la documenta in `AGENTS.md`.
- [Dipendenza da Z3] → Solo a runtime del verificatore; il build e la suite principale non ne
  hanno bisogno.

## Open Questions

- Il codice di modulo che legge le variabili di un altro modulo (`q.x`): opaco per ora.
- Quando un obbligo è dimostrato in tutte le unità, togliere il controllo dal `.pcd` è un passo
  successivo, insieme al congelamento.
