/* Elenco dei PCode con il loro testo, per stamparli o tradurli nell'assmbler 

APPUNTI PER LO SVILUPPO DEI PCODE

FUNC
Il pcode viene dopo la dichiarazione di tipo, quindi deve prendere dalla cima dello stack il suo tipo

CLASS
Segue sempre un pcode INHERTIT con il conteggio delle classi da cui deriva.
0 se non ci sono derivazioni.
Se ci sono derivazioni ci sono i pcode che mettono il riferimento alle classi nello stack e quindi il pcode INHERIT con il numero di classi da considerare.

VAR
trova i tipo nello stack, siccome possono essere dichiarate tante variabili segue la POP che elimina il tipo dallo stack

IF_AND
IF_OR
sono i pcode per la shortcut delle booleane, a differenza delle altre IF non devono fare la POP del valore

IF_TRUE
IF_FALSE
eseguono un salto condizionato, consumano la cima dello stack

ASSERT
ha il numero di cose nello stack (1 o 2), prima il valore di check e in cima l'eventuale messaggio

IMPORT
FROM
nello stack i moduli da importare, hanno il numero di cose lasciate sullo stack
COSI' NON FUNZIONA ...

CALL
il numero dei parametri è value%1000
se il numero è maggior di 1000 ci sono parametri nominati
*/

char* pcodetxt[256];

