// verify: verificatore dei contratti di cpl2 (change verificatore-contratti).
//
// Legge un .pcd senza eseguirlo e, per ogni unita' (il codice di modulo, ogni func, proc e
// metodo), ne fa un'esecuzione simbolica: i valori sono terne SMT (etichetta, intero, booleano),
// i rami si fondono alle LABEL, i cicli rendono qualunque (havoc) le variabili che scrivono. Ogni
// punto in cui l'esecuzione puo' fallire (assert, post, pre di una chiamata, trabocco, divisione
// per zero, operando sbagliato, tipo di uno slot int/bool) e' un obbligo, chiesto a un solver SMT
// (z3) in un file temporaneo: unsat = dimostrato, un controesempio esatto = confutato, altrimenti
// non dimostrato. Vedi design.md della change per le decisioni D1-D8.
//
// Non dipende dall'interprete ne' dal compilatore: include solo i codici dei pcode e cli.c.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <memory>
#include <unistd.h>
#include <sys/stat.h>

#include "pcodes.h"
#include "pcodes.c"
#include "cli.c"

using namespace std;

// ---------------------------------------------------------------------------------------------
// il programma

struct Ins {
  int code;
  string op;     // l'operando com'e' scritto nel .pcd
  long long n;   // l'operando come intero (0 se non lo e')
  bool callConFlag=false; // CALL con N o S nell'operando "<n> NS" (change formato-call); V non conta
};

static vector<Ins> prg;
static map<int,int> posLabel;            // numero di LABEL -> indice
static map<int,vector<int>> saltiVerso;  // numero di LABEL -> indici dei salti che la raggiungono
static vector<int> fineDi;               // FUNC/PROC/CLASS/WITH_TYPE/TRY -> indice della fine
static vector<int> inBlocco;             // profondita' dei blocchi begin (BEGIN...ENDBEGIN) di ogni pcode
static string nomeModulo;

static bool eSalto(int c){
  return c==P_GOTO || c==P_IF_FALSE || c==P_IF_AND || c==P_IF_OR || c==P_CASE || c==P_CASE_TYPE ||
         c==P_FOR_TEST || c==P_FOREACH_NEXT;
}

// il nome senza il suffisso .<cifre> delle variabili di blocco (x.3 -> x), come nomeVisibile
static string nomeVisibile(const string& s){
  size_t p=s.rfind('.');
  if (p==string::npos || p+1==s.size()) return s;
  for (size_t k=p+1;k<s.size();k++) if (s[k]<'0' || s[k]>'9') return s;
  return s.substr(0,p);
}

static string primaParola(const string& s){
  size_t p=s.find(' ');
  return p==string::npos?s:s.substr(0,p);
}

// GENERIC_CLASS "mia T:k U:j" (o GENERIC_FUNC "T:k U:j"): il numero totale dei vincoli (k+j), sulla
// pila prima del pcode
static int vincoliGenerico(const string& s){
  int t=0;
  for (size_t p=s.find(':');p!=string::npos;p=s.find(':',p+1)) t+=atoi(s.c_str()+p+1);
  return t;
}

static string secondaParola(const string& s){
  size_t p=s.find(' ');
  if (p==string::npos) return "";
  string r=s.substr(p+1);
  size_t q=r.find(' ');
  return q==string::npos?r:r.substr(0,q);
}

// ---------------------------------------------------------------------------------------------
// i termini SMT

static const char* MINIMO="(- 9223372036854775808)";
static const char* MASSIMO="9223372036854775807";

static bool atomico(const string& t){
  if (t.find(' ')==string::npos) return true;
  // un letterale negativo: (- 123)
  if (t.size()>4 && t.compare(0,3,"(- ")==0 && t.back()==')') {
    for (size_t k=3;k+1<t.size();k++) if (t[k]<'0' || t[k]>'9') return false;
    return true;
  }
  return false;
}

static string eNot(const string& a){
  if (a=="true") return "false";
  if (a=="false") return "true";
  return "(not "+a+")";
}
static string eAnd(const string& a,const string& b){
  if (a=="false" || b=="false") return "false";
  if (a=="true") return b;
  if (b=="true" || a==b) return a;
  return "(and "+a+" "+b+")";
}
static string eOr(const string& a,const string& b){
  if (a=="true" || b=="true") return "true";
  if (a=="false") return b;
  if (b=="false" || a==b) return a;
  return "(or "+a+" "+b+")";
}
static string eIte(const string& c,const string& a,const string& b){
  if (c=="true" || a==b) return a;
  if (c=="false") return b;
  return "(ite "+c+" "+a+" "+b+")";
}
static string eEq(const string& a,const string& b){
  if (a==b) return "true";
  if (atomico(a) && atomico(b) && a.find_first_not_of("0123456789")==string::npos &&
      b.find_first_not_of("0123456789")==string::npos) return "false";
  if ((a=="true" && b=="false") || (a=="false" && b=="true")) return "false";
  return "(= "+a+" "+b+")";
}
static string eOp(const char* op,const string& a,const string& b){
  return string("(")+op+" "+a+" "+b+")";
}
static string intLit(long long v){
  if (v<0) {
    unsigned long long u=(unsigned long long)0-(unsigned long long)v;
    return "(- "+to_string(u)+")";
  }
  return to_string(v);
}
static string nelRange(const string& t){
  return eAnd(eOp("<=",MINIMO,t),eOp("<=",t,MASSIMO));
}

// le dichiarazioni e gli assiomi di un'unita': definizioni di costanti nuove, sempre vere
struct Ctx {
  vector<string> righe;
  int n=0;
  string nuovo(const char* sorta,const char* pref="k"){
    string nome=string(pref)+to_string(n++);
    righe.push_back(string("(declare-const ")+nome+" "+sorta+")");
    return nome;
  }
  string def(const char* sorta,const string& t){
    if (atomico(t)) return t;
    string nome=nuovo(sorta,"d");
    righe.push_back("(assert (= "+nome+" "+t+"))");
    return nome;
  }
  void assioma(const string& t){
    if (t!="true") righe.push_back("(assert "+t+")");
  }
};

// ---------------------------------------------------------------------------------------------
// i valori (D2)

enum Ty {T_INT, T_INTN, T_BOOL, T_BOOLN, T_ANY, T_OTHER, T_OTHERN, T_UNK};

static Ty nonNil(Ty t){
  switch (t) {
    case T_INT: return T_INTN;
    case T_BOOL: return T_BOOLN;
    case T_OTHER: return T_OTHERN;
    default: return t;
  }
}
static Ty conNil(Ty t){
  switch (t) {
    case T_INTN: return T_INT;
    case T_BOOLN: return T_BOOL;
    case T_OTHERN: return T_OTHER;
    default: return t;
  }
}

struct Val {
  string tag="0", i="0", b="false";
  bool approx=false;  // il valore puo' non essere quello di un'esecuzione vera
  bool opaco=false;   // l'etichetta puo' essere 3: un valore che il verificatore non modella
  bool tipo=false;    // e' un tipo sulla pila (INT_TYPE...)
  Ty ty=T_UNK;
  string func;        // una func/proc del modulo
  string rif;         // LOADREF: la variabile passata per riferimento
};

static bool ugualiVal(const Val& a,const Val& b){
  return a.tag==b.tag && a.i==b.i && a.b==b.b && a.tipo==b.tipo && a.ty==b.ty && a.func==b.func && a.rif==b.rif;
}

static string tagE(const Val& v,int k){
  if (atomico(v.tag) && v.tag.size()==1 && v.tag[0]>='0' && v.tag[0]<='3')
    return v.tag[0]-'0'==k?"true":"false";
  return "(= "+v.tag+" "+to_string(k)+")";
}

static Val vNil(){ Val v; return v; }
static Val vInt(const string& i,bool approx=false){ Val v; v.tag="1"; v.i=i; v.approx=approx; return v; }
static Val vBool(const string& b,bool approx=false){ Val v; v.tag="2"; v.b=b; v.approx=approx; return v; }
static Val vOpaco(){ Val v; v.tag="3"; v.opaco=true; return v; }
static Val vTipo(Ty t){ Val v; v.tipo=true; v.ty=t; return v; }

// il vincolo di un tipo dichiarato (le regole di --typecheck: nil senza !)
static string vincolo(Ty t,const Val& v){
  switch (t) {
    case T_INT: return eOr(tagE(v,0),tagE(v,1));
    case T_INTN: return tagE(v,1);
    case T_BOOL: return eOr(tagE(v,0),tagE(v,2));
    case T_BOOLN: return tagE(v,2);
    case T_OTHER: return eOr(tagE(v,0),tagE(v,3));
    case T_OTHERN: return tagE(v,3);
    default: return "true";
  }
}

static bool tipoControllato(Ty t){ return t==T_INT || t==T_INTN || t==T_BOOL || t==T_BOOLN; }

// un valore qualunque del tipo
static Val nuovoDi(Ctx& c,Ty t,bool approx){
  Val v;
  v.approx=approx;
  switch (t) {
    case T_INTN: v.tag="1"; break;
    case T_BOOLN: v.tag="2"; break;
    case T_OTHERN: v.tag="3"; v.opaco=true; return v;
    default: v.tag=c.nuovo("Int","t"); break;
  }
  if (t!=T_BOOLN) { v.i=c.nuovo("Int","i"); c.assioma(nelRange(v.i)); }
  if (t!=T_INT && t!=T_INTN) v.b=c.nuovo("Bool","b");
  if (t==T_INT || t==T_INTN) v.b="false";
  if (t==T_BOOL || t==T_BOOLN) v.i="0";
  if (v.tag!="1" && v.tag!="2") {
    c.assioma("(<= 0 "+v.tag+")");
    c.assioma("(<= "+v.tag+" 3)");
    c.assioma(vincolo(t,v));
  }
  v.opaco=(t==T_ANY || t==T_UNK || t==T_OTHER);
  return v;
}

