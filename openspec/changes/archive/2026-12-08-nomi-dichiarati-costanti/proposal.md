# Proposta: nomi dichiarati costanti

## Why

In cpl2 i nomi dichiarati da `func`, `proc`, `class`, `type`, `enum` e il simbolo di `import` sono
variabili come le altre: si possono riassegnare (`type` lo dice esplicitamente: "il nome resta
riassegnabile"). Per il verificatore formale previsto (`typedhole.cpl`, `purefunctions.cpl`) questo
toglie ogni fatto statico. Il tipo di un parametro è la lettura di un nome (`LOAD_MODULE positivo`),
la funzione chiamata è il valore di un nome (`LOAD_LOCAL dividi`, `CALL`): finché il nome si può
riassegnare, ogni uso andrebbe dimostrato. Con `variabili-const` il meccanismo c'è già. Nessuna
fixture riassegna questi nomi (verificato sul p-code di tutte le fixture).

## What Changes

- **BREAKING** — I nomi dichiarati da `func`, `proc`, `class`, `type`, `enum` e il simbolo di
  `import` (`q` di `import q`, `x` di `import a.x`) sono **costanti**: valgono le regole di
  `const` (nessuna assegnazione, né come variabile di `for`/`for each`, né per referenza `@`, né
  qualificata `m.f :=`, `thismodule.f :=`).
- Lo stesso per i **membri di una classe** dichiarati da `func`/`proc`/`enum` (i metodi e gli enum
  di classe): `o.m := ...` e `m := ...` dentro un metodo sono rifiutati, anche sulle istanze e
  sulle classi derivate che li ereditano. Gli attributi (`var` nel corpo di una classe) restano
  assegnabili.
- `from m import f` copia `f` come costante (già oggi `from` copia il bit).
- Errori e messaggi sono quelli di `variabili-const`: `'f' is a constant and cannot be assigned`
  (compilazione), `f: a constant cannot be assigned` (runtime), `... cannot be passed by
  reference`.
- Nessun pcode nuovo e nessun `CONST` in più: i pcode di dichiarazione (`FUNC`, `PROC`, `CLASS`,
  `TYPEDECL`, `ENUM`, `IMPORT`) marcano da sé il nome. Il p-code delle fixture non cambia.
- Fuori: `event`, `abstract` (non girano), i nomi della sessione interattiva ridichiarati (già
  `name already in context`).

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `constant-variables`: le costanti non sono più solo quelle di `const`. Si aggiunge il requisito
  che i nomi dichiarati da `func`, `proc`, `class`, `type`, `enum` e `import` (e i metodi e gli
  enum di classe) sono costanti, con le stesse regole a compile time e a runtime.

## Impact

- `interpreter.cpp`: marcatura nelle dichiarazioni (`makeProcOrFunc`, `CLASS`, `TYPEDECL`, `ENUM`,
  `IMPORT`); copia del bit nei membri ereditati (`expandBaseClasses`); controllo nella scrittura di
  un membro d'istanza (`instanceObj::storeDirect`), da misurare.
- `parser.c`: questi nomi entrano nella lista delle costanti dello scope; in un metodo,
  l'assegnazione nuda a un metodo o enum della propria classe è un errore di compilazione.
- `test/`: nuova fixture; `AGENTS.md` (`type`: "resta riassegnabile" non vale più).
- Comportamento: un `.pcd` vecchio che riassegnava uno di questi nomi ora fallisce a runtime.
- Prestazioni: `fib(22)` e il ciclo di chiamate di metodo invariati; la scrittura di un campo in
  un metodo si misura.
