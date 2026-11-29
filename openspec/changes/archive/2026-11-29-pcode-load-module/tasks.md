# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copie dei binari `interpreter` e `compiler`; tempi (7 esecuzioni) di `fib(32)`, del benchmark ad accessi ripetuti (`rb/rep.cpl`) e di quello a oggetti (`ob.cpl`)

## 2. I due pcode nell'interprete

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_LOAD_MODULE` 120, `P_STORE_MODULE` 121, `MAX_PCODE` 121; `touch asm.c && make`; verificare con un listing scritto a mano che `asm` li riconverta byte per byte
- [x] 2.2 `contextObj`: flag `frameDiMetodo` (vero nei costruttori e in `recycle` di `methVars`/`methFuncVars`), `layoutInUso()` e `layoutCondiviso()`; classi `pcodeLoadModule`/`pcodeStoreModule` con `layoutSenzaNome` e le condizioni di D3; `case` in `makePCode`; `make` e `./runtest` verdi
- [x] 2.3 Con `.pcd` scritti a mano: posizione giusta, posizione sbagliata, nome reso locale da un `var` piu' avanti nel corpo, frame di un metodo, assegnamento con promozione e rifiutato; output identico a `LOAD`/`STORE`

## 3. Compilatore

- [x] 3.1 `parser.c`: tipo di scope "modulo" aperto da `parse()` (D1), `scopeDichiara`/`scopePosizione` estesi, `emitAccessoNome` con il caso `*_MODULE` (D2); rigenerare `cpl2.c` solo se la grammatica cambia; `make`
- [x] 3.2 Verificare con `./asm` gli scenari della spec: livello del modulo (`LOAD_LOCAL fib 0`, `tot := tot+i`), posizioni con `import`/`var`/`func`/`class`, ricorsione (`LOAD_MODULE fib 0`), contatore globale, nome dichiarato dopo la funzione (resta `LOAD`), metodo e corpo di classe (restano `LOAD`)

## 4. Test

- [x] 4.1 `test/scope_modulo.cpl` + `.out` (nome dopo `qc_mod`, che importa): ricorsione, contatore globale letto e scritto da una proc, nome reso locale piu' avanti nel corpo (ciclo con il `var` in un ramo del secondo giro), metodo che legge un nome del modulo nascosto da un campo, promozione su un nome del modulo, ricorsione mutua (resta per nome), `import` e uso del simbolo al livello del modulo; output identico a compilatore e interprete di riferimento
- [x] 4.2 Assegnamento rifiutato `g := "a"` da una proc aggiunto a `test/type_check_err.cpl` e verificato a mano: stesso messaggio
- [x] 4.3 Aggiornare i blocchi di p-code atteso nei commenti delle fixture dove compaiono nomi del modulo (`test/parm_default.cpl`, `test/simple_class.cpl`, ...), confrontandoli con `./asm`; `./runtest` verde

## 5. Verifica complessiva e documentazione

- [x] 5.1 `make && ./runtest` verde; `.pcd` vecchi (`test/q2.pcd`) eseguiti dal nuovo interprete con lo stesso output; `--gc` invariato
- [x] 5.2 `fib(32)`, accessi ripetuti e oggetti contro il riferimento (7 esecuzioni); provare il percorso veloce per `LOAD_MODULE` (e `STORE_MODULE`) e tenerlo solo se misurabilmente utile; riportare i numeri
- [x] 5.3 `AGENTS.md`: scope del modulo nel compilatore, `LOAD_MODULE`/`STORE_MODULE` e le tre condizioni, `frameDiMetodo` (da impostare in ogni futuro frame con una catena di ricerca diversa), conteggio dei pcode

## Workflow follow-up

- Archiviare il change (con sync della spec `local-variable-access`) e poi committare.