// ---------------------------------------------------------------------------------------------
// gli obblighi

struct Obbligo {
  int riga;
  long seq;
  string nome;
  string ok, cattivo;   // nessun errore / errore certo (cattivo implica not ok)
  bool negato;          // cattivo == not ok
  string pc;
  bool approx;
  vector<pair<string,Val>> ingressi;
  shared_ptr<Ctx> ctx;
};

static vector<Obbligo> obblighi;

// ---------------------------------------------------------------------------------------------
// le unita'

struct Parm { string nome; Ty t=T_UNK; bool def=false, rif=false, variadico=false; };

struct Unita {
  string nome;
  bool func=false, metodo=false, ok=true;
  int inizio=0, corpo=0, fine=0;      // FUNC/PROC, primo pcode del corpo, ENDFUNC/ENDPROC
  vector<Parm> parms;
  Ty ris=T_UNK;
  int testaFine=0;                    // [corpo, testaFine): salvataggi old. e pre
  int codaInizio=0;                   // [codaInizio, fine): i post
  bool codaOk=false;
  set<string> scrittiCorpo;           // nomi scritti nel corpo (prima dei post)
};

static vector<Unita> unita;
static map<string,int> funcModulo;    // func/proc del modulo (non metodi, non generiche) -> unita'

// il FUNC/PROC dichiarato da un GENERIC_FUNC in k (change funzioni-generiche), -1 se non c'e'
static int funzioneGenerica(int k){
  for (int g=k+1;g<(int)prg.size();g++)
    if (prg[g].code==P_FUNC || prg[g].code==P_PROC) return g;
  return -1;
}
static map<string,Ty> tipiModulo;     // variabili del modulo -> tipo dichiarato
static map<string,Ty> valoriModulo;   // variabili del modulo -> tipo dei valori possibili (nil se dichiarate senza valore)

struct Interrotto { string motivo; };

// effetto sulla pila di un pcode di espressione o di tipo; false se non lo si conosce
static bool effetto(const Ins& x,int& pop,int& push){
  long long n=x.n;
  pop=0; push=0;
  switch (x.code) {
    case P_LINE: case P_CONST: case P_ENUM: case P_CLASSUSE: case P_FOREACH_VAR: case P_FOREACH_KEY:
    case P_FOR_NEXT: case P_BEGIN: case P_ENDBEGIN: case P_LOCAL: return true;
    // stati delle classi (change stati-classi): nessun effetto sulla pila; STATE_PRE (il pre
    // implicito) non e' modellato in passo(), quindi e' opaco e conta come una chiamata
    case P_CLASS_WITH: case P_GUARD: case P_STATE_PRE: return true;
    case P_PURE: return true;                    // funzioni-pure: marca la testata, nessun effetto
    case P_PLUS: case P_MINUS: case P_MULT: case P_DIV: case P_MOD: case P_IDIV: case P_LT: case P_LE:
    case P_EQ: case P_GE: case P_GT: case P_NE: case P_IS: case P_SLICE: case P_STOREX:
      pop=2; push=1; return true;
    case P_UMINUS: case P_NOT: case P_LOADX: case P_NOMI: case P_RIBALTA: case P_PARMNAME:
    case P_STORE: case P_STORE_LOCAL: case P_STORE_MODULE: case P_STORE_RESULT: case P_STORE_REF_LOCAL:
    case P_STORE_INIT:
    case P_VAR: case P_BLOCK_VAR: case P_NOT_TYPE: case P_ARRAY_TYPE: case P_DICT_TYPE: case P_IMPORTIDX:
      pop=1; push=1; return true;
    case P_LT_LT: case P_LE_LT: case P_LT_LE: case P_LE_LE: case P_STORESLICE:
      pop=3; push=1; return true;
    case P_NIL: case P_TRUE: case P_FALSE: case P_INT_CONST: case P_STR_CONST: case P_FLOAT_CONST:
    case P_DATE_CONST: case P_DATETIME_CONST: case P_TIME_CONST: case P_LOAD: case P_LOAD_LOCAL:
    case P_LOAD_MODULE: case P_LOAD_RESULT: case P_LOAD_REF_LOCAL: case P_LOADREF: case P_THIS: case P_LOAD_INHERITED:
    case P_LOAD_PARTIPO:
    case P_THISMODULE: case P_BUILTIN_MOD: case P_NAMEDPARM: case P_IMPORTID:
    case P_INT_TYPE: case P_STR_TYPE: case P_BOOL_TYPE: case P_FLOAT_TYPE: case P_DATE_TYPE:
    case P_DATETIME_TYPE: case P_TIME_TYPE: case P_ANY_TYPE:
      push=1; return true;
    case P_ARRAY: case P_TUPLE: case P_TUPLE_TYPE: case P_OR_TYPE: pop=(int)n; push=1; return true;
    case P_DICT: pop=(int)(2*n); push=1; return true;
    case P_CALL: pop=(int)n+1; push=1; return true;
    case P_FUNC_TYPE: pop=(int)n+1; push=1; return true;
    case P_PROC_TYPE: pop=(int)n; push=1; return true;
    case P_VAR_STORE: case P_BLOCK_VAR_STORE: pop=2; push=1; return true;
    case P_POP: case P_TYPEDECL: pop=1; return true;
    case P_PRINT: case P_ASSERT: case P_PRE: case P_POST: case P_ASSUME: case P_IMPORT:
    case P_IMPLEMENTS: case P_INHERIT: case P_RAISE:
      pop=(int)n; return true;
    case P_FROM: pop=(int)n+1; return true;
    case P_GENERIC_INST: pop=(int)n+1; push=1; return true;
    case P_COMPR_APPEND: pop=x.op=="2"?2:1; return true;
    case P_FOREACH_INIT: pop=x.op=="2"?2:1; push=1; return true;
  }
  return false;
}

// valuta una sequenza di pcode di tipo [a,b): la pila dei tipi che restano
static bool valutaTipi(int a,int b,vector<Ty>& pila){
  for (int k=a;k<b;k++) {
    const Ins& x=prg[k];
    switch (x.code) {
      case P_LINE: break;
      case P_INT_TYPE: pila.push_back(T_INT); break;
      case P_BOOL_TYPE: pila.push_back(T_BOOL); break;
      case P_ANY_TYPE: pila.push_back(T_ANY); break;
      case P_STR_TYPE: case P_FLOAT_TYPE: case P_DATE_TYPE: case P_DATETIME_TYPE: case P_TIME_TYPE:
        pila.push_back(T_OTHER); break;
      case P_NOT_TYPE: if (pila.empty()) return false; pila.back()=nonNil(pila.back()); break;
      case P_ARRAY_TYPE: case P_DICT_TYPE: if (pila.empty()) return false; pila.back()=T_OTHER; break;
      case P_PARMNAME: if (pila.empty()) return false; break;
      case P_TUPLE_TYPE: case P_OR_TYPE: case P_FUNC_TYPE: case P_PROC_TYPE: {
        int pop,push;
        effetto(x,pop,push);
        if ((int)pila.size()<pop) return false;
        pila.resize(pila.size()-pop);
        pila.push_back(x.code==P_OR_TYPE?T_UNK:T_OTHER);
        break;
      }
      case P_WITH_TYPE:
        if (pila.empty()) return false;
        pila.back()=T_UNK;
        k=fineDi[k];
        break;
      case P_LOAD: case P_LOAD_LOCAL: case P_LOAD_MODULE: pila.push_back(T_UNK); break;
      case P_LOAD_PARTIPO: pila.push_back(T_UNK); break;      // T di una classe o U di un metodo generico
      case P_LOADX: if (pila.empty()) return false; pila.back()=T_UNK; break;
      case P_GENERIC_INST: {                                  // mia[int]: un tipo sconosciuto
        int pop,push;
        effetto(x,pop,push);
        if ((int)pila.size()<pop) return false;
        pila.resize(pila.size()-pop);
        pila.push_back(T_UNK);
        break;
      }
      default: return false;
    }
  }
  return true;
}

// i nomi scritti in [a,b); mod: la regione puo' eseguire codice qualunque (chiamate)
static void scritti(int a,int b,bool funzione,set<string>& w,bool& mod){
  for (int k=a;k<b && k<(int)prg.size();k++) {
    const Ins& x=prg[k];
    string n=primaParola(x.op);
    switch (x.code) {
      case P_STORE_LOCAL: case P_STORE_REF_LOCAL: case P_VAR_STORE: case P_VAR: case P_BLOCK_VAR:
      case P_BLOCK_VAR_STORE: case P_FOR_TO: case P_FOR_DOWNTO: case P_FOR_NEXT: case P_FOREACH_VAR:
      case P_FOREACH_KEY: case P_CATCH:
        w.insert(n); break;
      case P_STORE_MODULE: w.insert(funzione?"m:"+n:n); break;
      case P_STORE: w.insert(n); w.insert("m:"+n); break;
      case P_STORE_RESULT: w.insert("result"); break;
      case P_CALL: case P_LOADX: case P_STOREX: case P_SLICE: case P_STORESLICE: case P_IS:
        mod=true; break;
    }
  }
}

