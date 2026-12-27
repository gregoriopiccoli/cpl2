## Why

`event` e `observer` sono nella grammatica ma non girano (`pcode not implemented: EVENT`). Nel vecchio cpl l'osservatore si aggiungeva a runtime con
`AddObserver`, che cercava metodi con il nome dell'evento: un nome sbagliato si ignorava in silenzio, e un verificatore non puo' dire niente. Qui
l'osservatore si dichiara nella firma, con la variabile che osserva, cosi' `verify` conosce chi osserva, quale evento e che cosa puo' modificare.

## What Changes

- `event nome(parametri)` in una classe o in un modulo: una proc senza corpo. Emetterlo e' chiamarla, e lo puo' fare solo chi lo dichiara.
- `proc p(...) observer t.evento`: la proc gira quando l'oggetto che sta in `t` emette. `t` e' un attributo della classe, o una variabile o un modulo
  importato per una proc del modulo. Il collegamento segue la variabile.
- L'evento e' un contratto: `modifies` (che cosa del mondo di chi emette gli osservatori possono cambiare), un `pre` con la freccia, `until cond`, che
  ferma gli altri osservatori.
- Una risposta degli osservatori e' un parametro `@` dell'evento.
- `verify` controlla ogni osservatore contro l'evento, e usa l'evento dopo un'emissione.

## Capabilities

### New Capabilities
- `events`: dichiarare ed emettere un evento, `until`, errori
- `event-observers`: dichiarare un osservatore, il collegamento, la firma

### Modified Capabilities
- `contract-verifier`: obblighi di chi emette e di chi osserva, fatti che restano dopo un'emissione
- `pure-functions`: emettere un evento non e' puro

## Impact

`cpl2.gram`, `parser.c`, `pcodes.*`, `interpreter.cpp`, `misto.c` (passi dell'interprete), `domande.c`, `verify.cpp`, prove, manuali. Si usano i pcode `EVENT`
(78), `OBSERVER` (81) ed `EMITEVENT` (88), gia' numerati e mai eseguiti: nessun programma che girava cambia, quindi nessuna compatibilita' da
mantenere. `observer` senza un nome dopo, oggi accettato e ignorato, diventa un errore di sintassi.
