#pragma once 

#include <vector>

#include "gc.h"
#include "cplobject.h"
#include "pcodeinterp.h"

// --- il ciclo di esecuzione dei pcode ---

//#define PRINT_PCODE_EXECUTION

class interp {
public:
  vector<obj*> stack;
  int sp,pc,currentSourceLine;
  contextObj* context;
  pcodeProgram* prg;
  bool stop;
  gc_array_<obj> *stack_gc;
  contextObj* saved_ctx; 
  //
  explicit interp(contextObj* c, pcodeProgram* p):context{c},prg{p},stack_gc{new gc_array_<obj>(stack)}{init();}
  void init(){
	sp=-1;pc=0;stop=false;
	currentSourceLine=0;
	stack.reserve(20);
  }
  virtual ~interp(){stack_gc->unlock();};
  //
  
#define RUN_WITH_SWITCH

  void run() {
#ifdef RUN_WITH_SWITCH
    static void* pcodejump[256];
    static bool initPcodeJumps=true;
    if (initPcodeJumps){
      for(int i=0;i<256;i++) pcodejump[i]=&&default_pcode;
      pcodejump[P_PLUS]=&&p_plus;
      pcodejump[P_MINUS]=&&p_minus;
      pcodejump[P_LT]=&&p_lt;
      pcodejump[P_LE]=&&p_le;
      pcodejump[P_POP]=&&p_pop;
      pcodejump[P_LOAD]=&&p_load;
      pcodejump[P_INT_CONST]=&&p_int_const;
      pcodejump[P_STORE_RESULT]=&&p_store_result;    
      pcodejump[P_GOTO]=&&p_goto;
      pcodejump[P_IF_FALSE]=&&p_if_false;
      pcodejump[P_CALL]=&&p_call;
      pcodejump[P_ENDPROC]=&&p_endproc;
      pcodejump[P_ENDFUNC]=&&p_endfunc;
      pcodejump[P_ENDPARM]=&&p_endparm;
      pcodejump[P_LINE]=&&p_line;
      initPcodeJumps=false;
    } 
#endif	  
	stop=false;  
	while(!stop){
#ifdef PRINT_PCODE_EXECUTION
	  //int instr=prg->get(pc)->getCode();
	  cout << "pc:" << pc << " sp:" << sp << " sz:" << stack.size() << " cap:" << stack.capacity() << " " << (*prg)[pc].print() << endl;
	  //cout << "pc:" << pc << " sp:" << sp << " " << prg->get(pc)->getCode() << " " << prg->get(pc)->print() << endl;
#endif
#ifdef RUN_WITH_SWITCH
      const pcode& ppp=(*prg)[pc];
      goto *pcodejump[ppp.getCode()];
      p_plus: stack[sp-1]=stack[sp-1]->plus(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_minus:stack[sp-1]=stack[sp-1]->minus(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_lt:stack[sp-1]=stack[sp-1]->lt(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_le:stack[sp-1]=stack[sp-1]->le(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_pop:stack.pop_back();sp--;goto endpcode;
      p_load:stack.push_back(context->load(ppp.getIntValue()));sp++;goto endpcode;
      p_int_const: stack.push_back(ppp.getObjValue()); sp++; goto endpcode;
      p_store_result:context->store_result(stack[sp]);goto endpcode;
      p_goto:pc=prg->getLabelPos(ppp.getIntValue());goto endpcode;
      p_if_false:{
		const obj* v=stack[sp--];stack.pop_back();
		if (v!=theTrue && v!= theFalse) throw out_of_range("if with a non boolean expression");
        if (v==theFalse) pc=prg->getLabelPos(ppp.getIntValue());
	    }
        goto endpcode;
      p_call:stack[sp-ppp.getIntValue()]->call(ppp.getIntValue(),*this);goto endpcode;
      p_endproc:stop=true;goto endpcode;
      p_endfunc:stop=true;goto endpcode;
      p_endparm:stop=true;goto endpcode;
      p_line: currentSourceLine=ppp.getIntValue();/*ppp.exec(*this);*/goto endpcode;
      default_pcode: ppp.exec(*this);
	  endpcode:
#else      
	  (*prg)[pc].exec(*this);
#endif	  
	  pc++;
	}
  }
};