// ---------------------------------------------------------------------------------------------
// lo stato e l'esecuzione simbolica (D3)

// t: il tipo dichiarato (controlla le scritture); tv: i valori che lo slot puo' avere. Differiscono
// per var int! x senza valore: VAR non controlla, quindi lo slot resta nil finche' non si scrive
struct Var { Val v; Ty t=T_UNK; Ty tv=T_UNK; bool cost=false, rif=false; };

struct Stato {
  bool vivo=true;
  string pc="true";
  bool approx=false;
  map<string,Var> vars;
  vector<Val> pila;
};

struct Cornice { Stato entrata; set<string> w; bool mod=false; };

enum Modo { M_UNITA, M_TESTA, M_CODA };

struct Esec {
  shared_ptr<Ctx> ctx;
  bool funzione;            // unita' di una func/proc: le variabili di modulo sono "m:<nome>"
  Unita* u;                 // l'unita' (nullptr per il modulo)
  Modo modo=M_UNITA;
  int profondita=0;
  int rigaChiamata=0; long seqChiamata=0; string nomeChiamata;
  Stato st;
  map<int,vector<Stato>> pend;
  set<int> teste;
  map<int,int> fineCiclo;
  vector<Cornice> cornici;
  map<size_t,vector<string>> foreachNomi;   // profondita' dell'iteratore -> variabili
  int riga=0;
  long seq=0;
  vector<pair<string,Val>> ingressi;

  Esec(shared_ptr<Ctx> c,bool f,Unita* un):ctx(c),funzione(f),u(un){}

  Ctx& C(){ return *ctx; }

  [[noreturn]] void interrompi(const string& m){ throw Interrotto{m}; }

  Val pop(){
    if (st.pila.empty()) interrompi("stack");
    Val v=st.pila.back(); st.pila.pop_back(); return v;
  }
  Val& cima(int k=0){
    if ((int)st.pila.size()<=k) interrompi("stack");
    return st.pila[st.pila.size()-1-k];
  }
  void push(const Val& v){ st.pila.push_back(v); }

  void assumi(const string& c){
    if (c=="true") return;
    st.pc=C().def("Bool",eAnd(st.pc,c));
    if (st.pc=="false") st.vivo=false;
  }

  // un obbligo: in M_UNITA si registra; in testa/coda di una chiamata solo i pre (in testa); poi si assume ok
  void obbligo(const string& nome,const string& ok,const string& cattivo,bool negato,bool approx,bool registra=true){
    if (!st.vivo) return;
    // un controllo implicito sempre vero non si elenca; assert, pre e post scritti si', anche ovvi
    bool scritto=nome=="assert" || nome=="post" || nome.compare(0,7,"pre of ")==0;
    if (ok=="true" && !scritto) return;
    bool mostra=registra && (modo==M_UNITA || (modo==M_TESTA && nome.compare(0,7,"pre of ")==0));
    if (mostra) {
      Obbligo o;
      o.riga=modo==M_UNITA?riga:rigaChiamata;
      o.seq=modo==M_UNITA?seq:seqChiamata;
      o.nome=nome; o.ok=ok; o.cattivo=cattivo; o.negato=negato;
      o.pc=st.pc; o.approx=approx || st.approx;
      o.ingressi=ingressi; o.ctx=ctx;
      obblighi.push_back(o);
    }
    // l'esecuzione prosegue solo se non c'e' stato un errore
    assumi(negato?ok:eNot(cattivo));
  }

  void operando(const string& ok,const string& cattivo,bool approx){
    obbligo("operand",ok,cattivo,false,approx);
  }

  bool booleano(const Val& v){ return v.tag=="2"; }

  // la condizione di IF_FALSE/IF_AND/IF_OR/NOT: un bool, altrimenti errore
  void richiediBool(const Val& v){
    if (booleano(v)) return;
    obbligo("operand",tagE(v,2),eNot(tagE(v,2)),true,v.approx);
  }

  void controllaTipo(const string& nome,Ty t,const Val& v){
    if (!tipoControllato(t)) return;
    string ok=vincolo(t,v);
    obbligo("type of "+nomeVisibile(nome),ok,eNot(ok),true,v.approx);
  }

  // il valore che finisce in uno slot del tipo t (la promozione a float e i tipi sconosciuti)
  Val adatta(Ty t,const Val& v){
    if (t==T_OTHER || t==T_OTHERN) {
      if (v.tag=="3" || v.tag=="0") return v;
      return nuovoDi(C(),t,true);
    }
    if (t==T_UNK) return nuovoDi(C(),t,true);
    return v;
  }

  // gli effetti di una chiamata: variabili di modulo e parametri @ qualunque
  void effetti(){
    for (auto it=st.vars.begin();it!=st.vars.end();) {
      Var& x=it->second;
      if (funzione && it->first.compare(0,2,"m:")==0) { it=st.vars.erase(it); continue; }
      if (!x.cost && (x.rif || !funzione)) x.v=nuovoDi(C(),x.tv,true);
      ++it;
    }
    st.approx=true;
  }

  // v appartiene al tipo t (regole di is), per IS e CASE_TYPE: int, int!, bool, bool!, any si
  // decidono sul tag; gli altri tipi danno un booleano sconosciuto, come una chiamata (un with
  // esegue codice)
  string appartiene(const Val& v,const Val& t,bool& approx){
    approx=v.approx;
    if (t.tipo && (t.ty==T_INT || t.ty==T_INTN)) return tagE(v,1);
    if (t.tipo && (t.ty==T_BOOL || t.ty==T_BOOLN)) return tagE(v,2);
    if (t.tipo && t.ty==T_ANY) return "true";
    effetti();
    approx=true;
    return C().nuovo("Bool","b");
  }

  // s con le variabili di w (e, se mod, quelle toccate da una chiamata) qualunque
  Stato havoc(const Stato& s,const set<string>& w,bool mod){
    Stato salva=st;
    st=s;
    for (const string& n:w) {
      auto it=st.vars.find(n);
      if (it==st.vars.end()) continue;
      if (it->second.t==T_UNK) mod=true;
      if (funzione && n.compare(0,2,"m:")==0) { st.vars.erase(it); continue; }
      if (!it->second.cost) it->second.v=nuovoDi(C(),it->second.tv,true);
    }
    if (mod) effetti();
    st.approx=true;
    Stato r=st;
    st=salva;
    return r;
  }

  // ---- fusione alle LABEL

  Val unisciVal(const vector<const Val*>& vs,const vector<string>& pcs){
    bool tutti=true, approx=false, opaco=false;
    for (const Val* v:vs) { if (!ugualiVal(*v,*vs[0])) tutti=false; approx|=v->approx; opaco|=v->opaco; }
    if (tutti) { Val r=*vs[0]; r.approx=approx; r.opaco=opaco; return r; }
    for (const Val* v:vs) if (v->tipo || !v->func.empty() || !v->rif.empty()) {
      bool soloTipi=true;
      for (const Val* w:vs) if (!w->tipo) soloTipi=false;
      if (soloTipi) return vTipo(T_UNK);
      Val r=nuovoDi(C(),T_UNK,true);
      return r;
    }
    Val r;
    string t=vs.back()->tag, i=vs.back()->i, b=vs.back()->b;
    for (int k=(int)vs.size()-2;k>=0;k--) {
      t=eIte(pcs[k],vs[k]->tag,t);
      i=eIte(pcs[k],vs[k]->i,i);
      b=eIte(pcs[k],vs[k]->b,b);
    }
    r.tag=C().def("Int",t); r.i=C().def("Int",i); r.b=C().def("Bool",b);
    r.approx=approx; r.opaco=opaco;
    return r;
  }

  void unisci(vector<Stato>& v){
    vector<Stato*> vivi;
    for (Stato& s:v) if (s.vivo && s.pc!="false") vivi.push_back(&s);
    if (vivi.empty()) { st=Stato(); st.vivo=false; return; }
    if (vivi.size()==1) { st=*vivi[0]; return; }
    Stato r;
    vector<string> pcs;
    string pc="false";
    for (Stato* s:vivi) { pcs.push_back(s->pc); pc=eOr(pc,s->pc); r.approx|=s->approx; }
    r.pc=C().def("Bool",pc);
    for (Stato* s:vivi) if (s->pila.size()!=vivi[0]->pila.size()) interrompi("stack at a label");
    for (size_t k=0;k<vivi[0]->pila.size();k++) {
      vector<const Val*> vs;
      for (Stato* s:vivi) vs.push_back(&s->pila[k]);
      r.pila.push_back(unisciVal(vs,pcs));
    }
    for (auto& kv:vivi[0]->vars) {
      vector<const Val*> vs;
      bool ovunque=true;
      for (Stato* s:vivi) {
        auto it=s->vars.find(kv.first);
        if (it==s->vars.end()) { ovunque=false; break; }
        vs.push_back(&it->second.v);
      }
      if (!ovunque) continue;
      Var x=kv.second;
      for (Stato* s:vivi) if (s->vars[kv.first].tv!=x.tv) x.tv=conNil(x.tv);
      x.v=unisciVal(vs,pcs);
      r.vars[kv.first]=x;
    }
    st=r;
  }

