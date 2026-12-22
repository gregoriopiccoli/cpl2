# Tasks

## 1. Il modello

- [x] 1.1 `Val::marchio`/`marchioEsatto`, `Ctx::marchi[id]`: letterali e comprensioni marcati alla prima memorizzazione in uno slot tipizzato, costruttori tipizzati, `Keys`/`Values`/`ToArray`, limite superiore dagli slot (D1). Fatto senza `Ctx::marchi`: il marchio sta nel valore (`dich` + `marchioEsatto`), che lo porta con se' anche negli alias; anche `Clone()`. Le comprensioni restano un limite superiore (non hanno `elementi`)
- [x] 1.2 `Val::congelato`, `Ctx::congelati[id]`: `CONST`, `STORE_INIT` costante, `SLICE`/`LOADX` da un valore congelato, i valori costruiti nell'unità (D3). Fatto con `Val::congelato` (1 congelato, 2 costruito qui all'epoca `epocaNuovo`), `Stato::epoca` (cambia a `CONST`, `STORE_INIT`, effetti, cicli) e `Stato::congelatiId` (gli id congelati da un `CONST`: gli altri nomi dello stesso oggetto); un elemento letto da un congelato e' congelato
- [x] 1.3 `Ctx::ipotesiContenitori`, la terza interrogazione, il riepilogo, le righe nascoste senza `--all` (anche in `verify_test.sh`) (D5); verifica: lo scenario "il riepilogo"

## 2. Obblighi

- [x] 2.1 `type of element` su `STORESLICE`, `Append`, `Insert` (D2); verifica: gli scenari del tipo degli elementi e "un parametro tipizzato"
- [x] 2.2 `modifiable` su `STORESLICE`, `Append`, `Insert`, `Remove`, `Clear`, `STOREX` su un'istanza (D4); verifica: gli scenari della scrittura in un valore costante

## 3. Fixture e confronto

- [x] 3.1 `test/verifica/contenitori_scritture.cpl` + `.ver`, i `refuted` in `controesempi.cpl`; verifica: `./verify_test.sh`
- [x] 3.2 Confronto vecchio/nuovo `verify --all` su `test/verifica` e `test/` (nessun `proved` perso, ogni `refuted` nuovo controllato con l'interprete); `.ver` rigenerati dopo il controllo; tempo misurato

## 4. Documentazione e integrazione

- [x] 4.1 `docs/verify in cpl2.md` (obblighi nella tabella, gli esiti, 5.5), `verify.cpl` 2.7 e 3.7, `AGENTS.md`
- [x] 4.2 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; `openspec validate contenitori-verify --strict`
