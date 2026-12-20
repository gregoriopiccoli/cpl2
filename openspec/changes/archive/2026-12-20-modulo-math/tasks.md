# Tasks

## 1. Le macro

- [x] 1.1 `NATIVE_MODULE_PURO(m)` (namespace come `NATIVE_MODULE`, `bi_puro=true`)
- [x] 1.2 Parametri `P_NOTFLOAT` (`double`) e `P_NOTNUM` (`(int|float)!`, `const obj*`); risultati `BI_RIT_float` e `BI_RIT_num` (`int|float`, costruito una volta e rilasciato in `releaseSysObjs`)
- [x] 1.3 Le costanti `Pi`, `E`, `Inf` come nomi del modulo (fabbriche scritte a mano, come `File`)

## 2. Le funzioni

- [x] 2.1 Controllo di dominio comune (`nan` da argomenti non `nan`) e il controllo "entra in un int"
- [x] 2.2 Esponenziali, potenze, trigonometria (`float`)
- [x] 2.3 `Abs`, `Sqr`, `Min`, `Max`, `Clamp`, `Pow` che restano interi, con `integer overflow`
- [x] 2.4 `Floor`, `Ceil`, `Round`, `Trunc`, `Sign`, `Gcd`, `Lcm`, `IsNan`, `IsInf`, `IsFinite`
- [x] 2.5 Callgrind: `fib(22)` e il ciclo di metodi invariati (solo l'avvio)

## 3. Test

- [x] 3.1 `test/math_mod.cpl` + `.out`: ogni funzione, gli scenari, gli errori nei `try`, una func pura e una legge che usano `math`
- [x] 3.2 `test/math_mod_err.cpl` (compile-only: un errore non preso, lo stderr atteso in un commento)
- [x] 3.3 `runtest`, `verify_test.sh`, `repl_test.sh`

## 4. Documentazione

- [x] 4.1 `docs/moduli in cpl2.md`: sezione `math` con esempi eseguiti, "Cosa non c'è ancora"
- [x] 4.2 `AGENTS.md` (moduli nativi), `todo.md`