  // un salto condizionato: lo stato con la condizione c va alla LABEL l (perso se e' all'indietro)
  void salta(int l,int qui,const string& c,bool approx,bool tieni=false,const Val* valore=nullptr){
    auto p=posLabel.find(l);
    if (p==posLabel.end()) interrompi("label");
    if (p->second>qui) {
      Stato s=st;
      s.pc=C().def("Bool",eAnd(st.pc,c));
      s.approx|=approx;
      if (tieni && valore) s.pila.push_back(*valore);
      if (s.pc!="false") pend[l].push_back(s);
    }
    (void)tieni;
    assumi(eNot(c));
    st.approx|=approx;
  }

  // ---- variabili

  string chiaveModulo(const string& n){ return funzione?"m:"+n:n; }

  Val leggiModulo(const string& n){
    if (funzione) {
      auto f=funcModulo.find(n);
      if (f!=funcModulo.end() && tipiModulo.find(n)==tipiModulo.end()) { Val v; v.tag="3"; v.opaco=true; v.func=n; return v; }
      auto it=st.vars.find("m:"+n);
      if (it!=st.vars.end()) return it->second.v;
      auto t=tipiModulo.find(n);
      auto tv=valoriModulo.find(n);
      Var x;
      x.t=t==tipiModulo.end()?T_UNK:t->second;
      x.tv=tv==valoriModulo.end()?T_UNK:tv->second;
      x.v=nuovoDi(C(),x.tv,true);
      st.vars["m:"+n]=x;
      // nel controesempio solo le variabili dichiarate (non i simboli di import, le classi...)
      if (t!=tipiModulo.end()) ingressi.push_back({n,x.v});
      return x.v;
    }
    return leggi(n);
  }

  Val leggi(const string& n){
    auto it=st.vars.find(n);
    if (it!=st.vars.end()) return it->second.v;
    st.approx=true;
    return nuovoDi(C(),T_UNK,true);
  }

  void scrivi(const string& chiave,const string& nome,const Val& v){
    auto it=st.vars.find(chiave);
    if (it==st.vars.end()) {
      if (funzione && chiave.compare(0,2,"m:")==0) {
        auto t=tipiModulo.find(nome);
        if (t!=tipiModulo.end()) {
          Var x; x.t=t->second; x.tv=valoriModulo[nome];
          controllaTipo(nome,x.t,v);
          x.v=adatta(x.t,v);
          st.vars[chiave]=x;
          return;
        }
      }
      // uno slot che non si conosce: forse con un tipo che adatta il valore
      st.approx=true;
      return;
    }
    Var& x=it->second;
    controllaTipo(nome,x.t,v);
    x.v=adatta(x.t,v);
    if (x.t==T_UNK) effetti();
  }

  // conValore: VAR_STORE (controlla il tipo); senza, VAR: lo slot e' nil e nessuno lo controlla
  void dichiara(const string& n,Ty t,const Val& v,bool conValore){
    Var x; x.t=t; x.tv=conValore?t:conNil(t);
    if (conValore) controllaTipo(n,t,v);
    x.v=adatta(t,v);
    st.vars[n]=x;
    if (!funzione) {
      tipiModulo[n]=t;
      auto p=valoriModulo.find(n);
      valoriModulo[n]=p==valoriModulo.end()?x.tv:(p->second==x.tv?x.tv:conNil(x.tv));
    }
  }

  // ---- operazioni

  // + - * fra interi, o un valore opaco se un operando non e' un intero
  Val aritmetica(int code,const Val& a,const Val& b){
    bool approx=a.approx || b.approx || a.opaco || b.opaco;
    string entrambi=eAnd(tagE(a,1),tagE(b,1));
    string cattivo=eOr(eOr(tagE(a,0),tagE(a,2)),eAnd(tagE(a,1),eOr(tagE(b,0),tagE(b,2))));
    if (code==P_PLUS || code==P_MINUS || code==P_MULT || code==P_DIV || code==P_IDIV || code==P_MOD)
      operando(entrambi,cattivo,approx);
    string r;
    if (code==P_PLUS) r=eOp("+",a.i,b.i);
    else if (code==P_MINUS) r=eOp("-",a.i,b.i);
    else if (code==P_MULT) r=eOp("*",a.i,b.i);
    else {
      obbligo("division by zero",eOr(eNot(entrambi),eNot(eEq(b.i,"0"))),eAnd(entrambi,eEq(b.i,"0")),false,approx);
      // la divisione tronca verso zero (C++), il resto ha il segno del dividendo
      string aa=C().def("Int",eIte(eOp(">=",a.i,"0"),a.i,"(- "+a.i+")"));
      string bb=C().def("Int",eIte(eOp(">=",b.i,"0"),b.i,"(- "+b.i+")"));
      string q0=C().def("Int",eIte(eEq(b.i,"0"),"0",eOp("div",aa,bb)));
      string q=eIte(eEq(eOp(">=",a.i,"0"),eOp(">=",b.i,"0")),q0,"(- "+q0+")");
      if (code==P_MOD) {
        string qq=C().def("Int",q);
        r=eOp("-",a.i,eOp("*",b.i,qq));
      } else r=q;
    }
    if (code!=P_MOD) {
      string rr=C().def("Int",r);
      obbligo("overflow",eOr(eNot(entrambi),nelRange(rr)),eAnd(entrambi,eNot(nelRange(rr))),false,approx);
      r=rr;
    }
    Val v;
    v.tag=C().def("Int",eIte(entrambi,"1","3"));
    v.i=C().def("Int",r);
    v.approx=a.approx || b.approx;
    v.opaco=a.opaco || b.opaco;
    if (v.tag=="1") v.opaco=false;
    if (v.opaco) v.approx=true;
    return v;
  }

  Val confronto(int code,const Val& a,const Val& b){
    bool approx=a.approx || b.approx || a.opaco || b.opaco;
    string entrambi=eAnd(tagE(a,1),tagE(b,1));
    string cattivo=eOr(eOr(tagE(a,0),tagE(a,2)),eAnd(tagE(a,1),eOr(tagE(b,0),tagE(b,2))));
    operando(entrambi,cattivo,approx);
    const char* op=code==P_LT?"<":code==P_LE?"<=":code==P_GT?">":">=";
    string fresco=a.opaco || b.opaco?C().nuovo("Bool","b"):"false";
    Val v=vBool(C().def("Bool",eIte(entrambi,eOp(op,a.i,b.i),fresco)),a.approx || b.approx || a.opaco || b.opaco);
    return v;
  }

  // = e <>: con un nil sono sempre definiti (change uguaglianza-nil); un int o un bool a sinistra
  // con un valore non nil di altro tipo e' un errore (un float a destra di un int no: sconosciuto)
  Val uguale(bool diverso,const Val& a,const Val& b){
    bool approx=a.approx || b.approx || a.opaco || b.opaco;
    string conNil=eOr(tagE(a,0),tagE(b,0));
    string ok=eOr(conNil,eOr(eAnd(tagE(a,1),tagE(b,1)),eAnd(tagE(a,2),tagE(b,2))));
    string cattivo=eOr(eAnd(tagE(a,1),tagE(b,2)),eAnd(tagE(a,2),eOr(tagE(b,1),tagE(b,3))));
    operando(ok,cattivo,approx);
    string fresco=a.opaco || b.opaco?C().nuovo("Bool","b"):"false";
    string r=eIte(conNil,eAnd(tagE(a,0),tagE(b,0)),
             eIte(eAnd(tagE(a,1),tagE(b,1)),eEq(a.i,b.i),
             eIte(eAnd(tagE(a,2),tagE(b,2)),eEq(a.b,b.b),fresco)));
    if (diverso) r=eNot(r);
    return vBool(C().def("Bool",r),approx);
  }

  // ---- chiamate (D5)

  void chiamata(int k,int qui){
    long long n=prg[qui].n;
    int narg=(int)n;
    if ((int)st.pila.size()<narg+1) interrompi("stack");
    vector<Val> arg(st.pila.end()-narg,st.pila.end());
    Val callee=st.pila[st.pila.size()-narg-1];
    st.pila.resize(st.pila.size()-narg-1);
    auto f=funcModulo.find(callee.func);
    if (!prg[qui].callConFlag && !callee.func.empty() && f!=funcModulo.end() && profondita<3) {
      Unita& g=unita[f->second];
      bool risolvibile=g.ok && narg<=(int)g.parms.size();
      for (const Parm& p:g.parms) if (p.rif || p.variadico) risolvibile=false;
      if (risolvibile) { chiamataRisolta(g,arg,qui); return; }
    }
    // non risolta
    for (const Val& a:arg) if (!a.rif.empty()) {
      auto it=st.vars.find(a.rif);
      if (it!=st.vars.end() && !it->second.cost) it->second.v=nuovoDi(C(),it->second.tv,true);
      if (funzione) st.vars.erase("m:"+a.rif);
    }
    effetti();
    push(nuovoDi(C(),T_UNK,true));
    (void)k;
  }

