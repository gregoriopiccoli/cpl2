# Spec Delta

## MODIFIED Requirements

### Requirement: La variabile del catch
`catch (T e)` SHALL dichiarare `e` nel contesto corrente con il tipo `T` e il valore preso; se il
`catch` si esegue di nuovo (in un ciclo) o un altro `catch` usa lo stesso nome, `e` SHALL essere
riassegnata con il nuovo valore e il nuovo tipo, senza `name already in context`. Se invece `e` è già
dichiarata nel contesto corrente da altro che un `catch` (`var`, parametro, import, ...), il `catch`
SHALL fallire con `name already in context` senza toccarla. Dopo il blocco `e` resta visibile con
l'ultimo valore. Per `catch (error e)` il valore è l'`error`; per ogni altro tipo è il valore lanciato
(per un errore a runtime, l'`error` stesso).

#### Scenario: due catch con lo stesso nome
- **WHEN** in un ciclo un `try` lancia alternativamente `raise("a")` e `raise(1)` con `catch (str e)` e `catch (int e)` che stampano `e`
- **THEN** stampa i valori senza errori

#### Scenario: catch su una variabile dichiarata con var
- **WHEN** il programma dichiara `var array[int] e := []` e poi un `try` interno con `raise(1)` e `catch (int e)` sta dentro un `try` esterno con `catch (error x)` che stampa `x.Message()` e poi `e`
- **THEN** stampa `name already in context` e poi `[]`

#### Scenario: var dopo un catch con lo stesso nome
- **WHEN** dopo un blocco con `catch (int e)` eseguito il programma esegue `var int e := 1`
- **THEN** è l'errore `name already in context`
