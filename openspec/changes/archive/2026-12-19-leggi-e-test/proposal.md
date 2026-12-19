# Proposta: leggi e test

## Why

Una funzione astratta dice la firma ma non il comportamento: nulla distingue un'implementazione di
`distance` che rispetta gli assiomi di una metrica da una che restituisce `-1`. Le note
(`purefunctions.cpl` 13) proponevano `invariant` agganciati all'astratta, ma un invariante e' un
predicato sullo stato, mentre questi sono leggi quantificate sui parametri, senza stato e senza
tempo: si dimostrano o si testano, non si controllano durante l'esecuzione. `verify` oggi non
modella float e oggetti, quindi per le leggi di `distance` il test e' l'unica verifica possibile:
senza test le leggi non servirebbero a niente.

## What Changes

- Nuova dichiarazione `law <soggetto>.<nome>(<parametri>) <espressione>`: una legge con nome e
  parametri tipati. Il soggetto e' una func, proc o classe **dichiarata nello stesso modulo**
  (anche dopo la legge); una legge con un modulo nel qualificatore o con un soggetto che il modulo
  non dichiara e' un errore di compilazione. `law` diventa una parola riservata.
- Forma con corpo per le leggi che fanno una sequenza di operazioni (tipicamente sulle classi):
  `law Pila.push_top(Pila p, int v)`, istruzioni, `post` in fondo, `end`. Il corpo puo'
  modificare i parametri; le condizioni dei `post` e l'espressione della forma a una riga sono
  contesti puri (flag `P`, come nei contratti).
- Dentro la legge il nome del soggetto indica **l'implementazione sotto esame**: la funzione
  testata, o per una classe la classe testata (`Pila()` costruisce un'istanza
  dell'implementazione).
- Conformita' delle funzioni: `func float euclidea(point x, point y) <distance>` (oggi si ferma a
  runtime con `... is not a class`) dichiara che `euclidea` implementa l'astratta `distance`; la
  firma deve esserne un sottotipo e un'astratta pura vuole un'implementazione pura.
- Nuova istruzione `test` nel sorgente del modulo, in due forme:
  `test <f> for each [<campioni>]` esegue tutte le leggi del soggetto di `f` (l'astratta che `f`
  implementa, o `f` stessa) su tutte le combinazioni dei campioni, ogni parametro preso tra i
  campioni del suo tipo e i campioni rivalutati a ogni caso; `test <f>(<argomenti>) [= <valore>]`
  e' un esempio. Le classi allo stesso modo (`test ListaPila for each [...]`).
- Nuova opzione dell'interprete per eseguire i test (provvisoriamente `--laws`/`-l`): senza, ogni
  `test` e' saltato e il programma si comporta come prima; con, il programma gira normalmente, ogni
  `test` gira dove e' scritto, un fallimento non ferma gli altri, alla fine un riepilogo su stderr
  e codice d'uscita 1 se un test e' fallito.
- `runtest` passa la nuova opzione ai test completi.
- `verify` accetta i nuovi pcode e non tratta i test come obblighi.
- Nessun cambio di versione del p-code: solo pcode nuovi.

## Capabilities

### New Capabilities

- `function-laws`: la dichiarazione `law`, il soggetto e le sue regole, il significato del soggetto
  dentro la legge, la forma a una riga e quella con corpo.
- `function-conformance`: `<f>` sulle funzioni, cioe' quando una funzione implementa un'astratta e
  quali regole deve rispettare la sua firma.
- `law-tests`: l'istruzione `test` (leggi su campioni ed esempi), la modalita' che li esegue, il
  resoconto e i messaggi di fallimento.

### Modified Capabilities

- `interpreter-cli`: la nuova opzione che esegue i test.
- `test-suite`: le opzioni che `runtest` passa all'interprete.
- `contract-verifier`: `verify` accetta leggi e test senza fermare l'unita'.

## Impact

- Grammatica (`cpl2.gram`, `cpl2.c`/`cpl2.h` rigenerati): `law`, `test`, `<f>` sulle funzioni;
  `invariant` resta com'e' (classi e cicli, ancora non implementato).
- `parser.c`: parole riservate `law` e `test`, `testiToken[]`, scope della legge (parametri, il
  soggetto come nome legato all'implementazione), controllo del soggetto a fine sorgente, `P` nelle
  leggi.
- `pcodes.h`/`pcodes.c`, `interpreter.cpp`: pcode nuovi per dichiarare una legge, per un test e per
  la conformita' delle funzioni; la modalita' test, il riepilogo, l'opzione in `cliOpzione`.
- `verify.cpp`: righe in `effetto()` o no-op in `passo()` per i nuovi pcode.
- `runtest.c`: l'opzione passata ai test completi.
- Manuali: `docs/contratti in cpl2.md` (o un manuale nuovo sulle leggi), `docs/classi in cpl2.md`
  per le leggi delle classi; `AGENTS.md`; note di `purefunctions.cpl` 13.
- Fixture nuove in `test/` (leggi, test che passano e che falliscono, errori di compilazione).