  void chiamataRisolta(Unita& g,const vector<Val>& arg,int qui){
    for (size_t j=0;j<arg.size();j++) controllaTipo(g.parms[j].nome,g.parms[j].t,arg[j]);
    Esec testa(ctx,true,&g);
    testa.modo=M_TESTA;
    testa.profondita=profondita+1;
    testa.rigaChiamata=modo==M_UNITA?riga:rigaChiamata;
    testa.seqChiamata=modo==M_UNITA?qui:seqChiamata;
    testa.nomeChiamata=g.nome;
    testa.st.pc=st.pc;
    testa.st.approx=st.approx;
    testa.st.vivo=st.vivo;
    for (size_t j=0;j<g.parms.size();j++) {
      Var x; x.t=g.parms[j].t; x.tv=x.t;
      x.v=j<arg.size()?adatta(x.t,arg[j]):nuovoDi(C(),x.t,true);
      testa.st.vars[g.parms[j].nome]=x;
    }
    bool codaOk=g.codaOk;
    try {
      testa.esegui(g.corpo,g.testaFine);
      st.pc=testa.st.pc;
      if (!testa.st.vivo) st.vivo=false;
    } catch (Interrotto&) {
      obbligo("pre of "+g.nome,"false","false",false,true);
      codaOk=false;
    }
    effetti();
    Val r=g.func?nuovoDi(C(),conNil(g.ris),true):vNil();
    if (codaOk && st.vivo && g.func) {
      Esec coda(ctx,true,&g);
      coda.modo=M_CODA;
      coda.profondita=profondita+1;
      coda.rigaChiamata=testa.rigaChiamata;
      coda.seqChiamata=testa.seqChiamata;
      coda.st.pc=st.pc;
      coda.st.approx=st.approx;
      for (auto& kv:testa.st.vars) {
        if (kv.first.compare(0,2,"m:")==0) continue;
        Var x=kv.second;
        if (g.scrittiCorpo.count(kv.first)) x.v=nuovoDi(C(),x.tv,true);
        coda.st.vars[kv.first]=x;
      }
      Var rv; rv.t=conNil(g.ris); rv.tv=rv.t; rv.v=r;
      coda.st.vars["result"]=rv;
      try {
        coda.esegui(g.codaInizio,g.fine);
        if (coda.st.vivo) st.pc=coda.st.pc;
      } catch (Interrotto&) {}
    }
    push(r);
  }

  // ---- il ciclo principale

  void esegui(int a,int b){
    // teste dei cicli: LABEL raggiunte da un salto all'indietro
    for (int k=a;k<b;k++) if (eSalto(prg[k].code)) {
      long long l=prg[k].code==P_CASE || prg[k].code==P_CASE_TYPE || prg[k].code==P_FOR_TEST || prg[k].code==P_FOREACH_NEXT ||
                  prg[k].code==P_GOTO || prg[k].code==P_IF_FALSE || prg[k].code==P_IF_AND || prg[k].code==P_IF_OR?prg[k].n:0;
      auto p=posLabel.find((int)l);
      if (p!=posLabel.end() && p->second<k && p->second>=a) {
        if (prg[k].code!=P_GOTO && prg[k].code!=P_IF_FALSE) interrompi(string("backward ")+pcodetxt[prg[k].code]);
        teste.insert((int)l);
        fineCiclo[(int)l]=max(fineCiclo[(int)l],k);
      }
    }
    for (int k=a;k<b;k++) {
      const Ins& x=prg[k];
      seq=k;
      if (x.code==P_LINE) { riga=(int)x.n; continue; }
      if (x.code==P_LABEL) {
        int l=(int)x.n;
        vector<Stato> v;
        auto p=pend.find(l);
        if (p!=pend.end()) { v=p->second; pend.erase(p); }
        if (st.vivo) v.push_back(st);
        unisci(v);
        if (st.vivo && teste.count(l)) {
          set<string> w; bool mod=false;
          scritti(k,fineCiclo[l]+1,funzione,w,mod);
          st=havoc(st,w,mod);
        }
        continue;
      }
      if (x.code==P_FINALLY) {
        if (cornici.empty()) interrompi("finally");
        Cornice& c=cornici.back();
        if (c.entrata.vivo) {
          st=havoc(c.entrata,c.w,c.mod);
          push(nuovoDi(C(),T_UNK,true));
        } else st.vivo=false;
        continue;
      }
      if (x.code==P_TRY) {
        Cornice c;
        c.entrata=st;
        scritti(k,fineDi[k]+1,funzione,c.w,c.mod);
        if (st.vivo) {
          Stato seme=havoc(st,c.w,c.mod);
          seme.pila.push_back(vOpaco());
          int lc=atoi(x.op.c_str());
          pend[lc].push_back(seme);
        }
        cornici.push_back(c);
        continue;
      }
      if (x.code==P_ENDFINALLY) {
        if (cornici.empty()) interrompi("endfinally");
        cornici.pop_back();
        if (st.vivo) pop();
        continue;
      }
      if (x.code==P_FUNC || x.code==P_PROC) {
        // nel codice di modulo: la dichiarazione; il corpo e' un'altra unita'
        if (st.vivo) {
          if (x.code==P_FUNC) pop();
          Var v; v.cost=true; v.v=vOpaco(); v.v.func=x.op;
          st.vars[x.op]=v;
        }
        k=fineDi[k];
        continue;
      }
      if (x.code==P_GENERIC_FUNC) {
        // una func/proc generica (change funzioni-generiche): toglie i vincoli, dichiara il template
        // (opaco: le chiamate alle istanziazioni non sono risolte); firma e corpo non girano qui
        int g=funzioneGenerica(k);
        if (g<0) interrompi("GENERIC_FUNC");
        if (st.vivo) {
          for (int j=vincoliGenerico(x.op);j>0;j--) pop();
          Var v; v.cost=true; v.v=vOpaco(); st.vars[prg[g].op]=v;
        }
        k=fineDi[g];
        continue;
      }
      if (x.code==P_CLASS || x.code==P_GENERIC_CLASS) {
        // una classe generica (change classi-generiche): toglie i vincoli, dichiara il template
        if (st.vivo) {
          if (x.code==P_GENERIC_CLASS) for (int j=vincoliGenerico(x.op);j>0;j--) pop();
          Var v; v.cost=true; v.v=vOpaco(); st.vars[primaParola(x.op)]=v;
        }
        k=fineDi[k];
        continue;
      }
      if (!st.vivo) {
        if (x.code==P_WITH_TYPE) k=fineDi[k];
        continue;
      }
      passo(k);
    }
  }

