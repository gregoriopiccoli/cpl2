# Tasks

## 1. Abbinamento

- [x] 1.1 `NAMEDPARM` come marcatore, `CALL <n> N` letto come l'interprete (D1)
- [x] 1.2 `abbina(parametri, argomenti)` comune a funzioni del modulo, metodi e built-in, con il primo errore e il messaggio dell'interprete (D2); verifica: lo scenario "un argomento per nome"
- [x] 1.3 L'obbligo certo `arguments of f` con `error:`, anche per troppi argomenti posizionali (D3, D6); verifica: gli scenari degli errori

## 2. Chiamate risolte

- [x] 2.1 I default letterali, calcolati, assenti (D5); verifica: lo scenario "un default letterale". In piu': un `T!` non passato e senza default e' nil, controllato come con `-c` (`type of a refuted`)
- [x] 2.2 Le referenze: testa, variabile del chiamante dopo la chiamata, coda con `old` (D4); i tipi uguali (D3); verifica: gli scenari "scambia" e "una referenza di tipo diverso". La variabile resta com'e' se il corpo non scrive ne' ripassa il parametro; le referenze verso un altro modulo restano opache
- [x] 2.3 I variadici (D5); verifica: lo scenario "la lunghezza di un variadico"
- [x] 2.4 I built-in per nome (D2); verifica: `At("a", s, occurrence:=0)` dà `pre of At refuted`

## 3. Fixture e confronto

- [x] 3.1 `test/verifica/argomenti_nome.cpl` + `.ver`, i `refuted` in `controesempi.cpl`; `test/verifica/argomenti/` con un caso per errore di abbinamento, confrontato da `verify_test.sh` con lo stderr dell'interprete
- [x] 3.2 Confronto vecchio/nuovo `verify --all` su `test/verifica` e `test/` (nessun `proved` perso, ogni `refuted` nuovo controllato con l'interprete); `.ver` rigenerati dopo il controllo; tempo misurato

## 4. Documentazione e integrazione

- [x] 4.1 `docs/verify in cpl2.md` (obbligo nella tabella, 5.4, 8), `verify.cpl` 5.4 e 5.5, `AGENTS.md`
- [x] 4.2 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; `openspec validate argomenti-nome-verify --strict`
