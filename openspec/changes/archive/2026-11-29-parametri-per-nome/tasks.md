# Tasks

## 0. Base di confronto

- [x] 0.1 Prima di toccare il codice: copia di `interpreter` nello scratchpad; `Ir` totali callgrind su `fib(22)` e su un benchmark di chiamate di metodi con parametri posizionali (p-code compilato una volta e riusato per prima e dopo); 7 tempi di `fib(32)`; numeri salvati nello scratchpad

## 1. Interprete

- [x] 1.1 `nomeParmObj` e `pcodeNamedParm` (marcatore creato al caricamento e tenuto con `lockgc_ptr`, D1); `case P_NAMEDPARM` in `makePCode()`; `make` verde
- [x] 1.2 `CALL_CON_NOMI`, `P_CALL_NAMED` interno e `pcodeCallNamed` (D2) scelto da `makePCode` per operando `>=CALL_CON_NOMI`, con l'errore per i chiamati che non sono `procObj`; `pcodeCall` e `p_call` non toccati (`git diff` lo mostra); `make` verde, `./runtest` verde
- [x] 1.3 `procObj::callPerNome` con il corpo di `call` in `chiama<bool>` (D3) e `procParm::initParmsPerNome`; `initParms` non toccato; `named_parm.cpl` stampa le attese scritte nel file

## 2. Test

- [x] 2.1 `test/named_parm.cpl` (il file d'esempio, più func con default saltati, metodo, promozione int -> float su un parametro per nome, ordine invertito) + `.out` verificato a mano contro le attese
- [x] 2.2 `test/named_parm_err.cpl` di sola compilazione con i quattro casi d'errore commentati; verifica a mano, un caso alla volta, dei messaggi della spec

## 3. Verifica complessiva e documentazione

- [x] 3.1 `make && ./runtest` verde
- [x] 3.2 Stessi programmi e stesso p-code di 0.1: `Ir` callgrind non superiori alla base, 7 tempi di `fib(32)` contro il riferimento; riportare i numeri. Se i conteggi crescono, fermarsi e cercare la causa prima di proseguire
- [x] 3.3 `AGENTS.md`: conteggio dei pcode implementati, chiamate con parametri per nome (formato dell'operando, marcatore, `pcodeCallNamed` scelto al caricamento, ingresso separato e vincolo di zero istruzioni sul percorso posizionale)

## Workflow follow-up

- Archiviare il change (sync della nuova spec `named-parameters`) e poi committare.