  void passo(int& k){
    const Ins& x=prg[k];
    string nome=primaParola(x.op);
    switch (x.code) {
      case P_NIL: push(vNil()); return;
      case P_TRUE: push(vBool("true")); return;
      case P_FALSE: push(vBool("false")); return;
      case P_INT_CONST: {
        errno=0;
        char* fine=nullptr;
        long long v=strtoll(x.op.c_str(),&fine,10);
        if (errno!=0 || *fine!='\0') interrompi("INT_CONST");
        push(vInt(intLit(v)));
        return;
      }
      case P_STR_CONST: case P_FLOAT_CONST: case P_DATE_CONST: case P_DATETIME_CONST: case P_TIME_CONST:
        push(vOpaco()); return;
      case P_INT_TYPE: push(vTipo(T_INT)); return;
      case P_BOOL_TYPE: push(vTipo(T_BOOL)); return;
      case P_ANY_TYPE: push(vTipo(T_ANY)); return;
      case P_STR_TYPE: case P_FLOAT_TYPE: case P_DATE_TYPE: case P_DATETIME_TYPE: case P_TIME_TYPE:
        push(vTipo(T_OTHER)); return;
      case P_NOT_TYPE: { Val t=pop(); push(vTipo(t.tipo?nonNil(t.ty):T_UNK)); return; }
      case P_ARRAY_TYPE: case P_DICT_TYPE: case P_TUPLE_TYPE: case P_OR_TYPE: case P_FUNC_TYPE:
      case P_PROC_TYPE: {
        int po,pu; effetto(x,po,pu);
        for (int j=0;j<po;j++) pop();
        push(vTipo(x.code==P_OR_TYPE?T_UNK:T_OTHER));
        return;
      }
      case P_PARMNAME: return;
      case P_WITH_TYPE: pop(); k=fineDi[k]; push(vTipo(T_UNK)); return;
      case P_POP: pop(); return;
      case P_PRINT: for (long long j=0;j<x.n;j++) pop(); return;
      case P_CONST: {
        auto it=st.vars.find(nome);
        if (it!=st.vars.end()) it->second.cost=true;
        return;
      }
      case P_LOAD_LOCAL: case P_LOAD_REF_LOCAL: push(leggi(nome)); return;
      case P_LOAD_MODULE: push(leggiModulo(nome)); return;
      case P_LOAD_RESULT: push(leggi("result")); return;
      case P_LOAD: {
        auto it=st.vars.find(nome);
        if (it!=st.vars.end()) push(it->second.v);
        else { st.approx=true; push(nuovoDi(C(),T_UNK,true)); }
        return;
      }
      case P_LOADREF: { st.approx=true; Val v=vOpaco(); v.rif=nome; push(v); return; }
      case P_THIS: case P_THISMODULE: case P_BUILTIN_MOD: case P_NAMEDPARM: push(vOpaco()); return;
      case P_STORE_LOCAL: case P_STORE_REF_LOCAL: scrivi(nome,nome,cima()); return;
      case P_STORE_MODULE: scrivi(chiaveModulo(nome),nome,cima()); return;
      case P_STORE: {
        if (st.vars.count(nome)) scrivi(nome,nome,cima());
        else {
          // per nome: un campo o una variabile di modulo; e' come una chiamata
          effetti();
        }
        return;
      }
      case P_STORE_RESULT: scrivi("result","result",cima()); return;
      case P_VAR: case P_BLOCK_VAR: {
        Val t=cima();
        dichiara(nome,t.tipo?t.ty:T_UNK,vNil(),false);
        return;
      }
      case P_VAR_STORE: case P_BLOCK_VAR_STORE: {
        Val v=pop();
        Val t=cima();
        dichiara(nome,t.tipo?t.ty:T_UNK,v,true);
        return;
      }
      case P_PLUS: case P_MINUS: case P_MULT: case P_DIV: case P_IDIV: case P_MOD: {
        Val b=pop(), a=pop();
        push(aritmetica(x.code,a,b));
        return;
      }
      case P_LT: case P_LE: case P_GT: case P_GE: {
        Val b=pop(), a=pop();
        push(confronto(x.code,a,b));
        return;
      }
      case P_EQ: case P_NE: {
        Val b=pop(), a=pop();
        push(uguale(x.code==P_NE,a,b));
        return;
      }
      case P_LT_LT: case P_LE_LT: case P_LT_LE: case P_LE_LE: {
        Val c=pop(), b=pop(), a=pop();
        bool approx=a.approx || b.approx || c.approx || a.opaco || b.opaco || c.opaco;
        string tutti=eAnd(tagE(a,1),eAnd(tagE(b,1),tagE(c,1)));
        string cattivo="false";
        for (const Val* v:{&a,&b,&c}) cattivo=eOr(cattivo,eOr(tagE(*v,0),tagE(*v,2)));
        operando(tutti,cattivo,approx);
        const char* o1=x.code==P_LT_LT || x.code==P_LT_LE?"<":"<=";
        const char* o2=x.code==P_LT_LT || x.code==P_LE_LT?"<":"<=";
        string fresco=approx?C().nuovo("Bool","b"):"false";
        push(vBool(C().def("Bool",eIte(tutti,eAnd(eOp(o1,a.i,b.i),eOp(o2,b.i,c.i)),fresco)),approx));
        return;
      }
      case P_UMINUS: {
        Val a=pop();
        bool approx=a.approx || a.opaco;
        operando(tagE(a,1),eOr(tagE(a,0),tagE(a,2)),approx);
        string r=C().def("Int","(- "+a.i+")");
        obbligo("overflow",eOr(eNot(tagE(a,1)),eNot(eEq(a.i,MINIMO))),eAnd(tagE(a,1),eEq(a.i,MINIMO)),false,approx);
        Val v;
        v.tag=C().def("Int",eIte(tagE(a,1),"1","3"));
        v.i=r; v.approx=approx; v.opaco=a.opaco && v.tag!="1";
        push(v);
        return;
      }
      case P_NOT: {
        Val a=pop();
        richiediBool(a);
        push(vBool(C().def("Bool",eNot(a.b)),a.approx));
        return;
      }
      case P_IS: {
        Val t=pop(), v=pop();
        bool approx;
        string c=appartiene(v,t,approx);
        push(vBool(c,approx));
        return;
      }
      case P_CASE_TYPE: {
        // switch type: come IS, ma il selettore resta sulla pila e si salta se appartiene
        Val t=pop();
        Val& s=cima();
        bool approx;
        string c=appartiene(s,t,approx);
        salta((int)x.n,k,c,approx);
        return;
      }
      case P_IF_FALSE: {
        Val c=pop();
        richiediBool(c);
        salta((int)x.n,k,eNot(c.b),c.approx);
        return;
      }
      case P_IF_AND: case P_IF_OR: {
        Val c=pop();
        richiediBool(c);
        // il valore resta sulla pila solo nel ramo che salta
        salta((int)x.n,k,x.code==P_IF_AND?eNot(c.b):c.b,c.approx,true,&c);
        return;
      }
      case P_GOTO: {
        auto p=posLabel.find((int)x.n);
        if (p==posLabel.end()) interrompi("label");
        if (p->second>k) pend[(int)x.n].push_back(st);
        st.vivo=false;
        return;
      }
      case P_CASE: {
        Val c=pop();
        Val& s=cima();
        bool approx=s.approx || c.approx || s.opaco || c.opaco;
        string fresco=approx?C().nuovo("Bool","b"):"false";
        string m=eAnd(eEq(s.tag,c.tag),eOr(tagE(s,0),eOr(eAnd(tagE(s,1),eEq(s.i,c.i)),
                 eOr(eAnd(tagE(s,2),eEq(s.b,c.b)),eAnd(tagE(s,3),fresco)))));
        salta((int)x.n,k,C().def("Bool",m),approx);
        return;
      }
      case P_ASSERT: case P_POST: case P_PRE: case P_ASSUME: {
        if (x.n==2) pop();
        Val c=pop();
        string ok=eAnd(tagE(c,2),c.b);
        bool approx=c.approx || c.opaco;
        if (x.code==P_ASSERT) obbligo("assert",ok,eNot(ok),true,approx);
        else if (x.code==P_POST) {
          if (modo==M_CODA) assumi(ok);
          else obbligo("post",ok,eNot(ok),true,approx);
        } else if (x.code==P_PRE) {
          // il pre di un blocco begin e' un obbligo dove si entra nel blocco (testa e coda di una
          // funzione non contengono blocchi)
          if (inBlocco[k]>0) { if (modo==M_UNITA) obbligo("pre",ok,eNot(ok),true,approx); else assumi(ok); }
          else if (modo==M_TESTA) obbligo("pre of "+nomeChiamata,ok,eNot(ok),true,approx);
          else assumi(ok);
        } else assumi(ok);
        return;
      }
      case P_CALL: chiamata(0,k); return;
      case P_ARRAY: case P_DICT: case P_TUPLE: {
        int po,pu; effetto(x,po,pu);
        for (int j=0;j<po;j++) pop();
        push(vOpaco());
        return;
      }
      case P_NOMI: pop(); push(vOpaco()); return;
      case P_FOR_TO: case P_FOR_DOWNTO: {
        Val passo_=pop(), fine=pop(), inizio=pop();
        assumi(eAnd(tagE(inizio,1),eAnd(tagE(fine,1),tagE(passo_,1))));
        assumi(eOp(x.code==P_FOR_TO?">":"<",passo_.i,"0"));
        if (inizio.approx || fine.approx || passo_.approx) st.approx=true;
        scrivi(nome,nome,inizio);
        push(fine); push(passo_);
        return;
      }
      case P_FOR_TEST: {
        Val v=pop();
        Val passo_=cima(0), fine=cima(1);
        assumi(tagE(v,1));
        string dentro=eIte(eOp(">",passo_.i,"0"),eOp("<=",v.i,fine.i),eOp(">=",v.i,fine.i));
        salta((int)x.n,k,C().def("Bool",eNot(dentro)),v.approx || fine.approx);
        return;
      }
      case P_FOR_NEXT: {
        Val passo_=cima(0);
        Val v=leggi(nome);
        Val r=aritmetica(P_PLUS,v,passo_);
        scrivi(nome,nome,r);
        return;
      }
      case P_FOREACH_INIT: {
        int po,pu; effetto(x,po,pu);
        for (int j=0;j<po;j++) pop();
        st.approx=true;
        push(vOpaco());
        foreachNomi[st.pila.size()].clear();
        return;
      }
      case P_FOREACH_VAR: case P_FOREACH_KEY: foreachNomi[st.pila.size()].push_back(nome); return;
      case P_FOREACH_NEXT: {
        salta((int)x.n,k,C().nuovo("Bool","b"),true);
        // ogni giro assegna con le regole di STORE: con --typecheck il valore e' del tipo
        // dichiarato (for each int! v: mai nil, anche se BLOCK_VAR lo dichiara senza valore)
        for (const string& n:foreachNomi[st.pila.size()]) {
          auto it=st.vars.find(n);
          if (it!=st.vars.end()) it->second.v=nuovoDi(C(),it->second.t,true);
        }
        return;
      }
      case P_COMPR_APPEND: { int po,pu; effetto(x,po,pu); for (int j=0;j<po;j++) pop(); return; }
      case P_ENDTRY: case P_ENDCATCH: st.vivo=false; return;
      case P_CATCH: {
        pop();
        string ln=secondaParola(x.op);
        salta(atoi(ln.c_str()),k,C().nuovo("Bool","b"),true);
        Var e; e.t=T_OTHER; e.tv=T_OTHER; e.v=vOpaco();
        st.vars[nome]=e;
        return;
      }
      case P_RAISE: for (long long j=0;j<x.n;j++) pop(); st.vivo=false; return;
      case P_TYPEDECL: pop(); return;
      case P_ENUM: return;
      case P_BEGIN: case P_ENDBEGIN: return;    // segnano il blocco: nessun effetto (inBlocco)
      case P_LOCAL: return;                     // nomi-locali: vale solo per gli accessi con il punto
      case P_CLASS_WITH: case P_GUARD: return;  // stati-classi: registrano lo stato a runtime
      case P_PURE: return;                      // funzioni-pure: solo un marcatore per l'interprete
      case P_IMPORT: case P_FROM: {
        int po,pu; effetto(x,po,pu);
        for (int j=0;j<po;j++) pop();
        // si assume che i moduli ci siano: se mancano il programma si ferma qui
        return;
      }
      case P_IMPORTID: push(vOpaco()); return;
      case P_IMPORTIDX: return;
    }
    // un pcode che solleva o esegue codice qualunque: valore opaco ed effetti di chiamata
    int po,pu;
    if (!effetto(x,po,pu)) interrompi(x.code==P_COMMENT?"COMMENT":pcodetxt[x.code]);
    for (int j=0;j<po;j++) pop();
    effetti();
    for (int j=0;j<pu;j++) push(nuovoDi(C(),T_UNK,true));
  }
};

