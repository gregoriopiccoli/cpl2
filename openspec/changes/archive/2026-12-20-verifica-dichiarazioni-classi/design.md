# Design: verify controlla le dichiarazioni di classe

## Context

Vedi `proposal.md`. In `verify.cpp` `dividiInUnita` costruisce gia' `classiModulo` (per ogni
`CLASS`: le basi lette dai `LOAD` prima di `INHERIT`/`IMPLEMENTS`, `basiNote`, `semplice`); i metodi
sono unita' `C.m`; `CLASSUSE` e' un no-op in `effetto()`. Nell'interprete le regole stanno in
`pcodeEndClass::exec`, in quest'ordine: `checkIstanziazioni`, `expandBaseClasses` (attributi,
metodi, ridefinizioni pure/protette/generiche), `checkNomiBloccati`, `checkMetodiSpeciali`,
`checkAccessori`, `checkImplementClasses`. Il primo errore ferma la dichiarazione.

## Goals / Non-Goals

**Goals:** le stesse regole, gli stessi messaggi, decisi solo leggendo il p-code del modulo; mai
`refuted` per una classe che l'interprete accetta.

**Non-Goals:** classi generiche (`GENERIC_CLASS`) e due istanziazioni dello stesso generico
(`checkIstanziazioni`); vincoli dei metodi generici ("narrower": serve il sottotipo fra vincoli);
i vincoli delle dichiarazioni generiche e `<f>` sulle func (in `verify.cpl`, 1.8-1.10); le classi
dichiarate fuori dal modulo.

## Decisions

### 0. Solo PCODEEND 0

Il compilatore scrive `PCODEEND <n>` con il numero di errori quando arriva alla fine del sorgente;
`loadPcd` accetta solo `PCODEEND 0`. `verify` legge le righe fino a `PCODEEND` e oggi controlla solo
che ci sia: con `n` > 0 il p-code e' incompleto (le parti con errori mancano o sono sbagliate) e
ogni esito sarebbe senza senso. La lettura si ferma su `PCODEEND` e lo accetta solo con operando 0,
con il messaggio gia' esistente `verify: <file> has errors`.


### 1. Una tabella dei membri per classe

Per ogni `CLASS ... ENDCLASS` del modulo, scorrendo il corpo al primo livello (le func/proc si
saltano fino alla loro fine, come fa `fineDi`):
- attributi: `VAR`/`VAR_STORE`/`BLOCK_*` del corpo della classe (nome, costante con `CONST`);
- metodi: `FUNC`/`PROC` con nome senza punto: genere, numero di parametri (i `PARM*` fino a
  `ENDPARM`, variadici e per riferimento marcati), `PURE` come primo pcode del corpo, `STATE_PRE`
  (protetto), generico (`GENERIC_FUNC` prima: numero di parametri di tipo e parametri valore
  dall'operando, `T:0`/`n=1`), il tipo del risultato e dei parametri come `TipoD` (con `valutaTipi`)
  per gli accessori;
- altri membri: `ENUM`, gli stati con nome (`CLASS_WITH ... Nome`), i parametri di tipo;
- `CLASSUSE`: i nomi bloccati della classe;
- basi e interfacce separate (`INHERIT` e `IMPLEMENTS`; oggi `InfoClasse::basi` le unisce, per `is`
  e `-c` contano uguali e resta cosi').

### 2. Le regole come nell'interprete

Una funzione `controllaClasse(nome)` ripete l'espansione dell'interprete sulle tabelle: membri
propri, poi per ogni base nell'ordine (ricorsivamente, con le basi gia' espanse in memoria) gli
ereditati, con gli stessi casi e gli stessi messaggi di `expandBaseClasses`; poi la tabella dei
bloccati (propri, poi delle basi, primo vince) contro i membri; poi metodi speciali, accessori,
conformita'. Restituisce `{ok, certo, messaggio}`: `certo` e' falso appena una base o
un'interfaccia non e' del modulo (la regola che dipende da quella base non si decide); una
violazione trovata fra membri tutti noti resta certa anche allora. I messaggi usano il nome del
modulo (`nomeModulo` del `.pcd`) come l'interprete (`class m.C: ...`).

### 3. L'obbligo nell'unita' del modulo

Al pcode `ENDCLASS` della classe, nell'unita' del modulo (che oggi salta i corpi delle classi),
l'obbligo `class <Nome>` sulla riga corrente: ipotesi costante `true` (dimostrato), `false` (errore
certo: confutato, la verifica continua come per gli altri errori certi), o sconosciuta (non
dimostrato). Non serve il risolutore. Il rapporto stampa `  error: <messaggio>` al posto del
controesempio. La verifica non cambia dopo: la classe esiste come prima.

### 4. Test e .ver

Ogni `.ver` di `test/verifica/` con classi guadagna le righe `class C proved` (con `--all`): si
rigenerano dopo aver controllato che siano tutte `proved`. Un test nuovo
`test/verifica/dichiarazioni_classi.cpl` con una classe per regola, tutte corrette tranne quelle
confutate apposta; le confutazioni stanno a livello di modulo, quindi il test esce con 1 e
`verify_test.sh` lo tratta come `classi_modulo.cpl`. Un secondo file controlla che ogni messaggio
`error:` sia identico a quello dell'interprete (un programma per regola eseguito con
`./interpreter`, confrontato a mano o nello script).

## Risks / Trade-offs

- [Divergenza fra le regole duplicate in verify e nell'interprete] -> i test confrontano i messaggi
  con l'interprete; un commento in `pcodeEndClass::exec` ricorda di aggiornare `verify.cpp`.
- [Un p-code vecchio senza `CLASSUSE`] -> nessun nome bloccato, come nell'interprete.
- [I tipi degli accessori non modellati] -> la regola non confuta (`not proved`), come richiesto
  dalla specifica.
