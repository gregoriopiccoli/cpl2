## Why
Chi progetta una classe non ne conosce tutte le parti alla stessa velocita'. Di un `Documento` si sa presto come si numera e come si salva (testata e righe), e tardi che cosa c'e' nelle righe. Oggi `not liskov` apre la classe intera: chi la usa perde anche le garanzie sui metodi gia' decisi, e `verify` dopo `d.Numera(7)` non dimostra piu' niente. Per tenerle bisogna inventare una classe base in piu'.

## What Changes
- In una classe `not liskov` un metodo puo' essere dichiarato `liskov`: **promette** la firma e i `post`, come i metodi di una classe normale. Le derivate, a ogni livello, li mantengono.
- Lo stesso per gli attributi: `var array[Riga]! righe liskov` non si puo' restringere con `redef`.
- In una classe normale `liskov` su un membro e' ammesso e non cambia niente, come oggi `class A liskov`.
- **Un motivo**, facoltativo, come il messaggio di `assert`, `pre`, `post` e `assume`: `: "testo"` dopo `liskov` o `not liskov`, sulla classe e sui membri. Compare nei messaggi dell'interprete e di `verify`.
- Non c'e' il contrario: `not liskov` su un membro non esiste. `class A` resta una promessa intera, e chi la usa non deve cercare eccezioni.
- `verify` usa i membri promessi come quelli di una classe normale.
- `liskov` non diventa una parola riservata. I `.pcd` gia' compilati girano come prima, senza codice apposta: c'e' solo un pcode nuovo.

## Capabilities

### New Capabilities
Nessuna.

### Modified Capabilities
- `liskov-classes`: quando un membro e' vincolato, `liskov` su metodi e attributi, il motivo, i messaggi.
- `inherited-contracts`: i `post` di un metodo promesso si ereditano anche da una classe `not liskov`.
- `contract-verifier`: chiamate e scritture sui membri promessi.
- `code-questions`: la parola su un membro cambia l'impronta della classe solo se la classe e' aperta.

## Impact
- `cpl2.gram`, `parser.c`, `pcodes.*` (un pcode, il numero libero 75), `interpreter.cpp`, `verify.cpp`, `domande.c`, `misto.c`; da controllare `elaborate.cpp`.
- Manuali `classi` 2.4 e 2.5, `contratti` 8.1, `verify` 5.4, `cpl2 per LLM`; note `liskov.cpl`; `architetture.cpl`; `AGENTS.md`.
- Fuori: contare quanti membri sono promessi, `liskov` su enum, stati ed eventi.
