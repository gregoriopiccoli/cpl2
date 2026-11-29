# Design

## Contesto

- Il compilatore è già completo (`cpl2.gram`, `par_list`/`par_expr`): `p(b:=2, 1)` diventa
  `<p> NAMEDPARM b <2> <1> CALL 1000003`. Ogni argomento per nome conta 2 elementi (nome e
  valore) e porta il segnale 1000000, che si somma una volta sola: l'operando è
  `1000000 + elementi sullo stack` se c'è almeno un nome, altrimenti il numero di valori.
- `pcodeCall::exec` e il percorso veloce `p_call` di `run()` fanno
  `stack[sp-n]->call(n, interp)`. Proc, func e metodi arrivano tutti a `procObj::call`, che
  chiama `procParm::initParms(vars, interp, parmCnt)`: per ogni parametro j dichiara il valore
  in `stack[sp-parmCnt+1+j]`, o il default, o `nil`, poi toglie `parmCnt` elementi.
- I builtin (`cppFunc`) e le classi hanno un loro `call` che oggi non usa i parametri.

## Obiettivi / Non obiettivi

**Obiettivi:** chiamate per nome corrette per proc, func, metodi; **nessuna istruzione in
più** per le chiamate senza nomi (vincolo, non solo obiettivo); errori chiari.

**Non obiettivi:** parametri per nome per builtin e costruttori di classe (oggi non ricevono
nemmeno i posizionali); `PARM_REF`, `PARM_VA`, `PARM_VD` (non implementati); controlli a
compile time (il compilatore non conosce la firma del chiamato).

## Decisioni

### D1. Il marcatore del nome

`NAMEDPARM nome` mette sullo stack un oggetto `nomeParmObj` (sottoclasse di `obj` con il nome
internato; `print()` -> `<named parm b>` per il debug). Lo crea il pcode una volta al
caricamento e lo tiene con un `lockgc_ptr`, come le costanti di `INT_CONST`: nessuna
allocazione per chiamata. Si riconosce con `dynamic_cast` solo nelle chiamate segnalate, quindi
non costa nulla altrove. Non esce mai dalla chiamata: `initParmsPerNome` lo toglie con gli altri
elementi.

Alternativa scartata: codificare il nome in un intero o in una stringa sullo stack. Un valore
dell'utente potrebbe essere scambiato per un nome.

### D2. `CALL` con il segnale si riconosce al caricamento

Vincolo: le chiamate senza parametri per nome non devono eseguire nemmeno un'istruzione in più.
Quindi nessun controllo del segnale a runtime sul percorso posizionale.

`const int CALL_CON_NOMI=1000000` in un solo punto. `makePCode`, per `P_CALL` con operando
`>=CALL_CON_NOMI`, costruisce un **`pcodeCallNamed`** invece di `pcodeCall`:
- ha un codice interno `P_CALL_NAMED`, definito solo in `pcodeinterp.h` e mai emesso dal
  compilatore, fuori da `pcodejump[]`: passa da `default_pcode` -> `exec`;
- il suo `print()` mostra `CALL <operando>`, come il pcode letto dal file (trace invariata);
- tiene `n = operando-CALL_CON_NOMI`, gli elementi sullo stack;
- `exec`: se `stack[sp-n]` non è un `procObj` (`dynamic_cast`) l'errore è `named parameters
  are allowed only calling proc, func or methods`, altrimenti `callPerNome(n, interp)`.

`pcodeCall::exec` e il percorso veloce `p_call` di `run()` restano **invariati**.

Alternativa scartata: un confronto `value>=CALL_CON_NOMI` in `pcodeCall` e in `p_call`. Ramo
ben predetto, ma comunque istruzioni in più su ogni chiamata.

### D3. Un ingresso separato in `procObj` e l'abbinamento in `initParmsPerNome`

`procObj` riceve `callPerNome(int n, interp&)`, **non virtuale**: proc, func e metodi passano
tutti da `procObj::call` (i tipi derivati cambiano solo `mkVars()`, virtuale), quindi basta un
ingresso. Il corpo di `call` (guardia, `prepara`, contesto, `run`, risultato) si sposta in un
helper inline `template<bool NOMI> void chiama(int cnt, interp&)`: `call` istanzia
`chiama<false>` (che chiama `initParms` come oggi), `callPerNome` istanzia `chiama<true>` (che
chiama `initParmsPerNome`). Il ramo è risolto a compile time: il codice posizionale resta quello
di oggi. `procParm::initParms` **non cambia**.

`procParm::initParmsPerNome(vars, interp, n, nomeChiamato)`: `n` elementi da `sp-n+1`; un
vettore `fonte` di `numParametri()` puntatori a `obj` (nullptr = non passato) si riempie in un
passaggio:
- un marcatore: si cerca il parametro per nome tra gli slot del `procParm` (`posizioneDi`, i
  parametri sono pochi); assente -> `parameter 'x' not found calling <nome>`; già pieno ->
  `parameter 'x' passed twice calling <nome>`; il valore è l'elemento successivo, che si salta;
- un valore: va al prossimo indice posizionale k (che cresce solo con i posizionali);
  `k>=numParametri()` -> il `too many parameters` di oggi; già pieno (era passato per nome
  prima) -> `passed twice`.

Poi si dichiarano i parametri in ordine j come in `initParms`: `fonte[j]` se c'è, altrimenti
default o `nil`. Dichiarare in ordine mantiene la regola dei default (un default vede i parametri
prima di lui) e usa `dichiaraParametro(j,...)` con `adattabili[j]`, quindi promozione e
`--typecheck` sono quelli del caso posizionale. Infine si tolgono `n` elementi. La valutazione di
un default si fattorizza in una funzione comune alle due versioni solo se il compilato di
`initParms` non cambia (verifica con callgrind, D4).

Gli errori sono `domain_error` con il messaggio stampato su stdout, come gli altri errori di
chiamata; vengono sollevati prima di valutare i default e prima del corpo. La guardia di
`chiama` ripristina lo stato e rilascia il frame.

Alternativa scartata: riordinare lo stack in `pcodeCallNamed` e chiamare `call` con un
conteggio posizionale. Servirebbe un segnaposto per i parametri saltati, e `initParms`
dovrebbe confrontare ogni valore con il segnaposto per decidere se valutare il default:
un'istruzione in più per parametro su tutte le chiamate.

### D4. Come si verifica che le chiamate posizionali non rallentano

callgrind conta le istruzioni eseguite in modo deterministico: prima di toccare il codice si
salvano il binario di riferimento e i conteggi (`Ir` totali) su `fib(22)` e su un benchmark di
chiamate di metodi; alla fine gli stessi programmi, ricompilati con lo stesso compilatore, non
devono superare quei conteggi. A conferma, 7 tempi di `fib(32)` contro il riferimento.

## Rischi / Compromessi

- [Firma con nomi ripetuti o parametri speciali] → I parametri sono gli slot del `procParm`,
  unici per nome; `PARM_VA`/`PARM_VD`/`PARM_REF` non sono implementati.
- [Il segnale 1000000 limita a 999999 elementi] → Limite pratico irrilevante; è il formato già
  emesso dal compilatore.
- [Messaggi d'errore solo a runtime] → Il compilatore non conosce la firma del chiamato (può
  essere in un altro modulo o un valore calcolato); un controllo statico è un lavoro a parte.
