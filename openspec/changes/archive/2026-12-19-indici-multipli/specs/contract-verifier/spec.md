## ADDED Requirements

### Requirement: verify e gli indici multipli
`verify` SHALL trattare `MULTISLICE n` su un generico del modulo come `GENERIC_INST n` (istanziazioni
risolte, parametri valore) e su ogni altro valore come `SLICE` (opaco), e `MULTISTORESLICE n` come
`STORESLICE` (opaco). Un `.pcd` con questi pcode non SHALL fermare un'unita' come `unsupported`.

#### Scenario: un assert dopo un indice multiplo
- **WHEN** una func del modulo esegue `var array[any] m := [[1]]`, `var any x := m[0, 0]`, `var int k := 2` e `assert k = 2`
- **THEN** `verify --all` riporta l'`assert` come `proved`
