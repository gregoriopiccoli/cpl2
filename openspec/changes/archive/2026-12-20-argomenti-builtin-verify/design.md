# Design: verify controlla le chiamate ai built-in

## Context

Vedi `proposal.md`. Nell'interprete un built-in e' un `cppFunc` con la firma scritta nelle macro
`BUILTIN_FUNC`/`BUILTIN_PROC` (`P_NOTSTR(find)`, `P_ANY(value)`, `P_NOTFLOAT_DEF(base, 10.0)`, ...);
`builtinArgs` lega gli argomenti con `abbinaArgomenti` e poi, sempre, `adattaTipo` +
`tipoCompatibile`. La stampa di un built-in e' la sua firma. In `verify` un `LOAD At` e' un valore
opaco (il nome e' in `nomiBuiltin` solo per l'obbligo `name x`), `LOADX Left` e `CALL` non risolta
sono opachi con `effetti()`.

## Goals / Non-Goals

**Goals:** gli errori che `builtinArgs` dava a runtime (tipo di un argomento, `nil` in un `T!`,
troppi argomenti) diventano obblighi; il risultato e' tipizzato; i built-in puri non hanno effetti.

**Non-Goals:** gli errori di dominio dei corpi (`Left: count is negative`, `Chr: invalid code`,
`MakeDate: invalid date`, `Sqrt: argument out of domain`, indici fuori intervallo, chiavi
mancanti): restano in `verify.cpl` (3.x) e potranno diventare `pre` della tabella in una change
successiva. Le chiamate per nome e con spread (restano opache). Il valore del risultato (solo il
tipo: `At(x, s)` e' un int qualunque). I metodi su un ricevente di genere sconosciuto (opachi come
oggi). Le chiamate di un built-in passato come valore (`var any f := At` poi `f(...)`): opache.

## Decisions

### 1. La tabella come testo stampato dall'interprete

Una tabella statica di stringhe, una per built-in, nella forma della stampa senza `<`, `>` e `--
built-in`: `func int builtin.At(str! find, str! source, int! occurrence:=1)`,
`proc array.Insert(int! index, any value)`, `func float math.Sqrt(float! x)`. Il contenitore
(`builtin`, il tipo del metodo, il modulo nativo) e' la parte prima del punto. Al caricamento si
analizza in genere, risultato, parametri (tipo, nome, default). Un'annotazione separata, scritta a
mano, dice quali risultati possono essere `nil` oltre ad `any` (oggi solo `file.Open`, l'unico
`RETURN_NIL` di un risultato non `any`) e quali built-in non sono puri (`typecheck`, i moduli `time`
e `file`, i metodi di `File`, come `bi_puro` nell'interprete), e quali metodi modificano il
ricevente.

Alternativa scartata: leggere le firme eseguendo l'interprete a ogni `verify`: lento e lega
`verify` alla presenza dell'interprete.

### 2. Il controllo di sincronia

`VERIFY_FIRME=1 ./verify x` stampa la tabella, una firma per riga, in ordine. Un programma di prova
(`test/verifica/firme_builtin.cpl`, eseguito da `verify_test.sh` con l'interprete) stampa le stesse
firme (`? At`, `? "".Left`, `? math.Sqrt`, ...) e i `Dict` di `builtin`, di un valore di ogni tipo
con metodi e dei moduli nativi; lo script confronta le firme e controlla che ogni nome dei `Dict`
sia nella tabella. Un built-in aggiunto all'interprete fa fallire il test finche' la tabella non e'
aggiornata. `nomiBuiltin` diventa l'insieme dei nomi della tabella con contenitore `builtin`
(`error` compreso, che non e' una funzione: resta un nome noto ma non chiamabile come built-in).

### 3. Riconoscere il callee

Un valore porta il built-in in un campo nuovo `Val::builtin` (indice nella tabella, -1 altrimenti):
- `LOAD n` (anche `LOAD_LOCAL`/`LOAD_MODULE` no: il compilatore emette `LOAD` per i nomi non
  dichiarati) con `n` nella tabella di `builtin` e mai dichiarato (`maiDichiarato`, come per
  l'obbligo `name x`);
- `BUILTIN_MOD` seguito da `LOADX n`;
- `LOADX m` su un valore con `di` di genere esatto (`#str`, `#array`, `#dict`, `#tuple`, `#date`,
  `#datetime`, `#clocktime`; un `error` di un `catch`), con `m` metodo di quel tipo: il valore
  ricorda anche il ricevente; un accessore (`Len`) e' gia' modellato;
- `LOADX n` sul simbolo di un `import` di un modulo nativo (`time`, `file`, `math`: i nomi di
  `moduliNativi`, che vincono su un file con lo stesso nome).

### 4. La chiamata

`CALL n` senza `N`/`S` su un valore con `builtin` >= 0: per ogni parametro `j` (in ordine)
l'argomento `j` se passato, altrimenti il default (nessun obbligo) o `nil` (obbligo su `nil`);
l'obbligo `argument <param> of <f>` (con `<f>` = `At`, `str.Left`, `math.Sqrt`) con il controllo di
tipo gia' usato per `type of x` (`entra` / `delGenere`, promozione int -> float per `float`, `(int|
float)!` come int o `#float` non nil, `any` sempre vero, `any!` non nil). Con piu' argomenti dei
parametri: `arguments of <f>`, ipotesi `false` (errore certo, la verifica continua). Poi: effetti
solo se il built-in non e' puro; per un metodo che modifica il ricevente, il ricevente perde
`elementi`; il risultato come in proposal.

### 5. Test

`test/verifica/builtin.cpl` + `.ver`: argomenti giusti (proved), `nil` in un `str!` (refuted con
controesempio), un tipo sbagliato certo, troppi argomenti, un default, un metodo su una stringa, una
funzione di `math`, un built-in puro che non rende arbitraria una variabile di modulo, il risultato
usato (`var int k := At(...)` proved). Le confutazioni con ingressi vanno in `controesempi.cpl`. I
`.ver` esistenti si rigenerano dopo aver controllato le righe nuove.

## Risks / Trade-offs

- [Tabella e interprete divergono] -> il test di sincronia (decisione 2) e un commento presso
  `BUILTIN_FUNC` nell'interprete.
- [Un risultato dichiarato non nil che invece e' nil] -> `proved` sarebbe sbagliato: l'annotazione
  dei risultati annullabili e' controllata a mano su `RETURN_NIL` e sui risultati costruiti; un
  commento presso `RETURN_NIL` ricorda la tabella.
- [Un nome di `builtin` nascosto da una dichiarazione] -> solo i nomi mai dichiarati dal modulo e
  dalla funzione sono built-in; in un metodo (un campo puo' chiamarsi `At`) un `LOAD` nudo non e'
  riconosciuto.
