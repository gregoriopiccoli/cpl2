# Proposta

## Perché

La sintassi permette già di passare un parametro per nome (`p(1, b:=2)`, `p(b:=2, 1)`) e il
compilatore lo traduce: `NAMEDPARM b` prima del valore e `CALL 1000000+n`, dove n conta gli
elementi messi sullo stack (valori e nomi). L'interprete invece si ferma: `NAMEDPARM` è
`not impl!` e un `CALL` con il segnale indicizzerebbe lo stack un milione di posizioni più in
basso. `named_parm.cpl` mostra il comportamento atteso e deve diventare un test.

## Cosa cambia

- `NAMEDPARM <nome>` (pcode 70, già definito ed emesso) viene implementato: mette sullo stack un
  marcatore con il nome del parametro, che precede il valore.
- `CALL` con operando >= 1000000 indica una chiamata con parametri per nome: gli elementi sullo
  stack sono `operando-1000000`. La chiamata di proc, func e metodi assegna i valori così:
  - i valori senza nome vanno ai parametri per posizione, nell'ordine in cui compaiono (anche se
    compaiono dopo un parametro per nome: `p(b:=2, 1)` dà `a=1`);
  - i valori con nome vanno al parametro con quel nome;
  - i parametri non passati prendono il default o `nil`, come oggi.
- Errori a runtime: nome che non è un parametro, parametro passato due volte (per posizione e per
  nome, o due volte per nome), troppi valori posizionali, parametri per nome verso qualcosa che
  non è una proc/func/metodo (builtin, classe).
- Una `CALL` con il segnale si riconosce **al caricamento** e diventa un pcode distinto, con un
  ingresso separato nella chiamata di proc/func/metodi: le chiamate senza parametri per nome
  eseguono esattamente il codice di oggi (stesso p-code, nessuna istruzione in più, verificato
  con callgrind).
- `named_parm.cpl` diventa `test/named_parm.cpl` con il suo `.out`, completato con func,
  metodi, default e promozione di tipo; i casi d'errore in un test di sola compilazione.

## Capacità

### Nuove capacità
- `named-parameters`: passaggio di parametri per nome nelle chiamate di proc, func e metodi,
  con le regole di abbinamento ai parametri e gli errori.

### Capacità modificate
Nessuna.

## Impatto

- `interpreter.cpp`: `pcodeNamedParm`, `pcodeCallNamed`, `makePCode`, `procObj::callPerNome`
  (corpo di `call` condiviso), `procParm::initParmsPerNome`. Invariati `pcodeCall`, `p_call` in
  `run()` e `procParm::initParms`.
- `pcodeinterp.h`: classi `pcodeNamedParm` e `pcodeCallNamed` (codice interno), il marcatore del
  nome.
- Compilatore e grammatica: nessuna modifica.
- `test/`, `AGENTS.md` (conteggio dei pcode implementati, nota sulla chiamata).
