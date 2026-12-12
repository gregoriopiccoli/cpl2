# Tasks

## 1. Verifica

- [x] 1.1 Verificare a mano che il comportamento corrisponda allo scenario: in una directory di appoggio un modulo `q1.cpl` e un programma con `var int q1 := 1` seguito da `import q1`, compilati ed eseguiti, falliscono con `name already in context` (exit 1)
- [x] 1.2 Verificare a mano lo scenario del superlevel: un modulo con `var int x := 1` e una `func int f()` che dichiara `var int x := 2` e restituisce `x`; `? f()` stampa `2` e `? x` stampa `1`
- [x] 1.3 Verificare con `grep -rn "first-wins" openspec/specs` che nessuna spec principale descriva più l'import come first-wins, una volta archiviata la change

## Workflow follow-up

- Archiviare la change sincronizzando `interpreter-contexts`.