// ---------------------------------------------------------------------------------------------
// la divisione in unita' (D1)

static int fineCorrispondente(int k){
  int c=prg[k].code;
  int apre, chiude1, chiude2=-1;
  if (c==P_FUNC || c==P_PROC) { apre=-1; chiude1=P_ENDFUNC; chiude2=P_ENDPROC; }
  else if (c==P_CLASS || c==P_GENERIC_CLASS) { apre=c; chiude1=P_ENDCLASS; }
  else if (c==P_WITH_TYPE) { apre=P_WITH_TYPE; chiude1=P_ENDWITH; }
  else if (c==P_TRY) { apre=P_TRY; chiude1=P_ENDFINALLY; }
  else return k;
  int prof=0;
  for (int j=k+1;j<(int)prg.size();j++) {
    int d=prg[j].code;
    if ((apre==-1 && (d==P_FUNC || d==P_PROC)) || d==apre) prof++;
    else if (d==chiude1 || d==chiude2 || (apre==-1 && d==P_ABSTRACT)) { if (prof==0) return j; prof--; }   // ABSTRACT chiude una func/proc astratta
  }
  return (int)prg.size()-1;
}

// la coda dei post: all'indietro dal primo POST si cerca dove comincia la sua espressione
static int inizioEspressione(int fineEsclusa,int bisogno,int limite){
  int j=fineEsclusa-1;
  while (j>=limite) {
    const Ins& x=prg[j];
    if (x.code==P_LABEL) {
      auto s=saltiVerso.find((int)x.n);
      if (s==saltiVerso.end()) return -1;
      int primo=j;
      for (int src:s->second) {
        if (prg[src].code!=P_IF_AND && prg[src].code!=P_IF_OR) return -1;
        primo=min(primo,src);
      }
      if (primo>=j) return -1;
      j=primo-1;
      continue;
    }
    int po,pu;
    if (!effetto(x,po,pu) || eSalto(x.code) || x.code==P_POP || x.code==P_ASSERT || x.code==P_PRE ||
        x.code==P_POST || x.code==P_STORE_LOCAL || x.code==P_VAR_STORE) return -1;
    bisogno+=po-pu;
    if (bisogno==0) return j;
    if (bisogno<0) return -1;
    j--;
  }
  return -1;
}

static void dividiInUnita(){
  fineDi.assign(prg.size(),0);
  for (int k=0;k<(int)prg.size();k++) fineDi[k]=fineCorrispondente(k);
  inBlocco.assign(prg.size(),0);
  for (int k=0,d=0;k<(int)prg.size();k++) {
    if (prg[k].code==P_BEGIN) d++;
    inBlocco[k]=d;
    if (prg[k].code==P_ENDBEGIN && d>0) d--;
  }
  int classe=-1, fineClasse=-1;
  string nomeClasse;
  set<int> generiche;                              // i FUNC/PROC di un GENERIC_FUNC
  for (int k=0;k<(int)prg.size();k++)
    if (prg[k].code==P_GENERIC_FUNC) { int g=funzioneGenerica(k); if (g>=0) generiche.insert(g); }
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code==P_CLASS || prg[k].code==P_GENERIC_CLASS) { classe=k; fineClasse=fineDi[k]; nomeClasse=primaParola(prg[k].op); }
    if (k>fineClasse) classe=-1;
    if (prg[k].code!=P_FUNC && prg[k].code!=P_PROC) continue;
    Unita u;
    u.func=prg[k].code==P_FUNC;
    u.metodo=classe>=0;
    u.nome=u.metodo?nomeClasse+"."+prg[k].op:prg[k].op;
    u.inizio=k;
    u.fine=fineDi[k];
    if (u.func) {
      int s=k-1;
      while (s>=0 && prg[s].code!=P_LINE && prg[s].code!=P_ENDFUNC && prg[s].code!=P_ENDPROC && prg[s].code!=P_ABSTRACT &&
             prg[s].code!=P_INHERIT && prg[s].code!=P_POP && prg[s].code!=P_GENERIC_FUNC) s--;
      vector<Ty> p;
      if (valutaTipi(s+1,k,p) && !p.empty()) u.ris=p.back();
    }
    vector<Ty> pila;
    int j=k+1;
    for (;j<u.fine && prg[j].code!=P_ENDPARM;j++) {
      const Ins& x=prg[j];
      if (x.code==P_PARM || x.code==P_PARM_DEFAULT || x.code==P_PARM_REF || x.code==P_PARM_REF_DEFAULT ||
          x.code==P_PARM_VA || x.code==P_PARM_VD) {
        Parm p;
        p.nome=x.op;
        if (pila.empty()) { u.ok=false; break; }
        p.t=pila.back(); pila.pop_back();
        p.def=x.code==P_PARM_DEFAULT || x.code==P_PARM_REF_DEFAULT;
        p.rif=x.code==P_PARM_REF || x.code==P_PARM_REF_DEFAULT;
        p.variadico=x.code==P_PARM_VA || x.code==P_PARM_VD;
        if (p.variadico) p.t=T_OTHERN;
        u.parms.push_back(p);
        if (p.def) { while (j<u.fine && prg[j].code!=P_ENDPARM_DEFAULT) j++; }
        continue;
      }
      if (!valutaTipi(j,j+1,pila)) { u.ok=false; break; }
    }
    u.corpo=j+1;
    u.testaFine=u.corpo;
    int primoPost=-1;
    for (int q=u.corpo;q<u.fine;q++) {
      if (inBlocco[q]>0) continue;                 // pre, post e old dei blocchi begin: non della funzione
      if (prg[q].code==P_PRE || prg[q].code==P_STATE_PRE) u.testaFine=max(u.testaFine,q+1);
      if (prg[q].code==P_VAR_STORE && prg[q].op.compare(0,4,"old.")==0 && q+1<u.fine && prg[q+1].code==P_POP)
        u.testaFine=max(u.testaFine,q+2);
      if (prg[q].code==P_POST && primoPost<0) primoPost=q;
    }
    u.codaInizio=u.fine;
    u.codaOk=true;
    if (primoPost>=0) {
      int s=inizioEspressione(primoPost,(int)prg[primoPost].n,u.testaFine);
      if (s<0) u.codaOk=false;
      else u.codaInizio=s;
    }
    bool mod=false;
    scritti(u.corpo,u.codaInizio,true,u.scrittiCorpo,mod);
    unita.push_back(u);
    if (!u.metodo && !generiche.count(k)) funcModulo[prg[k].op]=(int)unita.size()-1;
  }
}

// ---------------------------------------------------------------------------------------------
// il solver (D6)

static string solver="z3";
static string dirTemp;
static int nQuery=0;

static bool trovaSolver(const string& s){
  if (s.find('/')!=string::npos) return access(s.c_str(),X_OK)==0;
  const char* path=getenv("PATH");
  if (!path) return false;
  string p(path);
  size_t a=0;
  while (a<=p.size()) {
    size_t b=p.find(':',a);
    if (b==string::npos) b=p.size();
    string d=p.substr(a,b-a);
    if (d.empty()) d=".";
    if (access((d+"/"+s).c_str(),X_OK)==0) return true;
    a=b+1;
  }
  return false;
}

static string virgolette(const string& s){
  string r="'";
  for (char c:s) { if (c=='\'') r+="'\\''"; else r+=c; }
  return r+"'";
}

// una s-espressione letta dall'uscita del solver
struct Sexp { string atomo; vector<Sexp> figli; bool lista=false; };

static bool leggiSexp(const string& s,size_t& p,Sexp& r){
  while (p<s.size() && isspace((unsigned char)s[p])) p++;
  if (p>=s.size()) return false;
  if (s[p]=='(') {
    r.lista=true; p++;
    for (;;) {
      while (p<s.size() && isspace((unsigned char)s[p])) p++;
      if (p>=s.size()) return false;
      if (s[p]==')') { p++; return true; }
      Sexp f;
      if (!leggiSexp(s,p,f)) return false;
      r.figli.push_back(f);
    }
  }
  if (s[p]==')') return false;
  size_t a=p;
  while (p<s.size() && !isspace((unsigned char)s[p]) && s[p]!='(' && s[p]!=')') p++;
  r.atomo=s.substr(a,p-a);
  return true;
}

static string valoreSexp(const Sexp& e){
  if (!e.lista) return e.atomo;
  if (e.figli.size()==2 && e.figli[0].atomo=="-") return "-"+valoreSexp(e.figli[1]);
  return "?";
}

