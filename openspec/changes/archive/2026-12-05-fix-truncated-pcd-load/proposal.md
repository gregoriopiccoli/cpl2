# Proposal

## Why

Un `.pcd` incompleto (senza `PCODEEND`, per esempio una compilazione fallita) viene rifiutato con
`<file> has errors!` ed exit 1, ma a fine esecuzione l'interprete stampa su stdout il report del
GC con gli oggetti rimasti bloccati (le costanti dei pcode già letti): `pcodeProgram::loadPcd`
butta i pcode con `prg.clear()` senza distruggerli, così le costanti restano bloccate. Lo stesso
succede quando il file incompleto è un modulo importato. Nella stessa funzione, un `.pcd` che ha
solo l'intestazione legge l'ultimo pcode di un vettore vuoto e l'interprete termina con un
segmentation fault (exit 139), sia come programma principale sia come modulo.

## What Changes

- Un `.pcd` incompleto, programma o modulo, non lascia oggetti bloccati: lo stdout non contiene
  più il report del GC (resta solo, con `--gc`, il report richiesto).
- Un `.pcd` con la sola intestazione è un p-code incompleto come gli altri: `<file> has errors!`
  su stderr, nessuna esecuzione, exit 1 (per un modulo, poi, `import failed`).
- `loadPcd` distrugge sempre i pcode che scarta, anche quando un `pcodeProgram` viene ricaricato.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-cli`: il requisito "Diagnostica e codice di uscita per un file non caricabile"
  precisa che lo stdout resta vuoto e copre il file con la sola intestazione.
- `interpreter-modules`: il requisito "Caricamento del p-code del modulo" aggiunge gli stessi
  due casi per un modulo importato.

## Impact

- `interpreter.cpp`: `pcodeProgram::loadPcd`.
- Nessun cambiamento per i `.pcd` validi, per il compilatore o per il formato del p-code.
