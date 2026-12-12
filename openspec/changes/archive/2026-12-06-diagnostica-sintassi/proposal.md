## Why

Un errore di sintassi oggi e' solo `syntax error at line N!`: niente colonna, niente token trovato,
niente token attesi. In piu' la riga e' spesso sbagliata: una parentesi aperta fa sospendere il fine
riga a tutto il resto del file (l'errore esce righe dopo, gli altri spariscono), una `)` di troppo
porta il contatore a -1 e spegne il fine riga per sempre, un `end` mancante si vede solo a fine file
senza dire quale blocco e' rimasto aperto. Chi legge il messaggio deve indovinare. I messaggi del
compilatore sono anche in due lingue (sintassi in inglese, il resto in italiano).

## What Changes

- **BREAKING (testo delle diagnostiche)**: le diagnostiche del compilatore con una posizione hanno la
  forma `<sorgente>:<riga>:<colonna>: <messaggio>` (senza `<sorgente>:` in modalita' standard input),
  seguita dalla riga del sorgente e da un `^` sotto il punto dell'errore.
- Un errore di sintassi dice il token trovato a parole e i token attesi:
  `syntax error: unexpected '=', expected ':=' or end of line`. Gli attesi si ricavano dalle tabelle
  del parser, raggruppati in categorie (`an expression`, `a type`, `a name`).
- Il lexer tiene una pila delle parentesi aperte (tipo, riga, colonna) al posto del contatore: una
  parentesi rimasta aperta, una chiusura senza apertura e una chiusura del tipo sbagliato si
  segnalano con una nota (`note: '(' opened at line 2 is never closed`); una `)` di troppo non
  spegne piu' il fine riga.
- A fine file un blocco senza `end` si segnala con una nota (`note: 'if' opened at line 2 has no
  matching 'end'`).
- Per gli sbagli frequenti un suggerimento: `hint: use ':=' to assign`, una parola riservata usata
  come nome, una dichiarazione senza tipo.
- **BREAKING (testo)**: tutti i messaggi del compilatore passano all'inglese (scanner, letterali data
  e ora, `this` fuori da un metodo, file non apribili), e cosi' i tre messaggi sulle opzioni di
  riga di comando in tutti i programmi (`compiler`, `interpreter`, `asm`, `runtest`):
  `unknown option: -x`, `option -x requires a value`, `option -x does not take a value: v`.
- Il codice d'uscita del compilatore resta il numero di errori; note e suggerimenti non contano.

Fuori da questa change: il recupero dopo un errore (oggi lemon scarta il token e tace per tre token:
resta cosi'), un avviso per le espressioni il cui valore si perde (`x = 5`), i messaggi
dell'interprete diversi da quelli sulle opzioni (errori runtime, check di tipo, `jit:`), il testo
delle istruzioni d'uso.

## Capabilities

### New Capabilities

- `syntax-diagnostics`: il contenuto di una diagnostica di sintassi: posizione, riga con `^`, token
  trovato, token attesi, note su parentesi e blocchi aperti, suggerimenti.

### Modified Capabilities

- `compiler-cli`: la forma delle diagnostiche (`sorgente:riga:colonna:`), la lingua, i messaggi sulle
  opzioni e sui file non apribili.
- `interpreter-cli`: i messaggi sulle opzioni in inglese.
- `asm-cli`: il messaggio di opzione sconosciuta in inglese.
- `test-suite`: i messaggi sulle opzioni di `runtest` in inglese.
- `this-keyword`: il testo dell'errore di `this` fuori da un metodo e dell'errore di sintassi.
- `this-module`: il testo dell'errore di sintassi.
- `jit-compilation`: la diagnostica del compilatore riportata dallo scenario.
- `datetime-types`: `invalid time: ...`, `invalid date and time: ...`.
- `date-methods`: `invalid date: ...` nello scenario del letterale ricevente.

## Impact

- `parser.c`: `diag` con posizione, scanner (posizione del token, pila delle parentesi, pila dei
  blocchi), il calcolo dei token attesi sulle tabelle di lemon, i messaggi tradotti.
- `cpl2.gram`: l'azione `%syntax_error` (e `cpl2.c` rigenerato).
- `cli.c`: il testo dei tre errori di opzione, condiviso da `parser.c`, `interpreter.cpp`, `asm.c`,
  `runtest.c`.
- `AGENTS.md`, i commenti dei fixture che citano i messaggi, le spec elencate.
