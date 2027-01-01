/*
Dove possibile usare sempre referenze!

DA FARE e FATTO: vedi todo.md
*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <string>
#include <cstring>
#include <cerrno>
#include <climits>
#include <vector>
#include <set>
#include <cassert>
#include <charconv>
#include <optional>
#include <chrono>
#include <random>
#include <ctime>
#include <cmath>                // il modulo math (change modulo-math)
#include <numeric>              // std::gcd (modulo math)
#include <limits>
#include <atomic>
#include <mutex>
#include "cpl2_math.h"            // con cpl2_testo.h: condivisi con il C++ tradotto (change traduzione-cpp)
#include "ankler/unordered_dense.h"

using namespace std;

static int gcOpzione=0;
// di ogni thread, perche' StoreAttr, gli osservatori e i corpi tradotti lo cambiano per un momento; typecheck(on) lo cambia
// in tutti (perTuttiIFili, turni.cpp)
static thread_local int tipocheckOpzione=0;  // accende il check di tipo nelle assegnazioni: l'interruttore e' l'opzione --typecheck/-c
static int noNativeOpzione=0;   // --no-native: ignora le librerie native, esegue i corpi cpl2
static int jitOpzione=0;        // --jit: ricompila i .cpl piu' recenti del loro .pcd prima di caricarli
// change leggi-e-test: --laws/-l esegue le istruzioni test del programma principale (il suo modulo
// e' theNomePrincipale); main stampa il riepilogo dei contatori
static int leggiOpzione=0;
// change opzioni-check: --contracts, le condizioni dei contratti; --check/-c accende tipi, contratti e test
static int contrattiOpzione=0;
static int checkOpzione=0;
static string theNomePrincipale;
static int theTestPassati=0,theTestFalliti=0,theLeggiSaltate=0;

#include "attesa.h"
#include "gc.h"
using namespace gc;

#include "cli.c"
#include "ricerca.cpp"
#include "jit.cpp"
#include "predefiniti.h"           // generato: il p-code di predefiniti.cpl (change sort-e-compare)
#include "rete.h"                // il codice di rete del modulo socket, compilato a parte
#include "archivio.h"            // gli archivi del modulo zip, compilato a parte
#include "terminale.h"           // tasti, schermo e mouse: term, compilato a parte
#include "sistema.h"             // file, cartelle, programmi lanciati e canali: os e file.Pipe, compilato a parte
#include "libreria.cpp"          // le librerie native dei moduli (change librerie-native)
#ifdef _WIN32
#include <io.h>                 // _isatty: la sessione interattiva stampa i prompt solo su un terminale
#else
#include <unistd.h>             // isatty, unlink, rmdir, _exit
#endif
#include <csignal>              // Ctrl-C nella sessione interattiva

// --- gestione della lista delle stringhe che fanno da identificatori, vengono poste in una lista e viene assegnato un numero progressivo

class StringIntern {
   std::mutex luc;                               // suo, e non il momento esclusivo: si interna anche dentro una static locale
   ankerl::unordered_dense::map<string,int> map; // mappa di interning delle stringhe
   vector<string> imap;                          // mappa inversa per riavere il valore rapidamente (si può migliorare, così salva due volte le stringhe)
   int n=0;
public:
   int add(string s){
	 std::lock_guard<std::mutex> l(luc);
	 auto ff=map.find(s);  
     if (ff!=map.end()) return ff->second;
	 map[s]=++n;
	 imap.push_back(s);
	 return n;
   }
   string get(int k){
	 std::lock_guard<std::mutex> l(luc);
	 return imap[k-1];
   }
   // il numero di s, 0 se nessuno l'ha mai internata: un nome che arriva da fuori non fa crescere la tabella
   int cerca(const string& s) {
	 std::lock_guard<std::mutex> l(luc);
	 auto ff=map.find(s);
     return ff==map.end()?0:ff->second;
   }
};

// --- il singleton che gestisce la lista degli identificatori
StringIntern theStringIntern;

// il nome come e' scritto nel sorgente, per i messaggi: una variabile di blocco ha il nome nascosto
// "x.<n>" (change scope-di-blocco), da cui si toglie il suffisso di sole cifre (old.x resta old.x)
string nomeVisibile(int intern){
  string s=theStringIntern.get(intern);
  size_t p=s.find_last_of('.');
  if (p==string::npos || p+1==s.size()) return s;
  for(size_t i=p+1;i<s.size();i++) if (s[i]<'0' || s[i]>'9') return s;
  return s.substr(0,p);
}

// un nome dichiarato due volte nello stesso contesto: fuori linea, perche' dichiaraSlot sta sul
// percorso delle chiamate e la costruzione del messaggio non deve toccarne l'inlining
[[noreturn]] __attribute__((noinline,cold)) void erroreGiaDichiarato(int intern){
  throw out_of_range(nomeVisibile(intern)+": name already in context");
}

// assegnazione a una costante (change variabili-const): solo dai percorsi per nome e da STOREX,
// fuori linea come erroreGiaDichiarato
[[noreturn]] __attribute__((noinline,cold)) void erroreCostante(int intern){
  throw domain_error(nomeVisibile(intern)+": a constant cannot be assigned");
}

// una modifica di un valore congelato da const (change const-profondo): <chi> e' il tipo (array,
// dict, tuple) o il metodo built-in (Append, ...)
[[noreturn]] __attribute__((noinline,cold)) void erroreCongelato(const char* chi){
  throw domain_error(string(chi)+": the value is constant and cannot be modified");
}

// --- i thread (change thread-a-turno), il resto in turni.cpp
// Un valore ceduto a un thread, o a una variabile shared, lascia un guscio vuoto che ricorda quale cessione e' stata: chi
// lo usa finisce nei rami d'errore di sempre (indice fuori, layout vuoto, congelato), che guardano questo numero
static std::mutex theLuCessioni;
static vector<string> theCessioni{""};
[[noreturn]] __attribute__((noinline,cold)) void erroreCeduto(int k){
  string m;
  {std::lock_guard<std::mutex> l(theLuCessioni);m=theCessioni[k];}
  throw domain_error(m);
}
static inline void intero(int k){if (__builtin_expect(k!=0,0)) erroreCeduto(k);}
static thread_local bool theSecondario=false;              // gira un thread diverso dal principale
static thread_local bool theGuardaModuli=false;            // le variabili di modulo si controllano: theSecondario, o c'e' una shared
static thread_local bool theSenzaPadrone=false;            // un Done usa quello che trova, anche se era di un altro thread
static thread_local long theFiloId=1;                      // il thread che gira
bool filoVivo(long id);
// file, pipe, socket, zip, generatori: li usa un thread solo, perche' const non li congela. filo 0: di una variabile
// shared, li prende il primo che li usa
struct conPadrone {
  int guscio=0;
  long filo=theFiloId;
  void controlla(const char* che){
	intero(guscio);
	if (__builtin_expect(filo!=theFiloId,0)) altroFilo(che);
  }
  __attribute__((noinline,cold)) void altroFilo(const char* che){
	if (filo!=0 && !theSenzaPadrone && filoVivo(filo)) throw domain_error(string("the ")+che+" belongs to another thread");
	filo=theFiloId;
  }
};
class interp;
class contextObj;
class classObj;
struct filoFermato {};                                     // un thread secondario, quando il principale si e' fermato
static void soloPrincipale(const string& modulo,const string& nome,bool pura);
static void testaFinita(interp& in);
struct postoStart;
static postoStart* lasciaPosto();                          // un Done non e' della func che gira sul posto (change start-max)
static void riprendiPosto(postoStart* p);
static void perTuttiIFili(bool check);
static void fineAMano();
static bool dafermare();
class pcode;
static void passoOwn(interp& in,const pcode& p);           // change own-in-cpp
static void ownInterrotto(interp& in);
class obj;
static void localeDiModulo(obj* o,int intern);
static void variabileDiClasse(const classObj* c,int intern);
template<class T> static inline T* mio(T* o){o->controlla(T::CHE);return o;}
template<class T> static inline T* interoOgg(T* o){intero(o->guscio);return o;}

// un nome local raggiunto con il punto (change nomi-locali): <dove> e' "class m.C" o "module q1".
// Riceve il contesto e non la stringa: costruirla nel chiamante (LOADX) gli dava un frame con
// canary a ogni esecuzione
class contextObj;
[[noreturn]] __attribute__((noinline,cold)) void erroreLocale(int intern,const contextObj* c);

// --- il pcode

#include "pcodes.h"
#include "pcodes.c"

class interp;
class obj;
class classObj;
class instanceObj;
class templateObj;
// l'interprete che sta girando: serve al check di tipo per valutare il predicato di un tipo
// con with. Lo imposta/ripristina interp::run() (anche sulle eccezioni); fuori da una run()
// vale nullptr e tipoCompatibile tratta un withType come il solo tipo base.
static thread_local interp* interpCorrente=nullptr;
static void eseguiDoneInAttesa(interp& in);                // change done-e-call
static void rigaLenta(interp& in);                         // un LINE con qualcosa da fare: i Done, il cambio di turno (turni.cpp)

#include "pcodeinterp.h"
#include "cplobject.h"

#include "basetypes.h"
#include "basetypes.cpp"
	
pcode* makePCode(int c,const char* s){
  switch(c){
	case P_PLUS:return new pcodePlus();
	case P_MINUS:return new pcodeMinus();
	case P_UMINUS:return new pcodeUMinus();
	case P_MULT:return new pcodeMult();
	case P_FDIV:return new pcodeFDiv();
	case P_MOD:return new pcodeMod();
	case P_IDIV:return new pcodeIDiv();
	case P_EQ:return new pcodeEq();
	case P_LT:return new pcodeLt();
	case P_LT_LT:return new pcodeCatena(P_LT_LT,true,true);
	case P_LE_LT:return new pcodeCatena(P_LE_LT,false,true);
	case P_LT_LE:return new pcodeCatena(P_LT_LE,true,false);
	case P_LE_LE:return new pcodeCatena(P_LE_LE,false,false);
	case P_ASSERT:return new pcodeAssert(atoi(s));
	case P_PRE:return new pcodeAssert(atoi(s),P_PRE);
	case P_POST:return new pcodeAssert(atoi(s),P_POST);
	case P_ASSUME:return new pcodeAssert(atoi(s),P_ASSUME);
	case P_INVARIANT:return new pcodeAssert(atoi(s),P_INVARIANT);
	case P_CLASS_INVARIANT: return new pcodeClassInvariant(s);
	case P_LOAD_RESULT:return new pcodeLoadResult();
	case P_TRY:return new pcodeTry(s);
	case P_ENDTRY:return new pcodeEndTry(atoi(s),P_ENDTRY);
	case P_CATCH:return new pcodeCatch(s);
	case P_ENDCATCH:return new pcodeEndTry(atoi(s),P_ENDCATCH);
	case P_FINALLY:return new pcodeFinally();
	case P_ENDFINALLY:return new pcodeEndFinally();
	case P_RAISE:return new pcodeRaise(atoi(s));
	case P_LE:return new pcodeLe();
	case P_GE:return new pcodeGe();
	case P_GT:return new pcodeGt();
	case P_NE:return new pcodeNe();
	case P_POP:return new pcodePop();
	case P_INT_CONST:return new pcodeIntConst(strtoll(s,nullptr,10));   // a 64 bit (interi-64-bit)
	case P_STR_CONST:return new pcodeStrConst(s);
	case P_FLOAT_CONST:return new pcodeFloatConst(s);
	case P_DATE_CONST:return new pcodeDateConst(s);
	case P_TIME_CONST:return new pcodeTimeConst(s);
	case P_DATETIME_CONST:return new pcodeDateTimeConst(s);
	case P_IMPORTID:return new pcodeImportId(s);
	case P_IMPORTIDX:return new pcodeImportIdx(s);
	case P_IMPORT:return new pcodeImport(atoi(s));
	case P_FROM:return new pcodeFrom(atoi(s));
	case P_NIL:return new pcodeNil();
	case P_TRUE:return new pcodeTrue();
	case P_FALSE:return new pcodeFalse();
	case P_ARRAY:return new pcodeArray(atoi(s));
	case P_DICT:return new pcodeDict(atoi(s));
	case P_TUPLE:return new pcodeTuple(atoi(s));
	case P_VAR:return new pcodeVar(s);
	case P_VAR_STORE:return new pcodeVarStore(s);
	case P_BLOCK_VAR:return new pcodeBlockVar(s);
	case P_BLOCK_VAR_STORE:return new pcodeBlockVarStore(s);
	case P_CONST:return new pcodeConst(s);
	case P_LOCAL:if (*s) return new pcodeLocal(s); else return new pcodeNotImpl(P_LOCAL,s);
	case P_LOAD:return new pcodeLoad(s);
	case P_LOAD_LOCAL:return new pcodeLoadLocal(s);
	case P_STORE_LOCAL:return new pcodeStoreLocal(s);
	case P_LOAD_MODULE:return new pcodeLoadModule(s);
	case P_STORE_MODULE:return new pcodeStoreModule(s);
	case P_LOADX:if (strcmp(s,"Print")==0) return new pcodeLoadXPrint(s);if (strcmp(s,"Result")==0) return new pcodeLoadXResult(s);return new pcodeLoadX(s);
	case P_SLICE:return new pcodeSlice();
	case P_STORESLICE:return new pcodeStoreSlice();
	case P_STORE:return new pcodeStore(s);
	case P_STORE_INIT:return new pcodeStoreInit(s);
	case P_EMPTY:return new pcodeEmpty(s);
	case P_DEFAULT:return new pcodeDefault(s);
	case P_EVENT:return new pcodeEvent(s);
	case P_EMITEVENT:if (*s) return new pcodeEmitEvent(s); else return new pcodeNotImpl(P_EMITEVENT,s);
	case P_OBSERVER:return new pcodeObserver(s);
	case P_REDEF:return new pcodeRedef(s);
	case P_LISKOV:return new pcodeLiskov(s);
	case P_PROMISED:return new pcodePromised(s);
	case P_DELEGATE:return new pcodeDelegate(s);
	case P_EMPTY_OF:return new pcodeEmptyOf(s);
	case P_STOREX:return new pcodeStoreX(s);
	case P_GOTO:return new pcodeGoto(atoi(s));
	case P_LABEL:return new pcodeLabel(atoi(s));
	case P_CALL:{int n;unsigned f;leggiOperandoCall(s,n,f);  // un operando malformato lo scarta loadPcd
	  if (f&CALL_PURA) {
		const pcode* i=f&CALL_RIBALTA?(pcode*)new pcodeCallRibalta(n,f):f&CALL_NOMI?(pcode*)new pcodeCallNamed(n,f):(pcode*)new pcodeCall(n,f);
		return new pcodeCallPura(n,f,i);
	  }
	  if (f&CALL_RIBALTA) return new pcodeCallRibalta(n,f);
	  if (f&CALL_NOMI) return new pcodeCallNamed(n,f);
	  return new pcodeCall(n,f);}
	case P_RIBALTA:return new pcodeRibalta();
	case P_NAMEDPARM:return new pcodeNamedParm(s);
	case P_PARM:return new pcodeParm(s);
	case P_PARM_DEFAULT:return new pcodeParmDefault(s);
	case P_PARM_VA:return new pcodeParmVA(s);
	case P_PARM_REF:return new pcodeParmRef(s);
	case P_PARM_REF_DEFAULT:return new pcodeParmRefDefault(s);
	case P_LOADREF:return new pcodeLoadRef(s);
	case P_LOAD_REF_LOCAL:return new pcodeLoadRefLocal(s);
	case P_STORE_REF_LOCAL:return new pcodeStoreRefLocal(s);
	case P_PARM_VD:return new pcodeParmVD(s);
	case P_ENDPARM:return new pcodeEndParm();
	case P_ENDPARM_DEFAULT:return new pcodeEndParmDefault();
	case P_PROC:return new pcodeProc(s);
	case P_ENDPROC:return new pcodeEndProc();
	case P_FUNC:return new pcodeFunc(s);
	case P_ENDFUNC:return new pcodeEndFunc();
	case P_CLASS:return new pcodeClass(s);
	case P_INHERIT: return new pcodeInherit(atoi(s));
	case P_IMPLEMENTS: return new pcodeImplements(atoi(s));
	case P_ENDCLASS: return new pcodeEndClass();
	case P_CLASSUSE: return new pcodeClassUse(s);
	case P_THISMODULE: return new pcodeThisModule();
	case P_NOMI: return new pcodeNomi();
	case P_BUILTIN_MOD: return new pcodeBuiltinMod();
	case P_THIS: return new pcodeThis();
	case P_LOAD_INHERITED: if (strchr(s,' ')==nullptr) return new pcodeNotImpl(c,s);  // p-code vecchio: senza operando
	  return new pcodeLoadInherited(s);
	case P_GENERIC_CLASS: return new pcodeGenericClass(s);
	case P_GENERIC_FUNC:return new pcodeGenericFunc(s);
	case P_GENERIC_INST: return new pcodeGenericInst(atoi(s));
	case P_MULTISLICE: return new pcodeMultiSlice(atoi(s));
	case P_MULTISTORESLICE: return new pcodeMultiStoreSlice(atoi(s));
	case P_LOAD_PARTIPO: return new pcodeLoadPartipo(s);
	case P_CLASS_WITH: return new pcodeClassWith(s);
	case P_GUARD: return new pcodeGuard(s);
	case P_STATE_PRE: return new pcodeStatePre(s);
	case P_PURE: return new pcodePure();
	case P_MODULE_LOCAL: return new pcodeModuleLocal();
	case P_EFFECTS: return new pcodeEffects();
	case P_GENERATOR_TYPE: return new pcodeGeneratorType();
	case P_GENERATOR: return new pcodeGenerator();
	case P_YIELD: return new pcodeYield();
	case P_START:{int n;unsigned f;leggiOperandoCall(s,n,f);return new pcodeStart(n,f);}
	case P_OWN: return new pcodeOwn(s);
	case P_OWN_WHEN: case P_ENDOWN: return new pcodeFineOwn(c);
	case P_SHARED: return new pcodeShared(s);
	case P_THREAD_TYPE: return new pcodeThreadType(atoi(s));
	case P_QUESTION: return new pcodeQuestion();
	case P_POSTS: return new pcodePosts();
	case P_CHECK: return new pcodeCheck();
	case P_NATIVE_ARGS: return new pcodeNativeArgs(atoi(s));
	case P_NATIVE: return new pcodeNative(s);
	case P_PURE_READ: return new pcodePureRead(s);
	case P_ABSTRACT: return new pcodeAbstract();
	case P_TEST: return new pcodeTest(s);
	case P_TEST_SEP: return new pcodeTestSep();
	case P_IMPLEMENTS_FUNC: return new pcodeImplementsFunc(s);
	case P_ENUM: return new pcodeEnum(s);
	case P_TYPEDECL: return new pcodeTypeDecl(s);
	case P_IF_FALSE:return new pcodeIfFalse(atoi(s));
	case P_CASE:return new pcodeCase(atoi(s));
	case P_CASE_TYPE:return new pcodeCaseType(atoi(s));
	case P_STATE:return new pcodeState(s);
	case P_CASE_STATE:return new pcodeCaseState(s);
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
	case P_PRINT_CONT:return new pcodePrintCont(atoi(s));
	case P_PCODEEND:return new pcodePCodeEnd(atoi(s));
	case P_ANY_TYPE:return new pcodeAnyType();
	case P_NOT_TYPE:return new pcodeNotType();
	case P_WITH_TYPE:return new pcodeWithType();
	case P_ENDWITH:return new pcodeEndWith();
	case P_BEGIN:return new pcodeBegin(s);
	case P_ENDBEGIN:return new pcodeEndBegin();
	case P_IS:return new pcodeIs();
	case P_INT_TYPE:return new pcodeIntType();
	case P_BOOL_TYPE:return new pcodeBoolType();
	case P_FLOAT_TYPE:return new pcodeFloatType();
	case P_DATE_TYPE:return new pcodeDateType();
	case P_DATETIME_TYPE:return new pcodeDateTimeType();
	case P_TIME_TYPE:return new pcodeTimeType();
	case P_STR_TYPE:return new pcodeStrType();
	case P_ARRAY_TYPE:return new pcodeArrayType();
	case P_DICT_TYPE:return new pcodeDictType();
	case P_TUPLE_TYPE:return new pcodeTupleType(atoi(s));
	case P_OR_TYPE:return new pcodeOrType(atoi(s));
	case P_PROC_TYPE:return new pcodeProcType(atoi(s));
	case P_FUNC_TYPE:return new pcodeFuncType(atoi(s));
	case P_PARMNAME:return new pcodeParmName(s);
	case P_LINE:return new pcodeLine(atoi(s));
	case P_STORE_RESULT:return new pcodeStoreResult();
	case P_TODO:return new pcodeToDo(s);
  }
  return new pcodeNotImpl(c,s);
}

// marcatore di un parametro passato per nome: sta sullo stack solo tra NAMEDPARM e la CALL,
// che lo consuma; non e' mai un valore del programma
class nomeParmObj: public obj {
public:
  int nome;
  explicit nomeParmObj(int n):nome{n}{}
  virtual string print() const override {return "<named parm "+theStringIntern.get(nome)+">";}
};

// marcatore di un argomento x!: sta sullo stack solo tra RIBALTA e la CALL, che lo espande
class ribaltaObj: public obj {
public:
  obj* valore;
  explicit ribaltaObj(obj* v):valore{v}{}
  virtual genereCessione cessione() const override {return RIFIUTATO;}
  virtual void trace(Tracer& t) override {t(valore);}
  virtual string print() const override {return "<spread "+valore->print()+">";}
};

// l'operando int del pcode serve solo alla traccia: il valore e' theValue, a 64 bit
// l'operando di INT_CONST: un intero decimale con segno che sta in 64 bit, e nient'altro
static bool intConstValida(const char* s){
  errno=0;
  char* fine=nullptr;
  strtoll(s,&fine,10);
  return errno==0 && fine!=s && *fine=='\0';
}

pcodeIntConst::pcodeIntConst(int64_t v):ipcode((int)v),theValue{nuovoInt(v)}{code=P_INT_CONST;}

pcodeNamedParm::pcodeNamedParm(const string& v):interningpcode(v),theValue{new nomeParmObj(value)}{code=P_NAMEDPARM;}

pcodeStrConst::pcodeStrConst(const string& v):spcode(v),theValue{new strObj(v)}{code=P_STR_CONST;}

// --- il modello dei tipi

// Un tipo e' un oggetto (obj) che implementa anche l'interfaccia tipo: obj::comeTipo() la
// restituisce, e cosi' un tipo si riconosce senza dynamic_cast. L'interfaccia non deriva da obj,
// cosi' anche una classe (classObj, un contextObj) puo' essere un tipo senza ereditare obj due
// volte. Le regole vivono nei tipi; sopra di loro due funzioni libere (definite dopo tutti i tipi):
//   staIn(T,v,c)    il valore v appartiene al tipo T (assegnazione o is, secondo c)
//   sottotipo(S,T)  il tipo S e' sottotipo di T (S <= T)
// any (?) e' theNil: staIn e sottotipo lo trattano prima di chiedere al tipo.

enum class genereTipo {BASE,UNIONE,NOT,WITH,ARRAY,DICT,TUPLA,FIRMA,CLASSE,ENUM,GENERATORE,THREAD,CANALE,
                       SEGNAPOSTO,   // un parametro di tipo da dedurre o un modello (change inferenza-generici)
                       STATO,        // uno stato con nome di una classe (change stati-classi)
                       STATO_FILE,   // uno stato di file.File o file.MemFile (change istruzione-state)
                       STATO_SOCKET, // uno stato di socket.Socket (change modulo-socket)
                       STATO_ZIP,    // uno stato di zip.Zip (change modulo-zip)
                       STATO_PIPE,   // uno stato di file.Pipe (change modulo-os)
                       ASTRATTA};    // una func/proc astratta usata come tipo (change leggi-e-test)   // un parametro di tipo da dedurre o un modello (change inferenza-generici)

// la modalita' di una verifica di appartenenza
struct verifica {
  bool regolaIs=false;                         // false: regole dell'assegnazione; true: regole di is
  interp* intp=nullptr;                        // esegue i predicati dei with; nullptr = sonda, solo il tipo base
  vector<pair<const obj*,const obj*>> visita;  // coppie valore/tipo in corso: le strutture cicliche
  // il nil davanti a un tipo "foglia" (base, contenitore, enum, firma, classe): l'assegnazione
  // lo accetta (senza !), is no (nil appartiene solo ad any)
  bool nilFoglia() const {return !regolaIs;}
};

class tipo {
public:
  virtual genereTipo genere() const=0;
  // il tipo ammette nil? int si', int! no, un'unione se lo ammette un'alternativa
  virtual bool ammetteNil() const {return true;}
  // il valore v (anche nil) appartiene al tipo, secondo le regole di c
  virtual bool contieneValore(const obj* v,verifica& c) const=0;
  // s <= this: la chiama sottotipo() dopo i casi generali (any, unioni, not, with)
  virtual bool accettaSottotipo(const obj* s) const=0;
};

bool staIn(const obj* T,const obj* v,verifica& c);
bool sottotipo(const obj* S,const obj* T);

// --- i tipi di base: un oggetto per tipo (theIntType ...), il valore risponde con tipoDi()

class baseType: public obj, public tipo {
  const char* nome;
public:
  explicit baseType(const char* n):nome{n}{}
  virtual string print() const override {return nome;}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::BASE;}
  virtual bool contieneValore(const obj* v,verifica& c) const override {
	if (v==(const obj*)theNil) return c.nilFoglia();
	return v->tipoDi()==this;
  }
  virtual bool accettaSottotipo(const obj* s) const override {return s==this;}
};

lockgc_ptr<obj> theIntType{new baseType("int")};
lockgc_ptr<obj> theStrType{new baseType("str")};
lockgc_ptr<obj> theBoolType{new baseType("bool")};
lockgc_ptr<obj> theFloatType{new baseType("float")};
lockgc_ptr<obj> theDateType{new baseType("date")};
lockgc_ptr<obj> theDateTimeType{new baseType("datetime")};
lockgc_ptr<obj> theClockTimeType{new baseType("clocktime")};
lockgc_ptr<obj> theFloatSonda{new floatObj(0.0)};          // un float qualsiasi: adattaTipo lo usa per chiedere se il tipo accetta un float
lockgc_ptr<obj> theIntSonda{new intObj(0)};                // un int qualsiasi: tipoAdattabile chiede se il tipo adatterebbe un int

lockgc_ptr<obj> theErrorType{new baseType("error")};

// il testo di un valore scelto dal programma (?, ??, Str, v.Print(), chiavi dei dict, messaggi di raise e
// dei contratti): come print(), ma un'istanza della cui classe c'e' Print usa quello, anche dentro un
// contenitore (change metodo-print). print() da solo, nei messaggi dell'interprete, non esegue mai codice.
// Chi chiama tiene o raggiungibile (sullo stack): un Print puo' allocare e far partire il GC
static thread_local vector<const obj*> theInStampa;
static thread_local bool theTestoProgramma=false;         // lo guarda instanceObj::print
struct guardiaTesto {
  bool prima;
  explicit guardiaTesto(bool b):prima{theTestoProgramma}{theTestoProgramma=b;}
  ~guardiaTesto(){theTestoProgramma=prima;}
};
static string testoDi(const obj* o){
  guardiaTesto g{true};
  return o->print();
}

// un'eccezione in volo o presa: il valore lanciato (nullptr per un errore a runtime), il messaggio
// e dove e' nata. print() e' il messaggio; i metodi sono in NATIVE_METHODS(error)
class erroreObj: public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "error";}   // v.Dict: i suoi metodi built-in
  obj* valore;
  string messaggio,modulo;
  int riga;
  erroreObj(obj* v,const string& m,const string& mod,int r):valore{v},messaggio{m},modulo{mod},riga{r}{}
  virtual void trace(Tracer& t) override {if (valore) t(valore);}
  virtual void congela() override {if (valore) valore->congela();}
  virtual genereCessione cessione() const override {return valore?valore->cessione():COMUNE;}
  virtual string print() const override {return messaggio;}
  virtual const obj* tipoDi() const override {return theErrorType;}
  virtual obj* load(int intern) override;
  virtual void store(int,obj*) override {throw domain_error("error: methods cannot be assigned");}
  // il valore che vede un catch con un tipo diverso da error: quello lanciato, o l'error stesso
  obj* valoreCatch() {return valore!=nullptr?valore:this;}
};

// l'eccezione C++ che porta un error: il lock lo tiene vivo mentre vola
struct eccezioneCpl: public std::exception {
  lockgc_ptr<erroreObj> errore;
  explicit eccezioneCpl(erroreObj* e):errore{e}{}
  virtual const char* what() const noexcept override {return errore->messaggio.c_str();}
};

const obj* intObj::tipoDi() const {return theIntType;}

const obj* boolObj::tipoDi() const {return theBoolType;}

const obj* floatObj::tipoDi() const {return theFloatType;}

const obj* dateObj::tipoDi() const {return theDateType;}

const obj* datetimeObj::tipoDi() const {return theDateTimeType;}

const obj* clocktimeObj::tipoDi() const {return theClockTimeType;}

const obj* strObj::tipoDi() const {return theStrType;}

// un float resta com'e', un int viene promosso a double, il resto e' un errore. verify ripete queste
// regole (e quelle di check_int, to_float, check_str e dei confronti delle date): Esec::okAritmetica
// e okConfronto in verify.cpp, change attributi-verify
double floatObj::check_num(const obj* o,const char* msg) const {
  const obj* t=o->tipoDi();
  if (t==theFloatType) return static_cast<const floatObj*>(o)->value;
  if (t==theIntType) return (double)static_cast<const intObj*>(o)->value;
  erroreOperando(msg,o);
}

// l'operando e' il testo della costante come lo scrive il lexer (cifre.cifre, senza _)
pcodeFloatConst::pcodeFloatConst(const string& v):spcode(v),theValue{new floatObj(strtod(v.c_str(),nullptr))}{code=P_FLOAT_CONST;}

static bool dateValidaYmd(int y,int m,int d){
  if (m<1 || m>12) return false;
  int mdays;
  if (m==2){
    int leap=(y%4==0 && (y%100!=0 || y%400==0));
    mdays=leap?29:28;
  } else if (m==4 || m==6 || m==9 || m==11) mdays=30;
  else mdays=31;
  return d>=1 && d<=mdays;
}

static bool parseDateConst(const string& v,int& y,int& m,int& d){
  if (v.size()!=8) return false;
  for(char c:v) if (c<'0' || c>'9') return false;
  y=(v[0]-'0')*1000+(v[1]-'0')*100+(v[2]-'0')*10+(v[3]-'0');
  m=(v[4]-'0')*10+(v[5]-'0');
  d=(v[6]-'0')*10+(v[7]-'0');
  return dateValidaYmd(y,m,d);
}

pcodeDateConst::pcodeDateConst(const string& v):spcode(v),theValue{nullptr}{
  code=P_DATE_CONST;
  int y,m,d;
  if (!parseDateConst(v,y,m,d)) throw domain_error("invalid date: #"+v);
  theValue=new dateObj(y,m,d);
}

// l'ora canonica HHMMSSmmm (nove cifre) in millisecondi dalla mezzanotte; -1 se non e' valida
static int parseTimeConst(const string& v){
  if (v.size()!=9) return -1;
  for(char c:v) if (c<'0' || c>'9') return -1;
  int h=(v[0]-'0')*10+(v[1]-'0'), m=(v[2]-'0')*10+(v[3]-'0'), s=(v[4]-'0')*10+(v[5]-'0');
  int ms=(v[6]-'0')*100+(v[7]-'0')*10+(v[8]-'0');
  if (h>23 || m>59 || s>59) return -1;
  return ((h*60+m)*60+s)*1000+ms;
}

// i letterali canonici del compilatore si validano di nuovo al caricamento: un .pcd scritto a
// mano sbagliato fallisce qui, come DATE_CONST
pcodeTimeConst::pcodeTimeConst(const string& v):spcode(v),theValue{nullptr}{
  code=P_TIME_CONST;
  int ms=parseTimeConst(v);
  if (ms<0) throw domain_error("invalid time: #"+v);
  theValue=new clocktimeObj(ms);
}

pcodeDateTimeConst::pcodeDateTimeConst(const string& v):spcode(v),theValue{nullptr}{
  code=P_DATETIME_CONST;
  int y,m,d;
  int ms=v.size()==17?parseTimeConst(v.substr(8)):-1;
  if (ms<0 || !parseDateConst(v.substr(0,8),y,m,d)) throw domain_error("invalid date and time: #"+v);
  theValue=new datetimeObj(giorniDaCivile(y,m,d)*86400000LL+ms);
}

const intObj* intObj::check_int(const obj* o,const char* msg) const {
  if (o->tipoDi()!=theIntType) erroreOperando(msg,o);
  return static_cast<const intObj*>(o);
}

bool intObj::is_int(const obj* o) const {return o->tipoDi()==theIntType;}

double intObj::to_float(const obj* o,const char* msg) const {
  if (o->tipoDi()!=theFloatType) erroreOperando(msg,o);
  return static_cast<const floatObj*>(o)->value;
}

// --- i tipi composti

// la stampa di un tipo dentro un tipo composto o una firma: il tipo any (?) e' theNil a runtime,
// quindi stamperebbe nil; qui si sa che e' un tipo e si scrive any. Il valore nil resta nil.
inline string stampaTipo(const obj* t){
  return t==(const obj*)theNil.get()?"any":t->print();
}

class arrayType : public obj, public tipo {
	obj* atype;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::ARRAY;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;

    virtual void trace(Tracer& t) override {t(atype);}
    //
    arrayType(obj* t){atype=t;};
    const obj* elem() const {return atype;}                    // il tipo degli elementi, per is
    virtual bool chiamataPura() const override {return true;}  // costruttore tipizzato (change funzioni-pure)
    virtual void call(int cnt,interp& i) override;             // array[int](1,2): un array gia' marcato
    virtual string print() const override {string r="array["+stampaTipo(atype)+"]";return r;}	
};

class dictType : public obj, public tipo {
	obj* dtype;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::DICT;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;

    virtual void trace(Tracer& t) override {t(dtype);}
    //
    dictType(obj* t){dtype=t;};
    const obj* elem() const {return dtype;}                    // il tipo dei valori, per is
    virtual bool chiamataPura() const override {return true;}
    virtual void call(int cnt,interp& i) override;             // dict[int]("a",1): un dict gia' marcato
    virtual string print() const override {string r="dict["+stampaTipo(dtype)+"]";return r;}	
};

// generator[T] (change generatori): si legge soltanto, quindi e' covariante
class generatorType : public obj, public tipo {
	obj* etype;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::GENERATORE;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;
    virtual void trace(Tracer& t) override {t(etype);}
    generatorType(obj* t){etype=t;}
    obj* elem() const {return etype;}
    virtual string print() const override {return "generator["+stampaTipo(etype)+"]";}
};

// thread[T], o thread (etype nullptr), di cui thread[T] e' un sottotipo (change thread-a-turno)
class threadType : public obj, public tipo {
	obj* etype;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::THREAD;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;
    virtual void trace(Tracer& t) override {if (etype) t(etype);}
    explicit threadType(obj* t):etype{t}{}
    obj* elem() const {return etype;}
    virtual string print() const override {return etype?"thread["+stampaTipo(etype)+"]":"thread";}
};

// channel[T] (change canali): covariante, perche' Send controlla sempre il tipo con cui il canale e' nato
class channelType : public obj, public tipo {
	obj* etype;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::CANALE;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;
    virtual void trace(Tracer& t) override {t(etype);}
    explicit channelType(obj* t):etype{t}{}
    obj* elem() const {return etype;}
    virtual void call(int cnt,interp& i) override;             // channel[int](10): un canale nuovo
    virtual string print() const override {return "channel["+stampaTipo(etype)+"]";}
};
// il nome predefinito channel, prima che gli si dia il tipo degli elementi
class canaleNome : public obj {
public:
    [[noreturn]] void senzaTipo() const {throw domain_error("channel is generic: give its type argument");}
    virtual void call(int,interp&) override {senzaTipo();}
    virtual obj* slice(const obj* t) override {
	  if (t!=(const obj*)theNil && t->comeTipo()==nullptr) throw domain_error("channel: "+t->print()+" is not a type");
	  return new channelType(const_cast<obj*>(t));
	}
    virtual string print() const override {return "<generic class builtin.channel[T]>";}
};
lockgc_ptr<obj> theCanaleNome{new canaleNome()};

class tupleType : public obj, public tipo {
    vector<obj*> types;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::TUPLA;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;

    tupleType(){}
    //
    virtual void trace(Tracer& t) override {for(const auto& o:types) t(o);}
    //
    virtual void addSubType(obj* t){types.push_back(t);}    
    const vector<obj*>& tipi() const {return types;}           // i tipi posizione per posizione, per is
    virtual string print() const override {
		string r="tuple[";
		int p=1;
		for(obj* t:types) {r+=(p==1?"":",")+stampaTipo(t);p=0;}
		r+="]";
		return r;
	  }
};

class orType : public obj, public tipo {
    vector<obj*> altTypes;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::UNIONE;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;
    virtual bool ammetteNil() const override;

    orType(){}
    //
    virtual void trace(Tracer& t) override {for(const auto& o:altTypes) t(o);}
    //
    virtual void addAltType(obj* t){altTypes.push_back(t);}
    const vector<obj*>& alts() const {return altTypes;}       // le alternative, per il controllo di tipo
    virtual string print() const override {
		string r="";
		int p=1;
		for(obj* t:altTypes) {r+=(p==1?"":"|")+stampaTipo(t);p=0;}
		return r;
	  }
};

// il tipo marcato con NOT nella dichiarazione: rifiuta il valore nil. Il tipo base
// resta avvolto dentro, cosi' le regole di compatibilita' si applicano igualmente
class notType : public obj, public tipo {
	obj* ty;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::NOT;}
    const obj* senzaNot() const {return ty;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;
    virtual bool ammetteNil() const override {return false;}

    //
    virtual void trace(Tracer& t) override {t(ty);}
    //
    explicit notType(obj* bt){ty=bt;}
    obj* inter() const {return ty;}                            // il tipo base avvolto dal NOT
    virtual string print() const override;                    // T!, dopo withType
};

// un tipo con with: il tipo base (gia' eventualmente notType) e l'intervallo di p-code del
// predicato nel programma che lo contiene. Il predicato non viene eseguito alla definizione:
// lo valuta tipoCompatibile/tipoIs quando serve, in una run() annidata, con this legato al
// valore controllato. prg/modulo non sono figli GC (i moduli restano vivi per il processo).
class withType : public obj, public tipo {
	obj* base;
	int start,end;
	pcodeProgram* prg;
	contextObj* modulo;
public:
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::WITH;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;
    virtual bool ammetteNil() const override;

    virtual void trace(Tracer& t) override {t(base);}
    //
    withType(obj* b,int s,int e,pcodeProgram* p,contextObj* m):base{b},start{s},end{e},prg{p},modulo{m}{}
    obj* tipoBase() const {return base;}
    virtual string print() const override {return stampaTipo(base)+" with(...)";}
    // definita dopo la classe interp: esegue il predicato e dice se il valore lo passa
    bool valuta(interp& i,const obj* valore) const;
};

// un tipo che rifiuta nil si stampa come si scrive: int!, array[str!]. Con un predicato il ! va
// sul tipo base (int! with(...)), non dopo il predicato.
string notType::print() const {
  const tipo* t=ty->comeTipo();
  if (t!=nullptr && t->genere()==genereTipo::WITH) return stampaTipo(static_cast<const withType*>(ty)->tipoBase())+"! with(...)";
  return stampaTipo(ty)+"!";
}

// La firma di una proc o di una func, che e' anche il tipo funzione che la descrive: (int, str)
// per una proc, (int: int x) per una func. La stessa classe serve ai tipi scritti nel sorgente e
// ai valori (tipoDi di proc/func, metodi legati, built-in): una funzione si sostituisce a un tipo
// funzione se la sua firma ne e' sottotipo (accettaSottotipo). I default contano per l'arita',
// un nome (-1 se assente) vincola il nome del parametro in quella posizione.
struct parametroFirma {
  int nome;                                    // internato, -1 = senza nome
  obj* tipo;
  bool haDefault;
  char variadico;                              // 0 regolare, '.' per 'T ...', '*' per 'T*' (tipo = T)
  bool perRif;                                 // T@: per referenza (tipo invariante nel sottotipo)
};

class firmaType : public obj, public tipo {
    bool func;                                 // func o proc
    vector<parametroFirma> parametri;
    obj* risultato;                            // solo per una func
    bool stampaNomi=true;                      // false per la firma di un valore: si stampa come prima, senza nomi
public:
    explicit firmaType(bool f,obj* r=nullptr):func{f},risultato{r}{}
    void nascondiNomi(){stampaNomi=false;}
    //
    virtual void trace(Tracer& t) override {if (risultato!=nullptr) t(risultato);for(auto& p:parametri) t(p.tipo);}
    //
    void aggiungi(int nome,obj* tipo,bool haDefault,char variadico=0,bool perRif=false){parametri.push_back({nome,tipo,haDefault,variadico,perRif});}
    const vector<parametroFirma>& elenco() const {return parametri;}   // per l'inferenza dei generici
    obj* risultatoFirma() const {return risultato;}
    virtual string print() const override {
		string r=func?"("+stampaTipo(risultato)+":":"(";
		for(size_t i=0;i<parametri.size();i++) {
		  r+=(i==0?"":", ")+stampaTipo(parametri[i].tipo);
		  if (parametri[i].perRif) r+="@";
		  if (stampaNomi && parametri[i].nome>=0) r+=" "+theStringIntern.get(parametri[i].nome);
		  if (parametri[i].variadico=='.') r+=" ...";
		  else if (parametri[i].variadico=='*') r+="*";
		}
		return r+")";
	  }
    virtual const tipo* comeTipo() const override {return this;}
    virtual genereTipo genere() const override {return genereTipo::FIRMA;}
    virtual bool contieneValore(const obj* v,verifica& c) const override;
    virtual bool accettaSottotipo(const obj* s) const override;
};

// il nome di un parametro in un tipo funzione ((int: int x)): PARMNAME avvolge il tipo in cima
// allo stack e PROC_TYPE/FUNC_TYPE lo consumano (TUPLE_TYPE ignora il nome). Non e' mai un valore
class parametroNominato : public obj {
public:
    int nome;
    obj* tipo;
    parametroNominato(int n,obj* t):nome{n},tipo{t}{}
    virtual void trace(Tracer& t) override {t(tipo);}
    virtual string print() const override {return "<parameter "+stampaTipo(tipo)+" "+theStringIntern.get(nome)+">";}
};

// i tipi dei valori che non hanno un tipo proprio: tipoDi() li restituisce perche' chi controlla
// sappia di che genere e' il valore (array, dict, tupla) senza dynamic_cast.
// Il genere e' quello dell'oggetto tipo; gli elementi e la firma si guardano nel valore.
lockgc_ptr<obj> theArrayAperto{new arrayType(theNil.get())};   // un array senza tipo: array[any]
lockgc_ptr<obj> theDictAperto{new dictType(theNil.get())};     // un dict senza tipo: dict[any]
lockgc_ptr<obj> theTuplaValore{new tupleType()};               // una tupla: il tipo e' posizione per posizione

// --- gli array, le tuple e i dizionari

// l'indice di a[i] per array e tuple: da 0 al numero di elementi meno uno, altrimenti errore a
// runtime (prima si leggeva o scriveva fuori dal vettore: crash o memoria corrotta)
inline size_t indiceValido(const vector<obj*>& a,int64_t i,const char* chi,int guscio){
  if (i<0 || (size_t)i>=a.size()) {
	intero(guscio);
	throw domain_error(string(chi)+": index "+to_string(i)+" out of range");
  }
  return (size_t)i;
}

// Un array porta il tipo dei suoi elementi (typed-containers): aperto (marchio nullptr, tipo
// array[any]) finche' un'assegnazione a uno slot array[E] non lo marca, poi marcato per sempre con
// l'arrayType dello slot. Le scritture (a[i]:=, Append, Insert, COMPR_APPEND) passano da
// elemento(), che su un array marcato promuove e controlla il valore contro E.
class arrayObj: public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "array";}   // v.Dict: i suoi metodi built-in
	vector<obj*> a;
	obj* marchio=nullptr;
	bool congelato=false;                              // const profondo: nessuna modifica (change const-profondo)
	int guscio=0;                                      // ceduto (change thread-a-turno): anche congelato, e vuoto
public:
  arrayObj(){}
  virtual genereCessione cessione() const override {return congelato && !guscio?COMUNE:SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  virtual void congela() override {if (congelato) return;congelato=true;for(obj* o:a) o->congela();}
  explicit arrayObj(const int& sz){resize(sz);}
  //
  virtual void trace(Tracer& t) override {for(const auto& o:a) t(o);if (marchio!=nullptr) t(marchio);}
  virtual const obj* tipoDi() const override {return marchio!=nullptr?marchio:theArrayAperto.get();}
  void marca(obj* t){marchio=t;}
  obj* elemento(obj* v);                       // il valore da scrivere, adattato e controllato (definita dopo)
  //
  virtual obj* slice(const obj* idx) override {
	    const intObj* pos=dynamic_cast<const intObj*>(idx);
	    if (pos!=nullptr) 
	      return a[indiceValido(a,pos->value,"array",guscio)];
	    throw domain_error("slicing an array with a non integer index");
	  };
  // la scrittura non allunga: un indice oltre la fine e' un errore come in lettura (c'e' Append)
  virtual void storeslice(obj* idx,obj* value) override {
	    if (congelato) {intero(guscio);erroreCongelato("array");}
	    const intObj* pos=dynamic_cast<intObj*>(idx);
	    if (pos!=nullptr) {
		  size_t i=indiceValido(a,pos->value,"array",guscio);
		  a[i]=elemento(value);
		} else {
	      throw domain_error("storing in an array with a non integer index");
	    }
	  };
  // i metodi del tipo array (NATIVE_METHODS(array)): load da' il metodo legato
  virtual obj* load(int intern) override;
  virtual void store(int intern, obj* value) override;
  virtual obj* append(obj* v){v=elemento(v);a.push_back(v);return v;};
  virtual obj* remove(int pos){obj* v=a[pos];a.erase(a.begin()+pos);return v;};
  virtual obj* insert(int pos,obj* v){v=elemento(v);a.insert(a.begin()+pos,v);return v;};
  virtual int len(){return a.size();};
  virtual string print() const override;
  //
  obj* sliceidx(int idx){return a[idx];}
  const vector<obj*>& elementi() const {return a;}           // gli elementi in sola lettura, per is
  void storesliceidx(int idx, obj*& v){a[idx]=v;}
  //void append(const obj*& v){a.push_back(v);}
  void resize(int sz){int oldsz=a.size();a.resize(sz);for(int i=oldsz;i<sz;i++) a[i]=theNil;}
};

string arrayObj::print() const {
  intero(guscio);
  string res="";
  if (a.size()>0) {
	// un Print puo' cambiare l'array: si va per posizione, e l'array resta vivo
	lockgc_ptr<obj> tieni{const_cast<arrayObj*>(this)};
    for(size_t j=0;j<a.size();j++) res+=","+a[j]->print();
	if (res.empty()) return "[]";
    res+="]";
    res[0]='[';
  } else 
    res="[]";  
  return res;
}

class tupleObj: public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "tuple";}   // v.Dict: i suoi metodi built-in
	vector<obj*> a;
	bool congelato=false;                              // const profondo (change const-profondo)
	int guscio=0;
public:
  virtual genereCessione cessione() const override {return congelato && !guscio?COMUNE:SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  explicit tupleObj(const int& sz){a.resize(sz);}
  virtual void congela() override {if (congelato) return;congelato=true;for(obj* o:a) o->congela();}
  //
  virtual void trace(Tracer& t) override {for(const auto& o:a) t(o);}
  virtual const obj* tipoDi() const override {return theTuplaValore;}
  //
  virtual obj* slice(const obj* idx) override {
	    const intObj* pos=dynamic_cast<const intObj*>(idx);
	    if (pos!=nullptr)
	      return a[indiceValido(a,pos->value,"tuple",guscio)];
	    throw domain_error("slicing a tuple with a non integer index");
	  };
  virtual void storeslice(obj* idx,obj* value) override {
	    if (congelato) {intero(guscio);erroreCongelato("tuple");}
	    const intObj* pos=dynamic_cast<intObj*>(idx);
	    if (pos!=nullptr) {
		  a[indiceValido(a,pos->value,"tuple",guscio)]=value;
		} else {
	      throw domain_error("storing in a tuple with a non integer index");
	    }
	  };
  void setelem(int idx,obj* value){a[idx]=value;}
  // i metodi del tipo tuple (NATIVE_METHODS(tuple))
  virtual obj* load(int intern) override;
  virtual void store(int intern, obj* value) override;
  int size() const {return a.size();}
  obj* elem(int idx) const {return a[idx];}
  const vector<obj*>& elementi() const {return a;}           // gli elementi in sola lettura, per is
  //
  virtual string print() const override;
};

string tupleObj::print() const {
  intero(guscio);
  string res="|";
  int p=1;
  lockgc_ptr<obj> tieni{const_cast<tupleObj*>(this)};     // un Print puo' eseguire codice
  for(size_t j=0;j<a.size();j++){
	if (p==0) res+=",";
	res+=a[j]->print();
	p=0;
  }
  res+="|";
  return res;
}

// Un dict porta il tipo dei suoi valori, come un array (aperto o marcato): d[k]:= e COMPR_APPEND
// passano da elemento(). Le chiavi restano stringhe senza tipo.
class dictObj : public obj {
public:
  virtual const char* nomeTipoMetodi() const override {return "dict";}   // v.Dict: i suoi metodi built-in
  ankerl::unordered_dense::map<string,obj*> map;
  obj* marchio=nullptr;
  bool congelato=false;                                 // const profondo (change const-profondo)
  int guscio=0;
public:
  virtual genereCessione cessione() const override {return congelato && !guscio?COMUNE:SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  virtual void congela() override {if (congelato) return;congelato=true;for(auto& [k,o]:map) o->congela();}
  //
  virtual void trace(Tracer& t) override {for(const auto& [k,o]:map) t(o);if (marchio!=nullptr) t(marchio);}
  virtual const obj* tipoDi() const override {return marchio!=nullptr?marchio:theDictAperto.get();}
  void marca(obj* t){marchio=t;}
  obj* elemento(obj* v);                       // il valore da scrivere, adattato e controllato (definita dopo)
  ankerl::unordered_dense::map<string,obj*>& valori(){return map;}   // per la marcatura
  //
  virtual obj* slice(const obj* idx) override {
	 string key=testoDi(idx);
     auto ff=map.find(key);
     if (ff!=map.end())
       return ff->second;
	 intero(guscio);
	 string err=key+": key not found in dict";
	 throw out_of_range(err);
  };
  virtual void storeslice(obj* idx, obj* value) override {
	 if (congelato) {intero(guscio);erroreCongelato("dict");}
	 string key=testoDi(idx); 
	 map[key]=elemento(value);
  };
  virtual string print() const override;
  //
  obj* loadkey(const string& key){return map[key];}
  obj* storekey(const string& key, obj* value){map[key]=value;return value;}
  // per il for each: le chiavi nell'ordine (non specificato) della hash map, e la ricerca che non inserisce
  void chiavi(vector<string>& k) const {k.reserve(map.size());for(const auto& [key,o]:map) k.push_back(key);}
  obj* trova(const string& key) const {auto ff=map.find(key);return ff==map.end()?nullptr:ff->second;}
  // per i metodi di dict
  size_t len() const {return map.size();}
  bool cancella(const string& key){return map.erase(key)>0;}
  void svuota(){map.clear();}
  virtual obj* load(int intern) override;
  virtual void store(int intern, obj* value) override;
  const ankerl::unordered_dense::map<string,obj*>& elementi() const {return map;} // chiavi e valori in sola lettura, per is
};

string dictObj::print() const {
  intero(guscio);
  string res="";
  if (map.size()>0){
	// un Print puo' cambiare il dict: si va sulle chiavi copiate, e il dict resta vivo
	lockgc_ptr<obj> tieni{const_cast<dictObj*>(this)};
	vector<string> k;
	chiavi(k);
	for(const string& key:k){
	  obj* o=trova(key);
	  if (o!=nullptr) res+=","+key+":"+o->print();
	}
	if (res.empty()) return "{}";
    res+="}";
    res[0]='{';
  } else
    res="{}";  
  return res;
}

// --- gli iteratori del for each

// stanno solo sullo stack, fra FOREACH_INIT e il POP di fine ciclo; i nomi delle
// variabili li registrano FOREACH_VAR/FOREACH_KEY (-1 = nessuna variabile).
// next() restituisce false a collezione finita; la chiave la calcola solo se serve.
// In futuro i generatori saranno un'altra implementazione (per questo next riceve l'interprete).
class iterObj : public obj {
public:
  int nomeValore=-1,nomeChiave=-1;
  virtual const char* senzaChiave() const {return nullptr;}  // perche' for each v, k non si puo' (nullptr: si puo')
  virtual bool next(obj*& valore,obj*& chiave,interp& interpreter)=0;
  virtual string print() const override {return "<iteratore>";}
  virtual genereCessione cessione() const override {return RIFIUTATO;}
};

// --- enum ---
// l'enum e' il tipo e il contenitore dei suoi valori: alfa.a1 e' un LOADX sull'enum. I valori
// sono creati una volta alla dichiarazione (ENUM) e si confrontano per identita'.
class enumVal;
class enumType : public obj, public tipo {
  int nome;
public:
  string dichiarante;                          // il contesto che lo dichiara, "m" o "m.C" (change serializzazione)
private:
  vector<enumVal*> valori;                     // in ordine di dichiarazione
  ankerl::unordered_dense::map<int,int> indice; // nome internato -> posizione in valori
public:
  explicit enumType(int n):nome{n}{}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::ENUM;}
  virtual bool contieneValore(const obj* v,verifica& c) const override;
  virtual bool accettaSottotipo(const obj* s) const override;
  virtual void trace(Tracer& t) override;
  void aggiungiValore(int v);
  const vector<enumVal*>& elementi() const {return valori;}
  string nomeEnum() const {return theStringIntern.get(nome);}
  bool haValore(int intern) const {return indice.count(intern)>0;}
  virtual string print() const override {return nomeEnum();}   // come tipo: "... compatibile con il tipo alfa"
  virtual obj* load(int intern) override {
	auto it=indice.find(intern);
	if (it==indice.end()) throw domain_error("name '"+theStringIntern.get(intern)+"' not found in enum "+nomeEnum());
	return (obj*)valori[it->second];
  }
  virtual void store(int,obj*) override {throw domain_error("enum "+nomeEnum()+": values cannot be assigned");}
  virtual void nomiDefiniti(vector<int>& n) const override;   // v.Dict: i valori
  virtual obj* eq(const obj* o) const override {return o==this?theTrue:theFalse;}
  virtual obj* ne(const obj* o) const override {return o!=this?theTrue:theFalse;}
};

class enumVal : public obj {
  enumType* tipo;
  int nome;
public:
  enumVal(enumType* t,int n):tipo{t},nome{n}{}
  virtual void trace(Tracer& t) override {t(tipo);}
  const enumType* tipoEnum() const {return tipo;}
  virtual const obj* tipoDi() const override {return tipo;}
  virtual string print() const override {return tipo->nomeEnum()+"."+theStringIntern.get(nome);}
  virtual obj* eq(const obj* o) const override {return o==this?theTrue:theFalse;}
  virtual obj* ne(const obj* o) const override {return o!=this?theTrue:theFalse;}
  int nomeValore() const {return nome;}
  virtual obj* lt(const obj*) const override {throw domain_error("enum: only = and <> are allowed");}
  virtual obj* le(const obj*) const override {throw domain_error("enum: only = and <> are allowed");}
  virtual obj* ge(const obj*) const override {throw domain_error("enum: only = and <> are allowed");}
  virtual obj* gt(const obj*) const override {throw domain_error("enum: only = and <> are allowed");}
};

void enumType::trace(Tracer& t){for(enumVal* v:valori) t(v);}
void enumType::aggiungiValore(int v){
  if (indice.find(v)!=indice.end()) throw domain_error("enum "+nomeEnum()+": repeated value "+theStringIntern.get(v));
  indice[v]=(int)valori.size();
  valori.push_back(new enumVal(this,v));
}

// for each su un'enum: i valori in ordine, senza chiave (come le tuple)
class enumIter : public iterObj {
  enumType* en;
  int pos=0;
public:
  explicit enumIter(enumType* e):en{e}{}
  virtual void trace(Tracer& t) override {t(en);}
  virtual const char* senzaChiave() const override {return ": enums have no key";}
  virtual bool next(obj*& valore,obj*&,interp&) override {
	if (pos>=(int)en->elementi().size()) return false;
	valore=en->elementi()[pos++];
	return true;
  }
};

// array: visita viva per posizione, la lunghezza e' riletta a ogni passo
class arrayIter : public iterObj {
  arrayObj* a;
  int pos=0;
public:
  explicit arrayIter(arrayObj* aa):a{aa}{}
  //
  virtual void trace(Tracer& t) override {t(a);}
  //
  virtual bool next(obj*& valore,obj*& chiave,interp&) override {
	if (pos>=a->len()) {intero(a->guscio);return false;}
	valore=a->sliceidx(pos);
	if (nomeChiave>=0) chiave=nuovoInt(pos);
	pos++;
	return true;
  }
};

class tupleIter : public iterObj {
  tupleObj* tu;
  int pos=0;
public:
  explicit tupleIter(tupleObj* tt):tu{tt}{}
  //
  virtual void trace(Tracer& t) override {t(tu);}
  //
  virtual const char* senzaChiave() const override {return ": tuples have no key";}
  virtual bool next(obj*& valore,obj*&,interp&) override {
	if (pos>=tu->size()) {intero(tu->guscio);return false;}
	valore=tu->elem(pos++);
	return true;
  }
};

// dizionario: le chiavi sono copiate all'inizio (un rehash invaliderebbe un iteratore
// della hash map), il valore e' quello del momento della visita
class dictIter : public iterObj {
  dictObj* d;
  vector<string> k;
  size_t pos=0;
public:
  explicit dictIter(dictObj* dd):d{dd}{d->chiavi(k);}
  //
  virtual void trace(Tracer& t) override {t(d);}
  //
  virtual bool next(obj*& valore,obj*& chiave,interp&) override {
	while (pos<k.size()) {
	  obj* v=d->trova(k[pos]);
	  if (v!=nullptr) {
		valore=v;
		if (nomeChiave>=0) chiave=new strObj(k[pos]);
		pos++;
		return true;
	  }
	  intero(d->guscio);
	  pos++;                                              // chiave che non c'e' piu': saltata
	}
	intero(d->guscio);
	return false;
  }
};

// visita parallela (FOREACH_INIT 2): il valore viene dal primo iteratore, la "chiave" e' il
// valore del secondo; i due interni non calcolano chiavi. Se ne finisce uno solo e' un errore
class zipIter : public iterObj {
  iterObj* a;
  iterObj* b;
public:
  zipIter(iterObj* aa,iterObj* bb):a{aa},b{bb}{}
  //
  virtual void trace(Tracer& t) override {t(a);t(b);}
  //
  virtual bool next(obj*& valore,obj*& chiave,interp& interpreter) override;
};

// --- i contenitori con nomi (classi, variabili locali, moduli ...)

// compatibilita' fra il tipo dichiarato di una variabile e il valore che le viene
// assegnato (check di tipo in STORE/VAR_STORE/inizializzazione dei parametri).
// La definizione e' in fondo, dopo la dichiarazione di tutte le classi dei valori:
// qui serve solo il prototipo perche' lo usano i metodi del contesto.
// i==nullptr: sonda (un tipo con with vale per il solo tipo base, nessun predicato);
// i!=nullptr: verifica vera, il predicato viene eseguito.
bool tipoCompatibile(const obj* tipo,const obj* valore,interp* i=nullptr);
// il valore da memorizzare in un nome di quel tipo: un int dove serve un float diventa float
obj* adattaTipo(const obj* tipo,obj* valore);

// la forma di un contesto: i nomi e le loro posizioni. Un contesto ne ha uno proprio, il frame
// di una chiamata usa quello della funzione (costruito una volta in makeProcOrFunc)
struct layout {
  ankerl::unordered_dense::map<int,int> posizioni;      // nome internato -> posizione
  vector<int> nomi;                                     // nome internato per posizione
  // i flag per posizione: FLAG_COSTANTE (change variabili-const), FLAG_LOCALE (change nomi-locali);
  // puo' essere piu' corto di nomi (le posizioni oltre la fine non hanno flag). mutable: CONST lo
  // scrive anche nel layout condiviso di una funzione, sempre lo stesso bit per lo stesso nome
  static constexpr char FLAG_COSTANTE=1, FLAG_LOCALE=2;
  static constexpr char FLAG_GUARDATO=4;  // un attributo dentro un with (change stati-classi): si scrive solo nello stato
  static constexpr char FLAG_OSSERVATO=16;  // la variabile di un observer: scriverla cambia il collegamento (change eventi)
  static constexpr char FLAG_CONDIVISA=32;  // var ... shared (change thread-a-turno): si usa solo dentro own
  static constexpr char FLAG_INVARIANTE=8;  // un attributo di una classe con invarianti: dopo una scrittura esterna si controllano (change invarianti)
  mutable vector<char> flag;
  // identita' del layout per le cache dei pcode (LOAD_MODULE): un numero mai riusato, cosi' un
  // layout nuovo allocato all'indirizzo di uno liberato non si confonde con quello
  long id=++contatore;
  mutable std::atomic<int> testa{0};                     // della func, per start: vedi leggiTesta (turni.cpp); 0: da leggere
  layout()=default;
  layout(const layout& l):posizioni{l.posizioni},nomi{l.nomi},flag{l.flag},id{++contatore}{}   // una copia e' un layout diverso
  layout& operator=(const layout& l){posizioni=l.posizioni;nomi=l.nomi;flag=l.flag;id=++contatore;return *this;}
  struct conta {                                         // ogni thread ne prende un milione per volta
	long n,fine;
	long operator++(){
	  if (__builtin_expect(n==fine,0)) {n=__atomic_fetch_add(&tutti,1000000,__ATOMIC_RELAXED);fine=n+1000000;}
	  return ++n;
	}
  };
  static inline long tutti=0;
  static inline thread_local conta contatore{0,0};
};

// il valore degli slot di un frame non ancora dichiarati: distinto da nil, che e' un valore
// legittimo (var int x senza inizializzazione). Non esce mai su una pila: tutti gli accessi
// per posizione passano da posizioneDi/slotDichiarato
class uninitObj: public obj {
public:
  virtual string print() const override {return "<uninit>";}
};
lockgc_ptr<obj> theUninit{new uninitObj()};

// --- gli osservatori di un'istanza o di un modulo (change eventi), in ordine di collegamento ---
// Li tiene vivi l'osservato (trace). id: mai riusato, cosi' chi gira sa se un collegamento e' ancora quello
struct legame {long id;obj* chi;int var,evento,proc;};
struct elencoOsservatori {
  vector<legame> v;
  void trace(Tracer& t) {for (legame& l:v) t(l.chi);}
};
class contextObj;
void scriviOsservato(contextObj* c,int pos,obj* value);
// una proc di una classe o di un modulo che osserva var.evento; le posizioni solo per una classe
struct osservazione {int proc,var,evento;};

class contextObj : public obj {
protected:
  contextObj* superlevel;                               // il contesto dove verranno cercate tutte le etichette non trovate in questo contesto
  // il frame di un metodo cerca un nome nudo anche nell'istanza, prima del superlevel:
  // LOAD_MODULE/STORE_MODULE non possono andare diretti al modulo
  virtual bool comeModulo() const {return false;}       // gli altri thread leggono i suoi nomi: si dichiara nel momento esclusivo
  bool frameDiMetodo=false;
private:
  // i nomi del contesto sono posizionali (purelexical.cpl 12 e 15): ogni nome ha una posizione,
  // mai spostata; valore e tipo dichiarato stanno nei due vettori del contesto, il nome e la
  // mappa nome -> posizione stanno nel LAYOUT (la forma del contesto).
  // Moduli, classi, istanze, builtin e parametri usano il layout proprio, che cresce in coda
  // in ordine di ingresso; il frame di una chiamata usa il layout della funzione, condiviso
  // da tutte le chiamate, ed e' gia' dimensionato: gli slot non ancora dichiarati valgono
  // theUninit e restano invisibili (posizioneDi li ignora).
  // Chi usa le posizioni tiene l'indice, mai un puntatore nei vettori.
  layout proprio;                                       // il layout del contesto, quando non e' condiviso
  const layout* forma=&proprio;                         // il layout in uso: proprio o quello della funzione
  vector<obj*> valori;                                  // valore per posizione (theUninit = non ancora dichiarato)
  vector<obj*> tipi;                                    // tipo dichiarato per posizione (theNil = senza tipo, come any)
  // prima di aggiungere a un layout condiviso se ne fa una copia privata: un nome che la
  // funzione non dichiara nel testo (p-code scritto a mano) non deve finire nelle altre chiamate
  layout& layoutModificabile() {
	if (forma!=&proprio) {proprio=*forma;forma=&proprio;}
	return proprio;
  }
public:
  contextObj();                                         // se non viene specificato un superlevel il superlevel sarà built-in
  explicit contextObj(contextObj* sl):superlevel{sl}{}  // il costruttore che specifica quale è il contesto che fa da superlevel
  contextObj(const contextObj&)=delete;                 // forma punterebbe al layout proprio di un altro contesto
  virtual contextObj* contestoPosizionale() override {return this;}
  // this in un metodo (pcode THIS): l'istanza a cui e' legato il frame. Solo i frame dei metodi
  // la danno; ogni futuro frame che esegue un metodo deve ridefinirlo
  virtual obj* istanzaThis() const {return nullptr;}
  contextObj& operator=(const contextObj&)=delete;
  //
  virtual void trace(Tracer& t) override {
	for(obj* o:valori) t(o);
	for(obj* o:tipi) t(o);
  }	
  //
  // --- accesso posizionale ---
  // la posizione del nome a questo livello (non risale il superlevel), -1 se non c'e'
  // o se lo slot non e' ancora dichiarato
  // un'altra variabile shared la puo' scrivere chi la possiede mentre qui si guarda solo se c'e'
  __attribute__((always_inline)) bool dichiarato(int pos) const {return __atomic_load_n(&valori[pos],__ATOMIC_RELAXED)!=(obj*)theUninit;}
  int posizioneDi(int intern) const {
	int pos=posizioneNelLayout(intern);
	return pos>=0 && pos<(int)valori.size() && dichiarato(pos)?pos:-1;
  }
  // la posizione del nome nel layout, anche se lo slot non e' ancora dichiarato; -1 se il nome
  // non e' nel layout (le istanze materializzano cosi' un membro della classe)
  int posizioneNelLayout(int intern) const {
	auto ff=forma->posizioni.find(intern);
	return ff!=forma->posizioni.end()?ff->second:-1;
  }
  // il layout dei nomi propri: le istanze di una classe usano quello della classe
  const layout* layoutProprio() const {return &proprio;}
  // il modulo esterno, se leggere o assegnare il suo slot pos equivale a load/store del nome
  // in questo contesto (LOAD_MODULE/STORE_MODULE, design D3): non un frame di metodo, layout
  // condiviso senza il nome (verificato una volta per layout, idVerificato e' la cache del
  // pcode), superlevel posizionale con il nome dichiarato in pos. Altrimenti nullptr.
  contextObj* moduloPerPosizione(int pos,int intern,long& idVerificato) {
	if (frameDiMetodo || forma==&proprio) return nullptr;
	if (forma->id!=__atomic_load_n(&idVerificato,__ATOMIC_RELAXED)) {
	  if (forma->posizioni.find(intern)!=forma->posizioni.end()) return nullptr; // il nome puo' essere locale
	  __atomic_store_n(&idVerificato,forma->id,__ATOMIC_RELAXED);
	}
	contextObj* m=superlevel;
	if (m==nullptr) return nullptr;
	if (m->contestoPosizionale()!=m || !m->slotDichiarato(pos,intern)) return moduloOltre(m,pos,intern);
	return m;
  }
  static contextObj* moduloOltre(contextObj* m,int pos,int intern);   // attraverso il contesto dei parametri di una func generica
  virtual bool trasparente() const {return false;}       // il contesto dei parametri di tipo (contestoTipi)
  // lo slot pos e' dichiarato con quel nome? (LOAD_LOCAL/STORE_LOCAL)
  // always_inline: e' nel percorso caldo di LOAD_LOCAL/STORE_LOCAL in run(), e gcc smette di
  // inlinarlo quando interpreter.cpp cresce (misurato con callgrind)
  __attribute__((always_inline)) bool slotDichiarato(int pos,int intern) const {
	return pos>=0 && pos<(int)valori.size() && forma->nomi[pos]==intern && dichiarato(pos);
  }
  // i vettori coprono tutto il layout: se il layout e' cresciuto dopo la preparazione (un'istanza
  // creata prima della fine della classe, solo da p-code scritto a mano) si allungano con slot vuoti
  void estendiAlLayout() {
	size_t n=forma->nomi.size();
	if (valori.size()<n) {valori.resize(n,theUninit);tipi.resize(n,theNil);}
  }
  // dichiara lo slot pos del layout ancora vuoto, senza adattamento ne' check di tipo
  // (materializzazione di un membro in un'istanza: il valore viene dalla classe)
  void materializza(int pos, obj* tipo, obj* valore) {
	if (pos>=(int)valori.size()) estendiAlLayout();
	if (valori[pos]!=theUninit) erroreGiaDichiarato(forma->nomi[pos]);
	valori[pos]=valore;
	tipi[pos]=tipo==nullptr?(obj*)theNil:tipo;
  }
  // dichiara il nome, senza adattamento ne' check di tipo: ritorna la posizione.
  // Nome del layout ancora non dichiarato: occupa il suo slot; nome nuovo: in coda.
  int aggiungi(int intern, obj* tipo, obj* valore) {
	if (__builtin_expect(insieme::entra!=nullptr,0) && comeModulo()) {
	  lockgc_ptr<obj> t1{tipo},t2{valore};
	  insieme::esclusivo e;
	  return aggiungiDavvero(intern,tipo,valore);
	}
	return aggiungiDavvero(intern,tipo,valore);
  }
  int aggiungiDavvero(int intern, obj* tipo, obj* valore) {
	if (tipo==nullptr) tipo=theNil;                     // il tipo c'e' sempre: senza tipo dichiarato vale theNil
	int lp=posizioneNelLayout(intern);
	if (lp>=0) {
	  materializza(lp,tipo,valore);
	  return lp;
	}
	layout& l=layoutModificabile();
	estendiAlLayout();                                  // la nuova posizione segue tutto il layout
	int pos=(int)valori.size();
	l.posizioni.emplace(intern,pos);
	l.nomi.push_back(intern);
	if ((size_t)pos<l.flag.size()) l.flag[pos]=0;       // bit rimasti da prima di svuota
	else l.flag.push_back(0);                           // flag mai piu' corto di nomi (localeSlotHit)
	valori.push_back(valore);
	tipi.push_back(tipo);
	return pos;
  }
  obj* slot(int pos) const {return valori[pos];}
  // change thread-a-turno: i valori per la cessione, e il contenuto di da che passa qui (da resta senza nomi)
  vector<obj*>& slotTutti() {return valori;}
  void prendiDa(contextObj& da) {
	valori.swap(da.valori);tipi.swap(da.tipi);
	if (da.forma==&da.proprio) {proprio=da.proprio;forma=&proprio;} else forma=da.forma;
	da.valori.clear();da.tipi.clear();
	da.proprio=layout();da.forma=&da.proprio;
  }
  // lo slot pos con quel nome, se il thread che gira lo puo' usare senza cercarlo per nome
  virtual bool perFilo(int pos,int intern) {return false;}
  // valore e tipo nuovi per uno slot gia' dichiarato, senza check (la variabile di un catch)
  void ridichiara(int pos, obj* tipo, obj* v) {valori[pos]=v;tipi[pos]=tipo==nullptr?(obj*)theNil:tipo;}
  __attribute__((always_inline)) void setSlot(int pos, obj* v) {__atomic_store_n(&valori[pos],v,__ATOMIC_RELAXED);}   // senza adattamento ne' check di tipo
  obj* tipoSlot(int pos) const {return tipi[pos];}
  int nomeSlot(int pos) const {return forma->nomi[pos];}
  // la posizione e' una costante? (nel layout: vale per ogni frame della stessa funzione)
  char flagSlot(int pos) const {return (size_t)pos<forma->flag.size()?forma->flag[pos]:0;}  // pos<0: nessuno
  bool costanteSlot(int pos) const {return flagSlot(pos)&layout::FLAG_COSTANTE;}
  bool condivisaSlot(int pos) const {return flagSlot(pos)&layout::FLAG_CONDIVISA;}
  void marcaCondivisa(int pos) {marcaFlag(pos,layout::FLAG_CONDIVISA);}
  bool localeSlot(int pos) const {return flagSlot(pos)&layout::FLAG_LOCALE;}
  // per l'hit di LOADX: pos e' una posizione del layout (slotDichiarato) e flag non e' mai piu' corto
  // di nomi (aggiungi e il layout dei frame lo allungano insieme), quindi senza controllo dei limiti
  bool localeSlotHit(int pos) const {return forma->flag[pos]&layout::FLAG_LOCALE;}
  void marcaFlag(int pos,char f) {
	vector<char>& c=forma->flag;
	if (pos<(int)c.size() && (c[pos]&f)==f) return;     // CONST in una func: gia' nel suo layout, che i thread leggono
	std::optional<insieme::esclusivo> e;
	if (comeModulo()) e.emplace();
	if ((int)c.size()<=pos) c.resize(forma->nomi.size()>(size_t)pos?forma->nomi.size():pos+1,0);
	c[pos]|=f;
  }
  void marcaCostante(int pos) {marcaFlag(pos,layout::FLAG_COSTANTE);}
  // const profondo di un'istanza (change const-profondo): una copia privata del layout con ogni
  // posizione costante, cosi' ogni scrittura prende il ramo freddo dei flag gia' esistente
  void rendiTuttoCostante() {
	layout& l=layoutModificabile();
	if (l.flag.size()<l.nomi.size()) l.flag.resize(l.nomi.size(),0);
	for (char& f:l.flag) f|=layout::FLAG_COSTANTE;
  }
  // un'istanza congelata? (solo per il messaggio dell'errore, nei rami freddi)
  virtual bool istanzaCongelata() const {return false;}
  // un nome local raggiunto con il punto (LOADX/STOREX, FROM): per il messaggio
  virtual string descriviLocale() const {return "module "+getName();}
  // un nome appena dichiarato da func, proc, class, type, enum o import e' costante: il pcode lo marca da se'
  // dopo add. Non una dichiaraCostante che chiama add: con meno chiamanti diretti di add gcc lo inlinava in
  // initParms (+0.7% di Ir su fib(22), misurato)
  void marcaCostanteNome(int intern) {marcaCostante(posizioneDi(intern));}
  const layout* layoutInUso() const {return forma;}
  // il frame di un generatore (change generatori) prende il contenuto di quello della chiamata: stesse posizioni
  void copiaDa(const contextObj& da) {
	if (da.forma==&da.proprio) {proprio=da.proprio;forma=&proprio;} else forma=da.forma;
	valori=da.valori;tipi=da.tipi;
  }
  // v.Dict: i nomi degli slot dichiarati (un nome del layout non ancora dichiarato e' invisibile)
  virtual void nomiDefiniti(vector<int>& n) const override {
	for (size_t p=0;p<valori.size();p++) if (valori[p]!=theUninit && !localeSlot((int)p)) n.push_back(forma->nomi[p]);
  }
  int dimensione() const {return (int)valori.size();}   // slot non dichiarati compresi
  // il contesto torna senza nomi (frame riciclati): i vettori tengono la capacita'
  void svuota() {
	valori.clear();tipi.clear();
	proprio.posizioni.clear();proprio.nomi.clear();     // costante no: e' sul percorso di ogni chiamata;
	forma=&proprio;                                     // aggiungi azzera il bit di una posizione riusata
  }
  // frame di una chiamata: usa il layout della funzione, tutti gli slot ancora da dichiarare
  void prepara(const layout* l) {
	forma=l;
	valori.assign(l->nomi.size(),theUninit);
	tipi.assign(l->nomi.size(),theNil);
  }
  //
  // il valore che fallisce il check di tipo: il nome in mezzo al messaggio per
  // dire dove e' successo, e la consegna come fa il container dei builtin col
  // "name not found": l'eccezione, che main stampa con modulo e riga
  // inline: senza --typecheck/-c costa solo il test dell'opzione, la verifica vera e' fuori linea
  void checkTipo(int intern,const obj* tipo,const obj* valore) const {
	if (tipocheckOpzione) checkTipoLento(intern,tipo,valore);
  }
  static void checkTipoLento(int intern,const obj* tipo,const obj* valore) __attribute__((noinline)) {
	if (!tipoCompatibile(tipo,valore,interpCorrente)) {
	  string err=nomeVisibile(intern)+": value "+valore->print()+" is not compatible with type "+stampaTipo(tipo);
	  throw domain_error(err);
	}
  }
  virtual void add(int intern, obj* type) {
	aggiungi(intern,type,theNil);                         // la dichiarazione senza inizializzazione parte nil: il NOT si controllo' alla prima assegnazione
  }
  // noinline: gcc la portava dentro initParms, nel ramo raro di dichiaraParametro (+0.9% di Ir su fib, misurato)
  __attribute__((noinline)) virtual void add(int intern, obj* type, obj* value) {
	if (posizioneDi(intern)>=0) erroreGiaDichiarato(intern);
	value=adattaTipo(type,value);                         // un int in un float diventa float, anche senza --typecheck
	checkTipo(intern,type,value);                         // VAR_STORE e inizializzazione dei parametri: il valore deve stare nel tipo
	aggiungi(intern,type,value);
  }
  virtual obj* load(int intern) override {
    obj* o=loadDirect(intern);
    if (o) return o;
    return superlevel->load(intern);
  }
  virtual obj* loadDirect(int intern) {
	int pos=posizioneDi(intern);
	return pos>=0?valori[pos]:nullptr;
  }
  // il parametro in posizione pos di un frame preparato, con un valore gia' adattato e controllato
  void mettiSlot(int pos,obj* tipo,obj* value) {valori[pos]=value;tipi[pos]=tipo;}
  // assegna il nome di questo livello in posizione pos, con adattamento e check del tipo dichiarato
  // dichiara lo slot pos (parametro di un frame preparato) con adattamento e check del tipo, senza ricerche
  // adattabile=false: il tipo non puo' adattare nessun valore (precalcolato, vedi tipoAdattabile)
  void dichiaraSlot(int pos, obj* tipo, obj* value, bool adattabile=true) {
	if (tipo==nullptr) tipo=theNil;
	if (valori[pos]!=theUninit) erroreGiaDichiarato(forma->nomi[pos]);
	if (adattabile) value=adattaTipo(tipo,value);         // un int in un float diventa float, anche senza --typecheck
	checkTipo(forma->nomi[pos],tipo,value);
	valori[pos]=value;
	tipi[pos]=tipo;
  }
  // il parametro j di un frame: nel layout della funzione i parametri sono le prime posizioni,
  // nello stesso ordine; se lo slot j non e' quel nome (frame non preparato) si dichiara per nome
  void dichiaraParametro(int j, int intern, obj* tipo, obj* value, bool adattabile=true) {
	if (j<(int)valori.size() && forma->nomi[j]==intern) dichiaraSlot(j,tipo,value,adattabile);
	else add(intern,tipo,value);
  }
  // la forma da integrare sempre: solo storeDirect, che e' a ogni scrittura di un attributo da un metodo (gcc smette di
  // farlo da solo quando si aggiunge un altro chiamante di storeSlot)
  __attribute__((always_inline)) void storeSlotInLinea(int pos, obj* value) {
	obj* tipo=tipi[pos];
	value=adattaTipo(tipo,value);                         // un int in un float diventa float, anche senza --typecheck
	checkTipo(forma->nomi[pos],tipo,value);
	setSlot(pos,value);
  }
  void storeSlot(int pos, obj* value) {storeSlotInLinea(pos,value);}
  // change eventi: la variabile intern di questo contesto, osservata, e' passata da prima a dopo
  virtual void ricollega(int intern,obj* prima,obj* dopo) {}
  virtual void store(int intern, obj* value) override {
	int pos=posizioneDi(intern);
	if (pos>=0) {
	  if (char f=flagSlot(pos)) {
		if (f&layout::FLAG_COSTANTE) erroreCostante(intern);
		if (f&layout::FLAG_OSSERVATO) {scriviOsservato(this,pos,value);return;}
	  }
	  storeSlot(pos,value);
	}
	else superlevel->store(intern,value);
  }
  // il nome e' dichiarato in questo livello? non risale il superlevel (variabile del for)
  bool isLocal(int intern) const {return posizioneDi(intern)>=0;}
  // il contesto dove prosegue la ricerca: serve ai metodi per trovare il modulo della classe che li definisce
  contextObj* getSuperlevel() const {return superlevel;}
  // la home del frame di un metodo dichiarato in questo contesto: per una classe il suo superlevel
  // (il frame cerca nell'istanza, poi nel modulo); il contesto dei parametri di un metodo generico
  // istanziato e' la home stessa (change metodi-generici)
  virtual contextObj* homeMetodo() {return superlevel;}
  // i nomi in ordine di posizione: ",tipo nome (valore)" per ognuno
  string printNomi() const {
	string s="";
	for(int i=0;i<dimensione();i++)
	  if (valori[i]!=theUninit)                           // gli slot non ancora dichiarati non ci sono
		s+=","+stampaTipo(tipi[i])+" "+theStringIntern.get(forma->nomi[i])+" ("+valori[i]->print()+")";
	return s;
  }
  virtual string print() const override {return "container "+printNomi();}
  virtual string getName() const {return "???";}
};

// il contesto in cui gira il predicato di un tipo con with: this e' il valore controllato,
// in sola lettura; ogni altro nome prosegue nel modulo dichiarante. Solo this e' locale,
// quindi solo un assegnamento a this e' rifiutato (in sorgente e' gia' un errore di sintassi,
// questo chiude il p-code scritto a mano). Un nome del modulo resta assegnabile come altrove.
class withContext : public contextObj {
public:
  explicit withContext(contextObj* modulo):contextObj(modulo){}
  // una dichiarazione dentro il predicato non ha senso (lexpr non dichiara): errore
  virtual void add(int,obj*) override {throw domain_error("with: this cannot be assigned");}
  virtual void add(int,obj*,obj*) override {throw domain_error("with: this cannot be assigned");}
  virtual void store(int intern,obj* value) override {
	if (posizioneDi(intern)>=0) throw domain_error("with: this cannot be assigned");
	contextObj::store(intern,value);                       // risale al modulo
  }
};

// una referenza (parametri-referenza): la variabile in posizione pos del contesto ctx. Esiste solo
// come argomento di una chiamata (@nome) e nello slot del parametro per referenza durante la
// chiamata, quindi ctx (un frame piu' in basso nella pila, un modulo, un'istanza, una cella) e'
// sempre vivo; lo traccia comunque, per la cella privata di un parametro non passato
class refObj : public obj {
public:
  contextObj* ctx;
  int pos;
  refObj(contextObj* c,int p):ctx{c},pos{p}{}
  virtual void trace(Tracer& t) override {t(ctx);}
  virtual string print() const override {return "<ref "+nomeVisibile(ctx->nomeSlot(pos))+">";}
  virtual genereCessione cessione() const override {return RIFIUTATO;}
};

// la classe che implementa i builtin: ferma la ricerca perché è sempre l'ultimo livello
// Compare (change sort-e-compare) e Iterable (change iterable) sono scritte in cpl2: predefiniti.cpl, con il p-code in
// predefiniti.h. Il loro modulo si carica alla prima lettura di uno dei due nomi (caricaPredefinito); prima si vedono solo
// in builtin.Dict
static const int theNomeCompare=theStringIntern.add("Compare"),theNomeIterable=theStringIntern.add("Iterable");
static bool ePredefinito(int intern){return intern==theNomeCompare || intern==theNomeIterable;}
static obj* caricaPredefinito(int intern);

class builtInContainer : public contextObj {
public:	
  virtual contextObj* contestoPosizionale() override {return nullptr;} // store senza check di tipo: niente cache
  virtual obj* load(int intern) override {
	obj* o=loadDirect(intern);
	if (o!=nullptr) return o;
	o=caricaPredefinito(intern);
	if (o!=nullptr) return o;
	string err=theStringIntern.get(intern)+" name not found";
	throw out_of_range(err);
  }
  virtual void nomiDefiniti(vector<int>& n) const override;
  // i nomi dei built-in non si assegnano (change nomi-dict): ne' builtin.At := 1 ne' At := 5 quando
  // nessun contesto piu' interno dichiara At (prima sostituiva il built-in per tutto il processo)
  virtual void store(int intern, obj* value) override {
	if (posizioneDi(intern)<0 && !ePredefinito(intern)) throw out_of_range(theStringIntern.get(intern)+" name not found");
	throw domain_error("builtin: names of a native module cannot be assigned");
  }
  virtual string print() const override {return "<module builtin>";}
  int adx(int intern, obj* type, obj* value){add(intern,type,value);return 1;} // funzione per caricare le procedure c++ nei builtin
};

lockgc_ptr<builtInContainer> theBuiltIn{new builtInContainer};
// error e' un nome predefinito il cui valore e' il tipo (catch (error e) e' LOAD error)
static const int theErrorRegistrato=theBuiltIn->adx(theStringIntern.add("error"),theNil,theErrorType);
static const int theCanaleRegistrato=theBuiltIn->adx(theStringIntern.add("channel"),theNil,theCanaleNome);

// il costruttore di un contesto che non specifica qual è il suo contesto di base riceve builtin come punto finale della ricerca
contextObj::contextObj():superlevel{theBuiltIn}{};

// --- contenitore che cerca in locale e nel modulo
class procContextObj : public contextObj {
};

// --- il sistema ---

// change opzioni-check: CHECK segna dove comincia un pezzo di contratto; il pezzo finisce al primo pcode che lo controlla
// (o al POP dopo il salvataggio di old.x). A contratti accesi si toglie il segno, a contratti spenti tutto il pezzo: run()
// non vede niente in nessun caso. Un programma compilato prima non ha CHECK e controlla sempre i suoi contratti
__attribute__((noinline,cold)) void pcodeProgram::sistemaControlli(){
  vector<pcode*> v;
  int nativo=-1;                                          // nel corpo cpl2 di una native: l'etichetta della fine
  auto metti=[&](pcode* p){v.push_back(p);};
  for (size_t i=0;i<prg.size();i++) {
	pcode* p=prg[i];
	int c=p->getCode();
	if (c==P_NATIVE) nativo=static_cast<pcodeNative*>(p)->label;
	else if (c==P_LABEL && p->getIntValue()==nativo) nativo=-1;
	if (c!=P_CHECK) {metti(p);continue;}
	if (contrattiOpzione) {delete p;continue;}
	size_t f=i+1;
	for (;f<prg.size();f++) {
	  int d=prg[f]->getCode();
	  if (d==P_PRE || d==P_POST || d==P_ASSERT || d==P_ASSUME || d==P_INVARIANT || d==P_STATE || d==P_STATE_PRE ||
		  d==P_OBSERVER || d==P_GUARD || d==P_CLASS_INVARIANT || d==P_POSTS) break;
	  // pcodeVarStore si presenta come P_VAR
	  if ((d==P_VAR || d==P_BLOCK_VAR_STORE) && theStringIntern.get(prg[f]->getIntValue()).compare(0,4,"old.")==0) {f++;break;}
	}
	if (f>=prg.size()) {metti(p);continue;}
	if (prg[f]->getCode()==P_STATE_PRE) {
	  delete p;
	  static_cast<pcodeStatePre*>(prg[f])->spento=true;
	  metti(prg[f]);
	}
	else if (nativo>=0) {                                 // la libreria conta le istruzioni del corpo: non si tolgono
	  for (size_t k=i;k<=f;k++) metti(prg[k]);
	  static_cast<pcodeCheck*>(p)->fine=(int)v.size()-1;
	}
	else for (size_t k=i;k<=f;k++) delete prg[k];
	i=f;
  }
  prg.clear();
  labelPos.clear();
  for (pcode* p:v) add(p);
}

int pcodeProgram::loadPcd(string fn){
  {                                                       // nome di partenza: il file senza percorso ne' .pcd
	size_t b=fn.find_last_of('/');
	nome=b==string::npos?fn:fn.substr(b+1);
	if (nome.size()>4 && nome.compare(nome.size()-4,4,".pcd")==0) nome.resize(nome.size()-4);
  }
  ifstream pcd(fn);
  if (pcd.good()) return caricaPcd(pcd,fn);
  // file non apribile: prima non diceva niente (vedi D4). Il messaggio nomina
  // il percorso derivato, cosi' si vede che cosa e' stato cercato.
  cerr << "cannot open p-code file: " << fn << endl;
  prg.push_back(new pcodePCodeEnd(0));
  return 0;
}

// il p-code letto da pcd; fn solo per i messaggi
int pcodeProgram::caricaPcd(istream& pcd,const string& fn){
	char line[2000];
	string header="#cpl2" PCODE_VERSIONE;
	release();                                            // i pcode di un caricamento precedente si distruggono, non si dimenticano
	unsigned char code=0;
	pcd.getline(line,2000);
	// le versioni note (AGENTS.md: l'interprete esegue il p-code di ogni versione dalla 0.0.2):
	// la 0.0.2 ha il const superficiale, e CONST/STORE_INIT si caricano nella forma superficiale;
	// fino alla 0.0.3 Write di File e Socket non andava a capo (change write-a-capo)
	bool v002=strcmp(line,"#cpl20.0.2")==0;
	bool v003=v002 || strcmp(line,"#cpl20.0.3")==0;
	// fino alla 0.0.4 import geo.base creava il simbolo base: un file che lo fa va ricompilato (change import-con-punti)
	bool v004=v003 || strcmp(line,"#cpl20.0.4")==0, puntato=false;
	if (header.compare(line)!=0 && !v004){
	  if (strncmp(line,"#cpl2",5)==0)                     // p-code cpl2 di un'altra versione (change formato-call)
		cerr << fn << ": p-code version " << (line+5) << ", expected " PCODE_VERSIONE << endl;
	  else
		cerr << fn << ": not a compiled cpl2 file" << endl;
	  prg.push_back(new pcodePCodeEnd(0));
	  return 0;
	}
	pcd.getline(line,2000);
	bool conCheck=false;
	bool malformato=false;                                // un INT_CONST fuori da 64 bit (interi-senza-trabocco)
	while (!pcd.eof() && code!=P_PCODEEND) {
      code=((unsigned char)line[0])-31;
      //cout << line << endl;
      //cout << prg.size() << " " << pcodetxt[code] << "(" << (int)code << ") " << (char*)(line+1) << endl;
      if (code==P_INT_CONST && !intConstValida(line+1)) malformato=true;
      if (code==P_CALL || code==P_START) {int n;unsigned f;if (!leggiOperandoCall(line+1,n,f) || (code==P_CALL && f&(CALL_MASSIMO|CALL_CODA))) malformato=true;}
      if (v004) {
        if (code==P_IMPORTIDX) puntato=true;
        else if (code==P_IMPORT && puntato) {
          release();
          prg.push_back(new pcodePCodeEnd(0));
          cerr << fn << ": compiled when 'import a.b' defined 'b' instead of 'a.b': recompile the source" << endl;
          return 0;
        }
        else if (code==P_FROM) puntato=false;
      }
      pcode* p;
      // un codice libero: era di un pcode che non c'e' piu'. DELEGATE ha il numero di DIV e PROMISED
      // quello di OLD, che non avevano operando
      if (code<=0 || pcodetxt[code][0]=='\0' || ((code==P_DELEGATE || code==P_PROMISED) && line[1]=='\0')) {
        release();
        prg.push_back(new pcodePCodeEnd(0));
        cerr << fn << ": unknown pcode " << (int)code << ": recompile the source" << endl;
        return 0;
      }
      try {
        if (v003 && code==P_LOADX && strcmp(line+1,"Write")==0) p=new pcodeLoadXWrite003("Write");
        else p=makePCode(code,line+1);
      } catch (const std::exception& e) {                 // un operando rifiutato al caricamento (una data
        release();                                        // non valida in un .pcd scritto a mano): si riporta
        prg.push_back(new pcodePCodeEnd(0));              // qui, col nome del modulo, come un errore senza
        cerr << nome << ": " << e.what() << endl;         // riga, e il file non si esegue
        return 0;
      }
      if (v002) {                                         // const superficiale della 0.0.2 (change const-profondo)
        if (code==P_CONST) static_cast<pcodeConst*>(p)->profondo=false;
        else if (code==P_STORE_INIT) static_cast<pcodeStoreInit*>(p)->profondo=false;
      }
      if (code==P_MODULE_LOCAL) locale=true;
      if (code==P_CHECK) conCheck=true;
      prg.push_back(p);
      // gestione delle label
      if (code==P_LABEL){
	    putLabelPos(atoi(line+1));
		//cout << "-- label:" << id << " pos:" << prg.size()-1 << endl;
	  }
	  pcd.getline(line,2000);
    }
    // un file con la sola intestazione non ha pcode: e' incompleto come uno senza PCODEEND
    if (malformato || prg.empty() || prg.back()->getCode()!=P_PCODEEND || prg.back()->getIntValue()!=0){
	  release();                                          // distrugge i pcode letti: sblocca le loro costanti
	  prg.push_back(new pcodePCodeEnd(0));
	  cerr << fn << " has errors!" << endl;
	  return 0;
	}
	if (conCheck) sistemaControlli();
    return 1;
}

class moduleObj: public contextObj {
  pcodeProgram* prg;	
  string name;
public:
  virtual bool comeModulo() const override {return true;}
  // change eventi: chi osserva gli eventi del modulo, e che cosa osservano le proc del modulo
  elencoOsservatori* osservatori=nullptr;
  vector<osservazione> osserva;
  virtual void trace(Tracer& t) override {if (osservatori) osservatori->trace(t);contextObj::trace(t);}
  virtual void ricollega(int intern,obj* prima,obj* dopo) override;
  moduleObj(const string n,pcodeProgram* p):contextObj(theBuiltIn){name=n;prg=p;}
  // change thread-a-turno: in un thread ogni nome del modulo passa da qui (niente accessi per posizione): costanti e
  // variabili shared possedute, altrimenti e' un errore. Le shared si controllano anche nel principale
  virtual contextObj* contestoPosizionale() override {return theSecondario?nullptr:this;}
  virtual void controllaFilo(int pos) const;
  virtual bool perFilo(int pos,int intern) override;
  virtual obj* loadDirect(int intern) override {
	int pos=posizioneDi(intern);
	if (pos<0) return nullptr;
	if (theGuardaModuli) controllaFilo(pos);
	return slot(pos);
  }
  virtual void store(int intern,obj* value) override {
	if (theGuardaModuli) {int pos=posizioneDi(intern);if (pos>=0) controllaFilo(pos);}
	contextObj::store(intern,value);
  }
  virtual ~moduleObj(){release();delete osservatori;}
  virtual void release(){
	  if (lockCnt()) unlock();
	  if (prg) prg->release();
	  delete prg;
	  prg=nullptr;
  }
  virtual string print() const override;
  virtual string getName() const override {return name;}
  bool interno() const {return prg!=nullptr && prg->locale;}   // module local (change moduli-locali)
};

string moduleObj::print() const {
	//return "<module "+name+">"+" "+printNomi();
	return "<module "+name+">";
}


// --- i moduli nativi: built-in in C++ visibili solo dopo import <modulo>

// il registro: per ogni modulo nativo i suoi built-in, come (nome, fabbrica). Le fabbriche si
// chiamano solo al primo import (sys::loadModule): prima nessun oggetto GC esiste senza radice.
// Una static locale, cosi' il registro e' pronto qualunque sia l'ordine dell'inizializzazione
// statica dei built-in che vi si iscrivono.
typedef obj* (*fabbricaBuiltin)();
inline ankerl::unordered_dense::map<string,vector<pair<string,fabbricaBuiltin>>>& moduliNativi(){
  static ankerl::unordered_dense::map<string,vector<pair<string,fabbricaBuiltin>>> r;
  return r;
}

// il registro dei metodi built-in per tipo (NATIVE_METHODS): per ogni tipo le fabbriche dei suoi
// metodi e, dopo la prima ricerca, i metodi creati, per nome internato. Come per i moduli nativi
// le fabbriche girano solo quando servono (prima ricerca di un metodo di quel tipo, a GC fermo);
// i metodi creati restano bloccati fino a releaseSysObjs. Il registro si riempie solo
// nell'inizializzazione statica: durante l'esecuzione non si aggiungono tipi.
class cppFunc;
struct tabellaMetodi {
  vector<pair<string,fabbricaBuiltin>> fabbriche;
  ankerl::unordered_dense::map<int,cppFunc*> metodi;
  // accessori (change len-accessore): X -> il metodo get_X senza parametri, come per le classi
  ankerl::unordered_dense::map<int,cppFunc*> accessori;
  bool pronta=false;
};
inline ankerl::unordered_dense::map<string,tabellaMetodi>& metodiNativi(){
  static ankerl::unordered_dense::map<string,tabellaMetodi> r;
  return r;
}

// il contesto di un modulo nativo: nessun p-code, solo i built-in del registro. I nomi non si
// assegnano, e senza contesto posizionale la cache in linea di STOREX non scavalca store()
class nativeModuleObj: public moduleObj {
public:
  explicit nativeModuleObj(const string& n):moduleObj(n,nullptr){}
  virtual void controllaFilo(int) const override {}
  virtual contextObj* contestoPosizionale() override {return nullptr;}
  virtual void store(int intern, obj* value) override {
	throw domain_error(getName()+": names of a native module cannot be assigned");
  }
};

// change import-con-punti: import geo.base crea in chi importa il simbolo geo, una cartella che contiene il modulo base;
// import geo.altro ci aggiunge altro. E' di chi importa: un altro modulo vede solo i suoi import. Se chi importa ha
// importato anche il modulo geo, la cartella lo avvolge: i suoi nomi e quelli dei moduli dentro, che non possono coincidere
class cartellaObj: public contextObj {
  string name;
  contextObj* di;                                        // il modulo che importa
public:
  moduleObj* modulo=nullptr;
  cartellaObj(const string& n,contextObj* d):contextObj(nullptr),name(n),di(d){}
  virtual void trace(Tracer& t) override {t(modulo);t(di);contextObj::trace(t);}
  virtual contextObj* contestoPosizionale() override {return nullptr;}   // LOADX e STOREX passano da load e store
  virtual string getName() const override {return name;}
  virtual string print() const override {return "<module "+name+">";}
  // il valore di un nome, nullptr se non c'e'. Un modulo interno lo raggiunge solo il codice di chi l'ha importato
  obj* cerca(int intern) const;
  bool daChiImporta() const;
  [[noreturn]] void manca(int intern) const {
	throw domain_error("no module "+name+"."+theStringIntern.get(intern)+" has been imported");
  }
  virtual obj* load(int intern) override {
	if (obj* o=cerca(intern)) return o;
	if (modulo==nullptr) manca(intern);
	return modulo->load(intern);
  }
  virtual void store(int intern,obj* value) override {
	cerca(intern);                                         // un nome local
	if (posizioneDi(intern)>=0) erroreCostante(intern);
	if (modulo==nullptr) manca(intern);
	modulo->store(intern,value);
  }
  virtual void nomiDefiniti(vector<int>& n) const override {
	bool suo=daChiImporta();
	for (int p=0;p<dimensione();p++) if (suo || !localeSlot(p)) n.push_back(nomeSlot(p));
	if (modulo!=nullptr) modulo->nomiDefiniti(n);
  }
};
// il modulo di un simbolo di import, anche avvolto da una cartella
static moduleObj* moduloDi(obj* o){
  if (auto* c=dynamic_cast<cartellaObj*>(o)) return c->modulo;
  return dynamic_cast<moduleObj*>(o);
}

class sys {
public:
  // i moduli caricati da un file, per nome completo (change identita-moduli): il percorso dalla cartella
  // del programma, con i punti. Lo stesso file ha un nome solo, comunque lo scriva chi lo importa
  ankerl::unordered_dense::map<string,moduleObj*> modules;
  // i moduli nativi gia' importati: a parte, un programma puo' chiamarsi time
  ankerl::unordered_dense::map<string,moduleObj*> nativi;
  string currentDir;                       // la cartella del modulo in esecuzione: da li' partono i suoi import
  string prefisso;                         // il nome completo di quella cartella, col punto in fondo ("geo."); vuoto per il programma
  string dirProgramma;                     // la cartella del programma principale
  // change cartella-lib: le cartelle di --path e lib/ (ricerca.cpp). Un modulo appartiene a quella in cui la ricerca l'ha
  // trovato, contata da 1; 0 la cartella del programma. Il suo nome completo parte da li'
  vector<string> radici;
  int radice=0;                            // quella del modulo in esecuzione
  struct origineModulo {int radice=0;string pcd;};
  ankerl::unordered_dense::map<string,origineModulo> origini;   // per nome completo, come modules
  // dei valori che esistono sempre
  // metodi del sistema 
  sys(): currentDir("."), dirProgramma(".") {}
  void iniziaProgramma(const string& fn){currentDir=dirProgramma=dirOfPath(fn);prefisso.clear();radice=0;}
  virtual ~sys(){release();};
  moduleObj* loadModule(string name, const contextObj* chi=nullptr);   // chi importa; nullptr = Retrieve, nessun controllo
  bool cerca(const string& nome,string& completo,string& pcd,int& rad) const;   // il file di un import; false = in nessuna cartella
  moduleObj* caricaModulo(const string& name, const string& path, const string& pre, const contextObj* chi=nullptr, int rad=0);   // pre: il prefisso dei suoi import
  void unloadModules();
  int execModule(string name);
  // 
  virtual void release(){
	//cout << "elimina i contesti dei moduli" << endl;  
	for(auto& [k,c]:modules) {
		//cout << "elimina " << k << endl;
		c->release(); 
	}
	modules.clear();
	origini.clear();
	for(auto& [k,c]:nativi) c->release();
	nativi.clear();
  }
  string dirOfPath(const string& fn) const;
  string modulePathFor(const string& name, const string& baseDir) const;
};
sys theSys;

// da dove partono gli import, cartella e prefisso insieme: ripristinati all'uscita, anche per un'eccezione
class guardiaCartella {
  string dir=theSys.currentDir,pre=theSys.prefisso;
  int rad=theSys.radice;
public:
  guardiaCartella(const string& d,const string& p,int r=0){theSys.currentDir=d;theSys.prefisso=p;theSys.radice=r;}
  ~guardiaCartella(){theSys.currentDir=dir;theSys.prefisso=pre;theSys.radice=rad;}
  guardiaCartella(const guardiaCartella&)=delete;
};

string sys::dirOfPath(const string& fn) const {
  if (fn.empty()) return ".";
  size_t slash = fn.find_last_of('/');
  if (slash == string::npos) return ".";
  if (slash == 0) return "/";
  return fn.substr(0, slash);
}

string sys::modulePathFor(const string& name, const string& baseDir) const {
  // il .pcd del modulo a.b.c dalla cartella baseDir, la stessa anche dopo os.Cd (change modulo-os)
  return sistema::daIniziale(ricerca::percorso(name,baseDir));
}

// --- il ciclo di esecuzione dei pcode ---

//#define PRINT_PCODE_EXECUTION

// dove e' avvenuto l'errore a runtime: la registra il run() piu' interno attraversato
// dall'eccezione (il primo, gli altri la trovano presa); main la usa per il messaggio
// la condizione di if, elseif, while, until o di un with non e' un bool (IF_FALSE): fuori linea,
// cosi' in ciclo() il ramo d'errore e' una sola chiamata
[[noreturn]] __attribute__((noinline,cold)) static void condizioneNonBool(const obj* v){
  throw domain_error("the condition is not a bool: "+v->print());
}

struct posizioneErrore {
  const pcodeProgram* prg=nullptr;
  int pc=0;
  bool presa=false;
  bool delChiamante=false;            // il run() del corpo non la registra: vale la riga della chiamata (NATIVE_ARGS)
  // fuori linea: dentro run() la faceva crescere e gcc non la inlinava piu' in procObj::call (+2% Ir)
  __attribute__((noinline,cold)) void registra(const pcodeProgram* p,int c){if (delChiamante) delChiamante=false; else if (!presa) {prg=p;pc=c;presa=true;}}
  // la riga del sorgente: il primo LINE a ritroso da pc, 0 se non c'e'
  int riga() const {
	if (prg==nullptr) return 0;
	for(int i=min(pc,prg->size()-1);i>=0;i--)
	  if ((*prg)[i].getCode()==P_LINE) return (*prg)[i].getIntValue();
	return 0;
  }
  // "<modulo>:<riga>: " oppure "<modulo>: " (riga sconosciuta); vuoto senza posizione
  string prefisso() const {
	if (prg==nullptr) return "";
	int r=riga();
	return prg->nome+(r>0?":"+to_string(r):"")+": ";
  }
};
static thread_local posizioneErrore thePosizioneErrore;

class interp;
// change uso-prima-assegnazione: chi legge un nome che vale nil. In un contesto, o cercando il nome come LOAD
__attribute__((noinline,cold)) void lettoNil(contextObj* c,int intern);
__attribute__((noinline,cold)) void lettoNilNome(contextObj* c,int intern);
class interp {
protected:
  // questo si può eliminare rendendo interp un oggetto GCed
  gc_array_<obj> *stack_gc;
  // questo blocco si potrebbe eliminare usando lo stack
  contextObj* saved_ctx; 
  classObj* pending_class;

  friend class pcodeClass; 

  friend class pcodeInherit;
  friend class pcodeRedef;
  friend class pcodeLiskov;
  friend class pcodePromised;
  friend class pcodeDelegate;
  friend class pcodeImplements;
  friend class pcodeEndClass;
  friend class pcodeClassUse;
public:
  vector<obj*> stack;
  int sp,pc,currentSourceLine;
  contextObj* context;
  pcodeProgram* prg;
  bool stop;
  // gli error dei catch in esecuzione, dal piu' esterno: raise senza valore rilancia l'ultimo.
  // Stanno anche sullo stack (sotto il corpo del catch), quindi il GC li vede
  vector<erroreObj*> erroriCatch;
  // corpo di una classe istanziata (change classi-generiche): ENDCLASS ferma la run(). In fondo:
  // in mezzo ai campi caldi ne sposterebbe gli offset
  bool istanziando=false;
  // prepara l'interprete a eseguire il corpo della classe istanziata c dalla posizione inizio
  void preparaIstanza(classObj* c,int inizio){pc=inizio;pending_class=c;saved_ctx=context;istanziando=true;}
  // dichiarazione di una func/proc generica istanziata (change funzioni-generiche): FUNC/PROC ferma la run()
  bool dichiarando=false;
  void preparaDichiarazione(int inizio){pc=inizio;dichiarando=true;}
  struct postoStart* posto=nullptr;                        // start max sul posto, finche' la func non comincia (change start-max)
public:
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

  // il run() piu' interno attraversato da un errore ne registra la posizione: qui prg e pc sono
  // ancora quelli dell'istruzione che ha fallito (pc si incrementa dopo l'esecuzione). Il try sta
  // fuori dal ciclo, in una funzione a parte: dentro il ciclo cambiava il codice generato (misurato)
  void run() {
	// interpCorrente e' l'interprete che sta girando (check di tipo del with): anche le run()
	// annidate lo lasciano su questo, e l'uscita — normale o per eccezione — ripristina quello
	// precedente
	struct guardiaInterp {
	  interp* precedente;
	  guardiaInterp(interp* p):precedente{interpCorrente}{interpCorrente=p;}
	  ~guardiaInterp(){interpCorrente=precedente;}
	} guardiaThis{this};
	try {
	  ciclo();
	} catch (...) {
	  thePosizioneErrore.registra(prg,pc);
	  throw;
	}
  }
  // change done-e-call: con dei Done in attesa la voce di LINE nella tabella dei salti porta a eseguirli; il
  // ciclo non ha nessun test in piu'
#ifdef RUN_WITH_SWITCH
  inline static void* pcodejump[256];
  inline static void* saltoLine[2]={nullptr,nullptr};     // normale, con i Done in attesa
  // atomica: con i thread la cambia anche chi aspetta il turno (turni.cpp)
  static void armaDone(bool si){if (saltoLine[1]) __atomic_store_n(&pcodejump[P_LINE],saltoLine[si],__ATOMIC_RELAXED);}
  // change uso-prima-assegnazione: con il controllo dei tipi le voci delle letture portano a quelle che guardano
  // se il valore e' nil; senza, il ciclo non ha nessun test in piu'
  static constexpr int LETTURE=5;
  static constexpr int codiciLoad[LETTURE]={P_LOAD,P_LOAD_LOCAL,P_LOAD_MODULE,P_LOAD_REF_LOCAL,P_LOADX};
  inline static void* saltoLoad[2][LETTURE]={};           // normali, controllate
  static void armaLetture(bool si){if (saltoLoad[1][0]) for(int i=0;i<LETTURE;i++) pcodejump[codiciLoad[i]]=saltoLoad[si][i];}
#else
  static void armaDone(bool){}
  static void armaLetture(bool){}
#endif
  __attribute__((noinline)) void ciclo() {
#ifdef RUN_WITH_SWITCH
    static bool initPcodeJumps=true;
    if (initPcodeJumps){
      for(int i=0;i<256;i++) pcodejump[i]=&&default_pcode;
      pcodejump[P_PLUS]=&&p_plus;
      pcodejump[P_MINUS]=&&p_minus;
      pcodejump[P_LT]=&&p_lt;
      pcodejump[P_LE]=&&p_le;
      pcodejump[P_POP]=&&p_pop;
      pcodejump[P_LOAD]=&&p_load;
      pcodejump[P_LOAD_LOCAL]=&&p_load_local;
      pcodejump[P_STORE_LOCAL]=&&p_store_local;
      pcodejump[P_INT_CONST]=&&p_int_const;
      pcodejump[P_STORE_RESULT]=&&p_store_result;    
      pcodejump[P_GOTO]=&&p_goto;
      pcodejump[P_IF_FALSE]=&&p_if_false;
      pcodejump[P_CALL]=&&p_call;
      pcodejump[P_ENDPROC]=&&p_endproc;
      pcodejump[P_ENDFUNC]=&&p_endfunc;
      pcodejump[P_ENDPARM]=&&p_endparm;
      pcodejump[P_LINE]=&&p_line;
      saltoLine[0]=&&p_line;
      saltoLine[1]=&&p_line_done;
      for(int i=0;i<LETTURE;i++) saltoLoad[0][i]=pcodejump[codiciLoad[i]];
      saltoLoad[1][0]=&&p_load_c;saltoLoad[1][1]=&&p_load_local_c;saltoLoad[1][2]=saltoLoad[1][3]=&&p_load_nome_c;saltoLoad[1][4]=&&p_loadx_c;
      armaLetture(tipocheckOpzione);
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
      goto *__atomic_load_n(&pcodejump[ppp.getCode()],__ATOMIC_RELAXED);
      p_plus: stack[sp-1]=stack[sp-1]->plus(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_minus:stack[sp-1]=stack[sp-1]->minus(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_lt:stack[sp-1]=stack[sp-1]->lt(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_le:stack[sp-1]=stack[sp-1]->le(stack[sp]);stack.pop_back();sp--;goto endpcode;
      p_pop:stack.pop_back();sp--;goto endpcode;
      p_load:stack.push_back(context->load(ppp.getIntValue()));sp++;goto endpcode;
      p_load_local:{                                  // come pcodeLoadLocal::exec, senza la chiamata virtuale
		const localpcode& l=static_cast<const localpcode&>(ppp);
		int pos=l.getPos(),nome=l.getIntValue();
		stack.push_back(context->slotDichiarato(pos,nome)?context->slot(pos):context->load(nome));
		sp++;
	  }
	  goto endpcode;
      p_store_local:{                                 // come pcodeStoreLocal::exec
		const localpcode& l=static_cast<const localpcode&>(ppp);
		int pos=l.getPos(),nome=l.getIntValue();
		if (context->slotDichiarato(pos,nome)) context->storeSlot(pos,stack[sp]);
		else context->store(nome,stack[sp]);
	  }
	  goto endpcode;
      p_int_const: stack.push_back(ppp.getObjValue()); sp++; goto endpcode;
      p_store_result:context->store_result(stack[sp]);goto endpcode;
      p_goto:pc=prg->getLabelPos(ppp.getIntValue());goto endpcode;
      p_if_false:{
		const obj* v=stack[sp--];stack.pop_back();
		if (v!=theTrue && v!= theFalse) condizioneNonBool(v);
        if (v==theFalse) pc=prg->getLabelPos(ppp.getIntValue());
	    }
        goto endpcode;
      p_call:stack[sp-ppp.getIntValue()]->call(ppp.getIntValue(),*this);goto endpcode;
      p_endproc:stop=true;goto endpcode;
      p_endfunc:if (tipocheckOpzione) context->controllaFineFunc();stop=true;goto endpcode;
      p_endparm:stop=true;goto endpcode;
      p_line: currentSourceLine=ppp.getIntValue();/*ppp.exec(*this);*/goto endpcode;
      p_line_done: currentSourceLine=ppp.getIntValue();rigaLenta(*this);goto endpcode;
      // solo con --typecheck (change uso-prima-assegnazione)
      p_load_c:stack.push_back(context->load(ppp.getIntValue()));sp++;
	  if (stack[sp]==theNil && tipocheckOpzione) lettoNilNome(context,ppp.getIntValue());
	  goto endpcode;
      p_load_local_c:{
		const localpcode& l=static_cast<const localpcode&>(ppp);
		int pos=l.getPos(),nome=l.getIntValue();
		stack.push_back(context->slotDichiarato(pos,nome)?context->slot(pos):context->load(nome));
		sp++;
		if (stack[sp]==theNil && tipocheckOpzione) lettoNilNome(context,nome);
	  }
	  goto endpcode;
      p_load_nome_c:ppp.exec(*this);                      // LOAD_MODULE, LOAD_REF_LOCAL
	  if (stack[sp]==theNil && tipocheckOpzione) lettoNilNome(context,ppp.getIntValue());
	  goto endpcode;
      p_loadx_c:{
		obj* o=stack[sp];
		ppp.exec(*this);
		if (stack[sp]==theNil && tipocheckOpzione) lettoNil(o->contestoPosizionale(),ppp.getIntValue());
	  }
	  goto endpcode;
      default_pcode: ppp.exec(*this);
	  endpcode:
#else      
	  (*prg)[pc].exec(*this);
#endif	  
	  pc++;
	}
  }
};

// il predicato di un tipo con with gira in una run() annidata, in un contesto dedicato:
// this e' il valore controllato, gli altri nomi si cercano nel modulo dichiarante. Lo stato
// dell'interprete (pc/prg/context/stop) e' salvato e ripristinato anche sulle eccezioni.
bool withType::valuta(interp& i,const obj* valore) const {
  struct guardiaWith {
	interp& in;
	int pc;
	pcodeProgram* prg;
	contextObj* ctx;
	bool stop;
	~guardiaWith(){in.pc=pc;in.prg=prg;in.context=ctx;in.stop=stop;}
  } guardia{i,i.pc,i.prg,i.context,i.stop};
  lockgc_ptr<withContext> ctx{new withContext(modulo)};   // radice GC finche' dura il predicato
  static const int thisIntern=theStringIntern.add("this");
  ctx->aggiungi(thisIntern,theNil,const_cast<obj*>(valore)); // this: niente adattamento ne' check
  i.context=ctx;
  i.prg=prg;
  i.pc=start;
  i.stop=false;
  i.run();                                                 // si ferma su ENDWITH
  obj* r=i.stack[i.sp];
  i.stack.pop_back();
  i.sp--;
  if (r!=theTrue && r!=theFalse) throw domain_error("with: the predicate is not a bool");
  return r==theTrue;
}

// change moduli-locali: un modulo interno (module local) lo importano solo i moduli della sua cartella e la
// facciata, il modulo che ha il nome della cartella. pre = la cartella del modulo; quella di chi importa e'
// theSys.prefisso, perche' un import gira solo nel codice di modulo. Cartelle di radici diverse (change cartella-lib) si
// confrontano sul disco: quella del programma e lib/ hanno tutte e due il prefisso vuoto
__attribute__((noinline,cold)) static void controllaModuloLocale(const string& nome,const string& pcd,const string& pre,int rad,const contextObj* chi){
  if (chi==nullptr) return;
  if (rad==theSys.radice) {if (pre==theSys.prefisso || chi->getName()+"."==pre) return;}
  else if (ricerca::stessaCartella(ricerca::cartellaDi(pcd),theSys.currentDir)) return;
  throw domain_error("module "+nome+" is local to "+(pre.empty()?ricerca::cartellaDi(pcd):pre.substr(0,pre.size()-1)));
}

static void caricaTimer(moduleObj* time);
static bool theParamImportato=false;       // qualcuno ha importato param: unloadModules non lo azzera (change modulo-param)
moduleObj* sys::loadModule(string name, const contextObj* chi) {
  // un modulo nativo ha la precedenza su un file .pcd con lo stesso nome, anche se e' il programma
  // principale: il file non si cerca. Vale il nome scritto, da ogni cartella
  auto it = nativi.find(name);
  if (it != nativi.end()) return it->second;
  auto nat = moduliNativi().find(name);
  if (nat != moduliNativi().end()) {
    if (name=="param") theParamImportato=true;
    moduleObj* ctx = new nativeModuleObj(name);
    ctx->lock();
    GC::get().pause();                                    // i built-in nascono qui, prima di essere nel contesto
    for (auto& [nome,fabbrica] : nat->second)
      ctx->add(theStringIntern.add(nome), theNil, fabbrica());
    GC::get().resume();
    if (name=="time") caricaTimer(ctx);                     // change modulo-time: la classe Timer, scritta in cpl2
    nativi[name] = ctx;
    return ctx;
  }
  // gia' caricato dalla cartella di chi importa: niente ricerca
  string completo=prefisso+name, pcd;
  int rad=radice;
  if (modules.count(completo) && origini[completo].radice==radice) return caricaModulo(completo,origini[completo].pcd,ricerca::prefisso(completo),chi,rad);
  if (!cerca(name,completo,pcd,rad) && !radici.empty()) {
	// un messaggio solo con tutti i posti provati; senza altre cartelle resta quello di caricaModulo
	cerr << "cannot open p-code file: " << pcd << " (nor ";
	if (jitOpzione) cerr << jitSorgente(pcd).string() << ", ";
	for (size_t i=0;i<radici.size();i++) cerr << (i?", ":"") << ricerca::percorso(name,radici[i]);
	cerr << ")" << endl;
	return nullptr;
  }
  auto stesso=modules.find(completo);
  if (stesso!=modules.end() && !ricerca::stessoFile(origini[completo].pcd,pcd))
	throw domain_error("module "+completo+" is already loaded from "+origini[completo].pcd+", cannot load "+pcd);
  if (stesso==modules.end() && !radici.empty())            // lo stesso file raggiunto da un'altra radice ha un altro nome
	for (auto& [n,o]:origini) if (o.radice!=rad && ricerca::stessoFile(o.pcd,pcd)) {completo=n;rad=o.radice;pcd=o.pcd;break;}
  return caricaModulo(completo, pcd, ricerca::prefisso(completo), chi, rad);
}

// change cartella-lib: prima la cartella di chi importa, poi le radici. Se non c'e' resta il file della prima
bool sys::cerca(const string& nome,string& completo,string& pcd,int& rad) const {
  completo=prefisso+nome;
  rad=radice;
  pcd=modulePathFor(nome,currentDir);
  if (radici.empty()) return true;                         // un posto solo: se manca lo dice chi lo apre
  if (ricerca::presente(pcd)) return true;
  string altro;
  int r=ricerca::inRadici(nome,radici,altro);
  if (r==0) return false;
  completo=nome;
  rad=r;
  pcd=altro;
  return true;
}

// carica ed esegue il p-code di path come modulo di nome completo name, e lo mette in cache sotto quel
// nome. Lo usano gli import (dopo cache e moduli nativi, con il percorso derivato dal nome) e il
// programma principale (runModule), che passa il percorso scritto in command line cosi' com'e'.
// --jit: il compilatore da lanciare (accanto all'interprete, da argv[0]) e i percorsi gia'
// verificati. Ogni percorso si verifica una volta per processo: unloadModules (il ciclo della
// misura) non svuota l'insieme, quindi le iterazioni non rifanno ne' stat ne' compilazioni.
static std::filesystem::path theJitCompilatore;
static ankerl::unordered_dense::set<string> theJitVerificati;

// prepara il p-code di path con --jit (se non e' gia' stato verificato) e scrive il messaggio
// degli esiti che impediscono il caricamento; false = non caricare
static bool jitControlla(const string& path){
  if (!jitOpzione || !theJitVerificati.insert(path).second) return true;
  switch (jitPrepara(path,sistema::daIniziale(theJitCompilatore.string()),"#cpl2" PCODE_VERSIONE)) {
	case jitEsito::pronto:
	case jitEsito::compilato:
	  return true;
	case jitEsito::mancano:
	  cerr << "cannot open p-code file: " << path << " (nor " << jitSorgente(path).string() << ")" << endl;
	  return false;
	case jitEsito::senzaCompilatore:
	  cerr << "jit: compiler not found: " << theJitCompilatore.string() << endl;
	  return false;
	case jitEsito::compilazioneFallita:
	  cerr << "jit: compilation of " << jitSorgente(path).string() << " failed" << endl;
	  return false;
  }
  return false;
}

// change oggetti-cpp: dove sta ogni istruzione del corpo, contate senza le LINE (e le domande =?)
__attribute__((noinline,cold)) void pcodeNative::numeraCorpo(pcodeProgram& prg){
  int i=0;
  while (&prg.get(i)!=this) i++;
  pcs.clear();
  int g=i-1;
  while (g>0 && prg.get(g).getCode()==P_LINE) g--;
  generatore=g>0 && prg.get(g).getCode()==P_GENERATOR;
  for (i++;i<prg.size() && !(prg.get(i).getCode()==P_LABEL && prg.get(i).getIntValue()==label);i++)
	if (prg.get(i).getCode()!=P_LINE && prg.get(i).getCode()!=P_QUESTION && prg.get(i).getCode()!=P_CHECK) pcs.push_back(i);
}

// le func/proc native di un programma appena letto (change librerie-native): apre la libreria accanto al
// .pcd e collega ogni NATIVE alla sua funzione, se la firma e' quella. Una funzione che manca o non
// corrisponde usa il corpo cpl2 di riserva, con una nota; senza riserva e' un errore: false, e il modulo
// non si esegue. Se manca tutta la libreria e ogni funzione ha la riserva non si dice niente
static void nilNativo();
// come leggiAvvii in traduci.c: i corpi puri tradotti che arrivano a uno start max, anche attraverso altri. Quelli misti
// eseguono START con l'interprete
__attribute__((noinline,cold)) static void segnaAvvii(pcodeProgram& prg){
  struct corpo {pcodeNative* n;int da;};
  std::map<string,corpo> tutti;
  for (int i=0;i<prg.size();i++) if (prg.get(i).getCode()==P_NATIVE) {
	pcodeNative* n=const_cast<pcodeNative*>(static_cast<const pcodeNative*>(&prg.get(i)));
	if (n->label>=0 && !n->impronta.empty()) tutti[n->nome]={n,i};
  }
  for (bool cambia=true;cambia;) {
	cambia=false;
	for (auto& c:tutti) if (!c.second.n->avvia && !c.second.n->misto) for (int i=c.second.da;i<prg.size();i++) {
	  const int k=prg.get(i).getCode();
	  if (k==P_ENDFUNC || k==P_ENDPROC) break;
	  bool si=k==P_START;
	  if (k==P_LOAD || k==P_LOAD_MODULE) {
		auto f=tutti.find(theStringIntern.get(prg.get(i).getIntValue()));
		si=f!=tutti.end() && f->second.n->avvia;
	  }
	  if (si) {c.second.n->avvia=cambia=true;break;}
	}
  }
}
__attribute__((noinline,cold)) static bool collegaNative(pcodeProgram& prg, const string& path){
  vector<pcodeNative*> native;
  for (int i=0;i<prg.size();i++)
	if (prg.get(i).getCode()==P_NATIVE) native.push_back(const_cast<pcodeNative*>(static_cast<const pcodeNative*>(&prg.get(i))));
  if (native.empty()) return true;
  nilNativo();
  bool ok=true;
  if (noNativeOpzione) {
	for (pcodeNative* n : native)
	  if (n->label<0) {cerr << path << ": native '" << n->nome << "' has no cpl2 body" << endl;ok=false;}
	return ok;
  }
  static ankerl::unordered_dense::set<string> dette;      // con -b un modulo si ricarica: ogni nota una volta
  auto nota=[](const string& m){if (dette.insert(m).second) cerr << m << endl;};
  bool tutteRiserva=true;
  for (pcodeNative* n : native) if (n->label<0) tutteRiserva=false;
  std::filesystem::path file=libreriaPercorso(path);
  const libreriaNativa& l=libreriaDi(file);
  if (l.tabella==nullptr) {
	if (tutteRiserva) {
	  if (!l.manca) nota(path+": note: native library "+file.string()+" not used: "+l.errore);
	  return true;
	}
	if (l.manca) cerr << "native library not found: " << file.string() << endl;
	else cerr << "native library " << file.string() << ": " << l.errore << endl;
	return false;
  }
  for (pcodeNative* n : native) {
	const cpl2_function* f=nullptr;
	for (int i=0;i<l.tabella->count && f==nullptr;i++)
	  if (n->nome==l.tabella->functions[i].name) f=&l.tabella->functions[i];
	if (f!=nullptr && n->firma+n->impronta==f->signature) {
	  n->funzione=f;
	  if (n->impronta.empty()) n->aMano=l.tabella;
	  if (n->misto) n->numeraCorpo(prg);
	  continue;
	}
	string sua=f==nullptr?"":f->signature;
	size_t h=sua.find(" #");
	if (h!=string::npos) sua.resize(h);
	// il corpo cpl2 non e' quello da cui viene il C++ (change traduzione-cpp)
	if (f!=nullptr && sua==n->firma && n->label>=0) {
	  nota(path+": note: native '"+n->nome+"': the cpl2 body has changed: the cpl2 body is used");
	  continue;
	}
	string m="native '"+n->nome+"': "+(f==nullptr?"not found in the library "+file.string()
	                                             :"the library has "+sua+", expected "+n->firma);
	if (n->label>=0) nota(path+": note: "+m+": the cpl2 body is used");
	else {cerr << path << ": " << m << endl;ok=false;}
  }
  segnaAvvii(prg);
  return ok;
}

// esegue un programma nel contesto di un modulo: il caricamento di un modulo e i pezzi della
// sessione interattiva. Una sola chiamata a interp::run() per entrambi: un punto di chiamata in
// piu' fa smettere gcc di inlinare run() in procObj::call (+1% Ir su fib(22), misurato)
__attribute__((noinline)) static void eseguiProgramma(contextObj* ctx, pcodeProgram* prg, int inizio=0, classObj* classe=nullptr, bool dichiarazione=false){
  interp intp(ctx, prg);
  if (classe) intp.preparaIstanza(classe,inizio);         // corpo di una classe istanziata (change classi-generiche)
  if (dichiarazione) intp.preparaDichiarazione(inizio);   // firma di una func generica istanziata (change funzioni-generiche)
  intp.run();
  assert(intp.sp == -1);
}


moduleObj* sys::caricaModulo(const string& name, const string& modPath, const string& pre, const contextObj* chi, int rad) {
  // un modulo gia' in cache si tiene: niente lettura, niente --jit, niente nuova esecuzione.
  // Sovrascriverlo lascerebbe il vecchio bloccato e irraggiungibile (era il caso di -t)
  auto gia = modules.find(name);
  if (gia != modules.end()) {
    if (gia->second->interno()) controllaModuloLocale(name,modPath,pre,rad,chi);
    return gia->second;
  }
  if (theSecondario) throw domain_error("module "+name+" is not loaded: only the main thread can load a module");
  if (!jitControlla(modPath)) return nullptr;            // --jit: ricompila se serve, o non carica
  pcodeProgram* prg = new pcodeProgram();
  int loaded = prg->loadPcd(modPath);
  if (loaded && prg->locale) {                            // prima di eseguirlo e di metterlo in cache
    try {controllaModuloLocale(name,modPath,pre,rad,chi);}
    catch (...) {delete prg;throw;}
  }
  if (!loaded || !collegaNative(*prg,modPath)) {
    delete prg;
    return nullptr;
  }
  prg->nome = name;                                       // per i messaggi d'errore: il nome del modulo
  moduleObj* ctx = new moduleObj(name,prg);
  prg->modulo = ctx;                                      // thismodule
  ctx->lock();
  modules[name] = ctx;
  origini[name] = {rad,modPath};
  guardiaCartella g(dirOfPath(modPath), pre, rad);
  eseguiProgramma(ctx, prg);
  return ctx;
}

static int32_t theEpocaSiti=1;                           // change oggetti-cpp: vedi oggetti.cpp
static void svuotaPredefiniti();
void sys::unloadModules(){
  svuotaPredefiniti();
  theEpocaSiti++;
  release();
}

int sys::execModule(string name){
  obj* ctx=loadModule(name);
  return ctx!=nullptr?1:0;
}
	
// decide da dove arriva il valore di ogni parametro (nomi[j] = nome internato del parametro j):
// fonte[j] = valore passato, nullptr = assente. Regole comuni a proc/func/metodi e built-in: un
// valore senza nome va al primo parametro libero da sinistra, un nome al parametro con quel nome.
// Valori posizionali in eccesso: "too many parameters calling <chiamato>", per proc/func/metodi
// come per i built-in (il messaggio si costruisce solo quando si lancia).
// Parametri variadici (solo proc/func/metodi, i built-in passano -1): con posVA>=0 i posizionali
// oltre i regolari vanno in *extra, con posVD>=0 i nomi non dichiarati in *extraNomi; il nome di
// un variadico non si puo' passare.
static vector<obj*> abbinaArgomenti(interp& i,int sp,int n,const vector<int>& nomi,
                                    const string& chiamato,
                                    int posVA=-1,int posVD=-1,vector<obj*>* extra=nullptr,
                                    vector<pair<int,obj*>>* extraNomi=nullptr,
                                    const vector<char>* perRif=nullptr){
  int pnp=(int)nomi.size();
  int limite=posVA>=0?posVA:(posVD>=0?posVD:pnp);    // i parametri riempiti per posizione
  auto errore=[&chiamato](const string& msg){
	string err=msg+" calling "+chiamato;
	throw domain_error(err);
  };
  vector<obj*> fonte(pnp,nullptr);
  int k=0;                                                 // prossimo parametro per posizione
  for(int e=0;e<n;e++){
	obj* o=i.stack[sp+e];
	int j=-1;
	if (nomeParmObj* m=dynamic_cast<nomeParmObj*>(o)) {
	  for(int t=0;t<pnp;t++) if (nomi[t]==m->nome) {j=t;break;}
	  if (j>=0 && (j==posVA || j==posVD)) errore("parameter '"+theStringIntern.get(m->nome)+"' is variadic");
	  o=i.stack[sp+(++e)];                                 // il valore segue il nome
	  if (j<0) {
		if (posVD<0) errore("parameter '"+theStringIntern.get(m->nome)+"' not found");
		for(auto& [nn,vv]:*extraNomi)
		  if (nn==m->nome) errore("parameter '"+theStringIntern.get(m->nome)+"' passed twice");
		if (dynamic_cast<refObj*>(o)!=nullptr) errore("parameter '"+theStringIntern.get(nomi[posVD])+"' is not by reference");
		extraNomi->push_back({m->nome,o});
		continue;
	  }
	} else {
	  if (k>=limite) {
		if (posVA<0) throw domain_error("too many parameters calling "+chiamato);
		if (dynamic_cast<refObj*>(o)!=nullptr) errore("parameter '"+theStringIntern.get(nomi[posVA])+"' is not by reference");
		extra->push_back(o);
		continue;
	  }
	  j=k++;
	}
	// una referenza solo a un parametro per referenza (perRif vuoto: nessuno, come quasi tutti i built-in);
	// il contrario (valore senza @) lo controlla legaPassato
	if (dynamic_cast<refObj*>(o)!=nullptr && (perRif==nullptr || j>=(int)perRif->size() || !(*perRif)[j]))
	  errore("parameter '"+theStringIntern.get(nomi[j])+"' is not by reference");
	if (fonte[j]!=nullptr) errore("parameter '"+theStringIntern.get(nomi[j])+"' passed twice");
	fonte[j]=o;
  }
  return fonte;
}

// --- i built-in: funzioni e procedure scritte in C++

// il modulo dei built-in definiti qui: "builtin" (sempre visibili) a livello di file; dentro
// NATIVE_MODULE(nome) lo ridichiara il namespace, e i built-in vanno nel registro di quel modulo
static const char* const bi_modulo="builtin";
static const bool bi_metodi=false;
// change funzioni-pure: i built-in sono puri, tranne quelli dei namespace che ridichiarano bi_puro
// (i moduli nativi time e file, i metodi di File, typecheck)
static const bool bi_puro=true;
// il modulo file (change modulo-file): il tipo e i valori, definiti dopo il modulo time
class threadType;
class threadObj;                      // change thread-a-turno
extern lockgc_ptr<threadType> theThreadType;
class fileObj;
class fileType;
extern lockgc_ptr<fileType> theFileType;
class socketObj;                      // il modulo socket (change modulo-socket)
class socketType;
extern lockgc_ptr<socketType> theSocketType;
class zipObj;                         // il modulo zip (change modulo-zip)
class zipType;
extern lockgc_ptr<zipType> theZipType;
class pipeObj;                        // file.Pipe (change modulo-os)
class pipeType;
extern lockgc_ptr<pipeType> thePipeType;
obj* tipoPipe();
class serverIpc;                      // il modulo ipc (change modulo-ipc)
class proxyIpc;
extern lockgc_ptr<obj> theServerIpcType,theProxyIpcType;

// i moduli nativi (oggi time, file, socket, ipc, zip e os) hanno effetti esterni o leggono stato: non puri
#define NATIVE_MODULE(_m_) namespace nativo_##_m_ { static const char* const bi_modulo=#_m_; static const bool bi_puro=false;
// un modulo nativo senza effetti (change modulo-math: math): le sue funzioni sono pure
#define NATIVE_MODULE_PURO(_m_) namespace nativo_##_m_ { static const char* const bi_modulo=#_m_; static const bool bi_puro=true;
#define END_NATIVE_MODULE }

// i metodi di un tipo: NATIVE_METHODS(str) ... END_NATIVE_METHODS. Il namespace ridichiara
// bi_modulo (il nome del tipo, per la stampa e il registro), bi_metodi (END_BUILTIN registra in
// metodiNativi) e bi_self, che nel corpo da' il ricevente col suo tipo C++: per ogni tipo con
// metodi serve una BI_SELF_<tipo>, come BI_VAL_* per i parametri
#define BI_SELF_str(_o_) static_cast<const strObj*>(_o_)->value
#define BI_SELF_array(_o_) interoOgg(static_cast<arrayObj*>(_o_))
#define BI_SELF_dict(_o_)  interoOgg(static_cast<dictObj*>(_o_))
#define BI_SELF_tuple(_o_) interoOgg(static_cast<tupleObj*>(_o_))
#define BI_SELF_date(_o_)  static_cast<const dateObj*>(_o_)
#define BI_SELF_datetime(_o_)  static_cast<const datetimeObj*>(_o_)
#define BI_SELF_clocktime(_o_) static_cast<const clocktimeObj*>(_o_)
#define BI_SELF_File(_o_) mio(static_cast<fileObj*>(_o_))
#define BI_SELF_MemFile(_o_) mio(static_cast<fileObj*>(_o_))
#define BI_SELF_Socket(_o_) mio(static_cast<socketObj*>(_o_))
#define BI_SELF_Zip(_o_) mio(static_cast<zipObj*>(_o_))
#define BI_SELF_Pipe(_o_) mio(static_cast<pipeObj*>(_o_))
#define BI_SELF_Server(_o_) static_cast<serverIpc*>(_o_)
#define BI_SELF_error(_o_) static_cast<erroreObj*>(_o_)
#define BI_SELF_generator(_o_) mio(static_cast<generatorObj*>(_o_))
#define BI_SELF_thread(_o_) static_cast<threadObj*>(_o_)
#define BI_SELF_channel(_o_) static_cast<channelObj*>(_o_)
#define NATIVE_METHODS(_t_) namespace metodi_##_t_ { \
  static const char* const bi_modulo=#_t_; \
  static const bool bi_metodi=true; \
  inline decltype(auto) bi_self(obj* o){return (BI_SELF_##_t_(o));}
#define END_NATIVE_METHODS }
// fuori da NATIVE_METHODS non c'e' ricevente: self e' un segnaposto mai usato
inline int bi_self(obj*){return 0;}

// END_BUILTIN: un built-in di builtin entra subito in theBuiltIn, uno di un modulo nativo nel
// registro, come fabbrica chiamata al primo import
inline int registraBuiltin(const char* modulo,bool metodo,const char* nome,fabbricaBuiltin f){
  if (metodo) {
	metodiNativi()[modulo].fabbriche.push_back({nome,f});
	return 1;
  }
  if (strcmp(modulo,"builtin")==0) return theBuiltIn->adx(theStringIntern.add(nome),theNil,f());
  moduliNativi()[modulo].push_back({nome,f});
  return 1;
}

// un parametro di un built-in, come lo dichiara la firma: nome, tipo cpl2 (anche not) e default
// (nullptr = nessun default: assente vale nil, come nelle func pcode)
struct parmBuiltin {
  const char* nome;
  obj* tipo;
  obj* def;
  bool rif=false;                              // T@ (change intestazione-file)
  bool va=false;                               // T nome ... (change numeri-dal-testo): solo l'ultimo
};
// il "default" di P_REF_*: dice solo che il parametro e' per riferimento
struct rifBuiltin {};
inline obj* defaultBuiltin(rifBuiltin){return nullptr;}
template<class T> constexpr bool eRifBuiltin(const T&){return false;}
constexpr bool eRifBuiltin(const rifBuiltin&){return true;}
// lo stesso per P_ANY_VA: il parametro raccoglie i posizionali in piu'
struct variadicoBuiltin {};
inline obj* defaultBuiltin(variadicoBuiltin){return nullptr;}
template<class T> constexpr bool eVariadicoBuiltin(const T&){return false;}
constexpr bool eVariadicoBuiltin(const variadicoBuiltin&){return true;}

// i default della firma: un valore C++ diventa l'oggetto cpl2 corrispondente
inline obj* defaultBuiltin(std::nullptr_t){return nullptr;}
inline obj* defaultBuiltin(int v){return nuovoInt(v);}
inline obj* defaultBuiltin(bool v){return v?theTrue.get():theFalse.get();}
inline obj* defaultBuiltin(const char* v){return new strObj(v);}
inline obj* defaultBuiltin(double v){return new floatObj(v);}
// i tipi di os.Exec (change modulo-os)
inline obj* tipoComando(){
  orType* t=new orType();
  t->addAltType(theStrType.get());
  t->addAltType(new arrayType(theStrType.get()));
  return t;
}
obj* tipoCanale();
// il tipo int|float (change modulo-math): un oggetto nuovo per ogni firma che lo usa
inline obj* tipoNumero(){
  orType* t=new orType();
  t->addAltType(theIntType.get());
  t->addAltType(theFloatType.get());
  return t;
}

// la parte comune dei built-in: il nome, la firma (tipo di ritorno, nullptr per una proc, e i
// parametri) e la stampa che la mostra come fa una func pcode
class cppFunc : public obj {
public:
  int numParametri() const {return (int)nomi.size();}     // per riconoscere gli accessori get_X
protected:
  string name;
  string modulo;                               // il modulo che lo espone: per la stampa
  obj* ritorno=nullptr;
  vector<int> nomi;                            // i nomi dei parametri, internati
  vector<obj*> tipi;                           // il tipo dichiarato del parametro j
  vector<obj*> defs;                           // il default del parametro j, nullptr = nessuno
  vector<char> rif;                            // rif[j]: per riferimento; vuoto se nessuno lo e'
  int posVA=-1;                                // la posizione del variadico, -1 se non c'e'
  firmaType* tipoFirma=nullptr;                // la firma come tipo (tipoDi), come per le func pcode
  bool pura=true;                              // change funzioni-pure: da bi_puro alla registrazione
  // chiamata dal costruttore del built-in: gli oggetti della firma si creano a GC fermo, perche'
  // il built-in non e' ancora raggiungibile da theBuiltIn
  void firma(obj* r,initializer_list<parmBuiltin> l){
	ritorno=r;
	tipoFirma=new firmaType(r!=nullptr,r);
	tipoFirma->nascondiNomi();
	for (auto& p:l) {
	  nomi.push_back(theStringIntern.add(p.nome));
	  tipi.push_back(p.tipo);
	  defs.push_back(p.def);
	  tipoFirma->aggiungi(nomi.back(),p.tipo,p.def!=nullptr,p.va?'.':0,p.rif);
	  if (p.va) posVA=(int)nomi.size()-1;
	  if (p.rif) {rif.resize(l.size(),0);rif[nomi.size()-1]=1;}
	}
  }
public:
  virtual const obj* tipoDi() const override {return tipoFirma;}
  virtual bool chiamataPura() const override {return pura;}
  virtual string nomeChiamata() const override {return name;}
  virtual void trace(Tracer& t) override {
	if (tipoFirma!=nullptr) t(tipoFirma);
	t(ritorno);
	for (obj* o:tipi) t(o);
	for (obj* o:defs) t(o);
  }
  virtual string print() const override {
	string s=ritorno?"<func "+stampaTipo(ritorno)+" ":"<proc ";
	s+=modulo+"."+name+"(";
	for (size_t j=0;j<nomi.size();j++) {
	  if (j) s+=", ";
	  s+=stampaTipo(tipi[j])+(!rif.empty() && rif[j]?"@ ":" ")+theStringIntern.get(nomi[j]);
	  if ((int)j==posVA) s+=" ...";
	  if (defs[j]) {
		const strObj* so=dynamic_cast<const strObj*>(defs[j]);
		s+=":="+(so?"\""+so->value+"\"":defs[j]->print());  // il default come letterale cpl2
	  }
	}
	return s+") -- built-in>";
  }
  // la chiamata di un metodo: come call/callPerNome, con il ricevente che il corpo vede come self
  virtual void chiamaSu(obj* self,int cnt,interp& i,bool perNome)=0;
};

// un metodo built-in letto da un valore: il metodo e il suo ricevente. Si chiama come un
// built-in (posizionale o per nome) e si stampa come il metodo
class metodoLegato : public obj {
  obj* ricevente;
  cppFunc* metodo;
public:
  metodoLegato(obj* r,cppFunc* m):ricevente{r},metodo{m}{}
  virtual genereCessione cessione() const override {return ricevente->cessione()==COMUNE?COMUNE:RIFIUTATO;}
  virtual void trace(Tracer& t) override {t(ricevente);t(metodo);}
  virtual const obj* tipoDi() const override {return metodo->tipoDi();}   // la firma del metodo, senza il ricevente
  virtual void call(int cnt,interp& i) override {metodo->chiamaSu(ricevente,cnt,i,false);}
  virtual void callPerNome(int cnt,interp& i) override {metodo->chiamaSu(ricevente,cnt,i,true);}
  virtual string print() const override {return metodo->print();}
  virtual bool chiamataPura() const override {return metodo->chiamataPura();}
  virtual string nomeChiamata() const override {return metodo->nomeChiamata();}
  void cambia(cppFunc* m){metodo=m;}                       // pcodeLoadXWrite003, su un metodo appena legato
};

// il metodo nome (internato) del tipo, nullptr se non c'e'. Alla prima ricerca di un tipo i
// metodi si creano dalle fabbriche, a GC fermo, e si bloccano
inline cppFunc* cercaMetodo(tabellaMetodi& t,int nome){
  if (!__atomic_load_n(&t.pronta,__ATOMIC_ACQUIRE)) {
	insieme::esclusivo e;
	if (t.pronta) return cercaMetodo(t,nome);
	GC::get().pause();
	for (auto& [n,fabbrica] : t.fabbriche) {
	  cppFunc* f=static_cast<cppFunc*>(fabbrica());
	  f->lock();
	  t.metodi[theStringIntern.add(n)]=f;
	  if (n.size()>4 && n.compare(0,4,"get_")==0 && f->numParametri()==0)
		t.accessori[theStringIntern.add(n.substr(4))]=f;   // v.X vale get_X()
	}
	GC::get().resume();
	__atomic_store_n(&t.pronta,true,__ATOMIC_RELEASE);
  }
  auto it=t.metodi.find(nome);
  return it==t.metodi.end()?nullptr:it->second;
}

// a fine processo: i metodi creati si sbloccano, il registro torna come all'avvio
inline void rilasciaMetodiNativi(){
  for (auto& [tipo,t] : metodiNativi()) {
	for (auto& [n,f] : t.metodi) f->unlock();
	t.metodi.clear();
	t.accessori.clear();
	t.pronta=false;
  }
}

// v.X per un accessore built-in: get_X eseguito subito sul ricevente, sulla pila dell'interprete in
// esecuzione come instanceObj::slice (il ricevente resta sotto, nella pila di LOADX, e il GC lo vede).
// Fuori linea: la lettura di un metodo non lo attraversa
static __attribute__((noinline)) obj* eseguiAccessore(obj* ricevente,cppFunc* f){
  interp& in=*interpCorrente;
  in.stack.push_back(ricevente);in.sp++;                  // al posto del chiamato: chiamaSu lo sostituisce col risultato
  f->chiamaSu(ricevente,0,in,false);
  obj* r=in.stack[in.sp];
  in.stack.pop_back();in.sp--;
  return r;
}

// v.Nome su un valore con metodi built-in: il metodo legato, oppure l'accessore get_Nome eseguito,
// oppure l'errore. Lo stesso per tutti i tipi con NATIVE_METHODS
static obj* caricaNativo(tabellaMetodi& t,const char* tipo,obj* self,int intern){
  cppFunc* f=cercaMetodo(t,intern);
  if (f!=nullptr) return new metodoLegato(self,f);
  auto it=t.accessori.find(intern);                       // cercaMetodo ha gia' reso pronta la tabella
  if (it!=t.accessori.end()) return eseguiAccessore(self,it->second);
  throw domain_error(string(tipo)+": method '"+theStringIntern.get(intern)+"' not found");
}

// v.Nome := x: un accessore built-in e' in sola lettura, un metodo non si assegna
[[noreturn]] static void assegnaNativo(tabellaMetodi& t,const char* tipo,int intern){
  cercaMetodo(t,intern);                                   // rende pronta la tabella
  if (t.accessori.count(intern)) throw domain_error(string(tipo)+": "+theStringIntern.get(intern)+" is read-only");
  throw domain_error(string(tipo)+": methods cannot be assigned");
}

// i metodi di str: la tabella si cerca una volta (il registro non cambia dopo l'avvio)
obj* strObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["str"];
  return caricaNativo(t,"str",this,intern);
}
void strObj::store(int intern,obj*){
  assegnaNativo(metodiNativi()["str"],"str",intern);
}

// i metodi di array, come per str
obj* arrayObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["array"];
  return caricaNativo(t,"array",this,intern);
}
void arrayObj::store(int intern,obj*){
  assegnaNativo(metodiNativi()["array"],"array",intern);
}

// i metodi di dict e di tuple, come per array
obj* dictObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["dict"];
  return caricaNativo(t,"dict",this,intern);
}
void dictObj::store(int intern,obj*){
  assegnaNativo(metodiNativi()["dict"],"dict",intern);
}
obj* tupleObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["tuple"];
  return caricaNativo(t,"tuple",this,intern);
}
void tupleObj::store(int intern,obj*){
  assegnaNativo(metodiNativi()["tuple"],"tuple",intern);
}
obj* dateObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["date"];
  return caricaNativo(t,"date",this,intern);
}
obj* erroreObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["error"];
  return caricaNativo(t,"error",this,intern);
}
void dateObj::store(int intern,obj*){
  assegnaNativo(metodiNativi()["date"],"date",intern);
}
obj* datetimeObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["datetime"];
  return caricaNativo(t,"datetime",this,intern);
}
void datetimeObj::store(int intern,obj*){
  assegnaNativo(metodiNativi()["datetime"],"datetime",intern);
}
obj* clocktimeObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["clocktime"];
  return caricaNativo(t,"clocktime",this,intern);
}
void clocktimeObj::store(int intern,obj*){
  assegnaNativo(metodiNativi()["clocktime"],"clocktime",intern);
}

// il protocollo di chiamata di un built-in: abbina gli argomenti (posizionali o per nome) ai
// parametri della firma, mette default o nil al posto degli assenti, controlla il tipo (sempre,
// anche senza --typecheck: il corpo C++ ha bisogno del tipo giusto) e mette il risultato al
// posto del built-in sullo stack
// un valore passato a un parametro per riferimento: le regole e i messaggi di procParm::legaPassato
__attribute__((noinline,cold)) void controllaRif(const string& nome,int parm,obj* tp,obj* v);
// scrive nella variabile passata; niente se il parametro non e' stato passato
void scriviRif(refObj* r,obj* v);
class builtinArgs {
  interp& i;
  int base;                                    // indice del built-in sullo stack
  vector<obj*> val;                            // val[j] = valore del parametro j, gia' controllato
  obj* self;                                   // il ricevente di un metodo, nullptr per un built-in
  vector<lockgc_ptr<obj>> promossi;            // gli int diventati float: sulla pila c'e' ancora l'int, il GC non li vede
public:
  builtinArgs(interp& in,int cnt,bool perNome,const string& nome,const vector<int>& nomi,
              const vector<obj*>& tipi,const vector<obj*>& defs,const vector<char>& rif,int posVA,obj* ricevente=nullptr):
    i(in),base{in.sp-cnt},self{ricevente}{
    int pnp=(int)nomi.size();
    arrayObj* altri=nullptr;                         // gli argomenti del variadico: sono ancora sulla pila, l'array no
    if (posVA>=0) {altri=new arrayObj();promossi.push_back(lockgc_ptr<obj>(altri));}
    if (posVA>=0) {
      vector<obj*> extra;
      val=abbinaArgomenti(i,base+1,cnt,nomi,nome,posVA,-1,&extra,nullptr,&rif);
      for (obj* o:extra) altri->append(o);
    } else if (perNome) {
      val=abbinaArgomenti(i,base+1,cnt,nomi,nome,-1,-1,nullptr,nullptr,&rif);
    } else {
      if (cnt>pnp) throw domain_error("too many parameters calling "+nome);
      val.assign(pnp,nullptr);
      for(int j=0;j<cnt;j++) val[j]=i.stack[base+1+j];
    }
    for(int j=0;j<pnp;j++) {
	  if (j==posVA) {val[j]=altri;continue;}
	  if (!rif.empty() && rif[j]) {                      // resta il refObj, nullptr se non passato
		if (val[j]!=nullptr) controllaRif(nome,nomi[j],tipi[j],val[j]);
		continue;
	  }
	  obj* v=val[j]!=nullptr?val[j]:(defs[j]!=nullptr?defs[j]:theNil.get());
	  obj* prima=v;
	  v=adattaTipo(tipi[j],v);
	  if (v!=prima) promossi.push_back(lockgc_ptr<obj>(v));
	  if (!tipoCompatibile(tipi[j],v,interpCorrente))   // il messaggio di checkTipoLento, col built-in davanti
		throw domain_error(nome+": "+theStringIntern.get(nomi[j])+": value "+v->print()+
		                   " is not compatible with type "+stampaTipo(tipi[j]));
	  val[j]=v;
	}
  }
  obj* valore(int j) const {return val[j];}
  obj* ricevente() const {return self;}
  // il risultato sostituisce il built-in e gli argomenti: resta un solo valore
  void ritorna(obj* r){
	i.stack.resize(base+1);
	i.stack[base]=r;
	i.sp=base;
  }
};

// lettura del valore di un parametro gia' controllato: i tipi not danno il valore C++, gli altri
// un optional vuoto quando il parametro vale nil
inline optional<int64_t> biOptInt(obj* o){
  if (o==(obj*)theNil) return nullopt;
  return static_cast<intObj*>(o)->value;
}
inline optional<double> biOptFloat(obj* o){
  if (o==(obj*)theNil) return nullopt;
  return static_cast<floatObj*>(o)->value;
}
inline optional<string> biOptStr(obj* o){
  if (o==(obj*)theNil) return nullopt;
  return static_cast<strObj*>(o)->value;
}
inline optional<bool> biOptBool(obj* o){
  if (o==(obj*)theNil) return nullopt;
  return static_cast<boolObj*>(o)->value;
}

// La firma di un built-in si scrive una volta, nella macro che lo definisce:
//
//   BUILTIN_FUNC(int, At, (P_NOTSTR(find), P_NOTSTR(source), P_NOTINT_DEF(occurrence, 1)))
//     RETURN_INT(...find...source...occurrence...);
//   END_BUILTIN(At)
//
// Ogni P_* diventa una terna (nome, tipo, default); la lista viene percorsa due volte: una per la
// tabella della firma (parmBuiltin{"find", <tipo>, <default>}, ...), una per le variabili del
// corpo (const string& find=...; ...). Un parametro senza not accetta nil: nel corpo e' un
// optional, vuoto quando vale nil. Al massimo 8 parametri.
#define P_INT(_n_)            (_n_, bi_int,     nullptr)
#define P_STR(_n_)            (_n_, bi_str,     nullptr)
#define P_BOOL(_n_)           (_n_, bi_bool,    nullptr)
#define P_NOTINT(_n_)         (_n_, bi_notint,  nullptr)
#define P_NOTSTR(_n_)         (_n_, bi_notstr,  nullptr)
#define P_NOTBOOL(_n_)        (_n_, bi_notbool, nullptr)
#define P_INT_DEF(_n_,_d_)     (_n_, bi_int,     _d_)
#define P_STR_DEF(_n_,_d_)     (_n_, bi_str,     _d_)
#define P_BOOL_DEF(_n_,_d_)    (_n_, bi_bool,    _d_)
#define P_NOTINT_DEF(_n_,_d_)  (_n_, bi_notint,  _d_)
#define P_NOTSTR_DEF(_n_,_d_)  (_n_, bi_notstr,  _d_)
#define P_NOTBOOL_DEF(_n_,_d_) (_n_, bi_notbool, _d_)
// per riferimento (change intestazione-file): nel corpo un refObj*, nullptr se non passato; si scrive con scriviRif
#define P_REF_INT(_n_)        (_n_, bi_refint,  rifBuiltin{})
#define P_REF_STR(_n_)        (_n_, bi_refstr,  rifBuiltin{})
#define P_NOTARRAY_THREAD(_n_) (_n_, bi_threads, nullptr) // array[thread]! (change thread-a-turno)
#define P_ARRAY_STR(_n_)      (_n_, bi_arraystr, nullptr)  // array[str], accetta nil: nel corpo un arrayObj* o nullptr (change modulo-zip)
// change modulo-os: (str|array[str])!, il comando di os.Exec; Pipe|File, che accetta nil. Nel corpo l'obj*
#define P_COMANDO(_n_)        (_n_, bi_comando, nullptr)
#define P_CANALE(_n_)         (_n_, bi_canale,  nullptr)
#define P_ANY(_n_)            (_n_, bi_any,     nullptr)   // any: qualunque valore, anche nil
#define P_ANY_VA(_n_)         (_n_, bi_vaany,   variadicoBuiltin{})   // any nome ...: nel corpo un arrayObj* (change numeri-dal-testo)
#define P_FLOAT(_n_)          (_n_, bi_float,   nullptr)   // accetta nil: nel corpo un optional
#define P_NOTANY(_n_)         (_n_, bi_notany,  nullptr)   // not any: qualunque valore tranne nil
#define P_NOTDATE(_n_)        (_n_, bi_notdate, nullptr)
#define P_NOTDATETIME(_n_)    (_n_, bi_notdatetime, nullptr)
#define P_NOTCLOCKTIME(_n_)   (_n_, bi_notclocktime, nullptr)
#define P_CLOCKTIME(_n_)      (_n_, bi_clocktime, nullptr)    // accetta nil: nel corpo nullptr
// change modulo-math: float! (un int si promuove: nel corpo un double) e (int|float)! (nel corpo
// l'obj*, int o float)
#define P_NOTFLOAT(_n_)       (_n_, bi_notfloat, nullptr)
#define P_NOTFLOAT_DEF(_n_,_d_) (_n_, bi_notfloat, _d_)
#define P_NOTNUM(_n_)         (_n_, bi_notnum, nullptr)

// per ogni genere di parametro: il tipo cpl2, il tipo C++ nel corpo, la lettura del valore
#define BI_TIPO_bi_int      theIntType.get()
#define BI_TIPO_bi_str      theStrType.get()
#define BI_TIPO_bi_bool     theBoolType.get()
#define BI_TIPO_bi_refint   theIntType.get()
#define BI_TIPO_bi_refstr   theStrType.get()
#define BI_CTIPO_bi_refint  refObj*
#define BI_CTIPO_bi_refstr  refObj*
#define BI_VAL_bi_refint(_o_) static_cast<refObj*>(_o_)
#define BI_VAL_bi_refstr(_o_) static_cast<refObj*>(_o_)
#define BI_TIPO_bi_notint   new notType(theIntType.get())
#define BI_TIPO_bi_notstr   new notType(theStrType.get())
#define BI_TIPO_bi_notbool  new notType(theBoolType.get())
#define BI_TIPO_bi_arraystr new arrayType(theStrType.get())
#define BI_CTIPO_bi_arraystr arrayObj*
#define BI_VAL_bi_arraystr(_o_) ((_o_)==(obj*)theNil?nullptr:interoOgg(static_cast<arrayObj*>(_o_)))
#define BI_TIPO_bi_threads  new notType(new arrayType(theThreadType.get()))
#define BI_CTIPO_bi_threads arrayObj*
#define BI_VAL_bi_threads(_o_) static_cast<arrayObj*>(_o_)
#define BI_TIPO_bi_comando  new notType(tipoComando())
#define BI_CTIPO_bi_comando obj*
#define BI_VAL_bi_comando(_o_) (_o_)
#define BI_TIPO_bi_canale   tipoCanale()
#define BI_CTIPO_bi_canale  obj*
#define BI_VAL_bi_canale(_o_) (_o_)
#define BI_TIPO_bi_any      theNil.get()
#define BI_TIPO_bi_vaany    theNil.get()
#define BI_CTIPO_bi_vaany   arrayObj*
#define BI_VAL_bi_vaany(_o_) static_cast<arrayObj*>(_o_)
#define BI_TIPO_bi_float    theFloatType.get()
#define BI_CTIPO_bi_float   optional<double>
#define BI_VAL_bi_float(_o_) biOptFloat(_o_)
#define BI_TIPO_bi_notany   new notType(theNil.get())
#define BI_TIPO_bi_notdate  new notType(theDateType.get())
#define BI_TIPO_bi_notdatetime  new notType(theDateTimeType.get())
#define BI_TIPO_bi_notclocktime new notType(theClockTimeType.get())
#define BI_TIPO_bi_clocktime    theClockTimeType.get()
#define BI_TIPO_bi_notfloat new notType(theFloatType.get())
#define BI_TIPO_bi_notnum   new notType(tipoNumero())
#define BI_CTIPO_bi_notfloat double
#define BI_CTIPO_bi_notnum  const obj*
#define BI_VAL_bi_notfloat(_o_) static_cast<floatObj*>(_o_)->value
#define BI_VAL_bi_notnum(_o_)   static_cast<const obj*>(_o_)
#define BI_CTIPO_bi_int     optional<int64_t>
#define BI_CTIPO_bi_str     optional<string>
#define BI_CTIPO_bi_bool    optional<bool>
#define BI_CTIPO_bi_notint  int64_t
#define BI_CTIPO_bi_notstr  const string&
#define BI_CTIPO_bi_notbool bool
#define BI_CTIPO_bi_any     obj*
#define BI_CTIPO_bi_notany  obj*
#define BI_CTIPO_bi_notdate const dateObj*
#define BI_CTIPO_bi_notdatetime  const datetimeObj*
#define BI_CTIPO_bi_notclocktime const clocktimeObj*
#define BI_CTIPO_bi_clocktime    const clocktimeObj*
#define BI_VAL_bi_int(_o_)     biOptInt(_o_)
#define BI_VAL_bi_str(_o_)     biOptStr(_o_)
#define BI_VAL_bi_bool(_o_)    biOptBool(_o_)
#define BI_VAL_bi_notint(_o_)  static_cast<intObj*>(_o_)->value
#define BI_VAL_bi_notstr(_o_)  static_cast<strObj*>(_o_)->value
#define BI_VAL_bi_notbool(_o_) static_cast<boolObj*>(_o_)->value
#define BI_VAL_bi_any(_o_)     (_o_)
#define BI_VAL_bi_notany(_o_)  (_o_)
#define BI_VAL_bi_notdate(_o_) static_cast<const dateObj*>(_o_)
#define BI_VAL_bi_notdatetime(_o_)  static_cast<const datetimeObj*>(_o_)
#define BI_VAL_bi_notclocktime(_o_) static_cast<const clocktimeObj*>(_o_)
#define BI_VAL_bi_clocktime(_o_)    ((_o_)==(obj*)theNil?nullptr:static_cast<const clocktimeObj*>(_o_))
// il tipo di ritorno di BUILTIN_FUNC
#define BI_RIT_int  theIntType.get()
#define BI_RIT_str  theStrType.get()
#define BI_RIT_bool theBoolType.get()
#define BI_RIT_date theDateType.get()
#define BI_RIT_datetime  theDateTimeType.get()
#define BI_RIT_clocktime theClockTimeType.get()
#define BI_RIT_File theFileType.get()
#define BI_RIT_Socket theSocketType.get()
#define BI_RIT_Zip theZipType.get()
#define BI_RIT_Server theServerIpcType.get()
#define BI_RIT_Proxy theProxyIpcType.get()
#define BI_RIT_any  theNil.get()
#define BI_RIT_float theFloatType.get()
#define BI_RIT_num  tipoNumero()
// gli array restituiti: in cpl2 un tipo array ha sempre il tipo degli elementi
#define BI_RIT_array_any new arrayType(theNil.get())
#define BI_RIT_array_str new arrayType(theStrType.get())
#define BI_RIT_dict_str new dictType(theStrType.get())

// percorrere la lista dei parametri: m(j,terna) per ogni terna, j = posizione
#define BI_ESPANDI(...) __VA_ARGS__
#define BI_MAP0(m)
#define BI_MAP1(m,a)               m(0,a)
#define BI_MAP2(m,a,b)             BI_MAP1(m,a) m(1,b)
#define BI_MAP3(m,a,b,c)           BI_MAP2(m,a,b) m(2,c)
#define BI_MAP4(m,a,b,c,d)         BI_MAP3(m,a,b,c) m(3,d)
#define BI_MAP5(m,a,b,c,d,e)       BI_MAP4(m,a,b,c,d) m(4,e)
#define BI_MAP6(m,a,b,c,d,e,f)     BI_MAP5(m,a,b,c,d,e) m(5,f)
#define BI_MAP7(m,a,b,c,d,e,f,g)   BI_MAP6(m,a,b,c,d,e,f) m(6,g)
#define BI_MAP8(m,a,b,c,d,e,f,g,h) BI_MAP7(m,a,b,c,d,e,f,g) m(7,h)
#define BI_SCEGLI(_0,_1,_2,_3,_4,_5,_6,_7,_8,N,...) N
#define BI_MAP_(m,...) BI_SCEGLI(_0 __VA_OPT__(,) __VA_ARGS__,BI_MAP8,BI_MAP7,BI_MAP6,BI_MAP5,\
                                 BI_MAP4,BI_MAP3,BI_MAP2,BI_MAP1,BI_MAP0)(m __VA_OPT__(,) __VA_ARGS__)
#define BI_MAP(m,lista) BI_MAP_(m,BI_ESPANDI lista)
// la voce della firma e la variabile del corpo di una terna
#define BI_FIRMA(_j_,_t_) BI_FIRMA_ _t_
#define BI_FIRMA_(_n_,_k_,_d_) parmBuiltin{#_n_,BI_TIPO_##_k_,defaultBuiltin(_d_),eRifBuiltin(_d_),eVariadicoBuiltin(_d_)},
#define BI_VAR(_j_,_t_) BI_VAR_(_j_,BI_ESPANDI _t_)
#define BI_VAR_(...) BI_VAR__(__VA_ARGS__)
#define BI_VAR__(_j_,_n_,_k_,_d_) [[maybe_unused]] BI_CTIPO_##_k_ _n_=BI_VAL_##_k_(args.valore(_j_));

// la classe del built-in: firma nel costruttore, chiamata posizionale e per nome, corpo; il
// corpo di una func restituisce l'obj* del risultato, quello di una proc niente (resta nil)
#define BI_CLASSE(_fn_,_rit_,_parms_,_tipocorpo_,_esegui_) \
  class builtin_##_fn_ : public cppFunc { \
  public: \
    builtin_##_fn_(){ \
      name=#_fn_; \
      modulo=bi_modulo; \
      pura=bi_puro; \
      GC::get().pause(); \
      firma(_rit_,{BI_MAP(BI_FIRMA,_parms_)}); \
      GC::get().resume(); \
    } \
    void call(int cnt,interp& i) override {esegui(i,cnt,false,nullptr);} \
    void callPerNome(int cnt,interp& i) override {esegui(i,cnt,true,nullptr);} \
    void chiamaSu(obj* r,int cnt,interp& i,bool perNome) override {esegui(i,cnt,perNome,r);} \
  private: \
    void esegui(interp& i,int cnt,bool perNome,obj* r){ \
      if (theSecondario) soloPrincipale(modulo,name,pura); \
      builtinArgs args(i,cnt,perNome,name,nomi,tipi,defs,rif,posVA,r); \
      _esegui_; \
    } \
    _tipocorpo_ corpo(builtinArgs& args) { \
      [[maybe_unused]] auto&& self=(bi_self)(args.ricevente()); /* fra parentesi: niente ADL */ \
      BI_MAP(BI_VAR,_parms_)

// un built-in nuovo (o una firma cambiata) va descritto in nativi/<modulo>.cpl (nativi_test.sh) e va
// anche nella tabella testiFirme di verify.cpp
// (change argomenti-builtin-verify): verify_test.sh fallisce finche' non c'e'
#define BUILTIN_FUNC(_rit_,_fn_,_parms_) \
  BI_CLASSE(_fn_,BI_RIT_##_rit_,_parms_,obj*,args.ritorna(adattaTipo(ritorno,corpo(args))))
#define BUILTIN_PROC(_fn_,_parms_) \
  BI_CLASSE(_fn_,nullptr,_parms_,void,corpo(args);args.ritorna(theNil))

#define END_BUILTIN(_fn_) } }; \
  int add_builtin_##_fn_=registraBuiltin(bi_modulo,bi_metodi,#_fn_,[]()->obj*{return new builtin_##_fn_();});

#define RETURN_BOOL(_e_)   return ((_e_)?theTrue.get():theFalse.get())
#define RETURN_INT(_e_)    return nuovoInt(_e_)
#define RETURN_STR(_e_)    return new strObj(_e_)
// RETURN_NIL in un built-in il cui risultato non e' any: verify (FirmaBI::risNil) deve saperlo,
// altrimenti crede il risultato mai nil (change argomenti-builtin-verify; oggi solo file.Open)
#define RETURN_NIL         return theNil

// legge o imposta il flag del check di tipo: senza argomento (o con nil) non cambia nulla, con
// on lo imposta; restituisce sempre il valore precedente
namespace impuro_typecheck {            // change funzioni-pure: cambia lo stato globale, non e' puro
static const bool bi_puro=false;
BUILTIN_FUNC(bool, typecheck, (P_BOOL(on)))
  bool precedente=tipocheckOpzione!=0;
  if (on) {insieme::esclusivo e;perTuttiIFili(*on);interp::armaLetture(*on);}
  RETURN_BOOL(precedente);
END_BUILTIN(typecheck)
}

// le funzioni sulle stringhe sono in cpl2_testo.h, condivise con il C++ tradotto (change traduzione-cpp)

BUILTIN_FUNC(int, At, (P_NOTSTR(find), P_NOTSTR(source), P_NOTINT_DEF(occurrence, 1)))
  RETURN_INT(cpl2::testo::At(source,find,occurrence));
END_BUILTIN(At)

BUILTIN_FUNC(int, RAt, (P_NOTSTR(find), P_NOTSTR(source), P_NOTINT_DEF(occurrence, 1)))
  RETURN_INT(cpl2::testo::RAt(source,find,occurrence));
END_BUILTIN(RAt)

// dal testo al numero (change numeri-dal-testo): fallback, nil se non passato, quando il testo e' nil o non e' un numero.
// Il risultato puo' essere nil: verify lo sa (chiamataBuiltin)
BUILTIN_FUNC(int, IntVal, (P_STR(text), P_INT(fallback)))
  int64_t v;
  if (text && cpl2::testo::aInt(*text,v)) RETURN_INT(v);
  if (fallback) RETURN_INT(*fallback);
  RETURN_NIL;
END_BUILTIN(IntVal)

BUILTIN_FUNC(float, FloatVal, (P_STR(text), P_FLOAT(fallback)))
  double v;
  if (text && cpl2::testo::aFloat(*text,v)) return new floatObj(v);
  if (fallback) return new floatObj(*fallback);
  RETURN_NIL;
END_BUILTIN(FloatVal)

// un int se il testo e' un intero, un float se ha il punto o l'esponente
BUILTIN_FUNC(any, Val, (P_STR(text), P_ANY(fallback)))
  std::string t;bool intero=false;int64_t n;double x;
  if (text && cpl2::testo::formaNumero(*text,t,intero)) {
    if (intero && cpl2::testo::aInt(t,n)) RETURN_INT(n);
    if (!intero && cpl2::testo::aFloat(t,x)) return new floatObj(x);
  }
  return fallback;
END_BUILTIN(Val)

// il maggiore (o il minore) secondo <, saltando i nil; fra uguali il primo. Un nan vince, come in math.Max
static obj* estremo(arrayObj* a,bool massimo){
  obj* r=theNil;
  for(size_t k=0;k<a->a.size();k++) {
    obj* v=a->a[k];
    if (v==(obj*)theNil) continue;
    if (r==(obj*)theNil) {r=v;continue;}
    obj* meglio=massimo?r->lt(v):v->lt(r);
    if (meglio==theTrue || (v->tipoDi()==theFloatType && std::isnan(static_cast<floatObj*>(v)->value))) r=v;
  }
  return r;
}
BUILTIN_FUNC(any, Max, (P_ANY_VA(values)))
  return estremo(values,true);
END_BUILTIN(Max)

BUILTIN_FUNC(any, Min, (P_ANY_VA(values)))
  return estremo(values,false);
END_BUILTIN(Min)

// il codice del primo carattere: ASCII per 0-127, il code point Unicode oltre (le stringhe sono
// UTF-8, change asc-chr); i caratteri dopo il primo si ignorano
BUILTIN_FUNC(int, Asc, (P_NOTSTR(text)))
  RETURN_INT(cpl2::testo::Asc(text));
END_BUILTIN(Asc)

// il carattere di un codice, in UTF-8: 0..0x10FFFF senza i surrogati
BUILTIN_FUNC(str, Chr, (P_NOTINT(code)))
  RETURN_STR(cpl2::testo::Chr(code));
END_BUILTIN(Chr)

// il testo di un valore, lo stesso di ? e delle chiavi dei dict (change builtin-str); nil da' "nil"
BUILTIN_FUNC(str, Str, (P_ANY(value)))
  RETURN_STR(testoDi(value));
END_BUILTIN(Str)

// --- i metodi di str: "pippo".Left(3); contano caratteri UTF-8, indici da 0

NATIVE_METHODS(str)

BUILTIN_FUNC(str, Left, (P_NOTINT(count)))
  RETURN_STR(cpl2::testo::Left(self,count));
END_BUILTIN(Left)

BUILTIN_FUNC(str, Right, (P_NOTINT(count)))
  RETURN_STR(cpl2::testo::Right(self,count));
END_BUILTIN(Right)

// count assente (o nil): fino alla fine; start oltre la fine: stringa vuota
BUILTIN_FUNC(str, Substr, (P_NOTINT(start), P_INT(count)))
  RETURN_STR(cpl2::testo::Substr(self,start,count));
END_BUILTIN(Substr)

BUILTIN_FUNC(int, get_Len, ())
  RETURN_INT(cpl2::testo::Len(self));
END_BUILTIN(get_Len)

BUILTIN_FUNC(str, Upper, ())
  RETURN_STR(cpl2::testo::Upper(self));
END_BUILTIN(Upper)

BUILTIN_FUNC(str, Lower, ())
  RETURN_STR(cpl2::testo::Lower(self));
END_BUILTIN(Lower)

// toglie ai due estremi spazi, tabulazioni, CR e LF
BUILTIN_FUNC(str, Trim, ())
  RETURN_STR(cpl2::testo::Trim(self));
END_BUILTIN(Trim)

// At e RAt come metodi: il ricevente al posto di source
BUILTIN_FUNC(int, At, (P_NOTSTR(find), P_NOTINT_DEF(occurrence, 1)))
  RETURN_INT(cpl2::testo::At(self,find,occurrence));
END_BUILTIN(At)

BUILTIN_FUNC(int, RAt, (P_NOTSTR(find), P_NOTINT_DEF(occurrence, 1)))
  RETURN_INT(cpl2::testo::RAt(self,find,occurrence));
END_BUILTIN(RAt)

END_NATIVE_METHODS

// --- i metodi di array: a.Append(x); indici da 0. Append e Insert passano da arrayObj::elemento:
// su un array marcato il valore si adatta e (con --typecheck) si controlla, come in a[i] := x

// la copia profonda (change clonazione): definita dopo le istanze
obj* cloneValore(obj* v);

static void ordinaArray(arrayObj* a,obj* order);             // definita dopo le classi generiche

NATIVE_METHODS(array)

BUILTIN_FUNC(int, get_Len, ())
  RETURN_INT(self->len());
END_BUILTIN(get_Len)

BUILTIN_FUNC(any, Clone, ())
  return cloneValore(self);
END_BUILTIN(Clone)

BUILTIN_PROC(Append, (P_ANY(value)))
  if (self->congelato) erroreCongelato("Append");
  self->append(value);
END_BUILTIN(Append)

// index da 0 a Len(): Len() aggiunge in fondo
BUILTIN_PROC(Insert, (P_NOTINT(index), P_ANY(value)))
  if (self->congelato) erroreCongelato("Insert");
  // verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
  if (index<0 || index>self->len()) throw domain_error("Insert: index out of range");
  self->insert((int)index,value);                         // controllato: sta in un int
END_BUILTIN(Insert)

// ordina sul posto e restituisce l'array stesso; order e' una func che dichiara <Compare[...]> (change sort-e-compare)
BUILTIN_FUNC(any, Sort, (P_ANY(order)))
  if (self->congelato) erroreCongelato("Sort");
  ordinaArray(self,order);
  return self;
END_BUILTIN(Sort)

// toglie l'elemento e lo restituisce
BUILTIN_FUNC(any, Remove, (P_NOTINT(index)))
  if (self->congelato) erroreCongelato("Remove");
  // verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
  if (index<0 || index>=self->len()) throw domain_error("Remove: index out of range");
  return self->remove((int)index);                        // controllato: sta in un int
END_BUILTIN(Remove)

END_NATIVE_METHODS

// --- i metodi di dict: la chiave e' la forma stampata, come in d[k]; Keys e Values in ordine di
// chiave (std::string, byte per byte, senza locale). Keys e Values escono marcati con il tipo del
// risultato (array[str], array[any]): lo fa il ritorno di BUILTIN_FUNC con adattaTipo

// le chiavi ordinate
static vector<string> chiaviOrdinate(const dictObj* d){
  vector<string> k;
  d->chiavi(k);
  sort(k.begin(),k.end());
  return k;
}

NATIVE_METHODS(dict)

BUILTIN_FUNC(int, get_Len, ())
  RETURN_INT((int)self->len());
END_BUILTIN(get_Len)

BUILTIN_FUNC(any, Clone, ())
  return cloneValore(self);
END_BUILTIN(Clone)

BUILTIN_FUNC(bool, Has, (P_NOTANY(key)))
  RETURN_BOOL(self->trova(testoDi(key))!=nullptr);
END_BUILTIN(Has)

// fallback e non default: il nome diventa una variabile C++, e default e' riservata
BUILTIN_FUNC(any, Get, (P_NOTANY(key), P_ANY(fallback)))
  obj* v=self->trova(testoDi(key));
  return v!=nullptr?v:fallback;
END_BUILTIN(Get)

BUILTIN_FUNC(any, Remove, (P_NOTANY(key)))
  if (self->congelato) erroreCongelato("Remove");
  string k=testoDi(key);
  obj* v=self->trova(k);
  if (v==nullptr) throw domain_error("Remove: "+k+": key not found in dict");
  self->cancella(k);
  return v;
END_BUILTIN(Remove)

BUILTIN_FUNC(array_str, Keys, ())
  vector<string> k=chiaviOrdinate(self);
  lockgc_ptr<arrayObj> r{new arrayObj()};                // ogni strObj nuova puo' far partire il GC
  for (const string& c:k) r->append(new strObj(c));
  return r.get();
END_BUILTIN(Keys)

BUILTIN_FUNC(array_any, Values, ())
  vector<string> k=chiaviOrdinate(self);
  arrayObj* r=new arrayObj();
  for (const string& c:k) r->append(self->trova(c));
  return r;
END_BUILTIN(Values)

BUILTIN_PROC(Clear, ())
  if (self->congelato) erroreCongelato("Clear");
  self->svuota();
END_BUILTIN(Clear)

END_NATIVE_METHODS

// --- i metodi di tuple: la lunghezza fa parte del tipo, quindi nessun metodo la cambia

NATIVE_METHODS(tuple)

BUILTIN_FUNC(int, get_Len, ())
  RETURN_INT(self->size());
END_BUILTIN(get_Len)

BUILTIN_FUNC(array_any, ToArray, ())
  arrayObj* r=new arrayObj();
  for (obj* o:self->elementi()) r->append(o);
  return r;
END_BUILTIN(ToArray)

BUILTIN_FUNC(any, Clone, ())
  return cloneValore(self);
END_BUILTIN(Clone)

END_NATIVE_METHODS

// --- i metodi di error: il valore lanciato (nil per un errore a runtime), messaggio e posizione

NATIVE_METHODS(error)

BUILTIN_FUNC(any, Value, ())
  return self->valore!=nullptr?self->valore:theNil.get();
END_BUILTIN(Value)

BUILTIN_FUNC(str, Message, ())
  RETURN_STR(self->messaggio);
END_BUILTIN(Message)

BUILTIN_FUNC(str, Module, ())
  RETURN_STR(self->modulo);
END_BUILTIN(Module)

BUILTIN_FUNC(int, Line, ())
  RETURN_INT(self->riga);
END_BUILTIN(Line)

END_NATIVE_METHODS

// --- il calendario delle date: giorniDaCivile e civileDaGiorni sono in basetypes.cpp (li usano
// anche i confronti fra date e datetime)

static const long long MS_GIORNO=86400000;              // i millisecondi di un giorno

static bool annoBisestile(long long y){return y%4==0 && (y%100!=0 || y%400==0);}

static int giorniDelMese(long long y,int m){
  static const int g[12]={31,28,31,30,31,30,31,31,30,31,30,31};
  return m==2 && annoBisestile(y)?29:g[m-1];
}

// la data prodotta da un metodo: deve restare scrivibile come letterale (anni 0000-9999)
static dateObj* nuovaData(const char* chi,long long y,int m,int d){
  if (y<0 || y>9999) throw domain_error(string(chi)+": date out of range 0000-9999");
  return new dateObj((int)y,m,d);
}

// mesi aggiunti: si lavora sul mese assoluto (divisione verso il basso anche per i negativi) e il
// giorno che non esiste nel mese d'arrivo diventa l'ultimo del mese
// uno spostamento di date/istanti che porta di sicuro fuori da 0000-9999: l'errore prima del
// calcolo, che con un argomento a 64 bit potrebbe traboccare anche in long long (interi-64-bit).
// I limiti sono un po' oltre l'ampiezza di 0000-9999 nell'unita' dell'argomento
// verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
static void spostamentoAmmesso(const char* chi,int64_t v,int64_t limite){
  if (v>limite || v<-limite) throw domain_error(string(chi)+": date out of range 0000-9999");
}
constexpr int64_t LIM_GIORNI=3700000;                  // 0000-9999: circa 3.652.425 giorni
constexpr int64_t LIM_MESI=LIM_GIORNI/28;
constexpr int64_t LIM_ANNI=LIM_MESI/12;

static void mesiAggiunti(const char* chi,long long anno,int mese,int giorno,long long mesi,long long& y,int& m,int& d){
  long long assoluto=anno*12+(mese-1)+mesi;
  y=assoluto>=0?assoluto/12:-((-assoluto+11)/12);
  m=(int)(assoluto-y*12)+1;
  if (y<0 || y>9999) throw domain_error(string(chi)+": date out of range 0000-9999");
  d=min(giorno,giorniDelMese(y,m));
}

static dateObj* aggiungiMesi(const char* chi,const dateObj* x,long long mesi){
  long long y;
  int m,d;
  mesiAggiunti(chi,x->anno,x->mese,x->giorno,mesi,y,m,d);
  return nuovaData(chi,y,m,d);
}

static long long giorniDi(const dateObj* x){return giorniDaCivile(x->anno,x->mese,x->giorno);}

// il giorno della settimana ISO: 1 = lunedi' ... 7 = domenica (1970-01-01 era un giovedi', 4);
// lo usano DayOfWeek e Format
static int giornoIsoDaGiorni(long long g){return (int)(((g%7)+7+3)%7)+1;}

static int giornoSettimanaIso(const dateObj* x){return giornoIsoDaGiorni(giorniDi(x));}

// i nomi per Format: italiani, minuscoli, scritti qui e non presi dal locale del sistema;
// le abbreviazioni sono i primi tre caratteri, tutti ASCII
static const char* const nomiMesi[12]={"gennaio","febbraio","marzo","aprile","maggio","giugno",
  "luglio","agosto","settembre","ottobre","novembre","dicembre"};
static const char* const nomiGiorni[7]={"lunedì","martedì","mercoledì","giovedì","venerdì",
  "sabato","domenica"};

static string dueCifre(int v){return (v<10?"0":"")+to_string(v);}

// le parti che Format sa scrivere: la data (se data e' vero) e l'ora del giorno (se ora e' vero)
struct partiTempo {
  long long anno=0;
  int mese=1,giorno=1,iso=1;            // iso: giorno della settimana, 1 = lunedi'
  int ms=0;                             // millisecondi dalla mezzanotte
  bool data=false,ora=false;
};

// il valore scritto secondo il pattern: a ogni posizione il token piu' lungo, [testo] copiato
// senza parentesi, ogni altro byte copiato (token e parentesi sono ASCII, quindi i caratteri
// UTF-8 multibyte passano intatti). I token di una parte assente restano testo: date.Format
// copia HH e mm, clocktime.Format copia YYYY e DD.
static string formattaParti(const partiTempo& x,const string& p){
  string r;
  auto inizia=[&](size_t i,const char* t){return p.compare(i,strlen(t),t)==0;};
  int h=x.ms/3600000,mi=x.ms/60000%60,se=x.ms/1000%60,mm=x.ms%1000;
  for (size_t i=0;i<p.size();) {
	if (p[i]=='[') {
	  size_t f=p.find(']',i+1);
  // verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
	  if (f==string::npos) throw domain_error("Format: unclosed [ in pattern");
	  r.append(p,i+1,f-i-1);
	  i=f+1;
	}
	else if (x.data && inizia(i,"YYYY")) {string a=to_string(x.anno);r+=string(4-min<size_t>(4,a.size()),'0')+a;i+=4;}
	else if (x.data && inizia(i,"YY"))   {r+=dueCifre((int)(x.anno%100));i+=2;}
	else if (x.data && inizia(i,"MMMM")) {r+=nomiMesi[x.mese-1];i+=4;}
	else if (x.data && inizia(i,"MMM"))  {r.append(nomiMesi[x.mese-1],3);i+=3;}
	else if (x.data && inizia(i,"MM"))   {r+=dueCifre(x.mese);i+=2;}
	else if (x.data && inizia(i,"M"))    {r+=to_string(x.mese);i+=1;}
	else if (x.data && inizia(i,"DD"))   {r+=dueCifre(x.giorno);i+=2;}
	else if (x.data && inizia(i,"D"))    {r+=to_string(x.giorno);i+=1;}
	else if (x.data && inizia(i,"dddd")) {r+=nomiGiorni[x.iso-1];i+=4;}
	else if (x.data && inizia(i,"ddd"))  {r.append(nomiGiorni[x.iso-1],3);i+=3;}
	else if (x.ora && inizia(i,"HH"))    {r+=dueCifre(h);i+=2;}
	else if (x.ora && inizia(i,"H"))     {r+=to_string(h);i+=1;}
	else if (x.ora && inizia(i,"mm"))    {r+=dueCifre(mi);i+=2;}
	else if (x.ora && inizia(i,"m"))     {r+=to_string(mi);i+=1;}
	else if (x.ora && inizia(i,"ss"))    {r+=dueCifre(se);i+=2;}
	else if (x.ora && inizia(i,"s"))     {r+=to_string(se);i+=1;}
	else if (x.ora && inizia(i,"SSS"))   {r+=dueCifre(mm/10)+to_string(mm%10);i+=3;}
	else r+=p[i++];
  }
  return r;
}

static string formattaData(const dateObj* x,const string& p){
  partiTempo t;
  t.anno=x->anno; t.mese=x->mese; t.giorno=x->giorno; t.iso=giornoSettimanaIso(x); t.data=true;
  return formattaParti(t,p);
}

// --- i metodi di date: la data non cambia mai, i calcoli restituiscono una data nuova

NATIVE_METHODS(date)

BUILTIN_FUNC(int, Year, ())
  RETURN_INT(self->anno);
END_BUILTIN(Year)

BUILTIN_FUNC(int, Month, ())
  RETURN_INT(self->mese);
END_BUILTIN(Month)

BUILTIN_FUNC(int, Day, ())
  RETURN_INT(self->giorno);
END_BUILTIN(Day)

// ISO: 1 = lunedi' ... 7 = domenica
BUILTIN_FUNC(int, DayOfWeek, ())
  RETURN_INT(giornoSettimanaIso(self));
END_BUILTIN(DayOfWeek)

BUILTIN_FUNC(int, DayOfYear, ())
  RETURN_INT((int)(giorniDi(self)-giorniDaCivile(self->anno,1,1))+1);
END_BUILTIN(DayOfYear)

BUILTIN_FUNC(bool, IsLeapYear, ())
  RETURN_BOOL(annoBisestile(self->anno));
END_BUILTIN(IsLeapYear)

BUILTIN_FUNC(int, DaysInMonth, ())
  RETURN_INT(giorniDelMese(self->anno,self->mese));
END_BUILTIN(DaysInMonth)

BUILTIN_FUNC(date, AddDays, (P_NOTINT(days)))
  long long y;
  int m,d;
  spostamentoAmmesso("AddDays",days,LIM_GIORNI);
  civileDaGiorni(giorniDi(self)+days,y,m,d);
  return nuovaData("AddDays",y,m,d);
END_BUILTIN(AddDays)

BUILTIN_FUNC(date, AddMonths, (P_NOTINT(months)))
  spostamentoAmmesso("AddMonths",months,LIM_MESI);
  return aggiungiMesi("AddMonths",self,months);
END_BUILTIN(AddMonths)

BUILTIN_FUNC(date, AddYears, (P_NOTINT(years)))
  spostamentoAmmesso("AddYears",years,LIM_ANNI);
  return aggiungiMesi("AddYears",self,12LL*years);
END_BUILTIN(AddYears)

// giorni da questa data a other: negativo se other viene prima
BUILTIN_FUNC(int, DaysTo, (P_NOTDATE(other)))
  RETURN_INT((int)(giorniDi(other)-giorniDi(self)));
END_BUILTIN(DaysTo)

BUILTIN_FUNC(date, StartOfMonth, ())
  return nuovaData("StartOfMonth",self->anno,self->mese,1);
END_BUILTIN(StartOfMonth)

BUILTIN_FUNC(date, EndOfMonth, ())
  return nuovaData("EndOfMonth",self->anno,self->mese,giorniDelMese(self->anno,self->mese));
END_BUILTIN(EndOfMonth)

// senza pattern, o con nil, l'ISO: lo stesso testo della stampa
BUILTIN_FUNC(str, Format, (P_STR_DEF(pattern, "YYYY-MM-DD")))
  RETURN_STR(formattaData(self,pattern?*pattern:string("YYYY-MM-DD")));
END_BUILTIN(Format)

// il datetime di questa data all'ora t; senza t (o con nil) la mezzanotte
BUILTIN_FUNC(datetime, WithTime, (P_CLOCKTIME(t)))
  return new datetimeObj(giorniDi(self)*MS_GIORNO+(t?t->ms:0));
END_BUILTIN(WithTime)

END_NATIVE_METHODS

// una data dalle parti: errore se non e' una data valida o l'anno e' fuori da 0000-9999 (il
// messaggio riporta i tre interi come sono arrivati: un mese 13 non ha una forma con gli zeri)
BUILTIN_FUNC(date, MakeDate, (P_NOTINT(year), P_NOTINT(month), P_NOTINT(day)))
  // verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
  if (year<0 || year>9999 || month<1 || month>12 || day<1 || day>31 || !dateValidaYmd((int)year,(int)month,(int)day))
	throw domain_error("MakeDate: invalid date: "+to_string(year)+"-"+to_string(month)+"-"+to_string(day));
  return new dateObj((int)year,(int)month,(int)day);
END_BUILTIN(MakeDate)

// --- datetime e clocktime: un istante in millisecondi dal 1970-01-01 (anni 0000-9999) e un'ora
// in millisecondi dalla mezzanotte. I valori non cambiano mai: i calcoli ne restituiscono di nuovi

// gli istanti scrivibili come letterale: dal 0000-01-01 00:00 al 9999-12-31 23:59:59.999
static const long long theIstanteMin=giorniDaCivile(0,1,1)*MS_GIORNO;
static const long long theIstanteMax=(giorniDaCivile(9999,12,31)+1)*MS_GIORNO-1;

static datetimeObj* nuovoIstante(const char* chi,long long ms){
  if (ms<theIstanteMin || ms>theIstanteMax) throw domain_error(string(chi)+": date out of range 0000-9999");
  return new datetimeObj(ms);
}

// un istante scomposto: il giorno dall'epoca (divisione verso il basso), la data e l'ora del giorno
struct istanteDiviso {
  long long giorni,anno;
  int mese,giorno,ms;
  explicit istanteDiviso(long long t){
    giorni=t>=0?t/MS_GIORNO:-((-t+MS_GIORNO-1)/MS_GIORNO);
    ms=(int)(t-giorni*MS_GIORNO);
    civileDaGiorni(giorni,anno,mese,giorno);
  }
};

// mesi aggiunti a un istante: la data come per date, l'ora resta
static datetimeObj* istanteConMesi(const char* chi,const datetimeObj* x,long long mesi){
  istanteDiviso p(x->ms);
  long long y;
  int m,d;
  mesiAggiunti(chi,p.anno,p.mese,p.giorno,mesi,y,m,d);
  return nuovoIstante(chi,giorniDaCivile(y,m,d)*MS_GIORNO+p.ms);
}

// un'ora spostata: modulo 24 ore, con il resto mai negativo
static clocktimeObj* oraSpostata(const clocktimeObj* x,long long delta){
  long long r=((x->ms+delta)%MS_GIORNO+MS_GIORNO)%MS_GIORNO;
  return new clocktimeObj((int)r);
}

NATIVE_METHODS(datetime)

BUILTIN_FUNC(int, Year, ())
  RETURN_INT((int)istanteDiviso(self->ms).anno);
END_BUILTIN(Year)

BUILTIN_FUNC(int, Month, ())
  RETURN_INT(istanteDiviso(self->ms).mese);
END_BUILTIN(Month)

BUILTIN_FUNC(int, Day, ())
  RETURN_INT(istanteDiviso(self->ms).giorno);
END_BUILTIN(Day)

BUILTIN_FUNC(int, Hour, ())
  RETURN_INT(istanteDiviso(self->ms).ms/3600000);
END_BUILTIN(Hour)

BUILTIN_FUNC(int, Minute, ())
  RETURN_INT(istanteDiviso(self->ms).ms/60000%60);
END_BUILTIN(Minute)

BUILTIN_FUNC(int, Second, ())
  RETURN_INT(istanteDiviso(self->ms).ms/1000%60);
END_BUILTIN(Second)

BUILTIN_FUNC(int, Millisecond, ())
  RETURN_INT(istanteDiviso(self->ms).ms%1000);
END_BUILTIN(Millisecond)

// ISO: 1 = lunedi' ... 7 = domenica
BUILTIN_FUNC(int, DayOfWeek, ())
  RETURN_INT(giornoIsoDaGiorni(istanteDiviso(self->ms).giorni));
END_BUILTIN(DayOfWeek)

BUILTIN_FUNC(int, DayOfYear, ())
  istanteDiviso p(self->ms);
  RETURN_INT((int)(p.giorni-giorniDaCivile(p.anno,1,1))+1);
END_BUILTIN(DayOfYear)

BUILTIN_FUNC(bool, IsLeapYear, ())
  RETURN_BOOL(annoBisestile(istanteDiviso(self->ms).anno));
END_BUILTIN(IsLeapYear)

BUILTIN_FUNC(int, DaysInMonth, ())
  istanteDiviso p(self->ms);
  RETURN_INT(giorniDelMese(p.anno,p.mese));
END_BUILTIN(DaysInMonth)

BUILTIN_FUNC(date, Date, ())
  istanteDiviso p(self->ms);
  return new dateObj((int)p.anno,p.mese,p.giorno);
END_BUILTIN(Date)

BUILTIN_FUNC(clocktime, Time, ())
  return new clocktimeObj(istanteDiviso(self->ms).ms);
END_BUILTIN(Time)

BUILTIN_FUNC(datetime, AddDays, (P_NOTINT(days)))
  spostamentoAmmesso("AddDays",days,LIM_GIORNI);
  return nuovoIstante("AddDays",self->ms+(long long)days*MS_GIORNO);
END_BUILTIN(AddDays)

BUILTIN_FUNC(datetime, AddMonths, (P_NOTINT(months)))
  spostamentoAmmesso("AddMonths",months,LIM_MESI);
  return istanteConMesi("AddMonths",self,months);
END_BUILTIN(AddMonths)

BUILTIN_FUNC(datetime, AddYears, (P_NOTINT(years)))
  spostamentoAmmesso("AddYears",years,LIM_ANNI);
  return istanteConMesi("AddYears",self,12LL*years);
END_BUILTIN(AddYears)

BUILTIN_FUNC(datetime, AddHours, (P_NOTINT(hours)))
  spostamentoAmmesso("AddHours",hours,LIM_GIORNI*24);
  return nuovoIstante("AddHours",self->ms+(long long)hours*3600000);
END_BUILTIN(AddHours)

BUILTIN_FUNC(datetime, AddMinutes, (P_NOTINT(minutes)))
  spostamentoAmmesso("AddMinutes",minutes,LIM_GIORNI*1440);
  return nuovoIstante("AddMinutes",self->ms+(long long)minutes*60000);
END_BUILTIN(AddMinutes)

BUILTIN_FUNC(datetime, AddSeconds, (P_NOTINT(seconds)))
  spostamentoAmmesso("AddSeconds",seconds,LIM_GIORNI*86400);
  return nuovoIstante("AddSeconds",self->ms+(long long)seconds*1000);
END_BUILTIN(AddSeconds)

BUILTIN_FUNC(datetime, AddMilliseconds, (P_NOTINT(milliseconds)))
  spostamentoAmmesso("AddMilliseconds",milliseconds,LIM_GIORNI*MS_GIORNO);
  return nuovoIstante("AddMilliseconds",self->ms+milliseconds);
END_BUILTIN(AddMilliseconds)

// le distanze: da questo istante a other, negative se other viene prima, troncate verso zero;
// DaysTo conta i giorni interi trascorsi
BUILTIN_FUNC(int, DaysTo, (P_NOTDATETIME(other)))
  RETURN_INT((other->ms-self->ms)/MS_GIORNO);            // fra 0000 e 9999 ogni distanza sta in 64 bit
END_BUILTIN(DaysTo)

BUILTIN_FUNC(int, SecondsTo, (P_NOTDATETIME(other)))
  RETURN_INT((other->ms-self->ms)/1000);
END_BUILTIN(SecondsTo)

BUILTIN_FUNC(int, MillisecondsTo, (P_NOTDATETIME(other)))
  RETURN_INT(other->ms-self->ms);
END_BUILTIN(MillisecondsTo)

BUILTIN_FUNC(str, Format, (P_STR_DEF(pattern, "YYYY-MM-DD HH:mm:ss")))
  istanteDiviso p(self->ms);
  partiTempo t;
  t.anno=p.anno; t.mese=p.mese; t.giorno=p.giorno; t.iso=giornoIsoDaGiorni(p.giorni); t.ms=p.ms;
  t.data=t.ora=true;
  RETURN_STR(formattaParti(t,pattern?*pattern:string("YYYY-MM-DD HH:mm:ss")));
END_BUILTIN(Format)

END_NATIVE_METHODS

NATIVE_METHODS(clocktime)

BUILTIN_FUNC(int, Hour, ())
  RETURN_INT(self->ms/3600000);
END_BUILTIN(Hour)

BUILTIN_FUNC(int, Minute, ())
  RETURN_INT(self->ms/60000%60);
END_BUILTIN(Minute)

BUILTIN_FUNC(int, Second, ())
  RETURN_INT(self->ms/1000%60);
END_BUILTIN(Second)

BUILTIN_FUNC(int, Millisecond, ())
  RETURN_INT(self->ms%1000);
END_BUILTIN(Millisecond)

// lo spostamento gira attorno alla mezzanotte, in entrambe le direzioni
BUILTIN_FUNC(clocktime, AddHours, (P_NOTINT(hours)))
  return oraSpostata(self,(long long)(hours%24)*3600000);       // il modulo prima: niente trabocco
END_BUILTIN(AddHours)

BUILTIN_FUNC(clocktime, AddMinutes, (P_NOTINT(minutes)))
  return oraSpostata(self,(long long)(minutes%1440)*60000);
END_BUILTIN(AddMinutes)

BUILTIN_FUNC(clocktime, AddSeconds, (P_NOTINT(seconds)))
  return oraSpostata(self,(long long)(seconds%86400)*1000);
END_BUILTIN(AddSeconds)

BUILTIN_FUNC(clocktime, AddMilliseconds, (P_NOTINT(milliseconds)))
  return oraSpostata(self,milliseconds%MS_GIORNO);
END_BUILTIN(AddMilliseconds)

BUILTIN_FUNC(int, SecondsTo, (P_NOTCLOCKTIME(other)))
  RETURN_INT((other->ms-self->ms)/1000);
END_BUILTIN(SecondsTo)

BUILTIN_FUNC(int, MillisecondsTo, (P_NOTCLOCKTIME(other)))
  RETURN_INT(other->ms-self->ms);
END_BUILTIN(MillisecondsTo)

BUILTIN_FUNC(str, Format, (P_STR_DEF(pattern, "HH:mm:ss")))
  partiTempo t;
  t.ms=self->ms;
  t.ora=true;
  RETURN_STR(formattaParti(t,pattern?*pattern:string("HH:mm:ss")));
END_BUILTIN(Format)

END_NATIVE_METHODS

// le parti in ingresso, scritte come sono arrivate nei messaggi d'errore
static string partiOra(int64_t h,int64_t mi,int64_t se,int64_t ms){
  return to_string(h)+":"+to_string(mi)+":"+to_string(se)+"."+to_string(ms);
}
// verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
static bool oraValidaParti(int64_t h,int64_t mi,int64_t se,int64_t ms){
  return h>=0 && h<=23 && mi>=0 && mi<=59 && se>=0 && se<=59 && ms>=0 && ms<=999;
}

BUILTIN_FUNC(datetime, MakeDateTime, (P_NOTINT(year), P_NOTINT(month), P_NOTINT(day), P_NOTINT_DEF(hour, 0), P_NOTINT_DEF(minute, 0), P_NOTINT_DEF(second, 0), P_NOTINT_DEF(millisecond, 0)))
  if (year<0 || year>9999 || month<1 || month>12 || day<1 || day>31 || !dateValidaYmd((int)year,(int)month,(int)day) ||
      !oraValidaParti(hour,minute,second,millisecond))
	throw domain_error("MakeDateTime: invalid date and time: "+to_string(year)+"-"+to_string(month)+"-"+
	                   to_string(day)+" "+partiOra(hour,minute,second,millisecond));
  return new datetimeObj(giorniDaCivile(year,(int)month,(int)day)*MS_GIORNO+((hour*60LL+minute)*60+second)*1000+millisecond);
END_BUILTIN(MakeDateTime)

BUILTIN_FUNC(clocktime, MakeClockTime, (P_NOTINT(hour), P_NOTINT_DEF(minute, 0), P_NOTINT_DEF(second, 0), P_NOTINT_DEF(millisecond, 0)))
  if (!oraValidaParti(hour,minute,second,millisecond))
	throw domain_error("MakeClockTime: invalid time: "+partiOra(hour,minute,second,millisecond));
  return new clocktimeObj((int)(((hour*60+minute)*60+second)*1000+millisecond));   // validata: sta in un giorno
END_BUILTIN(MakeClockTime)

// --- il modulo nativo time: import time, poi time.Date(), time.Milliseconds()

// l'istante da cui conta Milliseconds: l'avvio del processo (inizializzazione statica)
static const chrono::steady_clock::time_point theAvvio=chrono::steady_clock::now();

// change modulo-time: i timer stanno in tempo.cpp, incluso piu' avanti; qui quello che serve alle attese
static int64_t oraLocale(int64_t ms);
static int64_t istanteOra(bool utc){                       // adesso, in millisecondi dal 1970
  int64_t ms=chrono::duration_cast<chrono::milliseconds>(chrono::system_clock::now().time_since_epoch()).count();
  return utc?ms:oraLocale(ms);
}
static bool timerAccesi();
static bool scattaTimer();
static int64_t prossimoTimer();
static void dormi(int64_t ms);
static void terminaTimer();
static void rilasciaTimer();

NATIVE_MODULE(time)

// la data corrente, del fuso locale o UTC
BUILTIN_FUNC(date, Date, (P_NOTBOOL_DEF(utc, false)))
  time_t ora=::time(nullptr);
  struct tm t;
#ifdef _WIN32
  // MinGW/MSVC non hanno le versioni _r: le _s hanno gli argomenti invertiti
  if (utc) gmtime_s(&t,&ora);
  else     localtime_s(&t,&ora);
#else
  if (utc) gmtime_r(&ora,&t);
  else     localtime_r(&ora,&t);
#endif
  return new dateObj(t.tm_year+1900,t.tm_mon+1,t.tm_mday);
END_BUILTIN(Date)

// i millisecondi dall'avvio del processo, con un orologio monotono (a 64 bit: nessun limite pratico)
BUILTIN_FUNC(int, Milliseconds, ())
  auto ms=chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now()-theAvvio);
  RETURN_INT((int64_t)ms.count());
END_BUILTIN(Milliseconds)

// change modulo-time: l'ora con i millisecondi; Sleep fa scattare i timer (tempo.cpp)
BUILTIN_FUNC(clocktime, ClockTime, (P_NOTBOOL_DEF(utc, false)))
  return new clocktimeObj(istanteDiviso(istanteOra(utc)).ms);
END_BUILTIN(ClockTime)

BUILTIN_FUNC(datetime, DateTime, (P_NOTBOOL_DEF(utc, false)))
  return nuovoIstante("DateTime",istanteOra(utc));
END_BUILTIN(DateTime)

BUILTIN_FUNC(int, Seconds, ())
  RETURN_INT(chrono::duration_cast<chrono::seconds>(chrono::system_clock::now().time_since_epoch()).count());
END_BUILTIN(Seconds)

// verify ripete questa condizione: condizioniBI in verify.cpp
BUILTIN_PROC(Sleep, (P_NOTINT(milliseconds)))
  if (milliseconds<0) throw domain_error("Sleep: milliseconds is negative");
  dormi(milliseconds);
END_BUILTIN(Sleep)

END_NATIVE_MODULE

// --- il modulo nativo param (change modulo-param): la riga di comando. theArgomenti e' quella del vecchio cpl:
// [0] l'interprete, [1] il programma com'e' scritto, poi gli argomenti del programma. Li scrive main, e non cambiano
// piu': le funzioni sono pure
static vector<string> theArgomenti={"","stdin"};
static string theEseguibile;

namespace param_param {
static bool eOpzione(const string& s){return !s.empty() && s[0]=='-';}
// le grafie di un'opzione: name, oppure -name e --name quando il trattino e' omesso
static vector<string> grafie(const string& name,const char* chi){
  if (name.empty()) throw domain_error(string(chi)+": name cannot be empty");
  if (eOpzione(name)) return {name};
  return {"-"+name,"--"+name};
}
static bool comincia(const string& s,const string& p){return s.compare(0,p.size(),p)==0;}
}

NATIVE_MODULE_PURO(param)

BUILTIN_FUNC(array_str, Args, ())
  arrayObj* a=new arrayObj();
  lockgc_ptr<obj> tieni(a);
  for (size_t k=2;k<theArgomenti.size();k++) a->append(new strObj(theArgomenti[k]));
  return a;
END_BUILTIN(Args)

BUILTIN_FUNC(int, Count, (P_NOTBOOL_DEF(full, false)))
  int64_t n=1;                                           // il programma
  for (size_t k=2;k<theArgomenti.size();k++) if (full || !param_param::eOpzione(theArgomenti[k])) n++;
  RETURN_INT(n);
END_BUILTIN(Count)

// nil se non c'e': verify lo sa (risNil)
BUILTIN_FUNC(str, Param, (P_NOTINT_DEF(n, 0), P_NOTBOOL_DEF(full, false)))
  for (size_t k=0;k<theArgomenti.size();k++) {
    if (k>=2 && !full && param_param::eOpzione(theArgomenti[k])) continue;
    if (n--==0) RETURN_STR(theArgomenti[k]);
  }
  RETURN_NIL;
END_BUILTIN(Param)

BUILTIN_FUNC(bool, Opt, (P_NOTSTR(name)))
  vector<string> g=param_param::grafie(name,"Opt");
  for (size_t k=2;k<theArgomenti.size();k++)
    for (const string& s:g) if (theArgomenti[k]==s) RETURN_BOOL(true);
  RETURN_BOOL(false);
END_BUILTIN(Opt)

// prima -name e -name=valore; solo se non ci sono, il valore attaccato (-n5), con un trattino solo: cosi' un'opzione
// lunga che comincia allo stesso modo non si scambia per il valore di una corta che c'e'. nil se manca
BUILTIN_FUNC(str, Val, (P_NOTSTR(name)))
  vector<string> g=param_param::grafie(name,"Val");
  for (size_t k=2;k<theArgomenti.size();k++)
    for (const string& s:g) {
      if (theArgomenti[k]==s) RETURN_STR("");
      if (param_param::comincia(theArgomenti[k],s+"=")) RETURN_STR(theArgomenti[k].substr(s.size()+1));
    }
  if (!param_param::comincia(g[0],"--"))
    for (size_t k=2;k<theArgomenti.size();k++)
      if (param_param::comincia(theArgomenti[k],g[0])) RETURN_STR(theArgomenti[k].substr(g[0].size()));
  RETURN_NIL;
END_BUILTIN(Val)

BUILTIN_FUNC(str, RunningProgram, ())
  RETURN_STR(theEseguibile);
END_BUILTIN(RunningProgram)

// la cartella del programma principale, assoluta e con la barra finale
BUILTIN_FUNC(str, WorkingPath, ())
  std::error_code ec;
  std::filesystem::path d=theSys.dirProgramma.empty()?".":theSys.dirProgramma;
  d=(std::filesystem::absolute(sistema::daIniziale(d.string()),ec)/"").lexically_normal();
  auto u=d.u8string();
  RETURN_STR(string(u.begin(),u.end()));
END_BUILTIN(WorkingPath)

END_NATIVE_MODULE

// --- il modulo nativo file (change modulo-file): import file, file.File, file.Open, file.Exist,
// file.Size. File di testo, aperti sempre in modo binario (su Windows nessuna traduzione di \n;
// in lettura \r\n si toglie a mano)

// un file: FILE* nullptr = chiuso. Il distruttore lo chiude (fclose scrive il buffer): un File
// dimenticato aperto si chiude quando il GC lo raccoglie, e comunque a fine programma
// un file di testo: su disco (FILE*) o in memoria (file.MemFile, change serializzazione: il testo in
// una stringa e la posizione di lettura). Una classe sola con le stesse operazioni, cosi' i metodi di
// File (Read, Write, Save, Retrieve...) valgono per tutti e due
// le due righe di fine del formato di Save (change fine-valore-e-file-cpl), le stesse del vecchio cpl
#define FINE_VALORE "*--*"
#define FINE_GRUPPO "*----*"
class fileObj: public obj, public conPadrone {
public:
  static constexpr const char* CHE="file";
  virtual genereCessione cessione() const override {return SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  FILE* f=nullptr;
  string nome;
  char modo=0;                                           // 'r', 'w', 'a'; 'b' = lettura e scrittura (MemFile); 0 = chiuso (MemFile)
  const bool memoria;                                    // un MemFile
  string testo;                                          // MemFile: il contenuto
  size_t pos=0;                                          // MemFile: la posizione di lettura
  long riga=0;                                           // le righe lette dall'apertura: i messaggi di Retrieve
  explicit fileObj(bool mem=false):memoria{mem}{if (mem) modo='b';}
  virtual ~fileObj(){chiudi();}
  bool aperto() const {return memoria?modo!=0:f!=nullptr;}
  bool leggibile() const {return aperto() && (modo=='r' || modo=='b');}
  bool scrivibile() const {return aperto() && modo!='r';}
  // gli stati (change istruzione-state): 0 Opened, 1 Closed, 2 Readable, 3 Writable
  bool inStato(int s) const {return s==0?aperto():s==1?!aperto():s==2?leggibile():scrivibile();}
  void chiudi(){
	if (memoria) {modo=0;return;}
	if (f!=nullptr) {fclose(f);f=nullptr;}
  }
  // niente piu' da leggere (su disco guarda avanti un carattere)
  bool fine(){
	if (memoria) return pos>=testo.size();
	int c=getc(f);
	if (c==EOF) return true;
	ungetc(c,f);
	return false;
  }
  // la riga seguente senza \n e senza un \r che lo precede; l'ultima anche senza \n. false alla fine
  bool leggiRiga(string& r){
	r.clear();
	if (fine()) return false;
	bool aCapo=false;
	if (memoria) {
	  size_t e=testo.find('\n',pos);
	  if (e==string::npos) {r.assign(testo,pos,string::npos);pos=testo.size();}
	  else {r.assign(testo,pos,e-pos);pos=e+1;aCapo=true;}
	} else {
	  int c;
	  while ((c=getc(f))!=EOF && c!='\n') r+=(char)c;
	  aCapo=c=='\n';
	}
	if (aCapo && !r.empty() && r.back()=='\r') r.pop_back();
	riga++;
	return true;
  }
  // la riga corrente e' t? Non avanza (change fine-valore-e-file-cpl). t comincia con '*', come nessun valore: le altre
  // righe costano un carattere guardato
  bool rigaUguale(const char* t){
	if (fine()) return false;
	string r;
	long prima=riga;
	if (memoria) {
	  if (testo[pos]!=t[0]) return false;
	  size_t p=pos;
	  leggiRiga(r);
	  pos=p;
	} else {
	  int c=getc(f);
	  ungetc(c,f);
	  if (c!=t[0]) return false;
	  fpos_t p;
	  if (fgetpos(f,&p)!=0) throw domain_error("Retrieve: "+nome+": cannot go back");
	  leggiRiga(r);
	  if (fsetpos(f,&p)!=0) throw domain_error("Retrieve: "+nome+": cannot go back");
	}
	riga=prima;
	return r==t;
  }
  // la prima riga del file, senza spostare la lettura (change intestazione-file); false su un file vuoto
  bool primaRiga(string& r){
	long prima=riga;
	bool letta;
	if (memoria) {
	  size_t p=pos;
	  pos=0;
	  letta=leggiRiga(r);
	  pos=p;
	} else {
	  fpos_t p;
	  if (fgetpos(f,&p)!=0 || fseek(f,0,SEEK_SET)!=0) throw domain_error("QueryHeader: "+nome+": cannot go back");
	  letta=leggiRiga(r);
	  if (fsetpos(f,&p)!=0) throw domain_error("QueryHeader: "+nome+": cannot go back");
	}
	riga=prima;
	return letta;
  }
  string leggiTutto(){
	string r;
	if (memoria) {r.assign(testo,pos,string::npos);pos=testo.size();}
	else {
	  char buf[8192];
	  size_t n;
	  while ((n=fread(buf,1,sizeof buf,f))>0) r.append(buf,n);
	}
	for (char c:r) if (c=='\n') riga++;
	return r;
  }
  void scrivi(const string& t){
	if (memoria) testo+=t;
	else fwrite(t.data(),1,t.size(),f);
  }
  virtual const obj* tipoDi() const override;
  virtual const char* nomeTipoMetodi() const override {return "File";}
  virtual void nomiDefiniti(vector<int>& n) const override;   // un MemFile: anche SetText e Text
  virtual string print() const override {
	intero(guscio);
	if (memoria) {
	  if (modo==0) return "<MemFile closed>";
	  if (modo=='b') return "<MemFile rw>";
	  return "<MemFile "+nome+" "+string(1,modo)+">";
	}
	if (f==nullptr) return "<File closed>";
	return "<File "+nome+" "+string(1,modo)+">";
  }
  virtual obj* load(int intern) override;
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["File"];
	assegnaNativo(t,memoria?"MemFile":"File",intern);
  }
};

// il tipo file.File: un tipo foglia come int (baseType), che chiamato senza argomenti crea un file
// chiuso al posto suo sulla pila. Un MemFile appartiene anche a File (ne e' un sottotipo)
class fileType: public baseType {
public:
  fileType():baseType("File"){}
  virtual void call(int cnt,interp& i) override {
	if (cnt!=0) throw domain_error("file.File: the constructor takes no parameters");
	i.stack[i.sp]=new fileObj();
  }
  virtual bool contieneValore(const obj* v,verifica& c) const override;
  virtual bool accettaSottotipo(const obj* s) const override;
  virtual obj* load(int intern) override;
};
// il tipo file.MemFile (change serializzazione): un file in memoria, sottotipo di file.File
class memFileType: public baseType {
public:
  memFileType():baseType("MemFile"){}
  virtual void call(int cnt,interp& i) override {
	if (cnt!=0) throw domain_error("file.MemFile: the constructor takes no parameters");
	i.stack[i.sp]=new fileObj(true);
  }
  virtual bool accettaSottotipo(const obj* s) const override;
  virtual obj* load(int intern) override;
};

// file.File.Opened (change istruzione-state): il tipo e lo stato, come statoType per le classi. Uno solo per tipo e stato
static const char* const nomiStatiFile[4]={"Opened","Closed","Readable","Writable"};
class statoFileType: public obj, public tipo {
public:
  const bool memoria;
  const int stato;
  statoFileType(bool m,int s):memoria{m},stato{s}{}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::STATO_FILE;}
  virtual bool contieneValore(const obj* v,verifica& c) const override;
  virtual bool accettaSottotipo(const obj* s) const override;
  virtual string print() const override {return string(memoria?"MemFile.":"File.")+nomiStatiFile[stato];}
};
static lockgc_ptr<statoFileType> theStatiFile[8];
static int statoFileDaNome(int intern){
  for(int k=0;k<4;k++) if (theStringIntern.get(intern)==nomiStatiFile[k]) return k;
  return -1;
}
static obj* tipoStatoFile(bool memoria,int intern){
  int k=statoFileDaNome(intern);
  if (k<0) throw domain_error(string("class file.")+(memoria?"MemFile":"File")+" has no state "+theStringIntern.get(intern));
  lockgc_ptr<statoFileType>& t=theStatiFile[k+(memoria?4:0)];
  if (t.get()==nullptr) t=lockgc_ptr<statoFileType>(new statoFileType(memoria,k));
  return t.get();
}
obj* fileType::load(int intern){return tipoStatoFile(false,intern);}
obj* memFileType::load(int intern){return tipoStatoFile(true,intern);}
lockgc_ptr<fileType> theFileType{new fileType()};
lockgc_ptr<memFileType> theMemFileType{new memFileType()};
const obj* fileObj::tipoDi() const {return memoria?(const obj*)theMemFileType.get():(const obj*)theFileType.get();}
bool fileType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  return v->tipoDi()==this || v->tipoDi()==theMemFileType.get();
}
static const statoFileType* comeStatoFile(const obj* s){
  const tipo* t=s->comeTipo();
  return t!=nullptr && t->genere()==genereTipo::STATO_FILE?static_cast<const statoFileType*>(s):nullptr;
}
bool fileType::accettaSottotipo(const obj* s) const {return s==this || s==theMemFileType.get() || comeStatoFile(s)!=nullptr;}
bool memFileType::accettaSottotipo(const obj* s) const {
  const statoFileType* f=comeStatoFile(s);
  return s==this || (f!=nullptr && f->memoria);
}
bool statoFileType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  if (v->tipoDi()!=theMemFileType.get() && (memoria || v->tipoDi()!=theFileType.get())) return false;
  return c.intp==nullptr || static_cast<const fileObj*>(v)->inStato(stato);
}
// Readable e Writable stanno in Opened; quelli di MemFile in quelli di File
bool statoFileType::accettaSottotipo(const obj* s) const {
  const statoFileType* f=comeStatoFile(s);
  return f!=nullptr && (f->memoria || !memoria) && (f->stato==stato || (stato==0 && f->stato>=2));
}

// i metodi: un MemFile cerca prima i suoi (SetText, Text), poi quelli di File
obj* fileObj::load(int intern){
  static tabellaMetodi& t=metodiNativi()["File"];
  if (memoria) {
	static tabellaMetodi& m=metodiNativi()["MemFile"];
	cppFunc* f=cercaMetodo(m,intern);
	if (f!=nullptr) return new metodoLegato(this,f);
	return caricaNativo(t,"MemFile",this,intern);
  }
  return caricaNativo(t,"File",this,intern);
}
void fileObj::nomiDefiniti(vector<int>& n) const {
  obj::nomiDefiniti(n);
  if (!memoria) return;
  for (auto& [nome,fabbrica]:metodiNativi()["MemFile"].fabbriche) n.push_back(theStringIntern.add(nome));
}

// il modo di fopen: un modo sbagliato e' un errore di programma, sempre un'eccezione
static const char* modoFile(const string& modo){
  if (modo=="r") return "rb";
  if (modo=="w") return "wb";
  if (modo=="a") return "ab";
  throw domain_error("Open: invalid mode: "+modo);
}

// il file aperto in lettura (o l'errore del metodo chi)
static fileObj* perLeggere(fileObj* s,const char* chi){
  if (!s->leggibile()) throw domain_error(string(chi)+": the file is not open for reading");
  return s;
}
static fileObj* perScrivere(fileObj* s,const char* chi){
  if (!s->scrivibile()) throw domain_error(string(chi)+": the file is not open for writing");
  return s;
}

// Save e Retrieve (change serializzazione): definiti piu' avanti, dopo le istanze
void salvaValore(fileObj* f,obj* v);
obj* rileggiValore(fileObj* f,const string& ipc="");

NATIVE_METHODS(File)
static const bool bi_puro=false;        // change funzioni-pure: I/O

BUILTIN_PROC(Open, (P_NOTSTR(name), P_NOTSTR_DEF(mode, "r")))
  if (self->aperto()) throw domain_error("Open: the file is already open");
  const char* m=modoFile(mode);
  if (self->memoria) {                                   // un MemFile: lo stesso, in memoria
	if (mode=="w") self->testo.clear();
	self->pos=0;
  } else {
	FILE* f=sistema::apri(name,m);                       // non passa ai programmi di os.Exec
	if (f==nullptr) throw domain_error("Open: cannot open "+name+": "+strerror(errno));
	self->f=f;
  }
  self->nome=name;
  self->modo=mode[0];
  self->riga=0;
END_BUILTIN(Open)

BUILTIN_PROC(Close, ())
  self->chiudi();
END_BUILTIN(Close)

// gli stati (change istruzione-state): f.Opened, anche state f.Opened e il tipo file.File.Opened
BUILTIN_FUNC(bool, get_Opened, ())
  RETURN_BOOL(self->inStato(0));
END_BUILTIN(get_Opened)

BUILTIN_FUNC(bool, get_Closed, ())
  RETURN_BOOL(self->inStato(1));
END_BUILTIN(get_Closed)

BUILTIN_FUNC(bool, get_Readable, ())
  RETURN_BOOL(self->inStato(2));
END_BUILTIN(get_Readable)

BUILTIN_FUNC(bool, get_Writable, ())
  RETURN_BOOL(self->inStato(3));
END_BUILTIN(get_Writable)

BUILTIN_FUNC(bool, Eof, ())
  RETURN_BOOL(perLeggere(self,"Eof")->fine());
END_BUILTIN(Eof)

// la riga seguente, senza \n e senza un \r che lo precede; l'ultima anche senza \n
BUILTIN_FUNC(str, Read, ())
  string r;
  if (!perLeggere(self,"Read")->leggiRiga(r)) throw domain_error("Read: end of file");
  RETURN_STR(r);
END_BUILTIN(Read)

// Read con il nome di Iterable (change iterable)
BUILTIN_FUNC(str, Next, ())
  string r;
  if (!perLeggere(self,"Next")->leggiRiga(r)) throw domain_error("Next: end of file");
  RETURN_STR(r);
END_BUILTIN(Next)

BUILTIN_FUNC(str, ReadAll, ())
  RETURN_STR(perLeggere(self,"ReadAll")->leggiTutto());
END_BUILTIN(ReadAll)

// va a capo, come nel vecchio cpl; con newline := false no (change write-a-capo)
BUILTIN_PROC(Write, (P_NOTSTR_DEF(text, ""), P_NOTBOOL_DEF(newline, true)))
  perScrivere(self,"Write")->scrivi(newline?text+"\n":text);
END_BUILTIN(Write)

BUILTIN_PROC(WriteLine, (P_NOTSTR(text)))
  perScrivere(self,"WriteLine")->scrivi(text+"\n");
END_BUILTIN(WriteLine)

// un valore serializzato (change serializzazione): scritto tutto insieme alla fine
BUILTIN_PROC(Save, (P_ANY(value)))
  salvaValore(perScrivere(self,"Save"),value);
END_BUILTIN(Save)

// sulla fine di un gruppo da' fallback e non avanza, finche' non si chiama RetrieveTerm
BUILTIN_FUNC(any, Retrieve, (P_ANY(fallback)))
  fileObj* f=perLeggere(self,"Retrieve");
  if (f->rigaUguale(FINE_GRUPPO)) return fallback;
  return rileggiValore(f);
END_BUILTIN(Retrieve)

BUILTIN_PROC(SaveTerm, ())
  perScrivere(self,"SaveTerm")->scrivi(string(FINE_GRUPPO)+"\n");
END_BUILTIN(SaveTerm)

BUILTIN_PROC(RetrieveTerm, ())
  fileObj* f=perLeggere(self,"RetrieveTerm");
  string r;
  if (!f->leggiRiga(r)) throw domain_error("RetrieveTerm: end of file");
  if (r!=FINE_GRUPPO)
	throw domain_error("RetrieveTerm: "+(f->memoria?string("MemFile"):f->nome)+":"+to_string(f->riga)+": '"+FINE_GRUPPO+"' expected");
END_BUILTIN(RetrieveTerm)

// l'intestazione di un file (change intestazione-file), la riga del vecchio cpl: * --- <nome> Vers. <major>.<minor>
#define INIZIO_INTESTAZIONE "* --- "
static bool leggiNumeroVersione(const string& t,int64_t& n){
  if (t.empty() || t.find_first_not_of("0123456789")!=string::npos) return false;
  errno=0;
  n=(int64_t)strtoll(t.c_str(),nullptr,10);
  return errno==0;
}
static bool leggiIntestazione(string s,string& header,int64_t& major,int64_t& minor){
  if (s.compare(0,3,"\xEF\xBB\xBF")==0) s.erase(0,3);      // il BOM del vecchio cpl
  const size_t inizio=strlen(INIZIO_INTESTAZIONE);
  if (s.compare(0,inizio,INIZIO_INTESTAZIONE)!=0) return false;
  size_t v=s.rfind(" Vers. "),p=s.rfind('.');              // l'ultimo: il nome puo' contenerlo
  if (v==string::npos || v<inizio || p<v+7) return false;
  if (!leggiNumeroVersione(s.substr(v+7,p-v-7),major) || !leggiNumeroVersione(s.substr(p+1),minor)) return false;
  header=s.substr(inizio,v-inizio);
  return true;
}

BUILTIN_PROC(SaveHeader, (P_NOTSTR_DEF(header, "Header"), P_NOTINT_DEF(major, 1), P_NOTINT_DEF(minor, 0)))
  fileObj* f=perScrivere(self,"SaveHeader");
  if (header.find_first_of("\r\n")!=string::npos) throw domain_error("SaveHeader: header contains a line break");
  if (major<0) throw domain_error("SaveHeader: major is negative");
  if (minor<0) throw domain_error("SaveHeader: minor is negative");
  f->scrivi(INIZIO_INTESTAZIONE+header+" Vers. "+to_string(major)+"."+to_string(minor)+"\n");
END_BUILTIN(SaveHeader)

// la riga corrente: il nome chiesto e una versione non piu' nuova di quella chiesta
BUILTIN_FUNC(bool, RetrieveHeader, (P_NOTSTR_DEF(header, "Header"), P_NOTINT_DEF(major, 1), P_NOTINT_DEF(minor, 0), P_NOTBOOL_DEF(raiseerror, true)))
  fileObj* f=perLeggere(self,"RetrieveHeader");
  string r,h,e;
  int64_t ma=0,mi=0;
  if (!f->leggiRiga(r)) {
	if (raiseerror) throw domain_error("RetrieveHeader: end of file");
	RETURN_BOOL(false);
  }
  if (!leggiIntestazione(r,h,ma,mi) || h!=header) e="wrong header: expected \""+header+"\"";
  else if (ma>major) e="wrong major version: "+to_string(ma)+", expected at most "+to_string(major);
  else if (ma==major && mi>minor)
	e="wrong minor version: "+to_string(ma)+"."+to_string(mi)+", expected at most "+to_string(major)+"."+to_string(minor);
  if (!e.empty() && raiseerror)
	throw domain_error("RetrieveHeader: "+(f->memoria?string("MemFile"):f->nome)+":"+to_string(f->riga)+": "+e);
  RETURN_BOOL(e.empty());
END_BUILTIN(RetrieveHeader)

// la prima riga del file, dovunque sia la lettura, che non si sposta
BUILTIN_FUNC(bool, QueryHeader, (P_REF_STR(header), P_REF_INT(major), P_REF_INT(minor)))
  fileObj* f=perLeggere(self,"QueryHeader");
  string r,h;
  int64_t ma=0,mi=0;
  if (!f->primaRiga(r) || !leggiIntestazione(r,h,ma,mi)) RETURN_BOOL(false);
  scriviRif(header,new strObj(h));
  scriviRif(major,nuovoInt(ma));
  scriviRif(minor,nuovoInt(mi));
  RETURN_BOOL(true);
END_BUILTIN(QueryHeader)

END_NATIVE_METHODS

// i metodi propri di MemFile (change serializzazione); gli altri sono quelli di File
NATIVE_METHODS(MemFile)
static const bool bi_puro=false;

// sostituisce il testo, apre in lettura e scrittura e riporta la lettura all'inizio
BUILTIN_PROC(SetText, (P_NOTSTR(text)))
  self->testo=text;
  self->pos=0;
  self->riga=0;
  self->modo='b';
  self->nome.clear();
END_BUILTIN(SetText)

// tutto il testo, anche a file chiuso
BUILTIN_FUNC(str, Text, ())
  RETURN_STR(self->testo);
END_BUILTIN(Text)

END_NATIVE_METHODS

// le funzioni che nel vecchio cpl stanno sia in file sia in os. ReadOnly: senza set (o nil) legge soltanto
#define FUNZIONI_FILE_E_OS \
BUILTIN_FUNC(bool, Delete, (P_NOTSTR(name))) \
  RETURN_BOOL(sistema::cancella(name)); \
END_BUILTIN(Delete) \
BUILTIN_FUNC(bool, Rename, (P_NOTSTR(oldname), P_NOTSTR(newname))) \
  RETURN_BOOL(sistema::rinomina(oldname,newname)); \
END_BUILTIN(Rename) \
BUILTIN_FUNC(bool, ReadOnly, (P_NOTSTR(name), P_BOOL(set))) \
  int r=sistema::solaLettura(name); \
  if (r<0) RETURN_NIL; \
  if (!set) RETURN_BOOL(r==1); \
  RETURN_BOOL(sistema::mettiSolaLettura(name,*set)); \
END_BUILTIN(ReadOnly)

// da UTC all'ora locale e ritorno; i millisecondi restano
static int64_t oraLocale(int64_t ms){
  int64_t resto=((ms%1000)+1000)%1000;
  time_t s=(time_t)((ms-resto)/1000);
  struct tm t;
#ifdef _WIN32
  if (localtime_s(&t,&s)!=0) return ms;
#else
  if (localtime_r(&s,&t)==nullptr) return ms;
#endif
  return (giorniDaCivile(t.tm_year+1900,t.tm_mon+1,t.tm_mday)*86400LL+t.tm_hour*3600+t.tm_min*60+t.tm_sec)*1000+resto;
}
static int64_t daOraLocale(int64_t ms){
  istanteDiviso p(ms);
  struct tm t;
  memset(&t,0,sizeof t);
  t.tm_year=(int)(p.anno-1900);
  t.tm_mon=p.mese-1;
  t.tm_mday=p.giorno;
  t.tm_sec=p.ms/1000%60;
  t.tm_min=p.ms/60000%60;
  t.tm_hour=p.ms/3600000;
  t.tm_isdst=-1;
  return (int64_t)mktime(&t)*1000+p.ms%1000;
}

NATIVE_MODULE(file)

// un File aperto, o nil se il sistema non apre il file (un modo sbagliato resta un errore)
BUILTIN_FUNC(File, Open, (P_NOTSTR(name), P_NOTSTR_DEF(mode, "r")))
  const char* m=modoFile(mode);
  FILE* f=sistema::apri(name,m);
  if (f==nullptr) RETURN_NIL;
  fileObj* o=new fileObj();
  o->f=f;
  o->nome=name;
  o->modo=mode[0];
  return o;
END_BUILTIN(Open)

// solo i file regolari: una directory non e' un file di testo
BUILTIN_FUNC(bool, Exist, (P_NOTSTR(name)))
  std::error_code ec;
  RETURN_BOOL(std::filesystem::is_regular_file(name,ec));
END_BUILTIN(Exist)

BUILTIN_FUNC(int, Size, (P_NOTSTR(name)))
  std::error_code ec;
  if (!std::filesystem::is_regular_file(name,ec)) RETURN_INT(-1);
  auto n=std::filesystem::file_size(name,ec);
  if (ec) RETURN_INT(-1);
  RETURN_INT((int64_t)n);                                 // un int a 64 bit: nessun limite pratico
END_BUILTIN(Size)

// il tipo: un nome del modulo che non e' un built-in, con la sua fabbrica
static const int theFileTipoRegistrato=(moduliNativi()["file"].push_back({"File",[]()->obj*{return theFileType.get();}}),1);
static const int theMemFileTipoRegistrato=(moduliNativi()["file"].push_back({"MemFile",[]()->obj*{return theMemFileType.get();}}),1);

FUNZIONI_FILE_E_OS

// le tre parti di un nome: insieme lo ridanno
BUILTIN_FUNC(str, Path, (P_NOTSTR(name)))
  string p,n,e;
  sistema::dividi(name,p,n,e);
  RETURN_STR(p);
END_BUILTIN(Path)

BUILTIN_FUNC(str, Name, (P_NOTSTR(name)))
  string p,n,e;
  sistema::dividi(name,p,n,e);
  RETURN_STR(n);
END_BUILTIN(Name)

BUILTIN_FUNC(str, Ext, (P_NOTSTR(name)))
  string p,n,e;
  sistema::dividi(name,p,n,e);
  RETURN_STR(e);
END_BUILTIN(Ext)

BUILTIN_FUNC(bool, Touch, (P_NOTSTR(name)))
  RETURN_BOOL(sistema::tocca(name));
END_BUILTIN(Touch)

// la data di modifica, nil se il file manca
BUILTIN_FUNC(datetime, Time, (P_NOTSTR(name), P_NOTBOOL_DEF(utc, false)))
  int64_t ms;
  if (!sistema::data(name,ms)) RETURN_NIL;
  return nuovoIstante("Time",utc?ms:oraLocale(ms));
END_BUILTIN(Time)

BUILTIN_FUNC(bool, SetTime, (P_NOTSTR(name), P_NOTDATETIME(time), P_NOTBOOL_DEF(utc, false)))
  RETURN_BOOL(sistema::mettiData(name,utc?time->ms:daOraLocale(time->ms)));
END_BUILTIN(SetTime)

static const int thePipeTipoRegistrato=(moduliNativi()["file"].push_back({"Pipe",[]()->obj*{return tipoPipe();}}),1);

END_NATIVE_MODULE

// --- il modulo socket (change modulo-socket): import socket, socket.Socket, socket.GetHost... Le chiamate di
// sistema stanno in rete.cpp, che non conosce l'interprete. Un uso sbagliato (stato, porta) e' un errore; cio' che
// dipende dalla rete da' false o nil, e il motivo e' in Error. Il distruttore chiude, come per un File
static const char* const nomiStatiSocket[4]={"Closed","Bound","Listening","Connected"};     // l'ordine di rete::statoPresa
class socketObj: public obj, public conPadrone {
public:
  static constexpr const char* CHE="socket";
  virtual genereCessione cessione() const override {return SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  unique_ptr<rete::presa> p{new rete::presa()};            // mai nullptr; un puntatore, cosi' si cede
  // gli stati: 0 Closed, 1 Bound, 2 Listening, 3 Connected; sempre uno solo
  bool inStato(int s) const {return (int)p->stato==s;}
  virtual const obj* tipoDi() const override;
  virtual const char* nomeTipoMetodi() const override {return "Socket";}
  virtual string print() const override {
	intero(guscio);
	switch (p->stato) {
	  case rete::LEGATA:   return "<Socket bound "+p->locale+":"+std::to_string(p->porta)+">";
	  case rete::ASCOLTA:  return "<Socket listening "+p->locale+":"+std::to_string(p->porta)+">";
	  case rete::CONNESSA: return "<Socket connected "+p->indirizzo+">";
	  default: return "<Socket closed>";
	}
  }
  virtual obj* load(int intern) override {
	static tabellaMetodi& t=metodiNativi()["Socket"];
	return caricaNativo(t,"Socket",this,intern);
  }
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["Socket"];
	assegnaNativo(t,"Socket",intern);
  }
};
class socketType: public baseType {
public:
  socketType():baseType("Socket"){}
  virtual void call(int cnt,interp& i) override {
	if (cnt!=0) throw domain_error("socket.Socket: the constructor takes no parameters");
	i.stack[i.sp]=new socketObj();
  }
  virtual bool accettaSottotipo(const obj* s) const override;
  virtual obj* load(int intern) override;
};
// socket.Socket.Connected: come statoFileType, ma gli stati si escludono, quindi nessuno e' sottotipo di un altro
class statoSocketType: public obj, public tipo {
public:
  const int stato;
  explicit statoSocketType(int s):stato{s}{}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::STATO_SOCKET;}
  virtual bool contieneValore(const obj* v,verifica& c) const override {
	if (v==(const obj*)theNil) return c.nilFoglia();
	if (v->tipoDi()!=(const obj*)theSocketType.get()) return false;
	return c.intp==nullptr || static_cast<const socketObj*>(v)->inStato(stato);
  }
  virtual bool accettaSottotipo(const obj* s) const override {return s==this;}
  virtual string print() const override {return string("Socket.")+nomiStatiSocket[stato];}
};
static lockgc_ptr<statoSocketType> theStatiSocket[4];
static int statoSocketDaNome(int intern){
  for(int k=0;k<4;k++) if (theStringIntern.get(intern)==nomiStatiSocket[k]) return k;
  return -1;
}
obj* socketType::load(int intern){
  int k=statoSocketDaNome(intern);
  if (k<0) throw domain_error("class socket.Socket has no state "+theStringIntern.get(intern));
  lockgc_ptr<statoSocketType>& t=theStatiSocket[k];
  if (t.get()==nullptr) t=lockgc_ptr<statoSocketType>(new statoSocketType(k));
  return t.get();
}
bool socketType::accettaSottotipo(const obj* s) const {
  const tipo* t=s->comeTipo();
  return s==this || (t!=nullptr && t->genere()==genereTipo::STATO_SOCKET);
}
lockgc_ptr<socketType> theSocketType{new socketType()};
const obj* socketObj::tipoDi() const {return (const obj*)theSocketType.get();}

// il socket nello stato k (o l'errore del metodo chi). verify ripete queste condizioni (condizioneSocket)
static rete::presa& socketIn(socketObj* s,int k,const char* chi){
  static const char* const manca[4]={"the socket is already open","the socket is not bound","the socket is not listening","the socket is not connected"};
  if (!s->inStato(k)) throw domain_error(string(chi)+": "+manca[k]);
  return *s->p;
}
static void portaValida(int64_t port,int64_t minima,const char* chi){
  if (port<minima || port>65535) throw domain_error(string(chi)+": invalid port: "+std::to_string(port));
}
// f riprovata una volta quando il processo ha troppi file aperti: i socket dimenticati aperti li chiude il GC, che
// guarda la memoria e non sa quanti sono
template<class F> static bool conRecupero(rete::presa& p,F f){
  if (f()) return true;
  if (!p.troppiAperti) return false;
  stdGC().collect();
  return f();
}
// il testo letto, nil se non c'e'
static obj* testoLetto(rete::esitoLettura e,string& r,const char* chi,const char* cosa){
  if (e==rete::TROPPO) throw domain_error(string(chi)+": the "+cosa+" is too long");
  if (e!=rete::LETTO) return theNil;
  return new strObj(r);
}

NATIVE_METHODS(Socket)
static const bool bi_puro=false;        // change funzioni-pure: I/O

BUILTIN_FUNC(bool, Bind, (P_NOTINT_DEF(port, 50001), P_NOTSTR_DEF(address, "127.0.0.1")))
  rete::presa& p=socketIn(self,rete::CHIUSA,"Bind");
  portaValida(port,0,"Bind");
  RETURN_BOOL(conRecupero(p,[&]{return p.lega((int)port,address);}));
END_BUILTIN(Bind)

BUILTIN_FUNC(bool, Listen, (P_NOTINT_DEF(conn, 1)))
  rete::presa& p=socketIn(self,rete::LEGATA,"Listen");
  if (conn<1) throw domain_error("Listen: conn is less than 1");
  RETURN_BOOL(p.ascolta(conn>65535?65535:(int)conn));
END_BUILTIN(Listen)

// il socket di chi chiama, nil se scade o non riesce
BUILTIN_FUNC(Socket, Accept, ())
  rete::presa& p=socketIn(self,rete::ASCOLTA,"Accept");
  lockgc_ptr<socketObj> n(new socketObj());                // conRecupero puo' far girare il GC
  if (!conRecupero(p,[&]{return p.accetta(*n->p);})) RETURN_NIL;
  return n.get();
END_BUILTIN(Accept)

BUILTIN_FUNC(bool, Connect, (P_NOTSTR(server), P_NOTINT_DEF(port, 50001)))
  rete::presa& p=socketIn(self,rete::CHIUSA,"Connect");
  portaValida(port,1,"Connect");
  RETURN_BOOL(conRecupero(p,[&]{return p.connetti(server,(int)port);}));
END_BUILTIN(Connect)

// i messaggi del vecchio cpl: il testo e un byte 0
BUILTIN_FUNC(bool, Send, (P_NOTSTR(data)))
  rete::presa& p=socketIn(self,rete::CONNESSA,"Send");
  if (data.find('\0')!=string::npos) throw domain_error("Send: the text contains a 0 character");
  RETURN_BOOL(p.scrivi(data+'\0'));
END_BUILTIN(Send)

// len: al massimo quanti caratteri; il resto del messaggio e' perso, come nel vecchio cpl
BUILTIN_FUNC(str, Recv, (P_INT(len)))
  rete::presa& p=socketIn(self,rete::CONNESSA,"Recv");
  if (len && *len<0) throw domain_error("Recv: len is negative");
  string r;
  rete::esitoLettura e=p.leggiFino('\0',r);
  if (e==rete::LETTO && len) r=cpl2::testo::Left(r,*len);
  return testoLetto(e,r,"Recv","message");
END_BUILTIN(Recv)

BUILTIN_FUNC(bool, Write, (P_NOTSTR_DEF(text, ""), P_NOTBOOL_DEF(newline, true)))
  RETURN_BOOL(socketIn(self,rete::CONNESSA,"Write").scrivi(newline?text+"\n":text));
END_BUILTIN(Write)

BUILTIN_FUNC(str, ReadLine, ())
  rete::presa& p=socketIn(self,rete::CONNESSA,"ReadLine");
  string r;
  rete::esitoLettura e=p.leggiFino('\n',r);
  if (!r.empty() && r.back()=='\r') r.pop_back();
  return testoLetto(e,r,"ReadLine","line");
END_BUILTIN(ReadLine)

// count byte, non caratteri: i protocolli contano in byte
BUILTIN_FUNC(str, Read, (P_NOTINT(count)))
  rete::presa& p=socketIn(self,rete::CONNESSA,"Read");
  if (count<0) throw domain_error("Read: count is negative");
  string r;
  rete::esitoLettura e=p.leggiBytes((size_t)count,r);
  return testoLetto(e,r,"Read","text");
END_BUILTIN(Read)

BUILTIN_FUNC(str, ReadAll, ())
  rete::presa& p=socketIn(self,rete::CONNESSA,"ReadAll");
  string r;
  rete::esitoLettura e=p.leggiTutto(r);
  return testoLetto(e,r,"ReadAll","text");
END_BUILTIN(ReadAll)

BUILTIN_PROC(Close, ())
  self->p->chiudi();
END_BUILTIN(Close)

BUILTIN_PROC(SetTimeout, (P_NOTINT(milliseconds)))
  if (milliseconds<0) throw domain_error("SetTimeout: milliseconds is negative");
  self->p->limite=milliseconds;
END_BUILTIN(SetTimeout)

BUILTIN_FUNC(bool, get_TimedOut, ())
  RETURN_BOOL(self->p->scaduto);
END_BUILTIN(get_TimedOut)

BUILTIN_FUNC(str, get_Error, ())
  RETURN_STR(self->p->errore);
END_BUILTIN(get_Error)

BUILTIN_FUNC(str, get_Addr, ())
  RETURN_STR(self->p->indirizzo);
END_BUILTIN(get_Addr)

BUILTIN_FUNC(int, get_Port, ())
  RETURN_INT(self->p->porta);
END_BUILTIN(get_Port)

BUILTIN_FUNC(bool, get_Closed, ())
  RETURN_BOOL(self->inStato(0));
END_BUILTIN(get_Closed)

BUILTIN_FUNC(bool, get_Bound, ())
  RETURN_BOOL(self->inStato(1));
END_BUILTIN(get_Bound)

BUILTIN_FUNC(bool, get_Listening, ())
  RETURN_BOOL(self->inStato(2));
END_BUILTIN(get_Listening)

BUILTIN_FUNC(bool, get_Connected, ())
  RETURN_BOOL(self->inStato(3));
END_BUILTIN(get_Connected)

END_NATIVE_METHODS

NATIVE_MODULE(socket)

BUILTIN_FUNC(str, GetHost, ())
  string r=rete::nomeMacchina();
  if (r.empty()) RETURN_NIL;
  RETURN_STR(r);
END_BUILTIN(GetHost)

BUILTIN_FUNC(str, GetHostByName, (P_NOTSTR(name)))
  string r=rete::indirizzoDi(name);
  if (r.empty()) RETURN_NIL;
  RETURN_STR(r);
END_BUILTIN(GetHostByName)

BUILTIN_FUNC(str, GetHostByAddr, (P_NOTSTR(addr)))
  string r=rete::nomeDi(addr);
  if (r.empty()) RETURN_NIL;
  RETURN_STR(r);
END_BUILTIN(GetHostByAddr)

static const int theSocketTipoRegistrato=(moduliNativi()["socket"].push_back({"Socket",[]()->obj*{return theSocketType.get();}}),1);

END_NATIVE_MODULE

// --- il modulo zip (change modulo-zip): import zip, zip.Zip, zip.Open... I byte stanno in archivio.cpp, che non conosce
// l'interprete. Un uso sbagliato (stato, modo, livello) e' un errore; cio' che dipende dall'archivio o dal disco da' false o
// nil, e il motivo e' in Error. Il distruttore chiude, completando le scritture, come per un File
class zipObj: public obj, public conPadrone {
public:
  static constexpr const char* CHE="archive";
  virtual genereCessione cessione() const override {return SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  unique_ptr<archivi::archivio> tenuto{new archivi::archivio()};   // mai nullptr; un puntatore, cosi' si cede
  // gli stati, come fileObj: 0 Opened, 1 Closed, 2 Readable, 3 Writable
  bool inStato(int s) const {const archivi::archivio& a=*tenuto;return s==0?a.modo!=0:s==1?a.modo==0:s==2?a.leggibile():a.scrivibile();}
  virtual const obj* tipoDi() const override;
  virtual const char* nomeTipoMetodi() const override {return "Zip";}
  virtual string print() const override {intero(guscio);const archivi::archivio& a=*tenuto;return a.modo==0?"<Zip closed>":"<Zip "+a.nome+" "+string(1,a.modo)+">";}
  virtual obj* load(int intern) override {
	static tabellaMetodi& t=metodiNativi()["Zip"];
	return caricaNativo(t,"Zip",this,intern);
  }
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["Zip"];
	assegnaNativo(t,"Zip",intern);
  }
  virtual obj* slice(const obj* idx) override;             // z["nome"]: un MemFile in lettura
  virtual void storeslice(obj*,obj*) override {throw domain_error("zip: the files of an archive cannot be assigned: use CompressFile");}
};
class zipType: public baseType {
public:
  zipType():baseType("Zip"){}
  virtual void call(int cnt,interp& i) override {
	if (cnt!=0) throw domain_error("zip.Zip: the constructor takes no parameters");
	i.stack[i.sp]=new zipObj();
  }
  virtual bool accettaSottotipo(const obj* s) const override;
  virtual obj* load(int intern) override;
};
// zip.Zip.Readable: come statoFileType
class statoZipType: public obj, public tipo {
public:
  const int stato;
  explicit statoZipType(int s):stato{s}{}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::STATO_ZIP;}
  virtual bool contieneValore(const obj* v,verifica& c) const override {
	if (v==(const obj*)theNil) return c.nilFoglia();
	if (v->tipoDi()!=(const obj*)theZipType.get()) return false;
	return c.intp==nullptr || static_cast<const zipObj*>(v)->inStato(stato);
  }
  virtual bool accettaSottotipo(const obj* s) const override {    // Readable e Writable stanno in Opened
	const tipo* t=s->comeTipo();
	return s==this || (stato==0 && t!=nullptr && t->genere()==genereTipo::STATO_ZIP && static_cast<const statoZipType*>(s)->stato>=2);
  }
  virtual string print() const override {return string("Zip.")+nomiStatiFile[stato];}
};
static lockgc_ptr<statoZipType> theStatiZip[4];
obj* zipType::load(int intern){
  int k=statoFileDaNome(intern);
  if (k<0) throw domain_error("class zip.Zip has no state "+theStringIntern.get(intern));
  lockgc_ptr<statoZipType>& t=theStatiZip[k];
  if (t.get()==nullptr) t=lockgc_ptr<statoZipType>(new statoZipType(k));
  return t.get();
}
bool zipType::accettaSottotipo(const obj* s) const {
  const tipo* t=s->comeTipo();
  return s==this || (t!=nullptr && t->genere()==genereTipo::STATO_ZIP);
}
lockgc_ptr<zipType> theZipType{new zipType()};
const obj* zipObj::tipoDi() const {return (const obj*)theZipType.get();}

// l'archivio aperto in lettura, o in scrittura (o l'errore del metodo chi). verify ripete queste condizioni (condizioneFile)
static archivi::archivio& zipLeggere(zipObj* z,const char* chi){
  if (!mio(z)->tenuto->leggibile()) throw domain_error(string(chi)+": the archive is not open for reading");
  return *z->tenuto;
}
static archivi::archivio& zipScrivere(zipObj* z,const char* chi){
  if (!mio(z)->tenuto->scrivibile()) throw domain_error(string(chi)+": the archive is not open for writing");
  return *z->tenuto;
}
// troppi file aperti: quelli dimenticati aperti li chiude il GC (come conRecupero)
static bool zipApri(archivi::archivio& a,const string& name,const string& mode){
  if (mode!="r" && mode!="w" && mode!="a" && mode!="x") throw domain_error("Open: invalid mode: "+mode);
  if (a.modo!=0) throw domain_error("Open: the archive is already open");
  if (a.apri(name,mode[0])) return true;
  if (!a.troppiAperti) return false;
  stdGC().collect();
  return a.apri(name,mode[0]);
}
static int zipLivello(int64_t livello,const char* chi){
  if (livello< -1 || livello>9) throw domain_error(string(chi)+": compression_level is not between -1 and 9: "+std::to_string(livello));
  return (int)livello;
}
// i nomi di un parametro array[str]. Senza -c un array aperto con dentro altro si marca lo stesso: qui si guarda
static vector<string> zipNomi(arrayObj* a,const char* chi){
  vector<string> r;
  if (a==nullptr) return r;
  for (obj* o:a->elementi()) {
	const strObj* s=dynamic_cast<const strObj*>(o);
	if (s==nullptr) throw domain_error(string(chi)+": files: value "+o->print()+" is not compatible with type str");
	r.push_back(s->value);
  }
  return r;
}
// il contenuto della voce v come file.MemFile in lettura. Il GC conta gli oggetti e non i byte: dopo tanti byte letti una
// raccolta si chiede, altrimenti un for each su un archivio grande terrebbe in memoria tutto. Chi chiama tiene lo Zip sulla pila
static obj* zipInMemoria(zipObj* z,size_t v){
  static thread_local size_t letti=0;
  if (letti>((size_t)64<<20)) {letti=0;stdGC().collect();}
  string t;
  if (!z->tenuto->leggi(v,t)) throw domain_error("zip: "+z->tenuto->errore);
  letti+=t.size();
  fileObj* f=new fileObj(true);
  f->testo.swap(t);
  f->nome=z->tenuto->nomeVoce(v);
  f->modo='r';
  return f;
}
obj* zipObj::slice(const obj* idx){
  const strObj* s=dynamic_cast<const strObj*>(idx);
  if (s==nullptr) throw domain_error("zip: the name of a file is not a string: "+idx->print());
  archivi::archivio& x=zipLeggere(this,"zip");
  int64_t v=x.trova(s->value);
  if (v<0) throw domain_error("zip: "+x.errore);
  return zipInMemoria(this,(size_t)v);
}
// for each f, nome in z: i file nell'ordine dell'archivio, senza le cartelle
class archivioIter: public iterObj {
  zipObj* z;
  size_t pos=0;
public:
  explicit archivioIter(zipObj* zz):z{zz}{}
  virtual void trace(Tracer& t) override {t(z);}
  virtual bool next(obj*& valore,obj*& chiave,interp& i) override;
};
bool archivioIter::next(obj*& valore,obj*& chiave,interp&){
  archivi::archivio& a=zipLeggere(z,"for each");
  if (!a.indice()) throw domain_error("for each: "+a.errore);
  while (pos<a.voci() && archivi::archivio::cartella(a.nomeVoce(pos))) pos++;
  if (pos>=a.voci()) return false;
  valore=zipInMemoria(z,pos);
  if (nomeChiave>=0) {
	lockgc_ptr<obj> tieni;
	tieni=valore;
	chiave=new strObj(a.nomeVoce(pos));
  }
  pos++;
  return true;
}
iterObj* nuovoArchivioIter(obj* o){
  zipObj* z=dynamic_cast<zipObj*>(o);
  if (z==nullptr) return nullptr;
  zipLeggere(z,"for each");
  return new archivioIter(z);
}
// la destinazione di ExtractFile e OpenFile: save_as, o la sola ultima parte del nome, che non esce dalla directory corrente
static bool zipEstrai(archivi::archivio& a,const string& name,const optional<string>& save_as,bool touch,int64_t& v,string& dove){
  v=a.trova(name);
  if (v<0) return false;
  dove=save_as?*save_as:archivi::ultimaParte(name);
  if (!save_as && (dove.empty() || dove=="." || dove=="..")) {a.errore="invalid name: "+name;return false;}
  return a.estrai((size_t)v,dove,touch);
}

NATIVE_METHODS(Zip)
static const bool bi_puro=false;        // change funzioni-pure: I/O

BUILTIN_FUNC(bool, Open, (P_NOTSTR(name), P_NOTSTR_DEF(mode, "r")))
  RETURN_BOOL(zipApri((*self->tenuto),name,mode));
END_BUILTIN(Open)

BUILTIN_FUNC(bool, Close, ())
  RETURN_BOOL(self->tenuto->chiudi());
END_BUILTIN(Close)

BUILTIN_FUNC(bool, ExtractFile, (P_NOTSTR(name), P_STR(save_as), P_NOTBOOL_DEF(touch, false), P_REF_INT(crc32)))
  archivi::archivio& a=zipLeggere(self,"ExtractFile");
  int64_t v;
  string dove;
  uint32_t c;
  if (!zipEstrai(a,name,save_as,touch,v,dove)) RETURN_BOOL(false);
  if (crc32!=nullptr && a.crc((size_t)v,c)) scriviRif(crc32,nuovoInt((int64_t)c));
  RETURN_BOOL(true);
END_BUILTIN(ExtractFile)

BUILTIN_FUNC(bool, Extract, (P_NOTSTR_DEF(root, "."), P_ARRAY_STR(files), P_NOTBOOL_DEF(keep_relative_path, true), P_NOTBOOL_DEF(touch, false), P_NOTBOOL_DEF(unsafe, false)))
  archivi::archivio& a=zipLeggere(self,"Extract");
  vector<string> quali=zipNomi(files,"Extract");
  RETURN_BOOL(a.estraiTutto(root,files!=nullptr?&quali:nullptr,keep_relative_path,touch,unsafe));
END_BUILTIN(Extract)

// un File in lettura sul file estratto, nil se non riesce
BUILTIN_FUNC(File, OpenFile, (P_NOTSTR(name), P_STR(save_as), P_NOTBOOL_DEF(touch, false)))
  archivi::archivio& a=zipLeggere(self,"OpenFile");
  int64_t v;
  string dove;
  if (!zipEstrai(a,name,save_as,touch,v,dove)) RETURN_NIL;
  FILE* f=sistema::apri(dove,"rb");
  if (f==nullptr) {a.errore="cannot open "+dove+": "+strerror(errno);RETURN_NIL;}
  fileObj* o=new fileObj();
  o->f=f;
  o->nome=dove;
  o->modo='r';
  return o;
END_BUILTIN(OpenFile)

BUILTIN_FUNC(bool, Has, (P_NOTSTR(name)))
  RETURN_BOOL(zipLeggere(self,"Has").trova(name)>=0);
END_BUILTIN(Has)

BUILTIN_FUNC(array_str, Dir, (P_NOTBOOL_DEF(files, true), P_NOTBOOL_DEF(dirs, false)))
  archivi::archivio& a=zipLeggere(self,"Dir");
  if (!a.indice()) throw domain_error("Dir: "+a.errore);
  lockgc_ptr<arrayObj> r(new arrayObj());
  for (size_t i=0;i<a.voci();i++) {
	string n=a.nomeVoce(i);
	if (archivi::archivio::cartella(n)?dirs:files) r->append(new strObj(n));
  }
  return r.get();
END_BUILTIN(Dir)

BUILTIN_FUNC(bool, CompressFile, (P_NOTSTR(name), P_STR(store_as), P_NOTINT_DEF(compression_level, -1)))
  archivi::archivio& a=zipScrivere(self,"CompressFile");
  int l=zipLivello(compression_level,"CompressFile");
  RETURN_BOOL(a.aggiungi(name,store_as?*store_as:archivi::ultimaParte(name),l));
END_BUILTIN(CompressFile)

BUILTIN_FUNC(bool, Compress, (P_STR(dir), P_NOTSTR_DEF(filter, "*"), P_ARRAY_STR(files), P_NOTBOOL_DEF(recursive, true), P_NOTBOOL_DEF(store_empty_dir, false), P_NOTBOOL_DEF(keep_relative_path, true), P_NOTSTR_DEF(prefix_path, ""), P_NOTINT_DEF(compression_level, -1)))
  archivi::archivio& a=zipScrivere(self,"Compress");
  int l=zipLivello(compression_level,"Compress");
  vector<string> altri=zipNomi(files,"Compress");
  RETURN_BOOL(a.aggiungiTutto(dir?&*dir:nullptr,filter,altri,recursive,store_empty_dir,keep_relative_path,prefix_path,l));
END_BUILTIN(Compress)

BUILTIN_FUNC(str, get_Name, ())
  RETURN_STR(self->tenuto->nome);
END_BUILTIN(get_Name)

BUILTIN_FUNC(str, get_Mode, ())
  RETURN_STR(self->tenuto->modo==0?string():string(1,self->tenuto->modo));
END_BUILTIN(get_Mode)

BUILTIN_FUNC(str, get_Error, ())
  RETURN_STR(self->tenuto->errore);
END_BUILTIN(get_Error)

BUILTIN_FUNC(bool, get_Opened, ())
  RETURN_BOOL(self->inStato(0));
END_BUILTIN(get_Opened)

BUILTIN_FUNC(bool, get_Closed, ())
  RETURN_BOOL(self->inStato(1));
END_BUILTIN(get_Closed)

BUILTIN_FUNC(bool, get_Readable, ())
  RETURN_BOOL(self->inStato(2));
END_BUILTIN(get_Readable)

BUILTIN_FUNC(bool, get_Writable, ())
  RETURN_BOOL(self->inStato(3));
END_BUILTIN(get_Writable)

END_NATIVE_METHODS

NATIVE_MODULE(zip)

// uno Zip aperto, o nil (un modo sbagliato resta un errore)
BUILTIN_FUNC(Zip, Open, (P_NOTSTR(name), P_NOTSTR_DEF(mode, "r")))
  lockgc_ptr<zipObj> z(new zipObj());                      // zipApri puo' far girare il GC
  if (!zipApri(*z->tenuto,name,mode)) RETURN_NIL;
  return z.get();
END_BUILTIN(Open)

BUILTIN_FUNC(int, Crc32, (P_NOTSTR(name)))
  uint32_t c;
  if (!archivi::crcFile(name,c)) RETURN_NIL;
  RETURN_INT((int64_t)c);
END_BUILTIN(Crc32)

// il tipo e le costanti dei modi, con i nomi del vecchio cpl
static const int theZipNomi=(
  moduliNativi()["zip"].push_back({"Zip",[]()->obj*{return theZipType.get();}}),
  moduliNativi()["zip"].push_back({"EXTRACT_FROM_ZIP",[]()->obj*{return new strObj("r");}}),
  moduliNativi()["zip"].push_back({"CREATE_NEW_ZIP",[]()->obj*{return new strObj("w");}}),
  moduliNativi()["zip"].push_back({"APPEND_TO_ZIP",[]()->obj*{return new strObj("a");}}),
  moduliNativi()["zip"].push_back({"CREATE_ZIP_AT_END",[]()->obj*{return new strObj("x");}}),
  1);

END_NATIVE_MODULE

// --- file.Pipe e il modulo os (change modulo-os). Le chiamate al sistema stanno in sistema.cpp, che non conosce
// l'interprete. Un uso sbagliato (stato, argomenti) e' un errore; cio' che dipende dal sistema da' false o nil, e il motivo
// e' in os.Error(). Il distruttore di un Pipe lo chiude, come per un File
class pipeObj: public obj, public conPadrone {
public:
  static constexpr const char* CHE="pipe";
  virtual genereCessione cessione() const override {return SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  unique_ptr<sistema::canale> tenuto{new sistema::canale()};       // mai nullptr; lo indica anche il suo gruppo
  // gli stati, come fileObj: 0 Opened, 1 Closed, 2 Readable, 3 Writable
  bool inStato(int s) const {
	const sistema::canale& c=*tenuto;
	return s==0?c.stato!=c.CHIUSO:s==1?c.stato==c.CHIUSO:s==2?c.stato==c.LEGGE:c.stato==c.SCRIVE;
  }
  virtual const obj* tipoDi() const override;
  virtual const char* nomeTipoMetodi() const override {return "Pipe";}
  virtual string print() const override {intero(guscio);const sistema::canale& c=*tenuto;return c.stato==c.CHIUSO?"<Pipe closed>":c.stato==c.LEGGE?"<Pipe r>":"<Pipe w>";}
  virtual obj* load(int intern) override {
	static tabellaMetodi& t=metodiNativi()["Pipe"];
	return caricaNativo(t,"Pipe",this,intern);
  }
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["Pipe"];
	assegnaNativo(t,"Pipe",intern);
  }
};
class pipeType: public baseType {
public:
  pipeType():baseType("Pipe"){}
  virtual void call(int cnt,interp& i) override {
	if (cnt!=0) throw domain_error("file.Pipe: the constructor takes no parameters");
	i.stack[i.sp]=new pipeObj();
  }
  virtual bool accettaSottotipo(const obj* s) const override;
  virtual obj* load(int intern) override;
};
// file.Pipe.Readable: come statoZipType
class statoPipeType: public obj, public tipo {
public:
  const int stato;
  explicit statoPipeType(int s):stato{s}{}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::STATO_PIPE;}
  virtual bool contieneValore(const obj* v,verifica& c) const override {
	if (v==(const obj*)theNil) return c.nilFoglia();
	if (v->tipoDi()!=(const obj*)thePipeType.get()) return false;
	return c.intp==nullptr || static_cast<const pipeObj*>(v)->inStato(stato);
  }
  virtual bool accettaSottotipo(const obj* s) const override {
	const tipo* t=s->comeTipo();
	return s==this || (stato==0 && t!=nullptr && t->genere()==genereTipo::STATO_PIPE && static_cast<const statoPipeType*>(s)->stato>=2);
  }
  virtual string print() const override {return string("Pipe.")+nomiStatiFile[stato];}
};
static lockgc_ptr<statoPipeType> theStatiPipe[4];
obj* pipeType::load(int intern){
  int k=statoFileDaNome(intern);
  if (k<0) throw domain_error("class file.Pipe has no state "+theStringIntern.get(intern));
  lockgc_ptr<statoPipeType>& t=theStatiPipe[k];
  if (t.get()==nullptr) t=lockgc_ptr<statoPipeType>(new statoPipeType(k));
  return t.get();
}
bool pipeType::accettaSottotipo(const obj* s) const {
  const tipo* t=s->comeTipo();
  return s==this || (t!=nullptr && t->genere()==genereTipo::STATO_PIPE);
}
lockgc_ptr<pipeType> thePipeType{new pipeType()};
const obj* pipeObj::tipoDi() const {return (const obj*)thePipeType.get();}
obj* tipoPipe(){return (obj*)thePipeType.get();}
obj* tipoCanale(){
  orType* t=new orType();
  t->addAltType((obj*)thePipeType.get());
  t->addAltType((obj*)theFileType.get());
  return t;
}

// il canale nello stato giusto (o l'errore del metodo chi). verify ripete queste condizioni (condizioneFile)
static sistema::canale& pipeLeggere(pipeObj* p,const char* chi){
  if (!p->inStato(2)) throw domain_error(string(chi)+": the pipe is not open for reading");
  return *p->tenuto;
}
static void pipeScrivere(pipeObj* p,const char* chi,const string& t){
  if (!p->inStato(3)) throw domain_error(string(chi)+": the pipe is not open for writing");
  sistema::esito r=p->tenuto->scrivi(t);
  if (r==sistema::FINITO) throw domain_error(string(chi)+": the program is no longer reading");
  if (r==sistema::NO) throw domain_error(string(chi)+": "+sistema::errore);
}

NATIVE_METHODS(Pipe)
static const bool bi_puro=false;        // change funzioni-pure: I/O

// dice soltanto se e' aperto, come nel vecchio cpl: lo apre os.Exec
BUILTIN_FUNC(bool, Open, ())
  RETURN_BOOL(self->inStato(0));
END_BUILTIN(Open)

BUILTIN_PROC(Close, ())
  self->tenuto->chiudi();
END_BUILTIN(Close)

// aspetta finche' non arriva qualcosa o il programma non chiude
BUILTIN_FUNC(bool, Eof, ())
  bool si=false;
  if (pipeLeggere(self,"Eof").fine(si)==sistema::NO) throw domain_error("Eof: "+sistema::errore);
  RETURN_BOOL(si);
END_BUILTIN(Eof)

static obj* pipeRiga(pipeObj* p,const char* chi){
  string r;
  sistema::esito e=pipeLeggere(p,chi).riga(r);
  if (e==sistema::FINITO) throw domain_error(string(chi)+": end of file");
  if (e==sistema::NO) throw domain_error(string(chi)+": "+sistema::errore);
  return new strObj(r);
}
BUILTIN_FUNC(str, Read, ())
  return pipeRiga(self,"Read");
END_BUILTIN(Read)

BUILTIN_FUNC(str, Next, ())
  return pipeRiga(self,"Next");
END_BUILTIN(Next)

BUILTIN_FUNC(str, ReadAll, ())
  string r;
  if (pipeLeggere(self,"ReadAll").tutto(r)==sistema::NO) throw domain_error("ReadAll: "+sistema::errore);
  RETURN_STR(r);
END_BUILTIN(ReadAll)

// va a capo, come Write di File
BUILTIN_PROC(Write, (P_NOTSTR_DEF(data, ""), P_NOTBOOL_DEF(newline, true)))
  pipeScrivere(self,"Write",newline?data+"\n":data);
END_BUILTIN(Write)

BUILTIN_PROC(WriteLine, (P_NOTSTR_DEF(data, "")))
  pipeScrivere(self,"WriteLine",data+"\n");
END_BUILTIN(WriteLine)

BUILTIN_FUNC(bool, get_Opened, ())
  RETURN_BOOL(self->inStato(0));
END_BUILTIN(get_Opened)

BUILTIN_FUNC(bool, get_Closed, ())
  RETURN_BOOL(self->inStato(1));
END_BUILTIN(get_Closed)

BUILTIN_FUNC(bool, get_Readable, ())
  RETURN_BOOL(self->inStato(2));
END_BUILTIN(get_Readable)

BUILTIN_FUNC(bool, get_Writable, ())
  RETURN_BOOL(self->inStato(3));
END_BUILTIN(get_Writable)

END_NATIVE_METHODS

// un ingresso o un'uscita di os.Exec: niente, un Pipe o un File
static void capoDi(obj* o,const char* nome,bool ingresso,sistema::capo& c){
  if (o==(obj*)theNil) return;
  string chi=string("Exec: ")+nome+": ";
  if (pipeObj* p=dynamic_cast<pipeObj*>(o)) {
	mio(p);
	if (p->inStato(3) || (!ingresso && p->inStato(2))) throw domain_error(chi+"the pipe is already open");
	c.c=p->tenuto.get();
	return;
  }
  fileObj* f=mio(static_cast<fileObj*>(o));
  if (f->memoria) throw domain_error(chi+"a MemFile cannot be used by another program");
  if (ingresso && !f->leggibile()) throw domain_error(chi+"the file is not open for reading");
  if (!ingresso && !f->scrivibile()) throw domain_error(chi+"the file is not open for writing");
  c.f=f->f;
}
// i nomi trovati da Dir, marcati array[str]
static arrayObj* nomiTrovati(const vector<string>& v){
  lockgc_ptr<arrayObj> r(new arrayObj());
  r->marca(new arrayType(theStrType.get()));
  for (const string& s:v) r->append(new strObj(s));
  return r.get();                                          // chi chiama non alloca prima di averlo messo al sicuro
}

NATIVE_MODULE(os)
FUNZIONI_FILE_E_OS

// anche una cartella (file.Exist solo un file)
BUILTIN_FUNC(bool, Exist, (P_NOTSTR(name)))
  RETURN_BOOL(sistema::esiste(name));
END_BUILTIN(Exist)

BUILTIN_FUNC(bool, IsDir, (P_NOTSTR(name)))
  RETURN_BOOL(sistema::cartella(name));
END_BUILTIN(IsDir)

BUILTIN_FUNC(bool, IsLink, (P_NOTSTR(name)))              // change tui-menu
  RETURN_BOOL(sistema::collegamento(name));
END_BUILTIN(IsLink)

BUILTIN_FUNC(bool, Copy, (P_NOTSTR(f1), P_NOTSTR(f2)))
  RETURN_BOOL(sistema::copia(f1,f2));
END_BUILTIN(Copy)

BUILTIN_FUNC(bool, Move, (P_NOTSTR(f1), P_NOTSTR(f2)))
  RETURN_BOOL(sistema::sposta(f1,f2));
END_BUILTIN(Move)

BUILTIN_FUNC(bool, Md, (P_NOTSTR(dir)))
  RETURN_BOOL(sistema::creaCartella(dir));
END_BUILTIN(Md)

BUILTIN_FUNC(bool, Rd, (P_NOTSTR(dir)))
  RETURN_BOOL(sistema::togliCartella(dir));
END_BUILTIN(Rd)

// senza dir la cartella corrente, con dir la cambia
BUILTIN_FUNC(any, Cd, (P_STR(dir)))
  if (dir) RETURN_BOOL(sistema::cambiaCorrente(*dir));
  string d;
  if (!sistema::corrente(d)) RETURN_NIL;
  RETURN_STR(d);
END_BUILTIN(Cd)

// split: un dict con files e dirs, altrimenti un array solo
BUILTIN_FUNC(any, Dir, (P_NOTSTR_DEF(name, "*"), P_NOTBOOL_DEF(files, true), P_NOTBOOL_DEF(dirs, true), P_NOTBOOL_DEF(split, false)))
  vector<string> f,d;
  if (!sistema::elenca(name,f,d)) RETURN_NIL;
  if (!files) f.clear();
  if (!dirs) d.clear();
  if (split) {
	lockgc_ptr<dictObj> r(new dictObj());
	r->storekey("files",nomiTrovati(f));
	r->storekey("dirs",nomiTrovati(d));
	return r.get();
  }
  f.insert(f.end(),d.begin(),d.end());
  std::sort(f.begin(),f.end());
  return nomiTrovati(f);
END_BUILTIN(Dir)

BUILTIN_FUNC(any, DirCount, (P_NOTSTR_DEF(name, "*"), P_NOTBOOL_DEF(files, true), P_NOTBOOL_DEF(dirs, true), P_NOTBOOL_DEF(split, false), P_NOTBOOL_DEF(recursive, false)))
  int64_t f,d;
  if (!sistema::conta(name,recursive,f,d)) RETURN_NIL;
  if (!files) f=0;
  if (!dirs) d=0;
  if (!split) RETURN_INT(f+d);
  lockgc_ptr<dictObj> r(new dictObj());
  r->storekey("files",nuovoInt(f));
  r->storekey("dirs",nuovoInt(d));
  return r.get();
END_BUILTIN(DirCount)

// show vale solo su Windows; run16 e' del vecchio cpl e non fa niente
BUILTIN_FUNC(int, Exec, (P_COMANDO(cmd), P_NOTINT_DEF(show, 1), P_NOTBOOL_DEF(wait, false), P_NOTSTR_DEF(run16, ""), P_STR(dir), P_CANALE(input), P_CANALE(output), P_CANALE(error)))
  sistema::lancio l;
  if (const strObj* s=dynamic_cast<const strObj*>(cmd)) {
	size_t p=s->value.find_first_not_of(" \t\r\n");
	if (p==string::npos) {sistema::errore="the command is empty";RETURN_NIL;}
	l.shell=true;
	l.comando.push_back(s->value.substr(p));
  } else {
	for (obj* o:interoOgg(static_cast<arrayObj*>(cmd))->elementi()) {   // senza -c puo' esserci altro
	  const strObj* s=dynamic_cast<const strObj*>(o);
	  if (s==nullptr) throw domain_error("Exec: cmd: value "+o->print()+" is not compatible with type str");
	  l.comando.push_back(s->value);
	}
	if (l.comando.empty() || l.comando[0].empty()) throw domain_error("Exec: cmd has no program");
  }
  for (const string& s:l.comando) if (s.find('\0')!=string::npos) throw domain_error("Exec: cmd contains a 0 character");
  l.mostra=(int)std::max<int64_t>(0,std::min<int64_t>(show,4));
  if (dir && !dir->empty()) {l.conDir=true;l.dir=*dir;}
  capoDi(input,"input",true,l.input);
  capoDi(output,"output",false,l.output);
  capoDi(error,"error",false,l.error);
  if (l.input.c!=nullptr) {
	if (l.input.c==l.output.c || l.input.c==l.error.c) throw domain_error("Exec: the same pipe is both input and output");
	if (wait && l.input.c->stato==sistema::canale::CHIUSO) throw domain_error("Exec: input: nobody could write to the pipe while waiting");
  }
  cout.flush();                                            // le uscite nell'ordine del programma
  fflush(stdout);
  int64_t pid=sistema::lancia(l);
  if (pid<0 && sistema::troppiAperti) {                    // i Pipe e i File dimenticati aperti li chiude il GC
	stdGC().collect();
	pid=sistema::lancia(l);
  }
  if (pid<0) RETURN_NIL;
  if (!wait) RETURN_INT(pid);
  int codice;
  sistema::esito r=sistema::aspetta(pid,-1,codice);
  for (FILE* f:{l.input.f,l.output.f,l.error.f}) if (f!=nullptr) sistema::riallinea(f);
  if (r!=sistema::FATTO) RETURN_NIL;
  RETURN_INT(codice);
END_BUILTIN(Exec)

BUILTIN_FUNC(int, Wait, (P_NOTINT(pid), P_INT(timeout)))
  if (timeout && *timeout<0) throw domain_error("Wait: timeout is negative");
  int codice;
  if (sistema::aspetta(pid,timeout?std::min<int64_t>(*timeout,(int64_t)1<<50):-1,codice)!=sistema::FATTO) RETURN_NIL;
  RETURN_INT(codice);
END_BUILTIN(Wait)

BUILTIN_FUNC(dict_str, SystemInfo, ())
  string n,v;
  sistema::informazioni(n,v);
  lockgc_ptr<dictObj> r(new dictObj());
  r->storekey("platform",new strObj(sistema::windows?"WINDOWS":"UNIX"));
  r->storekey("name",new strObj(n));
  r->storekey("version",new strObj(v));
  return r.get();
END_BUILTIN(SystemInfo)

BUILTIN_FUNC(str, UserName, ())
  string n;
  if (!sistema::utente(n)) RETURN_NIL;
  RETURN_STR(n);
END_BUILTIN(UserName)

BUILTIN_FUNC(str, ProgramDataPath, ())
  RETURN_STR(sistema::datiProgrammi());
END_BUILTIN(ProgramDataPath)

// perche' l'ultima operazione di os (o la stessa di file) non e' riuscita, "" se e' riuscita
BUILTIN_FUNC(str, Error, ())
  RETURN_STR(sistema::errore);
END_BUILTIN(Error)

static const int theOsNomi=(
  moduliNativi()["os"].push_back({"SLASH",[]()->obj*{return new strObj(sistema::SLASH);}}),
  moduliNativi()["os"].push_back({"NEW_LINE",[]()->obj*{return new strObj(sistema::NEW_LINE);}}),
  moduliNativi()["os"].push_back({"PLATFORM_WIN",[]()->obj*{return new strObj("WINDOWS");}}),
  moduliNativi()["os"].push_back({"PLATFORM_UNIX",[]()->obj*{return new strObj("UNIX");}}),
  1);

END_NATIVE_MODULE

// --- il modulo term (change modulo-term): il terminale a schermo intero. Tasti, celle e sequenze stanno in terminale.cpp,
// che non conosce l'interprete. Con il terminale aperto quello che il programma stampa si tiene fino a Close
class uscitaTrattenuta: public std::streambuf {
  int uscita;
  virtual int overflow(int c) override {
	char b=(char)c;
	if (c!=EOF) terminale::trattieni(&b,1,uscita);
	return 0;
  }
  virtual std::streamsize xsputn(const char* s,std::streamsize n) override {terminale::trattieni(s,n,uscita);return n;}
public:
  std::streambuf* prima=nullptr;                           // quello di cout o cerr, mentre e' sostituito
  explicit uscitaTrattenuta(int u):uscita(u){}
  void metti(std::ostream& o){if (terminale::eTerminale(uscita)) prima=o.rdbuf(this);}
  void togli(std::ostream& o){if (prima!=nullptr) {o.rdbuf(prima);prima=nullptr;}}
};
static uscitaTrattenuta theCoutTrattenuto(1), theCerrTrattenuto(2);
static void termChiudi(){
  terminale::chiudi();                                     // scrive anche quello che era trattenuto
  theCoutTrattenuto.togli(cout);
  theCerrTrattenuto.togli(cerr);
}
// fine del programma, di un giro di -b, di un pezzo di -i
static void terminaTerm(){
  termChiudi();
  terminale::finisci();
}
static void termAperto(const char* chi){
  if (!terminale::aperto()) throw domain_error(string(chi)+": the terminal is not open");
}
// le righe di Draw; nil vale vuoto. Senza -c nell'array puo' esserci altro
static vector<string> termRighe(arrayObj* a,const char* nome){
  vector<string> r;
  if (a==nullptr) return r;
  r.reserve(a->elementi().size());
  for (obj* o:a->elementi()) {
	const strObj* s=dynamic_cast<const strObj*>(o);
	if (s==nullptr && o!=theNil.get()) throw domain_error(string("Draw: ")+nome+": value "+o->print()+" is not compatible with type str");
	r.push_back(s==nullptr?"":s->value);
  }
  return r;
}
static int termColore(const std::optional<string>& c){
  if (!c) return -1;
  int n=terminale::colore(*c);
  if (n<0) throw domain_error("Style: unknown color: "+*c);
  return n;
}

NATIVE_MODULE(term)

BUILTIN_FUNC(bool, Open, (P_NOTBOOL_DEF(ctrl_c, false), P_NOTBOOL_DEF(mouse, false)))
  if (terminale::aperto()) throw domain_error("Open: the terminal is already open");
  cout.flush();
  cerr.flush();
  fflush(stdout);
  termChiudi();                                            // un segnale che non ha fermato il programma puo' averlo chiuso
  if (!terminale::apri(ctrl_c,mouse)) RETURN_BOOL(false);
  theCoutTrattenuto.metti(cout);
  theCerrTrattenuto.metti(cerr);
  RETURN_BOOL(true);
END_BUILTIN(Open)

BUILTIN_PROC(Close, ())
  termChiudi();
END_BUILTIN(Close)

BUILTIN_FUNC(bool, Opened, ())
  RETURN_BOOL(terminale::aperto());
END_BUILTIN(Opened)

BUILTIN_FUNC(str, Error, ())
  RETURN_STR(terminale::errore);
END_BUILTIN(Error)

// verify ripete questa condizione: condizioniBI in verify.cpp
BUILTIN_FUNC(str, Key, (P_INT(timeout)))
  if (timeout && *timeout<0) throw domain_error("Key: timeout is negative");
  termAperto("Key");
  string k;
  terminale::esito e;
  if (!timerAccesi()) e=terminale::tasto(timeout?*timeout:-1,k);
  else {
	// change modulo-time: un tasto gia' arrivato passa davanti ai timer, se no uno molto fitto non lo farebbe mai leggere
	const int64_t adesso=rete::orologio(), fine=!timeout || *timeout>INT64_MAX/2-adesso?-1:adesso+*timeout;
	e=terminale::tasto(0,k);
	while (e==terminale::SCADUTO) {
	  if (scattaTimer()) RETURN_STR("timer");              // il programma ridisegna, come dopo resize
	  int64_t manca=fine<0?-1:fine-rete::orologio(), p=prossimoTimer();
	  if (fine>=0 && manca<=0) break;
	  e=terminale::tasto(p<0?manca:manca<0?p:min(manca,p),k);
	}
  }
  if (e==terminale::PERSO) throw domain_error("Key: the terminal is gone");
  if (e==terminale::SCADUTO) RETURN_NIL;
  RETURN_STR(k);
END_BUILTIN(Key)

BUILTIN_FUNC(int, MouseRow, ())
  if (terminale::mouseRiga<0) RETURN_NIL;
  RETURN_INT(terminale::mouseRiga);
END_BUILTIN(MouseRow)

BUILTIN_FUNC(int, MouseCol, ())
  if (terminale::mouseColonna<0) RETURN_NIL;
  RETURN_INT(terminale::mouseColonna);
END_BUILTIN(MouseCol)

BUILTIN_FUNC(int, Width, ())
  int c,r;
  if (!terminale::dimensioni(c,r)) RETURN_NIL;
  RETURN_INT(c);
END_BUILTIN(Width)

BUILTIN_FUNC(int, Height, ())
  int c,r;
  if (!terminale::dimensioni(c,r)) RETURN_NIL;
  RETURN_INT(r);
END_BUILTIN(Height)

BUILTIN_PROC(Draw, (P_ARRAY_STR(lines), P_ARRAY_STR(styles), P_INT(row), P_INT(col)))
  termAperto("Draw");
  string ignoto;
  if (!terminale::disegna(termRighe(lines,"lines"),termRighe(styles,"styles"),row?*row:-1,col?*col:-1,ignoto))
	throw domain_error("Draw: unknown style: "+ignoto);
END_BUILTIN(Draw)

// verify ripete la condizione su name: condizioniBI in verify.cpp
BUILTIN_PROC(Style, (P_NOTSTR(name), P_STR(fore), P_STR(back), P_NOTBOOL_DEF(bold, false), P_NOTBOOL_DEF(underline, false), P_NOTBOOL_DEF(reverse, false)))
  char32_t c=0;
  if (name.empty() || name==" " || cpl2::testo::utf8Carattere(name,0,c)!=(int)name.size()) throw domain_error("Style: name must be one character, not a space");
  terminale::stile s;
  s.fore=termColore(fore);
  s.back=termColore(back);
  s.grassetto=bold;
  s.sottolineato=underline;
  s.inverso=reverse;
  terminale::definisci(c,s);
END_BUILTIN(Style)

// le due che servono a chi compone le righe in una func pura: non toccano il terminale
namespace puro_term {
static const bool bi_puro=true;

BUILTIN_FUNC(int, TextWidth, (P_NOTSTR(text)))
  int64_t n=terminale::larghezza(text);
  if (n<0) throw domain_error("TextWidth: invalid UTF-8 string");
  RETURN_INT(n);
END_BUILTIN(TextWidth)

// verify ripete la condizione su width: condizioniBI in verify.cpp
BUILTIN_FUNC(str, Fit, (P_NOTSTR(text), P_NOTINT(width), P_NOTSTR_DEF(fill, " ")))
  if (width<0) throw domain_error("Fit: width is negative");
  if (width>1000000) throw domain_error("Fit: width is too large");
  char32_t c=0;
  if (fill.empty() || cpl2::testo::utf8Carattere(fill,0,c)!=(int)fill.size() || terminale::larghezza(fill)!=1) throw domain_error("Fit: fill must be one character, one column wide");
  if (terminale::larghezza(text)<0) throw domain_error("Fit: invalid UTF-8 string");
  RETURN_STR(terminale::porta(text,width,fill));
END_BUILTIN(Fit)
}
END_NATIVE_MODULE

// --- il modulo math (change modulo-math): funzioni matematiche pure. Gli argomenti float! arrivano
// come double (un int e' gia' promosso); quelli (int|float)! come obj*. Un risultato nan da
// argomenti che non sono nan e' un errore di dominio; un infinito segue IEEE (come 1.0/0.0)

static inline bool mathIntero(const obj* o){return o->tipoDi()==theIntType.get();}
static inline int64_t mathInt(const obj* o){return static_cast<const intObj*>(o)->value;}
static inline double mathDouble(const obj* o){
  return mathIntero(o)?(double)mathInt(o):static_cast<const floatObj*>(o)->value;
}
// i calcoli sono in cpl2_math.h, condivisi con il C++ tradotto (change traduzione-cpp)

NATIVE_MODULE_PURO(math)

// esponenziali e logaritmi
BUILTIN_FUNC(float, Exp, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Exp(x));
END_BUILTIN(Exp)

BUILTIN_FUNC(float, Ln, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Ln(x));
END_BUILTIN(Ln)

// in base 10 (log10: esatto sulle potenze di 10) o in base
BUILTIN_FUNC(float, Log, (P_NOTFLOAT(x), P_NOTFLOAT_DEF(base, 10.0)))
  return new floatObj(cpl2::mate::Log(x,base));
END_BUILTIN(Log)

BUILTIN_FUNC(float, Log2, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Log2(x));
END_BUILTIN(Log2)

// intera con base ed esponente interi, esponente >= 0 (per quadrati successivi, con il controllo
// di overflow dell'aritmetica); reale altrimenti
BUILTIN_FUNC(num, Pow, (P_NOTNUM(base), P_NOTNUM(exponent)))
  if (mathIntero(base) && mathIntero(exponent) && mathInt(exponent)>=0)
    RETURN_INT(cpl2::mate::PowInt(mathInt(base),mathInt(exponent)));
  return new floatObj(cpl2::mate::Pow(mathDouble(base),mathDouble(exponent)));
END_BUILTIN(Pow)

// potenze e radici. Power e Root sono quelle del vecchio cpl: sempre un float (change math-vecchio-cpl)
BUILTIN_FUNC(float, Power, (P_NOTFLOAT(base), P_NOTFLOAT(exponent)))
  return new floatObj(cpl2::mate::Power(base,exponent));
END_BUILTIN(Power)

BUILTIN_FUNC(float, Root, (P_NOTFLOAT(base), P_NOTFLOAT(exponent)))
  return new floatObj(cpl2::mate::Root(base,exponent));
END_BUILTIN(Root)

BUILTIN_FUNC(num, Sqr, (P_NOTNUM(x)))
  if (mathIntero(x)) RETURN_INT(cpl2::mate::Sqr(mathInt(x)));
  return new floatObj(cpl2::mate::Sqr(mathDouble(x)));
END_BUILTIN(Sqr)

BUILTIN_FUNC(float, Sqrt, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Sqrt(x));
END_BUILTIN(Sqrt)

BUILTIN_FUNC(float, Cbrt, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Cbrt(x));
END_BUILTIN(Cbrt)

BUILTIN_FUNC(float, Hypot, (P_NOTFLOAT(x), P_NOTFLOAT(y)))
  return new floatObj(cpl2::mate::Hypot(x,y));
END_BUILTIN(Hypot)

// trigonometria (radianti)
BUILTIN_FUNC(float, Sin, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Sin(x));
END_BUILTIN(Sin)

BUILTIN_FUNC(float, Cos, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Cos(x));
END_BUILTIN(Cos)

BUILTIN_FUNC(float, Tan, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Tan(x));
END_BUILTIN(Tan)

BUILTIN_FUNC(float, Arcsin, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Arcsin(x));
END_BUILTIN(Arcsin)

BUILTIN_FUNC(float, Arccos, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Arccos(x));
END_BUILTIN(Arccos)

BUILTIN_FUNC(float, Arctan, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Arctan(x));
END_BUILTIN(Arctan)

BUILTIN_FUNC(float, Arctan2, (P_NOTFLOAT(y), P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Arctan2(y,x));
END_BUILTIN(Arctan2)

// gli stessi con i nomi del vecchio cpl (change math-vecchio-cpl)
BUILTIN_FUNC(float, ArcSin, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::ArcSin(x));
END_BUILTIN(ArcSin)

BUILTIN_FUNC(float, ArcCos, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::ArcCos(x));
END_BUILTIN(ArcCos)

BUILTIN_FUNC(float, ArcTan, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::ArcTan(x));
END_BUILTIN(ArcTan)

BUILTIN_FUNC(float, Sinh, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Sinh(x));
END_BUILTIN(Sinh)

BUILTIN_FUNC(float, Cosh, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Cosh(x));
END_BUILTIN(Cosh)

BUILTIN_FUNC(float, Tanh, (P_NOTFLOAT(x)))
  return new floatObj(cpl2::mate::Tanh(x));
END_BUILTIN(Tanh)

// pi greco come letterale: M_PI non e' standard
BUILTIN_FUNC(float, Radians, (P_NOTFLOAT(degrees)))
  return new floatObj(cpl2::mate::Radians(degrees));
END_BUILTIN(Radians)

BUILTIN_FUNC(float, Degrees, (P_NOTFLOAT(radians)))
  return new floatObj(cpl2::mate::Degrees(radians));
END_BUILTIN(Degrees)

// numeri: interi con argomenti interi, float altrimenti
BUILTIN_FUNC(num, Abs, (P_NOTNUM(x)))
  if (mathIntero(x)) RETURN_INT(cpl2::mate::Abs(mathInt(x)));
  return new floatObj(cpl2::mate::Abs(mathDouble(x)));
END_BUILTIN(Abs)

BUILTIN_FUNC(int, Sign, (P_NOTNUM(x)))
  if (mathIntero(x)) RETURN_INT(cpl2::mate::Sign(mathInt(x)));
  RETURN_INT(cpl2::mate::Sign(mathDouble(x)));
END_BUILTIN(Sign)

// con un nan il risultato e' nan
BUILTIN_FUNC(num, Min, (P_NOTNUM(a), P_NOTNUM(b)))
  if (mathIntero(a) && mathIntero(b)) RETURN_INT(cpl2::mate::Min(mathInt(a),mathInt(b)));
  return new floatObj(cpl2::mate::Min(mathDouble(a),mathDouble(b)));
END_BUILTIN(Min)

BUILTIN_FUNC(num, Max, (P_NOTNUM(a), P_NOTNUM(b)))
  if (mathIntero(a) && mathIntero(b)) RETURN_INT(cpl2::mate::Max(mathInt(a),mathInt(b)));
  return new floatObj(cpl2::mate::Max(mathDouble(a),mathDouble(b)));
END_BUILTIN(Max)

BUILTIN_FUNC(num, Clamp, (P_NOTNUM(x), P_NOTNUM(low), P_NOTNUM(high)))
  if (mathIntero(x) && mathIntero(low) && mathIntero(high))
    RETURN_INT(cpl2::mate::Clamp(mathInt(x),mathInt(low),mathInt(high)));
  return new floatObj(cpl2::mate::Clamp(mathDouble(x),mathDouble(low),mathDouble(high)));
END_BUILTIN(Clamp)

BUILTIN_FUNC(int, Gcd, (P_NOTINT(a), P_NOTINT(b)))
  RETURN_INT(cpl2::mate::Gcd(a,b));
END_BUILTIN(Gcd)

BUILTIN_FUNC(int, Lcm, (P_NOTINT(a), P_NOTINT(b)))
  RETURN_INT(cpl2::mate::Lcm(a,b));
END_BUILTIN(Lcm)

// verso int: un int resta lui
BUILTIN_FUNC(int, Floor, (P_NOTNUM(x)))
  if (mathIntero(x)) RETURN_INT(cpl2::mate::Floor(mathInt(x)));
  RETURN_INT(cpl2::mate::Floor(mathDouble(x)));
END_BUILTIN(Floor)

BUILTIN_FUNC(int, Ceil, (P_NOTNUM(x)))
  if (mathIntero(x)) RETURN_INT(cpl2::mate::Ceil(mathInt(x)));
  RETURN_INT(cpl2::mate::Ceil(mathDouble(x)));
END_BUILTIN(Ceil)

// la meta' lontano da zero: un int, o con digits un float con quei decimali (change divisione-float)
BUILTIN_FUNC(num, Round, (P_NOTNUM(x), P_INT(digits)))
  if (digits) return new floatObj(cpl2::mate::RoundDec(mathDouble(x),*digits));
  if (mathIntero(x)) RETURN_INT(cpl2::mate::Round(mathInt(x)));
  RETURN_INT(cpl2::mate::Round(mathDouble(x)));
END_BUILTIN(Round)

BUILTIN_FUNC(int, Trunc, (P_NOTNUM(x)))
  if (mathIntero(x)) RETURN_INT(cpl2::mate::Trunc(mathInt(x)));
  RETURN_INT(cpl2::mate::Trunc(mathDouble(x)));
END_BUILTIN(Trunc)

// classificazione
BUILTIN_FUNC(bool, IsNan, (P_NOTFLOAT(x)))
  RETURN_BOOL(std::isnan(x));
END_BUILTIN(IsNan)

BUILTIN_FUNC(bool, IsInf, (P_NOTFLOAT(x)))
  RETURN_BOOL(std::isinf(x));
END_BUILTIN(IsInf)

BUILTIN_FUNC(bool, IsFinite, (P_NOTFLOAT(x)))
  RETURN_BOOL(std::isfinite(x));
END_BUILTIN(IsFinite)

// numeri casuali (change divisione-float): non pure, cambiano lo stato del generatore. E' splitmix64, uguale su ogni
// piattaforma: con lo stesso seme la stessa serie. Senza Randomize il seme e' casuale, scelto al primo uso
namespace impuro_casuali {
static const bool bi_puro=false;
static std::atomic<uint64_t> theCaso{0};                  // una serie sola per tutti i thread
static std::atomic<bool> theCasoPronto{false};
__attribute__((noinline,cold)) static void semina(){
  std::random_device d;
  theCaso=((uint64_t)d()<<32)^d()^(uint64_t)std::chrono::system_clock::now().time_since_epoch().count();
  theCasoPronto=true;
}
static uint64_t prossimoCaso(){
  if (!theCasoPronto) semina();
  uint64_t z=theCaso.fetch_add(0x9E3779B97F4A7C15ull)+0x9E3779B97F4A7C15ull;
  z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;
  z=(z^(z>>27))*0x94D049BB133111EBull;
  return z^(z>>31);
}

// verify ripete questa condizione: condizioniBI in verify.cpp
BUILTIN_FUNC(int, Rand, (P_NOTINT(range)))
  if (range<1) throw domain_error("Rand: range must be >= 1");
  uint64_t r=range,scarto=(0-r)%r,x;               // i primi 2^64 mod r valori si scartano: ogni resto e' ugualmente probabile
  do x=prossimoCaso(); while (x<scarto);
  RETURN_INT((int64_t)(x%r));
END_BUILTIN(Rand)

BUILTIN_PROC(Randomize, (P_INT(seed)))
  if (seed) {theCaso=(uint64_t)*seed;theCasoPronto=true;}
  else semina();
END_BUILTIN(Randomize)
}

// le costanti: nomi del modulo che non sono built-in, ognuno con la sua fabbrica (come File)
static const int theMathCostanti=(
  moduliNativi()["math"].push_back({"Pi",[]()->obj*{return new floatObj(3.141592653589793);}}),
  moduliNativi()["math"].push_back({"PI",[]()->obj*{return new floatObj(3.141592653589793);}}),       // il nome del vecchio cpl
  moduliNativi()["math"].push_back({"E",[]()->obj*{return new floatObj(2.718281828459045);}}),
  moduliNativi()["math"].push_back({"Inf",[]()->obj*{return new floatObj(std::numeric_limits<double>::infinity());}}),
  1);

END_NATIVE_MODULE

// --- l'oggetto che implementa la procedura

// i frame delle chiamate stanno in una pila per tipo, fuori dal ciclo del GC: le chiamate sono
// annidate e nessun oggetto tiene un frame dopo il ritorno (niente closure), quindi il frame alla
// profondita' n si riusa per la prossima chiamata a quella profondita'. I frame sono bloccati una
// volta, quando vengono creati, e sbloccati solo a fine programma (liberaTutti): il GC li traccia
// come radici ma non li registra ne' li spazza a ogni chiamata. Un frame inattivo e' vuoto.
template <class T> class pilaFrame {
  vector<T*> frame;                                     // un frame per profondita' raggiunta
  size_t usati=0;                                       // frame[0..usati) sono in uso
public:
  // il frame libero alla profondita' corrente, o nullptr se va creato
  T* prendi(){return usati<frame.size()?frame[usati++]:nullptr;}
  // un frame appena creato: bloccato per sempre e messo in cima
  void aggiungi(T* f){f->lock();frame.push_back(f);usati++;}
  // il frame in cima torna libero (gia' svuotato dal chiamante)
  void rilascia(T* f){assert(usati>0 && frame[usati-1]==f);(void)f;usati--;}
  // fine programma: sblocca tutto, il GC distruggera' i frame
  const vector<T*>& tutti() const {return frame;}
  size_t inUso() const {return usati;}
  void liberaTutti(){assert(usati==0);for(T* f:frame) f->unlock();frame.clear();}
};

class procVars : public contextObj {
public:	
  explicit procVars(contextObj* ctx):contextObj{ctx}{}
  virtual obj* getResult(){return theNil;}
  //
  // fine della chiamata: il frame si svuota e torna alla pila del suo tipo
  virtual void rilascia();
  virtual void recycle(contextObj* ctx){superlevel=ctx;}
};

// una per thread. Un puntatore, che si inizializza da se': una thread_local con un costruttore costa un controllo a ogni uso
static pilaFrame<procVars> thePilaProcVarsMia;                     // del principale
static thread_local pilaFrame<procVars>* thePilaProcVars=&thePilaProcVarsMia;

void procVars::rilascia(){
  superlevel=nullptr;
  svuota();
  thePilaProcVars->rilascia(this);
}

class procParm : public contextObj  {
public:
  // il superlevel e' il contesto che dichiara la func/proc: i tipi e i default dei parametri
  // si cercano li' (una classe o un'enum come tipo di un parametro), come ogni altro nome
  explicit procParm(contextObj* sl):contextObj{sl}{}
  // per ogni parametro: il suo tipo puo' adattare un valore (int -> float)? Calcolato una volta
  // in makeProcOrFunc; senza voce (vettore vuoto) si adatta sempre, come prima
  vector<char> adattabili;
  // il contesto dei parametri contiene solo i parametri, dichiarati in ordine:
  // la posizione j e' il parametro j (nomeSlot/tipoSlot), non serve un elenco a parte
  // bookkeeping dei default: per ogni parametro con valore di default memorizza
  // l'intervallo p-code [inizio espressione, posizione di ENDPARM_DEFAULT];
  // nessuna voce per il parametro = nessun default (sentinella)
  ankerl::unordered_dense::map<int,pair<int,int>> defExp;
  void setDefaultExp(int intern,int start,int end){defExp[intern]={start,end};}
  // intervallo dell'espressione di default del parametro, o {-1,-1} se non ha default
  pair<int,int> getDefaultExp(int intern) const {
	auto ff=defExp.find(intern);
	if (ff!=defExp.end()) return ff->second;
	return {-1,-1};
  }
  int numParametri() const {return dimensione();}
  obj* tipoParametro(int j) const {return tipoSlot(j);} // il tipo dichiarato del parametro j, per costruire la firma
  // parametri variadici (parametri-variadici): la posizione di 'T a ...' e di 'T d*', -1 se
  // assenti. Il tipo dello slot e' il contenitore (array[T], dict[T]), costruito alla dichiarazione.
  int posVA=-1,posVD=-1;
  // quanti valori si accettano per posizione: tutti i parametri, o quelli prima del primo
  // variadico. Calcolato in makeProcOrFunc; initParms confronta con questo (vedi D2)
  int limite=0;
  // parametri per referenza (parametri-referenza): perRif[j]!=0 per 'T@ x'; vuoto se nessuno.
  // Con almeno una referenza limite=-1: ogni chiamata posizionale passa da initParmsLento
  vector<char> perRif;
  int nomeProc=-1;                     // per i messaggi del ramo lento (impostato in makeProcOrFunc)
  bool eRif(int j) const {return j<(int)perRif.size() && perRif[j];}
  void segnaRif(int j){if ((int)perRif.size()<=j) perRif.resize(j+1,0);perRif[j]=1;}
  int limitePosizionali() const {return posVA>=0?posVA:(posVD>=0?posVD:numParametri());}
  void calcolaLimite(){limite=perRif.empty()?limitePosizionali():-1;}
  void legaPassato(procVars*& vars, int j, obj* v);
  __attribute__((noinline)) bool valutaDefault(interp& i, int p);   // un valore passato al parametro j (controlli sulle referenze)
  // il tipo degli elementi di un variadico (lo slot ha array[T] / dict[T])
  const obj* tipoElementi(int j) const;
  virtual string print() const override {
	string s="";
	for(int i=0;i<dimensione();i++){
		string n=theStringIntern.get(nomeSlot(i));
		if (i==posVA) n+=" ...";
		else if (i==posVD) n+="*";
		s+=(i!=0?", ":"")+stampaTipo(i==posVA||i==posVD?tipoElementi(i):tipoSlot(i))+(eRif(i)?"@ ":" ")+n;
	}
	return s;
  }
  void initParms(procVars*& vars, interp& i, int parmCnt);
  // i rami freddi di initParms, noinline: inlinati gonfiavano initParms e gcc smetteva di
  // inlinare dichiaraParametro nel percorso caldo (+1% di istruzioni su fib(22))
  __attribute__((noinline)) void initParmsLento(procVars*& vars, interp& i, int parmCnt);
  __attribute__((noinline)) obj* valoreDefault(procVars*& vars, interp& i, int j);   // default, contenitore vuoto o nil
  // chiamata con parametri per nome: n elementi sullo stack (valori e marcatori NAMEDPARM)
  void initParmsPerNome(procVars*& vars, interp& i, int n, int chiamato);
};

void eliminaTipoAstratta(tipo* t);
// change contratti-ereditati: il contratto di un metodo di una classe che le derivate devono mantenere. inizio..testa:
// salvataggi di old, stato e pre (conPre: l'ultima istruzione e' un PRE); post: gli intervalli dei post che non
// nominano variabili del corpo ne' parametri assegnati dal corpo, ognuno fino al suo POST
class procObj;
struct promessa {
  const procObj* m=nullptr;
  int testa=0;
  bool conPre=false;
  vector<pair<int,int>> post;
};
// una promessa da controllare con this = inst; su: il decoratore che inoltra (change delega), per il messaggio
struct promessaSu {
  const promessa* p;
  instanceObj* inst;
  bool su;
};
class procObj : public obj {
protected:
  friend class methObj;
  friend class unboundMethObj;
  int name,pc;
  contextObj* ctx;
  pcodeProgram& prg;
  procParm* prm;
  // il layout del frame (parametri, poi i var del corpo in ordine di testo), condiviso da tutte
  // le chiamate e dalle copie della funzione nei metodi; costruito in makeProcOrFunc
  shared_ptr<layout> forma;
  // la firma (il tipo della proc/func), costruita in makeProcOrFunc e condivisa dalle copie
  firmaType* firmaT=nullptr;
public:
  bool protetto=false;     // il corpo comincia con STATE_PRE: un metodo dentro un with (change stati-classi)
  const pcodeProgram* programma() const {return &prg;}  // change oggetti-cpp: dove sta il corpo
  bool conVariadici() const {return prm->limite!=prm->numParametri();}
  int parametriRegolari() const {return prm->limitePosizionali();}   // change start-pool
  int inizioCorpo() const {return pc;}
  int nomeIntern() const {return name;}
  // change contratti-ereditati: come chiama, controllando anche i post promessi dalle basi
  void chiamaPromesse(int cnt,interp& in,bool nomi,instanceObj* inst,const vector<promessa>& pp);
  void chiamaPromesse(int cnt,interp& in,bool nomi,const vector<promessaSu>& pp);
  bool evento=false;       // dichiarata con event (change eventi)
  bool pura=false;         // il corpo comincia con PURE: dichiarata pure (change funzioni-pure)
  bool astratto=false;     // il corpo e' ABSTRACT (change leggi-e-test)
  vector<procObj*> implementa;  // le astratte dichiarate con <f> (IMPLEMENTS_FUNC, change leggi-e-test)
  // un'astratta e' anche un tipo nominale (purefunctions.cpl 13.3): le funzioni che la implementano
  // con <f>. Creato da makeProcOrFunc solo per le astratte, quindi le altre non pagano niente
  tipo* tipoA=nullptr;
  virtual const tipo* comeTipo() const override {return tipoA;}
  virtual bool chiamataPura() const override {return pura;}
  virtual string nomeChiamata() const override {return theStringIntern.get(name);}
  procObj(pcodeProgram& p):prg{p}{}
  procObj(int n, interp& i);
  virtual ~procObj() override {if (tipoA!=nullptr) eliminaTipoAstratta(tipoA);}
  //
  procObj*& operator=(procObj*&) = delete;
  procObj(procObj&) = delete;
  //
  procParm* getParm() const {return prm;}
  // ingresso delle chiamate con parametri per nome (pcodeCallNamed): stesso corpo di call, con
  // l'abbinamento per nome; non virtuale, proc/func/metodi cambiano solo mkVars()
  void callPerNome(int n, interp& interpreter) override;
  template<bool NOMI> void chiama(int cnt, interp& interpreter);
  void setLayout(shared_ptr<layout> l) {forma=std::move(l);}
  const layout* getLayout() const {return forma.get();}               // la lista dei parametri, per risalire alla firma della func
  contextObj* getCtx() const {return ctx;}              // dove e' stata dichiarata: per un metodo e' la classe che lo definisce
  // il nome stampato e nei messaggi di un'istanziazione di una func generica (max[int])
  void rinomina(int n) {name=n;prm->nomeProc=n;}
  //
  virtual void trace(Tracer& t) override {t(prm);t(ctx);if (firmaT!=nullptr) t(firmaT);for(auto a:implementa) t(a);}
  virtual const obj* tipoDi() const override {return firmaT;}
  void setFirma(firmaType* f){firmaT=f;}
  //
  virtual string getName() const {return ctx->getName()+"."+theStringIntern.get(name);}
  virtual string print() const override {return "<proc "+getName()+"("+prm->print()+") -- pcode>";}
  virtual void call(int parmCnt,interp& interpreter) override;
  virtual procVars* mkVars(){
	procVars* r=thePilaProcVars->prendi();
	if (r!=nullptr) {r->recycle(ctx);return r;}
	r=new procVars(ctx);
	thePilaProcVars->aggiungi(r);
	return r;
  }
  virtual int procType() override {return 1;}
};

class funcVars: public procVars {
protected:	
  obj* result_type;
  obj* result_value;
public:	
  bool result_adattabile=true;                          // il tipo del risultato puo' adattare un valore (precalcolato nella func)
  funcVars(contextObj* ctx,obj* t,bool ad=true):procVars{ctx},result_type{t},result_value{theNil},result_adattabile{ad}{}
  //
  void trace(Tracer& t) override {t(result_value);t(result_type);procVars::trace(t);}
  //
  virtual obj* leggiRisultato() override {return result_value;}
  virtual void store_result(obj* value) override {
	if (result_adattabile) value=adattaTipo(result_type,value); // func float con result:=1 restituisce 1.0
	if (tipocheckOpzione) {                                 // result:=... deve stare nel tipo di ritorno dichiarato della func
	  static const int resultIntern=theStringIntern.add("result");  // il nome nel messaggio del check
	  checkTipoLento(resultIntern,result_type,value);
	}
	result_value=value;
  }
  virtual obj* getResult() override {return result_value;}
  void risultatoGeneratore(obj* g) {result_value=g;}     // change generatori: la chiamata da' il generatore
  contextObj* home() const {return superlevel;}
  // la func arriva in fondo con -c: un result mai assegnato (nil) si controlla come result := nil
  // (change risultato-assegnato), fuori linea: gira solo con il check acceso
  virtual void controllaFineFunc() override;
  //
  virtual void rilascia() override;
  virtual void recycle(contextObj* ctx,obj* t,bool ad=true){superlevel=ctx;result_type=t;result_value=theNil;result_adattabile=ad;}
};

static pilaFrame<funcVars> thePilaFuncVarsMia;                     // del principale
static thread_local pilaFrame<funcVars>* thePilaFuncVars=&thePilaFuncVarsMia;

__attribute__((noinline,cold)) void funcVars::controllaFineFunc() {
  if (result_type==nullptr || result_type==theNil) return;
  // change istruzione-state: qualunque valore, perche' un oggetto puo' essere uscito dal tipo (uno stato, un with)
  // dopo result := ...; con un tipo base basta il controllo fatto li'
  if (result_value!=theNil) {
	const tipo* t=result_type->comeTipo();
	if (t!=nullptr && t->genere()==genereTipo::NOT) t=static_cast<const notType*>((const obj*)result_type)->senzaNot()->comeTipo();
	if (t!=nullptr && t->genere()==genereTipo::BASE) return;
  }
  static const int resultIntern=theStringIntern.add("result");
  checkTipoLento(resultIntern,result_type,result_value);
}

void funcVars::rilascia() {
  superlevel=nullptr;
  svuota();
  result_type=nullptr;
  result_value=nullptr;
  thePilaFuncVars->rilascia(this);
}

class funcObj: public procObj {
protected:
  friend class methFuncObj;
  friend class unboundMethFuncObj;
  obj* result_type;
  bool risultatoAdattabile=true;                         // il tipo del risultato puo' adattare un valore? (makeProcOrFunc)
public:  
  void setRisultatoAdattabile(bool a){risultatoAdattabile=a;}
  obj* tipoRisultato() const {return result_type;}        // il tipo dichiarato del risultato (accessori)
  std::atomic<obj*> tipoT{nullptr};                       // thread[<risultato>], per start: due thread possono crearlo insieme, ne resta uno
  funcObj(pcodeProgram& p,obj* t):procObj(p),result_type{t}{}
  funcObj(int n, interp& i, obj*& t):procObj(n,i),result_type{t}{}
  //
  virtual void trace(Tracer& t) override {
	t(result_type);
	if (obj* o=tipoT.load(std::memory_order_relaxed)) t(o);
	procObj::trace(t);
  }
  //
  virtual  string getName()const override {return ctx->getName()+"."+theStringIntern.get(name);}
  virtual string print() const override {return "<func "+stampaTipo(result_type)+" "+getName()+"("+prm->print()+") -- pcode>";}
  virtual procVars* mkVars()override {
	funcVars* r=thePilaFuncVars->prendi();
	if (r!=nullptr) {r->recycle(ctx,result_type,risultatoAdattabile);return r;}
	r=new funcVars(ctx,result_type,risultatoAdattabile);
	thePilaFuncVars->aggiungi(r);
	return r;
  }
  virtual int procType() override {return 2;}
};

// l'errore della lista dei parametri di una func/proc in costruzione (vedi procObj::procObj)
static thread_local std::exception_ptr theErroreParametri;
static void lanciaErroreParametri(){
  if (!theErroreParametri) return;
  std::exception_ptr e=theErroreParametri;
  theErroreParametri=nullptr;
  std::rethrow_exception(e);
}

procObj::procObj(int n, interp& i):ctx{i.context},prg{*i.prg},prm{nullptr}{
  // finche' non e' dichiarata nessuno la raggiunge: un GC durante la lista dei parametri la libererebbe.
  // Qui la blocca il costruttore, poi pcodeProc/pcodeFunc fino alla fine della dichiarazione
  lock();
  prm=new procParm(i.context);
  name=n;
  //prg=&i.prg; // tiene un puntatore al codice
  // ora può creare il blocco dei parametri, così viene creata una volta la struttura che poi servirà a processare i parametri dallo stack  
  contextObj* c=i.context;
  i.context=prm;
  i.pc++;                   // si sposta dall'istruzione PROC, trova la lista dei parametri che termina con ENDPARM
  try {
    i.run();                // eseguendo il codice della lista dei parametri riempie il contesto con nomi e tipi
  } catch (...) {
    // un tipo inesistente: il contesto torna quello della dichiarazione e l'errore NON esce dal
    // costruttore (l'oggetto e' gia' registrato nel GC: C++ ne libererebbe la memoria lasciando
    // al GC un puntatore pendente). Lo rilancia lanciaErroreParametri() dopo la new.
    i.context=c;
    theErroreParametri=std::current_exception();
  }
  // 
  i.context=c;            // ripristina il contesto di esecuzione dell'interprete
  i.stop=false;
  //cout << "proc/func " << theStringIntern.get(name) << "(" << prm->print() << ")" << endl;
  pc=i.pc; // setta il punto di partenza della procedura: dopo il blocco dei parametri
  unlock();
};

// a fine chiamata, normale o per eccezione: ripristina lo stato dell'interprete e rilascia il frame
struct guardiaChiamata {
  interp& in;
  int pc;
  pcodeProgram* prg;
  contextObj* ctx;
  procVars* vars;
  ~guardiaChiamata(){
	in.pc=pc;
	in.prg=prg;
	in.context=ctx;
	in.stop=false;
	vars->rilascia();                                        // svuotato e restituito alla pila del suo tipo
  }
};

static void testaSulPosto(interp& in,const procObj* p);    // change start-max: turni.cpp
static void frameSalvato(interp& in,const procObj* p);     // change start-pool
// il corpo comune di call (NOMI=false, il codice di sempre) e callPerNome (NOMI=true): il ramo e'
// risolto a compile time, le chiamate posizionali non eseguono istruzioni in piu'
template<bool NOMI> inline void procObj::chiama(int parmCnt, interp& interpreter) {
  // frame dalla pila del suo tipo (gia' bloccato), stato dell'interprete salvato nella guardia
  procVars* vars=mkVars();                                   // il contesto di base e' il modulo dove e' stata definita la procedura
  guardiaChiamata g{interpreter,interpreter.pc,interpreter.prg,interpreter.context,vars};
  if (forma) vars->prepara(forma.get());                     // il frame nasce con tutti gli slot del layout, da dichiarare
  // prg e contesto vanno settati prima di initParms, perché initParms può dover
  // valutare le espressioni dei parametri con valore di default
  interpreter.context=vars;                                  // setta le variabili come nuovo contesto dell'interprete
  interpreter.prg=&prg;                                      // setta come programma il pcode della procedura
  if constexpr (NOMI) prm->initParmsPerNome(vars,interpreter,parmCnt,name); // parametri per nome: parmCnt elementi
  else prm->initParms(vars,interpreter,parmCnt);             // dichiara i parametri: valori passati o default, tolti dallo stack
  interpreter.pc=pc;                                         // mette il program counter alla posizione del codice della procedura
  if (__builtin_expect(interpreter.posto!=nullptr,0)) testaSulPosto(interpreter,this);
  interpreter.run();                                         // esegue il corpo fino a ENDPROC/ENDFUNC
  // al posto dell'oggetto procedura in cima allo stack, il risultato (nil per una proc)
  interpreter.stack.pop_back();
  interpreter.stack.push_back(vars->getResult());
}                                                            // la guardia ripristina lo stato e rilascia il frame

void procObj::call(int parmCnt, interp& interpreter) {chiama<false>(parmCnt,interpreter);}
void procObj::callPerNome(int n, interp& interpreter) {chiama<true>(n,interpreter);}

void procParm::initParms(procVars*& vars, interp& i, int parmCnt){
  int sp=i.sp-parmCnt+1;
  // limite e' numParametri() senza variadici: lo stesso confronto di prima, letto da un membro;
  // i valori in piu' per un variadico e le proc con referenze (limite -1) prendono il ramo freddo
  if (parmCnt>limite) {initParmsLento(vars,i,parmCnt);return;}
  int pnp=numParametri();
  for(int j=0;j<pnp;j++){
	int p=nomeSlot(j);
	obj* tp=tipoSlot(j);
	if (j<parmCnt) {
	  bool ad=j>=(int)adattabili.size() || adattabili[j];
	  vars->dichiaraParametro(j,p,tp,i.stack[sp+j],ad);                 // parametro passato: valore posizionale dallo stack
	} else {
	  valoreDefault(vars,i,j);       // non passato: default, contenitore vuoto del variadico o nil
	}
  }
  // sistema lo stack togliendo i valori dei parametri passati alla funzione 
  for(int j=0;j<parmCnt;j++)
    i.stack.pop_back();
  i.sp-=parmCnt;  
}

const obj* procParm::tipoElementi(int j) const {
  const obj* t=tipoSlot(j);
  return j==posVA?static_cast<const arrayType*>(t)->elem():static_cast<const dictType*>(t)->elem();
}

// dichiara il parametro j non passato: un variadico riceve il suo contenitore vuoto, gia' marcato
// col tipo dello slot (e lo restituisce, per riempirlo dopo averlo legato: il GC lo vede dal
// frame), un regolare il default o nil
obj* procParm::valoreDefault(procVars*& vars, interp& i, int j){
  int p=nomeSlot(j);
  obj* tp=tipoSlot(j);
  if (j==posVA || j==posVD) {
	obj* c;
	if (j==posVA) {arrayObj* a=new arrayObj();a->marca(tp);c=a;}
	else {dictObj* d=new dictObj();d->marca(tp);c=d;}
	vars->dichiaraParametro(j,p,tp,c,false);
	return c;
  }
  if (eRif(j)) {
	// per referenza non passato: una cella privata di tipo tp col default (o nil), dichiarata con le
	// regole di un parametro non passato; il parametro e' una referenza alla cella
	lockgc_ptr<contextObj> cella{new contextObj(nullptr)};
	if (valutaDefault(i,p)) {
	  cella->add(p,tp,i.stack[i.sp]);                  // il valore resta sullo stack mentre add alloca
	  i.stack.pop_back();
	  i.sp--;
	} else cella->add(p,tp,theNil);
	refObj* r=new refObj(cella.get(),0);
	vars->dichiaraParametro(j,p,theNil,r,false);       // lo slot tiene la referenza: nessun check
	return r;
  }
  if (valutaDefault(i,p)) {
	obj* v=i.stack[i.sp];
	i.stack.pop_back();
	i.sp--;
	vars->dichiaraParametro(j,p,tp,v,j>=(int)adattabili.size() || adattabili[j]);
	return v;
  }
  vars->dichiaraParametro(j,p,tp,static_cast<obj*>(theNil));
  return theNil;
}

// calcola il default del parametro p, se ce l'ha, lasciandolo in cima allo stack. Una sola
// chiamata di i.run() qui: con piu' punti di chiamata gcc smetteva di inlinare interp::run in
// procObj::call (+1% di istruzioni su fib(22))
bool procParm::valutaDefault(interp& i, int p){
  pair<int,int> d=getDefaultExp(p);
  if (d.first<0) return false;
  int retPc=i.pc;
  i.pc=d.first;
  i.stop=false;
  i.run();                                             // EndParmDefault ferma la valutazione
  i.pc=retPc;
  i.stop=false;
  return true;
}

// un valore passato al parametro j: per referenza deve essere un @nome di una variabile del tipo
// del parametro, altrimenti non deve esserlo (i controlli costano solo nei rami freddi)
void procParm::legaPassato(procVars*& vars, int j, obj* v){
  int p=nomeSlot(j);
  obj* tp=tipoSlot(j);
  refObj* r=dynamic_cast<refObj*>(v);
  string chiamata=" calling "+theStringIntern.get(nomeProc);
  if (!eRif(j)) {
	if (r!=nullptr) throw domain_error("parameter '"+theStringIntern.get(p)+"' is not by reference"+chiamata);
	vars->dichiaraParametro(j,p,tp,v,j>=(int)adattabili.size() || adattabili[j]);
	return;
  }
  if (r==nullptr) throw domain_error("parameter '"+theStringIntern.get(p)+"' is by reference: pass @name"+chiamata);
  const obj* tv=r->ctx->tipoSlot(r->pos);
  if (tv==nullptr) tv=theNil;
  if (!sottotipo(tv,tp) || !sottotipo(tp,tv))
	throw domain_error("parameter '"+theStringIntern.get(p)+"' is "+stampaTipo(tp)+"@, @"+
	                   nomeVisibile(r->ctx->nomeSlot(r->pos))+" is "+stampaTipo(tv)+chiamata);
  vars->dichiaraParametro(j,p,theNil,r,false);         // lo slot tiene la referenza: nessun check
}

// lo stesso per un built-in (change intestazione-file)
void controllaRif(const string& nome,int parm,obj* tp,obj* v){
  refObj* r=dynamic_cast<refObj*>(v);
  string p="parameter '"+theStringIntern.get(parm)+"' is ",chiamata=" calling "+nome;
  if (r==nullptr) throw domain_error(p+"by reference: pass @name"+chiamata);
  const obj* tv=r->ctx->tipoSlot(r->pos);
  if (tv==nullptr) tv=theNil;
  if (!sottotipo(tv,tp) || !sottotipo(tp,tv))
	throw domain_error(p+stampaTipo(tp)+"@, @"+nomeVisibile(r->ctx->nomeSlot(r->pos))+" is "+stampaTipo(tv)+chiamata);
}

// il solo punto di chiamata di storeSlot per le referenze, anche di STORE_REF_LOCAL: con un altro gcc cambia l'inlining
// di storeSlot nelle chiamate dei metodi (+4 Ir l'una, misurato)
__attribute__((noinline)) void scriviRif(refObj* r,obj* v){
  if (r!=nullptr) r->ctx->storeSlot(r->pos,v);
}

// il ramo freddo delle chiamate posizionali: piu' valori dei parametri regolari (senza '...' e'
// l'errore di sempre, altrimenti gli altri vanno, nell'ordine, nell'array del variadico) o una
// proc con parametri per referenza (limite -1), che controlla ogni valore
void procParm::initParmsLento(procVars*& vars, interp& i, int parmCnt){
  int lim=limitePosizionali();
  if (parmCnt>lim && posVA<0) throw domain_error("too many parameters calling "+theStringIntern.get(nomeProc));
  int sp=i.sp-parmCnt+1;
  int pnp=numParametri();
  for(int j=0;j<pnp;j++){
	if (j<lim && j<parmCnt) {
	  legaPassato(vars,j,i.stack[sp+j]);
	} else if (j==posVA) {
	  arrayObj* a=static_cast<arrayObj*>(valoreDefault(vars,i,j));
	  for(int k=posVA;k<parmCnt;k++) {
		if (dynamic_cast<refObj*>(i.stack[sp+k])!=nullptr)
		  throw domain_error("parameter '"+theStringIntern.get(nomeSlot(j))+"' is not by reference calling "+theStringIntern.get(nomeProc));
		a->append(i.stack[sp+k]);                          // append adatta e controlla
	  }
	} else valoreDefault(vars,i,j);                        // non passato, il '*' vuoto
  }
  for(int j=0;j<parmCnt;j++) i.stack.pop_back();
  i.sp-=parmCnt;
}

void procParm::initParmsPerNome(procVars*& vars, interp& i, int n, int chiamato){
  int sp=i.sp-n+1;
  int pnp=numParametri();
  vector<int> nomi(pnp);
  for(int j=0;j<pnp;j++) nomi[j]=nomeSlot(j);
  // da dove arriva il valore di ogni parametro: nullptr = non passato (default o nil)
  vector<obj*> extra;
  vector<pair<int,obj*>> extraNomi;
  vector<obj*> fonte=abbinaArgomenti(i,sp,n,nomi,theStringIntern.get(chiamato),
                                     posVA,posVD,&extra,&extraNomi,&perRif);
  // si dichiarano in ordine, come initParms: un default vede i parametri prima di lui
  for(int j=0;j<pnp;j++){
	int p=nomeSlot(j);
	obj* tp=tipoSlot(j);
	bool ad=j>=(int)adattabili.size() || adattabili[j];
	if (j==posVA) {
	  arrayObj* a=static_cast<arrayObj*>(valoreDefault(vars,i,j));
	  for(obj* v:extra) a->append(v);
	} else if (j==posVD) {
	  dictObj* d=static_cast<dictObj*>(valoreDefault(vars,i,j));
	  for(auto& [nn,v]:extraNomi) d->storekey(theStringIntern.get(nn),d->elemento(v));
	} else if (fonte[j]!=nullptr) {
	  legaPassato(vars,j,fonte[j]);
	} else {
	  valoreDefault(vars,i,j);
	}
  }
  for(int e=0;e<n;e++) i.stack.pop_back();
  i.sp-=n;
}

// --- La gestione di Classi ed Istanze ---

// la classe, che è un contenitore con tutti i suoi metodi e attributi
// definisce il metodo "call" che crea una istanza della classe

// una classe e' anche un tipo: le sue istanze e quelle delle classi che ne derivano o ne
// dichiarano la conformita' (derivaDa)
// vero mentre nomeArgomento stampa un tipo: una classe si stampa m.C invece di <class m.C>, anche
// come componente (m.A|m.B, array[m.C]), come nei nomi delle istanziazioni e nei messaggi dei generici
static thread_local bool theNomiCorti=false;

class classObj: public contextObj, public tipo {
protected:
  friend class instanceObj;
  vector<classObj*> baseClasses;
  vector<classObj*> implementClasses;
  // per ogni attributo (proprio o ereditato) la classe dove e' stato dichiarato, accanto ai nomi del contesto.
  // I metodi non ci sono: la loro origine e' nel procObj stesso (getCtx()), condiviso con le classi derivate.
  ankerl::unordered_dense::map<int,classObj*> origini;
  // nomi bloccati (purelexical.cpl 17): nome di modulo usato nei metodi -> classe che lo blocca
  // (questa, da CLASSUSE, o un antenato, unito a ENDCLASS); nessuna classe della gerarchia puo'
  // avere un membro con uno di questi nomi
  ankerl::unordered_dense::map<int,classObj*> bloccati;
  int name;
public:
  // posizioni dei metodi speciali Init, Slice, Storeslice (-1 se assenti), calcolate a ENDCLASS
  // da checkMetodiSpeciali, membri ereditati compresi: costruire e indicizzare non cercano il nome
  int posInit=-1,posSlice=-1,posStoreslice=-1;
  int posEq=-1;            // Eq: l'uguaglianza delle istanze (change uguaglianza-istanze)
  int posClone=-1;         // Clone: la copia delle istanze (change clonazione)
  int posPrint=-1;         // Print: il testo delle istanze (change metodo-print)
  int posDone=-1,posCall=-1;   // Done: il rilascio; Call: i(...) (change done-e-call)
  int posMultislice=-1,posMultistoreslice=-1;   // c[i, j] e c[i, j] := v (change indici-multipli)
  // accessori (change accessori): nome X -> posizioni di get_X e set_X (-1 se assente), membri
  // ereditati compresi, calcolati a ENDCLASS da checkAccessori; li usa solo il ramo di
  // instanceObj::load/store dove il nome non e' un membro
  struct accessore {int get=-1,set=-1;};
  ankerl::unordered_dense::map<int,accessore> accessori;
  void checkAccessori();
  // inizializzatori degli attributi: il metodo nascosto campi.init della classe (nullptr se non ne
  // ha) e le classi della gerarchia che ne hanno uno, basi prima delle derivate, ognuna una volta
  // sola (diamante); calcolati a ENDCLASS, eseguiti da eseguiInizializzatori a ogni costruzione
  procObj* campi=nullptr;
  vector<classObj*> inizializzatori;
  // classi generiche (change classi-generiche): il template da cui e' istanziata (nullptr per una
  // classe normale) e i nomi dei suoi parametri di tipo, propri ed ereditati (membri costanti)
  obj* origine=nullptr;                    // un templateObj (definito dopo)
  // il corpo della classe sta girando (da CLASS, o dall'istanziazione, a ENDCLASS): un nome che la
  // classe non ha si cerca nel modulo (tipi degli attributi e dei parametri, basi istanziate)
  bool inCostruzione=true;
  virtual bool comeModulo() const override {return true;}  // il nome e' gia' nel modulo mentre il corpo gira
  ankerl::unordered_dense::set<int> parametriTipo;
  // stati (change stati-classi): k -> il blocco with (il padre, 0 al primo livello; la riga; il nome,
  // -1 senza; la funzione nascosta with.<k> che ne calcola la condizione propria, presa da
  // cercaStati prima di ereditare); gli attributi protetti -> il k del loro blocco
  struct stato {int padre=0,riga=0,nome=-1;procObj* pred=nullptr;};
  ankerl::unordered_dense::map<int,stato> stati;
  ankerl::unordered_dense::map<int,int> guardie;
  // gli attributi var default, propri ed ereditati (change var-default): Save non scrive quelli col
  // valore vuoto. Non un flag del layout: manderebbe ogni o.x := nel ramo lento di STOREX
  ankerl::unordered_dense::set<int> vuoti;
  void cercaStati();
  int statoVale(int k,instanceObj* ist,interp& in);       // il primo stato falso della catena di k, 0 se vale
  string descriviStato(int k) const;
  void controllaGuardia(int intern,instanceObj* ist);      // scrittura di un attributo protetto
  void cercaCampi();
  void calcolaInizializzatori();
  // invarianti (change invarianti): i propri (da CLASS_INVARIANT, le funzioni nascoste prese da
  // cercaInvarianti prima di ereditare) e quelli della gerarchia, basi prima, ogni classe una volta
  struct invariante {classObj* cls=nullptr;int k=0,riga=0,n=1;procObj* pred=nullptr;procObj* msg=nullptr;};
  vector<invariante> invariantiPropri,invarianti;
  void cercaInvarianti();
  void calcolaInvarianti();
  // change uso-prima-assegnazione: le posizioni degli attributi che escludono nil; finita la costruzione hanno un valore
  vector<int> senzaNil;
  void calcolaSenzaNil();
  void attributiAssegnati(const instanceObj* ist,const string& chi) const;
  void invariantiValgono(instanceObj* ist,interp& in,const string& chi);
  string nomeCorto() const {return theStringIntern.get(name);}
  // la regola di Liskov (change redef-e-liskov): 1 vale, 0 "not liskov", -1 una classe di un .pcd di prima (aperta, e
  // non le si controlla niente). vincolati: i membri che le derivate non possono restringere -> la classe che li vincola;
  // ristretti: gli attributi ereditati con un tipo piu' stretto (redef), in ordine
  int liskov=-1;
  ankerl::unordered_dense::map<int,classObj*> vincolati;
  // change liskov-sui-membri: il motivo della classe, e i membri dichiarati liskov con il loro ("" se non c'e')
  string motivo;
  ankerl::unordered_dense::map<int,string> promessi;
  string percheVincolato(int k) const;
  // change contratti-ereditati, per nome di metodo: i contratti che le derivate devono mantenere, e quelli delle
  // basi che il metodo di questa classe deve mantenere. I metodi li tengono vivi le basi
  ankerl::unordered_dense::map<int,vector<promessa>> promesse,ereditate;
  void calcolaPromesse();
  vector<pair<int,obj*>> ristretti;
  // change eventi: le proc observer, prima quelle delle basi, e gli attributi osservati
  vector<osservazione> osserva;
  void controllaOsservatori();
  // la delega (change delega): i nomi degli attributi delegati, propri ed ereditati, e i membri che la classe non ha e
  // che inoltra, calcolati a ENDCLASS. genere: 'm' metodo, 'a' attributo, 's' stato con nome, 'v' un valore
  // dell'interfaccia (un enum, un parametro di tipo). membro e tipo: come li vede chi implementa o deriva da questa classe
  struct inoltro {char genere='a';int delegato=-1;obj* membro=nullptr;obj* tipo=nullptr;classObj* da=nullptr;};
  vector<int> delegati;
  int delegatiPropri=0;
  ankerl::unordered_dense::map<int,inoltro> inoltri;
  bool vede(int k,obj*& membro,obj*& tipo);                // un membro esposto, suo o inoltrato
  void ereditaInoltri();
  bool inoltraMembro(classObj* i,int k,obj* suo,obj* tipo);
  void controllaMezzi(int k,obj* tipo,const string& dove,classObj* chi);
  void controllaMembro(classObj* i,int k,obj* mio,obj* tipoMio,obj* suo,obj* tipoSuo,int delegato=-1);
  int statoInoltrato(int k,instanceObj* ist,interp& in);
  obj* restringi(int k,classObj* d,int pos);               // il tipo di redef per l'attributo k della base d, nullptr se non c'e'
  void checkRistretti();
  void checkFirma(int k,obj* mio,obj* suo,const string& dove,classObj* chi,const string& del="");
  void calcolaVincolati();
  //
  virtual void trace(Tracer& t) override {for(auto& [k,c]:vincolati) t(c);for(auto& [k,o]:ristretti) t(o);for(auto* v:{&invariantiPropri,&invarianti}) for(auto& x:*v) {if (x.cls) t(x.cls);if (x.pred) t(x.pred);if (x.msg) t(x.msg);}
	for(auto& [k,x]:inoltri) {if (x.membro) t(x.membro);if (x.tipo) t(x.tipo);if (x.da) t(x.da);}
	for(auto& [k,s]:stati) if (s.pred) t(s.pred);if (origine) t(origine);if (campi) t(campi);for(auto& c:inizializzatori) t(c);for(auto& d:baseClasses) t(d);for(auto& i:implementClasses) t(i);for(auto& [k,o]:origini) t(o);for(auto& [k,c]:bloccati) t(c);contextObj::trace(t);}
  //
  explicit classObj(int n, contextObj* c);
  virtual contextObj* contestoPosizionale() override {return nullptr;} // loadDirect avvolge i metodi: lo slot non e' il risultato
  virtual obj* load(int intern) override;
  virtual obj* loadDirect(int intern) override;
  virtual void store(int intern, obj* value) override;   // C.x := v: un membro local no (nomi-locali)
  virtual string descriviLocale() const override {return "class "+getName();}
  virtual void call(int parmCnt,interp& interpreter) override; // crea un istanza di questa classe nello stack dell'interprete
  // change funzioni-pure: la costruzione e' pura senza inizializzatori e con Init assente o puro
  virtual bool chiamataPura() const override {
	if (!inizializzatori.empty()) return false;
	return posInit<0 || const_cast<classObj*>(this)->slot(posInit)->chiamataPura();
  }
  virtual string nomeChiamata() const override {return theStringIntern.get(name);}
  virtual void callPerNome(int n,interp& interpreter) override; // idem, con i parametri per nome per Init
  void checkMetodiSpeciali();
  obj* legaMetodo(int pos,instanceObj* i);                  // il metodo dello slot pos legato all'istanza, senza materializzarlo
  obj* metodoDelleBasi(int intern,instanceObj* i,int base=-1); // inherited: il metodo delle basi (o della base indicata) legato all'istanza
  virtual string getName() const override {return superlevel->getName()+"."+theStringIntern.get(name);}
  virtual string print() const override {return theNomiCorti?getName():"<class "+getName()+">";}
  virtual void addBaseClass(classObj* c);
  const vector<classObj*>& basi() const {return baseClasses;}
  const vector<classObj*>& conformita() const {return implementClasses;}
  virtual void addImplementClass(classObj* c){implementClasses.push_back(c);};
  virtual void expandBaseClasses();
  virtual void checkImplementClasses();
  void blocca(int intern){bloccati.emplace(intern,this);}
  void checkNomiBloccati();
  void checkIstanziazioni();
  // questa classe e' a, oppure deriva da a ((a)) o ne dichiara la conformita' (<a>), anche
  // attraverso le basi e le classi di cui dichiara la conformita': transitivo
  bool derivaDa(const classObj* a) const {
	if (this==a) return true;
	for(const classObj* b:baseClasses) if (b->derivaDa(a)) return true;
	for(const classObj* i:implementClasses) if (i->derivaDa(a)) return true;
	return false;
  }
  bool ereditaDa(const classObj* a) const {               // solo attraverso le basi: i membri di a sono anche suoi
	if (this==a) return true;
	for(const classObj* b:baseClasses) if (b->ereditaDa(a)) return true;
	return false;
  }
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::CLASSE;}
  virtual bool contieneValore(const obj* v,verifica& c) const override;
  virtual bool accettaSottotipo(const obj* s) const override;
};

// --- classi generiche (change classi-generiche) ---
//
// class [T, U] mia dichiara un template: il corpo (dopo GENERIC_CLASS, fino a ENDCLASS) non gira alla
// dichiarazione. Ogni istanziazione mia[int, str] lo esegue una volta in una classe nuova, in cui i
// parametri sono i primi membri, costanti; le classi istanziate restano in cache (argomenti uguali
// con sottotipo nei due sensi: la stessa classe).
class templateObj: public obj {
public:
  int nome;                                 // interno del nome
  vector<int> parametri;                    // interni dei parametri di tipo
  vector<vector<obj*>> vincoli;             // per parametro: i tipi a cui l'argomento deve appartenere
  // per parametro: il tipo di un parametro valore, nullptr per un parametro di tipo (change parametri-valore)
  vector<obj*> tipiValore;
  pcodeProgram* prg;                        // il programma e l'inizio del corpo; il modulo dichiarante
  int inizio;                               // (puntatori grezzi come in withType: i moduli vivono quanto il processo)
  contextObj* modulo;
  // classe, func o proc (change funzioni-generiche): cambia solo come si produce l'istanziazione
  enum {CLASSE,FUNZIONE,PROCEDURA} genere=CLASSE;
  bool metodo=false;                                       // func/proc dichiarata in una classe (change metodi-generici)
  virtual bool templateDiMetodo() const override {return metodo;}
  bool pura=false;                                         // il corpo comincia con PURE (change funzioni-pure)
  virtual bool chiamataPura() const override {return pura;}
  virtual string nomeChiamata() const override {return theStringIntern.get(nome);}
  // l'istanziazione: la classe, o la func/proc con il suo contesto dei parametri di tipo
  struct istanza {vector<obj*> argomenti; obj* risultato; contextObj* contesto;};
  vector<istanza> cache;
  firmaType* schema=nullptr;                // la firma con i segnaposti, per l'inferenza (change inferenza-generici)
  struct {                                  // dallo schema, calcolati una volta: l'abbinamento degli argomenti
	vector<int> nomi;
	vector<char> perRif;
	int posVA=-1,posVD=-1;
	string chiamato,troppo;
  } abbina;
  //
  virtual void trace(Tracer& t) override {
	if (schema) t(schema);
	for(auto& v:vincoli) for(obj* o:v) t(o);
	for(obj* o:tipiValore) if (o) t(o);
	for(auto& i:cache) {for(obj* o:i.argomenti) t(o);t(i.risultato);if (i.contesto) t(i.contesto);}
  }
  const char* parola() const {return genere==CLASSE?"class":genere==FUNZIONE?"func":"proc";}
  string nomeLungo() const {return modulo->getName()+"."+theStringIntern.get(nome);}
  virtual string print() const override {
	string r=string("<generic ")+parola()+" "+nomeLungo()+"[";
	for(size_t i=0;i<parametri.size();i++)
	  r+=(i?", ":"")+(tipiValore[i]?stampaTipo(tipiValore[i])+" ":string())+theStringIntern.get(parametri[i]);
	return r+"]>";
  }
  [[noreturn]] void erroreGenerico() const {throw domain_error(string(parola())+" "+nomeLungo()+" is generic: give its type arguments");}
  virtual void call(int n,interp& i) override;           // senza argomenti di tipo: li inferisce
  virtual void callPerNome(int n,interp& i) override;
  virtual obj* slice(const obj* idx) override {return istanziaValore(vector<obj*>{const_cast<obj*>(idx)});}
  // gli argomenti di tipo dedotti dagli n elementi in cima alla pila (change inferenza-generici)
  vector<obj*> inferisci(int n,interp& i,bool perNome);
  obj* istanzia(const vector<obj*>& argomenti);           // la classe, o la func grezza
  obj* istanziaValore(const vector<obj*>& argomenti);     // come valore: un metodo letto dalla classe e' non legato
private:
  firmaType* schemaFirma();
  classObj* istanziaClasse(const vector<obj*>& argomenti,const string& n);
  obj* istanziaFunzione(const vector<obj*>& argomenti,const string& n);
};

// un tipo nel nome di una classe istanziata o in un messaggio: una classe con il suo nome qualificato
static string nomeArgomento(const obj* a){
  bool prima=theNomiCorti;                                 // anche dentro unioni, T!, array[...], firme
  theNomiCorti=true;
  try {
	string r=stampaTipo(a);
	theNomiCorti=prima;
	return r;
  } catch (...) {theNomiCorti=prima;throw;}
}

// un argomento di un generico nel nome di un'istanziazione o in un messaggio: un tipo come
// nomeArgomento, il valore di un parametro valore come lo stampa ?, una stringa fra virgolette
// (change parametri-valore)
static string stampaArgomento(const obj* a){
  if (a->tipoDi()==(const obj*)theStrType) return "\""+a->print()+"\"";
  return nomeArgomento(a);
}

// due valori di un parametro valore sono lo stesso argomento: stesso tipo e = vero
static bool valoriUguali(const obj* a,const obj* b){
  if (a==b) return true;
  if (a->tipoDi()!=b->tipoDi()) return false;
  return a->eq(b)==(obj*)theTrue;
}

// esegue il corpo di una classe istanziata (definita dopo interp)
void eseguiCorpoClasse(classObj* c,pcodeProgram* prg,int inizio);

bool contieneSegnaposto(const obj* t);
obj* nuovoModello(templateObj* t,const vector<obj*>& argomenti);

obj* templateObj::istanzia(const vector<obj*>& argomenti){
  // nello schema di una firma (inferenza): pila[T] con T da dedurre e' un modello, niente vincoli ne' cache
  for(obj* a:argomenti) if (contieneSegnaposto(a)) return nuovoModello(this,argomenti);
  // un tipo dedotto (una tupla) non sta ne' in pila ne' in cache: va tenuto vivo dove si puo' allocare. Con
  // l'istanziazione gia' in cache non serve, e non si paga
  vector<lockgc_ptr<obj>> vivi;
  auto tieniVivi=[&](){if (vivi.empty()) for(obj* a:argomenti) vivi.push_back(lockgc_ptr<obj>(a));};
  string p=parola();
  if (argomenti.size()!=parametri.size())
	throw domain_error(p+" "+nomeLungo()+" takes "+to_string(parametri.size())+" type arguments, got "+to_string(argomenti.size()));
  for(size_t i=0;i<argomenti.size();i++) {
	obj* a=argomenti[i];
	if (tipiValore[i]) {                                   // parametro valore: le regole di is, il with gira
	  tieniVivi();
	  verifica c;
	  c.regolaIs=true;
	  c.intp=interpCorrente;
	  if (!staIn(tipiValore[i],a,c))
		throw domain_error(p+" "+nomeLungo()+": "+(a==(obj*)theNil?string("nil"):stampaArgomento(a))+" is not a valid value for "+
		                   nomeArgomento(tipiValore[i])+" "+theStringIntern.get(parametri[i]));
	  continue;
	}
	if (a!=(obj*)theNil && a->comeTipo()==nullptr) throw domain_error(p+" "+nomeLungo()+": "+a->print()+" is not a type");
	for(obj* v:vincoli[i])
	  if (!sottotipo(a,v))
		throw domain_error(p+" "+nomeLungo()+": "+nomeArgomento(a)+" does not satisfy the constraint "+nomeArgomento(v)+" of "+theStringIntern.get(parametri[i]));
  }
  auto inCache=[&]()->obj* {
	for(auto& i:cache) {
	  bool uguali=true;
	  for(size_t k=0;k<argomenti.size() && uguali;k++)
		uguali=tipiValore[k]?valoriUguali(argomenti[k],i.argomenti[k]):
		                     sottotipo(argomenti[k],i.argomenti[k]) && sottotipo(i.argomenti[k],argomenti[k]);
	  if (uguali) return i.risultato;
	}
	return nullptr;
  };
  if (obj* r=inCache()) return r;
  tieniVivi();
  insieme::esclusivo e;                                    // la cache cresce, e contiene classi a meta': gli altri fermi
  if (e.si) if (obj* r=inCache()) return r;                // creata da un altro thread mentre si aspettava
  string n=theStringIntern.get(nome)+"[";
  for(size_t i=0;i<argomenti.size();i++) n+=(i?", ":"")+stampaArgomento(argomenti[i]);
  n+="]";
  if (genere!=CLASSE) return istanziaFunzione(argomenti,n);
  return istanziaClasse(argomenti,n);
}

classObj* templateObj::istanziaClasse(const vector<obj*>& argomenti,const string& n){
  classObj* c=new classObj(theStringIntern.add(n),modulo);
  c->origine=this;
  cache.push_back({argomenti,c,nullptr});                  // prima del corpo: nodo[T] dentro nodo la trova
  for(size_t i=0;i<parametri.size();i++) {
	// senza tipo dichiarato, come il nome di una classe; un parametro valore con il suo tipo
	c->aggiungi(parametri[i],tipiValore[i]?tipiValore[i]:theNil.get(),argomenti[i]);
	c->marcaCostanteNome(parametri[i]);
	c->parametriTipo.insert(parametri[i]);
  }
  try {
	eseguiCorpoClasse(c,prg,inizio);
  } catch (...) {
	for(size_t i=0;i<cache.size();i++) if (cache[i].risultato==c) {cache.erase(cache.begin()+i);break;}
	throw;
  }
  return c;
}

// il corpo di una classe istanziata: dall'inizio (subito dopo GENERIC_CLASS) all'ENDCLASS, con la
// classe come contesto, cosi' le basi vedono i parametri di tipo (class [T] B(mia[T])); in un
// interprete nuovo (pending_class di chi istanzia resta intatto), da eseguiProgramma, che e' gia'
// noinline: nessun altro punto di chiamata di run()
void eseguiCorpoClasse(classObj* c,pcodeProgram* prg,int inizio){
  eseguiProgramma(c,prg,inizio,c);
}

// --- funzioni generiche (change funzioni-generiche, D3) ---

// il contesto dei parametri di tipo di un'istanziazione di func/proc: T e il nome della funzione
// (l'istanziazione stessa, per la ricorsione), sopra il modulo dichiarante. Il frame della
// funzione lo ha come superlevel. Trasparente per LOAD_MODULE/STORE_MODULE (moduloOltre)
class contestoTipi: public contextObj {
  contextObj* proprietario;                                // modulo o classe: il nome della func e' qualificato da lui
public:
  vector<obj*> argomenti;                                  // gli argomenti di tipo (inherited in un metodo generico)
  templateObj* origine=nullptr;                            // la generica istanziata: un test ne cerca le leggi (sort-e-compare)
  explicit contestoTipi(contextObj* dichiarante,const vector<obj*>& a):contextObj(dichiarante),proprietario{dichiarante},argomenti{a}{}
  virtual void trace(Tracer& t) override {t(proprietario);if (origine) t(origine);for(obj* o:argomenti) t(o);contextObj::trace(t);}
  virtual string getName() const override {return proprietario->getName();}   // la func si stampa m.max[int], m.C.m[int]
  virtual string print() const override {return "<type parameters of "+proprietario->getName()+">";}
  virtual bool trasparente() const override {return true;}
  virtual contextObj* homeMetodo() override {return this;}
  // metodo generico: dichiarato, il corpo cerca come un metodo (frame, istanza, poi il modulo), non nella classe
  void dopoDichiarazioneMetodo() {superlevel=proprietario->getSuperlevel();}
  // metodo generico: la classe dichiarante (e' proprietario), nullptr per una func del modulo
  classObj* classe=nullptr;
  // l'intestazione di un metodo generico (tipi dei parametri e del risultato) si esegue sopra la
  // classe, a ENDCLASS gia' passato: la classe non risale piu' al modulo (C.x), quindi i suoi
  // membri e poi il modulo si cercano qui, come dal corpo della classe in costruzione
  virtual obj* load(int intern) override {
	obj* o=loadDirect(intern);
	if (o) return o;
	if (classe!=nullptr && superlevel==classe) {
	  o=classe->loadDirect(intern);
	  if (o) return o;
	  return classe->getSuperlevel()->load(intern);
	}
	return superlevel->load(intern);
  }
};

// la firma rieseguita con i parametri legati: dal tipo del risultato al FUNC/PROC, in un interprete
// nuovo (eseguiProgramma, nessun altro punto di chiamata di run()) con il contesto dei parametri;
// FUNC/PROC dichiara li' il nome e ferma la run(). In cache solo se riesce
obj* templateObj::istanziaFunzione(const vector<obj*>& argomenti,const string& n){
  lockgc_ptr<contestoTipi> ctx{new contestoTipi(modulo,argomenti)};
  ctx->origine=this;
  if (metodo) ctx->classe=static_cast<classObj*>(modulo);
  for(size_t i=0;i<parametri.size();i++) {
	ctx->aggiungi(parametri[i],tipiValore[i]?tipiValore[i]:theNil.get(),argomenti[i]);   // un parametro di tipo senza tipo dichiarato
	ctx->marcaCostanteNome(parametri[i]);
  }
  eseguiProgramma(ctx.get(),prg,inizio,nullptr,true);
  if (metodo) ctx->dopoDichiarazioneMetodo();
  int pos=ctx->posizioneDi(nome);
  procObj* f=pos<0?nullptr:dynamic_cast<procObj*>(ctx->slot(pos));
  if (f==nullptr) throw domain_error(string(parola())+" "+nomeLungo()+": the declaration did not produce a "+parola());
  f->rinomina(theStringIntern.add(n));
  cache.push_back({argomenti,f,ctx.get()});
  return f;
}

// moduloPerPosizione, ramo che fallisce: un frame di una func generica ha sopra il contesto dei
// parametri di tipo; se quello non ha il nome, si guarda il modulo sotto (D5)
__attribute__((noinline)) contextObj* contextObj::moduloOltre(contextObj* m,int pos,int intern){
  if (theSecondario && m->perFilo(pos,intern)) return m;  // change thread-a-turno: costanti e shared possedute
  if (!m->trasparente()) return nullptr;
  for(int n:m->forma->nomi) if (n==intern) return nullptr;  // pochi nomi: T, U, il nome della funzione
  m=m->superlevel;
  if (m!=nullptr && theSecondario && m->perFilo(pos,intern)) return m;
  if (m==nullptr || m->contestoPosizionale()!=m || !m->slotDichiarato(pos,intern)) return nullptr;
  return m;
}

// la classe istanziata dal template t nella gerarchia di k (k stessa o una base, a ogni livello);
// due diverse sono ambigue
static classObj* classeDelTemplate(classObj* k,templateObj* t,int parametro){
  classObj* trovata=nullptr;
  vector<classObj*> da={k};
  ankerl::unordered_dense::set<classObj*> viste;
  while (!da.empty()) {
	classObj* c=da.back();
	da.pop_back();
	if (!viste.insert(c).second) continue;
	if (c->origine==(obj*)t) {
	  if (trovata && trovata!=c)
		throw domain_error(theStringIntern.get(parametro)+" is ambiguous in "+k->getName()+": it inherits "+trovata->getName()+" and "+c->getName());
	  trovata=c;
	}
	for(classObj* b:c->basi()) da.push_back(b);
	for(classObj* b:c->conformita()) da.push_back(b);       // un contratto dell'interfaccia che nomina T (change iterable)
  }
  if (!trovata) throw domain_error("class "+k->getName()+" does not derive from "+t->nomeLungo());
  return trovata;
}

// a ENDCLASS (change verifica-parametri-valore): nella gerarchia di una classe (basi e classi di cui
// dichiara la conformita') ogni template generico ha al piu' un'istanziazione. Con due,
// class D(vector[int,10], vector[int,20]), un'istanza di D in uno slot vector[int,10] farebbe dedurre
// all'inferenza n = 20 (deduciModello prende la prima trovata), e un metodo che legge dim e' gia'
// ambiguo (classeDelTemplate)
void classObj::checkIstanziazioni(){
  ankerl::unordered_dense::map<obj*,classObj*> perTemplate;
  ankerl::unordered_dense::set<classObj*> viste;
  vector<classObj*> da={this};
  while (!da.empty()) {
	classObj* c=da.back();
	da.pop_back();
	if (!viste.insert(c).second) continue;
	if (c->origine) {
	  auto [it,nuovo]=perTemplate.emplace(c->origine,c);
	  if (!nuovo && it->second!=c) {
		const string a=it->second->getName(), b=c->getName();
		throw domain_error("class "+getName()+" inherits two instantiations of the generic class "+
		                   static_cast<templateObj*>(c->origine)->nomeLungo()+": "+min(a,b)+" and "+max(a,b));
	  }
	}
	for(classObj* b:c->baseClasses) da.push_back(b);
	for(classObj* i:c->implementClasses) da.push_back(i);
  }
}

// un template usato come tipo da un controllo vero (-c, is, switch type)
__attribute__((noinline,cold)) static void erroreSeTemplate(const obj* T){
  const templateObj* t=dynamic_cast<const templateObj*>(T);
  if (t) t->erroreGenerico();
  if (T==(const obj*)theCanaleNome.get()) static_cast<const canaleNome*>(T)->senzaTipo();
}

// istanza di una classe, oggetto creato "lazy"?
class instanceObj: public contextObj {
  friend class methObj;	
  friend class methFuncObj;
  classObj* theClass;
public:
  //
  virtual void trace(Tracer& t) override {t(theClass);if (osservatori) osservatori->trace(t);contextObj::trace(t);}
  virtual const obj* tipoDi() const override {return theClass;}
  classObj* classe() const {return theClass;}
  // v.Dict: tutti i nomi del layout della classe, anche i membri non ancora materializzati
  virtual void nomiDefiniti(vector<int>& n) const override {
	intero(guscio);
	const layout* l=layoutInUso();
	for (size_t p=0;p<l->nomi.size();p++) if (!localeSlot((int)p)) n.push_back(l->nomi[p]);
	for (auto& [k,x]:theClass->inoltri) n.push_back(k);     // change delega
  }
  virtual string descriviLocale() const override;
  //
  // l'istanza usa il layout della classe (purelexical.cpl 12.1): stesse posizioni per tutte le
  // istanze, nessuna mappa per istanza; gli slot restano vuoti (theUninit) fino al primo accesso
  bool congelato=false;                                    // const profondo (change const-profondo)
  int guscio=0;                                            // ceduta (change thread-a-turno): senza layout, ogni nome manca
  virtual genereCessione cessione() const override {return congelato?COMUNE:SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  bool inStampa() const {                                  // il suo Print e' in corso, in questo thread (change metodo-print)
	return std::find(theInStampa.begin(),theInStampa.end(),this)!=theInStampa.end();
  }
  bool doneFatto=false;                                    // Done gia' eseguito, a mano o dal GC (change done-e-call)
  virtual void call(int n,interp& in) override;            // i(...): i.Call(...)
  virtual void callPerNome(int n,interp& in) override;
  virtual bool chiamataPura() const override {
	if (theClass->posCall>=0) return theClass->slot(theClass->posCall)->chiamataPura();
	const obj* c=callInoltrato(theClass);
	return c==nullptr || c->chiamataPura();
  }
  static const obj* callInoltrato(const classObj* c);      // il Call del delegato, nullptr se non si inoltra
  obj* leggiInoltro(int intern,classObj* c);               // o.X con X inoltrato dalla classe c (change delega)
  bool scriviInoltro(int intern,obj* value);
  instanceObj* delegatoDi(int intern,const classObj::inoltro& x);
  void controllaCiclo(int intern);
  obj* inoltroSpeciale(const char* nome);                  // Slice, Eq...: il metodo legato del delegato, o l'errore
  virtual string nomeChiamata() const override {return "Call";}
  string testoDaPrint() const;
  virtual void congela() override;
  void dopoScritturaInvariante(int intern);                // change invarianti
  virtual bool istanzaCongelata() const override {return congelato;}
  elencoOsservatori* osservatori=nullptr;                  // chi osserva i suoi eventi (change eventi)
  virtual ~instanceObj() override {delete osservatori;}
  virtual void ricollega(int intern,obj* prima,obj* dopo) override;
  instanceObj(classObj* c):contextObj{c->superlevel}{theClass=c;prepara(c->layoutProprio());} // l'istanza vede il modulo della classe come sua base, cioè le procedure eseguite nell'istanza vedono quello che vede la classe come modulo
  virtual obj* load(int intern) override;
  virtual obj* loadDirect(int intern) override;
  virtual void store(int intern, obj* value) override;
  // salva solo se il nome e' dell'istanza (gia' creato o dichiarato nella classe), senza risalire: false se non e' suo
  virtual bool storeDirect(int intern, obj* value);
  void inizializzaCostante(int intern, obj* value);   // STORE_INIT (change costanti-attributo)
  virtual obj* slice(const obj* idx) override;             // c[i]: chiama c.Slice(i)
  virtual obj* eq(const obj* o) const override;            // c = o: c.Eq(o), o l'identita' senza Eq
  virtual void storeslice(obj* idx,obj* value) override;   // c[i]:=v: chiama c.Storeslice(i,v)
  virtual obj* multislice(const vector<obj*>& idx) override;                 // c[i,j]: c.Multislice(i,j)
  virtual void multistoreslice(const vector<obj*>& idx,obj* value) override; // c[i,j]:=v: c.Multistoreslice(v,i,j)
  obj* leggiAccessore(int intern);                         // o.X con get_X (nullptr: X non e' un accessore)
  obj* metodoDiIstanza(int intern);                        // i metodi di ogni istanza: o.Clone senza Clone, o.LoadAttr... (nullptr: altro)
  // change attributi-per-nome
  int nomeDefinito(const string& nome) const;              // il nome internato, se l'istanza puo' definirlo; altrimenti l'errore
  obj* leggiPerNome(const string& nome);
  void scriviPerNome(const string& nome,obj* value);
  obj* tipoPerNome(const string& nome);
  obj* tipoAttributo(int intern);
  void adattaPerNome(int intern,lockgc_ptr<obj>& value);
  instanceObj* copiaDiDefault(struct copiaProfonda& cp);   // la copia degli attributi (change clonazione)
  obj* leggiStato(obj* st);                                // o.S con S stato della classe: true/false
  bool scriviAccessore(int intern,obj* value);             // o.X:=v con set_X (false: X non e' un accessore)
  //
  virtual string print() const override {
	intero(guscio);
	if (theTestoProgramma && theClass->posPrint>=0 && !inStampa()) return testoDaPrint();
	return "<instance of "+theClass->getName()+">" ;
  }
};

// --- i locali di un metodo legato ad un'istanza
// la catena di ricerca e': locali del metodo -> istanza (senza risalire) -> superlevel
// il superlevel e' la "home" del metodo, cioe' il contesto dove e' definita la classe
// che contiene il metodo (il suo modulo), non il modulo della classe dell'istanza:
// un metodo ereditato da una classe importata vede i nomi del modulo dove e' scritto.
// L'istanza viene consultata prima della home, cosi' un campo dell'istanza nasconde
// un nome del modulo (la "cattura") e un metodo chiamato per nome trova la versione
// della classe concreta.

class methVars: public procVars {
protected:
  instanceObj* inst;
public:
  methVars(instanceObj* i,contextObj* home):procVars{home}{inst=i;frameDiMetodo=true;}
  obj* istanzaThis() const override {return inst;}
  //
  void trace(Tracer& t) override {t(inst);procVars::trace(t);}
  template<class F> void rilega(F f){obj* o=inst;f(o);inst=static_cast<instanceObj*>(o);}   // change thread-a-turno
  //
  obj* load(int intern) override {
	obj* o=this->loadDirect(intern);                      // i locali e i parametri del metodo
	if (o!=nullptr) return o;
	o=inst->loadDirect(intern);                           // i campi e i metodi dell'istanza
	if (o!=nullptr) return o;
	return this->superlevel->load(intern);                // la home del metodo
  }
  void store(int intern, obj* value) override {
	if (this->isLocal(intern)) {procVars::store(intern,value);return;}
	if (inst->storeDirect(intern,value)) return;
	this->superlevel->store(intern,value);
  }
  void rilascia() override;
  void recycle(instanceObj* i,contextObj* home){inst=i;superlevel=home;}
};

static pilaFrame<methVars> thePilaMethVarsMia;                     // del principale
static thread_local pilaFrame<methVars>* thePilaMethVars=&thePilaMethVarsMia;

void methVars::rilascia(){
  inst=nullptr;
  superlevel=nullptr;
  svuota();
  thePilaMethVars->rilascia(this);
}

class methFuncVars: public funcVars {
protected:
  instanceObj* inst;
public:
  methFuncVars(instanceObj* i,contextObj* home,obj* t,bool ad=true):funcVars{home,t,ad}{inst=i;frameDiMetodo=true;}
  obj* istanzaThis() const override {return inst;}
  //
  void trace(Tracer& t) override {t(inst);funcVars::trace(t);}
  template<class F> void rilega(F f){obj* o=inst;f(o);inst=static_cast<instanceObj*>(o);}
  //
  obj* load(int intern) override {
	obj* o=this->loadDirect(intern);                      // i locali e i parametri del metodo
	if (o!=nullptr) return o;
	o=inst->loadDirect(intern);                           // i campi e i metodi dell'istanza
	if (o!=nullptr) return o;
	return this->superlevel->load(intern);                // la home del metodo
  }
  void store(int intern, obj* value) override {
	if (this->isLocal(intern)) {funcVars::store(intern,value);return;}
	if (inst->storeDirect(intern,value)) return;
	this->superlevel->store(intern,value);
  }
  //
  void rilascia() override;
  void recycle(instanceObj* i,contextObj* home,obj* t,bool ad=true){inst=i;superlevel=home;result_type=t;result_value=theNil;result_adattabile=ad;}
};

static pilaFrame<methFuncVars> thePilaMethFuncVarsMia;                     // del principale
static thread_local pilaFrame<methFuncVars>* thePilaMethFuncVars=&thePilaMethFuncVarsMia;

void methFuncVars::rilascia(){
  inst=nullptr;
  superlevel=nullptr;
  svuota();
  result_type=nullptr;
  result_value=nullptr;
  thePilaMethFuncVars->rilascia(this);
}

class unboundMethObj: public procObj {
public:
  explicit unboundMethObj(const procObj* p,classObj* c):procObj{p->prg}{name=p->name;pc=p->pc;prm=p->prm;forma=p->forma;firmaT=p->firmaT;ctx=p->ctx;pura=p->pura;}
  virtual string print() const {return "<unbound methp "+ctx->getName()+"."+theStringIntern.get(name)+"("+prm->print()+") -- pcode>";}
  virtual void call(int parmCnt,interp& interpreter) override {throw domain_error("calling unbound method ... ");}
};

class unboundMethFuncObj: public funcObj {
public:
  explicit unboundMethFuncObj(const funcObj* f,classObj* c):funcObj{f->prg,f->result_type}{name=f->name;pc=f->pc;prm=f->prm;forma=f->forma;firmaT=f->firmaT;risultatoAdattabile=f->risultatoAdattabile;ctx=f->ctx;pura=f->pura;}
  virtual string print() const {return "<unbound methf "+stampaTipo(result_type)+" "+ctx->getName()+"."+theStringIntern.get(name)+"("+prm->print()+") -- pcode>";}
  virtual void call(int parmCnt,interp& interpreter) override {throw domain_error("calling unbound methodf ... ");}
};

// il metodo legato ad un'istanza: tiene il procObj originale (quello definito nella classe,
// condiviso con le classi derivate da addBaseClass) e l'istanza.
// ctx e' la home del metodo: il superlevel della classe che lo definisce (orig->ctx),
// cioe' il suo modulo, anche quando l'istanza e' di una classe derivata in un altro modulo.
class methObj: public procObj {
protected:
  const procObj* orig;
  instanceObj* inst;
public:
  //
  virtual void trace(Tracer& t) override {t(const_cast<procObj*>(orig));t(inst);procObj::trace(t);}
  //
  explicit methObj(instanceObj* i, const procObj* p):procObj{p->prg}{name=p->name;pc=p->pc;prm=p->prm;forma=p->forma;firmaT=p->firmaT;orig=p;inst=i;ctx=p->ctx->homeMetodo();pura=p->pura;}
  virtual string getName() const override {return orig->getName();}
  template<class F> void rilega(F f){obj* o=inst;f(o);inst=static_cast<instanceObj*>(o);}
  virtual genereCessione cessione() const override {return inst->cessione()==COMUNE?COMUNE:RIFIUTATO;}
  instanceObj* legato() const {return inst;}
  const procObj* originale() const {return orig;}
  virtual string print() const override {return "<methp "+getName()+"("+prm->print()+") -- pcode>";}
  virtual procVars* mkVars() override {
	methVars* r=thePilaMethVars->prendi();
	if (r!=nullptr) {r->recycle(inst,ctx);return r;}
	r=new methVars(inst,ctx);
	thePilaMethVars->aggiungi(r);
	return r;
  }
};

class methFuncObj: public funcObj {
protected:
  const funcObj* orig;
  instanceObj* inst;
public:
  //
  virtual void trace(Tracer& t) override {t(const_cast<funcObj*>(orig));t(inst);funcObj::trace(t);}
  //
  explicit methFuncObj(instanceObj* i, const funcObj* f):funcObj{f->prg,f->result_type}{name=f->name;pc=f->pc;prm=f->prm;forma=f->forma;firmaT=f->firmaT;risultatoAdattabile=f->risultatoAdattabile;orig=f;inst=i;ctx=f->ctx->homeMetodo();pura=f->pura;}
  virtual string getName() const override {return orig->getName();}
  const funcObj* originale() const {return orig;}
  template<class F> void rilega(F f){obj* o=inst;f(o);inst=static_cast<instanceObj*>(o);}
  virtual genereCessione cessione() const override {return inst->cessione()==COMUNE?COMUNE:RIFIUTATO;}
  instanceObj* legato() const {return inst;}
  virtual string print() const override {return "<methf "+stampaTipo(result_type)+" "+getName()+"("+prm->print()+") -- pcode>";}
  virtual procVars* mkVars() override {
	methFuncVars* r=thePilaMethFuncVars->prendi();
	if (r!=nullptr) {r->recycle(inst,ctx,result_type,risultatoAdattabile);return r;}
	r=new methFuncVars(inst,ctx,result_type,risultatoAdattabile);
	thePilaMethFuncVars->aggiungi(r);
	return r;
  }
};

// il metodo legato di un'istanza la cui classe ha invarianti (change invarianti): una chiamata da
// fuori dall'istanza (il chiamante non e' un metodo in esecuzione su di essa) controlla gli invarianti
// all'uscita normale. Solo queste classi pagano: nuovoMetodoLegato sceglie la sottoclasse
static void invariantiDopoChiamata(instanceObj* inst,interp& in,const string& chi);
// (change contratti-ereditati) la stessa sottoclasse controlla i post promessi dalle basi
static obj* nuovoMetodoLegato(instanceObj* i,const obj* m,const classObj* c);
static obj* avvolgi(obj* r,const struct strato& s);
class methObjInv: public methObj {
public:
  bool inv;
  const vector<promessa>* er;                              // della classe che ha dato il metodo; nullptr se non ce ne sono
  methObjInv(instanceObj* i,const procObj* p,bool v,const vector<promessa>* e):methObj{i,p},inv{v},er{e}{}
  virtual void call(int n,interp& in) override {
	bool esterno=inv && in.context->istanzaThis()!=inst;
	lockgc_ptr<obj> tieni{esterno?this:nullptr};              // C().m(): la chiamata toglie dallo stack l'unico riferimento
	if (er) chiamaPromesse(n,in,false,inst,*er);
	else methObj::call(n,in);
	if (esterno) invariantiDopoChiamata(inst,in,theStringIntern.get(name));
  }
  virtual void callPerNome(int n,interp& in) override {
	bool esterno=inv && in.context->istanzaThis()!=inst;
	lockgc_ptr<obj> tieni{esterno?this:nullptr};              // C().m(): la chiamata toglie dallo stack l'unico riferimento
	if (er) chiamaPromesse(n,in,true,inst,*er);
	else methObj::callPerNome(n,in);
	if (esterno) invariantiDopoChiamata(inst,in,theStringIntern.get(name));
  }
};
// un evento (change eventi): lo emette solo il codice che gira sulla stessa istanza, o nel modulo che lo dichiara
[[noreturn]] void erroreEmette(const procObj* p);
class eventObj: public procObj {
public:
  eventObj(int n,interp& i):procObj{n,i}{evento=true;}
  virtual void call(int n,interp& in) override {
	if (in.prg->modulo!=ctx) erroreEmette(this);
	procObj::call(n,in);
  }
  virtual void callPerNome(int n,interp& in) override {
	if (in.prg->modulo!=ctx) erroreEmette(this);
	procObj::callPerNome(n,in);
  }
};
class methObjEvento: public methObj {
  // l'invariante vale prima che giri chiunque: un osservatore puo' chiamare l'oggetto
  void prima(interp& in) {
	if (in.context->istanzaThis()!=inst) erroreEmette(orig);
	invariantiDopoChiamata(inst,in,theStringIntern.get(name));
  }
public:
  using methObj::methObj;
  virtual void call(int n,interp& in) override {prima(in);methObj::call(n,in);}
  virtual void callPerNome(int n,interp& in) override {prima(in);methObj::callPerNome(n,in);}
};
class methFuncObjInv: public methFuncObj {
public:
  bool inv;
  const vector<promessa>* er;
  methFuncObjInv(instanceObj* i,const funcObj* f,bool v,const vector<promessa>* e):methFuncObj{i,f},inv{v},er{e}{}
  virtual void call(int n,interp& in) override {
	bool esterno=inv && in.context->istanzaThis()!=inst;
	lockgc_ptr<obj> tieni{esterno?this:nullptr};              // C().m(): la chiamata toglie dallo stack l'unico riferimento
	if (er) chiamaPromesse(n,in,false,inst,*er);
	else methFuncObj::call(n,in);
	if (esterno) invariantiDopoChiamata(inst,in,theStringIntern.get(name));
  }
  virtual void callPerNome(int n,interp& in) override {
	bool esterno=inv && in.context->istanzaThis()!=inst;
	lockgc_ptr<obj> tieni{esterno?this:nullptr};              // C().m(): la chiamata toglie dallo stack l'unico riferimento
	if (er) chiamaPromesse(n,in,true,inst,*er);
	else methFuncObj::callPerNome(n,in);
	if (esterno) invariantiDopoChiamata(inst,in,theStringIntern.get(name));
  }
};

// --- la delega (change delega) ---
// i frame in cui si valutano, con this = il decoratore, i contratti e gli stati scritti in un'altra classe: un nome
// nudo che l'istanza non ha ma inoltra si legge dal delegato (width e' s.width). Fuori dalle pile: li tiene un lock
static thread_local vector<contextObj*> theFrameNudi;                 // quelli in uso: anche a loro si cede (change thread-a-turno)
template<class V> class varsInoltro: public V {
public:
  using V::V;
  obj* load(int intern) override {
	obj* o=this->loadDirect(intern);
	if (o!=nullptr) return o;
	o=this->inst->loadDirect(intern);
	if (o!=nullptr) return o;
	if (this->inst->classe()->inoltri.count(intern)) return this->inst->load(intern);
	return this->superlevel->load(intern);
  }
  void rilascia() override {theFrameNudi.pop_back();this->svuota();this->unlock();}
};
template<class M,class V> class methNudo: public M {
public:
  using M::M;
  procVars* mkVars() override {
	V* r;
	if constexpr (is_base_of<funcObj,M>::value) r=new V(this->inst,this->ctx,this->result_type,this->risultatoAdattabile);
	else r=new V(this->inst,this->ctx);
	r->lock();
	theFrameNudi.push_back(r);
	return r;
  }
};
typedef methNudo<methObj,varsInoltro<methVars>> methObjNudo;
typedef methNudo<methFuncObj,varsInoltro<methFuncVars>> methFuncObjNudo;

// un metodo inoltrato: quello del delegato, piu' che cosa controllare per ogni oggetto attraversato, dal delegato
// (strati[0]) al decoratore piu' esterno: gli invarianti, se la chiamata viene da fuori di lui, e i post promessi
struct strato {instanceObj* inst;bool inv;const vector<promessa>* er;};
template<class M> static void chiamaInoltrata(M* m,const vector<strato>& strati,int n,interp& in,bool nomi){
  vector<char> esterno;
  vector<promessaSu> pp;
  for (size_t k=0;k<strati.size();k++) {
	esterno.push_back(strati[k].inv && in.context->istanzaThis()!=strati[k].inst);
	if (strati[k].er) for (const promessa& p:*strati[k].er) pp.push_back({&p,strati[k].inst,k>0});
  }
  int nome=m->nomeIntern();                                // la chiamata toglie m dallo stack: chi chiama lo tiene
  if (!pp.empty()) m->chiamaPromesse(n,in,nomi,pp);
  else if (nomi) m->base_callPerNome(n,in);
  else m->base_call(n,in);
  for (size_t k=0;k<strati.size();k++) if (esterno[k]) invariantiDopoChiamata(strati[k].inst,in,theStringIntern.get(nome));
}
template<class M,class F> class methInoltro: public M {
public:
  vector<strato> strati;
  methInoltro(instanceObj* i,const F* f,vector<strato>&& s):M{i,f},strati{std::move(s)}{}
  void trace(Tracer& t) override {for (strato& s:strati) t(s.inst);M::trace(t);}
  void base_call(int n,interp& in) {M::call(n,in);}
  void base_callPerNome(int n,interp& in) {M::callPerNome(n,in);}
  void call(int n,interp& in) override {
	lockgc_ptr<obj> tieni{this};
	chiamaInoltrata(this,strati,n,in,false);
  }
  void callPerNome(int n,interp& in) override {
	lockgc_ptr<obj> tieni{this};
	chiamaInoltrata(this,strati,n,in,true);
  }
};
typedef methInoltro<methObj,procObj> methObjInoltro;
typedef methInoltro<methFuncObj,funcObj> methFuncObjInoltro;

// change done-e-call: il Done della classe legato all'istanza. Il corpo si esegue una volta sola, e senza
// gli invarianti: l'oggetto non serve piu'. inherited() lega invece il Done della base, un metodo come gli altri
class methObjDone: public methObj {
public:
  using methObj::methObj;
  virtual void call(int n,interp& in) override {
	if (n==0) {
	  if (inst->doneFatto) {in.stack[in.sp]=theNil;return;}
	  inst->doneFatto=true;
	}
	methObj::call(n,in);
  }
};

// un template di metodo generico letto da un'istanza (change metodi-generici, D3): l'istanziazione
// si lega all'istanza; chiamato senza argomenti di tipo e' l'errore "is generic"
// --- inferenza degli argomenti di tipo (change inferenza-generici)

// un parametro di tipo da dedurre, nello schema della firma di un template: non contiene niente,
// cosi' le sonde della dichiarazione (tipoAdattabile) non deducono niente
// il genere SEGNAPOSTO ha due classi: variabile (T) o modello (pila[T]); le distingue il campo
class segnaposto: public obj, public tipo {
public:
  const bool variabile;
  explicit segnaposto(bool v):variabile{v}{}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::SEGNAPOSTO;}
  virtual bool contieneValore(const obj*,verifica&) const override {return false;}
  virtual bool accettaSottotipo(const obj*) const override {return false;}
};

class variabileTipo: public segnaposto {
public:
  int indice;                                              // posizione nei parametri del template
  int nome;
  bool valore;                                             // un parametro valore (change parametri-valore)
  variabileTipo(int i,int n,bool v=false):segnaposto{true},indice{i},nome{n},valore{v}{}
  virtual string print() const override {return theStringIntern.get(nome);}
};

// pila[T] nello schema: il template di classe con gli argomenti, alcuni da dedurre (D2)
class modelloIstanza: public segnaposto {
public:
  templateObj* t;
  vector<obj*> argomenti;
  modelloIstanza(templateObj* tt,const vector<obj*>& a):segnaposto{false},t{tt},argomenti{a}{}
  virtual void trace(Tracer& tr) override {tr(t);for(obj* o:argomenti) tr(o);}
  virtual string print() const override {
	string r=t->nomeLungo()+"[";
	for(size_t i=0;i<argomenti.size();i++) r+=(i?", ":"")+stampaTipo(argomenti[i]);
	return r+"]";
  }
};

obj* nuovoModello(templateObj* t,const vector<obj*>& argomenti){return new modelloIstanza(t,argomenti);}

// il tipo t contiene un parametro da dedurre?
bool contieneSegnaposto(const obj* t){
  const tipo* tp=t?t->comeTipo():nullptr;
  if (tp==nullptr) return false;
  switch (tp->genere()) {
	case genereTipo::SEGNAPOSTO: return true;
	case genereTipo::ARRAY: return contieneSegnaposto(static_cast<const arrayType*>(t)->elem());
	case genereTipo::DICT: return contieneSegnaposto(static_cast<const dictType*>(t)->elem());
	case genereTipo::GENERATORE: return contieneSegnaposto(static_cast<const generatorType*>(t)->elem());
	case genereTipo::THREAD: return contieneSegnaposto(static_cast<const threadType*>(t)->elem());
	case genereTipo::CANALE: return contieneSegnaposto(static_cast<const channelType*>(t)->elem());
	case genereTipo::NOT: return contieneSegnaposto(static_cast<const notType*>(t)->inter());
	case genereTipo::WITH: return contieneSegnaposto(static_cast<const withType*>(t)->tipoBase());
	case genereTipo::TUPLA:
	  for(const obj* o:static_cast<const tupleType*>(t)->tipi()) if (contieneSegnaposto(o)) return true;
	  return false;
	case genereTipo::UNIONE:
	  for(const obj* o:static_cast<const orType*>(t)->alts()) if (contieneSegnaposto(o)) return true;
	  return false;
	case genereTipo::FIRMA: {
	  const firmaType* f=static_cast<const firmaType*>(t);
	  for(auto& p:f->elenco()) if (contieneSegnaposto(p.tipo)) return true;
	  return contieneSegnaposto(f->risultatoFirma());
	}
	default: return false;
  }
}

// lo schema: l'intestazione eseguita una volta con ogni parametro legato a un segnaposto (D1);
// la func dichiarata non va in cache, se ne tiene la firma
firmaType* templateObj::schemaFirma(){
  if (schema!=nullptr) return schema;
  insieme::esclusivo e;
  if (schema!=nullptr) return schema;
  lockgc_ptr<contestoTipi> ctx{new contestoTipi(modulo,vector<obj*>{})};
  if (metodo) ctx->classe=static_cast<classObj*>(modulo);
  for(size_t i=0;i<parametri.size();i++) {
	obj* v=new variabileTipo((int)i,parametri[i],tipiValore[i]!=nullptr);
	ctx->argomenti.push_back(v);                           // tracciato dal contesto
	ctx->aggiungi(parametri[i],theNil,v);
	ctx->marcaCostanteNome(parametri[i]);
  }
  eseguiProgramma(ctx.get(),prg,inizio,nullptr,true);
  int pos=ctx->posizioneDi(nome);
  procObj* f=pos<0?nullptr:dynamic_cast<procObj*>(ctx->slot(pos));
  const obj* ft=f?f->tipoDi():nullptr;                    // la firma della func dichiarata
  if (ft==nullptr || dynamic_cast<const firmaType*>(ft)==nullptr)
	throw domain_error(string(parola())+" "+nomeLungo()+": the declaration did not produce a "+parola());
  firmaType* s=const_cast<firmaType*>(static_cast<const firmaType*>(ft));
  const vector<parametroFirma>& ps=s->elenco();
  abbina.nomi.clear();
  abbina.perRif.clear();
  for(size_t j=0;j<ps.size();j++) {
	abbina.nomi.push_back(ps[j].nome);
	abbina.perRif.push_back(ps[j].perRif);
	if (ps[j].variadico=='.') abbina.posVA=(int)j;
	if (ps[j].variadico=='*') abbina.posVD=(int)j;
  }
  abbina.chiamato=theStringIntern.get(nome);
  abbina.troppo="too many parameters calling "+abbina.chiamato;
  schema=s;
  return schema;
}

// i legami in corso: per parametro il tipo dedotto (nullptr = nessuna informazione); i tipi
// costruiti al momento (tuple) restano bloccati finche' l'istanziazione non li ha in cache
struct legamiTipo {
  templateObj* t;
  vector<obj*> v;
  vector<lockgc_ptr<obj>> vivi;
  void lega(int k,obj* ty) {
	obj* c=v[k];
	if (c==nullptr) {v[k]=ty;return;}
	if (t->tipiValore[k]) {                                // un valore: uguale, niente allargamenti
	  if (valoriUguali(c,ty)) return;
	  throw domain_error("cannot infer "+theStringIntern.get(t->parametri[k])+" of "+t->parola()+" "+t->nomeLungo()+": "+
	                     stampaArgomento(c)+" and "+stampaArgomento(ty));
	}
	if (sottotipo(c,ty) && sottotipo(ty,c)) return;
	bool cInt=sottotipo(c,theIntType.get()) && sottotipo(theIntType.get(),c);
	bool cFloat=sottotipo(c,theFloatType.get()) && sottotipo(theFloatType.get(),c);
	bool tInt=sottotipo(ty,theIntType.get()) && sottotipo(theIntType.get(),ty);
	bool tFloat=sottotipo(ty,theFloatType.get()) && sottotipo(theFloatType.get(),ty);
	if ((cInt && tFloat) || (cFloat && tInt)) {v[k]=theFloatType.get();return;}
	throw domain_error("cannot infer "+theStringIntern.get(t->parametri[k])+" of "+t->parola()+" "+t->nomeLungo()+": "+
	                   nomeArgomento(c)+" and "+nomeArgomento(ty));
  }
  // il tipo di un valore: tipoDi(), per una tupla la tupla dei tipi dei suoi elementi
  obj* tipoValore(obj* x) {
	if (x->tipoDi()==theTuplaValore.get()) {
	  tupleObj* tu=static_cast<tupleObj*>(x);
	  lockgc_ptr<obj> tt{new tupleType()};
	  vivi.push_back(tt);
	  for(obj* e:tu->a) static_cast<tupleType*>(tt.get())->addSubType(e==(obj*)theNil?theNil.get():tipoValore(e));
	  return tt.get();
	}
	return const_cast<obj*>(x->tipoDi());
  }
  void deduci(const obj* P,obj* x);
  void deduciTipo(const obj* P,const obj* S);
  void deduciModello(const modelloIstanza* m,classObj* k);
};

static templateObj* theCompare=nullptr;                    // nullptr finche' nessuno legge uno dei due nomi (caricaPredefinito)
static templateObj* theIterable=nullptr;
static lockgc_ptr<obj> theTipoRiga;                        // str!, il tipo di quello che danno file e pipe

// il tipo degli elementi di un tipo nativo che vale come Iterable (change iterable): generator[T], channel[T], file.File, file.MemFile,
// file.Pipe e i loro stati. false: gli altri
static __attribute__((noinline,cold)) bool elementoNativo(const obj* S,const obj*& e){
  const tipo* t=S?S->comeTipo():nullptr;
  if (t==nullptr) return false;
  const genereTipo g=t->genere();
  if (g==genereTipo::GENERATORE) {e=static_cast<const generatorType*>(S)->elem();return true;}
  if (g==genereTipo::CANALE) {e=static_cast<const channelType*>(S)->elem();return true;}
  if (g!=genereTipo::STATO_FILE && g!=genereTipo::STATO_PIPE && S!=(const obj*)theFileType.get() && S!=(const obj*)theMemFileType.get() && S!=tipoPipe()) return false;
  if (theTipoRiga.get()==nullptr) {insieme::esclusivo e;if (theTipoRiga.get()==nullptr) theTipoRiga=new notType(theStrType);}
  e=theTipoRiga;
  return true;
}
// T e' Iterable[U] e un valore di tipo nativo S gli va bene
static __attribute__((noinline,cold)) bool iterabileNativo(const classObj* T,const obj* S){
  const obj* e=nullptr;
  return theIterable!=nullptr && T->origine==theIterable && elementoNativo(S,e) &&
         sottotipo(e,const_cast<classObj*>(T)->slot(T->posizioneDi(theIterable->parametri[0])));
}

// dal valore x per il tipo del parametro P (D3)
void legamiTipo::deduci(const obj* P,obj* x){
  if (x==(obj*)theNil) return;
  const tipo* tp=P?P->comeTipo():nullptr;
  if (tp==nullptr) return;
  switch (tp->genere()) {
	case genereTipo::SEGNAPOSTO:
	  if (static_cast<const segnaposto*>(P)->variabile) {
		// un parametro valore scritto come tipo di un parametro (n x) non dice niente: solo dai modelli
		if (!static_cast<const variabileTipo*>(P)->valore) lega(static_cast<const variabileTipo*>(P)->indice,tipoValore(x));
	  }
	  else if (instanceObj* in=dynamic_cast<instanceObj*>(x)) deduciModello(static_cast<const modelloIstanza*>(P),in->classe());
	  else deduciTipo(P,x->tipoDi());                       // un generatore o un file per Iterable[T] (change iterable)
	  return;
	case genereTipo::NOT: deduci(static_cast<const notType*>(P)->inter(),x); return;
	case genereTipo::ARRAY:
	  if (arrayObj* a=dynamic_cast<arrayObj*>(x)) {
		const obj* E=static_cast<const arrayType*>(P)->elem();
		if (a->marchio!=nullptr) deduciTipo(E,static_cast<const arrayType*>(a->marchio)->elem());
		else for(obj* e:a->a) deduci(E,e);
	  }
	  return;
	case genereTipo::DICT:
	  if (dictObj* d=dynamic_cast<dictObj*>(x)) {
		const obj* E=static_cast<const dictType*>(P)->elem();
		if (d->marchio!=nullptr) deduciTipo(E,static_cast<const dictType*>(d->marchio)->elem());
		else for(auto& [k,e]:d->valori()) deduci(E,e);
	  }
	  return;
	case genereTipo::TUPLA:
	  if (tupleObj* tu=dynamic_cast<tupleObj*>(x)) {
		const vector<obj*>& ts=static_cast<const tupleType*>(P)->tipi();
		if (ts.size()==tu->a.size()) for(size_t i=0;i<ts.size();i++) deduci(ts[i],tu->a[i]);
	  }
	  return;
	case genereTipo::GENERATORE: case genereTipo::THREAD: case genereTipo::CANALE: deduciTipo(P,x->tipoDi()); return;
	default: return;                                       // unioni, firme, with, tipi senza parametri
  }
}

// dal tipo S (marchio, tipo dichiarato di @v, argomento di una classe istanziata) per il tipo P
void legamiTipo::deduciTipo(const obj* P,const obj* S){
  const tipo* tp=P?P->comeTipo():nullptr;
  if (tp==nullptr || S==nullptr) return;
  const tipo* ts=S->comeTipo();
  switch (tp->genere()) {
	case genereTipo::SEGNAPOSTO:
	  if (static_cast<const segnaposto*>(P)->variabile) lega(static_cast<const variabileTipo*>(P)->indice,const_cast<obj*>(S));
	  else if (const classObj* k=dynamic_cast<const classObj*>(S)) deduciModello(static_cast<const modelloIstanza*>(P),const_cast<classObj*>(k));
	  else {
		const modelloIstanza* m=static_cast<const modelloIstanza*>(P);
		const obj* e=nullptr;
		if (theIterable!=nullptr && m->t==theIterable && elementoNativo(S,e)) deduciTipo(m->argomenti[0],e);
	  }
	  return;
	case genereTipo::NOT:
	  deduciTipo(static_cast<const notType*>(P)->inter(),ts && ts->genere()==genereTipo::NOT?static_cast<const notType*>(S)->inter():S);
	  return;
	case genereTipo::ARRAY:
	  if (ts && ts->genere()==genereTipo::ARRAY) deduciTipo(static_cast<const arrayType*>(P)->elem(),static_cast<const arrayType*>(S)->elem());
	  return;
	case genereTipo::THREAD:
	  if (ts && ts->genere()==genereTipo::THREAD) deduciTipo(static_cast<const threadType*>(P)->elem(),static_cast<const threadType*>(S)->elem());
	  return;
	case genereTipo::CANALE:
	  if (ts && ts->genere()==genereTipo::CANALE) deduciTipo(static_cast<const channelType*>(P)->elem(),static_cast<const channelType*>(S)->elem());
	  return;
	case genereTipo::GENERATORE:
	  if (ts && ts->genere()==genereTipo::GENERATORE) deduciTipo(static_cast<const generatorType*>(P)->elem(),static_cast<const generatorType*>(S)->elem());
	  return;
	case genereTipo::DICT:
	  if (ts && ts->genere()==genereTipo::DICT) deduciTipo(static_cast<const dictType*>(P)->elem(),static_cast<const dictType*>(S)->elem());
	  return;
	case genereTipo::TUPLA:
	  if (ts && ts->genere()==genereTipo::TUPLA) {
		const vector<obj*>& a=static_cast<const tupleType*>(P)->tipi();
		const vector<obj*>& b=static_cast<const tupleType*>(S)->tipi();
		if (a.size()==b.size()) for(size_t i=0;i<a.size();i++) deduciTipo(a[i],b[i]);
	  }
	  return;
	default: return;
  }
}

// pila[T] da un'istanza di classe k: la classe della gerarchia di k istanziata dal template del
// modello (la prima trovata), e i suoi argomenti per ciascun argomento del modello
void legamiTipo::deduciModello(const modelloIstanza* m,classObj* k){
  vector<classObj*> da={k};
  ankerl::unordered_dense::set<classObj*> viste;
  while (!da.empty()) {
	classObj* c=da.back();
	da.pop_back();
	if (!viste.insert(c).second) continue;
	if (c->origine==(obj*)m->t) {
	  for(size_t i=0;i<m->argomenti.size() && i<m->t->parametri.size();i++) {
		int pos=c->posizioneDi(m->t->parametri[i]);
		if (pos>=0) deduciTipo(m->argomenti[i],c->slot(pos));
	  }
	  return;
	}
	// anche le classi di cui dichiara la conformita' (change verifica-parametri-valore), come
	// derivaDa per -c: un'istanza che -c accetta in uno slot vector[int,10] deduce 10. Per
	// checkIstanziazioni la gerarchia ha al piu' un'istanziazione del template, quindi l'ordine
	// della visita non conta
	for(classObj* b:c->basi()) da.push_back(b);
	for(classObj* b:c->conformita()) da.push_back(b);
  }
}

// la chiamata senza argomenti di tipo (D4): abbina gli elementi della pila ai parametri dello schema,
// deduce, e da' gli argomenti per istanzia
vector<obj*> templateObj::inferisci(int n,interp& i,bool perNome){
  firmaType* f=schemaFirma();
  const vector<parametroFirma>& ps=f->elenco();
  int posVA=abbina.posVA,posVD=abbina.posVD;
  vector<obj*> extra;
  vector<pair<int,obj*>> extraNomi;
  // resize, non assign ne' il costruttore con il valore: un altro punto di chiamata di quelle funzioni
  // cambia come gcc le espande in procObj::call (assign: +0.9% Ir su fib(22), misurato)
  vector<obj*> fonte;
  if (!perNome) fonte.resize(ps.size());
  if (perNome) fonte=abbinaArgomenti(i,i.sp-n+1,n,abbina.nomi,abbina.chiamato,
                                     posVA,posVD,&extra,&extraNomi,&abbina.perRif);
  else {                                                   // per posizione: come initParms, senza nomi ne' referenze
	int limite=posVA>=0?posVA:(posVD>=0?posVD:(int)ps.size());
	for(int e=0;e<n;e++) {
	  obj* x=i.stack[i.sp-n+1+e];
	  if (e<limite) fonte[e]=x;
	  else if (posVA>=0) extra.push_back(x);
	  else throw domain_error(abbina.troppo);
	}
  }
  legamiTipo L{this,vector<obj*>(parametri.size(),nullptr),{}};
  for(size_t j=0;j<ps.size();j++) {
	obj* x=fonte[j];
	if (x==nullptr) continue;
	if (ps[j].perRif) {                                    // @v: il tipo dichiarato della variabile
	  if (refObj* r=dynamic_cast<refObj*>(x)) L.deduciTipo(ps[j].tipo,r->ctx->tipoSlot(r->pos));
	} else L.deduci(ps[j].tipo,x);
  }
  if (posVA>=0) for(obj* x:extra) L.deduci(ps[posVA].tipo,x);
  if (posVD>=0) for(auto& [k,x]:extraNomi) L.deduci(ps[posVD].tipo,x);
  for(size_t k=0;k<parametri.size();k++)
	if (L.v[k]==nullptr)
	  throw domain_error("cannot infer "+theStringIntern.get(parametri[k])+" of "+parola()+" "+nomeLungo()+": give its type arguments");
  return L.v;
}

// un template letto per nome e chiamato: la func (o il metodo non legato) istanziata al suo posto
__attribute__((noinline)) void templateObj::call(int n,interp& i){
  if (genere==CLASSE) erroreGenerico();
  obj* f=istanziaValore(inferisci(n,i,false));
  i.stack[i.sp-n]=f;
  f->call(n,i);
}
__attribute__((noinline)) void templateObj::callPerNome(int n,interp& i){
  if (genere==CLASSE) erroreGenerico();
  obj* f=istanziaValore(inferisci(n,i,true));
  i.stack[i.sp-n]=f;
  f->callPerNome(n,i);
}

class templateLegato: public obj {
public:
  instanceObj* inst;
  templateObj* t;
  vector<strato> strati;                                   // un metodo generico inoltrato: i decoratori (change delega)
  templateLegato(instanceObj* i,templateObj* tt):inst{i},t{tt}{}
  virtual genereCessione cessione() const override {return inst->cessione()==COMUNE?COMUNE:RIFIUTATO;}
  virtual bool chiamataPura() const override {return t->chiamataPura();}
  virtual string nomeChiamata() const override {return t->nomeChiamata();}
  virtual void trace(Tracer& tr) override {tr(inst);tr(t);for (strato& s:strati) tr(s.inst);}
  virtual string print() const override {return t->print();}
  // chiamato senza argomenti di tipo: inferiti dagli argomenti (change inferenza-generici)
  virtual void call(int n,interp& i) override {
	obj* f=istanzia(t->inferisci(n,i,false));
	i.stack[i.sp-n]=f;                                    // il metodo legato al posto del template
	f->call(n,i);
  }
  virtual void callPerNome(int n,interp& i) override {
	obj* f=istanzia(t->inferisci(n,i,true));
	i.stack[i.sp-n]=f;
	f->callPerNome(n,i);
  }
  virtual obj* slice(const obj* idx) override {return istanzia(vector<obj*>{const_cast<obj*>(idx)});}
  obj* istanzia(const vector<obj*>& argomenti) {return lega(t->istanzia(argomenti));}
  obj* lega(obj* f);
};

// come valore: un'istanziazione di un template di metodo letto dalla classe (C.m[int]) e' non legata
obj* templateObj::istanziaValore(const vector<obj*>& argomenti){
  obj* r=istanzia(argomenti);
  if (!metodo || r->procType()==0) return r;              // un modello resta tale
  classObj* c=static_cast<classObj*>(modulo);
  if (r->procType()==2) return new unboundMethFuncObj(static_cast<const funcObj*>(r),c);
  return new unboundMethObj(static_cast<const procObj*>(r),c);
}

classObj::classObj(int n, contextObj* c):contextObj{c}{
  name=n;
}

obj* classObj::loadDirect(int intern) { 
  int pos=posizioneDi(intern);  // --- Questo è poco efficiente: continua a cercare quello che non viene trovato nella classe, costa un po' di più il passaggio dall'istanza al modulo
  if (pos>=0){
	obj* res=slot(pos);
	// trovato nella classe, crea nell'istanza
	switch (res->procType()){
	  case 0:return res;
	  case 1:return new unboundMethObj(dynamic_cast<const procObj*>(res),this);
	  case 2:return new unboundMethFuncObj(dynamic_cast<const funcObj*>(res),this);
    }
  }	 
  return nullptr;
}

// C.x dopo ENDCLASS arriva solo da un accesso con il punto: un membro local e' un errore
// (change nomi-locali). Durante la costruzione il corpo della classe usa i nomi nudi
static inline void classeLocale(const classObj* c,int intern){
  int p=c->posizioneNelLayout(intern);
  if (p>=0 && c->localeSlot(p)) erroreLocale(intern,c);
}

obj* classObj::load(int intern) { 
  if (!inCostruzione) classeLocale(this,intern);
  if (theSecondario && !inCostruzione) variabileDiClasse(this,intern);
  obj* o=loadDirect(intern);
  if (o!=nullptr) return o;
  if (inCostruzione) return superlevel->load(intern);     // dal corpo della classe: il modulo
  auto it=inoltri.find(intern);                            // un enum dell'interfaccia (change delega)
  if (it!=inoltri.end() && it->second.genere=='v') return it->second.membro;
  throw domain_error("name '"+theStringIntern.get(intern)+"' not found in class "+getName());
}

void classObj::store(int intern, obj* value) {
  if (!inCostruzione) classeLocale(this,intern);
  if (theSecondario && !inCostruzione) variabileDiClasse(this,intern);
  if (flagSlot(posizioneDi(intern))&layout::FLAG_OSSERVATO)
	throw domain_error("class "+getName()+": "+theStringIntern.get(intern)+" is observed and can be assigned only in an instance");
  contextObj::store(intern,value);
}

// il metodo dello slot pos della classe (un metodo speciale, controllato da checkMetodiSpeciali)
// legato all'istanza: lo slot dell'istanza non si materializza, quindi la sua stampa non cambia
obj* classObj::legaMetodo(int pos,instanceObj* i){
  return nuovoMetodoLegato(i,slot(pos),this);
}

// un metodo (proc o func) legato all'istanza; con gli invarianti la sottoclasse che li controlla
// c: la classe da cui viene (quella dell'istanza, o la base di inherited), per i post che m deve mantenere
obj* templateLegato::lega(obj* f) {
  obj* r=nuovoMetodoLegato(inst,f,inst->classe());
  for (const strato& s:strati) {lockgc_ptr<obj> tieni{r};r=avvolgi(r,s);}
  return r;
}
static obj* nuovoMetodoLegato(instanceObj* i,const obj* m,const classObj* c){
  intero(i->guscio);
  bool inv=!i->classe()->invarianti.empty();
  const vector<promessa>* er=nullptr;
  if (!c->ereditate.empty()) {
	auto it=c->ereditate.find(static_cast<const procObj*>(m)->nomeIntern());
	if (it!=c->ereditate.end()) er=&it->second;
  }
  if (const_cast<obj*>(m)->procType()==2) {
	const funcObj* f=static_cast<const funcObj*>(m);
	if (inv || er) return new methFuncObjInv(i,f,inv,er);
	return new methFuncObj(i,f);
  }
  const procObj* p=static_cast<const procObj*>(m);
  if (i->classe()->posDone>=0 && m==i->classe()->slot(i->classe()->posDone)) return new methObjDone(i,p);
  if (p->evento) return new methObjEvento(i,p);
  if (inv || er) return new methObjInv(i,p,inv,er);
  return new methObj(i,p);
}

// inherited (change chiamata-ereditata): il metodo intern definito nelle basi di questa classe (la
// classe in cui inherited e' scritto), legato all'istanza. Lo slot di una base ha gia' la versione
// visibile in quella base, propria o ereditata (expandBaseClasses). Lo stesso metodo arrivato per due
// strade non e' ambiguo
// Con base>=0 (X.m, change chiamata-base-qualificata) si guarda solo quella base. Nel messaggio di
// ambiguita' le basi col nome semplice se sono nel modulo della classe, altrimenti <modulo>.<nome>
__attribute__((noinline)) obj* classObj::metodoDelleBasi(int intern,instanceObj* i,int base){
  obj* trovato=nullptr;
  classObj* da=nullptr;
  string nome=theStringIntern.get(intern);
  if (base>=0){
	if (base>=(int)baseClasses.size()) throw domain_error("inherited: invalid base");
	classObj* b=baseClasses[base];
	int pos=b->posizioneDi(intern);
	if (pos<0 && !b->inoltri.count(intern)) throw domain_error("inherited: "+b->getName()+" does not define "+nome);
	if (pos>=0) trovato=b->slot(pos);
	da=b;
	if (pos>=0 && trovato->procType()==0 && !trovato->templateDiMetodo()) throw domain_error("inherited: "+nome+" is not a method");
  } else {
	vector<classObj*> definite;
	for(classObj* b:baseClasses){
	  int pos=b->posizioneDi(intern);
	  if (pos<0) continue;
	  obj* v=b->slot(pos);
	  if (v->procType()==0 && !v->templateDiMetodo()) throw domain_error("inherited: "+nome+" is not a method");
	  if (trovato!=nullptr && trovato!=v) definite.push_back(b);
	  else if (trovato==nullptr) {trovato=v;da=b;definite.push_back(b);}
	}
	if (definite.size()>1){
	  string r;
	  for(size_t k=0;k<definite.size();k++){
		classObj* b=definite[k];
		string n=b->getSuperlevel()==getSuperlevel()?theStringIntern.get(b->name):b->getName();
		r+=(k==0?"":k+1==definite.size()?" or ":", ")+n+"."+nome;
	  }
	  throw domain_error("inherited: "+nome+" is ambiguous in "+getName()+": call "+r);
	}
  }
  // un membro che una base inoltra (change delega)
  if (trovato==nullptr) {
	classObj* prima=nullptr;
	for(classObj* b:baseClasses){
	  auto it=b->inoltri.find(intern);
	  if (it==b->inoltri.end() || (base>=0 && b!=baseClasses[base])) continue;
	  if (it->second.genere!='m') throw domain_error("inherited: "+nome+" is not a method");
	  if (prima!=nullptr && prima->inoltri.at(intern).delegato!=it->second.delegato)
		throw domain_error("inherited: "+nome+" is ambiguous in "+getName()+": call "+prima->nomeCorto()+"."+nome+" or "+b->nomeCorto()+"."+nome);
	  if (prima==nullptr) prima=b;
	}
	if (prima!=nullptr) return i->leggiInoltro(intern,prima);
  }
  if (trovato==nullptr) throw domain_error("inherited: no base class of "+getName()+" defines "+nome);
  if (trovato->templateDiMetodo()) return new templateLegato(i,static_cast<templateObj*>(trovato));
  return nuovoMetodoLegato(i,trovato,da);
}

// il valore di inherited: istanza, classe lessicale e metodo in cui e' scritto. Chiamato
// (inherited(args)) prende il posto del metodo omonimo delle basi; letto (inherited.m) da' il
// metodo m delle basi. Non e' un contesto posizionale: la cache di LOADX non lo tocca
class inheritedObj: public obj {
  instanceObj* inst;
  classObj* classe;
  int metodo;
  int base;                                               // -1: tutte le basi; X.m: la base X
public:
  inheritedObj(instanceObj* i,classObj* c,int m,int b):inst(i),classe(c),metodo(m),base(b){}
  virtual genereCessione cessione() const override {return RIFIUTATO;}
  virtual void trace(Tracer& t) override {t(inst);t(classe);}
  virtual string print() const override {return "<inherited "+classe->getName()+"."+theStringIntern.get(metodo)+">";}
  virtual obj* load(int intern) override {return classe->metodoDelleBasi(intern,inst,base);}
  virtual void store(int,obj*) override {throw domain_error("inherited: names cannot be assigned");}
  // change funzioni-pure: e' puro il metodo che chiamerebbe
  virtual bool chiamataPura() const override {return classe->metodoDelleBasi(metodo,inst,base)->chiamataPura();}
  virtual string nomeChiamata() const override {return theStringIntern.get(metodo);}
  virtual void call(int parmCnt,interp& in) override {
	obj* m=metodoDaChiamare(in);
	in.stack[in.sp-parmCnt]=m;                            // al posto di inherited, sotto gli argomenti
	m->call(parmCnt,in);
  }
  virtual void callPerNome(int parmCnt,interp& in) override {
	obj* m=metodoDaChiamare(in);
	in.stack[in.sp-parmCnt]=m;
	m->callPerNome(parmCnt,in);
  }
  // il metodo omonimo delle basi; se e' generico e si e' in un metodo generico istanziato, istanziato
  // con gli stessi argomenti di tipo (change metodi-generici, D4)
  obj* metodoDaChiamare(interp& in) {
	obj* m=classe->metodoDelleBasi(metodo,inst,base);
	templateLegato* tl=dynamic_cast<templateLegato*>(m);
	if (tl==nullptr) return m;
	contextObj* home=in.context->getSuperlevel();
	contestoTipi* ct=home && home->trasparente()?static_cast<contestoTipi*>(home):nullptr;
	if (ct==nullptr) return tl;                            // fuori da un metodo generico: inferisce alla chiamata
	lockgc_ptr<templateLegato> vivo{tl};                  // non e' sulla pila mentre l'istanziazione alloca
	return tl->istanzia(ct->argomenti);
  }
};

// gli inizializzatori degli attributi della gerarchia sull'istanza appena creata (gia' sullo stack,
// quindi vista dal GC): per ogni classe dell'elenco il suo campi.init legato all'istanza, chiamato
// senza argomenti in cima allo stack come in instanceObj::slice. Un errore interrompe la costruzione
static __attribute__((noinline)) void eseguiInizializzatori(classObj* c,instanceObj* ist,interp& in){
  for(classObj* k:c->inizializzatori){
	obj* m=new methObj(ist,k->campi);
	in.stack.push_back(m);in.sp++;
	m->call(0,in);
	in.stack.pop_back();in.sp--;                          // il risultato (nil) della proc
  }
}

// prima di expandBaseClasses: il campi.init proprio (le basi non lo trasmettono)
void classObj::cercaCampi(){
  static const int iCampi=theStringIntern.add("campi.init");
  int pos=posizioneDi(iCampi);
  if (pos>=0 && slot(pos)->procType()==1) campi=static_cast<procObj*>(slot(pos));
}

// --- stati delle classi (change stati-classi) ---

// lo stato con nome k della classe come tipo: contiene le istanze della classe (o derivate) per cui
// la catena di k vale; una sonda (nessun interprete) guarda solo la classe, come withType
class statoType: public obj, public tipo {
public:
  classObj* classe;
  int k;
  statoType(classObj* c,int kk):classe{c},k{kk}{}
  virtual void trace(Tracer& t) override {t(classe);}
  virtual bool statoDiClasse() const override {return true;}
  virtual const tipo* comeTipo() const override {return this;}
  virtual genereTipo genere() const override {return genereTipo::STATO;}
  virtual bool contieneValore(const obj* v,verifica& c) const override {
	if (v==(const obj*)theNil) return c.nilFoglia();
	if (!classe->contieneValore(v,c)) return false;
	if (c.intp==nullptr) return true;
	return classe->statoVale(k,const_cast<instanceObj*>(static_cast<const instanceObj*>(v)),*c.intp)==0;
  }
  // S <= this: uno stato della stessa classe uguale a questo o annidato in esso
  virtual bool accettaSottotipo(const obj* s) const override {
	if (s->comeTipo()->genere()!=genereTipo::STATO) return false;
	const statoType* st=static_cast<const statoType*>(s);
	if (st->classe!=classe) return false;
	for(int j=st->k;j!=0;j=classe->stati.at(j).padre) if (j==k) return true;
	return false;
  }
  virtual string print() const override {return classe->getName()+"."+theStringIntern.get(classe->stati.at(k).nome);}
};

void classObj::cercaStati(){
  for(auto& [k,s]:stati){
	int pos=posizioneDi(theStringIntern.add("with."+to_string(k)));
	if (pos>=0 && slot(pos)->procType()==2) s.pred=static_cast<procObj*>(slot(pos));
  }
}

string classObj::descriviStato(int k) const {
  const stato& s=stati.at(k);
  if (s.nome>=0) return "state "+getName()+"."+theStringIntern.get(s.nome);
  return "the with state of line "+to_string(s.riga)+" of "+getName();
}

// la catena di k dall'esterno: ogni condizione e' la sua with.<k> legata all'istanza, chiamata senza
// argomenti in cima allo stack come in eseguiInizializzatori; il primo k falso, 0 se valgono tutte
__attribute__((noinline)) int classObj::statoVale(int k,instanceObj* ist,interp& in){
  if (!ist->classe()->inoltri.empty() && !ist->classe()->ereditaDa(this)) return statoInoltrato(k,ist,in);
  int catena[64];
  int n=0;
  for(int j=k;j!=0 && n<64;j=stati.at(j).padre) catena[n++]=j;
  for(int q=n-1;q>=0;q--){
	const stato& s=stati.at(catena[q]);
	if (s.pred==nullptr) throw domain_error("class "+getName()+": with condition not found");
	obj* m=new methFuncObj(ist,static_cast<const funcObj*>(s.pred));
	in.stack.push_back(m);in.sp++;
	m->call(0,in);
	obj* r=in.stack[in.sp];
	in.stack.pop_back();in.sp--;
	if (r==theFalse) return catena[q];
	if (r!=theTrue) throw domain_error("with: the condition is not a bool: "+r->print());
  }
  return 0;
}

// o.x := v con x protetto: lo stato del blocco della classe che dichiara x deve valere
__attribute__((noinline)) void classObj::controllaGuardia(int intern,instanceObj* ist){
  auto o=origini.find(intern);
  classObj* c=o==origini.end()?this:o->second;
  auto g=c->guardie.find(intern);
  if (g==c->guardie.end()) return;
  int f=c->statoVale(g->second,ist,*interpCorrente);
  if (f!=0) throw domain_error(nomeVisibile(intern)+": the instance is not in "+c->descriviStato(f));
}

__attribute__((noinline)) obj* instanceObj::leggiStato(obj* st){
  statoType* s=static_cast<statoType*>(st);
  return s->classe->statoVale(s->k,this,*interpCorrente)==0?(obj*)theTrue:(obj*)theFalse;
}

// dopo expandBaseClasses: per ogni base gli elementi del suo elenco non ancora presenti, poi questa
void classObj::calcolaInizializzatori(){
  for(classObj* b:baseClasses) for(int n:b->vuoti) vuoti.insert(n);
  for(classObj* b:baseClasses)
	for(classObj* k:b->inizializzatori)
	  if (std::find(inizializzatori.begin(),inizializzatori.end(),k)==inizializzatori.end()) inizializzatori.push_back(k);
  if (campi) inizializzatori.push_back(this);
}

// --- Done, il rilascio di un'istanza (change done-e-call) ---
// theConDone: le istanze costruite di classi con Done che non l'hanno ancora eseguito (puntatori che non
// tengono vivo niente). Dopo la marcatura il GC chiama scegliDone: quelle non raggiunte passano, bloccate, in
// theDoneInAttesa, e il loro Done gira al primo LINE (eseguiDoneInAttesa). L'oggetto si libera poi a una
// raccolta successiva
static vector<instanceObj*> theConDone,theDoneInAttesa;
static std::atomic<bool> theDoneInCorso{false};           // lo guarda anche chi, negli altri thread, spegne P_LINE
static bool theFaseFinale=false;
static void riportaErrore(std::exception_ptr ep,const string& chi="");

static void scegliDone(gc::Tracer& t){
  size_t j=0;
  bool nuovi=false;
  for(instanceObj* i:theConDone){
	if (i->doneFatto) continue;                            // eseguito a mano
	if (GC::marcato(i)) {theConDone[j++]=i;continue;}
	theDoneInAttesa.push_back(i);
	nuovi=true;
  }
  theConDone.resize(j);
  if (!nuovi) return;
  for(instanceObj* i:theDoneInAttesa) if (!GC::marcato(i)) {i->lock();t(i);}
  if (!theDoneInCorso) interp::armaDone(true);
}

// a fine costruzione (anche Clone e Retrieve). Un'istanza creata dai Done di fine programma non ne ha diritto
__attribute__((noinline,cold)) static void registraDone(instanceObj* i){
  insieme::esclusivo e;
  if (theFaseFinale || i->doneFatto) return;
  GC::get().setDopoMarcatura(scegliDone);
  theConDone.push_back(i);
}

// il Done di un'istanza gia' bloccata, in cima alla pila di in; un errore si scrive e si va avanti
static void eseguiDone(instanceObj* i,interp& in){
  const int sp=in.sp;
  struct senza {postoStart* p=lasciaPosto();~senza(){theSenzaPadrone=false;riprendiPosto(p);}} s;        // i suoi file possono essere di un altro thread
  theSenzaPadrone=true;
  try {
	obj* m=i->classe()->legaMetodo(i->classe()->posDone,i);
	in.stack.push_back(m);in.sp++;
	m->call(0,in);
	in.stack.pop_back();in.sp--;
  } catch (...) {
	in.stack.resize(sp+1);
	in.sp=sp;
	riportaErrore(std::current_exception(),"Done of "+i->classe()->getName()+": ");
  }
  i->unlock();
}

__attribute__((noinline,cold)) static void eseguiDoneInAttesa(interp& in){
  interp::armaDone(false);
  theDoneInCorso=true;
  while (true) {                                           // la lista puo' crescere; chi gira ne e' gia' fuori
	instanceObj* i;
	{
	  insieme::esclusivo e;                                // la riempie il GC, da qualunque thread
	  if (theDoneInAttesa.empty()) break;
	  i=theDoneInAttesa.back();
	  theDoneInAttesa.pop_back();
	}
	eseguiDone(i,in);
  }
  theDoneInCorso=false;
}

// fine del programma, prima di liberare i moduli: i Done di tutte le istanze rimaste, dall'ultima creata
static void eseguiDoneFinali(){
  if (theConDone.empty() && theDoneInAttesa.empty()) return;
  interp::armaDone(false);
  theDoneInCorso=theFaseFinale=true;
  vector<instanceObj*> tutte;
  tutte.swap(theConDone);
  for(instanceObj* i:tutte) i->lock();
  tutte.insert(tutte.begin(),theDoneInAttesa.begin(),theDoneInAttesa.end());
  theDoneInAttesa.clear();
  {
	interp in(theBuiltIn,nullptr);
	for(size_t k=tutte.size();k-->0;) eseguiDone(tutte[k],in);
  }
  theDoneInCorso=theFaseFinale=false;
}

// i(...) e' i.Call(...): il metodo legato prende il posto dell'istanza sotto gli argomenti
void instanceObj::call(int n,interp& in){
  obj* m=theClass->posCall<0?inoltroSpeciale("Call"):theClass->legaMetodo(theClass->posCall,this);
  in.stack[in.sp-n]=m;
  m->call(n,in);
}
void instanceObj::callPerNome(int n,interp& in){
  obj* m=theClass->posCall<0?inoltroSpeciale("Call"):theClass->legaMetodo(theClass->posCall,this);
  in.stack[in.sp-n]=m;
  m->callPerNome(n,in);
}

// la costruzione con Init: stack [classe, argomenti...]. L'istanza va sullo stack al posto della
// classe prima di allocare il metodo legato (cosi' il GC la vede), poi il metodo legato prende il
// suo posto (l'istanza resta raggiungibile da li') e la chiamata toglie gli argomenti lasciando il
// risultato, che si sostituisce con l'istanza
template<bool NOMI> static void costruisci(classObj* c,int n,interp& in){
  instanceObj* ist=new instanceObj(c);
  in.stack[in.sp-n]=ist;
  if (!c->inizializzatori.empty()) eseguiInizializzatori(c,ist,in);
  obj* init=c->slot(c->posInit);                         // Init: senza il controllo degli invarianti all'uscita
  obj* m=init->procType()==2?(obj*)new methFuncObj(ist,static_cast<const funcObj*>(init)):(obj*)new methObj(ist,static_cast<const procObj*>(init));
  in.stack[in.sp-n]=m;
  if constexpr (NOMI) m->callPerNome(n,in); else m->call(n,in);
  in.stack[in.sp]=ist;
  if (tipocheckOpzione && !c->senzaNil.empty()) c->attributiAssegnati(ist,c->nomeCorto());
  if (!c->invarianti.empty()) c->invariantiValgono(ist,in,c->nomeCorto());
  if (c->posDone>=0) registraDone(ist);
}

void classObj::call(int parmCnt,interp& interpreter){
  if (posInit>=0) {costruisci<false>(this,parmCnt,interpreter);return;}
  if (parmCnt>0) throw domain_error("class "+getName()+": without Init the constructor takes no parameters");
  instanceObj* theInstance=new instanceObj(this);
  interpreter.stack[interpreter.sp]=theInstance;
  if (!inizializzatori.empty()) eseguiInizializzatori(this,theInstance,interpreter);
  if (tipocheckOpzione && !senzaNil.empty()) attributiAssegnati(theInstance,nomeCorto());
  if (!invarianti.empty()) invariantiValgono(theInstance,interpreter,theStringIntern.get(name));
  if (posDone>=0) registraDone(theInstance);
}

// --- invarianti di classe (change invarianti) ---

void classObj::cercaInvarianti(){
  for(invariante& v:invariantiPropri){
	v.cls=this;
	int pos=posizioneDi(theStringIntern.add("invariant."+to_string(v.k)));
	if (pos>=0 && slot(pos)->procType()==2) v.pred=static_cast<procObj*>(slot(pos));
	if (v.n==2) {
	  pos=posizioneDi(theStringIntern.add("invariant."+to_string(v.k)+".m"));
	  if (pos>=0 && slot(pos)->procType()==2) v.msg=static_cast<procObj*>(slot(pos));
	}
  }
}

// dopo expandBaseClasses: gli invarianti delle basi (ogni classe una volta), poi i propri; una classe
// che ne ha marca i suoi attributi (FLAG_INVARIANTE): una scrittura esterna li controlla
void classObj::calcolaInvarianti(){
  for(classObj* b:baseClasses)
	for(const invariante& v:b->invarianti){
	  bool c=false;
	  for(const invariante& w:invarianti) if (w.cls==v.cls && w.k==v.k) c=true;
	  if (!c) invarianti.push_back(v);
	}
  for(const invariante& v:invariantiPropri) invarianti.push_back(v);
  if (invarianti.empty()) return;
  for(int p=0;p<dimensione();p++) if (!costanteSlot(p)) marcaFlag(p,layout::FLAG_INVARIANTE);
}

// change uso-prima-assegnazione. Un attributo dentro un with non puo' avere un valore iniziale e puo' non essere scrivibile
// nello stato in cui l'oggetto nasce: se ne controlla solo la lettura
void classObj::calcolaSenzaNil(){
  for(int p=0;p<dimensione();p++) {
	if (slot(p)!=theNil || (flagSlot(p)&layout::FLAG_GUARDATO)) continue;    // un attributo nella classe vale nil
	const tipo* t=tipoSlot(p)==theNil?nullptr:tipoSlot(p)->comeTipo();
	if (t!=nullptr && !t->ammetteNil()) senzaNil.push_back(p);
  }
}
__attribute__((noinline)) void classObj::attributiAssegnati(const instanceObj* ist,const string& chi) const {
  for(int p:senzaNil)
	if (p>=ist->dimensione() || ist->slot(p)==theNil || ist->slot(p)==theUninit)
	  throw domain_error(chi+": attribute "+theStringIntern.get(nomeSlot(p))+" has no value");
}

// ogni invariante e' la sua funzione nascosta legata all'istanza, chiamata in cima allo stack come in
// statoVale; chi = il metodo, la classe (costruzione) o l'attributo (scrittura)
__attribute__((noinline)) void classObj::invariantiValgono(instanceObj* ist,interp& in,const string& chi){
  for(const invariante& v:invarianti){
	if (v.pred==nullptr) throw domain_error("class "+v.cls->getName()+": invariant condition not found");
	obj* m=new methFuncObj(ist,static_cast<const funcObj*>(v.pred));
	in.stack.push_back(m);in.sp++;
	m->call(0,in);
	obj* r=in.stack[in.sp];
	in.stack.pop_back();in.sp--;
	if (r==theTrue) continue;
	if (r!=theFalse) throw domain_error("invariant: the condition is not a bool: "+r->print());
	if (v.msg!=nullptr) {
	  obj* mm=new methFuncObj(ist,static_cast<const funcObj*>(v.msg));
	  in.stack.push_back(mm);in.sp++;
	  mm->call(0,in);
	  string testo=testoDi(in.stack[in.sp]);
	  in.stack.pop_back();in.sp--;
	  throw domain_error(chi+": invariant: "+testo);
	}
	throw domain_error(chi+": the invariant of line "+to_string(v.riga)+" of "+v.cls->getName()+" is false");
  }
}

static void invariantiDopoChiamata(instanceObj* inst,interp& in,const string& chi){
  inst->classe()->invariantiValgono(inst,in,chi);
}

// la scrittura esterna di un attributo di una classe con invarianti (o.x := v da fuori dall'istanza)
__attribute__((noinline,cold)) void instanceObj::dopoScritturaInvariante(int intern){
  if (interpCorrente==nullptr || interpCorrente->context->istanzaThis()==this) return;
  theClass->invariantiValgono(this,*interpCorrente,nomeVisibile(intern));
}

pcodeClassInvariant::pcodeClassInvariant(const string& s):spcode(s){
  code=P_CLASS_INVARIANT;
  sscanf(s.c_str(),"%d %d %d",&k,&riga,&n);
}

void pcodeClassInvariant::exec(interp& interpreter) const {
  classObj* c=dynamic_cast<classObj*>(interpreter.context);
  if (c==nullptr || !c->inCostruzione) throw domain_error("invariant: not inside a class body");
  classObj::invariante v;
  v.k=k;v.riga=riga;v.n=n;
  c->invariantiPropri.push_back(v);
}

void classObj::callPerNome(int n,interp& interpreter){
  if (posInit<0) throw domain_error("class "+getName()+": without Init the constructor takes no parameters");
  costruisci<true>(this,n,interpreter);
}

// a fine classe (dopo expandBaseClasses, quindi anche i membri ereditati): un membro Init deve
// essere una proc, Slice una func con un parametro, Storeslice una proc con due; ne ricorda le
// posizioni
void classObj::checkMetodiSpeciali(){
  static const int iInit=theStringIntern.add("Init");
  static const int iSlice=theStringIntern.add("Slice");
  static const int iStoreslice=theStringIntern.add("Storeslice");
  static const int iEq=theStringIntern.add("Eq");
  auto controlla=[this](int intern,int tipoProc,int nParm,const char* msg)->int{
	int pos=posizioneDi(intern);
	if (pos<0) return -1;
	obj* v=slot(pos);
	if (v->templateDiMetodo()) throw domain_error("class "+getName()+": "+theStringIntern.get(intern)+" cannot be generic");
	if (v->procType()!=tipoProc || (nParm>=0 && static_cast<const procObj*>(v)->getParm()->numParametri()!=nParm))
	  throw domain_error("class "+getName()+": "+msg);
	return pos;
  };
  posInit=controlla(iInit,1,-1,"Init must be a proc");
  posSlice=controlla(iSlice,2,1,"Slice must be a func with one parameter");
  posStoreslice=controlla(iStoreslice,1,2,"Storeslice must be a proc with two parameters");
  posEq=controlla(iEq,2,1,"Eq must be a func with one parameter");
  static const int iClone=theStringIntern.add("Clone");
  posClone=controlla(iClone,2,0,"Clone must be a func with no parameters");
  posPrint=controlla(theStringIntern.add("Print"),2,0,"Print must be a func with no parameters");
  if (posPrint>=0 && !slot(posPrint)->chiamataPura()) throw domain_error("class "+getName()+": Print must be pure");
  posDone=controlla(theStringIntern.add("Done"),1,0,"Done must be a proc with no parameters");
  static const int iCall=theStringIntern.add("Call");
  posCall=posizioneDi(iCall);
  if (posCall>=0) posCall=controlla(iCall,slot(posCall)->procType()==1?1:2,-1,"Call must be a func or a proc");
  static const int iMultislice=theStringIntern.add("Multislice");
  static const int iMultistoreslice=theStringIntern.add("Multistoreslice");
  posMultislice=controlla(iMultislice,2,-1,"Multislice must be a func");
  posMultistoreslice=controlla(iMultistoreslice,1,-1,"Multistoreslice must be a proc with at least two parameters");
  if (posMultistoreslice>=0 && static_cast<const procObj*>(slot(posMultistoreslice))->getParm()->numParametri()<2)
	throw domain_error("class "+getName()+": Multistoreslice must be a proc with at least two parameters");
}

// a fine classe (dopo expandBaseClasses, quindi anche i membri ereditati): ogni membro get_X deve
// essere una func senza parametri, ogni set_X una proc con un parametro regolare; nessun membro X
// accanto a un suo accessore; get_X e set_X insieme hanno lo stesso tipo. Ne ricorda le posizioni
void classObj::checkAccessori(){
  accessori.clear();
  for(int pos=0;pos<dimensione();pos++){
	const string n=theStringIntern.get(nomeSlot(pos));    // copia: add() sotto puo' spostare le stringhe
	bool get=n.compare(0,4,"get_")==0, set=n.compare(0,4,"set_")==0;
	if ((!get && !set) || n.size()==4) continue;
	obj* v=slot(pos);
	if (v->templateDiMetodo()) throw domain_error("class "+getName()+": "+n+" cannot be generic");
	if (get) {
	  if (v->procType()!=2 || static_cast<const procObj*>(v)->getParm()->numParametri()!=0)
		throw domain_error("class "+getName()+": "+n+" must be a func with no parameters");
	} else {
	  const procParm* pp=v->procType()==1?static_cast<const procObj*>(v)->getParm():nullptr;
	  if (pp==nullptr || pp->numParametri()!=1 || pp->posVA>=0 || pp->posVD>=0 || pp->eRif(0))
		throw domain_error("class "+getName()+": "+n+" must be a proc with one parameter");
	}
	accessore& a=accessori[theStringIntern.add(n.substr(4))];
	(get?a.get:a.set)=pos;
  }
  for(auto& [x,a]:accessori){
	const string nx=theStringIntern.get(x);
	if (posizioneDi(x)>=0) throw domain_error("class "+getName()+": "+nx+" is both a member and an accessor");
	if (a.get>=0 && a.set>=0) {
	  obj* tg=static_cast<const funcObj*>(slot(a.get))->tipoRisultato();
	  obj* ts=static_cast<const procObj*>(slot(a.set))->getParm()->tipoParametro(0);
	  if (!sottotipo(tg,ts) || !sottotipo(ts,tg)) {
		auto stampa=[](const obj* t){return t==nullptr?string("any"):stampaTipo(t);};
		throw domain_error("class "+getName()+": get_"+nx+" and set_"+nx+" have different types ("+stampa(tg)+", "+stampa(ts)+")");
	  }
	}
  }
}

// c[i] e c[i]:=v su un'istanza: il metodo legato e gli argomenti vanno sullo stack
// dell'interprete in esecuzione e la chiamata lascia il risultato al posto del metodo.
// pcodeSlice/pcodeStoreSlice tengono contenitore e argomenti sullo stack durante la chiamata:
// il GC li vede e sp resta coerente con la dimensione dello stack
obj* instanceObj::slice(const obj* idx){
  interp& in=*interpCorrente;
  obj* m=theClass->posSlice<0?inoltroSpeciale("Slice"):theClass->legaMetodo(theClass->posSlice,this);
  in.stack.push_back(m);in.sp++;
  in.stack.push_back(const_cast<obj*>(idx));in.sp++;
  m->call(1,in);
  obj* r=in.stack[in.sp];
  in.stack.pop_back();in.sp--;
  return r;
}

[[noreturn]] __attribute__((noinline,cold)) static void erroreEqNonBool(const obj* r){
  throw domain_error("Eq: the result is not a bool: "+r->print());
}

// c = o (change uguaglianza-istanze): senza Eq l'identita', mai un errore; con Eq la chiamata, come
// slice, sullo stack dell'interprete corrente (pcodeEq/pcodeNe lasciano gli operandi sullo stack)
obj* instanceObj::eq(const obj* o) const {
  intero(guscio);
  static const int iEq=theStringIntern.add("Eq");
  if (theClass->posEq<0 && !theClass->inoltri.count(iEq)) return o==this?theTrue:theFalse;
  interp& in=*interpCorrente;
  obj* m=theClass->posEq<0?const_cast<instanceObj*>(this)->inoltroSpeciale("Eq"):theClass->legaMetodo(theClass->posEq,const_cast<instanceObj*>(this));
  in.stack.push_back(m);in.sp++;
  in.stack.push_back(const_cast<obj*>(o));in.sp++;
  m->call(1,in);
  obj* r=in.stack[in.sp];
  in.stack.pop_back();in.sp--;
  if (r!=theTrue && r!=theFalse) erroreEqNonBool(r);
  return r;
}

// il testo dell'istanza dato dal Print della classe (change metodo-print). Mentre gira, l'istanza si
// stampa nel modo di sempre: Str(this) dentro Print, o un ciclo fra due istanze, si fermano li'
__attribute__((noinline)) string instanceObj::testoDaPrint() const {
  struct inCorso {
	guardiaTesto g{false};
	explicit inCorso(const instanceObj* x){theInStampa.push_back(x);}
	~inCorso(){theInStampa.pop_back();}
  } guardia{this};
  interp& in=*interpCorrente;
  obj* m=theClass->legaMetodo(theClass->posPrint,const_cast<instanceObj*>(this));
  in.stack.push_back(m);in.sp++;
  m->call(0,in);
  const obj* r=in.stack[in.sp];
  if (r->tipoDi()!=(const obj*)theStrType) throw domain_error("Print: the result is not a str");
  string t=static_cast<const strObj*>(r)->value;
  in.stack.pop_back();in.sp--;
  return t;
}

void instanceObj::storeslice(obj* idx,obj* value){
  interp& in=*interpCorrente;
  obj* m=theClass->posStoreslice<0?inoltroSpeciale("Storeslice"):theClass->legaMetodo(theClass->posStoreslice,this);
  in.stack.push_back(m);in.sp++;
  in.stack.push_back(idx);in.sp++;
  in.stack.push_back(value);in.sp++;
  m->call(2,in);
  in.stack.pop_back();in.sp--;                            // il risultato (nil) della proc
}

// --- la copia profonda (change clonazione) ---
// Una clonazione ricorda le copie gia' fatte (originale -> copia): un valore raggiunto piu' volte si
// copia una volta, e un ciclo si chiude sulla copia. Ogni copia resta bloccata (lock) fino alla fine
// della clonazione, perche' finche' non e' dentro il suo contenitore il GC non la vedrebbe; un errore
// (un Clone scritto che fallisce) sblocca tutto uscendo. Le copie non sono congelate e tengono il
// marchio dell'originale; i valori che non sono contenitori ne' istanze restano condivisi
static void collegaOsservatore(obj* osservato,obj* chi,const osservazione& o);
struct copiaProfonda {
  ankerl::unordered_dense::map<const obj*,obj*> fatte;
  vector<lockgc_ptr<obj>> bloccate;
  vector<instanceObj*> conDone;                            // le copie di default con Done: ne hanno diritto se la clonazione finisce
  obj* registra(const obj* o,obj* c){fatte[o]=c;bloccate.emplace_back(c);return c;}
  obj* copia(obj* v);
};

[[noreturn]] __attribute__((noinline,cold)) static void erroreCloneRisultato(const classObj* c){
  throw domain_error("Clone: the result is not an instance of "+c->getName());
}

obj* copiaProfonda::copia(obj* v){
  intero(v->ceduta());
  auto it=fatte.find(v);
  if (it!=fatte.end()) return it->second;
  const obj* t=v->tipoDi();
  const tipo* tt=t!=nullptr?t->comeTipo():nullptr;
  genereTipo g=tt!=nullptr?tt->genere():genereTipo::BASE;
  if (t==theTuplaValore.get()) {
	tupleObj* o=static_cast<tupleObj*>(v);
	tupleObj* r=new tupleObj(o->size());
	for (int i=0;i<r->size();i++) r->setelem(i,theNil);
	registra(v,r);
	for (int i=0;i<r->size();i++) r->setelem(i,copia(o->elem(i)));
	return r;
  }
  if (g==genereTipo::ARRAY) {
	arrayObj* o=static_cast<arrayObj*>(v);
	arrayObj* r=new arrayObj();
	r->marchio=o->marchio;
	registra(v,r);
	for (size_t i=0;i<o->a.size();i++) {obj* e=copia(o->a[i]);r->a.push_back(e);}  // per indice: un Clone scritto puo' cambiare l'originale
	return r;
  }
  if (g==genereTipo::DICT) {
	dictObj* o=static_cast<dictObj*>(v);
	dictObj* r=new dictObj();
	r->marchio=o->marchio;
	registra(v,r);
	vector<pair<string,obj*>> voci(o->map.begin(),o->map.end());
	for (auto& [k,e]:voci) {obj* c=copia(e);r->map[k]=c;}
	return r;
  }
  if (g==genereTipo::CLASSE) {
	instanceObj* o=static_cast<instanceObj*>(v);
	classObj* c=o->classe();
	if (c->posClone<0) return o->copiaDiDefault(*this);
	interp& in=*interpCorrente;                            // il Clone della classe, come Eq
	obj* m=c->legaMetodo(c->posClone,o);
	in.stack.push_back(m);in.sp++;
	m->call(0,in);
	obj* r=in.stack[in.sp];
	in.stack.pop_back();in.sp--;
	const obj* tr=r->tipoDi();
	const tipo* ttr=tr!=nullptr?tr->comeTipo():nullptr;
	if (ttr==nullptr || ttr->genere()!=genereTipo::CLASSE || !static_cast<const classObj*>(tr)->derivaDa(c)) erroreCloneRisultato(c);
	return registra(v,r);
  }
  return v;                                                // numeri, stringhe, date, funzioni, classi...
}

// la copia di default: una nuova istanza della classe (layout della classe: non congelata) con gli
// attributi materializzati copiati; i metodi, i template e gli stati non si copiano (si materializzano
// dalla classe sulla copia). Niente Init ne' inizializzatori; gli invarianti si controllano
instanceObj* instanceObj::copiaDiDefault(copiaProfonda& cp){
  instanceObj* r=new instanceObj(theClass);
  cp.registra(this,r);
  for (int p=0;p<dimensione();p++) {
	obj* v=slot(p);
	if (v==theUninit) continue;
	if (p<theClass->dimensione()) {
	  obj* dc=theClass->slot(p);
	  if (dc->procType()!=0 || dc->templateDiMetodo() || dc->statoDiClasse()) continue;
	}
	obj* t=tipoSlot(p);
	obj* c=cp.copia(v);
	r->materializza(p,t,c);
  }
  for (const osservazione& o:theClass->osserva) {           // change eventi: la copia di un osservatore osserva
	int p=r->posizioneDi(o.var);
	if (p>=0) collegaOsservatore(r->slot(p),r,o);
  }
  if (!theClass->invarianti.empty()) theClass->invariantiValgono(r,*interpCorrente,"Clone");
  if (theClass->posDone>=0) cp.conDone.push_back(r);
  return r;
}

obj* cloneValore(obj* v){
  copiaProfonda cp;
  obj* r=cp.copia(v);
  for(instanceObj* i:cp.conDone) registraDone(i);
  return r;
}

#define BI_SELF_instance(_o_) static_cast<instanceObj*>(_o_)
NATIVE_METHODS(instance)
BUILTIN_FUNC(any, Clone, ())
  return cloneValore(self);
END_BUILTIN(Clone)
// change attributi-per-nome: o.x e o.x := v con il nome deciso a runtime, e il tipo dichiarato di x
BUILTIN_FUNC(any, LoadAttr, (P_NOTSTR(name)))
  return self->leggiPerNome(name);
END_BUILTIN(LoadAttr)
BUILTIN_FUNC(any, AttrType, (P_NOTSTR(name)))
  return self->tipoPerNome(name);
END_BUILTIN(AttrType)
namespace impuro_StoreAttr {            // scrive: non e' puro
static const bool bi_puro=false;
BUILTIN_PROC(StoreAttr, (P_NOTSTR(name), P_ANY(value)))
  self->scriviPerNome(name,value);
END_BUILTIN(StoreAttr)
}
END_NATIVE_METHODS

// il metodo di ogni valore non nil (change metodo-print): "value" non e' un tipo, e' il nome con cui si stampa
#define BI_SELF_value(_o_) static_cast<obj*>(_o_)
NATIVE_METHODS(value)
BUILTIN_FUNC(str, Print, ())
  RETURN_STR(testoDi(self));
END_BUILTIN(Print)
END_NATIVE_METHODS

// --- serializzazione (change serializzazione): f.Save(v) e f.Retrieve() ---
// Il formato di testo, compatibile con cpl: una riga per valore semplice riconosciuto dal primo
// carattere (nil, true, false, numeri + - 0..9, "stringa senza chiusura, #data senza # finale,
// e m.enum.valore), [ ] { } |> >| per i contenitori ([] {} || vuoti), i m.C ... I per le istanze
// (nome=valore in ordine alfabetico), O<n> per un oggetto gia' scritto. Note: serialization.cpl

// un attributo dell'istanza: un nome del layout della classe senza punto il cui slot di classe non e'
// un metodo, un template, uno stato, un enum o un parametro di tipo (un attributo vale nil nella classe)
static bool attributoSerializzabile(const classObj* c,int p){
  if (p>=c->dimensione()) return false;
  if (theStringIntern.get(c->nomeSlot(p)).find('.')!=string::npos) return false;
  obj* dc=c->slot(p);
  if (dc==theUninit) return false;
  if (dc==(obj*)theNil) return true;
  return !(dc->procType()!=0 || dc->templateDiMetodo() || dc->statoDiClasse() || dc->comeTipo()!=nullptr);
}

// --- var default (change var-default) ---
// il tipo sotto a T!, with e alias: quello che decide il valore vuoto
static const obj* tipoNudo(const obj* t){
  for(;;) {
	const tipo* k=t!=nullptr?t->comeTipo():nullptr;
	if (k!=nullptr && k->genere()==genereTipo::NOT) t=static_cast<const notType*>(t)->inter();
	else if (k!=nullptr && k->genere()==genereTipo::WITH) t=static_cast<const withType*>(t)->tipoBase();
	else return t;
  }
}
// il valore vuoto di un tipo, nullptr se non ne ha uno. Un contenitore e' nuovo e aperto (lo marca lo
// slot); chi chiama lo mette subito sullo stack. Le date sono quelle del vecchio cpl
static obj* valoreVuoto(const obj* t){
  t=tipoNudo(t);
  if (t==theIntType.get()) return nuovoInt(0);
  if (t==theFloatType.get()) return new floatObj(0.0);
  if (t==theBoolType.get()) return theFalse;
  if (t==theStrType.get()) return new strObj("");
  if (t==theDateType.get()) return new dateObj(2001,1,1);
  if (t==theDateTimeType.get()) return new datetimeObj(giorniDaCivile(2001,1,1)*86400000LL);
  if (t==theClockTimeType.get()) return new clocktimeObj(0);
  const tipo* k=t!=nullptr?t->comeTipo():nullptr;
  if (k!=nullptr && k->genere()==genereTipo::ARRAY) return new arrayObj();
  if (k!=nullptr && k->genere()==genereTipo::DICT) return new dictObj();
  return nullptr;
}
// v e' il valore vuoto di t? -0.0 no: rileggendo si perderebbe il segno
static bool eVuoto(const obj* t,const obj* v){
  t=tipoNudo(t);
  const obj* tv=v->tipoDi();
  if (t==theIntType.get()) return tv==t && static_cast<const intObj*>(v)->value==0;
  if (t==theFloatType.get()) return tv==t && static_cast<const floatObj*>(v)->value==0 && !std::signbit(static_cast<const floatObj*>(v)->value);
  if (t==theBoolType.get()) return v==(const obj*)theFalse;
  if (t==theStrType.get()) return tv==t && static_cast<const strObj*>(v)->value.empty();
  if (t==theDateType.get()) {
	if (tv!=t) return false;
	const dateObj* d=static_cast<const dateObj*>(v);
	return d->anno==2001 && d->mese==1 && d->giorno==1;
  }
  if (t==theDateTimeType.get()) return tv==t && static_cast<const datetimeObj*>(v)->ms==giorniDaCivile(2001,1,1)*86400000LL;
  if (t==theClockTimeType.get()) return tv==t && static_cast<const clocktimeObj*>(v)->ms==0;
  const tipo* k=t!=nullptr?t->comeTipo():nullptr;
  const tipo* kv=tv!=nullptr?tv->comeTipo():nullptr;
  if (k==nullptr || kv==nullptr || k->genere()!=kv->genere()) return false;
  if (k->genere()==genereTipo::ARRAY) return static_cast<const arrayObj*>(v)->a.empty();
  if (k->genere()==genereTipo::DICT) return static_cast<const dictObj*>(v)->map.empty();
  return false;
}
[[noreturn]] static __attribute__((noinline,cold)) void erroreSenzaVuoto(int nome,const obj* t){
  throw domain_error(nomeVisibile(nome)+": type "+nomeArgomento(t)+" has no default value");
}
void pcodeEmpty::exec(interp& interpreter) const {
  const obj* t=interpreter.stack[interpreter.sp];
  obj* v=valoreVuoto(t);
  if (v==nullptr) erroreSenzaVuoto(value,t);
  interpreter.stack.push_back(v);
  interpreter.sp++;
}
void pcodeDefault::exec(interp& interpreter) const {
  classObj* c=dynamic_cast<classObj*>(interpreter.context);
  if (c==nullptr || !c->inCostruzione) throw domain_error("default: not inside a class body");
  const obj* t=c->tipoSlot(c->posizioneDi(value));
  if (valoreVuoto(t)==nullptr) erroreSenzaVuoto(value,t);
  c->vuoti.insert(value);
}
void pcodeEmptyOf::exec(interp& interpreter) const {
  obj* i=interpreter.context->istanzaThis();
  if (i==nullptr) throw domain_error("default: not inside a method");
  classObj* c=static_cast<instanceObj*>(i)->classe();
  int p=c->posizioneDi(value);
  const obj* t=p>=0?c->tipoSlot(p):nullptr;
  obj* v=valoreVuoto(t);
  if (v==nullptr) erroreSenzaVuoto(value,t);
  interpreter.stack.push_back(v);
  interpreter.sp++;
}

static string codificaStringa(const string& t){
  string r="\"";
  for (char c:t) {
	if (c=='\\') r+="\\\\";
	else if (c=='\n') r+="\\n";
	else if (c=='\r') r+="\\r";
	else r+=c;
  }
  return r;
}

struct serializzatore {
  string out;
  ankerl::unordered_dense::map<const obj*,int> numeri;   // gli oggetti gia' scritti: O<n>
  int n=0;
  vector<string> percorso;                               // dove siamo nel valore, per l'errore
  string chi="Save";                                      // chi salva, per l'errore (ipc: il metodo chiamato)
  bool argomenti=false;                                   // ipc: il valore sono gli argomenti di una chiamata
  void riga(const string& t){out+=t;out+='\n';}
  [[noreturn]] __attribute__((noinline,cold)) void errore(const obj* v){
	string d="value";
	size_t i=0;
	if (argomenti && percorso.size()>1) {                  // |[posizionali], {per nome}|
	  string p=percorso[1].substr(1,percorso[1].size()-2);
	  d="argument "+(percorso[0]=="[0]"?to_string(stoi(p)+1):p);
	  i=2;
	}
	for (;i<percorso.size();i++) d+=percorso[i];
	throw domain_error(chi+": cannot serialize "+v->print()+" at "+d);
  }
  // un attributo var default col valore vuoto non si scrive; un contenitore gia' scritto si', come O<n>
  bool omesso(const classObj* c,int p,const obj* a) const {
	return c->vuoti.count(c->nomeSlot(p)) && eVuoto(c->tipoSlot(p),a) && numeri.find(a)==numeri.end();
  }
  // il valore v; pre va davanti alla sua prima riga (nome= per un attributo)
  void valore(obj* v,const string& pre){
	intero(v->ceduta());
	if (v==(obj*)theNil) {riga(pre+"nil");return;}
	if (v==(obj*)theTrue) {riga(pre+"true");return;}
	if (v==(obj*)theFalse) {riga(pre+"false");return;}
	const obj* t=v->tipoDi();
	if (t==theIntType.get()) {riga(pre+to_string(static_cast<intObj*>(v)->value));return;}
	if (t==theFloatType.get()) {
	  double x=static_cast<floatObj*>(v)->value;
	  if (std::isnan(x)) riga(pre+"+nan");
	  else if (std::isinf(x)) riga(pre+(x>0?"+inf":"-inf"));
	  else riga(pre+v->print());
	  return;
	}
	if (t==theStrType.get()) {riga(pre+codificaStringa(static_cast<strObj*>(v)->value));return;}
	if (t==theDateType.get() || t==theDateTimeType.get() || t==theClockTimeType.get()) {riga(pre+"#"+v->print());return;}
	const tipo* tt=t!=nullptr?t->comeTipo():nullptr;
	genereTipo g=tt!=nullptr?tt->genere():genereTipo::BASE;
	if (g==genereTipo::ENUM) {
	  const enumType* e=static_cast<const enumType*>(t);
	  if (e->dichiarante.empty()) errore(v);
	  riga(pre+"e "+e->dichiarante+"."+v->print());
	  return;
	}
	bool tupla=t==theTuplaValore.get();
	if (!tupla && g!=genereTipo::ARRAY && g!=genereTipo::DICT && g!=genereTipo::CLASSE) errore(v);
	auto it=numeri.find(v);
	if (it!=numeri.end()) {riga(pre+"O"+to_string(it->second));return;}
	if (g==genereTipo::CLASSE && static_cast<instanceObj*>(v)->classe()->origine!=nullptr) errore(v);   // una classe generica
	numeri[v]=++n;
	if (tupla) {
	  tupleObj* o=static_cast<tupleObj*>(v);
	  if (o->size()==0) {riga(pre+"||");return;}
	  riga(pre+"|>");
	  for (int i=0;i<o->size();i++) {percorso.push_back("["+to_string(i)+"]");valore(o->elem(i),"");percorso.pop_back();}
	  riga(">|");
	} else if (g==genereTipo::ARRAY) {
	  arrayObj* o=static_cast<arrayObj*>(v);
	  if (o->a.empty()) {riga(pre+"[]");return;}
	  riga(pre+"[");
	  for (size_t i=0;i<o->a.size();i++) {percorso.push_back("["+to_string(i)+"]");valore(o->a[i],"");percorso.pop_back();}
	  riga("]");
	} else if (g==genereTipo::DICT) {
	  dictObj* o=static_cast<dictObj*>(v);
	  if (o->map.empty()) {riga(pre+"{}");return;}
	  vector<string> chiavi;
	  o->chiavi(chiavi);
	  sort(chiavi.begin(),chiavi.end());                   // come Keys(): file stabili
	  riga(pre+"{");
	  for (auto& k:chiavi) {
		riga(codificaStringa(k));
		percorso.push_back("[\""+k+"\"]");valore(o->map[k],"");percorso.pop_back();
	  }
	  riga("}");
	} else {
	  instanceObj* o=static_cast<instanceObj*>(v);
	  classObj* c=o->classe();
	  vector<pair<string,int>> attr;
	  for (int p=0;p<c->dimensione();p++)
		if (attributoSerializzabile(c,p)) attr.push_back({theStringIntern.get(c->nomeSlot(p)),p});
	  sort(attr.begin(),attr.end());
	  riga(pre+"i "+c->getName());
	  for (auto& [nome,p]:attr) {
		obj* a=(p<o->dimensione() && o->slot(p)!=theUninit)?o->slot(p):c->slot(p);  // senza materializzare
		if (!c->vuoti.empty() && omesso(c,p,a)) continue;
		percorso.push_back("."+nome);valore(a,nome+"=");percorso.pop_back();
	  }
	  riga("I");
	}
  }
};

void salvaValore(fileObj* f,obj* v){
  serializzatore s;
  s.valore(v,"");
  s.riga(FINE_VALORE);
  f->scrivi(s.out);                                       // tutto insieme: un errore non lascia mezzo valore
}

struct lettore {
  fileObj* f;
  interp& in;
  vector<obj*> oggetti;                                   // il numero n e' oggetti[n-1]
  vector<lockgc_ptr<obj>> bloccati;                       // non raggiungibili finche' non sono nel loro contenitore
  vector<instanceObj*> istanze;                           // per gli invarianti, alla fine
  string linea;
  bool vecchio=false;                                     // un valore scritto dal vecchio cpl (preceduto da U+FFFC): cambiano le righe semplici
  string ipc;                                             // change modulo-ipc: il metodo chiamato; un messaggio non carica moduli
  lettore(fileObj* ff,interp& i):f{ff},in{i}{}
  [[noreturn]] __attribute__((noinline,cold)) void errore(const string& m,long r=-1){
	if (!ipc.empty()) throw domain_error(ipc+": "+m);
	throw domain_error("Retrieve: "+(f->memoria?string("MemFile"):f->nome)+":"+to_string(r<0?f->riga:r)+": "+m);
  }
  string prossima(){
	if (!f->leggiRiga(linea)) errore("unexpected end of file",f->riga+1);
	return linea;
  }
  obj* registra(obj* o){oggetti.push_back(o);bloccati.emplace_back(o);return o;}
  string decodifica(const string& t){
	string r;
	if (vecchio) {                                        // niente sequenze: U+FDEF (EF B7 AF) e' un a capo
	  r=t.substr(1);
	  for (size_t p=0;(p=r.find("\xEF\xB7\xAF",p))!=string::npos;p++) r.replace(p,3,"\n");
	  return r;
	}
	for (size_t i=1;i<t.size();i++) {
	  if (t[i]!='\\') {r+=t[i];continue;}
	  if (++i>=t.size()) errore("invalid escape at the end of a string");
	  if (t[i]=='n') r+='\n';
	  else if (t[i]=='r') r+='\r';
	  else if (t[i]=='\\') r+='\\';
	  else errore(string("invalid escape \\")+t[i]+" in a string");
	}
	return r;
  }
  obj* numero(const string& t){
	size_t i=(t[0]=='+' || t[0]=='-')?1:0;
	string corpo=t.substr(i);
	if (corpo=="inf") return new floatObj(t[0]=='-'?-INFINITY:INFINITY);
	if (corpo=="nan") return new floatObj(NAN);
	if (corpo.empty() || corpo[0]<'0' || corpo[0]>'9') errore("invalid number: "+t);
	if (t.find_first_of(".eE")!=string::npos) {
	  char* e;
	  double x=strtod(t.c_str()+(t[0]=='+'?1:0),&e);
	  if (*e!=0) errore("invalid number: "+t);
	  return new floatObj(x);
	}
	for (char c:corpo) if (c<'0' || c>'9') errore("invalid number: "+t);
	errno=0;
	long long x=strtoll(t.c_str()+(t[0]=='+'?1:0),nullptr,10);
	if (errno==ERANGE) errore("integer out of range: "+t);
	return nuovoInt((int64_t)x);
  }
  // le stampe di date e ore (2026-12-20, 10:30:00.250) nelle forme canoniche dei letterali
  static bool dataCanonica(const string& d,string& c){
	if (d.size()!=10 || d[4]!='-' || d[7]!='-') return false;
	c=d.substr(0,4)+d.substr(5,2)+d.substr(8,2);
	return true;
  }
  static bool oraCanonica(const string& o,string& c){
	if (o.size()!=8 && o.size()!=12) return false;
	if (o[2]!=':' || o[5]!=':' || (o.size()==12 && o[8]!='.')) return false;
	c=o.substr(0,2)+o.substr(3,2)+o.substr(6,2)+(o.size()==12?o.substr(9,3):string("000"));
	return true;
  }
  obj* data(const string& t){
	string v=t.substr(1),c,c2;
	bool trattino=v.find('-')!=string::npos,dpunti=v.find(':')!=string::npos;
	int y,m,d;
	if (trattino && !dpunti) {
	  if (!dataCanonica(v,c) || !parseDateConst(c,y,m,d)) errore("invalid date: "+t);
	  return new dateObj(y,m,d);
	}
	if (dpunti && !trattino) {
	  int ms=-1;
	  if (oraCanonica(v,c)) ms=parseTimeConst(c);
	  if (ms<0) errore("invalid time: "+t);
	  return new clocktimeObj(ms);
	}
	size_t sp=v.find(' ');
	int ms=-1;
	if (sp!=string::npos && dataCanonica(v.substr(0,sp),c) && oraCanonica(v.substr(sp+1),c2)) ms=parseTimeConst(c2);
	if (ms<0 || !parseDateConst(c,y,m,d)) errore("invalid date and time: "+t);
	return new datetimeObj(giorniDaCivile(y,m,d)*86400000LL+ms);
  }
  // il modulo del nome a.b.c...: il prefisso piu' lungo (lasciando almeno resto componenti) che e' un
  // modulo in cache, nativo o con un file; caricato come da un import
  static bool moduloDisponibile(const string& nome){
	if (theSys.modules.count(nome) || moduliNativi().count(nome)) return true;
	std::error_code ec;
	guardiaCartella g(theSys.dirProgramma,"");
	string completo,pcd;
	int rad;
	if (!theSys.cerca(nome,completo,pcd,rad)) return false;
	if (std::filesystem::exists(pcd,ec)) return true;
	return jitOpzione && std::filesystem::exists(jitSorgente(pcd),ec);
  }
  // il nome nel file e' completo: si cerca dalla cartella del programma, chiunque chiami Retrieve. La
  // cache prima dei nativi: un'istanza salvata da un programma di nome time e' di quel programma
  static moduleObj* moduloCompleto(const string& nome){
	auto it=theSys.modules.find(nome);
	if (it!=theSys.modules.end()) return it->second;
	guardiaCartella g(theSys.dirProgramma,"");
	return theSys.loadModule(nome);
  }
  // un file scritto prima della change identita-moduli puo' avere un nome corto (dati per geo.dati): il
  // modulo caricato che finisce cosi', se e' uno solo; "" = nessuno
  string daNomeCorto(const string& nome,long r){
	vector<string> trovati;
	string coda="."+nome;
	for (auto& [k,m]:theSys.modules)
	  if (k.size()>coda.size() && k.compare(k.size()-coda.size(),coda.size(),coda)==0) trovati.push_back(k);
	if (trovati.empty()) return "";
	if (trovati.size()==1) return trovati[0];
	std::sort(trovati.begin(),trovati.end());
	string e="module "+nome+" is ambiguous: "+trovati[0];
	for (size_t i=1;i<trovati.size();i++) e+=", "+trovati[i];
	errore(e,r);
  }
  obj* risolvi(const string& nome,size_t resto,const char* cosa){
	vector<string> parti;
	size_t a=0,b;
	while ((b=nome.find('.',a))!=string::npos) {parti.push_back(nome.substr(a,b-a));a=b+1;}
	parti.push_back(nome.substr(a));
	for (auto& p:parti) if (p.empty()) errore(string("invalid ")+cosa+" name: "+nome);
	if (parti.size()<=resto) errore(string("invalid ")+cosa+" name: "+nome);
	long r=f->riga;
	for (int corto=0;corto<2;corto++) for (size_t k=parti.size()-resto;k>=1;k--) {
	  string mod=parti[0];
	  for (size_t i=1;i<k;i++) mod+="."+parti[i];
	  if (corto) mod=daNomeCorto(mod,r);
	  if (corto?mod.empty():ipc.empty()?!moduloDisponibile(mod):theSys.modules.count(mod)==0) continue;
	  moduleObj* m=moduloCompleto(mod);
	  if (m==nullptr) errore("cannot load module "+mod,r);
	  obj* o=m;
	  for (size_t i=k;i<parti.size()-(resto==2?1:0);i++) {
		contextObj* ctx=dynamic_cast<contextObj*>(o);       // un modulo o una classe (contestoPosizionale e' nullptr per le classi)
		int pos=ctx!=nullptr?ctx->posizioneDi(theStringIntern.add(parti[i])):-1;
		if (pos<0) {
		  string fin=parti[0];
		  for (size_t j=1;j<=i;j++) fin+="."+parti[j];
		  errore(fin+" not found",r);
		}
		o=ctx->slot(pos);
	  }
	  return o;
	}
	if (!ipc.empty()) {
	  string m=parti[0];
	  for (size_t i=1;i+resto<parti.size();i++) m+="."+parti[i];
	  errore("module "+m+" is not loaded",r);
	}
	errore("module not found for "+nome,r);
  }
  obj* istanza(const string& nome){
	long r=f->riga;
	obj* o=risolvi(nome,1,"class");
	const tipo* tt=o->comeTipo();
	if (tt==nullptr || tt->genere()!=genereTipo::CLASSE) errore(nome+" is not a class",r);
	classObj* c=static_cast<classObj*>(o);
	instanceObj* ist=new instanceObj(c);                   // senza Init
	registra(ist);
	istanze.push_back(ist);
	if (!c->inizializzatori.empty()) eseguiInizializzatori(c,ist,in);
	for (;;) {
	  string t=prossima();
	  if (t=="I") return ist;
	  long ra=f->riga;
	  size_t uguale=t.find('=');
	  if (uguale==string::npos || uguale==0) errore("invalid attribute line: "+t);
	  int intern=theStringIntern.add(t.substr(0,uguale));
	  int pos=c->posizioneDi(intern);
	  if (pos<0 || !attributoSerializzabile(c,pos)) errore(c->getName()+" has no attribute "+t.substr(0,uguale));
	  obj* v=valore(t.substr(uguale+1));
	  try {
		ist->inizializzaCostante(intern,v);               // come l'inizializzatore: ignora const e stati
	  } catch (domain_error& e) {
		errore(e.what(),ra);
	  }
	  if (c->costanteSlot(pos)) ist->slot(pos)->congela();
	}
  }
  // una riga del vecchio cpl; nullptr per quelle uguali in cpl2: contenitori e riferimenti
  obj* rigaVecchia(const string& t){
	if (t=="Nil") return theNil;
	if (t=="True") return theTrue;
	if (t=="False") return theFalse;
	char c0=t[0];
	if (c0=='\'') return new strObj(decodifica(t));
	if (c0=='-' || (c0>='0' && c0<='9')) {
	  size_t p=t.find(".#");                              // i float speciali di Windows: 1.#INF, 1.#QNAN, -1.#IND
	  if (p==string::npos) return numero(t);
	  if (t.compare(p,5,".#INF")==0) return new floatObj(c0=='-'?-INFINITY:INFINITY);
	  return new floatObj(NAN);
	}
	if (c0=='L') return numero(t.substr(1));
	if (t=="#--" || t=="#::" || t=="#-:") return theNil;  // date e ore non valide: cpl2 non le ha
	if (c0=='#') return data(t);
	if (c0=='I' && t.size()>1) return istanza(t.substr(1));
	if (c0=='C' || c0=='B') errore("cannot read a class or a type: "+t);
	if (t=="[" || t=="[]" || t=="{" || t=="{}" || c0=='O') return nullptr;
	errore("invalid line: "+t);
  }
  obj* valore(const string& t){
	if (t.empty()) errore("empty line");
	if (vecchio) {
	  obj* v=rigaVecchia(t);
	  if (v!=nullptr) return v;
	}
	if (t=="nil") return theNil;
	if (t=="true") return theTrue;
	if (t=="false") return theFalse;
	char c0=t[0];
	if (c0=='"') return new strObj(decodifica(t));
	if (c0=='+' || c0=='-' || (c0>='0' && c0<='9')) return numero(t);
	if (c0=='#') return data(t);
	if (t=="[]") return registra(new arrayObj());
	if (t=="{}") return registra(new dictObj());
	if (t=="||") return registra(new tupleObj(0));
	if (t=="[") {
	  arrayObj* a=new arrayObj();
	  registra(a);
	  for (;;) {string e=prossima();if (e=="]") return a;obj* v=valore(e);a->a.push_back(v);}
	}
	if (t=="{") {
	  dictObj* d=new dictObj();
	  registra(d);
	  for (;;) {
		string k=prossima();
		if (k=="}") return d;
		if (k[0]!=(vecchio?'\'':'"')) errore("a dictionary key must be a string: "+k);
		string chiave=decodifica(k);
		obj* v=valore(prossima());
		d->map[chiave]=v;
	  }
	}
	if (t=="|>") {
	  tupleObj* u=new tupleObj(0);
	  registra(u);
	  for (;;) {string e=prossima();if (e==">|") return u;obj* v=valore(e);u->a.push_back(v);}
	}
	if (c0=='O' && t.size()>1 && t.find_first_not_of("0123456789",1)==string::npos) {
	  size_t n=strtoull(t.c_str()+1,nullptr,10);
	  if (n<1 || n>oggetti.size()) errore("reference to an object not read yet: "+t);
	  return oggetti[n-1];
	}
	if (t.compare(0,2,"i ")==0) return istanza(t.substr(2));
	if (t.compare(0,2,"e ")==0) {
	  long r=f->riga;
	  string nome=t.substr(2);
	  obj* e=risolvi(nome,2,"enum");
	  const tipo* tt=e->comeTipo();
	  if (tt==nullptr || tt->genere()!=genereTipo::ENUM) errore(nome.substr(0,nome.rfind('.'))+" is not an enum",r);
	  try {
		return e->load(theStringIntern.add(nome.substr(nome.rfind('.')+1)));
	  } catch (domain_error& x) {errore(x.what(),r);}
	}
	errore("invalid line: "+t);
  }
};

obj* rileggiValore(fileObj* f,const string& ipc){
  lettore l(f,*interpCorrente);
  l.ipc=ipc;
  if (!f->leggiRiga(l.linea)) throw domain_error("Retrieve: end of file");
  if (l.linea.compare(0,3,"\xEF\xBB\xBF")==0) l.linea.erase(0,3);                    // il BOM
  if (l.linea.compare(0,3,"\xEF\xBF\xBC")==0) {l.linea.erase(0,3);l.vecchio=true;}   // U+FFFC: solo il vecchio cpl lo scrive
  obj* v=l.valore(string(l.linea));
  lockgc_ptr<obj> tieni{v};
  string fineV;
  bool c=f->leggiRiga(fineV);
  if (!c || fineV!=FINE_VALORE) l.errore("'" FINE_VALORE "' expected at the end of the value",c?f->riga:f->riga+1);
  if (tipocheckOpzione) for (instanceObj* i:l.istanze)     // change uso-prima-assegnazione
	i->classe()->attributiAssegnati(i,(ipc.empty()?"Retrieve: ":ipc+": ")+i->classe()->getName());
  for (instanceObj* i:l.istanze)                          // alla fine: con i cicli un'istanza era incompleta
	if (!i->classe()->invarianti.empty()) i->classe()->invariantiValgono(i,*interpCorrente,ipc.empty()?"Retrieve":ipc);
  for (instanceObj* i:l.istanze) if (i->classe()->posDone>=0) registraDone(i);
  return v;
}

#include "tempo.cpp"             // i timer del modulo time (change modulo-time)
#include "ipc.cpp"               // il modulo ipc (change modulo-ipc)

// o.Clone quando la classe non ha Clone (ne' un membro con quel nome), e LoadAttr, StoreAttr, AttrType, che nessuna
// classe puo' dichiarare: il metodo built-in legato
obj* instanceObj::metodoDiIstanza(int intern){
  static const int iClone=theStringIntern.add("Clone"),iLoad=theStringIntern.add("LoadAttr"),iStore=theStringIntern.add("StoreAttr"),
	iTipo=theStringIntern.add("AttrType");
  if (intern!=iClone && intern!=iLoad && intern!=iStore && intern!=iTipo) return nullptr;
  static tabellaMetodi& t=metodiNativi()["instance"];
  return new metodoLegato(this,cercaMetodo(t,intern));
}

// c[i, j] / c[i, j] := v su un'istanza (change indici-multipli): come slice/storeslice, il metodo
// legato e gli argomenti sullo stack dell'interprete in esecuzione; il valore per primo
obj* instanceObj::multislice(const vector<obj*>& idx){
  interp& in=*interpCorrente;
  obj* m=theClass->posMultislice<0?inoltroSpeciale("Multislice"):theClass->legaMetodo(theClass->posMultislice,this);
  in.stack.push_back(m);in.sp++;
  for (obj* i:idx) {in.stack.push_back(i);in.sp++;}
  m->call((int)idx.size(),in);
  obj* r=in.stack[in.sp];
  in.stack.pop_back();in.sp--;
  return r;
}
void instanceObj::multistoreslice(const vector<obj*>& idx,obj* value){
  interp& in=*interpCorrente;
  obj* m=theClass->posMultistoreslice<0?inoltroSpeciale("Multistoreslice"):theClass->legaMetodo(theClass->posMultistoreslice,this);
  in.stack.push_back(m);in.sp++;
  in.stack.push_back(value);in.sp++;
  for (obj* i:idx) {in.stack.push_back(i);in.sp++;}
  m->call((int)idx.size()+1,in);
  in.stack.pop_back();in.sp--;                            // il risultato (nil) della proc
}

void classObj::addBaseClass(classObj* d){
  // aggiunge la classe alla lista delle classi da cui la classe corrente eredita	
  baseClasses.push_back(d);
  // aggiungerà tutto quello che viene derivato alla chiusura della classe
}

static bool eEvento(obj* o){return o->procType()==1 && static_cast<const procObj*>(o)->evento;}

void classObj::expandBaseClasses(){
  // esplora le classi da cui deriva questa classe e mette tutti i metodi/attributi che trova se non sono già definiti
  // in questo modo prima mette i metodi della classe, poi aggiunge quelli delle classi da cui deriva
  // questa operazione viene chiamata dal pCode ENDCLASS
  // Regole:
  // - un nome gia' definito nella classe nasconde quello della base solo se entrambi sono metodi (proc/func):
  //   un attributo non si ridefinisce, ne' si puo' sostituire un metodo con un attributo o viceversa
  // - un metodo che arriva da due classi base diverse e' ambiguo: la classe deve ridefinirlo
  // - un attributo che arriva da due classi base diverse e' un errore
  // - lo stesso nome che arriva per due strade dalla stessa definizione (ereditarieta' a diamante) non e' un conflitto
  auto errore=[this](const string& msg){
	string err="class "+getName()+": "+msg;
	throw domain_error(err);
  };
  // L'origine di un metodo e' il procObj stesso: addBaseClass/expand copiano il puntatore, quindi lo stesso
  // metodo arrivato per due strade e' lo stesso oggetto, e getCtx() e' la classe che lo ha definito.
  // L'origine di un attributo e' in origini: il valore iniziale non lo identifica (theNil e le costanti sono condivisi).
  // un template di metodo generico (change metodi-generici) e' un metodo: origine il template stesso
  auto eMetodo=[](obj* o){return o->procType()!=0 || o->templateDiMetodo();};
  // dove e' stato definito il nome k che vale o nella classe c (per i messaggi)
  auto daDove=[&](obj* o,classObj* c,int k)->string{
	if (o->templateDiMetodo()) return static_cast<templateObj*>(o)->modulo->getName();
	if (eMetodo(o)) return dynamic_cast<const procObj*>(o)->getCtx()->getName();
	return c->origini.at(k)->getName();
  };
  // i nomi definiti nella classe stessa, prima di aggiungere quelli ereditati;
  // gli attributi propri hanno come origine la classe stessa
  ankerl::unordered_dense::set<int> propri;
  for(int i=0;i<dimensione();i++){
	int k=nomeSlot(i);
	obj* v=slot(i);
	propri.insert(k);
	if (!eMetodo(v)) origini[k]=this;
  }
  for(classObj* d:baseClasses){
    // ora deve aggiungere tutto quello che trova nella classe base a questa nuova classe
    //cout << "class " << d->print() << endl;
    // i nomi della base in ordine di posizione: quelli nuovi si aggiungono in coda
    for(int i=0;i<d->dimensione();i++) {
	  int k=d->nomeSlot(i);
	  obj* v=d->slot(i);
	  string nome=theStringIntern.get(k);
	  if (nome.find('.')!=string::npos) continue;           // nomi nascosti (campi.init): ogni classe ha i suoi
	  bool metodo=eMetodo(v);
	  int pos=posizioneDi(k);
	  // un parametro di tipo della base (change classi-generiche): si eredita se il nome e' nuovo,
	  // altrimenti vale quello che c'e' gia' se e' anch'esso un parametro di tipo (proprio o di una
	  // base precedente); i metodi della base leggono il suo con LOAD_PARTIPO
	  if (d->parametriTipo.count(k) && (pos<0 || parametriTipo.count(k))) {
		if (pos<0) {
		  aggiungi(k,d->tipoSlot(i),v);
		  marcaCostante(posizioneDi(k));
		  parametriTipo.insert(k);
		  origini[k]=d->origini.at(k);
		}
		continue;
	  }
	  if (pos<0){
        // nome nuovo: si eredita, con il tipo di redef se c'e'
		obj* stretto=ristretti.empty()?nullptr:restringi(k,d,i);
        aggiungi(k,stretto?stretto:d->tipoSlot(i),v);
        if (d->flagSlot(i)) marcaFlag(posizioneDi(k),d->flagSlot(i));  // un metodo o un enum ereditato resta costante, un membro local resta local
        if (!metodo) origini[k]=d->origini.at(k);
        continue;
	  }
	  obj* esistente=slot(pos);
	  bool metodoEsistente=eMetodo(esistente);
	  // change eventi: chi emette conta sui contratti del suo evento
	  if (metodo && metodoEsistente && v!=esistente && (eEvento(v) || eEvento(esistente))) {
		if (!propri.count(k)) errore("event '"+nome+"' inherited from "+daDove(esistente,this,k)+" and "+daDove(v,d,k));
		if (eEvento(v)) errore("event '"+nome+"' of base class "+daDove(v,d,k)+" cannot be redefined");
		errore("'"+nome+"' is a method in base class "+d->getName()+" and cannot be redefined as an event");
	  }
	  if (propri.count(k)){
		// ridefinito nella classe: accettato solo se sono metodi tutti e due
		if (!metodo) errore("attribute '"+nome+"' already defined in base class "+d->getName());
		if (!metodoEsistente) errore("'"+nome+"' is a method in base class "+d->getName()+" and cannot be redefined as an attribute");
		// change stati-classi: una ridefinizione puo' solo allargare lo stato
		if (esistente->procType()!=0 && static_cast<const procObj*>(esistente)->protetto)
		  errore(nome+" redefines a method inside a with: a redefinition can only widen the state");
		// change funzioni-pure: la ridefinizione di un metodo puro resta pura
		if (v->chiamataPura() && !esistente->chiamataPura())
		  errore(nome+" redefines a pure method and must be pure");
		// generico da una parte sola: o.m[int] su un riferimento della base fallirebbe a runtime
		if (v->templateDiMetodo()!=esistente->templateDiMetodo()) {
		  if (v->templateDiMetodo()) errore(nome+" is generic in "+daDove(v,d,k)+" but not in "+getName());
		  errore(nome+" is generic in "+getName()+" but not in "+daDove(v,d,k));
		}
		// due template: stesso numero di parametri, vincoli uguali o piu' larghi (change controlli-vincoli, D2)
		if (v->templateDiMetodo()) {
		  const templateObj* tb=static_cast<const templateObj*>(v);
		  const templateObj* tr=static_cast<const templateObj*>(esistente);
		  if (tb->parametri.size()!=tr->parametri.size())
			errore(nome+" takes "+to_string(tb->parametri.size())+" type parameters in "+daDove(v,d,k)+
			       " but "+to_string(tr->parametri.size())+" in "+getName());
		  // parametri valore (change parametri-valore): stesso genere per posizione, tipi uguali
		  for(size_t i=0;i<tr->parametri.size();i++) {
			obj* vb=tb->tipiValore[i];
			obj* vr=tr->tipiValore[i];
			if ((vb==nullptr)!=(vr==nullptr)) {
			  if (vb) errore(nome+" has a value parameter "+theStringIntern.get(tb->parametri[i])+" in "+daDove(v,d,k)+" but not in "+getName());
			  errore(nome+" has a value parameter "+theStringIntern.get(tr->parametri[i])+" in "+getName()+" but not in "+daDove(v,d,k));
			}
			if (vb && !(sottotipo(vb,vr) && sottotipo(vr,vb)))
			  errore("the value parameter "+theStringIntern.get(tr->parametri[i])+" of "+nome+" is "+nomeArgomento(vb)+" in "+
			         daDove(v,d,k)+" but "+nomeArgomento(vr)+" in "+getName());
		  }
		  for(size_t i=0;i<tr->parametri.size();i++)
			for(obj* w:tr->vincoli[i]) {
			  bool coperto=false;
			  for(obj* vb:tb->vincoli[i]) if (sottotipo(vb,w)) {coperto=true;break;}
			  if (!coperto)
				errore("the constraint "+nomeArgomento(w)+" of "+theStringIntern.get(tr->parametri[i])+" in "+nome+
				       " is narrower than in "+daDove(v,d,k));
			}
		}
		// change redef-e-liskov: un membro vincolato si ridefinisce con la stessa firma
		if (liskov>=0) {
		  auto vi=d->vincolati.find(k);
		  if (vi!=d->vincolati.end()) checkFirma(k,esistente,v,daDove(v,d,k),vi->second);
		}
		continue;
	  }
	  // gia' ereditato da un'altra classe base
	  string da1=daDove(esistente,this,k),da2=daDove(v,d,k);
	  if (metodo && metodoEsistente){
		if (v==esistente) continue;                           // stesso metodo arrivato per due strade
		errore("method '"+nome+"' inherited from "+da1+" and "+da2+" must be redefined in the class");
	  }
	  if (!metodo && !metodoEsistente){
		if (origini.at(k)==d->origini.at(k)) {                // stesso attributo arrivato per due strade
		  // con un redef nelle basi i tipi possono essere diversi (change redef-e-liskov)
		  if (!ristretti.empty() && restringi(k,d,i)) continue;
		  obj* t1=tipoSlot(pos);
		  obj* t2=d->tipoSlot(i);
		  if (t1!=t2 && !(sottotipo(t1,t2) && sottotipo(t2,t1))) {
			string altra;
			for(classObj* b:baseClasses) if (altra.empty() && b->posizioneDi(k)>=0) altra=b->getName();
			errore("attribute '"+nome+"' has different types in "+altra+" and "+d->getName()+": narrow it with redef");
		  }
		  continue;
		}
		errore("attribute '"+nome+"' inherited from both "+da1+" and "+da2);
	  }
	  errore("'"+nome+"' inherited from "+da1+" and "+da2+" as both a method and an attribute");
    }
  }
}
	
// --- la regola di Liskov e redef (change redef-e-liskov) ---

// perche' le derivate di questa classe non possono restringere k (change liskov-sui-membri): promesso, o la classe e' normale
__attribute__((noinline,cold)) string classObj::percheVincolato(int k) const {
  auto it=promessi.find(k);
  if (it!=promessi.end()) return theStringIntern.get(k)+" is 'liskov' in "+getName()+(it->second.empty()?"":": "+it->second);
  return "allowed only if "+getName()+" is 'not liskov'"+(motivo.empty()?"":"; "+getName()+" is 'liskov': "+motivo);
}
static string soloSeAperta(const classObj* c,int k){return " ("+c->percheVincolato(k)+")";}

// un membro della classe che non e' un attributo: un metodo, un enum, uno stato, un parametro di tipo
static bool eAttributo(classObj* c,int pos){
  obj* v=c->slot(pos);
  return v->procType()==0 && !v->templateDiMetodo() && !v->statoDiClasse() && !c->parametriTipo.count(c->nomeSlot(pos)) &&
         !(v!=(obj*)theNil && c->costanteSlot(pos));
}

__attribute__((noinline)) obj* classObj::restringi(int k,classObj* d,int pos){
  for(auto& [n,t]:ristretti) if (n==k) {
	string chi="class "+getName()+": redef "+theStringIntern.get(k)+": ";
	if (!eAttributo(d,pos)) throw domain_error(chi+"it is not an attribute in base class "+d->getName());
	auto vi=d->vincolati.find(k);
	if (vi!=d->vincolati.end()) throw domain_error(chi+vi->second->percheVincolato(k));
	erroreSeTemplate(t);
	if (t!=(obj*)theNil && t->comeTipo()==nullptr) throw domain_error(chi+t->print()+" is not a type");
	if (!sottotipo(t,d->tipoSlot(pos)))
	  throw domain_error(chi+nomeArgomento(t)+" is not a subtype of "+nomeArgomento(d->tipoSlot(pos))+", its type in "+d->getName());
	return t;
  }
  return nullptr;
}

// dopo expandBaseClasses: ogni redef ha trovato il suo attributo
void classObj::checkRistretti(){
  for(auto& [k,t]:ristretti) {
	bool trovato=false;
	for(classObj* b:baseClasses) {
	  int p=b->posizioneDi(k);
	  if (p<0) continue;
	  trovato=true;
	  if (!eAttributo(b,p)) throw domain_error("class "+getName()+": redef "+theStringIntern.get(k)+": it is not an attribute in base class "+b->getName());
	}
	if (!trovato) throw domain_error("class "+getName()+": redef "+theStringIntern.get(k)+": no base class has this attribute");
  }
}

// i parametri di un metodo generico, letti nel p-code: la firma si conosce solo a ogni istanziazione. Il tipo resta
// nullptr e non si confronta; di un parametro aggiunto si sa almeno se il tipo finisce con "!"
struct parametroLetto {parametroFirma p;bool nonNil;};
static vector<parametroLetto> parametriDi(const obj* m){
  vector<parametroLetto> r;
  if (!m->templateDiMetodo()) {
	for(const parametroFirma& p:static_cast<const firmaType*>(m->tipoDi())->elenco()) {
	  verifica c;
	  r.push_back({p,p.tipo!=(obj*)theNil && !staIn(p.tipo,theNil,c)});
	}
	return r;
  }
  const templateObj* t=static_cast<const templateObj*>(m);
  const pcodeProgram& prg=*t->prg;
  int i=t->inizio;
  while (prg[i].getCode()!=P_FUNC && prg[i].getCode()!=P_PROC) i++;
  for(i++;prg[i].getCode()!=P_ENDPARM;i++) {
	int c=prg[i].getCode();
	if (c!=P_PARM && c!=P_PARM_DEFAULT && c!=P_PARM_REF && c!=P_PARM_REF_DEFAULT && c!=P_PARM_VA && c!=P_PARM_VD) continue;
	bool rif=c==P_PARM_REF || c==P_PARM_REF_DEFAULT;
	r.push_back({{prg[i].getIntValue(),nullptr,rif || c==P_PARM_DEFAULT,(char)(c==P_PARM_VA?'.':c==P_PARM_VD?'*':0),rif},prg[i-1].getCode()==P_NOT_TYPE});
	if (c==P_PARM_DEFAULT || c==P_PARM_REF_DEFAULT) while (prg[i].getCode()!=P_ENDPARM_DEFAULT) i++;
  }
  return r;
}

// il metodo k della classe ha la firma di quello di una base (o di un'interfaccia) che lo vincola: stesso genere, stessi
// parametri; il risultato puo' essere piu' stretto, e si possono aggiungere in fondo parametri che chi chiama puo' non passare
void classObj::checkFirma(int k,obj* mio,obj* suo,const string& dove,classObj* chi,const string& del){
  static const int nInit=theStringIntern.add("Init");
  if (k==nInit) return;
  auto errore=[&](const string& m){
	string n=theStringIntern.get(k);
	throw domain_error("class "+getName()+": "+n+del+" does not keep the signature of "+dove+"."+n+": "+m+soloSeAperta(chi,k));
  };
  auto eFunc=[](obj* m){return m->templateDiMetodo()?static_cast<const templateObj*>(m)->genere==templateObj::FUNZIONE:m->procType()==2;};
  if (eFunc(mio)!=eFunc(suo)) errore(eFunc(mio)?"it is a func, not a proc":"it is a proc, not a func");
  vector<parametroLetto> pm=parametriDi(mio),ps=parametriDi(suo);
  auto modo=[](const parametroFirma& p){return p.perRif?"by reference":p.variadico=='.'?"variadic":p.variadico=='*'?"named variadic":"by value";};
  for(size_t i=0;i<ps.size();i++) {
	const parametroFirma& s=ps[i].p;
	string n="parameter "+theStringIntern.get(s.nome);
	if (i>=pm.size()) errore(n+" is missing");
	const parametroFirma& m=pm[i].p;
	if (m.nome!=s.nome) errore("parameter "+to_string(i+1)+" is named "+theStringIntern.get(m.nome)+", not "+theStringIntern.get(s.nome));
	if (m.perRif!=s.perRif || m.variadico!=s.variadico) errore(n+" is "+modo(m)+", not "+modo(s));
	if (m.tipo && s.tipo && !(sottotipo(m.tipo,s.tipo) && sottotipo(s.tipo,m.tipo)))
	  errore(n+" is "+nomeArgomento(m.tipo)+", not "+nomeArgomento(s.tipo));
	if (s.haDefault && !m.haDefault) errore(n+" needs a default value");
  }
  for(size_t i=ps.size();i<pm.size();i++) {
	const parametroFirma& m=pm[i].p;
	if (!m.haDefault && m.variadico==0 && pm[i].nonNil) errore("the added parameter "+theStringIntern.get(m.nome)+" needs a default value");
  }
  if (!eFunc(mio) || mio->templateDiMetodo()) return;
  obj* rm=static_cast<const firmaType*>(mio->tipoDi())->risultatoFirma();
  obj* rs=static_cast<const firmaType*>(suo->tipoDi())->risultatoFirma();
  if (!sottotipo(rm,rs)) errore("the result is "+nomeArgomento(rm)+", not a subtype of "+nomeArgomento(rs));
}

// un membro e' vincolato se lo vincola la classe stessa, una base o un'interfaccia che ce l'ha
void classObj::calcolaVincolati(){
  auto vincola=[this](int k){
	if (theStringIntern.get(k).find('.')!=string::npos) return;
	if (liskov==1 || promessi.count(k)) {vincolati[k]=this;return;}
	for(auto* v:{&baseClasses,&implementClasses})
	  for(classObj* b:*v) if (!vincolati.count(k)) {
		auto it=b->vincolati.find(k);
		if (it!=b->vincolati.end()) vincolati[k]=it->second;
	  }
  };
  for(int i=0;i<dimensione();i++) vincola(nomeSlot(i));
  for(auto& [k,x]:inoltri) vincola(k);                     // change delega
}

// change contratti-ereditati: il contratto di m, se ha dei post che una derivata puo' ereditare
static bool leggiPromessa(const procObj* m,promessa& p){
  const pcodeProgram& prg=*m->programma();
  int da=m->inizioCorpo(),posts=-1,blocco=0;
  // le variabili del corpo, che fuori non esistono, e i parametri che il corpo assegna: chi chiama conosce solo il
  // valore che ha passato
  ankerl::unordered_dense::set<int> corpo,scritti;
  p.m=m;p.testa=da;
  for (int i=da;posts<0;i++) {
	const pcode& x=prg[i];
	int c=x.getCode();
	if (c==P_ENDPROC || c==P_ENDFUNC || c==P_ABSTRACT) return false;
	if (c==P_POSTS) posts=i;
	else if (c==P_BEGIN) blocco++;
	else if (c==P_ENDBEGIN) blocco--;
	else if (c==P_VAR || c==P_BLOCK_VAR || c==P_BLOCK_VAR_STORE || c==P_CATCH) {
	  if (c==P_VAR && theStringIntern.get(x.getIntValue()).compare(0,4,"old.")==0) {p.testa=i+2;p.conPre=false;}
	  else corpo.insert(x.getIntValue());
	}
	else if (c==P_STORE || c==P_STORE_LOCAL || c==P_LOADREF || c==P_FOR_TO || c==P_FOR_DOWNTO || c==P_FOREACH_VAR || c==P_FOREACH_KEY)
	  scritti.insert(x.getIntValue());
	else if (blocco==0 && (c==P_PRE || c==P_STATE_PRE)) {p.testa=i+1;p.conPre=c==P_PRE;}
  }
  for (int j=0;j<m->getParm()->numParametri();j++) {
	int n=m->getParm()->nomeSlot(j);
	if (scritti.count(n) && !m->getParm()->eRif(j)) corpo.insert(n); else corpo.erase(n);
  }
  int inizio=posts+1;
  bool buono=true;
  for (int i=inizio;;i++) {
	const pcode& x=prg[i];
	int c=x.getCode();
	if (c==P_ENDPROC || c==P_ENDFUNC) break;
	if ((c==P_LOAD || c==P_LOAD_LOCAL) && corpo.count(x.getIntValue())) buono=false;
	if (c==P_POST) {
	  if (buono) p.post.push_back({inizio,i});
	  inizio=i+1;
	  buono=true;
	}
  }
  return !p.post.empty();
}

// change interfaccia-esposta: il p-code [da,a) del metodo m nomina un membro local di i (nel metodo un membro nudo e' sempre
// un LOAD), direttamente o nella condizione dello stato che lo protegge
static bool nominaLocale(const procObj* m,int da,int a,const classObj* i){
  const pcodeProgram& prg=*m->programma();
  for (int j=da;j<a;j++) {
	int c=prg[j].getCode();
	if (c==P_LOAD) {
	  int p=i->posizioneDi(prg[j].getIntValue());
	  if (p>=0 && i->localeSlot(p)) return true;
	}
	else if (c==P_STATE_PRE) {
	  const classObj* d=dynamic_cast<const classObj*>(m->getCtx());
	  int k=static_cast<const pcodeStatePre&>(prg[j]).k;
	  while (d!=nullptr && k!=0) {
		auto it=d->stati.find(k);
		if (it==d->stati.end()) break;
		if (const procObj* w=it->second.pred) {
		  int f=w->inizioCorpo();
		  while ((*w->programma())[f].getCode()!=P_ENDFUNC) f++;
		  if (nominaLocale(w,w->inizioCorpo(),f,i)) return true;
		}
		k=it->second.padre;
	  }
	}
  }
  return false;
}
// quello che della promessa p si puo' chiedere a chi implementa i senza derivarne: non ha i membri local di i
static bool promessaEsposta(promessa& p,const classObj* i){
  if (nominaLocale(p.m,p.m->inizioCorpo(),p.testa,i)) return false;
  vector<pair<int,int>> buoni;
  for (auto& [da,a]:p.post) if (!nominaLocale(p.m,da,a,i)) buoni.push_back({da,a});
  p.post=std::move(buoni);
  return !p.post.empty();
}

// change contratti-ereditati: una classe promette i post dei suoi metodi, se non e' "not liskov", e quelli che ha
// ereditato; il metodo visibile deve mantenere quelli delle basi e delle interfacce (non i propri: li ha nel corpo)
void classObj::calcolaPromesse(){
  static const int init=theStringIntern.add("Init"),done=theStringIntern.add("Done");
  vector<pair<int,obj*>> metodi;                           // il valore nullptr: inoltrato (change delega)
  for (int i=0;i<dimensione();i++) metodi.push_back({nomeSlot(i),slot(i)});
  for (auto& [k,x]:inoltri) if (x.genere=='m') metodi.push_back({k,nullptr});
  for (auto& [k,v]:metodi) {
	if (k==init || k==done || (v!=nullptr && v->procType()==0)) continue;
	vector<promessa> tutte;
	for (auto* l:{&baseClasses,&implementClasses})
	  for (classObj* b:*l) {
		auto it=b->promesse.find(k);
		if (it==b->promesse.end()) continue;
		for (promessa p:it->second) {
		  bool gia=false;
		  for (const promessa& q:tutte) if (q.m==p.m) gia=true;
		  if (!gia && (l==&baseClasses || promessaEsposta(p,b))) tutte.push_back(std::move(p));
		}
	  }
	const procObj* mio=static_cast<const procObj*>(v);
	if (liskov>=0) {                                       // la classe di un .pcd di prima gira come girava
	  vector<promessa> altre;
	  for (const promessa& p:tutte) if (p.m!=mio) altre.push_back(p);
	  if (!altre.empty()) ereditate[k]=std::move(altre);
	}
	promessa p;
	bool gia=false;
	for (const promessa& q:tutte) if (mio!=nullptr && q.m==mio) gia=true;
	if ((liskov==1 || promessi.count(k)) && !gia && mio!=nullptr && leggiPromessa(mio,p)) tutte.push_back(std::move(p));
	if (!tutte.empty()) promesse[k]=std::move(tutte);
  }
}

pcodeLiskov::pcodeLiskov(const string& s):spcode(s){
  code=P_LISKOV;
  value=atoi(s.c_str());
  size_t i=s.find(' ');
  if (i!=string::npos) motivo=s.substr(i+1);
}
void pcodeLiskov::exec(interp& interpreter) const {interpreter.pending_class->liskov=value;interpreter.pending_class->motivo=motivo;}

// change liskov-sui-membri: "a b[: motivo]"
pcodePromised::pcodePromised(const string& s):spcode(s){
  code=P_PROMISED;
  size_t p=s.find(':');
  if (p!=string::npos) motivo=s.substr(min(p+2,s.size()));
  istringstream is(s.substr(0,p));
  string n;
  while (is >> n) nomi.push_back(theStringIntern.add(n));
}
void pcodePromised::exec(interp& interpreter) const {
  for(int n:nomi) interpreter.pending_class->promessi[n]=motivo;
}

pcodeRedef::pcodeRedef(const string& s):spcode(s){
  code=P_REDEF;
  size_t i=0;
  while (i<s.size()) {
	size_t j=s.find(' ',i);
	if (j==string::npos) j=s.size();
	if (j>i) nomi.push_back(theStringIntern.add(s.substr(i,j-i)));
	i=j+1;
  }
}
void pcodeRedef::exec(interp& interpreter) const {
  for(int n:nomi) interpreter.pending_class->ristretti.push_back({n,interpreter.stack[interpreter.sp]});
  interpreter.stack.pop_back();
  interpreter.sp--;
}

void classObj::checkNomiBloccati(){
  // dopo expandBaseClasses: il layout ha i membri propri e quelli ereditati. Si uniscono le tabelle
  // delle basi (gia' complete: ognuna ha fatto lo stesso alla sua creazione); vince il primo, quindi
  // i nomi propri (da CLASSUSE) e poi le basi in ordine di dichiarazione
  for(classObj* d:baseClasses)
	for(auto& [k,c]:d->bloccati) bloccati.emplace(k,c);
  auto errore=[this](const string& msg){
	string err="class "+getName()+": "+msg;
	throw domain_error(err);
  };
  // si controlla in ordine di posizione dei membri, per un messaggio deterministico
  for(int i=0;i<dimensione();i++){
	int k=nomeSlot(i);
	auto it=bloccati.find(k);
	if (it==bloccati.end()) continue;
	string nome=theStringIntern.get(k);
	classObj* c=it->second;
	if (c!=this) errore("name '"+nome+"' is blocked by class "+c->getName()+" (module name used in its methods)");
	// bloccato dalla classe stessa: il compilatore esclude i membri propri, quindi e' ereditato
	obj* v=slot(i);
	string origine=v->procType()!=0?dynamic_cast<const procObj*>(v)->getCtx()->getName():origini.at(k)->getName();
	errore("name '"+nome+"' is a module name used in its methods and a member of base class "+origine);
  }
}

// enum alfa a1,a2,...: crea l'enum e la dichiara nel contesto corrente (modulo o classe in
// costruzione), senza tipo dichiarato, come una classe
void pcodeEnum::exec(interp& interpreter) const {
  enumType* e=new enumType(nomi[0]);
  lockgc_ptr<enumType> tieni{e};                          // raggiungibile finche' non e' nel contesto
  e->dichiarante=interpreter.context->getName();          // per Save: e m.colore.rosso
  for(size_t i=1;i<nomi.size();i++) e->aggiungiValore(nomi[i]);
  interpreter.context->add(nomi[0],theNil,e);
  interpreter.context->marcaCostanteNome(nomi[0]);
}

// type <tipo> <nome>: il tipo e' in cima allo stack, il nome lo dichiara senza tipo dichiarato
// (come una classe o un'enum: vale l'oggetto tipo, quindi btype lo usa come tipo)
void pcodeTypeDecl::exec(interp& interpreter) const {
  interpreter.context->add(value,theNil,interpreter.stack[interpreter.sp]);
  interpreter.context->marcaCostanteNome(value);
  interpreter.sp--;
  interpreter.stack.pop_back();
}

void pcodeClassUse::exec(interp& interpreter) const {
  classObj* c=interpreter.pending_class;
  for(int n:nomi) c->blocca(n);
}

void classObj::checkImplementClasses(){
  // deve controllare che tutte le cose esposte dalle classi implementate ci siano nella classe attuale, esposte (change
  // interfaccia-esposta): non i membri local; non Init e Done, che chiama chi crea e chi rilascia l'oggetto; Clone e
  // Print, se mancano, sono quelli di ogni istanza
  static const int init=theStringIntern.add("Init"),done=theStringIntern.add("Done"),
	clone=theStringIntern.add("Clone"),print=theStringIntern.add("Print");
  for(auto& i:implementClasses) {
	// cerca gli oggetti della classe implementata nella classe attuale  
	for(int j=0;j<i->dimensione();j++) {
	  int k=i->nomeSlot(j);
	  if (theStringIntern.get(k).find('.')!=string::npos) continue; // nomi nascosti (campi.init)
	  if (k==init || k==done || i->localeSlot(j)) continue;
	  const bool parametro=i->parametriTipo.count(k)!=0;    // T di un'interfaccia generica: non e' richiesto (change iterable)
	  if (!isLocal(k)) {
		if (k==clone || k==print || inoltraMembro(i,k,i->slot(j),i->tipoSlot(j)) || parametro) continue;
		// c'è un oggetto in una classe implementata che non esiste nella classe attuale
		string err="class "+getName()+" does not implement "+i->getName()+"."+theStringIntern.get(k);
		throw domain_error(err);
	  }
	  if (parametro) continue;
	  int p=posizioneDi(k);
	  if (localeSlot(p))
		throw domain_error("class "+getName()+": "+theStringIntern.get(k)+" is local, but "+i->getName()+" exposes it");
	  if (eEvento(slot(p))!=eEvento(i->slot(j)))
		throw domain_error("class "+getName()+": "+theStringIntern.get(k)+(eEvento(slot(p))?" is an event, but not in ":" must be an event, as in ")+i->getName());
	  controllaMembro(i,k,slot(p),tipoSlot(p),i->slot(j),i->tipoSlot(j));
	}
	// quello che la classe implementata inoltra a sua volta (change delega)
	for(auto& [k,x]:i->inoltri) {
	  if (isLocal(k)) {
		int p=posizioneDi(k);
		if (localeSlot(p)) throw domain_error("class "+getName()+": "+theStringIntern.get(k)+" is local, but "+i->getName()+" exposes it");
		controllaMembro(i,k,slot(p),tipoSlot(p),x.membro,x.tipo);
	  }
	  else if (!inoltraMembro(i,k,x.membro,x.tipo))
		throw domain_error("class "+getName()+" does not implement "+i->getName()+"."+theStringIntern.get(k));
	}
  }
}

// change redef-e-liskov: la firma dei metodi, il tipo degli attributi, come nella classe implementata i
void classObj::controllaMembro(classObj* i,int k,obj* mio,obj* tipoMio,obj* suo,obj* tipoSuo,int delegato){
  auto vi=i->vincolati.find(k);
  if (liskov<0 || vi==i->vincolati.end() || i->parametriTipo.count(k)) return;
  bool mm=mio->procType()!=0 || mio->templateDiMetodo(),ms=suo->procType()!=0 || suo->templateDiMetodo();
  string n=theStringIntern.get(k),del=delegato<0?string():" of the delegate "+theStringIntern.get(delegato);
  if (mm!=ms) throw domain_error("class "+getName()+": "+n+del+" is "+(mm?"a method, not an attribute":"an attribute, not a method")+" as in "+i->getName()+soloSeAperta(vi->second,k));
  if (ms) {
	if (mio->templateDiMetodo()!=suo->templateDiMetodo())
	  throw domain_error("class "+getName()+": "+n+del+" is generic in "+(ms && suo->templateDiMetodo()?i->getName()+" but not in "+getName():getName()+" but not in "+i->getName()));
	checkFirma(k,mio,suo,i->getName(),vi->second,del);
  }
  else if (!(sottotipo(tipoMio,tipoSuo) && sottotipo(tipoSuo,tipoMio)))
	throw domain_error("class "+getName()+": attribute "+n+del+" is "+nomeArgomento(tipoMio)+", not "+nomeArgomento(tipoSuo)+" as in "+i->getName()+soloSeAperta(vi->second,k));
}

// --- la delega (change delega): le regole a ENDCLASS, ripetute in verify.cpp come le altre ---

pcodeDelegate::pcodeDelegate(const string& s):spcode(s){
  code=P_DELEGATE;
  istringstream is(s);
  string n;
  while (is >> n) nomi.push_back(theStringIntern.add(n));
}
void pcodeDelegate::exec(interp& interpreter) const {
  for(int n:nomi) {interpreter.pending_class->delegati.push_back(n);interpreter.pending_class->delegatiPropri++;}
}

bool classObj::vede(int k,obj*& membro,obj*& tipo){
  int p=posizioneDi(k);
  if (p>=0) {
	if (localeSlot(p)) return false;
	membro=slot(p);tipo=tipoSlot(p);
	return true;
  }
  auto it=inoltri.find(k);
  if (it==inoltri.end()) return false;
  membro=it->second.membro;tipo=it->second.tipo;
  return true;
}

// la classe del tipo di un delegato, con o senza !; nullptr se il tipo non e' una classe
static classObj* classeDelegato(obj* t){
  const tipo* x=t==nullptr || t==(obj*)theNil?nullptr:t->comeTipo();
  if (x!=nullptr && x->genere()==genereTipo::NOT) {
	t=const_cast<obj*>((const obj*)static_cast<const notType*>(t)->inter());
	x=t==(obj*)theNil?nullptr:t->comeTipo();
  }
  return x!=nullptr && x->genere()==genereTipo::CLASSE?static_cast<classObj*>(t):nullptr;
}

// prima delle interfacce: i delegati propri, e i delegati e gli inoltri delle basi
void classObj::ereditaInoltri(){
  for(int d:delegati) {
	int p=posizioneDi(d);
	if (p<0 || classeDelegato(tipoSlot(p))==nullptr)
	  throw domain_error("class "+getName()+": the type of the delegate "+theStringIntern.get(d)+" is "+(p<0?string("any"):nomeArgomento(tipoSlot(p)))+", not a class");
	if (implementClasses.empty())
	  throw domain_error("class "+getName()+": the delegate "+theStringIntern.get(d)+" needs an interface: class "+nomeCorto()+" <...>");
  }
  for(classObj* b:baseClasses) {
	for(int d:b->delegati) if (std::find(delegati.begin(),delegati.end(),d)==delegati.end()) delegati.push_back(d);
	for(auto& [k,x]:b->inoltri) {
	  string n=theStringIntern.get(k);
	  int p=posizioneDi(k);
	  if (p<0) {
		auto it=inoltri.find(k);
		if (it!=inoltri.end() && it->second.delegato!=x.delegato)
		  throw domain_error("class "+getName()+": "+n+" is forwarded by two base classes, to "+theStringIntern.get(it->second.delegato)+" and "+theStringIntern.get(x.delegato));
		inoltri.emplace(k,x);
		if (x.genere=='a') {
		  auto vi=b->vincolati.find(k);
		  controllaMezzi(k,x.tipo,b->getName(),vi==b->vincolati.end()?nullptr:vi->second);
		}
		continue;
	  }
	  // la classe ha un membro con il nome di uno che la base inoltra: solo un metodo suo al posto di un metodo
	  obj* mio=slot(p);
	  bool mm=mio->procType()!=0 || mio->templateDiMetodo();
	  if (x.genere!='m') throw domain_error("class "+getName()+": '"+n+"' is forwarded by base class "+b->getName()+" and cannot be redefined");
	  if (!mm) throw domain_error("class "+getName()+": '"+n+"' is a method in base class "+b->getName()+" and cannot be redefined as an attribute");
	  bool proprio=!mio->templateDiMetodo() && static_cast<const procObj*>(mio)->getCtx()==this;
	  if (mio->templateDiMetodo()) proprio=static_cast<templateObj*>(mio)->modulo==this;
	  if (!proprio) {
		bool sotto=false;                                    // ridefinito in una base che deriva da b
		for(classObj* c:baseClasses) if (c!=b && c->ereditaDa(b) && c->posizioneDi(k)>=0 && c->slot(c->posizioneDi(k))==mio) sotto=true;
		if (sotto) continue;
		throw domain_error("class "+getName()+": method '"+n+"' inherited from two base classes, one of which forwards it, must be redefined in the class");
	  }
	  if (x.membro->chiamataPura() && !mio->chiamataPura())
		throw domain_error("class "+getName()+": "+n+" redefines a pure method and must be pure");
	  controllaMembro(b,k,mio,tipoSlot(p),x.membro,x.tipo);
	}
  }
}

// get_x e set_x della classe al posto dell'attributo inoltrato x: il tipo con cui si legge e si scrive resta quello
void classObj::controllaMezzi(int k,obj* tipo,const string& dove,classObj* chi){
  auto it=accessori.find(k);
  if (it==accessori.end() || liskov<0 || chi==nullptr) return;
  string n=theStringIntern.get(k);
  auto errore=[&](const string& a,obj* t){
	throw domain_error("class "+getName()+": "+a+n+" is "+nomeArgomento(t)+", not "+nomeArgomento(tipo)+" as attribute "+n+" of "+dove+soloSeAperta(chi,k));
  };
  if (it->second.get>=0) {
	obj* t=static_cast<const funcObj*>(slot(it->second.get))->tipoRisultato();
	if (!sottotipo(t,tipo)) errore("get_",t);
  }
  if (it->second.set>=0) {
	obj* t=static_cast<const procObj*>(slot(it->second.set))->getParm()->tipoParametro(0);
	if (!sottotipo(tipo,t)) errore("set_",t);
  }
}

// la classe non ha il membro k di i (suo: il valore, tipo: il tipo di un attributo): lo si inoltra all'unico delegato
// che lo ha. false: nessuno lo ha
bool classObj::inoltraMembro(classObj* i,int k,obj* suo,obj* tipo){
  if (delegati.empty() || eEvento(suo)) return false;        // un evento lo dichiara chi lo emette (change eventi)
  auto gia=inoltri.find(k);
  bool metodo=suo->procType()!=0 || suo->templateDiMetodo();
  if (gia==inoltri.end()) {
	inoltro x;
	x.da=i;
	if (suo->statoDiClasse()) x.genere='s';
	else if (metodo) x.genere='m';
	else if (suo!=(obj*)theNil) x.genere='v';
	if (x.genere=='v') {x.membro=suo;x.tipo=tipo;}
	else for(int d:delegati) {
	  classObj* c=classeDelegato(tipoSlot(posizioneDi(d)));
	  obj *m,*t;
	  if (c==nullptr || !c->vede(k,m,t) || eEvento(m)) continue;
	  if (x.genere=='s' && !m->statoDiClasse()) continue;
	  if (x.membro!=nullptr)
		throw domain_error("class "+getName()+": "+theStringIntern.get(k)+" of "+i->getName()+" is in the classes of two delegates, "+
		                   theStringIntern.get(x.delegato)+" and "+theStringIntern.get(d));
	  x.delegato=d;x.membro=m;x.tipo=t;
	}
	if (x.membro==nullptr) return false;
	gia=inoltri.emplace(k,x).first;
  }
  inoltro x=gia->second;
  if (x.genere=='v' || x.genere=='s') return true;
  controllaMembro(i,k,x.membro,x.tipo,suo,tipo,x.delegato);
  auto vi=i->vincolati.find(k);
  if (!metodo) controllaMezzi(k,tipo,i->getName(),vi==i->vincolati.end()?nullptr:vi->second);
  return true;
}

// uno stato di una classe da cui ist non eredita: con un nome vale quello che ist ha (suo, o del delegato); senza, la
// condizione con i nomi letti attraverso i delegati
__attribute__((noinline)) int classObj::statoInoltrato(int k,instanceObj* ist,interp& in){
  vector<int> catena;
  for(int j=k;j!=0;j=stati.at(j).padre) catena.push_back(j);
  classObj* c=ist->classe();
  for(size_t q=catena.size();q-->0;) {
	const stato& s=stati.at(catena[q]);
	int p=s.nome<0?-1:c->posizioneDi(s.nome);
	auto it=s.nome<0?c->inoltri.end():c->inoltri.find(s.nome);
	obj* r;
	if ((p>=0 && c->slot(p)->statoDiClasse()) || (p<0 && it!=c->inoltri.end() && it->second.genere=='s')) r=ist->load(s.nome);
	else {
	  if (s.pred==nullptr) throw domain_error("class "+getName()+": with condition not found");
	  obj* m=new methFuncObjNudo(ist,static_cast<const funcObj*>(s.pred));
	  in.stack.push_back(m);in.sp++;
	  m->call(0,in);
	  r=in.stack[in.sp];
	  in.stack.pop_back();in.sp--;
	}
	if (r==theFalse) return catena[q];
	if (r!=theTrue) throw domain_error("with: the condition is not a bool: "+r->print());
  }
  return 0;
}

// --- la delega: gli accessi ---

const obj* instanceObj::callInoltrato(const classObj* c){
  static const int iCall=theStringIntern.add("Call");
  auto it=c->inoltri.find(iCall);
  return it==c->inoltri.end() || it->second.genere!='m'?nullptr:it->second.membro;
}

__attribute__((noinline)) obj* instanceObj::inoltroSpeciale(const char* nome){
  obj* m=leggiInoltro(theStringIntern.add(nome),theClass);
  if (m==nullptr) throw domain_error("class "+theClass->getName()+": "+nome+" not defined");
  return m;
}

static inline void controllaLocale(contextObj* c,int nome);
// l'oggetto a cui inoltrare: il valore dell'attributo in questo momento
instanceObj* instanceObj::delegatoDi(int intern,const classObj::inoltro& x){
  obj* v=loadDirect(x.delegato);
  instanceObj* d=v==nullptr || v==(obj*)theNil?nullptr:dynamic_cast<instanceObj*>(v);
  if (d==nullptr)
	throw domain_error(theStringIntern.get(intern)+": the delegate "+theStringIntern.get(x.delegato)+" of "+theClass->getName()+
	                   (v==nullptr || v==(obj*)theNil?" is nil":" is not an instance"));
  controllaLocale(d,intern);
  return d;
}

// ogni tanto, scendendo di delegato in delegato, si guarda se si torna qui: a quella profondita' un ciclo e' gia'
// cominciato, e questa istanza ne fa parte
static thread_local int theProfInoltri=0;
__attribute__((noinline,cold)) void instanceObj::controllaCiclo(int intern){
  instanceObj* p=this;
  for (int q=0;q<theProfInoltri;q++) {
	classObj* c=p->theClass;
	auto it=c->inoltri.find(intern);
	if (c->posizioneDi(intern)>=0 || it==c->inoltri.end() || it->second.genere=='v') return;
	p=dynamic_cast<instanceObj*>(p->loadDirect(it->second.delegato));
	if (p==nullptr) return;
	if (p==this) throw domain_error(theStringIntern.get(intern)+": the delegates of "+theClass->getName()+" form a cycle");
  }
}
struct profonditaInoltri {
  profonditaInoltri(instanceObj* i,int intern){if (++theProfInoltri%64==0) {try {i->controllaCiclo(intern);} catch (...) {theProfInoltri--;throw;}}}
  ~profonditaInoltri(){theProfInoltri--;}
};

// un metodo legato r (del delegato, o gia' avvolto) con un oggetto attraversato in piu'
static obj* avvolgi(obj* r,const strato& s){
  if (templateLegato* t=dynamic_cast<templateLegato*>(r)) {
	templateLegato* n=new templateLegato(t->inst,t->t);
	n->strati=t->strati;
	n->strati.push_back({s.inst,s.inv,nullptr});            // un metodo generico non ha promesse
	return n;
  }
  vector<strato> l;
  if (r->procType()==2) {
	methFuncObj* f=static_cast<methFuncObj*>(r);
	if (auto* x=dynamic_cast<methFuncObjInoltro*>(f)) l=x->strati;
	else if (auto* y=dynamic_cast<methFuncObjInv*>(f)) l.push_back({y->legato(),y->inv,y->er});
	else l.push_back({f->legato(),false,nullptr});
	l.push_back(s);
	return new methFuncObjInoltro(f->legato(),f->originale(),std::move(l));   // dall'originale: ctx e' quello della sua classe
  }
  methObj* p=static_cast<methObj*>(r);
  if (auto* x=dynamic_cast<methObjInoltro*>(p)) l=x->strati;
  else if (auto* y=dynamic_cast<methObjInv*>(p)) l.push_back({y->legato(),y->inv,y->er});
  else l.push_back({p->legato(),false,nullptr});
  l.push_back(s);
  return new methObjInoltro(p->legato(),p->originale(),std::move(l));
}

__attribute__((noinline)) obj* instanceObj::leggiInoltro(int intern,classObj* c){
  auto it=c->inoltri.find(intern);
  if (it==c->inoltri.end()) return nullptr;
  const classObj::inoltro x=it->second;
  if (x.genere=='v') return x.membro;
  profonditaInoltri prof(this,intern);
  lockgc_ptr<instanceObj> io{this},d{delegatoDi(intern,x)};
  obj* r=d.get()->load(intern);
  if (r==theNil && tipocheckOpzione) lettoNil(d.get(),intern);
  if (x.genere!='m') return r;
  auto e=c->ereditate.find(intern);
  strato s{this,!theClass->invarianti.empty(),e==c->ereditate.end()?nullptr:&e->second};
  if ((!s.inv && s.er==nullptr) || (r->procType()==0 && dynamic_cast<templateLegato*>(r)==nullptr)) return r;
  lockgc_ptr<obj> tieni{r};
  return avvolgi(r,s);
}

[[noreturn]] static void erroreCostanteIn(const contextObj* c,int intern);
__attribute__((noinline)) bool instanceObj::scriviInoltro(int intern,obj* value){
  auto it=theClass->inoltri.find(intern);
  if (it==theClass->inoltri.end()) return false;
  const classObj::inoltro x=it->second;
  if (x.genere!='a') erroreCostanteIn(this,intern);
  profonditaInoltri prof(this,intern);
  lockgc_ptr<instanceObj> io{this},d{delegatoDi(intern,x)};
  d.get()->store(intern,value);
  if (!theClass->invarianti.empty()) dopoScritturaInvariante(intern);
  return true;
}

string instanceObj::descriviLocale() const {return "class "+theClass->getName();}

obj* instanceObj::loadDirect(int intern) {
  // una sola ricerca, nel layout della classe: la posizione e' la stessa nell'istanza e nella classe
  int pos=posizioneNelLayout(intern);
  if (pos<0) {intero(guscio);return nullptr;}            // non e' un nome dell'istanza
  if (pos<dimensione() && slot(pos)!=theUninit) return slot(pos); // gia' materializzato
  // primo accesso: si materializza dalla stessa posizione della classe
  obj* res=theClass->slot(pos);
  switch (res->procType()){                              // un metodo va legato all'istanza
	case 1:case 2:res=nuovoMetodoLegato(this,res,classe());break;
	default:                                             // un metodo generico: il template legato
	  if (res->templateDiMetodo()) res=new templateLegato(this,static_cast<templateObj*>(res));
	  else if (res->statoDiClasse()) return leggiStato(res); // uno stato: il predicato, mai materializzato
	  else if (theSecondario && res->cessione()!=obj::COMUNE)   // C.x := [...] fatto dal principale
		throw domain_error("'"+theClass->getName()+"."+nomeVisibile(intern)+"' is not shared: a thread cannot use it");
  }
  // con il tipo della variabile/procedura dichiarato nella classe. Un'istanza const la leggono tutti i thread: non si scrive
  if (__builtin_expect(congelato,0) && attesa::attiva()) return res;
  materializza(pos,theClass->tipoSlot(pos),res);
  return res;
}

// o.X / o.X:=v quando X non e' un membro (change accessori): get_X o set_X della classe, chiamato
// come Slice sullo stack dell'interprete in esecuzione (l'istanza e' ancora sotto, il GC la vede).
// Fuori linea: il ramo comune di load/store (un membro) non cambia
__attribute__((noinline)) obj* instanceObj::leggiAccessore(int intern){
  auto it=theClass->accessori.find(intern);
  if (it==theClass->accessori.end()) return nullptr;
  if (it->second.get<0 && theClass->inoltri.count(intern)) return nullptr;   // la meta' che manca e' del delegato
  if (it->second.get<0) throw domain_error("class "+theClass->getName()+": "+theStringIntern.get(intern)+" is write-only");
  interp& in=*interpCorrente;
  obj* m=theClass->legaMetodo(it->second.get,this);
  in.stack.push_back(m);in.sp++;
  m->call(0,in);
  obj* r=in.stack[in.sp];
  in.stack.pop_back();in.sp--;
  return r;
}

__attribute__((noinline)) bool instanceObj::scriviAccessore(int intern,obj* value){
  auto it=theClass->accessori.find(intern);
  if (it==theClass->accessori.end()) return false;
  if (it->second.set<0 && theClass->inoltri.count(intern)) return false;
  if (it->second.set<0) throw domain_error("class "+theClass->getName()+": "+theStringIntern.get(intern)+" is read-only");
  interp& in=*interpCorrente;
  obj* m=theClass->legaMetodo(it->second.set,this);
  in.stack.push_back(m);in.sp++;
  in.stack.push_back(value);in.sp++;
  m->call(1,in);
  in.stack.pop_back();in.sp--;                            // il risultato (nil) della proc
  return true;
}

obj* instanceObj::load(int intern) {
  obj* o=loadDirect(intern);
  if (o!=nullptr) return o;
  o=leggiAccessore(intern);
  if (o!=nullptr) return o;
  o=metodoDiIstanza(intern);                               // o.Clone() senza Clone nella classe, o.LoadAttr()
  if (o!=nullptr) return o;
  o=leggiInoltro(intern,theClass);                         // un membro del delegato (change delega)
  if (o!=nullptr) return o;
  // l'istanza non fa piu' parte della catena dei metodi (ci pensano methVars/methFuncVars):
  // qui si arriva solo da obj.nome, e un nome che non e' dell'istanza e' un errore
  string err="name '"+theStringIntern.get(intern)+"' not found in istance of class "+theClass->getName();
  throw out_of_range(err);
}

// const profondo: l'istanza passa a un layout privato tutto costante, poi si congelano i valori
// degli attributi gia' materializzati (uno non materializzato vale lo slot della classe: nil, o un
// metodo). Il bit prima di scendere: un grafo con cicli si ferma
void instanceObj::congela(){
  if (congelato) return;
  congelato=true;
  rendiTuttoCostante();
  for (int p=0;p<dimensione();p++) {obj* v=slot(p);if (v!=theUninit) v->congela();}
}

// la scrittura di un nome costante: per un'istanza congelata il messaggio lo dice
[[noreturn]] __attribute__((noinline,cold)) static void erroreCostanteIn(const contextObj* c,int intern){
  if (c->istanzaCongelata()) throw domain_error(nomeVisibile(intern)+": the instance is constant and cannot be modified");
  erroreCostante(intern);
}

bool instanceObj::storeDirect(int intern, obj* value){
  int pos=posizioneNelLayout(intern);
  if (pos<0) {intero(guscio);return false;}              // non e' un nome dell'istanza
  // un metodo o un enum della classe (layout della classe), o uno stato: prima di materializzare,
  // perche' uno stato materializzato smetterebbe di essere un predicato; un attributo protetto
  // da un with si scrive solo nello stato (change stati-classi)
  char f=flagSlot(pos);
  if (f) {
	if (f&layout::FLAG_COSTANTE) erroreCostanteIn(this,intern);
	if (f&layout::FLAG_GUARDATO) theClass->controllaGuardia(intern,this);
  }
  if (pos>=dimensione() || slot(pos)==theUninit)
	materializza(pos,theClass->tipoSlot(pos),theClass->slot(pos)); // primo accesso: dalla stessa posizione della classe
  // il nome ora c'è, si salva come da contenitore (non risale: il nome e' locale)
  if (f&layout::FLAG_OSSERVATO) scriviOsservato(this,pos,value);
  else storeSlotInLinea(pos,value);
  if (f&layout::FLAG_INVARIANTE) dopoScritturaInvariante(intern);
  return true;
}

// STORE_INIT: la scrittura dell'inizializzatore di un attributo const, l'unica che ignora il flag.
// Fuori linea e lontana da storeDirect: un altro chiamante di storeSlot li' ha cambiato l'inlining
__attribute__((noinline)) void instanceObj::inizializzaCostante(int intern, obj* value){
  int pos=posizioneNelLayout(intern);
  if (pos<0) throw domain_error("STORE_INIT: "+theStringIntern.get(intern)+" is not an attribute of "+theClass->getName());
  if (pos>=dimensione() || slot(pos)==theUninit)
	materializza(pos,theClass->tipoSlot(pos),theClass->slot(pos));
  if (flagSlot(pos)&layout::FLAG_OSSERVATO) {scriviOsservato(this,pos,value);return;}
  storeSlot(pos,value);
}

// --- gli attributi per nome (change attributi-per-nome)

[[noreturn]] __attribute__((noinline,cold)) static void erroreNomeIstanza(const string& nome,const classObj* c){
  throw out_of_range("name '"+nome+"' not found in istance of class "+c->getName());
}
// un nome interno (campi.init, with.1) non si raggiunge, e nemmeno i metodi che ogni istanza ha senza dichiararli
int instanceObj::nomeDefinito(const string& nome) const {
  int k=nome.find('.')!=string::npos?0:theStringIntern.cerca(nome);
  if (k==0 || (posizioneNelLayout(k)<0 && !theClass->accessori.count(k) && !theClass->inoltri.count(k))) erroreNomeIstanza(nome,theClass);
  return k;
}
obj* instanceObj::leggiPerNome(const string& nome){
  int k=nomeDefinito(nome);
  controllaLocale(this,k);                                 // come LOADX
  obj* r=load(k);
  if (r==theNil && tipocheckOpzione) lettoNil(this,k);
  return r;
}
// il tipo dichiarato dell'attributo k: di un accessore quello del risultato di get_x, o del parametro di set_x; di un
// attributo inoltrato quello che ha nel delegato
obj* instanceObj::tipoAttributo(int k){
  controllaLocale(this,k);
  int pos=posizioneNelLayout(k);
  if (pos>=0) {
	if (!eAttributo(theClass,pos)) throw domain_error(theStringIntern.get(k)+" is not an attribute of "+theClass->getName());
	return theClass->tipoSlot(pos);
  }
  auto a=theClass->accessori.find(k);
  if (a!=theClass->accessori.end() && a->second.get>=0) return static_cast<funcObj*>(theClass->slot(a->second.get))->tipoRisultato();
  auto it=theClass->inoltri.find(k);
  if (it!=theClass->inoltri.end()) {
	if (it->second.genere!='a') throw domain_error(theStringIntern.get(k)+" is not an attribute of "+theClass->getName());
	profonditaInoltri prof(this,k);
	return delegatoDi(k,it->second)->tipoAttributo(k);
  }
  return static_cast<procObj*>(theClass->slot(a->second.set))->getParm()->tipoSlot(0);
}
obj* instanceObj::tipoPerNome(const string& nome){
  obj* t=tipoAttributo(nomeDefinito(nome));
  return t==nullptr?theNil.get():t;
}
// senza --typecheck: value adattato e controllato con il tipo di chi lo ricevera', prima di scrivere. Quello che store
// rifiuta per un altro motivo (una costante, un accessore in sola lettura) resta a lui, con il suo errore
void instanceObj::adattaPerNome(int k,lockgc_ptr<obj>& value){
  int pos=posizioneNelLayout(k), nome=k;
  obj* tipo;
  if (pos>=0) {
	char f=flagSlot(pos);
	if (f&layout::FLAG_COSTANTE) return;
	if (f&layout::FLAG_GUARDATO) theClass->controllaGuardia(k,this);   // l'errore dello stato viene prima di quello del tipo
	tipo=theClass->tipoSlot(pos);
  } else {
	auto a=theClass->accessori.find(k);
	if (a!=theClass->accessori.end() && a->second.set>=0) {
	  procParm* pp=static_cast<procObj*>(theClass->slot(a->second.set))->getParm();
	  tipo=pp->tipoSlot(0);
	  nome=pp->nomeSlot(0);
	} else {
	  auto it=theClass->inoltri.find(k);
	  if (it==theClass->inoltri.end() || it->second.genere!='a') return;
	  profonditaInoltri prof(this,k);
	  delegatoDi(k,it->second)->adattaPerNome(k,value);
	  return;
	}
  }
  struct acceso {int prima=tipocheckOpzione;acceso(){tipocheckOpzione=1;}~acceso(){tipocheckOpzione=prima;}} g;
  value=lockgc_ptr<obj>(adattaTipo(tipo,value.get()));     // con i tipi accesi un contenitore che non entra resta aperto
  checkTipoLento(nome,tipo,value.get());
}
void instanceObj::scriviPerNome(const string& nome,obj* value){
  int k=nomeDefinito(nome);
  controllaLocale(this,k);                                 // come STOREX
  lockgc_ptr<obj> v{value};
  if (!tipocheckOpzione) adattaPerNome(k,v);
  store(k,v.get());
}

void instanceObj::store(int intern, obj* value){
  if (storeDirect(intern,value)) return;
  if (scriviAccessore(intern,value)) return;
  if (scriviInoltro(intern,value)) return;
  string err="name '"+theStringIntern.get(intern)+"' not found in istance of class "+theClass->getName();
  throw out_of_range(err);
}

// --- il modello dei tipi: le due relazioni e le regole di ogni tipo ---

// Il valore v appartiene al tipo T. any (theNil o nessun tipo) accetta tutto; un T che non e' un
// tipo (var int mytype := 3 usato come tipo) non blocca un'assegnazione ed e' un errore per is.
// Il resto lo decide il tipo: le regole di assegnazione e di is differiscono solo dove lo dice
// verifica (il nil davanti alle foglie, la profondita' nei contenitori, any nelle unioni).
bool staIn(const obj* T,const obj* v,verifica& c){
  if (T==nullptr || T==(const obj*)theNil) return true;
  const tipo* t=T->comeTipo();
  if (t==nullptr) {
	if (c.regolaIs || c.intp) erroreSeTemplate(T);       // un template come tipo, in un controllo vero
	if (c.regolaIs) throw domain_error("is: "+T->print()+" is not a type");
	return true;
  }
  return t->contieneValore(v,c);
}

// S <= T fra tipi dichiarati. Prima i casi che non dipendono da T: any, identita', unioni, not
// (escludere nil e' piu' stretto), with (si confrontano solo per identita': due predicati non si
// confrontano); poi decide T.
bool sottotipo(const obj* S,const obj* T){
  if (T==nullptr || T==(const obj*)theNil) return true;
  if (S==T) return true;
  if (S==nullptr || S==(const obj*)theNil) {                // any e' sottotipo solo di any,
	const tipo* t=T->comeTipo();                            // anche come alternativa di un'unione
	if (t==nullptr || t->genere()!=genereTipo::UNIONE) return false;
	for(const obj* a:static_cast<const orType*>(T)->alts()) if (sottotipo(S,a)) return true;
	return false;
  }
  const tipo* s=S->comeTipo();
  const tipo* t=T->comeTipo();
  if (s==nullptr || t==nullptr) return false;
  if (s->genere()==genereTipo::UNIONE) {                    // ogni alternativa di S
	for(const obj* a:static_cast<const orType*>(S)->alts()) if (!sottotipo(a,T)) return false;
	return true;
  }
  if (t->genere()==genereTipo::UNIONE) {                    // almeno una alternativa di T
	for(const obj* a:static_cast<const orType*>(T)->alts()) if (sottotipo(S,a)) return true;
	return false;
  }
  if (t->genere()==genereTipo::NOT) return !s->ammetteNil() && sottotipo(S,static_cast<const notType*>(T)->inter());
  if (s->genere()==genereTipo::NOT) return sottotipo(static_cast<const notType*>(S)->inter(),T);
  if (s->genere()==genereTipo::WITH) return sottotipo(static_cast<const withType*>(S)->tipoBase(),T);
  if (t->genere()==genereTipo::WITH) return false;
  return t->accettaSottotipo(S);
}

// il genere del tipo di un valore (ARRAY per un array, FIRMA per una proc, ...), BASE se non ne ha
static genereTipo genereDi(const obj* v){
  const obj* t=v->tipoDi();
  const tipo* tt=t==nullptr?nullptr:t->comeTipo();
  return tt==nullptr?genereTipo::BASE:tt->genere();
}

// scende in un contenitore: la coppia resta in visita finche' non sono finiti i figli; una coppia
// che si ripresenta (a[0]:=a) vale true, il ciclo da solo non porta controesempi
template<typename F> static bool dentro(verifica& c,const obj* tipo,const obj* valore,F figli){
  for(const auto& [v,t]:c.visita)
	if (v==valore && t==tipo) return true;
  c.visita.emplace_back(valore,tipo);
  bool r=figli();
  c.visita.pop_back();
  return r;
}

// unione: basta un'alternativa. Nell'assegnazione un'alternativa any non conta (int|? accetta
// int e nil, non una str); per is any accetta tutto, nil compreso.
bool orType::contieneValore(const obj* v,verifica& c) const {
  for(const obj* a:altTypes)
	if ((c.regolaIs || a!=(const obj*)theNil) && staIn(a,v,c)) return true;
  return false;
}
bool orType::ammetteNil() const {
  for(const obj* a:altTypes){
	if (a==(const obj*)theNil) return true;
	const tipo* t=a->comeTipo();
	if (t==nullptr || t->ammetteNil()) return true;
  }
  return false;
}
bool orType::accettaSottotipo(const obj*) const {return false;}   // le unioni le tratta sottotipo()

// T!: niente nil, poi vale il tipo base
bool notType::contieneValore(const obj* v,verifica& c) const {
  return v!=(const obj*)theNil && staIn(ty,v,c);
}
bool notType::accettaSottotipo(const obj*) const {return false;}  // lo tratta sottotipo()

// with: prima il tipo base, poi il predicato; una sonda (nessun interprete) guarda solo il base
bool withType::contieneValore(const obj* v,verifica& c) const {
  if (!staIn(base,v,c)) return false;                      // base rifiutato: nessun predicato
  if (c.intp==nullptr) return true;
  return valuta(*c.intp,v);
}
bool withType::ammetteNil() const {
  const tipo* t=base->comeTipo();
  return base==(const obj*)theNil || t==nullptr || t->ammetteNil();
}
bool withType::accettaSottotipo(const obj*) const {return false;} // solo per identita', in sottotipo()

// array[E]: un array marcato si giudica dal suo tipo (array[E'] <= array[E]), uno aperto
// guardando ogni elemento
bool arrayType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  if (genereDi(v)!=genereTipo::ARRAY) return false;
  if (v->tipoDi()!=theArrayAperto) return sottotipo(v->tipoDi(),this);
  const arrayObj* a=static_cast<const arrayObj*>(v);        // solo un arrayObj ha un tipo di genere ARRAY
  return dentro(c,this,v,[&]{
	for(const obj* e:a->elementi()) if (!staIn(atype,e,c)) return false;
	return true;});
}
bool arrayType::accettaSottotipo(const obj* s) const {      // covariante
  return s->comeTipo()->genere()==genereTipo::ARRAY && sottotipo(static_cast<const arrayType*>(s)->atype,atype);
}

// dict[E]: come array[E], sui valori (le chiavi no)
bool dictType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  if (genereDi(v)!=genereTipo::DICT) return false;
  if (v->tipoDi()!=theDictAperto) return sottotipo(v->tipoDi(),this);
  const dictObj* d=static_cast<const dictObj*>(v);
  return dentro(c,this,v,[&]{
	for(const auto& [k,e]:d->elementi()) if (!staIn(dtype,e,c)) return false;
	return true;});
}
bool dictType::accettaSottotipo(const obj* s) const {
  return s->comeTipo()->genere()==genereTipo::DICT && sottotipo(static_cast<const dictType*>(s)->dtype,dtype);
}

// tuple[A,B,...]: una tupla (immutabile, senza marchio) con l'arita' giusta e ogni posizione nel suo tipo
bool generatorType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  return genereDi(v)==genereTipo::GENERATORE && accettaSottotipo(v->tipoDi());
}
bool generatorType::accettaSottotipo(const obj* s) const {
  return s->comeTipo()->genere()==genereTipo::GENERATORE && sottotipo(static_cast<const generatorType*>(s)->etype,etype);
}

bool channelType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  return genereDi(v)==genereTipo::CANALE && accettaSottotipo(v->tipoDi());
}
bool channelType::accettaSottotipo(const obj* s) const {
  return s->comeTipo()->genere()==genereTipo::CANALE && sottotipo(static_cast<const channelType*>(s)->etype,etype);
}

bool threadType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  return genereDi(v)==genereTipo::THREAD && accettaSottotipo(v->tipoDi());
}
bool threadType::accettaSottotipo(const obj* s) const {
  if (s->comeTipo()->genere()!=genereTipo::THREAD) return false;
  const obj* e=static_cast<const threadType*>(s)->etype;
  return etype==nullptr || (e!=nullptr && sottotipo(e,etype));
}

bool tupleType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  if (genereDi(v)!=genereTipo::TUPLA) return false;
  const tupleObj* u=static_cast<const tupleObj*>(v);
  if (u->elementi().size()!=types.size()) return false;
  return dentro(c,this,v,[&]{
	for(size_t i=0;i<types.size();i++) if (!staIn(types[i],u->elementi()[i],c)) return false;
	return true;});
}
bool tupleType::accettaSottotipo(const obj* s) const {     // covariante posizione per posizione
  if (s->comeTipo()->genere()!=genereTipo::TUPLA) return false;
  const tupleType* st=static_cast<const tupleType*>(s);
  if (st->types.size()!=types.size()) return false;
  for(size_t i=0;i<types.size();i++) if (!sottotipo(st->types[i],types[i])) return false;
  return true;
}

// proc e func: una funzione appartiene a un tipo funzione se la sua firma ne e' sottotipo
bool firmaType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  if (genereDi(v)==genereTipo::CLASSE) {                   // un'istanza vale la firma del suo Call (change done-e-call)
	const classObj* k=static_cast<const instanceObj*>(v)->classe();
	const obj* m=k->posCall>=0?k->slot(k->posCall):instanceObj::callInoltrato(k);
	return m!=nullptr && sottotipo(m->tipoDi(),this);
  }
  if (genereDi(v)!=genereTipo::FIRMA) return false;
  return sottotipo(v->tipoDi(),this);
}
// s (la funzione) <= this (il tipo): chi chiama tramite this passa i parametri di this
//  - una func va bene dove serve una proc (il risultato si ignora), non il contrario
//  - s ha almeno i parametri di this, quelli in piu' hanno un default
//  - parametri controvarianti (il tipo di this sta in quello di s), risultato covariante
//  - un nome dato da this vincola il nome del parametro di s nella stessa posizione
bool firmaType::accettaSottotipo(const obj* s) const {
  if (s->comeTipo()->genere()!=genereTipo::FIRMA) return false;
  const firmaType* f=static_cast<const firmaType*>(s);
  if (func && !f->func) return false;
  // i variadici di s non contano (stanno dopo i regolari): si confrontano solo i regolari
  size_t nf=f->parametri.size();
  while (nf>0 && f->parametri[nf-1].variadico!=0) nf--;
  if (nf<parametri.size()) return false;
  for(size_t i=parametri.size();i<nf;i++) if (!f->parametri[i].haDefault) return false;
  for(size_t i=0;i<parametri.size();i++){
	// per referenza solo con per referenza, e il tipo e' invariante (si legge e si scrive)
	if (parametri[i].perRif!=f->parametri[i].perRif) return false;
	if (parametri[i].perRif && !sottotipo(f->parametri[i].tipo,parametri[i].tipo)) return false;
	if (!sottotipo(parametri[i].tipo,f->parametri[i].tipo)) return false;
	if (parametri[i].nome>=0 && parametri[i].nome!=f->parametri[i].nome) return false;
  }
  return !func || sottotipo(f->risultato,risultato);
}

// classe: un'istanza di una classe che deriva da questa (vedi classObj::derivaDa)
bool classObj::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  if (genereDi(v)!=genereTipo::CLASSE) return iterabileNativo(this,v->tipoDi());
  return static_cast<const classObj*>(v->tipoDi())->derivaDa(this);
}
bool classObj::accettaSottotipo(const obj* s) const {
  genereTipo g=s->comeTipo()->genere();
  if (g==genereTipo::STATO) return static_cast<const statoType*>(s)->classe->derivaDa(this);  // change stati-classi
  if (g!=genereTipo::CLASSE) return iterabileNativo(this,s);
  return static_cast<const classObj*>(s)->derivaDa(this);
}

// enum: solo i suoi valori
bool enumType::contieneValore(const obj* v,verifica& c) const {
  if (v==(const obj*)theNil) return c.nilFoglia();
  return v->tipoDi()==this;
}
bool enumType::accettaSottotipo(const obj* s) const {return s==this;}

// --- il check delle assegnazioni, la promozione int -> float, l'operatore is ---

// il valore e' compatibile col tipo dichiarato (regole dell'assegnazione); i==nullptr e' una
// sonda: un with vale come il suo tipo base, il predicato non gira
bool tipoCompatibile(const obj* tipo,const obj* valore,interp* i){
  if (tipo==(const obj*)theNil || tipo==nullptr) return true;  // il percorso veloce: senza tipo
  verifica c;
  c.intp=i;
  return staIn(tipo,valore,c);
}

// Un int assegnato a un nome il cui tipo richiede un float diventa un float nuovo con lo stesso
// valore. Il tipo richiede un float se non accetta l'int cosi' com'e' ma accetterebbe un float:
// la domanda si fa con un float qualsiasi (theFloatSonda), cosi' valgono le regole di staIn senza
// duplicarle. Ogni altro valore torna invariato e lo giudica checkTipo.
// La parte lenta sta in una funzione a se': la verifica (con il suo vector) non deve appesantire
// il percorso veloce delle variabili senza tipo e int, che passa da qui a ogni assegnazione.
static obj* promuoviSeFloat(const obj* tipo,obj* valore) __attribute__((noinline));
static obj* promuoviSeFloat(const obj* tipo,obj* valore){
  verifica sonda;
  if (staIn(tipo,valore,sonda) || !staIn(tipo,theFloatSonda,sonda)) return valore;
  return new floatObj((double)static_cast<const intObj*>(valore)->value);
}
// --- la marcatura dei contenitori (typed-containers)

// le alternative di T del genere g (ARRAY o DICT), in ordine, attraverso unioni, not e with
static void candidatiContenitore(const obj* T,genereTipo g,vector<const obj*>& out){
  if (T==nullptr || T==(const obj*)theNil) return;
  const tipo* t=T->comeTipo();
  if (t==nullptr) return;
  if (t->genere()==g) out.push_back(T);
  else if (t->genere()==genereTipo::UNIONE) for(const obj* a:static_cast<const orType*>(T)->alts()) candidatiContenitore(a,g,out);
  else if (t->genere()==genereTipo::NOT) candidatiContenitore(static_cast<const notType*>(T)->inter(),g,out);
  else if (t->genere()==genereTipo::WITH) candidatiContenitore(static_cast<const withType*>(T)->tipoBase(),g,out);
}

// il tipo degli elementi di un arrayType/dictType
static const obj* elementoDi(const obj* C){
  return C->comeTipo()->genere()==genereTipo::ARRAY?static_cast<const arrayType*>(C)->elem():static_cast<const dictType*>(C)->elem();
}

static bool entraContenitore(const obj* C,const obj* v,verifica& c);

// l'elemento e entrerebbe nel tipo E dopo l'adattamento: un int promosso a float, un contenitore
// aperto marcato con un'alternativa di E; il resto come staIn
static bool entra(const obj* E,const obj* e,verifica& c){
  if (E==nullptr || E==(const obj*)theNil) return true;
  const obj* t=e->tipoDi();
  if (t==theIntType) {
	if (staIn(E,e,c)) return true;
	obj* p=promuoviSeFloat(E,const_cast<obj*>(e));
	if (p==e) return false;
	lockgc_ptr<obj> tieni{p};                               // un predicato puo' allocare
	return staIn(E,p,c);
  }
  if (t==theArrayAperto || t==theDictAperto) {
	vector<const obj*> cand;
	candidatiContenitore(E,t==theArrayAperto?genereTipo::ARRAY:genereTipo::DICT,cand);
	for(const obj* C:cand) if (entraContenitore(C,e,c)) return true;
	return false;
  }
  return staIn(E,e,c);
}

// tutti gli elementi del contenitore aperto v entrerebbero nel tipo degli elementi di C
static bool entraContenitore(const obj* C,const obj* v,verifica& c){
  const obj* E=elementoDi(C);
  return dentro(c,C,v,[&]{
	if (C->comeTipo()->genere()==genereTipo::ARRAY) {
	  for(const obj* e:static_cast<const arrayObj*>(v)->elementi()) if (!entra(E,e,c)) return false;
	} else {
	  for(const auto& [k,e]:static_cast<const dictObj*>(v)->elementi()) if (!entra(E,e,c)) return false;
	}
	return true;});
}

// marca v con il tipo C e adatta ogni elemento (promozione, marcatura dei contenitori annidati).
// Il marchio si mette prima: un contenitore che contiene se stesso non e' piu' aperto quando ci
// si ritorna sopra
static void marca(const obj* C,obj* v){
  const obj* E=elementoDi(C);
  if (C->comeTipo()->genere()==genereTipo::ARRAY) {
	arrayObj* a=static_cast<arrayObj*>(v);
	a->marca(const_cast<obj*>(C));
	if (E!=(const obj*)theNil) for(int i=0;i<a->len();i++) {obj* e=adattaTipo(E,a->sliceidx(i));a->storesliceidx(i,e);}
  } else {
	dictObj* d=static_cast<dictObj*>(v);
	d->marca(const_cast<obj*>(C));
	if (E!=(const obj*)theNil) for(auto& kv:d->valori()) kv.second=adattaTipo(E,kv.second);
  }
}

// un contenitore aperto assegnato a uno slot di tipo T: si marca con la prima alternativa
// contenitore di T in cui entrano tutti gli elementi; se non entra in nessuna, con --typecheck
// resta aperto (lo rifiuta il check dello slot, con il suo messaggio), senza si marca con la
// prima. Uno slot senza alternative di quel genere non lo marca.
static obj* marcaContenitore(const obj* T,obj* v) __attribute__((noinline));
static obj* marcaContenitore(const obj* T,obj* v){
  // congelato (change const-profondo): resta aperto, marcarlo ne cambierebbe tipo ed elementi
  if (v->tipoDi()==theArrayAperto ? static_cast<arrayObj*>(v)->congelato : static_cast<dictObj*>(v)->congelato) return v;
  vector<const obj*> cand;
  candidatiContenitore(T,v->tipoDi()==theArrayAperto?genereTipo::ARRAY:genereTipo::DICT,cand);
  if (cand.empty()) return v;
  verifica c;
  c.intp=tipocheckOpzione?interpCorrente:nullptr;
  for(const obj* C:cand) if (entraContenitore(C,v,c)) {marca(C,v);return v;}
  if (!tipocheckOpzione) marca(cand[0],v);
  return v;
}

// il valore scritto in un contenitore marcato con elementi di tipo E: adattato come in un nome
// e, con --typecheck, controllato; il messaggio nomina il tipo del contenitore
// (il check e il messaggio stanno fuori linea: dentro, la cornice per la stringa costava ~20
// istruzioni a ogni Append anche senza --typecheck)
static void controllaElemento(const obj* contenitore,const obj* E,obj* v) __attribute__((noinline));
static void controllaElemento(const obj* contenitore,const obj* E,obj* v){
  if (!tipoCompatibile(E,v,interpCorrente))
	throw domain_error(stampaTipo(contenitore)+": value "+v->print()+" is not compatible with type "+stampaTipo(E));
}
static inline obj* scriviElemento(const obj* contenitore,const obj* E,obj* v){
  if (E==(const obj*)theNil) return v;
  if (E!=(const obj*)theIntType) v=adattaTipo(E,v);      // int non adatta niente: si risparmia la chiamata
  if (tipocheckOpzione) controllaElemento(contenitore,E,v);
  return v;
}
obj* arrayObj::elemento(obj* v){
  return marchio==nullptr?v:scriviElemento(marchio,static_cast<const arrayType*>(marchio)->elem(),v);
}
obj* dictObj::elemento(obj* v){
  return marchio==nullptr?v:scriviElemento(marchio,static_cast<const dictType*>(marchio)->elem(),v);
}

// il costruttore tipizzato: il tipo chiamato e' sotto gli argomenti, che sono sempre gli
// elementi (per il dict chiave e valore alternati). Il contenitore nasce marcato e prende il
// posto del tipo sullo stack prima di riempirlo, cosi' il GC lo vede mentre elemento() adatta
// e controlla ogni valore come una scrittura (promozione sempre, check con --typecheck).
void arrayType::call(int cnt,interp& i){
  int base=i.sp-cnt;
  arrayObj* a=new arrayObj();
  a->marca(this);
  i.stack[base]=a;
  for(int k=base+1;k<=i.sp;k++) a->append(i.stack[k]);
  i.stack.resize(base+1);
  i.sp=base;
}
void dictType::call(int cnt,interp& i){
  if (cnt%2!=0) throw domain_error(print()+": key, value pairs required");
  int base=i.sp-cnt;
  dictObj* d=new dictObj();
  d->marca(this);
  i.stack[base]=d;
  for(int k=base+1;k<i.sp;k+=2) d->storekey(testoDi(i.stack[k]),d->elemento(i.stack[k+1]));
  i.stack.resize(base+1);
  i.sp=base;
}

// l'adattamento di un valore al tipo di uno slot, prima del check e anche senza --typecheck: un
// int in un tipo che richiede un float diventa float, un contenitore aperto si marca
obj* adattaTipo(const obj* tipo,obj* valore){
  if (tipo==(const obj*)theNil || tipo==nullptr || tipo==(const obj*)theIntType) return valore;
  const obj* t=valore->tipoDi();
  if (t==theIntType) return promuoviSeFloat(tipo,valore);
  if (t==theArrayAperto || t==theDictAperto) return marcaContenitore(tipo,valore);
  return valore;
}

// IS: in cima il tipo, sotto il valore; al loro posto resta il booleano. Le regole di is
// (verifica.regolaIs): nil appartiene solo ad any, i contenitori si guardano in profondita', un
// operando che non e' un tipo e' un errore, i predicati dei with girano sempre.
void pcodeIs::exec(interp& interpreter) const {
  const obj* tipo=interpreter.stack[interpreter.sp];
  const obj* valore=interpreter.stack[interpreter.sp-1];
  verifica c;
  c.regolaIs=true;
  c.intp=&interpreter;
  bool r=staIn(tipo,valore,c);
  interpreter.stack.pop_back();
  interpreter.sp--;
  interpreter.stack[interpreter.sp]=(r?theTrue:theFalse);
}
// --- riprendo i pcode

void pcodePlus::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->plus(obj2);
  interpreter.stack.pop_back();
  //cout << interpreter.sp << " " << interpreter.stack.size() << ">";
}

void pcodeMinus::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->minus(obj2);
  interpreter.stack.pop_back();
}

void pcodeUMinus::exec(interp& interpreter) const {
  interpreter.stack[interpreter.sp]=interpreter.stack[interpreter.sp]->uminus();
}

void pcodeMult::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->mult(obj2);
  interpreter.stack.pop_back();
}

// a / b del linguaggio (change divisione-float): fra due int il quoziente reale, con lo stesso errore di div per lo
// zero; negli altri casi e' div
static obj* divisione(const obj* a,const obj* b){
  if (a->tipoDi()!=theIntType || b->tipoDi()!=theIntType) return a->div(b);
  int64_t y=static_cast<const intObj*>(b)->value;
  if (y==0) throw domain_error("integer division by zero");
  return new floatObj((double)static_cast<const intObj*>(a)->value/(double)y);
}

void pcodeFDiv::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=divisione(obj1,obj2);
  interpreter.stack.pop_back();
}

void pcodeMod::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->mod(obj2);
  interpreter.stack.pop_back();
}

void pcodeIDiv::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->idiv(obj2);
  interpreter.stack.pop_back();
}

void pcodeEq::exec(interp& interpreter) const {
  // gli operandi restano sullo stack durante eq: Eq di un'istanza vi chiama un metodo (change
  // uguaglianza-istanze)
  const obj* obj2=interpreter.stack[interpreter.sp];
  const obj* obj1=interpreter.stack[interpreter.sp-1];
  // con un nil il confronto e' sempre definito, per ogni tipo (change uguaglianza-nil). Il nil a
  // sinistra lo risolve nilObj::eq (e il suo ne di default, not eq): qui basta il nil a destra
  obj* r=obj2==theNil?(obj1==obj2?theTrue.get():theFalse.get()):obj1->eq(obj2);
  interpreter.sp--;
  interpreter.stack.pop_back();
  interpreter.stack[interpreter.sp]=r;
}

void pcodeLt::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->lt(obj2);
  interpreter.stack.pop_back();
}

// a b c sullo stack: vale a op1 b e b op2 c. Tutti e due i confronti si calcolano (i tre termini
// sono gia' valutati): tipi, promozione ed errori sono quelli di < e <= scritti da soli
void pcodeCatena::exec(interp& interpreter) const {
  const obj* c=interpreter.stack[interpreter.sp];
  const obj* b=interpreter.stack[interpreter.sp-1];
  const obj* a=interpreter.stack[interpreter.sp-2];
  const obj* r1=primoMinore?a->lt(b):a->le(b);
  const obj* r2=secondoMinore?b->lt(c):b->le(c);
  interpreter.stack.pop_back();
  interpreter.stack.pop_back();
  interpreter.sp-=2;
  interpreter.stack[interpreter.sp]=(r1==theTrue && r2==theTrue)?theTrue:theFalse;
}

// assert: la condizione (e con n=2 il messaggio sopra di lei) si toglie dallo stack; vera prosegue,
// falsa e' un errore a runtime riportato con la riga dell'assert
// change contratti-ereditati: un pre o un post di una base, controllato intorno al metodo ridefinito nel frame ctx:
// vero ferma il ciclo all'istruzione fine; un post falso nomina il metodo che non lo mantiene
struct controlloPromessa {
  const contextObj* ctx;
  int fine;
  string (*chi)(const controlloPromessa&);
  const procObj *mio,*base;
  const classObj* su;                                      // il decoratore che inoltra, nullptr se il metodo e' il suo
};
static thread_local const controlloPromessa* thePromessa=nullptr;
void pcodeAssert::exec(interp& interpreter) const {
  const obj* msg=nullptr;
  if (value==2) {msg=interpreter.stack[interpreter.sp];interpreter.stack.pop_back();interpreter.sp--;}
  const obj* cond=interpreter.stack[interpreter.sp];
  interpreter.stack.pop_back();
  interpreter.sp--;
  bool ered=thePromessa!=nullptr && thePromessa->ctx==interpreter.context;
  if (cond==theTrue) {
	if (ered && interpreter.pc==thePromessa->fine) interpreter.stop=true;
	return;
  }
  const char* nome=code==P_PRE?"pre":code==P_POST?"post":code==P_ASSUME?"assume":code==P_INVARIANT?"invariant":"assert";
  if (cond!=theFalse) {
	if (code==P_INVARIANT) throw domain_error("invariant: the condition is not a bool: "+cond->print());
	throw domain_error(string(nome)+": the condition is not a bool");
  }
  if (ered && code==P_POST) {
	lockgc_ptr<obj> tieni{const_cast<obj*>(msg)};
	throw domain_error(thePromessa->chi(*thePromessa)+(msg!=nullptr?string(": ")+testoDi(msg):string()));
  }
  if (msg!=nullptr) {
	lockgc_ptr<obj> tieni{const_cast<obj*>(msg)};         // gia' tolto dallo stack: il suo Print puo' allocare
	throw domain_error(string(nome)+": "+testoDi(msg));
  }
  throw domain_error(string(nome)+" failed");
}

// esegue da in.pc fino a uno stop, come run(): una chiamata in piu' di run() cambierebbe l'inlining delle chiamate
__attribute__((noinline,cold)) static void corri(interp& in){
  try {in.ciclo();}
  catch (...) {thePosizioneErrore.registra(in.prg,in.pc);throw;}
}

// una chiamata di un metodo che deve mantenere i contratti pp delle basi (change contratti-ereditati). Per ognuno un
// frame del metodo della base, con i parametri passati da chi chiama: prima del corpo i salvataggi di old, lo stato e i
// pre, dopo i post. Se all'ingresso un pre della base e' falso (o non si puo' valutare) il metodo ridefinito accetta
// di piu' della base, che per quei valori non prometteva niente: i suoi post non si controllano
__attribute__((noinline)) void procObj::chiamaPromesse(int cnt,interp& in,bool nomi,instanceObj* inst,const vector<promessa>& pp){
  vector<promessaSu> l;
  for (const promessa& p:pp) l.push_back({&p,inst,false});
  chiamaPromesse(cnt,in,nomi,l);
}
__attribute__((noinline)) void procObj::chiamaPromesse(int cnt,interp& in,bool nomi,const vector<promessaSu>& pp){
  struct guardiaPromesse {                                 // i frame tornano alle pile nell'ordine inverso
	vector<procVars*> v;
	const controlloPromessa* prima=thePromessa;
	~guardiaPromesse(){thePromessa=prima;while (!v.empty()) {v.back()->rilascia();v.pop_back();}}
  };
  procVars* vars=mkVars();
  guardiaChiamata g{in,in.pc,in.prg,in.context,vars};
  if (forma) vars->prepara(forma.get());
  in.context=vars;
  in.prg=&prg;
  if (nomi) prm->initParmsPerNome(vars,in,cnt,name);
  else prm->initParms(vars,in,cnt);
  if (in.posto!=nullptr) frameSalvato(in,this);            // un lavoro del pool: i variadici
  guardiaPromesse f;
  vector<char> vale(pp.size(),1);
  auto chi=[](const controlloPromessa& c){return (c.su?c.su->getName()+"."+theStringIntern.get(c.mio->name):c.mio->getName())+" does not keep the post of "+c.base->getName();};
  for (size_t k=0;k<pp.size();k++) {
	const promessa& pr=*pp[k].p;
	const procObj* m=pr.m;
	instanceObj* inst=pp[k].inst;
	lockgc_ptr<procObj> b;
	if (!inst->classe()->inoltri.empty()) {                 // i nomi che l'istanza inoltra (change delega)
	  if (const_cast<procObj*>(m)->procType()==2) b=(procObj*)new methFuncObjNudo(inst,static_cast<const funcObj*>(m));
	  else b=(procObj*)new methObjNudo(inst,m);
	}
	else if (const_cast<procObj*>(m)->procType()==2) b=(procObj*)new methFuncObj(inst,static_cast<const funcObj*>(m));
	else b=(procObj*)new methObj(inst,m);
	procVars* v=b.get()->mkVars();
	f.v.push_back(v);
	v->prepara(m->forma.get());
	for (int j=0;j<m->prm->numParametri();j++) {
	  int q=vars->posizioneDi(m->prm->nomeSlot(j));
	  v->mettiSlot(j,m->prm->tipoSlot(j)?m->prm->tipoSlot(j):(obj*)theNil,q>=0?vars->slot(q):(obj*)theNil);
	}
	in.context=v;
	in.prg=&m->prg;
	int sp=in.sp;
	const classObj* su=pp[k].su?inst->classe():nullptr;
	controlloPromessa c{v,pr.testa-1,chi,this,m,su};
	try {
	  thePromessa=&c;
	  if (pr.conPre) {in.pc=m->pc;in.ciclo();}
	  else for (int i=m->pc;i<pr.testa;i++) {in.pc=i;m->prg.get(i).exec(in);}   // salvataggi e stato: nessun salto
	} catch (const filoFermato&) {throw;
	} catch (...) {
	  vale[k]=0;
	  thePosizioneErrore=posizioneErrore{};
	  in.stack.resize(sp+1);
	  in.sp=sp;
	}
	thePromessa=f.prima;
	in.context=vars;
	in.prg=&prg;
  }
  in.pc=pc;
  if (in.posto!=nullptr) testaSulPosto(in,this);
  corri(in);
  for (size_t k=0;k<pp.size();k++) {
	if (!vale[k]) continue;
	const procObj* m=pp[k].p->m;
	if (const_cast<procObj*>(m)->procType()==2) static_cast<funcVars*>(f.v[k])->risultatoGeneratore(vars->getResult());
	in.context=f.v[k];
	in.prg=&m->prg;
	for (auto& [da,a]:pp[k].p->post) {
	  controlloPromessa c{f.v[k],a,chi,this,m,pp[k].su?pp[k].inst->classe():nullptr};
	  thePromessa=&c;
	  in.pc=da;
	  corri(in);
	}
	thePromessa=f.prima;
  }
  in.stack.pop_back();
  in.stack.push_back(vars->getResult());
}

// --- eccezioni: vedi il p-code in tryApri (parser.c)

erroreObj* erroreDaEccezione(interp& in,std::exception_ptr e);

// Il corpo del try e i catch girano in un ciclo() annidato dentro un try C++: un errore, anche da
// chiamate a qualsiasi profondita', risale da solo fino al TRY che lo deve prendere, e run() e le
// chiamate non pagano niente. ENDTRY, ENDCATCH e FINALLY fermano il ciclo annidato; poi si
// riprende nel ciclo di fuori dall'istruzione dopo FINALLY, con in cima l'eccezione in sospeso
// (l'error) o nil, che ENDFINALLY rilancia.
void pcodeTry::exec(interp& in) const {
  int sp=in.sp;
  contextObj* ctx=in.context;
  pcodeProgram* prg=in.prg;
  int posFinally=prg->getLabelPos(lf);
  while ((*prg)[posFinally].getCode()!=P_FINALLY) posFinally++;   // dopo LABEL Lf (e i LINE)
  in.pc++;
  try {
	in.ciclo();                                       // il corpo, fino a ENDTRY
	in.stack.push_back(theNil);                       // nessuna eccezione in sospeso
	in.sp++;
  } catch (const filoFermato&) {throw;                 // il programma si ferma: nessuno lo prende
  } catch (...) {
	erroreObj* err=erroreDaEccezione(in,std::current_exception());
	in.stack.resize(sp+1);                            // lo stack torna com'era al TRY
	in.sp=sp;
	in.stack.push_back(err);
	in.sp++;
	in.context=ctx;
	in.prg=prg;
	in.pc=prg->getLabelPos(lc);
	struct guardiaCatch {                             // l'error del catch in corso, per raise nudo
	  interp& i;
	  guardiaCatch(interp& x,erroreObj* e):i{x}{i.erroriCatch.push_back(e);}
	  ~guardiaCatch(){i.erroriCatch.pop_back();}
	} gc{in,err};
	try {
	  in.ciclo();                                     // i catch, fino a ENDCATCH o a FINALLY (nessun catch adatto)
	} catch (const filoFermato&) {throw;
	} catch (...) {
	  erroreObj* err2=erroreDaEccezione(in,std::current_exception());
	  in.stack.resize(sp+1);                          // l'eccezione nel catch sostituisce quella presa
	  in.sp=sp;
	  in.stack.push_back(err2);
	  in.sp++;
	  in.context=ctx;
	  in.prg=prg;
	}
  }
  in.pc=posFinally;                                   // il ciclo di fuori prosegue dopo FINALLY
  in.stop=false;
}

// l'error di un'eccezione presa: quello portato da eccezioneCpl, o uno nuovo per un errore a
// runtime, con la posizione registrata da una run() interna o quella dell'istruzione fallita
erroreObj* erroreDaEccezione(interp& in,std::exception_ptr e){
  erroreObj* err=nullptr;
  try {
	std::rethrow_exception(e);
  } catch (const eccezioneCpl& x) {
	err=x.errore.get();
  } catch (...) {
	posizioneErrore p=thePosizioneErrore;
	if (!p.presa) {p.prg=in.prg;p.pc=in.pc;}
	string msg="unknown error";
	try {std::rethrow_exception(e);} catch (const std::exception& x) {msg=x.what();} catch (...) {}
	err=new erroreObj(nullptr,msg,p.prg!=nullptr?p.prg->nome:"",p.riga());
  }
  thePosizioneErrore=posizioneErrore{};                 // l'errore e' preso: la posizione non serve piu'
  return err;
}

// ENDTRY: fine normale del corpo; ENDCATCH: fine di un catch, l'error preso non e' in sospeso
void pcodeEndTry::exec(interp& in) const {
  if (code==P_ENDCATCH) in.stack[in.sp]=theNil;
  in.stop=true;
}

// raggiunto solo nei catch quando nessuno prende l'eccezione: l'error resta in sospeso
void pcodeFinally::exec(interp& in) const {
  in.stop=true;
}

void pcodeEndFinally::exec(interp& in) const {
  obj* v=in.stack[in.sp];
  in.stack.pop_back();
  in.sp--;
  if (v!=theNil) throw eccezioneCpl(static_cast<erroreObj*>(v));
}

// il tipo in cima si consuma; se il valore dell'eccezione ci sta (regole di is) il catch la
// prende e lega la variabile, altrimenti si salta al catch seguente. L'error resta sullo stack.
void pcodeCatch::exec(interp& in) const {
  obj* tipo=in.stack[in.sp];
  in.stack.pop_back();
  in.sp--;
  erroreObj* err=static_cast<erroreObj*>(in.stack[in.sp]);
  obj* v=err;
  if (tipo!=theErrorType) {
	v=err->valoreCatch();
	verifica c;
	c.regolaIs=true;
	c.intp=&in;
	if (!staIn(tipo,v,c)) {in.pc=in.prg->getLabelPos(pos);return;}
  }
  int p=in.context->posizioneDi(value);
  if (nascosto==0) {
	// variabile del blocco del catch (change scope-di-blocco): nome nascosto "e.<n>", dichiarato
	// solo da questo catch; rieseguito (in un ciclo) prende tipo e valore nuovi
	if (p>=0) in.context->ridichiara(p,tipo,v); else in.context->aggiungi(value,tipo,v);
	return;
  }
  // p-code vecchio: il nome nascosto catch.e accanto a e dice che lo slot e' di un catch
  if (p>=0) {
	// il catch rieseguito o un altro catch con lo stesso nome; un nome dichiarato da altro (var,
	// parametro, import...) non si tocca
	if (in.context->posizioneDi(nascosto)<0) erroreGiaDichiarato(value);
	in.context->ridichiara(p,tipo,v);
  } else {
	in.context->aggiungi(value,tipo,v);
	in.context->aggiungi(nascosto,theNil,theNil);
  }
}

// raise(v[, m]): l'error nasce qui (modulo e riga del raise); raise(e) con un error lo rilancia
// invariato; raise nudo rilancia l'error del catch piu' interno in corso
void pcodeRaise::exec(interp& in) const {
  if (value==0) {
	if (in.erroriCatch.empty()) throw domain_error("raise: no exception to re-raise");
	throw eccezioneCpl(in.erroriCatch.back());
  }
  obj* v=in.stack[in.sp-(value==2?1:0)];
  if (value==1 && v->tipoDi()==theErrorType) throw eccezioneCpl(static_cast<erroreObj*>(v));
  string msg=testoDi(value==2?in.stack[in.sp]:v);
  posizioneErrore p;
  p.prg=in.prg;
  p.pc=in.pc;
  erroreObj* err=new erroreObj(v,msg,in.prg->nome,p.riga());   // v e' ancora sullo stack: il GC lo vede
  throw eccezioneCpl(err);
}

// result letto nel corpo: il valore assegnato finora nel frame della func (nil se non ancora)
void pcodeLoadResult::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(interpreter.context->leggiRisultato());
}

void pcodeLe::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->le(obj2);
  interpreter.stack.pop_back();
}


void pcodeGe::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->ge(obj2);
  interpreter.stack.pop_back();
}

void pcodeGt::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp--];
  const obj* obj1=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=obj1->gt(obj2);
  interpreter.stack.pop_back();
}

void pcodeNe::exec(interp& interpreter) const {
  const obj* obj2=interpreter.stack[interpreter.sp];      // sullo stack durante ne (vedi pcodeEq)
  const obj* obj1=interpreter.stack[interpreter.sp-1];
  obj* r=obj2==theNil?(obj1!=obj2?theTrue.get():theFalse.get()):obj1->ne(obj2);
  interpreter.sp--;
  interpreter.stack.pop_back();
  interpreter.stack[interpreter.sp]=r;
}

void pcodePop::exec(interp& interpreter) const {
  interpreter.sp--;
  interpreter.stack.pop_back();
}

void pcodeNil::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theNil);
}

void pcodeTrue::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theTrue);
};

void pcodeFalse::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theFalse);
}

void pcodeIntConst::exec(interp& interpreter) const {
  interpreter.sp++;
  //interpreter.stack.push_back(new intObj(value));
  interpreter.stack.push_back(theValue);
}

void pcodeNamedParm::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theValue);
}

void pcodeStrConst::exec(interp& interpreter) const {
  interpreter.sp++;
  //interpreter.stack.push_back(new strObj(value));
  interpreter.stack.push_back(theValue);
}

void pcodeFloatConst::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theValue);
}

void pcodeDateConst::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theValue);
}

void pcodeTimeConst::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theValue);
}

void pcodeDateTimeConst::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theValue);
}

void pcodeImportId::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(new strObj(value));
}

void pcodeImportIdx::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(new strObj(value));
  if (interpreter.sp<1) throw domain_error("importidx without a previous component");
  const strObj* id=dynamic_cast<const strObj*>(interpreter.stack[interpreter.sp]);
  const strObj* previous=dynamic_cast<const strObj*>(interpreter.stack[interpreter.sp-1]);
  if (id==nullptr || previous==nullptr) throw domain_error("importidx with a non string component");
  interpreter.stack[interpreter.sp-1]=new strObj(previous->value+"."+id->value);
  interpreter.stack.pop_back();
  interpreter.sp--;
}

bool cartellaObj::daChiImporta() const {return interpCorrente!=nullptr && interpCorrente->prg!=nullptr && interpCorrente->prg->modulo==di;}
obj* cartellaObj::cerca(int intern) const {
  int p=posizioneDi(intern);
  if (p>=0) {
	if (localeSlot(p) && !daChiImporta()) erroreLocale(intern,di);
	return slot(p);
  }
  if (modulo==nullptr) return nullptr;
  p=modulo->posizioneDi(intern);
  if (p>=0 && modulo->localeSlot(p)) erroreLocale(intern,modulo);
  return p>=0?modulo->slot(p):nullptr;
}

// il simbolo di un import (change import-con-punti): dentro c il primo componente del nome vale il modulo, o la cartella
// con dentro il resto. Un nome gia' presente (anche lo stesso modulo importato due volte) e' "name already in context"
static void importaIn(contextObj* c,contextObj* chi,const string& scritto,moduleObj* m){
  size_t da=0;
  auto scontro=[&](moduleObj* mo,const string& n){
	int p=mo->posizioneDi(theStringIntern.add(n));
	if (p>=0 && !mo->localeSlot(p))
	  throw domain_error("import "+scritto+": module "+mo->getName()+" already has a name '"+n+"'");
  };
  for (;;) {
	size_t dot=scritto.find('.',da);
	string n=scritto.substr(da,dot==string::npos?dot:dot-da);
	int nome=theStringIntern.add(n), pos=c->posizioneDi(nome);
	cartellaObj* k=pos<0?nullptr:dynamic_cast<cartellaObj*>(c->slot(pos));
	if (k==nullptr && pos>=0 && dot!=string::npos && c->costanteSlot(pos) && c->tipoSlot(pos)==(obj*)theNil)
	  if (moduleObj* mo=dynamic_cast<moduleObj*>(c->slot(pos))) {      // import geo, poi import geo.base: geo si avvolge
		size_t dopo=scritto.find('.',dot+1);
		scontro(mo,scritto.substr(dot+1,dopo==string::npos?dopo:dopo-dot-1));
		k=new cartellaObj(mo->getName(),chi);
		k->modulo=mo;
		c->setSlot(pos,k);
	  }
	if (dot==string::npos) {
	  if (k!=nullptr && k->modulo==nullptr) {              // import geo.base, poi import geo
		for (int p=0;p<k->dimensione();p++) scontro(m,theStringIntern.get(k->nomeSlot(p)));
		k->modulo=m;
		if (m->interno()) c->marcaFlag(pos,layout::FLAG_LOCALE);
		return;
	  }
	  c->add(nome,theNil,m);
	  c->marcaCostanteNome(nome);                          // il simbolo di un import e' costante
	  // il simbolo di un modulo interno non esce da chi lo importa (change moduli-locali)
	  if (m->interno()) c->marcaFlag(c->posizioneDi(nome),layout::FLAG_LOCALE);
	  return;
	}
	if (k==nullptr) {
	  // il nome completo della cartella: quello del modulo senza i componenti che seguono
	  // (o quello scritto, se il modulo e' gia' caricato da un'altra radice con un altro nome)
	  string pieno=m->getName(), coda=scritto.substr(dot);
	  if (pieno.size()>coda.size() && pieno.compare(pieno.size()-coda.size(),string::npos,coda)==0) pieno.resize(pieno.size()-coda.size());
	  else pieno=scritto.substr(0,dot);
	  lockgc_ptr<cartellaObj> nuova{new cartellaObj(pieno,chi)};
	  c->add(nome,theNil,nuova.get());
	  c->marcaCostanteNome(nome);
	  k=nuova.get();
	} else if (k->modulo!=nullptr) {
	  size_t dopo=scritto.find('.',dot+1);
	  scontro(k->modulo,scritto.substr(dot+1,dopo==string::npos?dopo:dopo-dot-1));
	}
	c=k;
	da=dot+1;
  }
}

void pcodeImport::exec(interp& interpreter) const {
  // l'operando è il numero di nomi generati dalla lista import
  int n=value;
  if (n<0 || interpreter.sp<n-1) throw domain_error("import with too few names on the stack");
  for (int i=interpreter.sp-n+1;i<=interpreter.sp;i++) {
    if (dynamic_cast<const strObj*>(interpreter.stack[i])==nullptr)
      throw domain_error("import with a non string name");
  }
  for (int i=interpreter.sp-n+1;i<=interpreter.sp;i++) {
	string modname=interpreter.stack[i]->print();
    // carica il modulo, se non ancora presente 
    moduleObj* modctx=theSys.loadModule(modname,interpreter.prg->modulo);
    if (modctx==nullptr) throw domain_error("import failed: " + modname);
    importaIn(interpreter.context,interpreter.prg->modulo,modname,modctx);
  }
  for (int j=0;j<n;j++) {
    interpreter.stack.pop_back();
    interpreter.sp--;
  }
}

// from <modulo> import n1,...,nk: sullo stack il nome del modulo e i k nomi (l'operando e' k).
// Il modulo si carica come con import (cache, nativi, percorso relativo) ma il suo simbolo non
// si crea: ogni nome, nell'ordine della lista (quello delle posizioni del compilatore), si
// dichiara nel contesto corrente con il valore e il tipo dichiarato che ha nel modulo. E' una
// copia: le assegnazioni successive da una parte non si vedono dall'altra. Si prendono solo i
// nomi dichiarati nel modulo (posizioneDi non risale al superlevel: niente built-in).
void pcodeFrom::exec(interp& interpreter) const {
  int n=value;
  if (n<1 || interpreter.sp<n) throw domain_error("from with too few names on the stack");
  int base=interpreter.sp-n;
  for (int i=base;i<=interpreter.sp;i++) {
    if (dynamic_cast<const strObj*>(interpreter.stack[i])==nullptr)
      throw domain_error("from with a non string name");
  }
  string modname=interpreter.stack[base]->print();
  moduleObj* modctx=theSys.loadModule(modname,interpreter.prg->modulo);
  if (modctx==nullptr) throw domain_error("import failed: " + modname);
  for (int i=base+1;i<=interpreter.sp;i++) {
    string nome=interpreter.stack[i]->print();
    int intern=theStringIntern.add(nome);
    int pos=modctx->posizioneDi(intern);
    if (pos<0) throw domain_error("from "+modname+": name '"+nome+"' not found");
    if (modctx->localeSlot(pos)) erroreLocale(intern,modctx);
    interpreter.context->add(intern, modctx->tipoSlot(pos), modctx->slot(pos));
    if (modctx->costanteSlot(pos)) interpreter.context->marcaCostante(interpreter.context->posizioneDi(intern));  // la copia resta costante
  }
  for (int j=0;j<=n;j++) {
    interpreter.stack.pop_back();
    interpreter.sp--;
  }
}

void pcodeArray::exec(interp& interpreter) const {
  arrayObj* a=new arrayObj(value);
  int sp=interpreter.sp-value+1;
  for(int i=0;i<value;i++){
	a->storesliceidx(i,interpreter.stack[sp+i]);
  }
  if (value>0){
    for(int i=sp+1;i<=interpreter.sp;i++)
      interpreter.stack.pop_back();
    interpreter.stack[sp]=a;  
  } else {
	interpreter.stack.push_back(a); 
  }
  interpreter.sp=sp;
}

void pcodeTuple::exec(interp& interpreter) const {
  // la grammatica garantisce N>=1 (non esiste la costante tuple vuota)
  tupleObj* t=new tupleObj(value);
  int sp=interpreter.sp-value+1;
  for(int i=0;i<value;i++){
	t->setelem(i,interpreter.stack[sp+i]);
  }
  for(int i=sp+1;i<=interpreter.sp;i++)
    interpreter.stack.pop_back();
  interpreter.stack[sp]=t;
  interpreter.sp=sp;
}

void pcodeDict::exec(interp& interpreter) const {
  dictObj* d=new dictObj();
  lockgc_ptr<dictObj> tieni{d};                            // non e' ancora sullo stack, e una chiave puo' eseguire un Print
  int sp=interpreter.sp-value*2+1;
  for(int i=0;i<value;i++){
	string k=testoDi(interpreter.stack[sp+i*2]);
	d->storekey(k,interpreter.stack[sp+i*2+1]);
  }
  if (value>0){
    for(int i=sp+1;i<=interpreter.sp;i++)
      interpreter.stack.pop_back();
    interpreter.stack[sp]=d;
  } else {
    interpreter.stack.push_back(d);
  }
  interpreter.sp=sp;
}

void pcodeVar::exec(interp& interpreter) const {
  interpreter.context->add(value,interpreter.stack[interpreter.sp]);
}

void pcodeVarStore::exec(interp& interpreter) const {
  interpreter.context->add(value,interpreter.stack[interpreter.sp-1],interpreter.stack[interpreter.sp]);
  interpreter.sp--;
  interpreter.stack.pop_back();
}

// una var di un blocco: la prima volta come VAR/VAR_STORE; se il nome nascosto c'e' gia' (il giro
// successivo di un ciclo) tipo e valore nuovi, con promozione e check di tipo come VAR_STORE
static void dichiaraBlocco(interp& in,int nome,obj* tipo,obj* v,bool conValore){
  int p=in.context->posizioneDi(nome);
  if (p<0) {
	if (conValore) in.context->add(nome,tipo,v); else in.context->add(nome,tipo);
	return;
  }
  if (conValore) {
	v=adattaTipo(tipo,v);
	in.context->checkTipo(nome,tipo,v);
  } else v=theNil;
  in.context->ridichiara(p,tipo,v);
}

void pcodeBlockVar::exec(interp& interpreter) const {
  dichiaraBlocco(interpreter,value,interpreter.stack[interpreter.sp],nullptr,false);
}

void pcodeBlockVarStore::exec(interp& interpreter) const {
  dichiaraBlocco(interpreter,value,interpreter.stack[interpreter.sp-1],interpreter.stack[interpreter.sp],true);
  interpreter.sp--;
  interpreter.stack.pop_back();
}

// LOCAL (change nomi-locali): segna i nomi nel modulo o nella classe in costruzione
void pcodeLocal::exec(interp& interpreter) const {
  contextObj* ctx=interpreter.context;
  classObj* cl=dynamic_cast<classObj*>(ctx);
  if (!(cl!=nullptr ? cl->inCostruzione : dynamic_cast<moduleObj*>(ctx)!=nullptr))
	throw domain_error("local is allowed only at module level and in a class body");
  for (int n:nomi) {
	int p=ctx->posizioneDi(n);
	if (p<0) throw out_of_range(theStringIntern.get(n)+" name not found");
	ctx->marcaFlag(p,layout::FLAG_LOCALE);
  }
}

void pcodeConst::exec(interp& interpreter) const {
  int p=interpreter.context->posizioneDi(value);
  if (p<0) throw out_of_range(theStringIntern.get(value)+" name not found");
  interpreter.context->marcaCostante(p);
  if (profondo) interpreter.context->slot(p)->congela();  // il valore e cio' che contiene (change const-profondo)
}

// un tipo che esclude nil, e il valore nil: il nome non e' ancora stato assegnato (chi chiama ha gia' visto il nil)
static bool nilEscluso(const obj* t){
  if (t==nullptr || t==theNil) return false;
  const tipo* x=t->comeTipo();
  return x!=nullptr && !x->ammetteNil();
}
void lettoNil(contextObj* c,int intern){
  int p=c==nullptr?-1:c->posizioneDi(intern);
  if (p<0) return;
  const obj* t=c->tipoSlot(p);
  if (refObj* r=dynamic_cast<refObj*>(c->slot(p))) t=r->ctx->tipoSlot(r->pos);   // un parametro @: il tipo della variabile
  if (nilEscluso(t)) throw domain_error(nomeVisibile(intern)+": used before being assigned");
}
void lettoNilNome(contextObj* c,int intern){
  for (;c!=nullptr;c=c->getSuperlevel()) {
	if (c->posizioneDi(intern)>=0) {lettoNil(c,intern);return;}
	obj* o=c->istanzaThis();                             // in un metodo, dopo il frame, i nomi dell'istanza
	contextObj* i=o==nullptr?nullptr:o->contestoPosizionale();
	if (i!=nullptr && i->posizioneDi(intern)>=0) {lettoNil(i,intern);return;}
  }
}

void pcodeLoad::exec(interp& interpreter) const {
  // prima la lettura: un nome nudo puo' eseguire codice (uno stato, un get_x), che trova sp in cima alla pila
  interpreter.stack.push_back(interpreter.context->load(value));
  interpreter.sp++;
}

// cache in linea (purelexical.cpl 13.3): la riga ricorda la posizione dove ha trovato il nome.
// Se il contenitore ha quel nome, dichiarato, in quella posizione, lo slot e' proprio quello
// che load/store per nome troverebbero (i nomi sono unici per livello): il risultato e'
// sempre quello dell'accesso per nome, una posizione sbagliata costa solo la ricerca.
// Dopo un accesso per nome si aggiorna la posizione, senza cercare di nuovo se quella
// ricordata ha gia' il nome (istanza nuova con il campo appena materializzato).
// LOADX/STOREX senza la cache su un contesto posizionale (moduli, istanze): un nome local del
// layout, anche non ancora materializzato, non si raggiunge con il punto (change nomi-locali)
static inline void controllaLocale(contextObj* c,int nome){
  int pos=c->posizioneNelLayout(nome);
  if (pos>=0 && c->localeSlot(pos)) erroreLocale(nome,c);
}

// STOREX sull'hit della cache con un flag acceso: un local o una costante (errore), o un attributo
// protetto da uno stato (change stati-classi: si controlla lo stato e si torna a scrivere)
__attribute__((noinline,cold)) static void flagStoreX(contextObj* c,int pos,int nome){
  if (c->localeSlot(pos)) erroreLocale(nome,c);
  if (c->costanteSlot(pos)) erroreCostanteIn(c,nome);
  if (!(c->flagSlot(pos)&layout::FLAG_GUARDATO)) return;
  instanceObj* i=static_cast<instanceObj*>(c);           // solo un'istanza ha attributi protetti
  i->classe()->controllaGuardia(nome,i);
}

void erroreLocale(int intern,const contextObj* c){
  throw domain_error(nomeVisibile(intern)+" is local to "+c->descriviLocale());
}

// la cache sta nel pcode, che i thread eseguono insieme (change thread-insieme): si legge una volta sola, e da li' in poi
// si usa quello che si e' letto
static inline void aggiornaCache(contextObj* c,int nome,int& cachePos){
  const int p=__atomic_load_n(&cachePos,__ATOMIC_RELAXED);
  if (p>=0 && p<c->dimensione() && c->nomeSlot(p)==nome) return;
  __atomic_store_n(&cachePos,c->posizioneDi(nome),__ATOMIC_RELAXED);   // -1 se trovato risalendo (un builtin tramite un modulo)
}

void pcodeLoadX::exec(interp& interpreter) const {
  // il contenitore in cima allo stack viene sostituito dal valore del nome richiesto
  obj* o=interpreter.stack[interpreter.sp];
  contextObj* c=o->contestoPosizionale();
  const int pos=__atomic_load_n(&cachePos,__ATOMIC_RELAXED);
  if (c!=nullptr && c->slotDichiarato(pos,value)) {
	if (c->localeSlotHit(pos)) erroreLocale(value,c);     // stessa riga, contesti diversi
	interpreter.stack[interpreter.sp]=c->slot(pos);
	return;
  }
  if (c!=nullptr) controllaLocale(c,value);
  else if (theSecondario) localeDiModulo(o,value);
  interpreter.stack[interpreter.sp]=o->load(value);
  if (c!=nullptr) aggiornaCache(c,value,cachePos);
}

// v non dichiara un suo Print, quindi v.Print e' il metodo comune: vince il nome di un modulo, di una
// classe, di un enum, di un'istanza (anche l'accessore get_Print)
static bool printComune(obj* o,int iPrint){
  if (o==(obj*)theNil || dynamic_cast<inheritedObj*>(o)!=nullptr) return false;
  if (instanceObj* i=dynamic_cast<instanceObj*>(o))
	return i->posizioneNelLayout(iPrint)<0 && i->classe()->accessori.count(iPrint)==0;
  if (cartellaObj* c=dynamic_cast<cartellaObj*>(o)) return c->cerca(iPrint)==nullptr;
  if (contextObj* c=dynamic_cast<contextObj*>(o)) return c->posizioneNelLayout(iPrint)<0;
  if (enumType* e=dynamic_cast<enumType*>(o)) return !e->haValore(iPrint);
  return true;
}
// change write-a-capo: Write di File, MemFile e Socket com'era fino al p-code 0.0.3. END_BUILTIN la metterebbe fra i metodi
// del tipo: va in una tabella a parte, che si guarda solo da pcodeLoadXWrite003
#define METODO_003(_t_,_fn_) } }; \
  int add_##_fn_=registraBuiltin(#_t_ "@0.0.3",true,#_fn_,[]()->obj*{return new builtin_##_fn_();}); }
namespace vecchio_File {
static const char* const bi_modulo="File";
static const bool bi_metodi=true;
static const bool bi_puro=false;
static fileObj* bi_self(obj* o){return BI_SELF_File(o);}
BUILTIN_PROC(Write, (P_NOTSTR(text)))
  perScrivere(self,"Write")->scrivi(text);
METODO_003(File,Write)
namespace vecchio_Socket {
static const char* const bi_modulo="Socket";
static const bool bi_metodi=true;
static const bool bi_puro=false;
static socketObj* bi_self(obj* o){return BI_SELF_Socket(o);}
BUILTIN_FUNC(bool, Write, (P_NOTSTR(text)))
  RETURN_BOOL(socketIn(self,rete::CONNESSA,"Write").scrivi(text));
METODO_003(Socket,Write)
void pcodeLoadXWrite003::exec(interp& interpreter) const {
  const obj* o=interpreter.stack[interpreter.sp];
  const char* vecchi=dynamic_cast<const fileObj*>(o)?"File@0.0.3":dynamic_cast<const socketObj*>(o)?"Socket@0.0.3":nullptr;
  pcodeLoadX::exec(interpreter);                           // per gli altri, il Write di una classe del programma o di un Pipe
  if (vecchi==nullptr) return;
  static const int nome=theStringIntern.add("Write");
  static_cast<metodoLegato*>(interpreter.stack[interpreter.sp])->cambia(cercaMetodo(metodiNativi()[vecchi],nome));
}

__attribute__((noinline)) void pcodeLoadXPrint::exec(interp& interpreter) const {
  obj* o=interpreter.stack[interpreter.sp];
  if (!printComune(o,value)) {pcodeLoadX::exec(interpreter);return;}
  static tabellaMetodi& t=metodiNativi()["value"];
  interpreter.stack[interpreter.sp]=new metodoLegato(o,cercaMetodo(t,value));
}

void pcodeSlice::exec(interp& interpreter) const {
  // contenitore e indice restano sullo stack durante slice(): un'istanza ci chiama Slice (vedi
  // instanceObj::slice), che ha bisogno di uno stack coerente
  const obj* idx=interpreter.stack[interpreter.sp];
  obj* cnt=interpreter.stack[interpreter.sp-1];
  obj* r=cnt->slice(idx);
  interpreter.stack.pop_back();
  interpreter.sp--;
  interpreter.stack[interpreter.sp]=r;
}

void pcodeStoreSlice::exec(interp& interpreter) const {
  // layout: [..., contenitore(sp-2), indice(sp-1), valore(sp)]
  obj* val=interpreter.stack[interpreter.sp];
  obj* idx=interpreter.stack[interpreter.sp-1];
  obj* cnt=interpreter.stack[interpreter.sp-2];
  cnt->storeslice(idx,val);
  interpreter.stack[interpreter.sp-2]=val;
  interpreter.stack.pop_back();
  interpreter.stack.pop_back();
  interpreter.sp-=2;
}

void pcodeStore::exec(interp& interpreter) const {
  interpreter.context->store(value,interpreter.stack[interpreter.sp]);
}

void pcodeStoreInit::exec(interp& interpreter) const {
  obj* i=interpreter.context->istanzaThis();
  if (i==nullptr) throw domain_error("STORE_INIT: not inside a method");
  static_cast<instanceObj*>(i)->inizializzaCostante(value,interpreter.stack[interpreter.sp]);
  if (profondo) interpreter.stack[interpreter.sp]->congela();
}

// lo slot pos del contesto e' proprio il nome cercato? allora LOAD/STORE per nome
// troverebbero lo stesso slot (i nomi sono unici per livello e ogni contesto cerca
// prima al proprio livello): leggerlo per posizione da' lo stesso risultato
static inline bool slotDelNome(const contextObj* c,int pos,int intern){
  return c->slotDichiarato(pos,intern);
}

void pcodeLoadLocal::exec(interp& interpreter) const {
  contextObj* c=interpreter.context;
  interpreter.stack.push_back(slotDelNome(c,pos,value)?c->slot(pos):c->load(value));
  interpreter.sp++;
}

void pcodeLoadModule::exec(interp& interpreter) const {
  contextObj* c=interpreter.context;
  contextObj* m=c->moduloPerPosizione(pos,value,idVerificato);
  interpreter.stack.push_back(m!=nullptr?m->slot(pos):c->load(value));
  interpreter.sp++;
}

void pcodeStoreModule::exec(interp& interpreter) const {
  contextObj* c=interpreter.context;
  contextObj* m=c->moduloPerPosizione(pos,value,idVerificato);
  if (m!=nullptr) m->storeSlot(pos,interpreter.stack[interpreter.sp]);   // adattamento e check come STORE
  else c->store(value,interpreter.stack[interpreter.sp]);
}

void pcodeStoreLocal::exec(interp& interpreter) const {
  contextObj* c=interpreter.context;
  if (slotDelNome(c,pos,value)) c->storeSlot(pos,interpreter.stack[interpreter.sp]);  // adattamento e check di tipo come STORE
  else c->store(value,interpreter.stack[interpreter.sp]);
}

void pcodeStoreX::exec(interp& interpreter) const {
  // layout: [..., contenitore(sp-1), valore(sp)]; il valore resta in cima come STORE
  obj* val=interpreter.stack[interpreter.sp];
  obj* cnt=interpreter.stack[interpreter.sp-1];
  contextObj* c=cnt->contestoPosizionale();
  const int pos=__atomic_load_n(&cachePos,__ATOMIC_RELAXED);
  if (c!=nullptr && c->slotDichiarato(pos,value)) {        // stesse regole di store: adattamento e check
	char f=c->flagSlot(pos);
	if (f) flagStoreX(c,pos,value);                      // stessa riga, contesti diversi: i bit sono del contesto
	if (f&layout::FLAG_OSSERVATO) scriviOsservato(c,pos,val);
	else c->storeSlot(pos,val);
	if (f&layout::FLAG_INVARIANTE) static_cast<instanceObj*>(c)->dopoScritturaInvariante(value);
  }
  else {
	if (c!=nullptr) controllaLocale(c,value);
	else if (theSecondario) localeDiModulo(cnt,value);
	cnt->store(value,val);
	if (c!=nullptr) aggiornaCache(c,value,cachePos);
  }
  interpreter.stack[interpreter.sp-1]=val;
  interpreter.stack.pop_back();
  interpreter.sp--;
}

void pcodeCheck::exec(interp& interpreter) const {if (fine>=0) interpreter.pc=fine;}

void pcodeGoto::exec(interp& interpreter) const {
  //cout << "GoTo " << value << " at " << interpreter->prg->getLabelPos(value) << endl;
  int p=interpreter.prg->getLabelPos(value);
  interpreter.pc=p;
}

void pcodeCall::exec(interp& interpreter) const {
  //cout << "call stack:" << interpreter.sp << " " << interpreter.stack.size() << endl;
  interpreter.stack[interpreter.sp-value]->call(value,interpreter);
}

// change funzioni-pure: la chiamata in un contesto puro di un valore non puro
[[noreturn]] static __attribute__((noinline,cold)) void erroreNonPuro(const obj* o){
  throw domain_error(o->nomeChiamata()+" is not pure");
}
void pcodeCallPura::exec(interp& interpreter) const {
  if (!interpreter.stack[interpreter.sp-n]->chiamataPura()) erroreNonPuro(interpreter.stack[interpreter.sp-n]);
  interna->exec(interpreter);
}

void pcodeCallNamed::exec(interp& interpreter) const {
  interpreter.stack[interpreter.sp-n]->callPerNome(n,interpreter);
}

void pcodeRibalta::exec(interp& interpreter) const {
  interpreter.stack[interpreter.sp]=new ribaltaObj(interpreter.stack[interpreter.sp]);
}

// CALL con almeno un x!: gli argomenti si ricopiano in fondo alla pila espandendo i marcatori
// (array/tupla -> elementi, dict -> NAMEDPARM chiave + valore), gli originali restano sotto
// finche' si allocano i marcatori dei nomi (il GC li vede), poi il blocco espanso prende il loro
// posto. Se non restano nomi ne' referenze la chiamata e' posizionale: call, non callPerNome
static int espandi(interp& in,const int n,bool& perNome);
void pcodeCallRibalta::exec(interp& in) const {
  bool perNome=false;
  const int m=espandi(in,n,perNome);
  obj* f=in.stack[in.sp-m];
  if (perNome) f->callPerNome(m,in);
  else f->call(m,in);
}
// gli argomenti in cima alla pila con x! al posto di x! : quanti sono, e se qualcuno ha un nome
__attribute__((noinline)) static int espandi(interp& in,const int n,bool& perNome){
  const int base=in.sp-n;                                  // il chiamato
  auto metti=[&in](obj* o){in.stack.push_back(o);in.sp++;};
  for(int i=1;i<=n;i++){
	obj* o=in.stack[base+i];
	ribaltaObj* r=dynamic_cast<ribaltaObj*>(o);
	if (r==nullptr) {
	  if (dynamic_cast<nomeParmObj*>(o)!=nullptr || dynamic_cast<refObj*>(o)!=nullptr) perNome=true;
	  metti(o);
	  continue;
	}
	obj* v=r->valore;
	intero(v->ceduta());
	const tipo* t=v->tipoDi()!=nullptr?v->tipoDi()->comeTipo():nullptr;
	genereTipo g=t!=nullptr?t->genere():genereTipo::BASE;
	if (g==genereTipo::ARRAY) {
	  for(obj* e:static_cast<arrayObj*>(v)->elementi()) metti(e);
	} else if (g==genereTipo::TUPLA) {
	  for(obj* e:static_cast<tupleObj*>(v)->elementi()) metti(e);
	} else if (g==genereTipo::DICT) {
	  for(auto& [k,e]:static_cast<dictObj*>(v)->valori()){
		metti(new nomeParmObj(theStringIntern.add(k)));
		metti(e);
		perNome=true;
	  }
	} else throw domain_error("spread: "+v->print()+" is not an array, a tuple or a dict");
  }
  const int m=in.sp-(base+n);                              // gli argomenti espansi
  for(int j=1;j<=m;j++) in.stack[base+j]=in.stack[base+n+j];
  in.stack.resize(base+1+m);
  in.sp=base+m;
  return m;
}

void pcodeParm::exec(interp& interpreter) const {
  // aggiunge un parametro alla lista dei parametri che si sta formando
  //cout << "param value:" << value << " type:" << interpreter.stack[interpreter.sp]->print() << endl;
  interpreter.context->add(value,interpreter.stack[interpreter.sp]);
  interpreter.sp--;
  interpreter.stack.pop_back();
}

// per referenza (T@ x): registrato come PARM, il procParm ne ricorda la posizione
void pcodeParmRef::exec(interp& interpreter) const {
  procParm* pp=static_cast<procParm*>(interpreter.context);
  pp->add(value,interpreter.stack[interpreter.sp]);
  pp->segnaRif(pp->numParametri()-1);
  interpreter.sp--;
  interpreter.stack.pop_back();
}

// per referenza con default (T@ x := espr): come PARM_DEFAULT, e la posizione per referenza
void pcodeParmRefDefault::exec(interp& interpreter) const {
  procParm* pp=static_cast<procParm*>(interpreter.context);
  pcodeParmDefault::exec(interpreter);
  pp->segnaRif(pp->numParametri()-1);
}

// @nome, argomento di una chiamata: la variabile che una lettura di nome troverebbe qui (frame,
// campo dell'istanza in un metodo, livelli superiori). Una referenza gia' nello slot (il nome e'
// un parametro per referenza) si ripassa com'e'
void pcodeLoadRef::exec(interp& interpreter) const {
  string n=theStringIntern.get(value);
  for(contextObj* c=interpreter.context;c!=nullptr;c=c->getSuperlevel()){
	int p=c->posizioneDi(value);
	if (p<0) {
	  obj* t=c->istanzaThis();                         // in un metodo, dopo i locali, i campi dell'istanza
	  if (t==nullptr) continue;
	  instanceObj* in=static_cast<instanceObj*>(t);
	  obj* o=in->loadDirect(value);                    // materializza il campo
	  if (o==nullptr) continue;
	  if (o->procType()!=0 || dynamic_cast<methObj*>(o)!=nullptr || dynamic_cast<methFuncObj*>(o)!=nullptr)
		throw domain_error("@"+n+": not a variable");
	  c=in;
	  p=in->posizioneDi(value);
	}
	if (moduleObj* m=dynamic_cast<moduleObj*>(c)) {if (theGuardaModuli) m->controllaFilo(p);}
	if (c->contestoPosizionale()==nullptr && !(theSecondario && dynamic_cast<moduleObj*>(c)!=nullptr && dynamic_cast<nativeModuleObj*>(c)==nullptr))
	  throw domain_error("@"+n+": not a variable");
	if (c->costanteSlot(p)) throw domain_error("@"+nomeVisibile(value)+": a constant cannot be passed by reference");
	if (c->flagSlot(p)&layout::FLAG_OSSERVATO) throw domain_error("@"+nomeVisibile(value)+": an observed variable cannot be passed by reference");
	obj* v=c->slot(p);
	obj* r=dynamic_cast<refObj*>(v)!=nullptr?v:new refObj(c,p);
	interpreter.sp++;
	interpreter.stack.push_back(r);
	return;
  }
  throw out_of_range(n+" name not found");
}

// lettura e scrittura di un parametro per referenza: lo slot (come LOAD_LOCAL) tiene la referenza,
// si legge/scrive la variabile a cui punta, con le regole della variabile (storeSlot). Se lo slot
// non contiene una referenza (p-code a mano) si comportano come LOAD_LOCAL/STORE_LOCAL
void pcodeLoadRefLocal::exec(interp& interpreter) const {
  contextObj* c=interpreter.context;
  obj* v=slotDelNome(c,pos,value)?c->slot(pos):c->load(value);
  if (refObj* r=dynamic_cast<refObj*>(v)) v=r->ctx->slot(r->pos);
  interpreter.sp++;
  interpreter.stack.push_back(v);
}

void pcodeStoreRefLocal::exec(interp& interpreter) const {
  contextObj* c=interpreter.context;
  obj* val=interpreter.stack[interpreter.sp];
  obj* v=slotDelNome(c,pos,value)?c->slot(pos):c->load(value);
  refObj* r=dynamic_cast<refObj*>(v);
  if (r==nullptr) {c->store(value,val);return;}        // p-code a mano: come STORE per nome
  scriviRif(r,val);
}

void pcodeParmDefault::exec(interp& interpreter) const {
  // registra il parametro come fa pcodeParm: consuma il tipo dalla cima dello stack
  interpreter.context->add(value,interpreter.stack[interpreter.sp]);
  interpreter.sp--;
  interpreter.stack.pop_back();
  // cerca avanti il primo ENDPARM_DEFAULT: non può esserci annidamento perché
  // l'elemento è un'espressione e le espressioni non dichiarano proc/func
  int e=interpreter.pc+1;
  while(e<interpreter.prg->size() && (*interpreter.prg)[e].getCode()!=P_ENDPARM_DEFAULT) e++;
  if (e==interpreter.prg->size()) throw domain_error("PARM_DEFAULT without ENDPARM_DEFAULT ...");
  // PARM_DEFAULT viene eseguito solo in fase di definizione, dove il contesto è il procParm
  static_cast<procParm*>(interpreter.context)->setDefaultExp(value,interpreter.pc+1,e);
  // salta l'espressione: pc sulla posizione di ENDPARM_DEFAULT, il pc++ del loop
  // di run() atterra subito dopo e l'espressione non viene valutata alla definizione
  interpreter.pc=e;
}

// i parametri variadici: come PARM, ma lo slot ha il tipo del contenitore (array[T] per 'T a ...',
// dict[T] per 'T d*'), costruito qui una volta, e il procParm ne ricorda la posizione. L'ordine lo
// controlla il compilatore; qui si rifiuta il p-code scritto a mano che non lo rispetta
static void dichiaraVariadico(interp& interpreter,int nome,bool posizionale){
  procParm* pp=static_cast<procParm*>(interpreter.context);
  if (pp->posVD>=0 || (posizionale && pp->posVA>=0))
	throw domain_error(string(posizionale?"PARM_VA":"PARM_VD")+": misplaced variadic parameter: "+theStringIntern.get(nome));
  obj* t=interpreter.stack[interpreter.sp];
  obj* c=posizionale?static_cast<obj*>(new arrayType(t)):static_cast<obj*>(new dictType(t));
  pp->add(nome,c);                       // t e' ancora sullo stack mentre si alloca il contenitore
  (posizionale?pp->posVA:pp->posVD)=pp->numParametri()-1;
  interpreter.sp--;
  interpreter.stack.pop_back();
}
void pcodeParmVA::exec(interp& interpreter) const {dichiaraVariadico(interpreter,value,true);}
void pcodeParmVD::exec(interp& interpreter) const {dichiaraVariadico(interpreter,value,false);}

void pcodeEndParm::exec(interp& interpreter) const {
  interpreter.stop=true;
}

void pcodeEndParmDefault::exec(interp& interpreter) const {
  // marcatore di fine espressione: non tocca lo stack, il valore in cima
  // resta quello che l'interprete assegna al parametro
  interpreter.stop=true;
}

void pcodeEndProc::exec(interp& interpreter) const {
  interpreter.stop=true;
}

void pcodeEndFunc::exec(interp& interpreter) const {
  if (tipocheckOpzione) interpreter.context->controllaFineFunc();
  interpreter.stop=true;
}

void pcodeIfFalse::exec(interp& interpreter) const {
  const obj* v=interpreter.stack[interpreter.sp];
  if (v!=theTrue && v!= theFalse) condizioneNonBool(v);
  interpreter.sp--;
  interpreter.stack.pop_back();
  if (v==theFalse) interpreter.pc=interpreter.prg->getLabelPos(value);
}

// switch: in cima la costante del case, sotto il selettore che resta sullo stack.
// Tipi diversi (o selettore nil) non corrispondono e non danno errore.
void pcodeCase::exec(interp& interpreter) const {
  const obj* c=interpreter.stack[interpreter.sp];
  interpreter.sp--;
  interpreter.stack.pop_back();
  const obj* sel=interpreter.stack[interpreter.sp];
  if (typeid(*sel)==typeid(*c) && sel->eq(c)==theTrue)
    interpreter.pc=interpreter.prg->getLabelPos(value);
}

// switch type: le regole di is (staIn con regolaIs, i predicati with girano), ma un case che non e'
// un tipo ha il suo messaggio; any (theNil, anche come alias) e' un tipo
// change istruzione-state: 1 v e' nello stato, 0 no, -1 v e' nil. chi: "state" o "switch state"; testo: v nel sorgente
static int statoOggetto(obj* v,int stato,const char* chi,const string& testo,string& nome){
  if (v==(obj*)theNil) return -1;
  if (instanceObj* i=dynamic_cast<instanceObj*>(v)) {
	classObj* c=i->classe();
	int pos=c->posizioneDi(stato);
	auto it=c->inoltri.find(stato);
	if (pos<0 && it!=c->inoltri.end() && it->second.genere=='s') {   // lo stato del delegato (change delega)
	  nome=it->second.membro->print();
	  return i->load(stato)==(obj*)theTrue;
	}
	if (pos<0 || !c->slot(pos)->statoDiClasse()) throw domain_error(string(chi)+": class "+c->getName()+" has no state "+theStringIntern.get(stato));
	nome=c->slot(pos)->print();
	return i->leggiStato(c->slot(pos))==(obj*)theTrue;
  }
  if (fileObj* f=dynamic_cast<fileObj*>(v)) {
	string t=f->memoria?"file.MemFile":"file.File";
	int k=statoFileDaNome(stato);
	if (k<0) throw domain_error(string(chi)+": class "+t+" has no state "+theStringIntern.get(stato));
	nome=t+"."+nomiStatiFile[k];
	return f->inStato(k);
  }
  if (socketObj* s=dynamic_cast<socketObj*>(v)) {
	int k=statoSocketDaNome(stato);
	if (k<0) throw domain_error(string(chi)+": class socket.Socket has no state "+theStringIntern.get(stato));
	nome=string("socket.Socket.")+nomiStatiSocket[k];
	return s->inStato(k);
  }
  if (zipObj* z=dynamic_cast<zipObj*>(v)) {
	int k=statoFileDaNome(stato);
	if (k<0) throw domain_error(string(chi)+": class zip.Zip has no state "+theStringIntern.get(stato));
	nome=string("zip.Zip.")+nomiStatiFile[k];
	return z->inStato(k);
  }
  if (pipeObj* p=dynamic_cast<pipeObj*>(v)) {
	int k=statoFileDaNome(stato);
	if (k<0) throw domain_error(string(chi)+": class file.Pipe has no state "+theStringIntern.get(stato));
	nome=string("file.Pipe.")+nomiStatiFile[k];
	return p->inStato(k);
  }
  throw domain_error(string(chi)+": "+testo+" has no states: "+v->print());
}
pcodeState::pcodeState(const string& s):op{s}{
  code=P_STATE;
  size_t b=s.find(' ');
  string n=s.substr(0,b);
  conMessaggio=!n.empty() && n.back()==':';
  if (conMessaggio) n.pop_back();
  stato=s[0]=='-'?-1:theStringIntern.add(n);
  testo=b==string::npos || b+1>=s.size()?"the value":s.substr(b+1);
}
void pcodeState::exec(interp& interpreter) const {
  if (stato>=0) {                                          // l'oggetto resta sulla pila mentre si valuta lo stato
	string nome;
	int r=statoOggetto(interpreter.stack[interpreter.sp-(conMessaggio?1:0)],stato,"state",testo,nome);
	if (r<=0 && conMessaggio) throw domain_error("state: "+testoDi(interpreter.stack[interpreter.sp]));
	if (r<0) throw domain_error("state: "+testo+" is nil");
	if (r==0) throw domain_error("state: "+testo+" is not in state "+nome);
  }
  if (conMessaggio) {interpreter.stack.pop_back();interpreter.sp--;}
  interpreter.stack.pop_back();
  interpreter.sp--;
}
pcodeCaseState::pcodeCaseState(const string& s):ipcode(atoi(s.c_str())),op{s}{
  code=P_CASE_STATE;
  stato=theStringIntern.add(s.substr(s.find(' ')+1));
}
void pcodeCaseState::exec(interp& interpreter) const {
  string nome;
  if (statoOggetto(interpreter.stack[interpreter.sp],stato,"switch state","the value",nome)==1) interpreter.pc=interpreter.prg->getLabelPos(value);
}

void pcodeCaseType::exec(interp& interpreter) const {
  const obj* t=interpreter.stack[interpreter.sp];
  const obj* sel=interpreter.stack[interpreter.sp-1];
  if (t!=(const obj*)theNil && t->comeTipo()==nullptr) {
    erroreSeTemplate(t);
    throw domain_error("switch type: "+t->print()+" is not a type");
  }
  verifica c;
  c.regolaIs=true;
  c.intp=&interpreter;
  bool r=staIn(t,sel,c);
  interpreter.sp--;
  interpreter.stack.pop_back();
  if (r) interpreter.pc=interpreter.prg->getLabelPos(value);
}

// for: fine e passo restano sullo stack per tutto il ciclo, la variabile sta nel contesto
// corrente e viene riletta a ogni giro. Gli errori come checkTipo: messaggio e poi l'eccezione.
static void forErrore(const string& err){
  throw domain_error(err);
}

// layout: [..., inizio(sp-2), fine(sp-1), passo(sp)] -> [..., fine, passo]; la variabile vale inizio
static void forInit(interp& interpreter,int nome,bool crescente){
  string n=nomeVisibile(nome);
  if (!interpreter.context->isLocal(nome)) forErrore(n+": the for variable must be declared in the current context");
  if (dynamic_cast<refObj*>(interpreter.context->load(nome))!=nullptr) forErrore(n+": a reference parameter cannot be a loop variable");
  obj* inizio=interpreter.stack[interpreter.sp-2];
  const intObj* fine=dynamic_cast<const intObj*>(interpreter.stack[interpreter.sp-1]);
  const intObj* passo=dynamic_cast<const intObj*>(interpreter.stack[interpreter.sp]);
  if (dynamic_cast<const intObj*>(inizio)==nullptr || fine==nullptr || passo==nullptr)
    forErrore(n+": for start, end and step must be int");
  if (crescente && passo->value<=0) forErrore(n+": the for step with to must be positive");
  if (!crescente && passo->value>=0) forErrore(n+": the for step with downto must be negative");
  interpreter.context->store(nome,inizio);
  interpreter.stack[interpreter.sp-2]=interpreter.stack[interpreter.sp-1];
  interpreter.stack[interpreter.sp-1]=interpreter.stack[interpreter.sp];
  interpreter.sp--;
  interpreter.stack.pop_back();
}

void pcodeForTo::exec(interp& interpreter) const {
  forInit(interpreter,value,true);
}

void pcodeForDownto::exec(interp& interpreter) const {
  forInit(interpreter,value,false);
}

// layout: [..., fine(sp-2), passo(sp-1), valore(sp)] -> [..., fine, passo]; il verso lo da' il segno del passo
void pcodeForTest::exec(interp& interpreter) const {
  const intObj* v=dynamic_cast<const intObj*>(interpreter.stack[interpreter.sp]);
  interpreter.sp--;
  interpreter.stack.pop_back();
  if (v==nullptr) forErrore("the for variable must be int");
  const intObj* fine=static_cast<const intObj*>(interpreter.stack[interpreter.sp-1]);
  const intObj* passo=static_cast<const intObj*>(interpreter.stack[interpreter.sp]);
  if (passo->value>0 ? v->value>fine->value : v->value<fine->value)
    interpreter.pc=interpreter.prg->getLabelPos(value);
}

// layout: [..., fine, passo(sp)] invariato; variabile := variabile + passo
void pcodeForNext::exec(interp& interpreter) const {
  obj* v=interpreter.context->load(value);
  if (dynamic_cast<const intObj*>(v)==nullptr) forErrore(nomeVisibile(value)+": the for variable must be int");
  interpreter.context->store(value,v->plus(interpreter.stack[interpreter.sp]));
}

// --- generatori (change generatori)
//
// La chiamata di un generatore e' quella di sempre (parametri, pre) fino al pcode GENERATOR, che copia il frame in uno
// proprio, fuori dalle pile dei frame, e da' come risultato l'oggetto. Riprenderlo non crea un interprete: il pezzo di
// pila rimasto (iteratori e limiti dei cicli aperti) torna sulla pila di chi consuma, e il corpo gira in un ciclo()
// annidato, come quello di un try, fino a YIELD o ENDFUNC.

class frameGeneratore: public funcVars {
public:
  explicit frameGeneratore(contextObj* c):funcVars{c,nullptr}{}
  void trace(Tracer& t) override {if (superlevel!=nullptr) t(superlevel);procVars::trace(t);}
  void controllaFineFunc() override {}
  void rilascia() override {}
};
class frameGeneratoreMetodo: public methFuncVars {
public:
  frameGeneratoreMetodo(instanceObj* i,contextObj* c):methFuncVars{i,c,nullptr}{}
  void trace(Tracer& t) override {t(inst);if (superlevel!=nullptr) t(superlevel);procVars::trace(t);}
  void controllaFineFunc() override {}
  void rilascia() override {}
};

class generatorObj;
static thread_local generatorObj* theGeneratore=nullptr;              // quello il cui corpo sta girando, per YIELD

class generatorObj: public obj, public conPadrone {
public:
  static constexpr const char* CHE="generator";
  virtual genereCessione cessione() const override {return SPOSTATO;}
  virtual int ceduta() const override {return guscio;}
  bool iniziato=false;                                   // da qui non si cede piu' (change thread-a-turno)
  obj* tipoG;                                            // generator[T]
  procObj* func;                                         // tiene vivo il layout del frame
  contextObj* frame=nullptr;                             // nullptr: finito
  pcodeProgram* prg;
  int pc;
  vector<obj*> pezzo;                                    // la parte di pila del corpo sospeso
  obj* valore=nullptr;                                   // l'ultimo elemento: anche consegnato, finche' non se ne chiede un altro
  bool pronto=false;                                     // valore e' da consegnare
  bool ceduto=false,inCorso=false;
  int pcYield=0;                                         // dell'ultimo yield: la riga di chi cede (change start-sui-generatori)
  // change generatori-in-cpp: il corpo tradotto tiene qui le sue variabili fra due riprese
  void* stato=nullptr;
  void (*distruggi)(void*)=nullptr;
  int base=0;                                            // sp di chi consuma, sotto a pezzo
  generatorObj(obj* t,procObj* f,pcodeProgram* p,int c):tipoG{t},func{f},prg{p},pc{c}{}
  virtual ~generatorObj(){liberaStato();}
  void liberaStato(){if (stato!=nullptr) {distruggi(stato);stato=nullptr;}}
  virtual void trace(Tracer& t) override {
	t(tipoG);t(func);
	if (frame!=nullptr) t(frame);
	if (valore!=nullptr) t(valore);
	for(obj* o:pezzo) t(o);
  }
  virtual const obj* tipoDi() const override {return tipoG;}
  virtual string print() const override {intero(guscio);return "<generator "+func->getName()+">";}
  virtual const char* nomeTipoMetodi() const override {return "generator";}
  virtual obj* load(int intern) override {
	static tabellaMetodi& t=metodiNativi()["generator"];
	return caricaNativo(t,"generator",this,intern);
  }
  virtual void store(int intern,obj*) override {
	static tabellaMetodi& t=metodiNativi()["generator"];
	assegnaNativo(t,"generator",intern);
  }
  void controllaFermo(const char* chi) {
	mio(this);
	if (inCorso) throw domain_error(string(chi)+": the generator is running");
  }
  void finisci() {
	frame=nullptr;pezzo.clear();liberaStato();
	if (pronto) valore=nullptr;
	pronto=false;
  }
  // c'e' un altro elemento? Se serve esegue il corpo, e lo lascia in valore
  bool prossimo(interp& in,const char* chi) {
	controllaFermo(chi);
	return pronto || (frame!=nullptr && riprendi(in));
  }
  obj* prendi() {pronto=false;return valore;}
private:
  bool riprendi(interp& in);
};

__attribute__((noinline)) bool generatorObj::riprendi(interp& in){
  lockgc_ptr<obj> vivo{this};
  iniziato=true;
  struct guardia {                                       // chi consuma ritrova l'interprete com'era
	interp& in;
	generatorObj* g;
	generatorObj* prima=theGeneratore;
	int pc=in.pc,sp=in.sp;
	pcodeProgram* prg=in.prg;
	contextObj* ctx=in.context;
	bool stop=in.stop;
	guardia(interp& i,generatorObj* x):in{i},g{x}{theGeneratore=g;g->inCorso=true;g->ceduto=false;}
	~guardia(){
	  in.stack.resize(sp+1);in.sp=sp;
	  in.pc=pc;in.prg=prg;in.context=ctx;in.stop=stop;
	  theGeneratore=prima;g->inCorso=false;
	}
  };
  try {
	{
	  guardia g{in,this};
	  base=in.sp;
	  in.stack.insert(in.stack.end(),pezzo.begin(),pezzo.end());
	  in.sp+=(int)pezzo.size();
	  pezzo.clear();
	  in.context=frame;in.prg=prg;in.pc=pc;
	  try {in.ciclo();}
	  catch (...) {thePosizioneErrore.registra(in.prg,in.pc);throw;}
	  if (ceduto) {
		valore=in.stack[in.sp];pronto=true;
		pezzo.assign(in.stack.begin()+g.sp+1,in.stack.begin()+in.sp);
		pc=in.pc;                                        // gia' oltre YIELD
	  }
	}
	// il controllo torna a chi consuma: se e' fuori dall'istanza, gli invarianti della classe (D11)
	instanceObj* inst=static_cast<instanceObj*>(frame->istanzaThis());
	if (inst!=nullptr && !inst->classe()->invarianti.empty() && in.context->istanzaThis()!=inst) {
	  string nome=func->getName();
	  invariantiDopoChiamata(inst,in,nome.substr(nome.rfind('.')+1));
	}
  } catch (...) {
	finisci();
	valore=nullptr;
	throw;
  }
  if (!pronto) {finisci();valore=nullptr;}
  return pronto;
}

// in cima alla pila c'e' la func chiamata, i parametri sono gia' nel frame
void pcodeGenerator::exec(interp& in) const {
  if (theSecondario) testaFinita(in);                      // lanciato con start: i parametri si cedono qui
  procObj* f=dynamic_cast<procObj*>(in.stack[in.sp]);
  funcVars* v=dynamic_cast<funcVars*>(in.context);
  if (f==nullptr || v==nullptr) throw domain_error("generator: not inside a func");
  lockgc_ptr<generatorObj> g{new generatorObj(static_cast<funcObj*>(f)->tipoRisultato(),f,in.prg,in.pc+1)};
  instanceObj* inst=static_cast<instanceObj*>(v->istanzaThis());
  if (inst!=nullptr) g->frame=new frameGeneratoreMetodo(inst,v->home()); else g->frame=new frameGeneratore(v->home());
  g->frame->copiaDa(*v);
  v->risultatoGeneratore(g.get());
  in.stop=true;
}

void pcodeYield::exec(interp& in) const {
  generatorObj* g=theGeneratore;
  if (g==nullptr || g->frame!=in.context) throw domain_error("yield: not inside a generator");
  static const int nome=theStringIntern.add("yield");
  obj* t=static_cast<const generatorType*>(g->tipoG)->elem();
  obj* v=adattaTipo(t,in.stack[in.sp]);                  // come result
  in.stack[in.sp]=v;
  in.context->checkTipo(nome,t,v);
  g->ceduto=true;
  g->pcYield=in.pc;
  in.stop=true;
}

void pcodeGeneratorType::exec(interp& in) const {
  in.stack[in.sp]=new generatorType(in.stack[in.sp]);
}

class generatorIter : public iterObj {
  generatorObj* g;
public:
  explicit generatorIter(generatorObj* x):g{x}{}
  virtual void trace(Tracer& t) override {t(g);}
  virtual const char* senzaChiave() const override {return ": generators have no key";}
  virtual bool next(obj*& valore,obj*& chiave,interp& in) override {
	if (!g->prossimo(in,"for each")) return false;
	valore=g->prendi();
	return true;
  }
};

NATIVE_METHODS(generator)
static const bool bi_puro=false;                         // eseguono il corpo e cambiano il generatore

BUILTIN_FUNC(any, Next, ())
  if (!self->prossimo(*interpCorrente,"Next")) throw domain_error("Next: the generator is finished");
  return self->prendi();
END_BUILTIN(Next)

BUILTIN_FUNC(bool, Eof, ())
  RETURN_BOOL(!self->prossimo(*interpCorrente,"Eof"));
END_BUILTIN(Eof)

BUILTIN_PROC(Close, ())
  self->controllaFermo("Close");
  self->finisci();
END_BUILTIN(Close)
END_NATIVE_METHODS

// le righe di un file, di un MemFile o di un Pipe (change iterable). Deve essere aperto in lettura quando il ciclo comincia;
// poi, se il corpo lo chiude, il ciclo e' finito
class righeIter : public iterObj {
  fileObj* f;
  pipeObj* p;
  bool aperto() const {return f!=nullptr?mio(f)->inStato(2):mio(p)->inStato(2);}
public:
  righeIter(fileObj* ff,pipeObj* pp):f{ff},p{pp}{}       // niente throw qui: il GC conosce gia' l'oggetto
  virtual void trace(Tracer& t) override {if (f!=nullptr) t(f);else t(p);}
  virtual const char* senzaChiave() const override {return ": files have no key";}
  virtual bool next(obj*& valore,obj*&,interp&) override {
	if (!aperto()) return false;
	string r;
	if (f!=nullptr) {if (!f->leggiRiga(r)) return false;}
	else {
	  sistema::esito e=p->tenuto->riga(r);
	  if (e==sistema::NO) throw domain_error("for each: "+sistema::errore);
	  if (e==sistema::FINITO) return false;
	}
	valore=new strObj(r);
	return true;
  }
};

// la classe dichiara <Iterable[...]>, anche attraverso una base o un'altra interfaccia
static bool dichiaraIterable(const classObj* c){
  if (theIterable==nullptr) return false;
  if (c->origine==theIterable) return true;
  for(const classObj* b:c->basi()) if (dichiaraIterable(b)) return true;
  for(const classObj* b:c->conformita()) if (dichiaraIterable(b)) return true;
  return false;
}
// un'istanza di una di queste classi: Eof e Next si leggono per nome, quindi valgono ridefinizioni e deleghe
class istanzaIter : public iterObj {
  instanceObj* o;
  obj* chiama(int nome,interp& in){
	obj* m=o->load(nome);
	in.stack.push_back(m);in.sp++;
	m->call(0,in);
	obj* r=in.stack[in.sp];
	in.stack.pop_back();in.sp--;
	return r;
  }
public:
  explicit istanzaIter(instanceObj* x):o{x}{}
  virtual void trace(Tracer& t) override {t(o);}
  virtual const char* senzaChiave() const override {return ": an Iterable has no key";}
  virtual bool next(obj*& valore,obj*&,interp& in) override {
	static const int eof=theStringIntern.add("Eof"),nx=theStringIntern.add("Next");
	const obj* fine=chiama(eof,in);
	if (fine==theTrue) return false;
	if (fine!=theFalse) throw domain_error("for each: Eof: the result is not a bool: "+fine->print());
	valore=chiama(nx,in);
	return true;
  }
};

// for each: l'iteratore resta in cima allo stack per tutto il ciclo (lo toglie il POP
// finale); le variabili sono controllate una volta sola, quando vengono registrate.

// layout: [..., collezione(sp)] -> [..., iteratore(sp)]
static iterObj* nuovoCanaleIter(obj* c);                    // turni.cpp; nullptr: non e' un canale
static iterObj* nuovoIter(obj* c){
  intero(c->ceduta());
  if (arrayObj* a=dynamic_cast<arrayObj*>(c)) return new arrayIter(a);
  if (dictObj* d=dynamic_cast<dictObj*>(c)) return new dictIter(d);
  if (tupleObj* t=dynamic_cast<tupleObj*>(c)) return new tupleIter(t);
  if (enumType* e=dynamic_cast<enumType*>(c)) return new enumIter(e);
  if (generatorObj* g=dynamic_cast<generatorObj*>(c)) return new generatorIter(g);
  if (iterObj* z=nuovoCanaleIter(c)) return z;
  if (iterObj* z=nuovoArchivioIter(c)) return z;
  if (fileObj* f=dynamic_cast<fileObj*>(c)) {perLeggere(mio(f),"for each");return new righeIter(f,nullptr);}
  if (pipeObj* p=dynamic_cast<pipeObj*>(c)) {pipeLeggere(mio(p),"for each");return new righeIter(nullptr,p);}
  if (instanceObj* x=dynamic_cast<instanceObj*>(c)) if (dichiaraIterable(x->classe())) return new istanzaIter(x);
  forErrore("for each on a non-iterable value: "+c->print());
  return nullptr;
}

bool zipIter::next(obj*& valore,obj*& chiave,interp& interpreter){
  obj* k=nullptr;
  bool ha=a->next(valore,k,interpreter);
  lockgc_ptr<obj> tieni;                                 // b puo' eseguire codice (un generatore)
  if (ha) tieni=valore;
  bool hb=b->next(chiave,k,interpreter);
  if (ha!=hb) forErrore("parallel for each on collections of different lengths");
  return ha;
}

// operando 0: [..., collezione] -> [..., iteratore]
// operando 2: [..., prima, seconda] -> [..., iteratore parallelo]
void pcodeForeachInit::exec(interp& interpreter) const {
  if (value==2) {
	iterObj* a=nuovoIter(interpreter.stack[interpreter.sp-1]);
	interpreter.stack[interpreter.sp-1]=a;                // gia' sullo stack, raggiungibile dal GC
	iterObj* b=nuovoIter(interpreter.stack[interpreter.sp]);
	interpreter.stack[interpreter.sp]=b;
	zipIter* z=new zipIter(a,b);
	interpreter.stack.pop_back();
	interpreter.sp--;
	interpreter.stack[interpreter.sp]=z;
	return;
  }
  interpreter.stack[interpreter.sp]=nuovoIter(interpreter.stack[interpreter.sp]);
}

static iterObj* foreachIter(interp& interpreter){
  return static_cast<iterObj*>(interpreter.stack[interpreter.sp]);
}

static void foreachLocale(interp& interpreter,int nome){
  if (!interpreter.context->isLocal(nome))
    forErrore(nomeVisibile(nome)+": the for each variable must be declared in the current context");
  if (interpreter.context->costanteSlot(interpreter.context->posizioneDi(nome))) erroreCostante(nome);
  if (interpreter.context->flagSlot(interpreter.context->posizioneDi(nome))&layout::FLAG_OSSERVATO)
    forErrore(nomeVisibile(nome)+": an observed variable cannot be a loop variable");
  if (dynamic_cast<refObj*>(interpreter.context->load(nome))!=nullptr)
    forErrore(nomeVisibile(nome)+": a reference parameter cannot be a loop variable");
}

// layout: [..., iteratore(sp)] invariato
void pcodeForeachVar::exec(interp& interpreter) const {
  foreachLocale(interpreter,value);
  foreachIter(interpreter)->nomeValore=value;
}

// layout: [..., iteratore(sp)] invariato
void pcodeForeachKey::exec(interp& interpreter) const {
  foreachLocale(interpreter,value);
  iterObj* it=foreachIter(interpreter);
  if (const char* no=it->senzaChiave()) forErrore(nomeVisibile(value)+no);
  it->nomeChiave=value;
}

// layout: [..., iteratore(sp)] invariato; salta alla label a collezione finita
void pcodeForeachNext::exec(interp& interpreter) const {
  iterObj* it=foreachIter(interpreter);
  obj* v=nullptr;
  obj* k=nullptr;
  if (!it->next(v,k,interpreter)) {
	interpreter.pc=interpreter.prg->getLabelPos(value);
	return;
  }
  interpreter.context->store(it->nomeValore,v);
  if (it->nomeChiave>=0) interpreter.context->store(it->nomeChiave,k);
}

// comprehension: il risultato sta sotto l'iteratore, quanto calcolato in cima.
// Solo il compilatore emette questa sequenza e il risultato viene sempre da ARRAY 0 / DICT 0.
// operando 0 (array): [..., risultato(sp-2), iteratore(sp-1), valore(sp)] -> [..., risultato, iteratore]
// operando 2 (dict):  [..., risultato(sp-3), iteratore(sp-2), chiave(sp-1), valore(sp)] -> [..., risultato, iteratore]
void pcodeComprAppend::exec(interp& interpreter) const {
  if (value==2) {
	// storeslice converte la chiave con print() come DICT n, e un doppione sovrascrive
	interpreter.stack[interpreter.sp-3]->storeslice(interpreter.stack[interpreter.sp-1],interpreter.stack[interpreter.sp]);
	interpreter.stack.pop_back();
	interpreter.stack.pop_back();
	interpreter.sp-=2;
	return;
  }
  static_cast<arrayObj*>(interpreter.stack[interpreter.sp-2])->append(interpreter.stack[interpreter.sp]);
  interpreter.stack.pop_back();
  interpreter.sp--;
}

void pcodeIfAnd::exec(interp& interpreter) const {
  const obj* v=interpreter.stack[interpreter.sp];
  if (v!=theTrue && v!= theFalse) throw out_of_range("and with a non boolean expression");
  if (v==theFalse)
    interpreter.pc=interpreter.prg->getLabelPos(value);
  else {
    interpreter.sp--;
	interpreter.stack.pop_back();
  }
}

void pcodeIfOr::exec(interp& interpreter) const {
  const obj* v=interpreter.stack[interpreter.sp];
  if (v!=theTrue && v!= theFalse) throw out_of_range("or with a non boolean expression");
  if (v==theTrue)
    interpreter.pc=interpreter.prg->getLabelPos(value);
  else {
  	interpreter.sp--;
	interpreter.stack.pop_back();
  }
}

void pcodeNot::exec(interp& interpreter) const {
  const obj* v=interpreter.stack[interpreter.sp];
  if (v!=theTrue && v!= theFalse) throw out_of_range("not with a non boolean expression");
  interpreter.stack[interpreter.sp]=(v==theTrue?theFalse:theTrue);
}

// il testo di un ? intero, anche con piu' thread. cout puo' essere quello di term, che lo trattiene
static std::mutex theLuUscita;
static void scriviUscita(const string& t){
  std::lock_guard<std::mutex> l(theLuUscita);
  cout.write(t.data(),(std::streamsize)t.size()).flush();
}
void pcodePrint::exec(interp& interpreter) const {
  int i;
  string riga;                                            // tutta prima di scriverla: un Print puo' fallire
  for(i=1;i<=value;i++) riga+=testoDi(interpreter.stack[interpreter.sp-value+i]);
  riga+='\n';
  scriviUscita(riga);
  interpreter.sp-=value;
  for(i=1;i<=value;i++)
    interpreter.stack.pop_back();
}

// ?? (change stampa-senza-a-capo): come ?, senza a capo. Scarica l'uscita come fa endl, cosi' il testo
// si vede subito e resta in ordine con stderr
void pcodePrintCont::exec(interp& interpreter) const {
  string riga;
  for(int i=1;i<=value;i++) riga+=testoDi(interpreter.stack[interpreter.sp-value+i]);
  scriviUscita(riga);
  interpreter.sp-=value;
  for(int i=1;i<=value;i++) interpreter.stack.pop_back();
}

void pcodePCodeEnd::exec(interp& interpreter) const {
  //cout << "stop" << endl;
  interpreter.stop=true;
}

void pcodeAnyType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theNil);
}

void pcodeNotType::exec(interp& interpreter) const {
  // avvolge il tipo gia' in cima allo stack: dopo il NOT il tipo conta come non-nil
  interpreter.stack[interpreter.sp]=new notType(interpreter.stack[interpreter.sp]);
}

void pcodeWithType::exec(interp& interpreter) const {
  // il tipo base e' gia' in cima allo stack: il predicato comincia subito dopo questo p-code
  obj* base=interpreter.stack[interpreter.sp];
  int start=interpreter.pc+1;
  // cerca in avanti l'ENDWITH che chiude QUESTO with: i predicati possono annidare altri with
  int e=start,depth=1;
  int n=interpreter.prg->size();
  while(e<n){
	int c=(*interpreter.prg)[e].getCode();
	if (c==P_WITH_TYPE) depth++;
	else if (c==P_ENDWITH && --depth==0) break;
	e++;
  }
  if (e>=n) throw domain_error("WITH_TYPE without ENDWITH");
  interpreter.stack[interpreter.sp]=new withType(base,start,e,interpreter.prg,interpreter.prg->modulo);
  // salta il predicato: il pc++ del ciclo di run() atterra subito dopo ENDWITH
  interpreter.pc=e;
}

void pcodeEndWith::exec(interp& interpreter) const {
  // marcatore di fine predicato: lo raggiunge solo la run() annidata che lo valuta
  interpreter.stop=true;
}

void pcodeIntType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theIntType);
}

void pcodeBoolType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theBoolType);
}

void pcodeFloatType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theFloatType);
}

void pcodeDateType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theDateType);
}

void pcodeDateTimeType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theDateTimeType);
}

void pcodeTimeType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theClockTimeType);
}

void pcodeStrType::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theStrType);
}

void pcodeArrayType::exec(interp& interpreter) const {
  obj* t=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=new arrayType(t);
}

void pcodeDictType::exec(interp& interpreter) const {
  obj* t=interpreter.stack[interpreter.sp];
  interpreter.stack[interpreter.sp]=new dictType(t);
}

void pcodeTupleType::exec(interp& interpreter) const {
  tupleType* t=new tupleType();
  for(int i=0;i<value;i++){
	  obj* o=interpreter.stack[interpreter.sp-value+1+i];
	  if (parametroNominato* m=dynamic_cast<parametroNominato*>(o)) o=m->tipo;   // tuple[int x]: il nome non conta
	  t->addSubType(o);
  }
  for(int i=0;i<value-1;i++) interpreter.stack.pop_back();
  interpreter.sp-=(value-1);
  interpreter.stack[interpreter.sp]=t; 	 
}

void pcodeOrType::exec(interp& interpreter) const {
  orType* t=new orType();
  for(int i=0;i<value;i++){
	  t->addAltType(interpreter.stack[interpreter.sp-value+1+i]);
  }
  for(int i=0;i<value-1;i++) interpreter.stack.pop_back();
  interpreter.sp-=(value-1);
  interpreter.stack[interpreter.sp]=t; 	 
  //cout << t->print() << endl;
}

// un elemento di una lista di tipi: un tipo o un parametroNominato (PARMNAME)
static void aggiungiParametro(firmaType* f,obj* o){
  if (parametroNominato* m=dynamic_cast<parametroNominato*>(o)) f->aggiungi(m->nome,m->tipo,false);
  else f->aggiungi(-1,o,false);
}

// PROC_TYPE n: gli n tipi dei parametri in cima allo stack diventano il tipo proc
void pcodeProcType::exec(interp& interpreter) const {
  firmaType* t=new firmaType(false);
  for(int i=0;i<value;i++) aggiungiParametro(t,interpreter.stack[interpreter.sp-value+1+i]);
  if (value==0) {
    interpreter.sp++;
    interpreter.stack.push_back(t);
  } else {
    for(int i=0;i<value-1;i++) interpreter.stack.pop_back();
    interpreter.sp-=(value-1);
    interpreter.stack[interpreter.sp]=t;
  }
}

// FUNC_TYPE n: sotto gli n tipi dei parametri c'e' il tipo del risultato
void pcodeFuncType::exec(interp& interpreter) const {
  firmaType* t=new firmaType(true,interpreter.stack[interpreter.sp-value]);
  for(int i=0;i<value;i++) aggiungiParametro(t,interpreter.stack[interpreter.sp-value+1+i]);
  for(int i=0;i<value;i++) interpreter.stack.pop_back();
  interpreter.sp-=value;
  interpreter.stack[interpreter.sp]=t;
}

// PARMNAME nome: il tipo in cima allo stack prende il nome del parametro
void pcodeParmName::exec(interp& interpreter) const {
  interpreter.stack[interpreter.sp]=new parametroNominato(value,interpreter.stack[interpreter.sp]);
}

void pcodeLine::exec(interp& interpreter) const {
  //cout << "line:" << value << endl;
  interpreter.currentSourceLine=value;
}

// la chiamata di una func/proc astratta: il corpo e' solo ABSTRACT (la riga e' quella della dichiarazione)
void pcodeAbstract::exec(interp&) const {
  throw domain_error("abstract function called");
}

// --- leggi e test (change leggi-e-test) ---

// v e' l'astratta a, o una func/proc che la implementa con <f>, anche attraverso un'altra astratta
static bool implementaAstratta(const obj* v,const procObj* a){
  const procObj* p=dynamic_cast<const procObj*>(v);
  if (p==nullptr) return false;
  if (p==a) return true;
  for(const procObj* x:p->implementa) if (implementaAstratta(x,a)) return true;
  return false;
}

// l'astratta come tipo (purefunctions.cpl 13.3): nominale, contiene solo le funzioni dichiarate
// <a>, non quelle che hanno soltanto la firma giusta; nil come ogni tipo foglia
class tipoAstratta: public tipo {
  const procObj* a;
public:
  explicit tipoAstratta(const procObj* x):a{x}{}
  virtual genereTipo genere() const override {return genereTipo::ASTRATTA;}
  virtual bool contieneValore(const obj* v,verifica& c) const override {
	if (v==(const obj*)theNil) return c.nilFoglia();
	return implementaAstratta(v,a);
  }
  virtual bool accettaSottotipo(const obj* s) const override {return implementaAstratta(s,a);}
};
tipo* nuovoTipoAstratta(const procObj* a){return new tipoAstratta(a);}
// tipo non ha un distruttore virtuale: si elimina con la sua classe vera
__attribute__((noinline,cold)) void eliminaTipoAstratta(tipo* t){delete static_cast<tipoAstratta*>(t);}

pcodeImplementsFunc::pcodeImplementsFunc(const string& s){
  code=P_IMPLEMENTS_FUNC;
  n=atoi(s.c_str());
  size_t b=s.find(' ');
  nome=theStringIntern.add(b==string::npos?"":s.substr(b+1));
  value=n;
}
string pcodeImplementsFunc::print() const {return string(pcodetxt[code])+" "+to_string(n)+" "+theStringIntern.get(nome);}

// il nome di un'astratta nei messaggi: m.f per una funzione o una classe, altrimenti il valore
static string nomeAstratta(const obj* a){
  if (auto p=dynamic_cast<const procObj*>(a)) return p->getName();
  if (auto c=dynamic_cast<const classObj*>(a)) return c->getName();
  return stampaTipo(a);
}

// <f> di una func/proc, una volta alla dichiarazione: ogni f deve essere una func o proc astratta,
// con una firma di cui quella dell'implementazione e' un sottotipo, e pura se l'astratta lo e'
void pcodeImplementsFunc::exec(interp& in) const {
  contextObj* ctx=in.context;
  int pos=ctx->posizioneDi(nome);
  procObj* f=pos>=0?dynamic_cast<procObj*>(ctx->slot(pos)):nullptr;
  string chi=f!=nullptr?string(f->procType()==2?"func ":"proc ")+f->getName():theStringIntern.get(nome);
  if (f==nullptr) throw domain_error(chi+": only a func or proc can implement an abstract func");
  for(int i=0;i<n;i++){
	obj* a=in.stack[in.sp-n+1+i];
	procObj* pa=dynamic_cast<procObj*>(a);
	if (pa==nullptr || !pa->astratto) throw domain_error(chi+": "+nomeAstratta(a)+" is not an abstract func or proc");
	if (!sottotipo(f->tipoDi(),pa->tipoDi())) throw domain_error(chi+": its signature does not fit "+pa->getName());
	if (pa->pura && !f->pura) throw domain_error(chi+": "+pa->getName()+" is pure, so its implementation must be pure");
	f->implementa.push_back(pa);
  }
  for(int i=0;i<n;i++) in.stack.pop_back();
  in.sp-=n;
}

void pcodeTestSep::exec(interp& in) const {
  in.stop=true;
}

// una legge trovata: il nome completo (soggetto.nome) e la funzione nascosta
struct leggeTrovata {string nome;procObj* f;};

// le leggi di un soggetto: i nomi law.<soggetto>.* del modulo che lo dichiara, nell'ordine del testo; una legge generica
// (change sort-e-compare) istanziata con gli argomenti di tipo del soggetto
static void leggiDi(contextObj* modulo,const string& soggetto,vector<leggeTrovata>& out,const vector<obj*>* tipi=nullptr){
  string pre="law."+soggetto+".";
  for(int pos=0;pos<modulo->dimensione();pos++){
	const string& n=theStringIntern.get(modulo->nomeSlot(pos));
	if (n.compare(0,pre.size(),pre)!=0) continue;
	procObj* f=dynamic_cast<procObj*>(modulo->slot(pos));
	if (f==nullptr && tipi!=nullptr) {
	  templateObj* t=dynamic_cast<templateObj*>(modulo->slot(pos));
	  if (t!=nullptr) f=dynamic_cast<procObj*>(t->istanzia(*tipi));
	}
	if (f!=nullptr) out.push_back({n.substr(4),f});
  }
}

// le leggi di una func o proc; di un'istanziazione (compare[int]) quelle della generica
static void leggiDiFunzione(procObj* f,vector<leggeTrovata>& out){
  contestoTipi* c=dynamic_cast<contestoTipi*>(f->getCtx());
  if (c!=nullptr && c->origine!=nullptr) leggiDi(c->origine->modulo,theStringIntern.get(c->origine->nome),out,&c->argomenti);
  else leggiDi(f->getCtx(),f->nomeChiamata(),out);
}

// --- Compare e array.Sort (change sort-e-compare)

static moduleObj* theModuloPredefiniti=nullptr;

void builtInContainer::nomiDefiniti(vector<int>& n) const {
  contextObj::nomiDefiniti(n);
  if (posizioneDi(theNomeCompare)<0) {n.push_back(theNomeCompare);n.push_back(theNomeIterable);}
}

static __attribute__((noinline,cold)) obj* caricaPredefinito(int intern){
  if (!ePredefinito(intern)) return nullptr;
  insieme::esclusivo e;
  if (theModuloPredefiniti!=nullptr) {                     // un altro thread, mentre si aspettava
	int p=e.si?theBuiltIn->posizioneDi(intern):-1;
	return p<0?nullptr:theBuiltIn->slot(p);
  }
  pcodeProgram* p=new pcodeProgram();
  p->nome="builtin";
  istringstream testo(string((const char*)thePredefiniti,sizeof(thePredefiniti)-1));
  if (!p->caricaPcd(testo,"predefiniti")) throw domain_error(theStringIntern.get(intern)+": the built-in p-code is not valid");
  theModuloPredefiniti=new moduleObj("builtin",p);
  theModuloPredefiniti->lock();
  p->modulo=theModuloPredefiniti;
  eseguiProgramma(theModuloPredefiniti,p);
  theCompare=static_cast<templateObj*>(theModuloPredefiniti->slot(theModuloPredefiniti->posizioneDi(theNomeCompare)));
  theIterable=static_cast<templateObj*>(theModuloPredefiniti->slot(theModuloPredefiniti->posizioneDi(theNomeIterable)));
  theBuiltIn->adx(theNomeCompare,theNil,theCompare);
  theBuiltIn->adx(theNomeIterable,theNil,theIterable);
  return intern==theNomeCompare?theCompare:theIterable;
}

// con -b i moduli si scaricano a ogni giro: le istanziazioni di Compare e delle sue leggi hanno le loro classi
static void svuotaPredefiniti(){
  if (theModuloPredefiniti==nullptr) return;
  for(int k=0;k<theModuloPredefiniti->dimensione();k++)
	if (templateObj* t=dynamic_cast<templateObj*>(theModuloPredefiniti->slot(k))) t->cache.clear();
}

// f dichiara, anche attraverso un'altra astratta, <Compare[X]>, con X adatto agli elementi di tipo e (nullptr: array aperto)
static bool confrontoPer(const procObj* f,const obj* e){
  contestoTipi* c=dynamic_cast<contestoTipi*>(f->getCtx());
  if (c!=nullptr && theCompare!=nullptr && c->origine==theCompare) return e==nullptr || sottotipo(e,c->argomenti[0]);
  for(const procObj* a:f->implementa) if (confrontoPer(a,e)) return true;
  return false;
}

// merge sort dal basso, stabile: finisce e non perde elementi anche con un confronto incoerente (std::stable_sort non lo
// garantisce). dopo(x, y): x va dopo y
template<class F> static void ordinaStabile(vector<obj*>& v,F dopo){
  size_t n=v.size();
  vector<obj*> w(n);
  for(size_t l=1;l<n;l*=2) {
	for(size_t i=0;i<n;i+=2*l) {
	  size_t a=i,m=min(i+l,n),b=m,fine=min(i+2*l,n),k=i;
	  if (b<fine && !dopo(v[m-1],v[m])) {copy(v.begin()+i,v.begin()+fine,w.begin()+i);continue;}   // gia' in ordine
	  while (a<m && b<fine) w[k++]=dopo(v[a],v[b])?v[b++]:v[a++];
	  while (a<m) w[k++]=v[a++];
	  while (b<fine) w[k++]=v[b++];
	}
	v.swap(w);
  }
}

static __attribute__((noinline)) void ordinaArray(arrayObj* a,obj* order){
  vector<obj*> v=a->a;
  if (order==(obj*)theNil) {
	// l'ordine di <: i nil per primi, i nan per ultimi. Non esegue codice cpl2 e non alloca
	auto classe=[](const obj* o){
	  if (o==(const obj*)theNil) return 0;
	  return o->tipoDi()==(const obj*)theFloatType && std::isnan(static_cast<const floatObj*>(o)->value)?2:1;
	};
	auto primo=stable_partition(v.begin(),v.end(),[&](obj* o){return classe(o)==0;});
	auto ultimo=stable_partition(primo,v.end(),[&](obj* o){return classe(o)==1;});
	vector<obj*> x(primo,ultimo);
	const obj* t=x.empty()?nullptr:x[0]->tipoDi();
	for(obj* o:x) if (o->tipoDi()!=t) {t=nullptr;break;}
	if (t==(const obj*)theIntType)
	  ordinaStabile(x,[](const obj* p,const obj* q){return static_cast<const intObj*>(p)->value>static_cast<const intObj*>(q)->value;});
	else
	  ordinaStabile(x,[](obj* p,obj* q){return q->lt(p)==(obj*)theTrue;});
	copy(x.begin(),x.end(),primo);
	a->a.swap(v);
	return;
  }
  procObj* f=dynamic_cast<procObj*>(order);
  const obj* e=a->marchio!=nullptr?static_cast<const arrayType*>(a->marchio)->elem():nullptr;
  if (f==nullptr || !confrontoPer(f,e))
	throw domain_error("Sort: order: value "+order->print()+" is not compatible with type Compare"+(e==nullptr?"":"["+stampaTipo(e)+"]"));
  // il confronto esegue codice: gli elementi restano raggiungibili da una copia, e l'array cambia solo alla fine
  lockgc_ptr<arrayObj> tieni{new arrayObj()};
  tieni->a=v;
  interp& in=*interpCorrente;
  ordinaStabile(v,[&](obj* p,obj* q){
	in.stack.push_back(f);in.stack.push_back(p);in.stack.push_back(q);
	in.sp+=3;
	f->call(2,in);
	obj* r=in.stack[in.sp];
	int64_t n=r->tipoDi()==(const obj*)theIntType?static_cast<const intObj*>(r)->value:2;
	if (n<-1 || n>1) throw domain_error("Sort: the comparison gave "+r->print()+", expected -1, 0 or 1");
	in.stack.pop_back();in.sp--;
	return n>0;
  });
  if (a->a!=tieni->a || a->congelato) throw domain_error("Sort: the array was modified by the comparison");
  a->a.swap(v);
}

// un test con --laws. I pezzi (la funzione, i campioni o gli argomenti, il valore atteso) si
// valutano ognuno con un ciclo annidato fino al suo TEST_SEP, che lascia il valore in cima allo
// stack (lo vede il GC); un errore si prende come in pcodeTry. Le leggi e l'implementazione si
// chiamano mettendole sullo stack con gli argomenti, come eseguiInizializzatori
static __attribute__((noinline)) void eseguiTest(interp& in,char tipo,int lf){
  pcodeProgram* prg=in.prg;
  contextObj* ctx=in.context;
  int sp0=in.sp;
  int fine=prg->getLabelPos(lf);
  vector<int> inizi{in.pc+1};
  for(int k=in.pc+1;k<fine;k++) if ((*prg)[k].getCode()==P_TEST_SEP) inizi.push_back(k+1);
  inizi.pop_back();                                     // dopo l'ultimo TEST_SEP non c'e' un pezzo
  posizioneErrore pos;pos.prg=prg;pos.pc=in.pc;
  string prefisso=pos.prefisso();
  auto ripristina=[&](int sp){in.stack.resize(sp+1);in.sp=sp;in.context=ctx;in.prg=prg;};
  auto valuta=[&](int i,string& err)->bool{
	int sp=in.sp;
	in.pc=inizi[i];
	try {
	  in.ciclo();
	} catch (...) {
	  err=erroreDaEccezione(in,std::current_exception())->print();
	  ripristina(sp);
	  return false;
	}
	return true;
  };
  // chiama la funzione sotto gli n argomenti in cima; il risultato prende il loro posto
  auto chiama=[&](int n,string& err)->bool{
	int sp=in.sp-n-1;
	try {
	  in.stack[in.sp-n]->call(n,in);
	} catch (...) {
	  err=erroreDaEccezione(in,std::current_exception())->print();
	  ripristina(sp);
	  return false;
	}
	in.context=ctx;in.prg=prg;
	return true;
  };
  int falliti=0;
  string err;
  if (!valuta(0,err)) {
	cerr << prefisso << "test failed: " << err << endl;
	falliti++;
  } else {
	obj* f=in.stack[in.sp];
	string nomeF=f->nomeChiamata();
	if (tipo=='L') {
	  // il soggetto: le astratte che f implementa, o f stessa
	  vector<leggeTrovata> leggi;
	  procObj* pf=dynamic_cast<procObj*>(f);
	  classObj* cf=pf==nullptr?dynamic_cast<classObj*>(f):nullptr;
	  // una classe generica (change domande-classi): le sue leggi la istanziano con gli argomenti che scrivono
	  templateObj* tf=dynamic_cast<templateObj*>(f);
	  if (tf!=nullptr && tf->genere!=templateObj::CLASSE) tf=nullptr;
	  if (pf!=nullptr) {
		if (pf->implementa.empty()) leggiDiFunzione(pf,leggi);
		else for(procObj* a:pf->implementa) leggiDiFunzione(a,leggi);
	  } else if (cf!=nullptr) {
		if (cf->conformita().empty()) leggiDi(cf->getSuperlevel(),cf->nomeChiamata(),leggi);
		else for(classObj* a:cf->conformita()) leggiDi(a->getSuperlevel(),a->nomeChiamata(),leggi);
	  } else if (tf!=nullptr) leggiDi(tf->modulo,tf->nomeChiamata(),leggi);
	  int nCampioni=(int)inizi.size()-1;
	  int base=in.sp;                                   // sopra f: una prima valutazione dei campioni, per i tipi
	  bool campioniOk=true;
	  for(int j=1;j<=nCampioni && campioniOk;j++)
		if (!valuta(j,err)) {cerr << prefisso << "test " << nomeF << " failed: " << err << endl;falliti++;campioniOk=false;}
	  if (campioniOk && pf==nullptr && cf==nullptr && tf==nullptr) {
		cerr << prefisso << "test " << nomeF << ": not a func, proc or class" << endl;
		falliti++;
	  } else if (campioniOk && leggi.empty()) {
		cerr << prefisso << "test " << nomeF << ": no laws" << endl;
		falliti++;
	  } else if (campioniOk) {
		for(auto& l:leggi){
		  procParm* pp=l.f->getParm();
		  int k=pp->numParametri()-1;                   // l'ultimo parametro e' il soggetto
		  vector<vector<int>> candidati(k);
		  int vuoto=-1;
		  for(int q=0;q<k && vuoto<0;q++){
			for(int j=1;j<=nCampioni;j++){
			  verifica c;c.regolaIs=true;c.intp=&in;
			  bool sta=false;
			  try {sta=staIn(pp->tipoParametro(q),in.stack[base+j],c);} catch (...) {ripristina(in.sp);}
			  if (sta) candidati[q].push_back(j);
			}
			if (candidati[q].empty()) vuoto=q;
		  }
		  if (vuoto>=0) {
			cerr << prefisso << "law " << l.nome << " skipped: no sample of type " << stampaTipo(pp->tipoParametro(vuoto))
				 << " for " << theStringIntern.get(pp->nomeSlot(vuoto)) << endl;
			theLeggiSaltate++;
			continue;
		  }
		  vector<size_t> idx(k,0);
		  for(bool altro=true;altro;){
			// un caso: la legge, i campioni rivalutati, il soggetto
			int sp=in.sp;
			in.stack.push_back(l.f);in.sp++;
			string valori,msg;
			bool ok=true;
			for(int q=0;q<k && ok;q++){
			  if (!valuta(candidati[q][idx[q]],msg)) ok=false;
			  else valori+=string(q?", ":"")+theStringIntern.get(pp->nomeSlot(q))+" = "+in.stack[in.sp]->print();
			}
			if (ok) {
			  in.stack.push_back(f);in.sp++;
			  if (!chiama(k+1,msg)) ok=false;
			  else {
				obj* r=in.stack[in.sp];
				if (r!=theTrue) {ok=false;if (r!=theFalse) msg="the condition is not a bool: "+r->print();}
			  }
			}
			ripristina(sp);
			if (!ok) {
			  cerr << prefisso << "law " << l.nome << " failed for " << nomeF << (valori.empty()?"":": ") << valori << endl;
			  if (!msg.empty()) cerr << "  " << msg << endl;
			  falliti++;
			}
			// la combinazione seguente
			altro=false;
			for(int q=k-1;q>=0;q--){
			  if (++idx[q]<candidati[q].size()) {altro=true;break;}
			  idx[q]=0;
			}
		  }
		}
	  }
	} else {
	  // un esempio: f(argomenti) [= valore atteso]
	  int nArg=(int)inizi.size()-1-(tipo=='E'?1:0);
	  bool ok=true;
	  for(int j=1;j<=nArg && ok;j++) ok=valuta(j,err);
	  if (ok) ok=chiama(nArg,err);
	  if (ok && tipo=='E') {
		if (!valuta(nArg+1,err)) ok=false;
		else {
		  obj* atteso=in.stack[in.sp];
		  obj* r=in.stack[in.sp-1];
		  obj* uguale=nullptr;
		  try {if (atteso==theNil) uguale=r==atteso?(obj*)theTrue:(obj*)theFalse; else uguale=r->eq(atteso);}
		  catch (...) {err=erroreDaEccezione(in,std::current_exception())->print();ok=false;}
		  if (ok && uguale!=theTrue) {err="expected "+atteso->print()+", got "+r->print();ok=false;}
		}
	  }
	  if (!ok) {cerr << prefisso << "test " << nomeF << " failed: " << err << endl;falliti++;}
	}
  }
  ripristina(sp0);
  in.pc=fine;
  in.stop=false;
  if (falliti) theTestFalliti++; else theTestPassati++;
}

void pcodeTest::exec(interp& in) const {
  if (!leggiOpzione || in.prg->nome!=theNomePrincipale) {in.pc=in.prg->getLabelPos(lf);return;}
  eseguiTest(in,tipo,lf);
}

void pcodeNotImpl::exec(interp& interpreter) const {
  // il dettaglio sta nel messaggio: main lo stampa con modulo e riga
  string v=value;
  throw domain_error("pcode not implemented: "+string(pcodetxt[code])+(v.empty()?"":" "+v)+" (pcode "+to_string(code)+")");
}

void pcodeToDo::exec(interp& interpreter) const {
  string v=value;
  throw domain_error("program not implemented: ToDo "+v);
}

// il tipo puo' cambiare un valore assegnato? adattaTipo cambia solo gli int e solo in base al
// tipo: se non adatta un int qualsiasi non adatta nulla, e si puo' non chiamarla
bool tipoAdattabile(const obj* tipo){
  if (adattaTipo(tipo,theIntSonda)!=(obj*)theIntSonda) return true;   // promuove un int
  vector<const obj*> cand;                                             // marca un contenitore
  candidatiContenitore(tipo,genereTipo::ARRAY,cand);
  candidatiContenitore(tipo,genereTipo::DICT,cand);
  return !cand.empty();
}

void makeProcOrFunc(interp& interpreter, int value, procObj* p, funcObj* f, obj* resultType){
  int pc;
  insieme::esclusivo e;                                    // il nome si vede prima che la funzione sia completa
  vector<int> costanti;                                    // i CONST del corpo
  //cout << "proc:" << theStringIntern.get(value) << " pc:" << interpreter.pc <<endl;
  // --- la firma (nomi, tipi, default dei parametri e risultato), che e' anche il tipo con cui la
  // procedura/funzione si aggiunge al contesto attuale
  {
	procObj* q=p!=nullptr?p:static_cast<procObj*>(f);
	procParm* pp=q->getParm();
	firmaType* ft=new firmaType(f!=nullptr,f!=nullptr?resultType:nullptr);
	q->setFirma(ft);                                        // subito: q e' bloccata, e tiene viva la firma
	ft->nascondiNomi();                                     // i nomi si vedono gia' nella stampa della funzione
	for(int j=0;j<pp->numParametri();j++){
	  int n=pp->nomeSlot(j);
	  if (j==pp->posVA || j==pp->posVD)
		ft->aggiungi(n,const_cast<obj*>(pp->tipoElementi(j)),false,j==pp->posVA?'.':'*');
	  else if (pp->eRif(j))                               // un parametro per referenza si puo' sempre omettere
		ft->aggiungi(n,pp->tipoParametro(j),true,0,true);
	  else
		ft->aggiungi(n,pp->tipoParametro(j),pp->getDefaultExp(n).first>=0);
	}
	pp->nomeProc=value;
	pp->calcolaLimite();
	interpreter.context->add(value,ft,q);
	interpreter.context->marcaCostanteNome(value);
  }
  // --- salta il codice della procedura, costruendo intanto il layout del frame:
  // i parametri nell'ordine della firma, poi i nomi dei var del corpo nell'ordine del testo
  // (il corpo non contiene altre func/proc/class, quindi il primo END* e' il suo)
  procObj* po=p!=nullptr?p:static_cast<procObj*>(f);
  procParm* pp=po->getParm();
  shared_ptr<layout> l=make_shared<layout>();
  auto aggiungiNome=[&l](int intern){
	if (l->posizioni.emplace(intern,(int)l->nomi.size()).second) {l->nomi.push_back(intern);l->flag.push_back(0);}
  };
  for(int q=0;q<pp->numParametri();q++) aggiungiNome(pp->nomeSlot(q));
  pc=interpreter.pc;
  //cout << "cerca fine proc " << pc << endl;
  const pcode* pcd=&interpreter.prg->get(pc++);
  int c=pcd->getCode();
  while (c!=P_ENDPROC && c!=P_ENDFUNC && c!=P_ABSTRACT) {
	if (c==P_VAR || c==P_VAR_STORE || c==P_CATCH || c==P_BLOCK_VAR || c==P_BLOCK_VAR_STORE)
	  aggiungiNome(pcd->getIntValue());   // pcodeVarStore risponde P_VAR: si guardano tutti e due; la variabile di un catch e' del frame
	if (c==P_CONST) costanti.push_back(pcd->getIntValue());
	if (c==P_STATE_PRE) po->protetto=true;
	if (c==P_PURE) po->pura=true;
	if (c==P_CATCH && static_cast<const pcodeCatch*>(pcd)->nascosto!=0)
	  aggiungiNome(static_cast<const pcodeCatch*>(pcd)->nascosto);       // p-code vecchio: subito dopo il nome nascosto catch.e
	pcd=&interpreter.prg->get(pc++);
	c=pcd->getCode();
  }
  if (c==P_ABSTRACT) {po->astratto=true;po->tipoA=nuovoTipoAstratta(po);}
  // le costanti si segnano gia' qui: il layout e' di tutti i frame, anche in thread diversi, e poi non cambia piu'
  for(int n:costanti) {auto i=l->posizioni.find(n);if (i!=l->posizioni.end()) l->flag[i->second]|=layout::FLAG_COSTANTE;}
  po->setLayout(l);
  // per parametri e risultato: si adatta il valore solo se il tipo lo puo' cambiare
  pp->adattabili.resize(pp->numParametri());
  for(int q=0;q<pp->numParametri();q++) pp->adattabili[q]=tipoAdattabile(pp->tipoParametro(q));
  if (f!=nullptr) f->setRisultatoAdattabile(tipoAdattabile(resultType));
  interpreter.pc=pc-1;
  //cout << "finita dichiarazione: " << p->print() << endl;
}

void pcodeProc::exec(interp& interpreter) const {
  procObj* p=new procObj(value,interpreter);
  lockgc_ptr<procObj> viva(p);
  lanciaErroreParametri();
  makeProcOrFunc(interpreter,value,p,nullptr,nullptr);
  if (interpreter.dichiarando) interpreter.stop=true;     // istanziazione di una proc generica: basta la dichiarazione
}

void pcodeFunc::exec(interp& interpreter) const {
  obj* t=interpreter.stack[interpreter.sp--];
  lockgc_ptr<obj> tipoVivo(t);
  interpreter.stack.pop_back();
  //cout << "declaring func " << t->print() << " " << theStringIntern.get(value) << "()" << endl;
  funcObj* f=new funcObj(value,interpreter,t);
  lockgc_ptr<funcObj> viva(f);
  lanciaErroreParametri();
  makeProcOrFunc(interpreter,value,nullptr,f,t);
  if (interpreter.dichiarando) interpreter.stop=true;     // istanziazione di una func generica: basta la dichiarazione
}

void pcodeClass::exec(interp& interpreter) const {
  //cout << "declaring class " << theStringIntern.get(value) << endl;
  classObj* c=new classObj(value,interpreter.context);
  // aggiunge l'oggetto al modulo (container corrente)
  interpreter.context->add(value,theNil,c); // senza tipo dichiarato, come enum e type: il valore e' la classe, non una sua istanza
  interpreter.context->marcaCostanteNome(value);           // il nome di una classe e' costante
  // salva la classe che evrrà segnata come contesto corrente dal pcode inherit, la lista delle classi da cui deriva viene valutata nel contesto corrente
  interpreter.pending_class=c;
}

bool implementsFollow(interp& interpreter){
  bool res=false,stop=false;
  int pc=interpreter.pc;
  while (!res && !stop) {
	pcodeProgram* prg=interpreter.prg;  
	const pcode& ppp=(*prg)[pc++];
	res=res||ppp.getCode()==P_IMPLEMENTS;
	stop=ppp.getCode()==P_ENDCLASS || ppp.getCode()==P_FUNC; // la fine della classe o il primo metodo terminano la ricerca dell'istruzione implements
  }
  return res;
}

// una base o una classe di conformita' deve essere una classe (un template vuole gli argomenti)
static classObj* comeClasseBase(classObj* c,obj* v){
  classObj* d=dynamic_cast<classObj*>(v);
  if (d) return d;
  erroreSeTemplate(v);
  throw domain_error("class "+c->getName()+": "+stampaTipo(v)+" is not a class");
}

void pcodeInherit::exec(interp& interpreter) const {
  //cout << "inherit " << value << endl;	
  // mette la lista delle classi da cui deriva 
  classObj* c=interpreter.pending_class;
  int i;
  for(i=0;i<value;i++){
	classObj* d=comeClasseBase(c,interpreter.stack[interpreter.sp-value+1+i]);
    c->addBaseClass(d); 
  }
  // toglie le classi dallo stack
  for(i=0;i<value;i++) interpreter.stack.pop_back();
  interpreter.sp-=value;
  // sostituisce il container corrente in modo che variabili, procedure e funzioni vengano aggiunte alla classe	
  // ATTENZIONE: deve farlo solo se non segue una IMPLEMENTS
  if (!implementsFollow(interpreter)){
    interpreter.saved_ctx=interpreter.context;
    interpreter.context=c;
  }
}

void pcodeImplements::exec(interp& interpreter) const {
  classObj* c=interpreter.pending_class;
  int i;
  for(i=0;i<value;i++){
	classObj* d=comeClasseBase(c,interpreter.stack[interpreter.sp-value+1+i]);
    c->addImplementClass(d); 
  }
  // toglie le classi dallo stack
  for(i=0;i<value;i++) interpreter.stack.pop_back();
  interpreter.sp-=value;
  // sostituisce il container corrente in modo che variabili, procedure e funzioni vengano aggiunte alla classe	
  interpreter.saved_ctx=interpreter.context;
  interpreter.context=c;
}

// --- eventi e osservatori (change eventi) ---

[[noreturn]] __attribute__((noinline,cold)) void erroreEmette(const procObj* p){
  string chi=p->getCtx()->getName();
  throw domain_error("event "+theStringIntern.get(p->nomeIntern())+" can be emitted only by "+chi);
}

void pcodeEvent::exec(interp& interpreter) const {
  eventObj* p=new eventObj(value,interpreter);
  lockgc_ptr<procObj> viva(p);
  lanciaErroreParametri();
  makeProcOrFunc(interpreter,value,p,nullptr,nullptr);
}

// l'elenco di chi osserva v: di un'istanza o di un modulo, nullptr per gli altri valori
static elencoOsservatori** elencoDi(obj* v){
  if (v==nullptr || v==(obj*)theNil) return nullptr;
  if (auto* i=dynamic_cast<instanceObj*>(v)) return &i->osservatori;
  if (auto* m=moduloDi(v)) return &m->osservatori;
  return nullptr;
}
static void collegaOsservatore(obj* osservato,obj* chi,const osservazione& o){
  static std::atomic<long> contatore{0};
  elencoOsservatori** e=elencoDi(osservato);
  if (e==nullptr) return;
  // una guardia: oggi non ci si arriva, un attributo osservato e' di una classe e gli import sono del principale
  if (theSecondario && moduloDi(osservato)) throw domain_error("only the main thread can observe the events of a module");
  if (*e==nullptr) *e=new elencoOsservatori();
  (*e)->v.push_back({++contatore,chi,o.var,o.evento,o.proc});
}
static void ricollegaOsservatore(obj* chi,const vector<osservazione>& oss,int var,obj* prima,obj* dopo){
  if (prima==dopo) return;
  if (elencoOsservatori** e=elencoDi(prima); e!=nullptr && !(theSecondario && moduloDi(prima)) && *e!=nullptr) {
	vector<legame>& v=(*e)->v;
	v.erase(std::remove_if(v.begin(),v.end(),[&](const legame& l){return l.chi==chi && l.var==var;}),v.end());
  }
  for (const osservazione& o:oss) if (o.var==var) collegaOsservatore(dopo,chi,o);
}
void moduleObj::ricollega(int intern,obj* prima,obj* dopo){ricollegaOsservatore(this,osserva,intern,prima,dopo);}
void instanceObj::ricollega(int intern,obj* prima,obj* dopo){ricollegaOsservatore(this,theClass->osserva,intern,prima,dopo);}
// una variabile osservata: il valore nuovo con le regole di sempre, poi il collegamento
__attribute__((noinline,cold)) void scriviOsservato(contextObj* c,int pos,obj* value){
  lockgc_ptr<obj> prima{c->slot(pos)};
  c->storeSlot(pos,value);
  c->ricollega(c->nomeSlot(pos),prima.get(),c->slot(pos));
}

// change eventi: EMITEVENT "-" non mette nessuno sullo stack, e l'evento controlla solo il suo pre
static thread_local bool theSoloPre=false;
// gli osservatori di un'emissione, sullo stack: quelli collegati quando comincia. Uno scollegato nel frattempo si salta
class emissioneObj: public obj {
public:
  obj* emette;
  vector<legame> v;
  size_t i=0;
  explicit emissioneObj(obj* e):emette{e}{}
  virtual void trace(Tracer& t) override {t(emette);for (legame& l:v) t(l.chi);}
  virtual string print() const override {return "<event>";}
};
pcodeEmitEvent::pcodeEmitEvent(const string& s):spcode(s){
  code=P_EMITEVENT;
  if (s[0]=='-') evento=theStringIntern.add(s.size()>2?s.substr(2):""); else label=atoi(s.c_str());
}
void pcodeEmitEvent::exec(interp& in) const {
  if (label<0) {
	obj* chi=in.context->istanzaThis();
	if (chi==nullptr) {
	  chi=in.prg->modulo;
	  if (theSecondario) throw domain_error("event "+in.prg->nome+"."+theStringIntern.get(evento)+": only the main thread can emit an event of a module");
	}
	emissioneObj* e=new emissioneObj(chi);
	in.stack.push_back(e);in.sp++;
	elencoOsservatori** o=elencoDi(chi);
	if (theSoloPre) theSoloPre=false;
	else if (o!=nullptr && *o!=nullptr) for (const legame& l:(*o)->v) if (l.evento==evento) e->v.push_back(l);
	return;
  }
  emissioneObj* e=static_cast<emissioneObj*>(in.stack[in.sp]);
  while (e->i<e->v.size()) {
	const legame l=e->v[e->i++];
	const vector<legame>& ora=(*elencoDi(e->emette))->v;
	if (std::none_of(ora.begin(),ora.end(),[&](const legame& x){return x.id==l.id;})) continue;
	obj* m;
	if (auto* i=dynamic_cast<instanceObj*>(l.chi)) m=i->classe()->legaMetodo(i->classe()->posizioneDi(l.proc),i);
	else {contextObj* c=static_cast<contextObj*>(l.chi);m=c->slot(c->posizioneDi(l.proc));}
	// il frame dell'evento ha solo i suoi parametri; uno per referenza e' la referenza, e passa com'e'
	int n=min(in.context->dimensione(),static_cast<const procObj*>(m)->getParm()->numParametri());
	in.stack.push_back(m);in.sp++;
	for (int j=0;j<n;j++) {in.stack.push_back(in.context->slot(j));in.sp++;}
	m->call(n,in);
	in.stack.pop_back();in.sp--;
	return;
  }
  in.pc=in.prg->getLabelPos(label);
}

template<class E> static void controllaFirmaOsservatore(const procObj* p,const procObj* ev,E& errore){
  const procParm *a=p->getParm(),*b=ev->getParm();
  if (a->posVA>=0 || a->posVD>=0) errore("an observer cannot have variadic parameters");
  for (int j=0;j<a->numParametri();j++) {
	string q="parameter "+theStringIntern.get(a->nomeSlot(j));
	if (j>=b->numParametri()) {
	  if (!a->eRif(j) && const_cast<procParm*>(a)->getDefaultExp(a->nomeSlot(j)).first<0) errore("the added "+q+" needs a default value");
	  continue;
	}
	if (a->eRif(j)!=b->eRif(j)) errore(q+" is "+(a->eRif(j)?"by reference":"by value")+", not "+(a->eRif(j)?"by value":"by reference"));
	const obj *ta=a->tipoParametro(j),*tb=b->tipoParametro(j);
	if (!sottotipo(tb,ta) || (a->eRif(j) && !sottotipo(ta,tb))) errore(q+" is "+nomeArgomento(ta)+", the event gives "+nomeArgomento(tb));
  }
}

// chi osserva t.evento, con t del tipo dato: il tipo e' una classe con quell'evento, e la proc ne prende i parametri
static void controllaOsservatore(const string& chi,const procObj* p,int var,const obj* tipo,int evento){
  string n=theStringIntern.get(p->nomeIntern()),v=theStringIntern.get(var),e=theStringIntern.get(evento);
  auto errore=[&](const string& m){throw domain_error(chi+": "+n+" cannot observe "+v+"."+e+": "+m);};
  classObj* c=classeDelegato(const_cast<obj*>(tipo));
  if (c==nullptr) errore("the type of "+v+" is "+nomeArgomento(tipo)+", not a class");
  int pos=c->posizioneDi(evento);
  if (pos<0 || !eEvento(c->slot(pos))) errore(c->getName()+" has no event "+e);
  const procObj* ev=static_cast<const procObj*>(c->slot(pos));
  controllaFirmaOsservatore(p,ev,errore);
}
// a fine classe: gli osservatori ereditati prima dei propri, ognuno una volta; si ricontrollano tutti, perche' il
// metodo e il tipo dell'attributo possono essere quelli di questa classe
void classObj::controllaOsservatori(){
  vector<osservazione> tutti;
  auto aggiungiO=[&](const osservazione& o){
	for (const osservazione& x:tutti) if (x.proc==o.proc && x.var==o.var && x.evento==o.evento) return;
	tutti.push_back(o);
  };
  for (classObj* b:baseClasses) for (const osservazione& o:b->osserva) aggiungiO(o);
  for (const osservazione& o:osserva) aggiungiO(o);
  osserva=tutti;
  for (const osservazione& o:osserva) {
	const procObj* p=static_cast<const procObj*>(slot(posizioneDi(o.proc)));
	int q=posizioneDi(o.var);
	if (q<0 || slot(q)!=(obj*)theNil)
	  throw domain_error("class "+getName()+": "+theStringIntern.get(o.proc)+" cannot observe "+theStringIntern.get(o.var)+"."+
	                     theStringIntern.get(o.evento)+": "+theStringIntern.get(o.var)+" is not an attribute of the class");
	controllaOsservatore("class "+getName(),p,o.var,tipoSlot(q),o.evento);
	marcaFlag(q,layout::FLAG_OSSERVATO);
  }
}

// le scritture per posizione non guardano i flag: quelle della variabile osservata passano dal nome, che da' sempre lo
// stesso risultato. Le altre variabili non pagano niente
void pcodeProgram::osservata(int nome){
  for (pcode*& p:prg) if ((p->getCode()==P_STORE_LOCAL || p->getCode()==P_STORE_MODULE) && p->getIntValue()==nome) {
	delete p;
	p=new pcodeStore(theStringIntern.get(nome));
  }
}
void osservataSessione(contextObj* m,int nome);

pcodeObserver::pcodeObserver(const string& s):spcode(s){
  code=P_OBSERVER;
  istringstream is(s);
  string a,b,c;
  is >> a >> b >> c;
  if (c.empty()) {c=b;b=a;a="";}                          // in testa al corpo
  proc=a.empty()?-1:theStringIntern.add(a);var=theStringIntern.add(b);evento=theStringIntern.add(c);
}
// il valore di v in observer v.e di una proc del modulo m; v puo' essere un modulo importato con i punti
static obj* osservatoNome(contextObj* m,int v){
  int p=m->posizioneDi(v);
  if (p>=0) return m->slot(p);
  const string t=theStringIntern.get(v);
  obj* o=m;
  for (size_t da=0;t.find('.')!=string::npos;) {
	size_t dot=t.find('.',da);
	int n=theStringIntern.add(t.substr(da,dot==string::npos?dot:dot-da));
	contextObj* c=dynamic_cast<contextObj*>(o);
	if (c==nullptr || (o!=m && dynamic_cast<cartellaObj*>(o)==nullptr) || (p=c->posizioneDi(n))<0) return nullptr;
	o=c->slot(p);
	if (dot==string::npos) return moduloDi(o);
	da=dot+1;
  }
  return nullptr;
}
// nel corpo di un osservatore, comunque lo si chiami: il pre dell'evento, con i parametri ricevuti. Non si controlla se
// l'osservato e' nil, o se il pre nomina un parametro che l'osservatore tralascia (la stessa regola e' in verify.cpp)
__attribute__((noinline)) static void preDellEvento(interp& in,int var,int evento){
  contextObj* c=in.context;
  obj* t=c->istanzaThis();
  obj* v=t!=nullptr?static_cast<instanceObj*>(t)->loadDirect(var):osservatoNome(in.prg->modulo,var);
  if (cartellaObj* k=dynamic_cast<cartellaObj*>(v)) v=k->modulo;
  if (v==nullptr || v==(obj*)theNil) return;
  auto* i=dynamic_cast<instanceObj*>(v);
  contextObj* dove=i!=nullptr?static_cast<contextObj*>(i->classe()):static_cast<contextObj*>(v);
  int pos=dove->posizioneDi(evento);
  if (pos<0) return;
  const procObj* ev=static_cast<const procObj*>(dove->slot(pos));
  int n=ev->getParm()->numParametri(),k=0;
  const pcodeProgram& p=*ev->programma();
  bool pre=false;
  for (int q=ev->inizioCorpo();p[q].getCode()!=P_ENDPROC;q++) if (p[q].getCode()==P_PRE) pre=true;
  if (!pre) return;
  int miei=0;                                              // quanti ne prende l'osservatore: i suoi PARM, prima di qui
  for (int q=in.pc;(*in.prg)[q].getCode()!=P_PROC;q--) {
	int cod=(*in.prg)[q].getCode();
	if (cod==P_PARM || cod==P_PARM_DEFAULT || cod==P_PARM_REF || cod==P_PARM_REF_DEFAULT) miei++;
  }
  miei=min(miei,n);
  for (int q=ev->inizioCorpo();p[q].getCode()!=P_PRE;q++) {
	int cod=p[q].getCode();
	if (cod==P_LOAD_LOCAL || cod==P_LOAD_REF_LOCAL) for (int j=miei;j<n;j++) if (ev->getParm()->nomeSlot(j)==p[q].getIntValue()) return;
  }
  procObj* m=i!=nullptr?new methObj(i,ev):const_cast<procObj*>(ev);
  in.stack.push_back(m);in.sp++;
  for (;k<miei;k++) {in.stack.push_back(c->slot(k));in.sp++;}
  // un parametro tralasciato resta nil anche se il suo tipo lo esclude: il pre non lo nomina
  struct guardia {decltype(tipocheckOpzione) prima=tipocheckOpzione;guardia(){theSoloPre=true;}~guardia(){theSoloPre=false;tipocheckOpzione=prima;}} g;
  if (miei<n) tipocheckOpzione=0;
  m->procObj::call(miei,in);
  in.stack.pop_back();in.sp--;
}
void pcodeObserver::exec(interp& interpreter) const {
  if (proc<0) {preDellEvento(interpreter,var,evento);return;}
  osservazione o{proc,var,evento};
  if (classObj* c=dynamic_cast<classObj*>(interpreter.context)) {c->osserva.push_back(o);return;}
  moduleObj* m=dynamic_cast<moduleObj*>(interpreter.context);
  if (m==nullptr) throw domain_error("observer is allowed only at module level and in a class body");
  const procObj* p=static_cast<const procObj*>(m->slot(m->posizioneDi(proc)));
  string n=theStringIntern.get(proc),v=theStringIntern.get(var),e=theStringIntern.get(evento),chi="module "+m->getName();
  auto errore=[&](const string& x){throw domain_error(chi+": "+n+" cannot observe "+v+"."+e+": "+x);};
  int q=m->posizioneDi(var);
  obj* chiOsserva=osservatoNome(m,var);
  if (chiOsserva==nullptr) errore(v+" is not declared");
  if (auto* mo=moduloDi(chiOsserva); mo!=nullptr && (q<0 || m->costanteSlot(q))) {   // import x: x.evento
	int k=mo->posizioneDi(evento);
	if (k<0 || !eEvento(mo->slot(k))) errore("module "+mo->getName()+" has no event "+e);
	controllaFirmaOsservatore(p,static_cast<const procObj*>(mo->slot(k)),errore);
  }
  else {
	if (m->slot(q)->procType()!=0) errore(v+" is not a variable");
	controllaOsservatore(chi,p,var,m->tipoSlot(q),evento);
	m->marcaFlag(q,layout::FLAG_OSSERVATO);
	interpreter.prg->osservata(var);
	osservataSessione(m,var);
  }
  m->osserva.push_back(o);
  collegaOsservatore(chiOsserva,m,o);
}

void pcodeEndClass::exec(interp& interpreter) const {
  classObj* c=interpreter.pending_class;
  insieme::esclusivo e;                                    // change thread-insieme: gli altri thread vedono la classe finita
  // le regole qui sotto (e i loro messaggi) sono ripetute in verify.cpp, tabellaClasse (change
  // verifica-dichiarazioni-classi): chi ne cambia una cambia anche quella
  // (firme, redef e interfacce: controllaTipiClasse, change redef-e-liskov)
  //cout << "end declaring class " << c->print() << endl;
  c->cercaCampi();                                         // prima di ereditare: solo il campi.init proprio
  if (!c->stati.empty()) c->cercaStati();                  // idem per le condizioni with.<k> (change stati-classi)
  if (!c->invariantiPropri.empty()) c->cercaInvarianti();  // idem per invariant.<k> (change invarianti)
  c->checkIstanziazioni();                                 // al piu' un'istanziazione di ogni template generico
  c->expandBaseClasses();                                  // verifica anche i conflitti di nomi con le classi base
  if (!c->ristretti.empty()) c->checkRistretti();
  c->calcolaInizializzatori();
  c->calcolaInvarianti();
  c->calcolaSenzaNil();
  c->checkNomiBloccati();                                  // nessun membro con un nome bloccato nella gerarchia
  c->checkMetodiSpeciali();                                // forma di Init/Slice/Storeslice, e le loro posizioni
  c->checkAccessori();                                     // forma e coerenza di get_X/set_X, e le loro posizioni
  if (!c->delegati.empty() || !c->basi().empty()) c->ereditaInoltri();  // change delega
  c->checkImplementClasses();
  c->calcolaVincolati();
  c->calcolaPromesse();
  if (!c->osserva.empty() || !c->basi().empty()) c->controllaOsservatori();   // change eventi
  // ripristina il contaner del modulo
  interpreter.context=interpreter.saved_ctx;
  c->inCostruzione=false;
  if (interpreter.istanziando) interpreter.stop=true;     // fine del corpo di una classe istanziata
}

void pcodeStoreResult::exec(interp& interpreter) const {
  interpreter.context->store_result(interpreter.stack[interpreter.sp]);
}

// il modulo lessicale: prg e' sempre il programma del sorgente che esegue (guardiaChiamata lo
// imposta a ogni chiamata, anche per i metodi ereditati da un altro modulo)
// v.Dict di base: i metodi built-in del tipo, letti dalle fabbriche (la tabella non si prepara)
void obj::nomiDefiniti(vector<int>& n) const {
  const char* t=nomeTipoMetodi();
  if (t==nullptr) return;
  auto it=metodiNativi().find(t);
  if (it==metodiNativi().end()) return;
  for (auto& [nome,fabbrica]:it->second.fabbriche) n.push_back(theStringIntern.add(nome));
}

void enumType::nomiDefiniti(vector<int>& n) const {
  for (const enumVal* v:valori) n.push_back(v->nomeValore());
}

// v.Dict: l'array marcato array[str] dei nomi, senza Dict e senza i nomi nascosti (con un punto),
// ognuno una volta. L'array prende il posto del valore in pila prima di riempirlo (GC)
lockgc_ptr<obj> theTipoNomi;                               // array[str], creato al primo v.Dict
void pcodeNomi::exec(interp& interpreter) const {
  if (theTipoNomi.get()==nullptr) {insieme::esclusivo e;if (theTipoNomi.get()==nullptr) theTipoNomi=new arrayType(theStrType.get());}
  static const int nomeDict=theStringIntern.add("Dict");
  vector<int> nomi;
  interpreter.stack[interpreter.sp]->nomiDefiniti(nomi);
  arrayObj* r=new arrayObj();
  r->marca(theTipoNomi.get());
  interpreter.stack[interpreter.sp]=r;
  ankerl::unordered_dense::set<int> visti;
  for (int i:nomi) {
	if (i==nomeDict || !visti.insert(i).second) continue;
	const string& t=theStringIntern.get(i);
	if (t.find('.')!=string::npos) continue;
	r->append(new strObj(t));
  }
}

void pcodeBuiltinMod::exec(interp& interpreter) const {
  interpreter.sp++;
  interpreter.stack.push_back(theBuiltIn.get());
}

[[noreturn]] static __attribute__((noinline,cold)) void erroreLetturaPura(int intern){
  throw domain_error("'"+theStringIntern.get(intern)+"' is a module variable: a pure func cannot read it");
}

void pcodePureRead::exec(interp& interpreter) const {
  contextObj* m=interpreter.prg->modulo;
  if (m==nullptr) return;
  int pos=m->posizioneDi(value);
  if (pos>=0 && !m->costanteSlot(pos)) erroreLetturaPura(value);
}

// --- func e proc native (change librerie-native) ---

void pcodeNativeArgs::exec(interp& interpreter) const {
  contextObj* c=interpreter.context;
  if (tipocheckOpzione) return;                          // gia' controllati alla chiamata
  for (int j=0;j<value;j++)
	if (!tipoCompatibile(c->tipoSlot(j),c->slot(j),&interpreter)) {
	  thePosizioneErrore.delChiamante=true;              // la riga della chiamata, come con -c
	  contextObj::checkTipoLento(c->nomeSlot(j),c->tipoSlot(j),c->slot(j));
	}
}

__attribute__((noinline,cold)) pcodeNative::pcodeNative(const string& s):spcode(s){
  code=P_NATIVE;
  size_t a=s.find(' '),b=a==string::npos?a:s.find(' ',a+1);
  if (b==string::npos) throw domain_error("invalid NATIVE: "+s);
  if (s[0]!='-') label=atoi(s.c_str());
  nome=s.substr(a+1,b-a-1);
  firma=s.substr(b+1);
  size_t h=firma.find(" #");                             // l'impronta del corpo tradotto (change traduzione-cpp)
  if (h!=string::npos) {impronta=firma.substr(h);firma.resize(h);misto=impronta.size()>2 && impronta[2]=='m';}
  // "func int! (int!, str)", "proc ()"
  size_t p=firma.find('(');
  if (p==string::npos || firma.back()!=')') throw domain_error("invalid NATIVE: "+s);
  // any (change oggetti-cpp): un tipo che vede solo un corpo misto, che prende il valore dal frame e ci
  // lascia il risultato
  auto lettera=[this](size_t i)->char {return firma.compare(i,3,"any")==0?'x':firma[i];};
  if (firma.compare(0,5,"func ")==0 && p>6 && lettera(5)!='x') {ris=firma[5];risNil=firma[p-2]!='!';}
  for (size_t i=p+1;i<firma.size() && firma[i]!=')';) {
	tipi+=lettera(i);
	i=firma.find_first_of(",)",i);
	if (firma[i]==',') i+=2;
  }
  contenitori=ris=='a' || ris=='d' || tipi.find_first_of("ad")!=string::npos;
}

// gli array e i dict di una chiamata (change contenitori-cpp): un numero per oggetto, tenuti vivi fino alla
// fine. La libreria li legge e li modifica con le funzioni di theContenitoriNativi
struct contenitoriNativi {
  vector<lockgc_ptr<obj>> oggetti;
  ankerl::unordered_dense::map<const obj*,int64_t> numeri;   // solo quando sono tanti
  string appoggio;
  exception_ptr sollevata;                               // l'errore dentro un predicato: ha gia' la sua riga e il suo valore
  int64_t numero(obj* o){
	if (oggetti.size()<=8) {for (size_t i=0;i<oggetti.size();i++) if (oggetti[i].get()==o) return (int64_t)i;}
	else {
	  if (numeri.empty()) for (size_t i=0;i<oggetti.size();i++) numeri[oggetti[i].get()]=(int64_t)i;
	  auto f=numeri.find(o);
	  if (f!=numeri.end()) return f->second;
	  numeri[o]=(int64_t)oggetti.size();
	}
	oggetti.emplace_back(o);
	return (int64_t)oggetti.size()-1;
  }
};

// l'esito di una chiamata: la libreria lo consegna con result o error, qui si copia subito
struct esitoNativo {
  cpl2_value v{};
  string testo;
  bool errore=false;
  int riga=0;                                            // > 0: un errore di un corpo tradotto (raise)
  bool conValore=false;                                  // raise(v): il valore e' in v (una str in valStr)
  string valStr;
  contenitoriNativi* cont=nullptr;                       // solo se la firma ha un array o un dict
};
extern "C" {
static void nativoRaise(void* ctx,int32_t riga,const cpl2_value* v,const char* m,int64_t n){
  esitoNativo* e=static_cast<esitoNativo*>(ctx);
  e->errore=true;
  e->riga=riga;
  e->testo.assign(m,(size_t)n);
  e->conValore=v!=nullptr;
  if (v!=nullptr) {
	e->v=*v;
	if (v->type==CPL2_STR) e->valStr.assign(v->s,(size_t)v->n);
  }
}
static void nativoRisultato(void* ctx,const cpl2_value* v){
  esitoNativo* e=static_cast<esitoNativo*>(ctx);
  e->v=*v;
  if (v->type==CPL2_STR) e->testo.assign(v->s,(size_t)v->n);
}
static void nativoErrore(void* ctx,const char* m,int64_t n){
  esitoNativo* e=static_cast<esitoNativo*>(ctx);
  e->errore=true;
  e->testo.assign(m,(size_t)n);
}
}

// l'errore di un corpo tradotto: come quello di RAISE o di un errore a runtime nel corpo cpl2
[[noreturn]] __attribute__((noinline,cold)) static void erroreTradotto(const esitoNativo& e,const string& modulo){
  lockgc_ptr<obj> v;                                     // il valore resta vivo mentre nasce l'error
  if (e.conValore) v=e.v.type==CPL2_INT?(obj*)nuovoInt(e.v.i):e.v.type==CPL2_FLOAT?(obj*)new floatObj(e.v.f):
	e.v.type==CPL2_BOOL?(e.v.i?theTrue.get():theFalse.get()):e.v.type==CPL2_STR?(obj*)new strObj(e.valStr):theNil.get();
  throw eccezioneCpl(new erroreObj(e.conValore?v.get():nullptr,e.testo,modulo,e.riga));
}

// --- array e dict al confine (change contenitori-cpp)

// il tipo di un marchio come lo legge la libreria: un with e' il suo tipo base, e le scritture si chiedono
static bool haWith(const obj* t){
  const tipo* x=t==nullptr?nullptr:t->comeTipo();
  if (x==nullptr) return false;
  switch (x->genere()) {
	case genereTipo::WITH: return true;
	case genereTipo::NOT: return haWith(static_cast<const notType*>(t)->inter());
	case genereTipo::UNIONE: return true;                  // tutte le alternative stanno nel tipo del parametro
	case genereTipo::ARRAY: case genereTipo::DICT: return haWith(elementoDi(t));
	default: return false;
  }
}
static string testoNativo(const obj* t){
  const tipo* x=t==nullptr?nullptr:t->comeTipo();
  if (x==nullptr) return stampaTipo(t);
  string s;
  const obj* b=t;
  for (;;) {                                             // sotto not, with e unioni
	genereTipo g=b->comeTipo()->genere();
	if (g==genereTipo::NOT) b=static_cast<const notType*>(b)->inter();
	else if (g==genereTipo::WITH) b=static_cast<const withType*>(b)->tipoBase();
	else if (g==genereTipo::UNIONE) b=static_cast<const orType*>(b)->alts()[0];
	else break;
	if (b==nullptr || b->comeTipo()==nullptr) return stampaTipo(t);
  }
  genereTipo g=b->comeTipo()->genere();
  if (g==genereTipo::ARRAY || g==genereTipo::DICT) s=(g==genereTipo::ARRAY?"array[":"dict[")+testoNativo(elementoDi(b))+"]";
  else s=stampaTipo(b);
  return x->ammetteNil()?s:s+"!";
}
// il tipo scritto in s, da i: "array[dict[int!]]"
static obj* tipoDaTesto(const string& s,size_t& i){
  obj* r;
  auto parola=[&](const char* p){size_t n=strlen(p);if (s.compare(i,n,p)!=0) return false;i+=n;return true;};
  if (parola("array[")) {lockgc_ptr<obj> e{tipoDaTesto(s,i)};i++;r=new arrayType(e.get());}
  else if (parola("dict[")) {lockgc_ptr<obj> e{tipoDaTesto(s,i)};i++;r=new dictType(e.get());}
  else if (parola("int")) r=theIntType.get();
  else if (parola("float")) r=theFloatType.get();
  else if (parola("bool")) r=theBoolType.get();
  else {parola("str");r=theStrType.get();}
  if (i<s.size() && s[i]=='!') {i++;lockgc_ptr<obj> e{r};r=new notType(e.get());}
  return r;
}
static ankerl::unordered_dense::map<string,lockgc_ptr<obj>> theTipiNativi;   // rilasciati in releaseSysObjs

// il testo degli ultimi marchi visti: una chiamata dopo l'altra sono quasi sempre gli stessi
struct marchioNativo {lockgc_ptr<obj> tipo;string testo;bool conWith=false;};
static thread_local marchioNativo theMarchiNativi[8];    // rilasciati in releaseSysObjs, o alla fine del thread
static thread_local int theMarcaProssima=0;

static contenitoriNativi& contDi(void* ctx){return *static_cast<esitoNativo*>(ctx)->cont;}
static arrayObj* arrDi(void* ctx,int64_t h){return static_cast<arrayObj*>(contDi(ctx).oggetti[(size_t)h].get());}
static dictObj* dizDi(void* ctx,int64_t h){return static_cast<dictObj*>(contDi(ctx).oggetti[(size_t)h].get());}
static void nativoTesto(const string& s,cpl2_value* v){v->s=s.data();v->n=(int64_t)s.size();}
static inline void versoNativo(contenitoriNativi& k,obj* o,cpl2_value* v){
  const obj* t=o->tipoDi();
  if (t==theIntType) {v->type=CPL2_INT;v->i=static_cast<const intObj*>(o)->value;}
  else if (o==theNil) v->type=CPL2_NIL;
  else if (t==theFloatType) {v->type=CPL2_FLOAT;v->f=static_cast<const floatObj*>(o)->value;}
  else if (t==theBoolType) {v->type=CPL2_BOOL;v->i=static_cast<const boolObj*>(o)->value;}
  else if (t==theStrType) {v->type=CPL2_STR;nativoTesto(static_cast<const strObj*>(o)->value,v);}
  else {
	genereTipo g=t==nullptr || t->comeTipo()==nullptr?genereTipo::BASE:t->comeTipo()->genere();
	v->type=g==genereTipo::ARRAY?CPL2_ARRAY:g==genereTipo::DICT?CPL2_DICT:CPL2_OTHER;
	// change thread-a-turno: un contenitore ceduto dentro un altro; l'errore si da' alla fine della chiamata
	if (int gu=g==genereTipo::ARRAY?static_cast<arrayObj*>(o)->guscio:g==genereTipo::DICT?static_cast<dictObj*>(o)->guscio:0) {
	  if (k.sollevata==nullptr) {try {intero(gu);} catch (...) {k.sollevata=current_exception();}}
	}
	v->i=k.numero(o);                                    // CPL2_OTHER: per text
  }
}
static inline obj* daNativo(contenitoriNativi& k,const cpl2_value& v){
  switch (v.type) {
	case CPL2_INT: return nuovoInt(v.i);
	case CPL2_FLOAT: return new floatObj(v.f);
	case CPL2_BOOL: return v.i?theTrue:theFalse;
	case CPL2_STR: return new strObj(string(v.s,(size_t)v.n));
	case CPL2_ARRAY: case CPL2_DICT: return k.oggetti[(size_t)v.i].get();
	default: return theNil;
  }
}
extern "C" {
static int32_t contInfo(void* ctx,int64_t h,cpl2_value* t){
  contenitoriNativi& k=contDi(ctx);
  obj* o=k.oggetti[(size_t)h].get();
  const obj* m=o->tipoDi();
  bool array=m->comeTipo()->genere()==genereTipo::ARRAY;
  const obj* marchio=array?static_cast<arrayObj*>(o)->marchio:static_cast<dictObj*>(o)->marchio;
  int32_t f=(array?static_cast<arrayObj*>(o)->congelato:static_cast<dictObj*>(o)->congelato)?CPL2_CONSTANT:0;
  t->type=CPL2_STR;t->s="";t->n=0;
  if (marchio==nullptr) return f;
  marchioNativo* e=nullptr;
  for (marchioNativo& x:theMarchiNativi) if (x.tipo.get()==marchio) e=&x;
  if (e==nullptr) {
	e=&theMarchiNativi[theMarcaProssima];
	theMarcaProssima=(theMarcaProssima+1)%8;
	e->tipo=const_cast<obj*>(marchio);
	e->testo=testoNativo(marchio);
	e->conWith=haWith(marchio);
  }
  nativoTesto(e->testo,t);
  return e->conWith?f|CPL2_CHECKED:f;
}
static int64_t contCreate(void* ctx,const char* type,int64_t n){
  contenitoriNativi& k=contDi(ctx);
  string s(type,(size_t)n);
  obj* t=nullptr;
  if (s.back()==']') {
	auto f=theTipiNativi.find(s);
	if (f==theTipiNativi.end()) {size_t i=0;lockgc_ptr<obj> x{tipoDaTesto(s,i)};f=theTipiNativi.emplace(s,x).first;}
	t=f->second.get();
  }
  if (s[0]=='a') {arrayObj* a=new arrayObj();if (t!=nullptr) a->marca(t);return k.numero(a);}
  dictObj* d=new dictObj();
  if (t!=nullptr) d->marca(t);
  return k.numero(d);
}
static int64_t contLength(void* ctx,int64_t h){
  obj* o=contDi(ctx).oggetti[(size_t)h].get();
  return o->tipoDi()->comeTipo()->genere()==genereTipo::ARRAY?(int64_t)static_cast<arrayObj*>(o)->a.size():(int64_t)static_cast<dictObj*>(o)->len();
}
static void contRead(void* ctx,int64_t h,int64_t from,int64_t n,cpl2_value* out){
  contenitoriNativi& k=contDi(ctx);
  obj* const* a=arrDi(ctx,h)->a.data()+from;
  for (int64_t i=0;i<n;i++) versoNativo(k,a[i],&out[i]);
}
static void contWrite(void* ctx,int64_t h,int64_t from,int64_t n,const cpl2_value* v){
  contenitoriNativi& k=contDi(ctx);
  obj** a=arrDi(ctx,h)->a.data()+from;
  for (int64_t i=0;i<n;i++) a[i]=daNativo(k,v[i]);
}
static void contResize(void* ctx,int64_t h,int64_t n){arrDi(ctx,h)->a.resize((size_t)n,theNil);}
static int32_t contFind(void* ctx,int64_t h,const char* key,int64_t n,cpl2_value* out){
  obj* o=dizDi(ctx,h)->trova(string(key,(size_t)n));
  if (o==nullptr) return 0;
  versoNativo(contDi(ctx),o,out);
  return 1;
}
static void contStore(void* ctx,int64_t h,const char* key,int64_t n,const cpl2_value* v){
  dictObj* d=dizDi(ctx,h);
  obj* o=daNativo(contDi(ctx),*v);
  d->storekey(string(key,(size_t)n),o);
}
static int32_t contErase(void* ctx,int64_t h,const char* key,int64_t n){return dizDi(ctx,h)->cancella(string(key,(size_t)n));}
static void contClear(void* ctx,int64_t h){dizDi(ctx,h)->svuota();}
static void contKey(void* ctx,int64_t h,int64_t i,cpl2_value* out){out->type=CPL2_STR;nativoTesto((dizDi(ctx,h)->elementi().begin()+i)->first,out);}
static void contText(void* ctx,const cpl2_value* v,cpl2_value* out){
  contenitoriNativi& k=contDi(ctx);
  k.appoggio=(v->type==CPL2_OTHER?k.oggetti[(size_t)v->i].get():daNativo(k,*v))->print();
  out->type=CPL2_STR;
  nativoTesto(k.appoggio,out);
}
static int64_t contClone(void* ctx,int64_t h){
  contenitoriNativi& k=contDi(ctx);
  copiaProfonda cp;                                      // tiene viva la copia finche' numero() la prende
  lockgc_ptr<obj> o{cp.copia(k.oggetti[(size_t)h].get())};
  return k.numero(o.get());
}
// una scrittura in un contenitore con elementi di un tipo con with: il predicato, solo con --typecheck
static int32_t contCheck(void* ctx,int64_t h,const cpl2_value* v,cpl2_value* m){
  contenitoriNativi& k=contDi(ctx);
  try {
	lockgc_ptr<obj> o{daNativo(k,*v)};
	obj* c=k.oggetti[(size_t)h].get();
	if (c->tipoDi()->comeTipo()->genere()==genereTipo::ARRAY) static_cast<arrayObj*>(c)->elemento(o.get());
	else static_cast<dictObj*>(c)->elemento(o.get());
	return 1;
  } catch (const exception& e) {
	k.appoggio=e.what();
	if (thePosizioneErrore.presa) k.sollevata=current_exception();
  }
  m->type=CPL2_STR;
  nativoTesto(k.appoggio,m);
  return 0;
}
}
static const cpl2_containers theContenitoriNativi={contInfo,contCreate,contLength,contRead,contWrite,contResize,contFind,
  contStore,contErase,contClear,contKey,contText,contClone,contCheck};

#include "oggetti.cpp"
#include "turni.cpp"              // i thread (change thread-a-turno)

void pcodeNative::exec(interp& interpreter) const {
  if (theSecondario) testaFinita(interpreter);
  if (__builtin_expect(avvia,0) && ownInCorso()) return; // il corpo cpl2, che da' l'errore al suo posto
  if (funzione!=nullptr && misto) {eseguiMisto(interpreter);return;}
  if (funzione!=nullptr && contenitori) {
	contenitoriNativi k;
	esegui(interpreter,&k);
  } else esegui(interpreter,nullptr);
}

inline void pcodeNative::esegui(interp& interpreter,contenitoriNativi* cont) const {
  if (funzione==nullptr) {
	if (label>=0) return;                                // il corpo cpl2 di riserva
	throw domain_error("native '"+nome+"' is not available");
  }
  contextObj* c=interpreter.context;
  int n=(int)tipi.size();
  cpl2_value pochi[8];                                   // non azzerati: di ognuno si scrive il tipo e il suo valore
  vector<cpl2_value> molti;
  cpl2_value* a=pochi;
  if (n>8) {molti.resize(n);a=molti.data();}
  argomenti(c,n,a,cont);
  esitoNativo e;
  e.cont=cont;
  // una libreria della versione 1 vede solo la base della base, una della 2 solo la base
  cpl2_call3 chiamata{{{&e,nativoRisultato,nativoErrore},nativoRaise},&theContenitoriNativi};
  if (aMano!=nullptr && theSosta.enter!=nullptr) {
	theSosta.enter(aMano);
	funzione->call(&chiamata.base.base,a);
	theSosta.leave(aMano);
	fineAMano();
  }
  else funzione->call(&chiamata.base.base,a);
  if (cont!=nullptr && cont->sollevata!=nullptr) rethrow_exception(cont->sollevata);
  if (e.errore) {
	if (e.riga>0) erroreTradotto(e,interpreter.prg->nome);
	throw domain_error(e.testo);
  }
  risultato(c,e,cont);
  if (label>=0) interpreter.pc=interpreter.prg->getLabelPos(label);
}

// un corpo misto (change oggetti-cpp): la libreria riceve anche gli oggetti dell'interprete
__attribute__((noinline)) void pcodeNative::eseguiMisto(interp& interpreter) const {
  contextObj* c=interpreter.context;
  int n=(int)tipi.size();
  cpl2_value pochi[8];
  vector<cpl2_value> molti;
  cpl2_value* a=pochi;
  if (n>8) {molti.resize((size_t)n);a=molti.data();}
  argomenti(c,n,a,nullptr);
  esitoMisto e;
  e.in=&interpreter;
  e.pcs=&pcs;
  e.context=c;
  e.prg=interpreter.prg;
  const int pc=interpreter.pc;
  generatorObj* g=generatore?theGeneratore:nullptr;      // change generatori-in-cpp
  e.base=g!=nullptr?g->base:interpreter.sp;
  cpl2_call5 chiamata{{{{{static_cast<esitoNativo*>(&e),nativoRisultato,nativoErrore},nativoRaise},&theContenitoriNativi},&theOggettiNativi},
	                  g!=nullptr?&g->stato:nullptr,g!=nullptr?&g->distruggi:nullptr};
  funzione->call(&chiamata.base.base.base.base,a);
  if (theSecondario && dafermare()) throw filoFermato{};   // un catch tradotto l'ha preso (change thread-a-turno)
  if (e.sollevata!=nullptr) rethrow_exception(e.sollevata);
  if (e.errore) {
	if (e.riga>0) erroreTradotto(e,interpreter.prg->nome);
	throw domain_error(e.testo);
  }
  if (g!=nullptr && g->ceduto) {interpreter.pc=pc-1;return;} // uno yield: la prossima ripresa ricomincia da NATIVE
  risultato(c,e,nullptr);
  interpreter.pc=interpreter.prg->getLabelPos(label);
}

inline void pcodeNative::argomenti(contextObj* c,int n,cpl2_value* a,contenitoriNativi* cont) const {
  for (int j=0;j<n;j++) {
	const obj* v=c->slot(j);
	a[j].type=CPL2_NIL;
	if (v==theNil || tipi[j]=='x') continue;
	const obj* t=v->tipoDi();
	if (tipi[j]=='i' && t==theIntType) {a[j].type=CPL2_INT;a[j].i=static_cast<const intObj*>(v)->value;}
	else if (tipi[j]=='f' && t==theFloatType) {a[j].type=CPL2_FLOAT;a[j].f=static_cast<const floatObj*>(v)->value;}
	else if (tipi[j]=='b' && t==theBoolType) {a[j].type=CPL2_BOOL;a[j].i=static_cast<const boolObj*>(v)->value;}
	else if (tipi[j]=='s' && t==theStrType) {
	  const string& s=static_cast<const strObj*>(v)->value;   // il frame tiene viva la stringa per tutta la chiamata
	  a[j].type=CPL2_STR;a[j].s=s.data();a[j].n=(int64_t)s.size();
	} else if (cont!=nullptr && (tipi[j]=='a' || tipi[j]=='d')) versoNativo(*cont,c->slot(j),&a[j]);
	else if (misto && (tipi[j]=='a' || tipi[j]=='d')) continue;   // un corpo misto li prende dal frame
	else throw domain_error("native '"+nome+"': invalid argument "+v->print());
  }
}
inline void pcodeNative::risultato(contextObj* c,const esitoNativo& e,contenitoriNativi* cont) const {
  // un corpo tradotto che finisce con result nil: resta non assegnato, come in cpl2, e lo controlla la fine
  // della func (con -c), alla riga dell'end
  if (ris!=0 && (impronta.empty() || e.v.type!=CPL2_NIL)) {
	obj* r=nullptr;
	if (e.v.type==CPL2_NIL && risNil) r=theNil;
	else if (e.v.type==CPL2_INT && ris=='i') r=nuovoInt(e.v.i);
	else if (e.v.type==CPL2_FLOAT && ris=='f') r=new floatObj(e.v.f);
	else if (e.v.type==CPL2_BOOL && ris=='b') r=e.v.i?theTrue:theFalse;
	else if (e.v.type==CPL2_STR && ris=='s') r=new strObj(e.testo);
	else if (cont!=nullptr && ((e.v.type==CPL2_ARRAY && ris=='a') || (e.v.type==CPL2_DICT && ris=='d'))) r=cont->oggetti[(size_t)e.v.i].get();
	if (r==nullptr) throw domain_error("native '"+nome+"': the library returned a value of another type");
	c->store_result(r);
  }
}

void pcodeThisModule::exec(interp& interpreter) const {
  contextObj* m=interpreter.prg->modulo;
  if (m==nullptr) throw domain_error("thismodule: the program does not belong to a module");
  interpreter.sp++;
  interpreter.stack.push_back(m);
}

pcodeLoadInherited::pcodeLoadInherited(const string& s):spcode(s){
  code=P_LOAD_INHERITED;
  size_t sp=s.find(' ');
  size_t sp2=s.find(' ',sp+1);
  classe=theStringIntern.add(s.substr(0,sp));
  metodo=theStringIntern.add(s.substr(sp+1,sp2==string::npos?string::npos:sp2-sp-1));
  if (sp2!=string::npos) base=atoi(s.c_str()+sp2+1);
}

// inherited: la classe si cerca nel modulo del sorgente (lessicale, come THISMODULE; i nomi di
// classe sono costanti), l'istanza nel frame del metodo
void pcodeLoadInherited::exec(interp& interpreter) const {
  contextObj* m=interpreter.prg->modulo;
  obj* i=interpreter.context->istanzaThis();
  if (m==nullptr || i==nullptr) throw domain_error("inherited: not inside a method");
  int pos=m->posizioneDi(classe);
  classObj* c=pos<0?nullptr:dynamic_cast<classObj*>(m->slot(pos));
  if (c==nullptr && pos>=0) {              // un metodo di una classe generica: la sua istanziazione
	templateObj* t=dynamic_cast<templateObj*>(m->slot(pos));
	if (t) c=classeDelTemplate(static_cast<instanceObj*>(i)->classe(),t,metodo);
  }
  if (c==nullptr) throw domain_error("inherited: class "+theStringIntern.get(classe)+" not found");
  obj* r=new inheritedObj(static_cast<instanceObj*>(i),c,metodo,base);
  interpreter.sp++;
  interpreter.stack.push_back(r);
}

// --- stati delle classi (change stati-classi) ---

pcodeClassWith::pcodeClassWith(const string& s):spcode(s){
  code=P_CLASS_WITH;
  char nm[256]="";
  int letti=sscanf(s.c_str(),"%d %d %d %255s",&k,&padre,&riga,nm);
  if (letti==4) nome=theStringIntern.add(nm);
}

void pcodeClassWith::exec(interp& interpreter) const {
  classObj* c=dynamic_cast<classObj*>(interpreter.context);
  if (c==nullptr || !c->inCostruzione) throw domain_error("with: not inside a class body");
  classObj::stato& st=c->stati[k];
  st.padre=padre;st.riga=riga;st.nome=nome;
  if (nome<0) return;
  c->add(nome,theNil,new statoType(c,k));                  // senza tipo dichiarato, come enum e type
  c->marcaCostanteNome(nome);
}

pcodeGuard::pcodeGuard(const string& s):spcode(s){
  code=P_GUARD;
  size_t i=s.find(' ');
  k=atoi(s.c_str());
  while (i!=string::npos && i<s.size()) {
	size_t j=s.find(' ',i+1);
	string n=s.substr(i+1,j==string::npos?string::npos:j-i-1);
	if (!n.empty()) nomi.push_back(theStringIntern.add(n));
	i=j;
  }
}

void pcodeGuard::exec(interp& interpreter) const {
  classObj* c=dynamic_cast<classObj*>(interpreter.context);
  if (c==nullptr || !c->inCostruzione) throw domain_error("with: not inside a class body");
  for(int n:nomi){
	int p=c->posizioneDi(n);
	if (p<0) throw out_of_range(theStringIntern.get(n)+" name not found");
	c->marcaFlag(p,layout::FLAG_GUARDATO);
	c->guardie[n]=k;
  }
}

pcodeStatePre::pcodeStatePre(const string& s):spcode(s){
  code=P_STATE_PRE;
  char cl[256]="",me[256]="";
  k=0;
  sscanf(s.c_str(),"%255s %d %255s",cl,&k,me);
  classe=theStringIntern.add(cl);
  metodo=theStringIntern.add(me);
}

// la classe come per inherited (lessicale, il template risolto sull'istanza), l'istanza del frame
void pcodeStatePre::exec(interp& interpreter) const {
  if (spento) return;
  contextObj* m=interpreter.prg->modulo;
  obj* i=interpreter.context->istanzaThis();
  if (m==nullptr || i==nullptr) throw domain_error("with: not inside a method");
  int pos=m->posizioneDi(classe);
  classObj* c=pos<0?nullptr:dynamic_cast<classObj*>(m->slot(pos));
  if (c==nullptr && pos>=0) {
	templateObj* t=dynamic_cast<templateObj*>(m->slot(pos));
	if (t) c=classeDelTemplate(static_cast<instanceObj*>(i)->classe(),t,metodo);
  }
  if (c==nullptr) throw domain_error("with: class "+theStringIntern.get(classe)+" not found");
  int f=c->statoVale(k,static_cast<instanceObj*>(i),interpreter);
  if (f!=0) throw domain_error(theStringIntern.get(metodo)+": the instance is not in "+c->descriviStato(f));
}

// --- classi generiche (change classi-generiche) ---

pcodeGenericClass::pcodeGenericClass(const string& s):spcode(s){
  code=P_GENERIC_CLASS;
  size_t p=s.find(' ');
  nome=theStringIntern.add(s.substr(0,p));
  while (p!=string::npos) {
	size_t q=s.find(' ',p+1);
	string par=s.substr(p+1,q==string::npos?string::npos:q-p-1);
	size_t d=par.find_first_of(":=");                      // "T:k", o "dim=1" per un parametro valore
	parametri.push_back(theStringIntern.add(par.substr(0,d)));
	nVincoli.push_back(d==string::npos?0:atoi(par.c_str()+d+1));
	valore.push_back(d!=string::npos && par[d]=='=');
	p=q;
  }
}

// i vincoli di un template alla dichiarazione (change controlli-vincoli, D1): un template, un valore
// che non e' un tipo o un tipo with non si soddisfano mai; si guarda anche dentro unioni e T!
__attribute__((noinline)) static void controllaVincolo(const templateObj* t,const obj* v){
  if (v==(obj*)theNil) return;                             // any: ogni argomento ci sta
  if (const templateObj* g=dynamic_cast<const templateObj*>(v)) g->erroreGenerico();
  const tipo* tp=v->comeTipo();
  if (tp==nullptr) throw domain_error(string(t->parola())+" "+t->nomeLungo()+": "+v->print()+" is not a type");
  switch (tp->genere()) {
	case genereTipo::WITH: throw domain_error(string(t->parola())+" "+t->nomeLungo()+": a with type cannot be a constraint");
	case genereTipo::NOT: controllaVincolo(t,static_cast<const notType*>(v)->inter()); return;
	case genereTipo::UNIONE: for(const obj* a:static_cast<const orType*>(v)->alts()) controllaVincolo(t,a); return;
	default: return;
  }
}
// il tipo di un parametro valore (change parametri-valore): immutabile e con un'uguaglianza
// affidabile, anche dentro T!, unioni e with
static bool tipoValoreAmmesso(const obj* v){
  if (v==(obj*)theNil) return false;                       // any
  if (v==theIntType.get() || v==theStrType.get() || v==theBoolType.get() || v==theDateType.get() ||
      v==theDateTimeType.get() || v==theClockTimeType.get()) return true;
  const tipo* tp=v->comeTipo();
  if (tp==nullptr) return false;
  switch (tp->genere()) {
	case genereTipo::ENUM: return true;
	case genereTipo::NOT: return tipoValoreAmmesso(static_cast<const notType*>(v)->inter());
	case genereTipo::WITH: return tipoValoreAmmesso(static_cast<const withType*>(v)->tipoBase());
	case genereTipo::UNIONE:
	  for(const obj* a:static_cast<const orType*>(v)->alts()) if (!tipoValoreAmmesso(a)) return false;
	  return true;
	default: return false;
  }
}
static void controllaVincoli(const templateObj* t){
  for(auto& vv:t->vincoli) for(obj* v:vv) controllaVincolo(t,v);
  for(obj* v:t->tipiValore) {
	if (v==nullptr || tipoValoreAmmesso(v)) continue;
	if (const templateObj* g=dynamic_cast<const templateObj*>(v)) g->erroreGenerico();
	if (v!=(obj*)theNil && v->comeTipo()==nullptr) throw domain_error(string(t->parola())+" "+t->nomeLungo()+": "+v->print()+" is not a type");
	throw domain_error(string(t->parola())+" "+t->nomeLungo()+": "+nomeArgomento(v)+" cannot be the type of a value parameter");
  }
}

// i vincoli e i tipi dei parametri valore sulla pila, parametro per parametro: il template li
// prende prima di toglierli; restituisce quanti oggetti togliere
static int prendiParametri(templateObj* t,const vector<int>& nVincoli,const vector<char>& valore,interp& interpreter){
  int tot=0;
  for(int k:nVincoli) tot+=k;
  int base=interpreter.sp-tot+1;
  for(size_t i=0;i<nVincoli.size();i++) {
	vector<obj*> v;
	obj* tv=nullptr;
	if (valore[i]) tv=interpreter.stack[base++];
	else for(int k=0;k<nVincoli[i];k++) v.push_back(interpreter.stack[base++]);
	t->vincoli.push_back(v);
	t->tipiValore.push_back(tv);
  }
  return tot;
}

void pcodeGenericClass::exec(interp& interpreter) const {
  templateObj* t=new templateObj();
  t->nome=nome;
  t->parametri=parametri;
  t->prg=interpreter.prg;
  t->inizio=interpreter.pc+1;
  t->modulo=interpreter.context;
  int tot=prendiParametri(t,nVincoli,valore,interpreter);   // vincoli e tipi dei parametri valore
  controllaVincoli(t);                                     // prima di dichiarare il nome
  interpreter.context->add(nome,theNil,t);                 // senza tipo dichiarato, come una classe
  interpreter.context->marcaCostanteNome(nome);
  for(int k=0;k<tot;k++) interpreter.stack.pop_back();
  interpreter.sp-=tot;
  // salta il corpo: le classi non si annidano, il primo ENDCLASS e' il suo
  int e=interpreter.pc+1,n=interpreter.prg->size();
  while (e<n && (*interpreter.prg)[e].getCode()!=P_ENDCLASS) e++;
  if (e>=n) throw domain_error("GENERIC_CLASS without ENDCLASS");
  interpreter.pc=e;                                        // il pc++ di run() va dopo ENDCLASS
}

pcodeGenericFunc::pcodeGenericFunc(const string& s):spcode(s){
  code=P_GENERIC_FUNC;
  size_t p=0;
  while (p<s.size()) {
	size_t q=s.find(' ',p);
	string par=s.substr(p,q==string::npos?string::npos:q-p);
	size_t d=par.find_first_of(":=");                      // "T:k", o "n=1" per un parametro valore
	parametri.push_back(theStringIntern.add(par.substr(0,d)));
	nVincoli.push_back(d==string::npos?0:atoi(par.c_str()+d+1));
	valore.push_back(d!=string::npos && par[d]=='=');
	p=q==string::npos?s.size():q+1;
  }
}

void pcodeGenericFunc::exec(interp& interpreter) const {
  // il FUNC/PROC che segue (il tipo del risultato non ne contiene: le firme usano FUNC_TYPE/PROC_TYPE)
  // e la sua fine (i corpi non contengono altre funzioni)
  pcodeProgram& prg=*interpreter.prg;
  int n=prg.size(),d=interpreter.pc+1;
  while (d<n && prg[d].getCode()!=P_FUNC && prg[d].getCode()!=P_PROC) d++;
  if (d>=n) throw domain_error("GENERIC_FUNC without FUNC or PROC");
  bool func=prg[d].getCode()==P_FUNC;
  int e=d+1;
  while (e<n && prg[e].getCode()!=(func?P_ENDFUNC:P_ENDPROC) && prg[e].getCode()!=P_ABSTRACT) e++;   // ABSTRACT: una generica astratta
  if (e>=n) throw domain_error("GENERIC_FUNC without ENDFUNC or ENDPROC");
  templateObj* t=new templateObj();
  t->genere=func?templateObj::FUNZIONE:templateObj::PROCEDURA;
  t->metodo=dynamic_cast<classObj*>(interpreter.context)!=nullptr;   // nel corpo di una classe: un metodo generico
  t->nome=prg[d].getIntValue();
  for(int q=d+1;q<e;q++) if (prg[q].getCode()==P_PURE) {t->pura=true;break;}   // i corpi non contengono altre funzioni
  t->parametri=parametri;
  t->prg=interpreter.prg;
  t->inizio=interpreter.pc+1;
  t->modulo=interpreter.context;
  int tot=prendiParametri(t,nVincoli,valore,interpreter);   // vincoli e tipi dei parametri valore
  controllaVincoli(t);                                     // prima di dichiarare il nome
  interpreter.context->add(t->nome,theNil,t);              // senza tipo dichiarato, come una classe
  interpreter.context->marcaCostanteNome(t->nome);
  for(int k=0;k<tot;k++) interpreter.stack.pop_back();
  interpreter.sp-=tot;
  interpreter.pc=e;                                        // il pc++ di run() va dopo ENDFUNC/ENDPROC
}

// GENERIC_INST n, e MULTISLICE n su un template: [g, a1..an] -> l'istanziazione
static void istanziaInPila(interp& interpreter,int n){
  obj* g=interpreter.stack[interpreter.sp-n];
  if (g==theCanaleNome.get()) {                            // change canali
	if (n!=1) throw domain_error("channel takes 1 type arguments, got "+to_string(n));
	obj* c=g->slice(interpreter.stack[interpreter.sp]);
	interpreter.stack.pop_back();
	interpreter.stack[--interpreter.sp]=c;
	return;
  }
  templateObj* t=dynamic_cast<templateObj*>(g);
  templateLegato* tl=t?nullptr:dynamic_cast<templateLegato*>(g);
  if (t==nullptr && tl==nullptr) {
	classObj* c=dynamic_cast<classObj*>(g);
	if (c) throw domain_error("class "+c->getName()+" is not generic");
	procObj* f=dynamic_cast<procObj*>(g);
	if (f) throw domain_error(string(dynamic_cast<funcObj*>(g)?"func ":"proc ")+f->getName()+" is not generic");
	throw domain_error(g->print()+" is not generic");
  }
  vector<obj*> argomenti(interpreter.stack.begin()+interpreter.sp-n+1,interpreter.stack.begin()+interpreter.sp+1);
  obj* c=tl?tl->istanzia(argomenti):t->istanziaValore(argomenti);  // template e argomenti restano in pila: il GC li vede
  for(int k=0;k<n;k++) interpreter.stack.pop_back();
  interpreter.sp-=n;
  interpreter.stack[interpreter.sp]=c;
}

void pcodeGenericInst::exec(interp& interpreter) const {istanziaInPila(interpreter,value);}

// MULTISLICE n (change indici-multipli): un template (o una classe/func, per il messaggio "is not
// generic" di sempre) si istanzia come GENERIC_INST; ogni altro valore si indicizza con n indici.
// Contenitore e indici restano sullo stack durante la chiamata (il GC li vede)
void pcodeMultiSlice::exec(interp& interpreter) const {
  int n=value;
  obj* g=interpreter.stack[interpreter.sp-n];
  if (dynamic_cast<templateObj*>(g) || dynamic_cast<templateLegato*>(g) || dynamic_cast<classObj*>(g) || dynamic_cast<procObj*>(g) || g==theCanaleNome.get()) {
	istanziaInPila(interpreter,n);
	return;
  }
  vector<obj*> idx(interpreter.stack.begin()+interpreter.sp-n+1,interpreter.stack.begin()+interpreter.sp+1);
  obj* r=g->multislice(idx);
  for(int k=0;k<n;k++) interpreter.stack.pop_back();
  interpreter.sp-=n;
  interpreter.stack[interpreter.sp]=r;
}

// MULTISTORESLICE n: [r, i1..in, v] -> v
void pcodeMultiStoreSlice::exec(interp& interpreter) const {
  int n=value;
  obj* v=interpreter.stack[interpreter.sp];
  obj* g=interpreter.stack[interpreter.sp-n-1];
  vector<obj*> idx(interpreter.stack.begin()+interpreter.sp-n,interpreter.stack.begin()+interpreter.sp);
  g->multistoreslice(idx,v);
  for(int k=0;k<=n;k++) interpreter.stack.pop_back();
  interpreter.sp-=n+1;
  interpreter.stack[interpreter.sp]=v;
}

// la catena: r[i1][i2]...; ogni valore intermedio resta bloccato (puo' essere il risultato nuovo di
// uno Slice di un'istanza, che nessuno tiene)
obj* obj::multislice(const vector<obj*>& idx){
  lockgc_ptr<obj> x{this};
  for (obj* i:idx) x=x.get()->slice(i);
  return x.get();
}
void obj::multistoreslice(const vector<obj*>& idx,obj* value){
  lockgc_ptr<obj> x{this};
  for (size_t k=0;k+1<idx.size();k++) x=x.get()->slice(idx[k]);
  x.get()->storeslice(idx.back(),value);
}

pcodeLoadPartipo::pcodeLoadPartipo(const string& s):spcode(s){
  code=P_LOAD_PARTIPO;
  size_t p=s.find(' ');
  if (p==string::npos) {classe=-1;parametro=theStringIntern.add(s);return;}  // "U": parametro di un metodo generico
  classe=theStringIntern.add(s.substr(0,p));
  parametro=theStringIntern.add(s.substr(p+1));
}

// senza istanza (i tipi dei parametri di un metodo, valutati mentre gira il corpo della classe
// istanziata) T si legge per nome; in un metodo e' quello della classe in cui e' scritto, trovata
// come in inherited: il template per nome nel modulo, poi la sua istanziazione nella gerarchia
void pcodeLoadPartipo::exec(interp& interpreter) const {
  obj* r;
  if (classe<0) {                                         // U di un metodo generico: il primo contesto dei parametri risalendo
	contextObj* c=interpreter.context;
	while (c!=nullptr && !c->trasparente()) c=c->getSuperlevel();
	int pos=c?c->posizioneDi(parametro):-1;
	if (pos<0) throw domain_error(theStringIntern.get(parametro)+": type parameter not found");
	interpreter.sp++;
	interpreter.stack.push_back(c->slot(pos));
	return;
  }
  obj* i=interpreter.context->istanzaThis();
  if (i==nullptr) r=interpreter.context->load(parametro);
  else {
	contextObj* m=interpreter.prg->modulo;
	int pos=m?m->posizioneDi(classe):-1;
	templateObj* t=pos<0?nullptr:dynamic_cast<templateObj*>(m->slot(pos));
	if (t==nullptr) r=interpreter.context->load(parametro);   // non un template (p-code scritto a mano)
	else {
	  classObj* c=classeDelTemplate(static_cast<instanceObj*>(i)->classe(),t,parametro);
	  r=c->slot(c->posizioneDi(parametro));
	}
  }
  interpreter.sp++;
  interpreter.stack.push_back(r);
}

// this in un metodo: l'istanza del frame del metodo (il compilatore emette THIS solo nei metodi)
void pcodeThis::exec(interp& interpreter) const {
  obj* i=interpreter.context->istanzaThis();
  if (i==nullptr) throw domain_error("this: not inside a method");
  interpreter.sp++;
  interpreter.stack.push_back(i);
}

// ------------------------------------------------
#define ANKERL_NANOBENCH_IMPLEMENT
#include "nanobench.h"

void test_cc(){
  pcodeProgram prg;	
  contextObj* ctx=new contextObj();
  interp intp(ctx,&prg);
  theStringIntern.add("i");

  prg.add(new pcodeIntType());     // 0: INT_TYPE
  prg.add(new pcodeVar("i"));      // 1: VAR i
  prg.add(new pcodePop());         // 2: POP
  prg.add(new pcodeIntConst(0));   // 3: INT_CONST 0
  prg.add(new pcodeStore("i"));    // 4: STORE i
  prg.add(new pcodePop());         // 5: POP 
  prg.add(new pcodeLabel(3));      // 6: LABEL 3
  prg.add(new pcodeLoad("i"));     // 7: LOAD i
  prg.add(new pcodeIntConst(1000000)); // 8: INT_CONST 1000000
  prg.add(new pcodeLt());          // 9: LT 
  prg.add(new pcodeIfFalse(4));    //10: IF_FALSE 4
  prg.add(new pcodeLoad("i"));     //11: LOAD i
  prg.add(new pcodeIntConst(1));   //12: INT_CONST 1
  prg.add(new pcodePlus());        //13: PLUS 
  prg.add(new pcodeStore("i"));    //14: STORE i
  prg.add(new pcodePop());         //15: POP 
  prg.add(new pcodeGoto(3));       //16: GOTO 3
  prg.add(new pcodeLabel(4));      //17: LABEL 4
  prg.add(new pcodeLoad("i"));
  prg.add(new pcodePrint(1));
  prg.add(new pcodePCodeEnd(9));
  
  lockgc_ptr<intObj> c_1(new intObj(1));
  lockgc_ptr<intObj> c_10000000(new intObj(10000000));
      
  // esecuzione
  prg[0].exec(intp);                                      // int type
  //obj* i;                              //prg.get(1)->exec(intp); // var i
  lockgc_ptr<obj> i;                   // ATTENZIONE: solo così sono sicuro di tenere i valori dal GC!
  intp.stack.pop_back();intp.sp--;     //prg.get(2)->exec(intp); // pop
  prg[3].exec(intp);                                      // int const 0
  i=intp.stack[intp.sp];               //prg.get(4)->exec(intp); // store i
  intp.stack.pop_back();intp.sp--;     //prg.get(5)->exec(intp); // pop
  label3:                                                     // label 3
  intp.stack.push_back(i);intp.sp++;   //prg.get(7)->exec(intp); // load i
  intp.stack.push_back(c_10000000); intp.sp++; //prg.get(8)->exec(intp);  // int const 1000000
  
  //prg[9].exec(intp);                                      // lt
  intp.stack[intp.sp-1]=intp.stack[intp.sp-1]->lt(intp.stack[intp.sp]);
  intp.stack.pop_back();
  intp.sp--;
  
  //if false 4
  bool t=intp.stack[intp.sp--]==theFalse;
  intp.stack.pop_back();
  if (t) goto label4;  
  
  intp.stack.push_back(i);intp.sp++;  //prg.get(11)->exec(intp); // load i
  intp.stack.push_back(c_1);intp.sp++;//prg.get(12)->exec(intp); // int const 1
  
  //prg[13].exec(intp);                                     // plus
  intp.stack[intp.sp-1]=intp.stack[intp.sp-1]->plus(intp.stack[intp.sp]);
  intp.stack.pop_back();
  intp.sp--;
  
  i=intp.stack[intp.sp];              //prg.get(14)->exec(intp); // store i;
  
  intp.stack.pop_back();intp.sp--;    //prg.get(15)->exec(intp); // pop
  goto label3;
  label4:   
  intp.stack.push_back(i);intp.sp++;  //prg[18].exec(intp);              
  prg[19].exec(intp);
}

static lockgc_ptr<intObj> c_1(new intObj(1));
static lockgc_ptr<intObj> c_2(new intObj(2));
 
void fib_cc(interp& intp){
  lockgc_ptr<obj> n;
  // inizializza il parametro n
  n=intp.stack[intp.sp];
  intp.stack.pop_back();
  intp.sp--;
  //cout << "dopo n sp:" << intp.sp << " n:" << n->print() << endl;
  // n<2
  intp.stack.push_back(n);intp.sp++;
  intp.stack.push_back(c_2);intp.sp++;
  intp.stack[intp.sp-1]=intp.stack[intp.sp-1]->lt(intp.stack[intp.sp]);
  intp.stack.pop_back();
  intp.sp--;
  // if false 0
  bool b0=intp.stack[intp.sp--]==theFalse;
  intp.stack.pop_back();
  if (b0) goto label0;
  // result:=1
  intp.stack.push_back(c_1);intp.sp++;
  goto label1;  
  label0:
  // n-1
  intp.stack.push_back(n);intp.sp++;
  intp.stack.push_back(c_1);intp.sp++;
  intp.stack[intp.sp-1]=intp.stack[intp.sp-1]->minus(intp.stack[intp.sp]);
  intp.stack.pop_back();
  intp.sp--;  
  // fib
  fib_cc(intp);
  // n-2
  intp.stack.push_back(n);intp.sp++;
  intp.stack.push_back(c_2);intp.sp++;
  intp.stack[intp.sp-1]=intp.stack[intp.sp-1]->minus(intp.stack[intp.sp]);
  intp.stack.pop_back();
  intp.sp--;  
  // fib
  fib_cc(intp);
  // +
  intp.stack[intp.sp-1]=intp.stack[intp.sp-1]->plus(intp.stack[intp.sp]);
  intp.stack.pop_back();
  intp.sp--;    
  label1:
  //cout << "fine sp:" << intp.sp << " result:" << intp.stack[intp.sp]->print() << endl;
  ;;
} 

void test_fib_cc(){
  pcodeProgram prg;	
  contextObj* ctx=new contextObj();
  interp intp(ctx,&prg);
  //
  lockgc_ptr<obj> c_34(new intObj(34));  
  lockgc_ptr<obj> str1(new strObj("fib(34)="));
  // push str
  intp.stack.push_back(str1);
  intp.sp++;  
  // push int const 34
  intp.stack.push_back(c_34);
  intp.sp++;  
  // call "fib"
  fib_cc(intp);  
  //cout << "terminato sp:" << intp.sp << " result:" << intp.stack[intp.sp]->print() << endl;;
  // print 1
  pcodePrint pp(2);
  pp.exec(intp);
}  

int bench_fib_cc(){
  ankerl::nanobench::Bench().run("fib(34) in cc", [&] {
	test_fib_cc();
  });
  return 0;
}

// D2: dal nome scritto in command line al percorso del p-code da caricare.
// E' la regola opposta di pcodePath() del compilatore: li' si sostituisce
// l'estensione, qui se nel nome di base non c'e' alcun punto si accoda ".pcd",
// altrimenti il percorso resta quello digitato (vedi anche D6: nessun flag).
// Il punto si cerca solo nel nome di base, quindi "dir.d/x" resta "dir.d/x.pcd".
string pcodePathFor(const string& arg){
  size_t slash=arg.find_last_of('/');
  string base=slash==string::npos?arg:arg.substr(slash+1);
  if (base.find_last_of('.')==string::npos) return arg+".pcd";
  return arg;
}

int runPCode(pcodeProgram& prg){
  lockgc_ptr<contextObj> ctx{new contextObj()};
  prg.modulo=ctx;                                         // thismodule
  interp intp(ctx,&prg);
  intp.run();
  assert(intp.sp==-1);
  return 1;
}

int runPcd(const string& fn){
  pcodeProgram prg;
  int r=prg.loadPcd(fn);  
  if (r) {
    theSys.iniziaProgramma(fn);
    runPCode(prg);
  }
  return r?0:1;
}

// il nome di modulo del programma principale: il nome di base del percorso senza la parte
// dall'ultimo punto (senza punto, il nome di base intero). Nei messaggi d'errore, in
// thismodule e come chiave della cache dei moduli.
string nomeModulo(const string& fn){
  size_t p=fn.rfind('/');
  string base=p==string::npos?fn:fn.substr(p+1);
  size_t punto=base.rfind('.');
  return punto==string::npos?base:base.substr(0,punto);
}
	
int runModule(const string& fn){
   // setta la directory di partenza	
   theSys.iniziaProgramma(fn);
   // dal percorso derivato in main, cosi' com'e': niente ricerca per nome, quindi niente modulo
   // nativo omonimo e niente .pcd riaggiunto
   int r=theSys.caricaModulo(nomeModulo(fn),fn,"")!=nullptr;
   return r?0:1;
}

// un'esecuzione di -b e -t: esegue il programma e libera tutti i moduli caricati (principale,
// importati, nativi), cosi' l'esecuzione successiva riparte con la cache vuota. Senza lo
// scaricamento, con la cache che tiene i moduli, la successiva non eseguirebbe niente.
int eseguiELibera(const string& fn){
  int r=0;
  try {r=runModule(fn);aspettaThread(false);} catch (...) {finisciFili(true);throw;}
  finisciFili(false);
  terminaTimer();
  terminaIpc();
  eseguiDoneFinali();
  terminaTimer();
  terminaTerm();
  theSys.unloadModules();
  sistema::tornaIniziale();                               // -b: il giro seguente riparte dalla stessa cartella
  return r;
}

// un errore a runtime non preso: una riga su stderr con modulo e riga (stdout resta al programma).
// Lo usano main e la sessione interattiva; azzera la posizione, cosi' l'errore successivo
// (il pezzo seguente della sessione) prende la sua
static void riportaErrore(std::exception_ptr ep,const string& chi){
  cout.flush();
  try {
    std::rethrow_exception(ep);
  } catch (const eccezioneCpl& e) {
    // un'eccezione del programma non presa: la posizione e' quella del suo error (un error
    // rilanciato conserva la riga d'origine)
    const erroreObj* err=e.errore.get();
    if (!err->modulo.empty()) cerr << err->modulo << (err->riga>0?":"+to_string(err->riga):"") << ": ";
    cerr << chi << err->messaggio << endl;
  } catch (const std::exception& e) {
    cerr << thePosizioneErrore.prefisso() << chi << e.what() << endl;
  } catch (...) {
    cerr << thePosizioneErrore.prefisso() << "unknown error" << endl;
  }
  thePosizioneErrore=posizioneErrore{};
}

// --- la sessione interattiva (change repl) ---
// Legge lo standard input a righe e le accumula in un pezzo; dopo ogni riga il pezzo si compila
// con `cpl2-comp --repl` (jitCompilaPezzo): 0 = completo, si esegue nel contesto del modulo e si
// svuota; 1 = errori (gia' stampati dal compilatore), si scarta; 2 = incompleto, si legge un'altra
// riga. I programmi dei pezzi restano fino alla fine: func e classi dichiarate in un pezzo puntano
// al suo programma.
static vector<pcodeProgram*> theProgrammiSessione;
void osservataSessione(contextObj* m,int nome){for (pcodeProgram* p:theProgrammiSessione) if (p->modulo==m) p->osservata(nome);}

static bool staTerminale(){
#ifdef _WIN32
  return _isatty(_fileno(stdin));
#else
  return isatty(0);
#endif
}

static void eseguiPezzo(moduleObj* ctx,const string& pcd,const string& dir){
  pcodeProgram* prg=new pcodeProgram();
  if (!prg->loadPcd(pcd)) {delete prg;return;}
  prg->nome=ctx->getName();
  prg->modulo=ctx;
  theProgrammiSessione.push_back(prg);
  guardiaCartella g(dir,"");                              // gli import relativi al programma
  try {
    eseguiProgramma(ctx,prg);
  } catch (...) {
    riportaErrore(std::current_exception());
  }
}

// Ctrl-C nella sessione (change repl-uscita). Il gestore conosce la fase: in lettura alza solo
// theInterrotto (la lettura bloccata torna con EINTR: niente SA_RESTART) e la sessione scarta il
// pezzo; in compilazione std::system ignora SIGINT e il compilatore muore (jitCompilaPezzo: -2);
// in esecuzione rimuove i file della sessione ed esce con 130, usando solo funzioni ammesse in un
// gestore di segnale e percorsi preparati prima. Su Windows il gestore gira in un altro thread e
// non interrompe la lettura: pulisce ed esce con 130 in ogni fase.
enum faseSessione {FASE_LETTURA, FASE_COMPILAZIONE, FASE_ESECUZIONE};
static volatile sig_atomic_t theFaseSessione=FASE_LETTURA;
static volatile sig_atomic_t theInterrotto=0;
static char theFileSessione[3][4096];                    // pezzo.cpl, pezzo.pcd, la directory

static void ripulisciSessioneEdEsci(){
#ifdef _WIN32
  std::error_code ec;
  std::filesystem::remove_all(theFileSessione[2],ec);
#else
  unlink(theFileSessione[0]);
  unlink(theFileSessione[1]);
  rmdir(theFileSessione[2]);
#endif
  _exit(130);
}

static void gestoreInterruzione(int){
#ifdef _WIN32
  ripulisciSessioneEdEsci();
#else
  if (theFaseSessione==FASE_ESECUZIONE) ripulisciSessioneEdEsci();
  theInterrotto=1;
#endif
}

static int sessione(moduleObj* ctx,const std::filesystem::path& compilatore,const string& dir){
  namespace fs=std::filesystem;
  std::error_code ec;
  fs::path tmp=fs::temp_directory_path(ec)/("cpl2-repl-"+to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  fs::create_directories(tmp,ec);
  if (ec) {
    cerr << "cannot create the scratch directory: " << tmp.string() << endl;
    return 1;
  }
  fs::path cpl=tmp/"pezzo.cpl", pcd=tmp/"pezzo.pcd";
  auto scrivi=[&](const string& testo){
    std::ofstream f(cpl,std::ios::binary|std::ios::trunc);
    f << testo;
  };
  snprintf(theFileSessione[0],sizeof(theFileSessione[0]),"%s",cpl.string().c_str());
  snprintf(theFileSessione[1],sizeof(theFileSessione[1]),"%s",pcd.string().c_str());
  snprintf(theFileSessione[2],sizeof(theFileSessione[2]),"%s",tmp.string().c_str());
  theFaseSessione=FASE_LETTURA;
  theInterrotto=0;
#ifdef _WIN32
  auto vecchioGestore=signal(SIGINT,gestoreInterruzione);
#else
  struct sigaction nuovo{},vecchio{};
  nuovo.sa_handler=gestoreInterruzione;
  sigemptyset(&nuovo.sa_mask);
  nuovo.sa_flags=0;                                      // niente SA_RESTART: la lettura si interrompe
  sigaction(SIGINT,&nuovo,&vecchio);
#endif
  bool tty=staTerminale();
  if (tty) {
#ifdef _WIN32
    cerr << "cpl2 interactive session: type :quit or Ctrl-Z to exit" << endl;
#else
    cerr << "cpl2 interactive session: type :quit or Ctrl-D to exit" << endl;
#endif
  }
  string pezzo,riga;
  auto scarta=[&](){                                     // Ctrl-C: via il pezzo, di nuovo il prompt
    pezzo.clear();
    theInterrotto=0;
    if (tty) {cout << endl;cout.flush();}
  };
  while (true) {
    if (tty) {cout << (pezzo.empty()?"cpl2> ":"...> ");cout.flush();}
    theFaseSessione=FASE_LETTURA;
    bool letta=false;
    attesa::fuori([&]{letta=(bool)std::getline(std::cin,riga);});   // i thread intanto vanno avanti
    if (!letta) {
      if (theInterrotto) {                               // una lettura interrotta, non la fine
        std::cin.clear();
        clearerr(stdin);
        scarta();
        continue;
      }
      break;
    }
    if (theInterrotto) {scarta();continue;}
    if (pezzo.empty()) {
      size_t a=riga.find_first_not_of(" \t\r");
      if (a==string::npos) continue;
      if (riga[a]==':') {                                // un comando della sessione, non cpl2
        size_t b=riga.find_last_not_of(" \t\r");
        string comando=riga.substr(a,b-a+1);
        if (comando==":quit") break;
        cerr << "unknown session command: " << comando << endl;
        continue;
      }
    }
    pezzo+=riga+"\n";
    scrivi(pezzo);
    theFaseSessione=FASE_COMPILAZIONE;
    int r=jitCompilaPezzo(compilatore,cpl,pcd);
    if (r==-2 || theInterrotto) {scarta();continue;}     // compilatore interrotto da Ctrl-C
    if (r==2) continue;                                  // incompleto: un'altra riga
    pezzo.clear();
    if (r==0) {
      theFaseSessione=FASE_ESECUZIONE;
      eseguiPezzo(ctx,pcd.string(),dir);
      termChiudi();                                      // il prossimo pezzo si legge dallo stesso terminale
    }
    else if (r<0) cerr << "cannot run the compiler: " << compilatore.string() << endl;
  }
  theFaseSessione=FASE_COMPILAZIONE;
  if (!pezzo.empty()) {                                  // incompleto alla fine: il suo errore
    scrivi(pezzo);
    jitCompilaPezzo(compilatore,cpl,pcd,false);
  }
  if (tty) cout << endl;
#ifdef _WIN32
  signal(SIGINT,vecchioGestore);
#else
  sigaction(SIGINT,&vecchio,nullptr);
#endif
  fs::remove_all(tmp,ec);
  return 0;
}

// alla fine della sessione: i programmi dei pezzi, come moduleObj::release fa con il suo
static void rilasciaProgrammiSessione(){
  for (pcodeProgram* p:theProgrammiSessione) {p->release();delete p;}
  theProgrammiSessione.clear();
}

int benchPcd(const string& fn){
  // il file si carica una volta prima della misura, senza eseguirlo: se non e' caricabile la
  // diagnostica esce una volta sola, nessuna tabella e codice 1
  {
    pcodeProgram prova;
    if (!prova.loadPcd(fn) || !collegaNative(prova,fn)) return 1;
  }
  ankerl::nanobench::Bench().run("run "+fn, [&] {
	eseguiELibera(fn);
  });
  return 0;
}

int bench_cc(){
  ankerl::nanobench::Bench().run("count to 10000000 in cc", [&] {
	test_cc();
  });
  return 0;
}

void releaseSysObjs(){
  theTipiNativi.clear();
  for (marchioNativo& x:theMarchiNativi) x.tipo=nullptr;
  //cout << "--- removing system objects ---\n";
  theSys.release();
  // 
  rilasciaTimer();
  if (theModuloPredefiniti!=nullptr) {theModuloPredefiniti->release();theModuloPredefiniti=nullptr;theCompare=theIterable=nullptr;}
  theTipoRiga=nullptr;
  theNil=nullptr;
  theTrue=nullptr;
  for(auto& p:theInteriPiccoli) p=nullptr;     // la tabella degli interi piccoli (nuovoInt non si usa piu')
  theFalse=nullptr;
  theIntType=nullptr;
  theStrType=nullptr;
  theTipoNomi=nullptr;
  theBoolType=nullptr;
  theFloatType=nullptr;
  theDateType=nullptr;
  theDateTimeType=nullptr;
  theClockTimeType=nullptr;
  theFileType=nullptr;
  theMemFileType=nullptr;
  for (auto& t:theStatiFile) t=nullptr;
  theSocketType=nullptr;
  for (auto& t:theStatiSocket) t=nullptr;
  theZipType=nullptr;
  for (auto& t:theStatiZip) t=nullptr;
  thePipeType=nullptr;
  for (auto& t:theStatiPipe) t=nullptr;
  theServerIpcType=nullptr;
  theProxyIpcType=nullptr;
  theErrorType=nullptr;
  theThreadType=nullptr;
  theCanaleNome=nullptr;
  theFloatSonda=nullptr;
  theIntSonda=nullptr;
  theArrayAperto=nullptr;
  theDictAperto=nullptr;
  theTuplaValore=nullptr;
  theUninit=nullptr;
  theFrameNudi.clear();
  thePilaProcVars->liberaTutti();                         // i frame delle chiamate: bloccati da quando sono stati creati
  thePilaFuncVars->liberaTutti();
  thePilaMethVars->liberaTutti();
  thePilaMethFuncVars->liberaTutti();
  theBuiltIn=nullptr;
  rilasciaMetodiNativi();                                // i metodi built-in creati (NATIVE_METHODS)
  //
  c_1=nullptr;
  c_2=nullptr;
}

// la sequenza di -t: 1 se almeno un p-code non si e' potuto caricare (la sequenza continua,
// le prove C++ non dipendono dai file), altrimenti 0. Un errore runtime esce come eccezione e
// ferma la sequenza: lo riporta main, come per un'esecuzione normale.
int test_cc_translation(){
  int r=0;
  //test("primo.pcd");
  //bench("primo.pcd");
  //test("terzo.pcd");
  //r|=eseguiELibera("cnt10000000.pcd");
  r|=benchPcd("cnt10000000.pcd");
  //test_cc();
  bench_cc();
  //r|=eseguiELibera("fib.pcd");
  r|=benchPcd("fib.pcd");
  //test_fib_cc();
  bench_fib_cc();
  return r;
}

// D7: l'opzione di misura si scrive con due grafie, `--bench` e `-b`: il nome
// lungo e il nome corto. Il terzo campo della riga resta vuoto perche' la terza
// grafia che c'era prima, `-bench` con un solo trattino, e' sparita: non e' un
// nome lungo ne' un nome corto, e' un residuo del confronto con argv[1] che
// precede la tabella. `-bench` ora e' un'opzione sconosciuta come `-z`, e resta il
// ramo CLI_ERRORE_SCONOSCIUTA a segnalarla.
// Tabella e variabili sono fuori da main() perche' il campo `dest` deve puntare
// a qualcosa che sopravviva alla chiamata.
static int benchOpzione=0;
static int helpOpzione=0;
static int testOpzione=0;
static int interattivoOpzione=0;
static cliLista theCartellePath;                          // --path (change cartella-lib)
#define N_OPT 12
static const cliOpzione tabOpzioni[N_OPT]={
  {"bench",'b',NULL,"measure the file instead of running it once",CLI_OPZIONE,&benchOpzione},
  {"help",'h',NULL,"print this usage",CLI_OPZIONE,&helpOpzione},
  {"test",'t',NULL,"run the standard tests",CLI_OPZIONE,&testOpzione},
  {"gc",'g',NULL,"print the garbage collector report",CLI_OPZIONE,&gcOpzione},
  {"check",'c',NULL,"check everything: --typecheck --contracts --laws",CLI_OPZIONE,&checkOpzione},
  {"typecheck",0,NULL,"check the types of assignments, parameters and results",CLI_OPZIONE,&tipocheckOpzione},
  {"contracts",0,NULL,"check pre, post, assert, assume, invariant and state",CLI_OPZIONE,&contrattiOpzione},
  {"jit",0,NULL,"recompile the .cpl newer than their .pcd before loading",CLI_OPZIONE,&jitOpzione},
  {"interactive",'i',NULL,"read and run cpl2 from standard input, after the file if one is given",CLI_OPZIONE,&interattivoOpzione},
  {"laws",'l',NULL,"run the test statements too (laws and examples), with --contracts",CLI_OPZIONE,&leggiOpzione},
  {"no-native",0,NULL,"ignore the native libraries of the modules and run their cpl2 bodies",CLI_OPZIONE,&noNativeOpzione},
  {"path",'p',NULL,"search this folder too for the imported modules, before lib (can be repeated)",CLI_LISTA,&theCartellePath}
};

// D8 (libera): l'elenco delle opzioni non e' scritto a mano, arriva dalla stessa
// tabella che usa la scansione, quindi un flag nuovo compare nell'uso senza toccare
// qui.
// D2: il testo dell'uso e' uno solo ed esce su due stream: stderr quando accompagna
// un errore di command line (codice 1), stdout quando l'utente lo chiede con `-h`
// (codice 0). Per questo `uso()` riceve il FILE* su cui scrivere e non sceglie da
// se', e `cliOpzioni()` riceve lo stesso puntatore.
static void uso(FILE* out){
  fprintf(out,"usage: cpl2 [options] <file.pcd> [arguments of the program]\n");
  cliOpzioni(tabOpzioni,N_OPT,out);
  fprintf(out,"  a name without extension gets .pcd appended\n");
  fprintf(out,"  after -- the next argument is the file, also when it starts with -\n");
  fprintf(out,"  what follows the file is for the program: import param\n");
}

// D1: tre controlli in sequenza, e non uno. Prima gli errori della scansione (opzione
// sconosciuta, valore mancante, valore non accettato): sono un errore di sintassi
// della riga e vanno segnalati anche se l'utente ha scritto `-h`, quindi il ramo
// dell'errore non cede. Poi l'help richiesto esplicitamente: stampa su stdout e
// esce con 0 senza eseguire ne' misurare nulla, e cede sul numero di percorsi perche'
// l'utente che scrive `-h fib.pcd` vuole leggere le istruzioni, non provare a
// mettere le mani su `fib.pcd`. Infine il numero di percorsi: ne deve essere
// esattamente uno.
// D1/D3: le opzioni si riconoscono in qualunque posizione e "--" le termina,
// quindi non serve piu' contare le forme della command line. Un argomento che
// comincia con "-" e non e' il solo "-" non e' piu' un percorso, quindi
// "./cpl2 -h" non prova piu' ad aprire il file di nome "-h", e
// "./cpl2 -bench fib.pcd" non prova piu' a misurare: `-bench` non e' piu'
// una grafia dell'opzione di misura ed e' segnalata come sconosciuta.
int main(int argc, char** argv){
  const char* percorsi[N_OPT];
  cliScansione sc;
  int nPercorsi;
  benchOpzione=0;
  helpOpzione=0;
  testOpzione=0;
  gcOpzione=0;
  checkOpzione=0;
  contrattiOpzione=0;
  tipocheckOpzione=0;
  jitOpzione=0;
  interattivoOpzione=0;
  leggiOpzione=0;
  noNativeOpzione=0;
  vector<const char*> cartelle(argc);
  theCartellePath={cartelle.data(),0};
  cliInizia(&sc,argc,argv);
  sc.soloPrimo=1;                                          // il resto della riga e' del programma (change modulo-param)
  nPercorsi=cliScansiona(&sc,tabOpzioni,N_OPT,percorsi,N_OPT);
  if (sc.errore!=CLI_ERRORE_NESSUNO) {
    char msg[600];
    cliMessaggioErrore(&sc,msg,sizeof(msg)); // il testo e' in cli.c, uguale per tutti i programmi
    cerr << msg << endl;
    uso(stderr);
    return 1;
  }
  // change opzioni-check: -l accende i contratti (una legge con un corpo e' fatta di post); -c tutto, ma con -b e -i
  // senza i test
  if (checkOpzione) {
	tipocheckOpzione=contrattiOpzione=1;
	if (!benchOpzione && !interattivoOpzione && !testOpzione) leggiOpzione=1;
  }
  if (leggiOpzione) contrattiOpzione=1;
  int rc=-1;
  {
    vector<string> riga;
    rete::argomenti(argc,argv,riga);
    theArgomenti[0]=riga[0];
    if (nPercorsi>0) {
      theArgomenti[1]=riga[sc.indice-1];
      theArgomenti.insert(theArgomenti.end(),riga.begin()+sc.indice,riga.end());
    }
    {auto u=ricerca::eseguibile(argv[0]).u8string();theEseguibile.assign(u.begin(),u.end());}
  }
  if (!helpOpzione) {
    string manca;
    theSys.radici=ricerca::radici(argv[0],theCartellePath.v,theCartellePath.n,manca);
    if (!manca.empty()) {
      cerr << "path not found: " << manca << endl;
      return 1;
    }
  }
  bool eseguito=false;                                     // il programma e' partito: serve alla nota sugli argomenti
  // D4: l'help esce qui, prima di pcodePathFor(), quindi non deriva il percorso, non
  // carica nessun file e non stampa il rapporto del GC che segue la run.
  if (helpOpzione) {
    uso(stdout);
    return 0;
  } else if (interattivoOpzione && benchOpzione) {
    cerr << "-i and -b cannot be combined" << endl;
    uso(stderr);
    return 1;
  } else if (leggiOpzione && (benchOpzione || interattivoOpzione)) {
    cerr << (benchOpzione?"-l and -b cannot be combined":"-l and -i cannot be combined") << endl;
    uso(stderr);
    return 1;
  } else if (!testOpzione && !(interattivoOpzione?nPercorsi<=1:nPercorsi==1)) {
    uso(stderr);
    return 1;
  } else if (interattivoOpzione && !testOpzione) {
    // la sessione: il compilatore si cerca prima di eseguire qualsiasi cosa
    std::filesystem::path comp=ricerca::programma(argv[0],ricerca::COMPILATORE);
    std::error_code ec;
    if (!std::filesystem::is_regular_file(comp,ec)) {
      cerr << "jit: compiler not found: " << comp.string() << endl;
      return 1;
    }
    if (jitOpzione) theJitCompilatore=comp;
    moduleObj* ctx=nullptr;
    string dir=".";
    if (nPercorsi==1) {
      // il programma come senza -i; dopo un errore a runtime il modulo e' gia' in cache
      string percorso=jitOpzione?jitPercorsoProgramma(percorsi[0]).string():pcodePathFor(percorsi[0]);
      try {
        rc=runModule(percorso);
      } catch (...) {
        riportaErrore(std::current_exception());
        rc=0;
      }
      auto it=theSys.modules.find(nomeModulo(percorso));
      if (rc!=0 || it==theSys.modules.end()) rc=1;      // non caricato: niente sessione
      else {
        eseguito=true;
        ctx=it->second;
        dir=theSys.dirOfPath(percorso);
        if (dir.empty()) dir=".";
      }
    } else {
      ctx=new moduleObj("stdin",nullptr);
      ctx->lock();
      theSys.modules["stdin"]=ctx;
    }
    termChiudi();
    if (ctx!=nullptr) rc=sessione(ctx,comp,dir);
  } else {
    // D2: la derivazione resta qui, una volta sola, cosi' la tabella del bench mostra
    // il percorso realmente caricato e non quello digitato.
    // un errore a runtime: una riga su stderr con modulo e riga, exit 1 (stdout resta al programma)
    // --jit: fib.cpl vale fib.pcd e il compilatore e' quello accanto all'interprete; con la misura
    // il programma principale si prepara prima, cosi' la compilazione non entra nella misura
    try {
      if (testOpzione) {
        rc=test_cc_translation();                       // -t: non guarda i percorsi
      } else {
        string percorso=jitOpzione?jitPercorsoProgramma(percorsi[0]).string():pcodePathFor(percorsi[0]);
        if (jitOpzione) theJitCompilatore=ricerca::programma(argv[0],ricerca::COMPILATORE);
        if (leggiOpzione) theNomePrincipale=nomeModulo(percorso);
        if (!benchOpzione)
          rc=runModule(percorso);
        else if (!jitControlla(percorso))
          rc=1;
        else
          rc=benchPcd(percorso);
        eseguito=rc==0;
        if (eseguito) aspettaThread(false);                // change ipc-multithread: le risposte non aspettano gli altri thread
      }
    } catch (...) {
      eseguito=true;
      riportaErrore(std::current_exception());
      rc=1;
    }
  }
  if (!finisciFili(rc==1 && eseguito) && rc==0) rc=1;      // change thread-a-turno
  terminaTimer();                                          // change modulo-time: non scattano piu', e non tengono vivo niente
  terminaIpc();                                            // change modulo-ipc: prima dei Done nessuno chiama piu' da fuori
  eseguiDoneFinali();                                      // change done-e-call: i moduli ci sono ancora
  terminaIpc();                                            // un Done potrebbe aver registrato un server
  terminaTerm();                                           // change modulo-term: da qui gli errori trattenuti si vedono
  if (eseguito && theArgomenti.size()>2 && !theParamImportato) {
    // un'opzione dell'interprete scritta dopo il programma non deve perdersi in silenzio
    cerr << "note: " << nomeModulo(theArgomenti[1]) << " does not import param: its arguments are ignored:";
    for (size_t k=2;k<theArgomenti.size();k++) cerr << " " << theArgomenti[k];
    cerr << endl;
  }
  if (leggiOpzione && !testOpzione && theTestPassati+theTestFalliti+theLeggiSaltate>0) {
    cerr << "test: " << theTestPassati << " passed, " << theTestFalliti << " failed";
    if (theLeggiSaltate) cerr << ", " << theLeggiSaltate << " skipped";
    cerr << endl;
    if (theTestFalliti) rc=1;
  }
  if (gcOpzione) {
    cout << "--- status on exit ---\n";  
    stdGC().stats();
    //cout << "--- collect 0 ---\n";  
    //stdGC().collect(0);
    //stdGC().stats();
  }
  rilasciaProgrammiSessione();
  releaseSysObjs();
  stdGC().collectFull();
  if (gcOpzione || stdGC().size()){
    stdGC().stats();
    cout << "--- status after destruction of system objects ---\n";   
    stdGC().stats();
    cout << "--- final status,locked objs ---\n";
    stdGC().printLocked();
    cout << "--- end ---\n";
  }
  if (testOpzione==1 || gcOpzione){
    GCStats st=stdGC().stats();
    cout << "GC:" << st.totalPauseNs/1000000.0 << " ms. runs: " << st.collections << " mean: " << st.avgPauseUs()/1000.0 << " ms. max: " << st.maxPauseNs/1000000.0 << " ms." << endl;
  }
  return rc;
}
