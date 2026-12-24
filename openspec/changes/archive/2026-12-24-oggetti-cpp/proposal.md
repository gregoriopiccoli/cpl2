## Why

`native auto` e' molto veloce ma traduce solo calcoli su numeri, stringhe, array e dizionari: appena un corpo tocca
un'istanza, una variabile del modulo o un altro modulo la traduzione si ferma. I metodi non si possono proprio segnare.

Una prova a mano (`esempi/prototipo`) mostra che le due tecniche si possono mescolare: l'interprete esegue le istruzioni
che il C++ non sa fare, il C++ fa il resto. Una visita di una lista con 5 milioni di chiamate a un metodo passa da 0,65 a
0,08 secondi.

## What Changes

- **`native auto` a tre livelli**: su una func, proc o metodo; su una classe (`class lista native auto`), per tutti i suoi
  metodi; su un modulo (`module native auto`, prima istruzione), per tutte le sue func, proc e classi.
- **Ogni corpo si traduce.** Cio' che non ha una traduzione in C++ lo esegue l'interprete, un'istruzione alla volta:
  istanze, moduli, generici, date, tuple, `is`. L'errore `cannot translate` sparisce.
- **Parametri e risultato di `native auto` di qualunque tipo**, anche `@` e variadici.
- **Attributi `int`, `float`, `bool`, `str` letti e scritti direttamente**, senza passare per un'istruzione dell'interprete.
- **Chiamate dirette** fra corpi tradotti dello stesso modulo; per un metodo, con un controllo sulla classe dell'oggetto.
- **Una nota** di `--native` e `--build` per le func che restano in gran parte all'interprete.
- **Interfaccia delle librerie, versione 4**, solo aggiunte: le librerie gia' compilate continuano a funzionare.

I corpi che si traducono gia' oggi producono lo stesso C++ di oggi.

**Da sapere:** il codice tradotto controlla sempre i tipi, come con `-c`. Segnare un modulo intero puo' far comparire
errori che senza `-c` non si vedevano.

Esempi in `esempi/`: `lista.cpl` (classi), `conti.cpl` (modulo), `uso.cpl` con la sua uscita.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `native-translation`: le tre forme di `native auto`; ogni corpo si traduce; attributi, chiamate dirette, note.
- `native-libraries`: dove si puo' usare `native auto`, i tipi al confine, la versione 4 dell'interfaccia.
- `native-build`: `--build` puo' scrivere note anche quando riesce.

## Impact

- `cpl2.gram`: tre regole nuove, provate con lemon senza conflitti. Nessuna parola riservata nuova.
- `parser.c`: il segno di classe e modulo; `native auto` nei metodi e nei generici.
- `traduci.c`: il corpo misto, accanto alla traduzione di oggi.
- `cpl2_native.h` (versione 4), `cpl2_auto.h`, `interpreter.cpp`: la tabella di funzioni con cui la libreria usa
  l'interprete.
- `verify.cpp`: un corpo segnato deve dare gli stessi esiti di uno non segnato.
- Nessun pcode nuovo e nessun cambio di `PCODE_VERSIONE`.
- `native_test.sh`, i generatori di programmi casuali, la guida `docs/librerie native in cpl2.md`, `docs/classi in cpl2.md`,
  `docs/moduli in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`.
