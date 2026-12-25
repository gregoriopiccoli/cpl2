# Proposta: i metodi speciali `Done` e `Call`

## Why

Il vecchio cpl aveva due metodi speciali che a cpl2 mancano: `Done`, eseguito quando un'istanza viene rilasciata, e `Call`, eseguito quando si chiama un'istanza come una funzione.
Oggi `i()` e' l'errore `call (with interpreter) not implemented`, e un oggetto che tiene una risorsa non ha modo di lasciarla quando nessuno lo usa piu'.

## What Changes

- **`Call`**: `i(args)` esegue `i.Call(args)`. Func o proc, con qualsiasi parametro. Un'istanza con `Call` e' accettata dove il tipo e' una firma compatibile, per esempio un
  parametro `(int: int) f`.
- **`Done`**: `proc Done()` si esegue una volta sola per istanza: quando il garbage collector scopre che nessuno la raggiunge piu', alla fine del programma per quelle rimaste, o
  subito se il programma chiama `o.Done()`. Quello automatico arriva **in ritardo**, in un momento non prevedibile (deciso dal proprietario del progetto, 2026-12-25).
- Un errore in un `Done` automatico si scrive su stderr e il programma continua.
- `verify` tiene conto che un `Done` puo' girare fra due righe qualunque.

## Impact

- `gc.h`, `interpreter.cpp`, `parser.c` (un solo errore nuovo), `verify.cpp`, test, manuali. Grammatica e formato del p-code non cambiano.
- **P-code gia' compilato**: una classe che ha gia' un metodo `Done` se lo vedra' eseguire da solo; un membro `Done` o `Call` di forma diversa da' errore a `ENDCLASS`. E'
  un'eccezione alla regola sul p-code precedente, come per `Clone` e `Print`.
- Le classi senza `Done` non devono pagare niente: da misurare.