// "sat", "unsat", "unknown"; in modello i valori degli ingressi
static string chiedi(const Obbligo& o,const string& obiettivo,string& modello){
  string f=dirTemp+"/q"+to_string(nQuery++)+".smt2";
  {
    ofstream q(f);
    q << "(set-option :produce-models true)\n";
    for (const string& r:o.ctx->righe) q << r << "\n";
    q << "(assert " << o.pc << ")\n";
    q << "(assert " << obiettivo << ")\n";
    q << "(check-sat)\n";
    for (const auto& in:o.ingressi) q << "(get-value (" << in.second.tag << " " << in.second.i << " " << in.second.b << "))\n";
  }
  string out=f+".out";
  string cmd=virgolette(solver)+" -T:10 "+virgolette(f)+" > "+virgolette(out)+" 2>&1";
  int rc=system(cmd.c_str());
  (void)rc;
  ifstream r(out);
  stringstream ss; ss << r.rdbuf();
  string s=ss.str();
  size_t p=0;
  Sexp primo;
  if (!leggiSexp(s,p,primo) || primo.lista) {
    fprintf(stderr,"verify: solver error: %s\n",s.substr(0,200).c_str());
    exit(2);
  }
  string esito=primo.atomo;
  if (esito=="timeout") esito="unknown";
  if (esito!="sat" && esito!="unsat" && esito!="unknown") {
    fprintf(stderr,"verify: solver error: %s\n",s.substr(0,200).c_str());
    exit(2);
  }
  modello.clear();
  if (esito=="sat") {
    vector<string> parti;
    for (const auto& in:o.ingressi) {
      Sexp e;
      if (!leggiSexp(s,p,e) || !e.lista || e.figli.size()!=3) break;
      string t=valoreSexp(e.figli[0].figli.size()==2?e.figli[0].figli[1]:Sexp());
      string i=valoreSexp(e.figli[1].figli.size()==2?e.figli[1].figli[1]:Sexp());
      string b=valoreSexp(e.figli[2].figli.size()==2?e.figli[2].figli[1]:Sexp());
      string v=t=="0"?"nil":t=="1"?i:t=="2"?b:"<other value>";
      parti.push_back(nomeVisibile(in.first)+" = "+v);
    }
    for (size_t k=0;k<parti.size();k++) modello+=(k?", ":"")+parti[k];
  }
  return esito;
}

// ---------------------------------------------------------------------------------------------
// main

static int tuttiOpzione=0, helpOpzione=0;
static const char* solverOpzione=nullptr;
static const cliOpzione tabOpzioni[]={
  {"all",0,NULL,"also list the proved obligations",CLI_OPZIONE,&tuttiOpzione},
  {"solver",0,NULL,"the SMT solver to run (default: z3 in the PATH)",CLI_VALORE,&solverOpzione},
  {"help",'h',NULL,"print this usage",CLI_OPZIONE,&helpOpzione},
};
static const int nOpzioni=sizeof(tabOpzioni)/sizeof(tabOpzioni[0]);

static void uso(FILE* out){
  fprintf(out,"usage: verify [options] <file.pcd>\n");
  fprintf(out,"Proves the contracts, assertions and runtime checks of a cpl2 program without running it.\n");
  cliOpzioni(tabOpzioni,nOpzioni,out);
}

static string nomeModuloDi(const string& fn){
  size_t s=fn.find_last_of("/\\");
  string base=s==string::npos?fn:fn.substr(s+1);
  size_t d=base.rfind('.');
  return d==string::npos?base:base.substr(0,d);
}

int main(int argc,char** argv){
  initpcodetxt();
  const char* pos[1];
  cliScansione sc;
  cliInizia(&sc,argc,argv);
  cliScansiona(&sc,tabOpzioni,nOpzioni,pos,1);
  if (sc.errore!=CLI_ERRORE_NESSUNO) {
    char msg[600];
    cliMessaggioErrore(&sc,msg,sizeof(msg));
    fprintf(stderr,"%s\n",msg);
    uso(stderr);
    return 2;
  }
  if (helpOpzione) { uso(stdout); return 0; }
  if (sc.nPosizionali!=1) { uso(stderr); return 2; }
  string fn=pos[0];
  {
    size_t s=fn.find_last_of("/\\");
    string base=s==string::npos?fn:fn.substr(s+1);
    if (base.find('.')==string::npos) fn+=".pcd";
  }
  ifstream in(fn,ios::binary);
  if (!in.good()) { fprintf(stderr,"verify: cannot open p-code file: %s\n",fn.c_str()); return 2; }
  string line;
  if (!getline(in,line) || line!="#cpl2" PCODE_VERSIONE) {
    if (line.compare(0,5,"#cpl2")==0)                  // p-code cpl2 di un'altra versione (change formato-call)
      fprintf(stderr,"verify: %s: p-code version %s, expected " PCODE_VERSIONE "\n",fn.c_str(),line.c_str()+5);
    else
      fprintf(stderr,"verify: %s is not cpl2 p-code\n",fn.c_str());
    return 2;
  }
  bool finito=false;
  while (getline(in,line)) {
    if (line.empty()) continue;
    Ins x;
    x.code=(unsigned char)line[0]-31;
    x.op=line.substr(1);
    x.n=atoll(x.op.c_str());
    if (x.code==P_CALL) x.callConFlag=x.op.find_first_of("NS")!=string::npos;
    if (x.code<0 || x.code>MAX_PCODE) { fprintf(stderr,"verify: %s has errors\n",fn.c_str()); return 2; }
    prg.push_back(x);
    if (x.code==P_LABEL) posLabel[(int)x.n]=(int)prg.size()-1;
    if (x.code==P_PCODEEND) { finito=true; break; }
  }
  if (!finito) { fprintf(stderr,"verify: %s has errors\n",fn.c_str()); return 2; }
  for (int k=0;k<(int)prg.size();k++) if (eSalto(prg[k].code)) saltiVerso[(int)prg[k].n].push_back(k);
  solver=solverOpzione?solverOpzione:"z3";
  if (!trovaSolver(solver)) { fprintf(stderr,"verify: solver not found: %s\n",solver.c_str()); return 2; }
  nomeModulo=nomeModuloDi(fn);

  dividiInUnita();
  if (getenv("VERIFY_UNITA")) {
    for (const Unita& u:unita)
      fprintf(stderr,"%s %s [%d,%d) testa [%d,%d) coda [%d,%d)%s\n",u.func?"func":"proc",u.nome.c_str(),
              u.inizio,u.fine+1,u.corpo,u.testaFine,u.codaInizio,u.fine,u.codaOk?"":" (coda non usabile)");
  }

  // il codice di modulo per primo: registra i tipi delle variabili del modulo
  {
    Esec e(make_shared<Ctx>(),false,nullptr);
    try { e.esegui(0,(int)prg.size()-1); }
    catch (Interrotto& i) {
      e.obbligo("unsupported "+i.motivo,"false","false",false,true);
    }
  }
  for (Unita& u:unita) {
    Esec e(make_shared<Ctx>(),true,&u);
    e.riga=0;
    for (int k=u.inizio;k>=0;k--) if (prg[k].code==P_LINE) { e.riga=(int)prg[k].n; break; }
    if (!u.ok) { e.obbligo("unsupported parameters","false","false",false,true); continue; }
    for (const Parm& p:u.parms) {
      Var x; x.t=p.t; x.tv=p.t; x.rif=p.rif;
      x.v=nuovoDi(e.C(),p.t,false);
      e.st.vars[p.nome]=x;
      e.ingressi.push_back({p.nome,x.v});
    }
    if (u.func) { Var r; r.t=u.ris; r.tv=conNil(u.ris); r.v=vNil(); e.st.vars["result"]=r; }
    try { e.esegui(u.corpo,u.fine); }
    catch (Interrotto& i) {
      e.obbligo("unsupported "+i.motivo,"false","false",false,true);
    }
  }

  const char* t=getenv("TMPDIR");
  string tmpl=string(t && *t?t:"/tmp")+"/verifyXXXXXX";
  vector<char> buf(tmpl.begin(),tmpl.end()); buf.push_back(0);
  if (!mkdtemp(buf.data())) { fprintf(stderr,"verify: cannot create a temporary directory\n"); return 2; }
  dirTemp=buf.data();

  stable_sort(obblighi.begin(),obblighi.end(),[](const Obbligo& a,const Obbligo& b){
    return a.riga!=b.riga?a.riga<b.riga:a.seq<b.seq;
  });
  int dimostrati=0, confutati=0, aperti=0;
  for (const Obbligo& o:obblighi) {
    string mod1, mod2;
    string esito=chiedi(o,eNot(o.ok),mod1);
    string giudizio, cex;
    bool possibile=false;
    if (esito=="unsat") giudizio="proved";
    else if (esito=="sat" && !o.approx) {
      if (o.negato) { giudizio="refuted"; cex=mod1; }
      else if (chiedi(o,o.cattivo,mod2)=="sat") { giudizio="refuted"; cex=mod2; }
      else { giudizio="not proved"; cex=mod1; possibile=true; }
    } else {
      giudizio="not proved";
      if (esito=="sat") { cex=mod1; possibile=true; }
    }
    if (giudizio=="proved") dimostrati++;
    else if (giudizio=="refuted") confutati++;
    else aperti++;
    if (giudizio!="proved" || tuttiOpzione) {
      printf("%s:%d: %s %s\n",nomeModulo.c_str(),o.riga,o.nome.c_str(),giudizio.c_str());
      if (!cex.empty()) printf("  %scounterexample: %s\n",possibile?"possible ":"",cex.c_str());
    }
  }
  printf("verify: %d proved, %d refuted, %d not proved\n",dimostrati,confutati,aperti);
  string pulisci="rm -rf "+virgolette(dirTemp);
  if (system(pulisci.c_str())!=0) {}
  return confutati>0?1:0;
}
