# Tasks

## 1. Lessico, p-code e grammatica

- [x] 1.1 `pcodes.h`: `#define P_NOMI 138`, `#define P_BUILTIN_MOD 139`, `MAX_PCODE 139`; `pcodes.c`: `pcodetxt[P_NOMI]="NOMI"`, `pcodetxt[P_BUILTIN_MOD]="BUILTIN_MOD"`
- [x] 1.2 `parser.c`: `Dict` -> `TOK_DICTNOMI`, `builtin` -> `TOK_BUILTIN` in `getTokenCodeFromString`; righe in `testiToken[]` (`reserved word 'Dict'`, `reserved word 'builtin'`); controllare che il suggerimento `'<word>' is a reserved word and cannot be used as a name` scatti per entrambi
- [x] 1.3 `cpl2.gram`: `ref ::= BUILTIN.` (emette `BUILTIN_MOD`) e le sette forme `... DOT DICTNOMI` (emettono il prefisso come la gemella con `ID`, poi `NOMI`); dichiarare i token
- [x] 1.4 Rigenerare `cpl2.c`/`cpl2.h` con `lemon` (nessun conflitto), `make`
- [x] 1.5 Verificare che i `.pcd` di tutte le fixture esistenti siano identici a prima (vecchio e nuovo `compiler`, `cmp`)

## 2. Interprete

- [x] 2.1 `obj`: virtuali `nomiDefiniti(vector<int>&) const` (default: i metodi built-in del tipo) e `nomeTipoMetodi() const` (`nullptr`); ridefinire `nomeTipoMetodi` in `strObj`, `arrayObj`, `dictObj`, `tupleObj`, `dateObj`, `datetimeObj`, `clocktimeObj`, `erroreObj`
- [x] 2.2 `nomiDefiniti` per `contextObj` (nomi delle posizioni dichiarate), `classObj` (layout proprio + ereditati), `instanceObj` (layout della classe), `enumType` (valori)
- [x] 2.3 `pcodeNomi` (`case P_NOMI` in `makePCode`): array marcato `array[str]`, scarta nomi con un punto e `Dict`; l'array va in pila prima di riempirlo (GC)
- [x] 2.4 `pcodeBuiltinMod` (`case P_BUILTIN_MOD`): spinge `theBuiltIn`; `builtInContainer::print()` -> `<module builtin>`; `builtInContainer::store` -> `builtin: names of a native module cannot be assigned`
- [x] 2.5 callgrind: `fib(22)` e un ciclo di chiamate di metodi, `Ir` per chiamata invariati

## 3. Test

- [x] 3.1 `test/nomi_dict.cpl` + `.out`: istanza con base (attributi, metodi, `Init`, `get_x`, niente `campi.init`), classe, `this.Dict` in un metodo, modulo importato (con `test/nomi_dict_mod.cpl`, `.out` vuoto), `thismodule.Dict`, `time.Dict`, `builtin.Dict`, enum e valore di enum, `"abc".Dict`, `[1,2].Dict`, `{"a":1}.Dict`, `|1,2|.Dict`, date, `int`, `nil`, tipo `array[str]` e copia; ordine neutralizzato (dict o conteggi)
- [x] 3.2 Nella stessa fixture: `builtin.At(...)`, built-in nascosto da una func del modulo, `? builtin`, `var int At` locale assegnabile; errori in `try`: `builtin.Pippo`, `builtin.At := 1`, `At := 5` (poi `At` funziona ancora)
- [x] 3.3 `test/nomi_dict_err.cpl` (solo compilazione, stderr atteso nei commenti, verificato a mano): `var int Dict`, `o.Dict := 1`, `func int Dict()` in una classe, `var any builtin`, `builtin := 1`
- [x] 3.4 `make && ./runtest`: tutto verde

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: paragrafo su `Dict` (accessore, pcode `NOMI`, `nomiDefiniti`, parola riservata) e su `builtin` (`BUILTIN_MOD`, store rifiutato); conteggio dei pcode (137 -> 139 definiti, implementati +2)
