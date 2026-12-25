#include "pcodes.h"
#include "interpreter.h"
#include "basetypes.h"
#include "pcodeinterp.h"

pcode* makePCode(int c,const char* s){
  switch(c){
	case P_PLUS:return new pcodePlus();
	case P_MINUS:return new pcodeMinus();
	case P_UMINUS:return new pcodeUMinus();
	case P_MULT:return new pcodeMult();
	case P_DIV:return new pcodeDiv();
	case P_MOD:return new pcodeMod();
	case P_IDIV:return new pcodeIDiv();
	case P_EQ:return new pcodeEq();
	case P_LT:return new pcodeLt();
	case P_LE:return new pcodeLe();
	case P_GE:return new pcodeGe();
	case P_GT:return new pcodeGt();
	case P_NE:return new pcodeNe();
	case P_POP:return new pcodePop();
	case P_INT_CONST:return new pcodeIntConst(atoi(s));
	case P_STR_CONST:return new pcodeStrConst(s);
	case P_FLOAT_CONST:return new pcodeFloatConst(s);
	case P_IMPORTID:return new pcodeImportId(s);
	case P_IMPORTIDX:return new pcodeImportIdx(s);
	case P_IMPORT:return new pcodeImport(atoi(s));
	case P_NIL:return new pcodeNil();
	case P_TRUE:return new pcodeTrue();
	case P_FALSE:return new pcodeFalse();
	case P_ARRAY:return new pcodeArray(atoi(s));
	case P_DICT:return new pcodeDict(atoi(s));
	case P_TUPLE:return new pcodeTuple(atoi(s));
	case P_VAR:return new pcodeVar(s);
	case P_VAR_STORE:return new pcodeVarStore(s);
	case P_LOAD:return new pcodeLoad(s);
	case P_LOADX:return new pcodeLoadX(s);
	case P_SLICE:return new pcodeSlice();
	case P_STORESLICE:return new pcodeStoreSlice();
	case P_STORE:return new pcodeStore(s);
	case P_STOREX:return new pcodeStoreX(s);
	case P_GOTO:return new pcodeGoto(atoi(s));
	case P_LABEL:return new pcodeLabel(atoi(s));
	case P_CALL:return new pcodeCall(atoi(s));
	case P_PARM:return new pcodeParm(s);
	case P_PARM_DEFAULT:return new pcodeParmDefault(s);
	case P_ENDPARM:return new pcodeEndParm();
	case P_ENDPARM_DEFAULT:return new pcodeEndParmDefault();
	case P_PROC:return new pcodeProc(s);
	case P_ENDPROC:return new pcodeEndProc();
	case P_FUNC:return new pcodeFunc(s);
	case P_ENDFUNC:return new pcodeEndFunc();
	case P_CLASS:return new pcodeClass(s);
	case P_INHERIT: return new pcodeInherit(atoi(s));
	case P_ENDCLASS: return new pcodeEndClass();
	case P_IF_FALSE:return new pcodeIfFalse(atoi(s));
	case P_CASE:return new pcodeCase(atoi(s));
	case P_FOR_TO:return new pcodeForTo(s);
	case P_FOR_DOWNTO:return new pcodeForDownto(s);
	case P_FOR_TEST:return new pcodeForTest(atoi(s));
	case P_FOR_NEXT:return new pcodeForNext(s);
	case P_FOREACH_INIT:return new pcodeForeachInit(atoi(s));
	case P_FOREACH_VAR:return new pcodeForeachVar(s);
	case P_FOREACH_KEY:return new pcodeForeachKey(s);
	case P_FOREACH_NEXT:return new pcodeForeachNext(atoi(s));
	case P_COMPR_APPEND:return new pcodeComprAppend(atoi(s));
	case P_IF_AND:return new pcodeIfAnd(atoi(s));
	case P_IF_OR:return new pcodeIfOr(atoi(s));
	case P_NOT:return new pcodeNot();
	case P_PRINT:return new pcodePrint(atoi(s));
	case P_PCODEEND:return new pcodePCodeEnd(atoi(s));
	case P_ANY_TYPE:return new pcodeAnyType();
	case P_NOT_TYPE:return new pcodeNotType();
	case P_IS:return new pcodeIs();
	case P_INT_TYPE:return new pcodeIntType();
	case P_BOOL_TYPE:return new pcodeBoolType();
	case P_FLOAT_TYPE:return new pcodeFloatType();
	case P_STR_TYPE:return new pcodeStrType();
	case P_ARRAY_TYPE:return new pcodeArrayType();
	case P_DICT_TYPE:return new pcodeDictType();
	case P_TUPLE_TYPE:return new pcodeTupleType(atoi(s));
	case P_OR_TYPE:return new pcodeOrType(atoi(s));
	case P_PROC_TYPE:return new pcodeProcType(atoi(s));
	case P_FUNC_TYPE:return new pcodeFuncType(atoi(s));
	case P_LINE:return new pcodeLine(atoi(s));
	case P_STORE_RESULT:return new pcodeStoreResult();
	case P_TODO:return new pcodeToDo(s);
  }
  return new pcodeNotImpl(c,s);
}

pcodeIntConst::pcodeIntConst(int v):ipcode(v),theValue{new intObj(v)}{code=P_INT_CONST;}

pcodeStrConst::pcodeStrConst(const string& v):spcode(v),theValue{new strObj(v)}{code=P_STR_CONST;}
