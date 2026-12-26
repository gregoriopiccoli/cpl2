# Tasks

## 1. Prima di scrivere codice
- [x] 1.0 La change `interfaccia-esposta`
- [x] 1.1 Rivedere con il proprietario D3-D16 e le domande aperte
- [x] 1.2 Misurare in `verify` le letture che possono eseguire codice; decidere se `get_x` dev'essere `pure`

## 2. Compilatore
- [x] 2.1 `delegate` contestuale fra i modificatori di `var`, solo nel corpo di una classe e fuori da un `with`; `DELEGATE` (4)
- [x] 2.2 `pcodes.*`, `domande.c`, `misto.c`, `numeraCorpo`

## 3. Interprete
- [x] 3.1 `ENDCLASS`: la tabella degli inoltri, gli errori (D2, D3, D8, D9)
- [x] 3.2 Lettura, scrittura, metodi, accessori, metodi speciali, cicli, `nil` (D4-D6, D9, D15)
- [x] 3.3 Enum e stati (D10)
- [x] 3.4 Contratti e invarianti (D11, D12)
- [x] 3.5 `Dict`, `Clone`, `Save`; `loadPcd` con un 4 senza operando (D13)
- [x] 3.6 Callgrind: nessun costo per chi non delega

## 4. verify
- [x] 4.1 La tabella dei membri e l'obbligo `class C` con gli stessi messaggi
- [x] 4.2 Gli attributi di un oggetto che puo' delegare (D16)
- [x] 4.3 I membri inoltrati di un'istanza esatta

## 5. Prove
- [x] 5.1 `test/delega.cpl`, `test/delega_err.cpl`; con una classe decorata in un altro modulo
- [x] 5.2 `test/verifica/delega.cpl`, `controesempi.cpl`, un caso in `dichiarazioni/` per errore
- [x] 5.3 Le stesse fixture con `native auto`; interprete che raccoglie a ogni allocazione
- [x] 5.4 Programmi casuali con decoratori annidati contro un modello in Python; tutte le suite

## 6. Documenti
- [x] 6.1 Manuali `classi` (con D5 in evidenza), `verify`, `cpl2 per LLM`; `verify.cpl`, `AGENTS.md`
