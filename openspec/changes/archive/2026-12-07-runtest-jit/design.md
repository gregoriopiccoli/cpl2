# Design

## Context

- `runtest` crea una directory di appoggio (`mkdtemp`), ci copia ogni `.cpl` e ogni `.pcd` di `test/`,
  poi esegue i test completi e quindi quelli di sola compilazione, ciascun gruppo in ordine di nome.
  Per ogni test copia il `.cpl`, lo compila con `./compiler` e, se completo, esegue
  `./interpreter --typecheck '<appoggio>/<nome>'`.
- Un `import` cerca il `.pcd` nella directory del p-code che lo contiene, cioè l'appoggio.
- `--jit` (`jit.cpp`, `jitControlla` in `sys::caricaModulo`): prima di caricare un `.pcd` lo
  ricompila se manca o se il `.cpl` accanto è strettamente più recente; il compilatore è `compiler`
  nella directory di `argv[0]` (`./interpreter` -> `./compiler`); niente stampato se la compilazione
  riesce; se fallisce, la diagnostica del compilatore e `jit: compilazione di x.cpl fallita` su stderr
  e l'`import` fallisce.
- Prototipo (runtest modificato nella scratchpad): 114 su 114 su un albero senza `.pcd`, un
  `test/q1.pcd` sbagliato ignorato, giro da 0,33 s a 0,38 s.

## Goals / Non-Goals

**Goals:** ogni p-code eseguito dalla suite, moduli compresi, è compilato nel giro dal suo `.cpl`;
nessuna dipendenza dall'ordine dei nomi né dai file lasciati in `test/`.

**Non-Goals:** cambiare l'ordine dei test o il rapporto; trasformare i moduli con `.out` vuoto in
test di sola compilazione; un'opzione di `runtest` per spegnere `--jit`.

## Decisions

### D1. Solo i .cpl nella directory di appoggio
La copia iniziale prende solo i `.cpl`: ogni importatore li trova accanto a sé, e nessun `.pcd` entra
nell'appoggio se non scritto dal compilatore durante il giro. Copiare anche i `.pcd` non è compatibile
con `--jit`: la copia ne rinnova la data, e un `.pcd` copiato dopo il suo `.cpl` sembrerebbe
aggiornato.

### D2. L'interprete con --jit
Il comando dei test completi diventa `./interpreter --typecheck --jit '<appoggio>/<nome>'`.
- Un modulo senza `.pcd` nell'appoggio si compila alla prima `import` (in ogni processo che lo
  importa per primo, finché il `.pcd` non c'è: poi è più recente del `.cpl` e non si ricompila).
- Un modulo già compilato nel giro dal suo test non si ricompila.
- Il programma principale: `runtest` lo compila prima come oggi (gli errori di compilazione restano
  fallimenti del test, e i test di sola compilazione non toccano l'interprete); `--jit` trova il `.pcd`
  non più vecchio del `.cpl` (date uguali: niente compilazione) e non fa niente.
- Il compilatore trovato da `--jit` è `./compiler`, lo stesso che `runtest` già richiede nella
  directory corrente.
- Un modulo che non compila fa fallire l'importatore ("esecuzione fallita"), con la diagnostica su
  stderr; il modulo resta anche un test a sé.

Alternativa scartata: un primo passaggio che compila tutti i `.cpl` prima dei test. È indipendente da
`--jit`, ma richiede più codice in `runtest` e non collauda `--jit`, che oggi ha solo `jit_test.cpp`.

## Risks / Trade-offs

- [Se `--jit` si rompe falliscono tutti i test con moduli] → è il segnale giusto; `jit_test.cpp`
  resta il collaudo dedicato.
- [Un errore di compilazione di un modulo si vede due volte] → accettabile: nell'importatore e nel test
  del modulo. Il compilatore lascia un `.pcd` senza `PCODEEND`, più recente del `.cpl`: gli
  importatori successivi non ricompilano e falliscono con `<x>.pcd has errors!` (verificato: q con
  l'errore di sintassi, q2 con `has errors!`, q1 come compilazione fallita).
- [Il giro costa un po' di più (circa 50 ms)] → trascurabile.