int initpcodetxt(){
	int i;
	for(i=0;i<256;i++) pcodetxt[i]=(char*)"";
    pcodetxt[0]=(char*)"--";	
    
	// --- operazioni ---
	pcodetxt[P_PLUS]=(char*)"PLUS";       // 1
	pcodetxt[P_MINUS]=(char*)"MINUS";     // 2
	pcodetxt[P_MULT]=(char*)"MULT";       // 3
	pcodetxt[P_MOD]=(char*)"MOD";         // 5
	pcodetxt[P_UMINUS]=(char*)"UMINUS";   // 6
	pcodetxt[P_IDIV]=(char*)"IDIV";       // 7

	pcodetxt[P_LT]=(char*)"LT";           //  8
	pcodetxt[P_LE]=(char*)"LE";           //  9
	pcodetxt[P_EQ]=(char*)"EQ";           // 10
	pcodetxt[P_GE]=(char*)"GE";           // 11
	pcodetxt[P_GT]=(char*)"GT";           // 12
	pcodetxt[P_NE]=(char*)"NE";           // 13
	pcodetxt[P_LT_LT]=(char*)"LT_LT";     // 14
	pcodetxt[P_LE_LT]=(char*)"LE_LT";     // 15
	pcodetxt[P_LT_LE]=(char*)"LT_LE";     // 16
	pcodetxt[P_LE_LE]=(char*)"LE_LE";     // 17

	pcodetxt[P_NOT]=(char*)"NOT";         // 18
	pcodetxt[P_AND]=(char*)"AND";         // 19
	pcodetxt[P_OR]=(char*)"OR";           // 20
	pcodetxt[P_IS]=(char*)"IS";           // 71

	// --- costanti ---
	pcodetxt[P_NIL]=(char*)"NIL";         // 21
	pcodetxt[P_TRUE]=(char*)"TRUE";       // 22
	pcodetxt[P_FALSE]=(char*)"FALSE";     // 23
	pcodetxt[P_INT_CONST]=(char*)"INT_CONST";     // 24
	pcodetxt[P_STR_CONST]=(char*)"STR_CONST";     // 25
	pcodetxt[P_FLOAT_CONST]=(char*)"FLOAT_CONST"; // 26
	pcodetxt[P_DATE_CONST]=(char*)"DATE_CONST";   // 27
	pcodetxt[P_DATETIME_CONST]=(char*)"DATETIME_CONST"; // 28
	pcodetxt[P_TIME_CONST]=(char*)"TIME_CONST";   // 29
	pcodetxt[P_ARRAY]=(char*)"ARRAY";     // 30
	pcodetxt[P_DICT]=(char*)"DICT";       // 31
	pcodetxt[P_TUPLE]=(char*)"TUPLE";     // 32

	// --- programma ---
	pcodetxt[P_LINE]=(char*)"LINE";       // 33
	pcodetxt[P_LABEL]=(char*)"LABEL";     // 34
	pcodetxt[P_GOTO]=(char*)"GOTO";       // 35
	pcodetxt[P_IF_FALSE]=(char*)"IF_FALSE"; // 36
	pcodetxt[P_IF_TRUE]=(char*)"IF_TRUE"; // 37
	pcodetxt[P_IF_OR]=(char*)"IF_OR";     // 38
	pcodetxt[P_IF_AND]=(char*)"IF_AND";   // 39
	pcodetxt[P_CALL]=(char*)"CALL";       // 40
	pcodetxt[P_POP]=(char*)"POP";         // 44
	pcodetxt[P_CASE]=(char*)"CASE";       // 107
	pcodetxt[P_FOR_TO]=(char*)"FOR_TO";   // 108
	pcodetxt[P_FOR_DOWNTO]=(char*)"FOR_DOWNTO"; // 109
	pcodetxt[P_FOR_TEST]=(char*)"FOR_TEST"; // 110
	pcodetxt[P_FOR_NEXT]=(char*)"FOR_NEXT"; // 111
	pcodetxt[P_FOREACH_INIT]=(char*)"FOREACH_INIT"; // 112
	pcodetxt[P_FOREACH_VAR]=(char*)"FOREACH_VAR"; // 113
	pcodetxt[P_FOREACH_KEY]=(char*)"FOREACH_KEY"; // 114
	pcodetxt[P_FOREACH_NEXT]=(char*)"FOREACH_NEXT"; // 115
	pcodetxt[P_COMPR_APPEND]=(char*)"COMPR_APPEND"; // 116
	
    // -- dichiarazioni ---	
	pcodetxt[P_FUNC]=(char*)"FUNC";         // 41
	pcodetxt[P_PROC]=(char*)"PROC";         // 42
	pcodetxt[P_CLASS]=(char*)"CLASS";       // 43
	pcodetxt[P_ABSTRACT]=(char*)"ABSTRACT"; // 78
	pcodetxt[P_EVENT]=(char*)"EVENT";       // 85 
	pcodetxt[P_ENDPROC]=(char*)"ENDPROC";   // 86 
	pcodetxt[P_ENDFUNC]=(char*)"ENDFUNC";   // 87
	pcodetxt[P_EMITEVENT]=(char*)"EMITEVENT"; // 88
	pcodetxt[P_ENDCLASS]=(char*)"ENDCLASS"; // 96
    pcodetxt[P_INHERIT]=(char*)"INHERIT";   // 97
    
	// --- tipi di base ---
	pcodetxt[P_INT_TYPE]=(char*)"INT_TYPE";     // 45
	pcodetxt[P_STR_TYPE]=(char*)"STR_TYPE";     // 46
	pcodetxt[P_BOOL_TYPE]=(char*)"BOOL_TYPE";   // 47
	pcodetxt[P_FLOAT_TYPE]=(char*)"FLOAT_TYPE"; // 48
	pcodetxt[P_DATE_TYPE]=(char*)"DATE_TYPE";   // 49
	pcodetxt[P_DATETIME_TYPE]=(char*)"DATETIME_TYPE"; // 50
	pcodetxt[P_TIME_TYPE]=(char*)"TIME_TYPE";   // 51
	pcodetxt[P_ANY_TYPE]=(char*)"ANY_TYPE";     // 52
	pcodetxt[P_ARRAY_TYPE]=(char*)"ARRAY_TYPE"; // 53
	pcodetxt[P_DICT_TYPE]=(char*)"DICT_TYPE";   // 54
	pcodetxt[P_TUPLE_TYPE]=(char*)"TUPLE_TYPE"; // 55
	pcodetxt[P_FUNC_TYPE]=(char*)"FUNC_TYPE";   // 56
	pcodetxt[P_PROC_TYPE]=(char*)"PROC_TYPE";   // 57
	pcodetxt[P_OR_TYPE]=(char*)"OR_TYPE";       // 58
	pcodetxt[P_NOT_TYPE]=(char*)"NOT_TYPE";     // tipo che rifiuta il valore nil

	// --- variabili ---
	pcodetxt[P_VAR]=(char*)"VAR";               // 59
	pcodetxt[P_VAR_STORE]=(char*)"VAR_STORE";   // 60

	pcodetxt[P_LOAD]=(char*)"LOAD";                     // 61
	pcodetxt[P_LOAD_RESULT]=(char*)"LOAD_RESULT";       // 62
	pcodetxt[P_LOAD_INHERITED]=(char*)"LOAD_INHERITED"; // 63
	pcodetxt[P_LOADREF]=(char*)"LOADREF";               // 83
	pcodetxt[P_LOADX]=(char*)"LOADX";                   // 64
	pcodetxt[P_SLICE]=(char*)"SLICE";                   // 65

	pcodetxt[P_STORE]=(char*)"STORE";               // 66
	pcodetxt[P_STORE_RESULT]=(char*)"STORE_RESULT"; // 67
	pcodetxt[P_STOREX]=(char*)"STOREX";             // 68
	pcodetxt[P_STORESLICE]=(char*)"STORESLICE";     // 69
	pcodetxt[P_NAMEDPARM]=(char*)"NAMEDPARM";       // 70
	pcodetxt[P_PARMNAME]=(char*)"PARMNAME";         // 82
    pcodetxt[P_PARM]=(char*)"PARM";                 // 89
    pcodetxt[P_PARM_REF]=(char*)"PARM_REF";         // 90
    pcodetxt[P_PARM_VA]=(char*)"PARM_VA";           // 91
    pcodetxt[P_PARM_VD]=(char*)"PARM_VD";           // 92
    pcodetxt[P_PARM_DEFAULT]=(char*)"PARM_DEFAULT";       // 93
    pcodetxt[P_ENDPARM_DEFAULT]=(char*)"ENDPARM_DEFAULT"; // 95
    pcodetxt[P_ENDPARM]=(char*)"ENDPARM";           // 94
    
	pcodetxt[P_TRY]=(char*)"TRY";         // 72
	pcodetxt[P_CATCH]=(char*)"CATCH";     // 73
	pcodetxt[P_RAISE]=(char*)"RAISE";     // 74
	pcodetxt[P_ASSERT]=(char*)"ASSERT";  // 98
	pcodetxt[P_PRE]=(char*)"PRE";        // 99
	pcodetxt[P_POST]=(char*)"POST";      // 100

	pcodetxt[P_PCODEEND]=(char*)"PCODEEND"; // 76

	pcodetxt[P_LOCAL]=(char*)"LOCAL";     // 79
	pcodetxt[P_CONST]=(char*)"CONST";     // 80
	pcodetxt[P_OBSERVER]=(char*)"OBSERVER"; // 81

	pcodetxt[P_PRINT]=(char*)"PRINT";     // 84
	
	pcodetxt[P_COMMENT]=(char*)"#";       // 77     
	
	pcodetxt[P_IMPORT]=(char*)"IMPORT";   // 101
	pcodetxt[P_FROM]=(char*)"FROM";       // 102
	pcodetxt[P_IMPORTID]=(char*)"IMPORTID";   // 103
	pcodetxt[P_IMPORTIDX]=(char*)"IMPORTIDX"; // 104
	
	pcodetxt[P_IMPLEMENTS]=(char*)"IMPLEMENTS"; // 105
    
    pcodetxt[P_TODO]=(char*)"TODO"; //117
    pcodetxt[P_LOAD_LOCAL]=(char*)"LOAD_LOCAL"; //118
    pcodetxt[P_STORE_LOCAL]=(char*)"STORE_LOCAL"; //119
    pcodetxt[P_LOAD_MODULE]=(char*)"LOAD_MODULE"; //120
    pcodetxt[P_STORE_MODULE]=(char*)"STORE_MODULE"; //121
    pcodetxt[P_CLASSUSE]=(char*)"CLASSUSE"; //122
    pcodetxt[P_THISMODULE]=(char*)"THISMODULE"; //123
    pcodetxt[P_THIS]=(char*)"THIS"; //124
    pcodetxt[P_ENUM]=(char*)"ENUM"; //125
    pcodetxt[P_TYPEDECL]=(char*)"TYPEDECL"; //126
    pcodetxt[P_WITH_TYPE]=(char*)"WITH_TYPE"; //127
    pcodetxt[P_ENDWITH]=(char*)"ENDWITH"; //128
    pcodetxt[P_LOAD_REF_LOCAL]=(char*)"LOAD_REF_LOCAL"; //129
    pcodetxt[P_STORE_REF_LOCAL]=(char*)"STORE_REF_LOCAL"; //130
    pcodetxt[P_PARM_REF_DEFAULT]=(char*)"PARM_REF_DEFAULT"; //131
    pcodetxt[P_ASSUME]=(char*)"ASSUME"; //132
    pcodetxt[P_ENDTRY]=(char*)"ENDTRY"; //133
    pcodetxt[P_ENDCATCH]=(char*)"ENDCATCH"; //134
    pcodetxt[P_FINALLY]=(char*)"FINALLY"; //135
    pcodetxt[P_ENDFINALLY]=(char*)"ENDFINALLY"; //136
    pcodetxt[P_RIBALTA]=(char*)"RIBALTA"; //137
    pcodetxt[P_NOMI]=(char*)"NOMI"; //138
    pcodetxt[P_BUILTIN_MOD]=(char*)"BUILTIN_MOD"; //139
    pcodetxt[P_BLOCK_VAR]=(char*)"BLOCK_VAR"; //140
    pcodetxt[P_BLOCK_VAR_STORE]=(char*)"BLOCK_VAR_STORE"; //141
    pcodetxt[P_CASE_TYPE]=(char*)"CASE_TYPE"; //142
    pcodetxt[P_BEGIN]=(char*)"BEGIN"; //143
    pcodetxt[P_ENDBEGIN]=(char*)"ENDBEGIN"; //144
    pcodetxt[P_GENERIC_CLASS]=(char*)"GENERIC_CLASS"; //145
    pcodetxt[P_GENERIC_INST]=(char*)"GENERIC_INST"; //146
    pcodetxt[P_LOAD_PARTIPO]=(char*)"LOAD_PARTIPO"; //147
    pcodetxt[P_GENERIC_FUNC]=(char*)"GENERIC_FUNC"; //148
    pcodetxt[P_CLASS_WITH]=(char*)"CLASS_WITH"; //149
    pcodetxt[P_GUARD]=(char*)"GUARD"; //150
    pcodetxt[P_STATE_PRE]=(char*)"STATE_PRE"; //151
    pcodetxt[P_PURE]=(char*)"PURE"; //152
    pcodetxt[P_STORE_INIT]=(char*)"STORE_INIT"; //153
    pcodetxt[P_PURE_READ]=(char*)"PURE_READ"; //154
    pcodetxt[P_TEST]=(char*)"TEST"; //155
    pcodetxt[P_TEST_SEP]=(char*)"TEST_SEP"; //156
    pcodetxt[P_IMPLEMENTS_FUNC]=(char*)"IMPLEMENTS_FUNC"; //157
    pcodetxt[P_INVARIANT]=(char*)"INVARIANT"; //158
    pcodetxt[P_CLASS_INVARIANT]=(char*)"CLASS_INVARIANT"; //159
    pcodetxt[P_MULTISLICE]=(char*)"MULTISLICE"; //160
    pcodetxt[P_MULTISTORESLICE]=(char*)"MULTISTORESLICE"; //161
    pcodetxt[P_NATIVE_ARGS]=(char*)"NATIVE_ARGS"; //162
    pcodetxt[P_NATIVE]=(char*)"NATIVE"; //163
    pcodetxt[P_MODULE_LOCAL]=(char*)"MODULE_LOCAL"; //164
    pcodetxt[P_QUESTION]=(char*)"QUESTION"; //165
    pcodetxt[P_PRINT_CONT]=(char*)"PRINT_CONT"; //166
    pcodetxt[P_EMPTY]=(char*)"EMPTY"; //167
    pcodetxt[P_DEFAULT]=(char*)"DEFAULT"; //168
    pcodetxt[P_EMPTY_OF]=(char*)"EMPTY_OF"; //169
    pcodetxt[P_EFFECTS]=(char*)"EFFECTS"; //170
    pcodetxt[P_GENERATOR_TYPE]=(char*)"GENERATOR_TYPE"; //171
    pcodetxt[P_GENERATOR]=(char*)"GENERATOR"; //172
    pcodetxt[P_YIELD]=(char*)"YIELD"; //173
    pcodetxt[P_STATE]=(char*)"STATE"; //174
    pcodetxt[P_CASE_STATE]=(char*)"CASE_STATE"; //175
    pcodetxt[P_FDIV]=(char*)"FDIV";       // 176
    pcodetxt[P_REDEF]=(char*)"REDEF"; //177
    pcodetxt[P_LISKOV]=(char*)"LISKOV"; //178
    pcodetxt[P_DELEGATE]=(char*)"DELEGATE"; //4
    pcodetxt[P_PROMISED]=(char*)"PROMISED"; //75
    pcodetxt[P_POSTS]=(char*)"POSTS"; //179
    pcodetxt[P_CHECK]=(char*)"CHECK"; //180
    pcodetxt[P_START]=(char*)"START"; //181
    pcodetxt[P_OWN]=(char*)"OWN"; //182
    pcodetxt[P_OWN_WHEN]=(char*)"OWN_WHEN"; //183
    pcodetxt[P_ENDOWN]=(char*)"ENDOWN"; //184
    pcodetxt[P_SHARED]=(char*)"SHARED"; //185
    pcodetxt[P_THREAD_TYPE]=(char*)"THREAD_TYPE"; //186
    
    return 1;
}

#ifdef __cplusplus
// in c++ inizializza il resro dei pcodes
int __pcoeds_inited=initpcodetxt();
#endif
