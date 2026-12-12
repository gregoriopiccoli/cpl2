## 1. Codice

- [x] 1.1 `test_cc_translation()` restituisce `int`: 1 se almeno un `eseguiELibera`/`benchPcd` restituisce 1, altrimenti 0
- [x] 1.2 `main`: il ramo `-t` assegna `rc=test_cc_translation()` dentro lo stesso `try`/`catch` dell'esecuzione normale (l'ordine `-h`, `-t`, numero di percorsi resta)

## 2. Verifica

- [x] 2.1 Directory senza `.pcd`: messaggi `cannot open p-code file:` per entrambi, prove C++ eseguite, codice 1
- [x] 2.2 `cnt10000000.pcd` con un errore runtime: una riga `cnt10000000:<riga>: ...` su stderr, nessun abort, codice 1
- [x] 2.3 `./interpreter -t` nella root (manuale, dura minuti): codice 0
- [x] 2.4 `make && ./runtest`: tutti i test passano
- [x] 2.5 `AGENTS.md`: il codice d'uscita di `-t`
