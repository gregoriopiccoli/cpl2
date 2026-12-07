# Proposta: i casi di errore a runtime diventano test eseguiti

## Why

I 29 file `test/*_err.cpl` sono test di sola compilazione: i casi che devono fallire a runtime
(circa 200) sono scritti uno per riga con l'errore atteso in un commento, e si verificano a mano
togliendo un commento alla volta, perché il primo errore ferma il programma. Nessuno li riesegue: un
messaggio cambiato o un errore che non scatta più passano inosservati, e le righe riportate nei
commenti (`int_div_err:10: ...`) non le controlla nessuno.

Con le eccezioni ogni caso può stare in un `try`/`catch` che stampa riga e messaggio dell'errore: il
programma prosegue e `runtest` confronta l'uscita con il `.out` come per ogni test completo.

L'esplorazione ha anche mostrato un difetto delle eccezioni: `catch (error e)` riassegna in silenzio
una variabile `e` già dichiarata con `var` nello stesso contesto, valore **e tipo**, anche sotto `-c`
(in `array_methods_err` ha trasformato l'array `e` del test in un `error`). Va corretto prima della
conversione, che userà un `catch` in ogni file.

## What Changes

- **Il `catch` non sovrascrive più una variabile non sua**: se il nome è già dichiarato nel contesto
  corrente e non da un `catch`, `CATCH` fallisce con `name already in context`. Un `catch` rieseguito
  o un altro `catch` con lo stesso nome continuano a riassegnare valore e tipo.
- **I casi di errore a runtime (categoria A) passano nel file base** (`x_err.cpl` -> `x.cpl` e
  `x.out`), ciascuno in un `try` con la sentinella `"NON FALLITO"` e un `catch (error err)` che
  stampa `err.Line()` e `err.Message()`.
- **Restano manuali in `x_err.cpl`**, compile-only come oggi:
  - B: gli errori di una dichiarazione che un `try` non può contenere (`class`, `type`, `enum`,
    `import`/`from`);
  - C: gli errori del compilatore;
  - D: la stampa di un errore non preso (`<modulo>:<riga>: <messaggio>` su stderr, exit 1), con un
    caso rappresentativo per file.

## Capabilities

### Modified Capabilities

- `exceptions`: la variabile del catch non può sovrascrivere una variabile dichiarata da altro.
- `test-suite`: dove stanno e come si scrivono i casi di errore a runtime.

## Impact

- `parser.c` (`catchApri`): dichiara nello scope anche il nome nascosto `catch.<e>`.
- `interpreter.cpp`, `pcodeinterp.h` (`pcodeCatch`, `makeProcOrFunc`): il controllo e il nome
  nascosto.
- `test/eccezioni.cpl`/`.out`: un caso per il nuovo rifiuto.
- `test/*.cpl`, `test/*.out`, `test/*_err.cpl`: la conversione, file per file (28 coppie;
  `from_err` va in `from_uso`).
- `AGENTS.md`: il paragrafo sulle eccezioni e la sezione Tests.
