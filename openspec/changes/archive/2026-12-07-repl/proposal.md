# Proposta: l'interprete interattivo (REPL)

## Why

Per provare una riga di cpl2 oggi serve scrivere un file, compilarlo ed eseguirlo, e lo stato
riparte da zero ogni volta. Un ciclo interattivo, come `python`, permette di dichiarare, eseguire e
ispezionare passo passo, anche dentro il modulo di un programma appena eseguito (`python -i`).

## What Changes

- Nuova opzione dell'interprete `--interactive`/`-i`:
  - `./interpreter -i` apre una sessione interattiva su un modulo vuoto di nome `stdin`;
  - `./interpreter -i prog.pcd` esegue `prog` e poi apre la sessione dentro il modulo di `prog`,
    anche se `prog` si e' fermato con un errore a runtime.
- La sessione legge un **pezzo** alla volta (una o piu' righe, finche' blocchi e parentesi non sono
  chiusi), lo compila con il `compiler` che sta accanto all'interprete e lo esegue nello stesso
  contesto di modulo: variabili, func, proc, classi e import restano per i pezzi successivi.
- Le regole del linguaggio non cambiano: nessuna eco dei valori (si stampa con `?`), un nome
  dichiarato due volte e' `name already in context`.
- Un errore di compilazione o a runtime si stampa su stderr e la sessione continua; cio' che il pezzo
  ha fatto prima di un errore a runtime resta.
- I prompt (`cpl2> `, `...> ` per la continuazione) si stampano solo se lo standard input e' un
  terminale: `./interpreter -i < script.cpl` produce solo l'output del programma.
- La sessione finisce alla fine dell'input (Ctrl-D) con codice 0. Nessuna modifica della riga ne'
  storico: si usa `rlwrap`.
- `-i` si combina con `-c`, `--jit` e `--gc`; con `-b`/`--bench` e' un errore di command line.
- Nuova opzione del compilatore `--repl` (la prima che dichiara): se l'input finisce con un blocco o
  una parentesi ancora aperti non stampa nulla ed esce con un codice dedicato; in questa modalita'
  il codice di uscita e' 0 (compilato), 1 (errori), 2 (pezzo incompleto).

## Capabilities

### New Capabilities

- `interactive-session`: la sessione interattiva dell'interprete: pezzi, stato condiviso, errori,
  prompt, fine della sessione, `-i` dopo un programma.

### Modified Capabilities

- `interpreter-cli`: `-i` permette di non indicare alcun percorso; l'uso elenca la nuova opzione;
  `-i` con `-b` e' un errore.
- `compiler-cli`: il compilatore dichiara l'opzione `--repl`, che cambia il codice di uscita.

## Impact

- `interpreter.cpp`: la riga `interactive` in `tabOpzioni`, le regole di `main` sul numero di
  percorsi, la sessione (lettura dei pezzi, esecuzione nel contesto del modulo, stampa degli errori).
- `jit.cpp`: la compilazione di un pezzo con il compilatore trovato da `jitCompilatore` (portabile
  come il resto del file).
- `parser.c`: l'opzione `--repl` in `tabOpzioni`, il riconoscimento del pezzo incompleto in
  `erroreSintassi`, il codice di uscita.
- Test: una fixture eseguita con `-i` e input da file (non serve un terminale); `runtest` non cambia.
- `AGENTS.md`: la sezione sull'interprete e quella sul compilatore.
