## 1. Compilatore
- [x] 1.1 Parole riservate, `generator` nella firma, tipo `generator[T]`, `yield`
- [x] 1.2 Errori di D7 e D8
- [x] 1.3 `GENERATOR` dopo l'ultimo `pre`, anche con la freccia e con i corpi separati; stesso p-code per i sorgenti senza generatori
## 2. Interprete
- [x] 2.1 Tipo, oggetto, frame spostato, ripresa e sospensione
- [x] 2.2 `Next`, `Eof`, `Close`, `for each`, comprensioni, visita parallela
- [x] 2.3 Metodi con invarianti, generici e inferenza, moduli
- [x] 2.4 GC a ogni allocazione con sanitizer; callgrind su `fib(22)` e ciclo di metodi
## 3. Altri programmi
- [x] 3.1 `verify`: effetti di `for each` e `yield`, tipo, `reads`/`modifies`, `--types`; `controesempi.cpl`
- [x] 3.1b `verify`: predicato `with` della variabile del `for each`; `Eof`, `Next`, `Close`, generatori che non finiscono
- [x] 3.2 `native auto`: generatori lasciati all'interprete, consumatori tradotti
- [x] 3.3 `domande.c`, `elaborate`, sessione interattiva, descrizione dei metodi in `nativi/`
## 4. Prove e documentazione
- [x] 4.1 Fixture complete, errori di compilazione, programmi casuali contro un modello in Python
- [x] 4.2 Manuali, `AGENTS.md`, `parllelism.cpl` 11.1, D12 e D13
- [x] 4.3 Tutte le suite
