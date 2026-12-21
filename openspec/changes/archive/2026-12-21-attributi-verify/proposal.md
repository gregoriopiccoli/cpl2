# Proposta: verify conosce i float, i tipi e i valori degli attributi

## Why

Su `purefunctions.cpl` `verify` dà 13 `not proved` per una sola espressione,
`math.Hypot(x.x - y.x, x.y - y.y)`, perché:

- non conosce l'aritmetica dei `float`: anche con `func float! f(float! a, float! b)`, `a - b` è
  `operand not proved` e il risultato non è un argomento valido per `math.Hypot`;
- non conosce gli attributi: `x.x` è un valore qualunque (nil, int, bool, oggetto), anche se `point`
  lo dichiara `float`;
- non sa niente dei valori degli attributi: dopo `p.n := 3`, `assert p.n = 3` è `not proved`.

Gli attributi sono il modo normale di tenere lo stato in cpl2: senza di loro `verify` non dice quasi
niente sui metodi.

## What Changes

**A. Aritmetica e confronti per genere.** Con operandi di genere noto e non nil: `float` con `float` o
`int` in `+ - * /`, unario `-` e confronti dà un `float` (o un `bool`) senza `operand` né `overflow`;
`div`/`mod` con un `float` è un errore certo; `str + str` dà una stringa, i confronti fra stringhe, fra
`date` e `datetime`, fra `clocktime` sono definiti; le altre combinazioni sono errori certi.

**B. Il tipo dichiarato degli attributi.** `o.x` con `o` di una classe non generica del modulo (tabella
dei membri nota) e `x` un suo attributo è un valore del tipo dichiarato di `x`, nil compreso, su
qualunque ricevente (una derivata non può ridichiarare un attributo). Un attributo `T!` con un valore
iniziale è **non nil**:
- come **fatto** su un'istanza esatta di una classe del modulo i cui inizializzatori (in tutta la
  gerarchia) non eseguono codice;
- altrimenti come **ipotesi segnalata**: un obbligo dimostrato solo grazie a lei è
  `proved assuming attributes`. L'ipotesi esclude un caso raro: una classe (anche di un altro modulo)
  con una base precedente il cui inizializzatore chiama un metodo che legge l'attributo prima che sia
  inizializzato.

**C. I valori degli attributi.** Il valore di un attributo è una funzione dell'identità dell'oggetto e
della versione dello stato, come oggi la lunghezza dei contenitori:
- due letture dello stesso attributo dello stesso oggetto, senza scritture né chiamate in mezzo, danno
  lo stesso valore;
- dopo una scrittura **precisa** `o.x := v` vale `o.x = v`, e gli altri attributi e gli altri oggetti
  non cambiano (`o.x` di un altro oggetto cambia solo se è lo stesso oggetto);
- sono precise le scritture su `this` in un metodo (nuda, `x := v`, o `this.x := v`) e quelle su
  un'istanza esatta di una classe senza invarianti, di un attributo non protetto da uno stato; le
  altre scritture (un ricevente non esatto, un invariante, un attributo protetto) sono seguite dagli
  effetti di una chiamata, perché possono eseguire codice;
- una chiamata rende sconosciuti tutti gli attributi di tutti gli oggetti (come oggi le variabili del
  modulo);
- `C()` di una classe senza `Init` né inizializzatori dà un oggetto nuovo, diverso da quelli esistenti,
  con tutti gli attributi nil;
- in un metodo un nome nudo che è un attributo della classe è l'attributo di `this`;
- gli attributi letti all'ingresso dell'unità sono ingressi: compaiono nel controesempio (`p.n = 3`), e
  un obbligo che ne dipende può essere `refuted` se la classe non ha invarianti.

**Esito nuovo.** `proved assuming attributes`, come `proved assuming laws`; con entrambe le ipotesi
`proved assuming laws and attributes`. Il riepilogo conta ciascuno a parte.

**Fuori:** classi generiche e di altri moduli, attributi `local` letti da fuori (già `member x of C`
refuted), attributi di tipo `with`, `C.x` letto dalla classe, contenitori dentro gli attributi
(lunghezza ed elementi restano quelli di oggi), invarianti di classe come ipotesi, valori dei `float`
(si sa solo che sono float).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: aritmetica e confronti per genere, tipi e valori degli attributi, l'esito
  `proved assuming attributes` e il riepilogo.

## Impact

- `verify.cpp`: `aritmetica()` e i confronti; la tabella dei membri (`leggiClassi`: tipo, valore
  iniziale, `GUARD`, invarianti); `LOADX`/`STOREX`, `LOAD`/`STORE` di un attributo in un metodo; le
  versioni dello stato (scrittura di attributo, di contenitore, effetti) e le funzioni `at…` degli
  attributi; `C()`; il rapporto (`chiedi` con le ipotesi sugli attributi, il riepilogo).
- `verify_test.sh` (le righe `proved assuming ...` senza `--all`, il riepilogo).
- Molti `.ver` di `test/verifica/` cambiano (operazioni su float e attributi): confronto
  vecchio/nuovo e rigenerazione dopo il controllo; nuove fixture `test/verifica/aritmetica_generi.cpl`,
  `attributi_tipi.cpl`, `attributi_valori.cpl`, casi in `controesempi.cpl`.
- `docs/verify in cpl2.md`, `verify.cpl`, `AGENTS.md`; `purefunctions.cpl` come esempio.
