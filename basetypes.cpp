#include <string>
#include <vector>
#include <climits>
#include <stdexcept>

using namespace std;

class interp;

#include "gc.h"
#include "recycler.h"
#include "cplobject.h"
#include "basetypes.h"

const obj* obj::tipoDi() const {return nullptr;}

recycler<intObj> theIntRecycler;

// prima di ogni altro oggetto che possa chiamare nuovoInt (stessa unita' di traduzione: le
// globali si inizializzano in ordine di testo)
lockgc_ptr<intObj> theInteriPiccoli[INT_PICCOLO_MAX-INT_PICCOLO_MIN+1];
static const bool theInteriPiccoliPronti=[]{
  for(int i=0;i<=INT_PICCOLO_MAX-INT_PICCOLO_MIN;i++) theInteriPiccoli[i]=new intObj(INT_PICCOLO_MIN+i);
  return true;
}();

void intObj::reclaim(){
  theIntRecycler.add(this);
}

void showIntCache(){cout << "intCache size:" << theIntRecycler.size() << " recycled:" << theIntRecycler.recycled << endl;}

// un risultato intero fuori da 64 bit e' un errore runtime (change interi-senza-trabocco), come la
// divisione per zero; fuori linea e fredda: il percorso normale resta l'operazione e un salto
[[noreturn]] __attribute__((noinline,cold)) static void erroreTrabocco(){
  throw domain_error("integer overflow");
}

obj* intObj::plus(const obj* o) const {
  if (!is_int(o)) return floatPlus(value,to_float(o,"integer + with a non integer"));
  const intObj* oo=static_cast<const intObj*>(o);
  int64_t r;
  if (__builtin_add_overflow(value,oo->value,&r)) erroreTrabocco();
  return nuovoInt(r);
}

obj* intObj::minus(const obj* o) const {
  if (!is_int(o)) return floatMinus(value,to_float(o,"integer - with a non integer"));
  const intObj* oo=static_cast<const intObj*>(o);
  int64_t r;
  if (__builtin_sub_overflow(value,oo->value,&r)) erroreTrabocco();
  return nuovoInt(r);
}

obj* intObj::uminus() const {
  if (value==INT64_MIN) erroreTrabocco();               // -INT_MIN non sta in 64 bit
  return nuovoInt(-value);
}

obj* intObj::mult(const obj* o) const {
  if (!is_int(o)) return floatMult(value,to_float(o,"integer * with a non integer"));
  const intObj* oo=static_cast<const intObj*>(o);
  int64_t r;
  if (__builtin_mul_overflow(value,oo->value,&r)) erroreTrabocco();
  return nuovoInt(r);
}

// quoziente e resto fra interi: il divisore 0 e' un errore runtime; INT_MIN diviso -1 trabocca
// (il quoziente 2^63 non sta in 64 bit), il resto e' 0 (il risultato matematico)
static inline int64_t quozienteIntero(int64_t a,int64_t b){
  if (b==0) throw domain_error("integer division by zero");
  if (b==-1) {if (a==INT64_MIN) erroreTrabocco(); return -a;}
  return a/b;
}

static inline int64_t restoIntero(int64_t a,int64_t b){
  if (b==0) throw domain_error("integer division by zero");
  if (b==-1) return 0;
  return a%b;
}

obj* intObj::div(const obj* o) const {
  if (!is_int(o)) return floatDiv(value,to_float(o,"integer / with a non integer"));
  const intObj* oo=static_cast<const intObj*>(o);
  return nuovoInt(quozienteIntero(value,oo->value));
}

obj* intObj::idiv(const obj* o) const {
  const intObj* oo=check_int(o,"integer div with a non integer");
  return nuovoInt(quozienteIntero(value,oo->value));
}

obj* intObj::mod(const obj* o) const {
  if (!is_int(o)) return floatMod(value,to_float(o,"integer mod with a non integer"));
  const intObj* oo=static_cast<const intObj*>(o);
  return nuovoInt(restoIntero(value,oo->value));
}

obj* obj::ne(const obj* o) const {
  return eq(o)==theTrue?theFalse:theTrue;
}

obj* nilObj::eq(const obj* o) const {
  return (o==theNil?theTrue:theFalse);
}

[[noreturn]] __attribute__((noinline,cold)) static void erroreNilSinistra(const char* op){
  throw domain_error(string("the left operand of ")+op+" is nil");
}

obj* nilObj::plus(const obj*) const {erroreNilSinistra("+");}
obj* nilObj::minus(const obj*) const {erroreNilSinistra("-");}
obj* nilObj::mult(const obj*) const {erroreNilSinistra("*");}
obj* nilObj::div(const obj*) const {erroreNilSinistra("/");}
obj* nilObj::idiv(const obj*) const {erroreNilSinistra("div");}
obj* nilObj::mod(const obj*) const {erroreNilSinistra("mod");}
obj* nilObj::lt(const obj*) const {erroreNilSinistra("<");}
obj* nilObj::le(const obj*) const {erroreNilSinistra("<=");}
obj* nilObj::ge(const obj*) const {erroreNilSinistra(">=");}
obj* nilObj::gt(const obj*) const {erroreNilSinistra(">");}
obj* nilObj::uminus() const {throw domain_error("the operand of unary - is nil");}

// i messaggi hanno tutti la forma "<tipo> [op ]<op> with a non <tipo>": l'operatore e' la parola
// prima di " with a non"; un messaggio di altra forma resta com'e'
__attribute__((noinline,cold)) void erroreOperando(const char* msg,const obj* o){
  if (o==theNil.get()){
    string m(msg);
    size_t w=m.find(" with a non");
    if (w!=string::npos){
      size_t a=m.rfind(' ',w-1);
      a=(a==string::npos)?0:a+1;
      throw domain_error("the right operand of "+m.substr(a,w-a)+" is nil");
    }
  }
  throw domain_error(msg);
}

obj* intObj::eq(const obj* o) const {
  if (!is_int(o)) return floatEq(value,to_float(o,"int op = with a non int"));
  const intObj* oo=static_cast<const intObj*>(o);
  return (value == oo->value?theTrue:theFalse);
}

obj* intObj::lt(const obj* o) const {
  if (!is_int(o)) return floatLt(value,to_float(o,"int op < with a non int"));
  const intObj* oo=static_cast<const intObj*>(o);
  return (value < oo->value?theTrue:theFalse);
}

obj* intObj::le(const obj* o) const {
  if (!is_int(o)) return floatLe(value,to_float(o,"int op <= with a non int"));
  const intObj* oo=static_cast<const intObj*>(o);
  return (value <= oo->value?theTrue:theFalse);
}

obj* intObj::ge(const obj* o) const {
  if (!is_int(o)) return floatGe(value,to_float(o,"int op >= with a non int"));
  const intObj* oo=static_cast<const intObj*>(o);
  return (value >= oo->value?theTrue:theFalse);
}

obj* intObj::gt(const obj* o) const {
  if (!is_int(o)) return floatGt(value,to_float(o,"int op > with a non int"));
  const intObj* oo=static_cast<const intObj*>(o);
  return (value > oo->value?theTrue:theFalse);
}

obj* intObj::ne(const obj* o) const {
  if (!is_int(o)) return floatNe(value,to_float(o,"int op <> with a non int"));
  const intObj* oo=static_cast<const intObj*>(o);
  return (value != oo->value?theTrue:theFalse);
}

obj* strObj::plus(const obj* o) const {
  const strObj* oo=check_str(o,"str + with a non str");
  return new strObj(value + oo->value);
}

obj* strObj::eq(const obj* o) const {
  const strObj* oo=check_str(o,"str = with a non str");
  return (value.compare(oo->value)==0 ? theTrue:theFalse);
}

obj* strObj::lt(const obj* o) const {
  const strObj* oo=check_str(o,"str < with a non str");
  return (value.compare(oo->value)<0 ? theTrue:theFalse);
}

obj* strObj::le(const obj* o) const {
  const strObj* oo=check_str(o,"str <= with a non str");
  return (value.compare(oo->value)<=0 ? theTrue:theFalse);
}

obj* strObj::ge(const obj* o) const {
  const strObj* oo=check_str(o,"str >= with a non str");
  return (value.compare(oo->value)>=0 ? theTrue:theFalse);
}

obj* strObj::gt(const obj* o) const {
  const strObj* oo=check_str(o,"str > with a non str");
  return (value.compare(oo->value)>0 ? theTrue:theFalse);
}

obj* strObj::ne(const obj* o)  const {
  const strObj* oo=check_str(o,"str <> with a non str");
  return (value.compare(oo->value)!=0 ? theTrue:theFalse);
}

obj* boolObj::eq(const obj* o) const {
  const boolObj* oo=check_bool(o,"bool = with a non bool");
  return (value == oo->value ? theTrue : theFalse);
}

obj* boolObj::ne(const obj* o) const {
  const boolObj* oo=check_bool(o,"bool <> with a non bool");
  return (value != oo->value ? theTrue : theFalse);
}

const boolObj* boolObj::check_bool(const obj* o,const char*  msg) const {
  if (o!=theTrue && o!=theFalse) throw domain_error(msg);
  return static_cast<const boolObj*>(o);
}

// il calcolo in double, unico per float op float, float op int e int op float;
// l'aritmetica crea sempre un oggetto nuovo, la divisione per zero segue IEEE (inf, nan)
static obj* floatPlus(double a,double b){return new floatObj(a+b);}
static obj* floatMinus(double a,double b){return new floatObj(a-b);}
static obj* floatMult(double a,double b){return new floatObj(a*b);}
static obj* floatDiv(double a,double b){return new floatObj(a/b);}
static obj* floatMod(double a,double b){return new floatObj(cpl2::mate::Mod(a,b));}
static obj* floatEq(double a,double b){return (a==b?theTrue:theFalse);}
static obj* floatLt(double a,double b){return (a<b?theTrue:theFalse);}
static obj* floatLe(double a,double b){return (a<=b?theTrue:theFalse);}
static obj* floatGe(double a,double b){return (a>=b?theTrue:theFalse);}
static obj* floatGt(double a,double b){return (a>b?theTrue:theFalse);}
static obj* floatNe(double a,double b){return (a!=b?theTrue:theFalse);}

obj* floatObj::plus(const obj* o) const {return floatPlus(value,check_num(o,"float + with a non number"));}
obj* floatObj::minus(const obj* o) const {return floatMinus(value,check_num(o,"float - with a non number"));}
obj* floatObj::mult(const obj* o) const {return floatMult(value,check_num(o,"float * with a non number"));}
obj* floatObj::div(const obj* o) const {return floatDiv(value,check_num(o,"float / with a non number"));}
obj* floatObj::mod(const obj* o) const {return floatMod(value,check_num(o,"float mod with a non number"));}
obj* floatObj::eq(const obj* o) const {return floatEq(value,check_num(o,"float = with a non number"));}
obj* floatObj::lt(const obj* o) const {return floatLt(value,check_num(o,"float < with a non number"));}
obj* floatObj::le(const obj* o) const {return floatLe(value,check_num(o,"float <= with a non number"));}
obj* floatObj::ge(const obj* o) const {return floatGe(value,check_num(o,"float >= with a non number"));}
obj* floatObj::gt(const obj* o) const {return floatGt(value,check_num(o,"float > with a non number"));}
obj* floatObj::ne(const obj* o) const {return floatNe(value,check_num(o,"float <> with a non number"));}

// la forma piu' corta che riletta da' lo stesso double; senza punto ne' esponente
// si aggiunge .0, cosi' un float non si confonde mai con un intero (2.0 e non 2)
string floatObj::print() const {return cpl2::testo::daFloat(value);}

const dateObj* dateObj::check_date(const obj* o,const char* msg) const {
  const dateObj* oo=dynamic_cast<const dateObj*>(o);
  if (oo==nullptr) throw domain_error(msg);
  return oo;
}

string dateObj::print() const {
  char buf[16];
  snprintf(buf,sizeof(buf),"%04d-%02d-%02d",anno,mese,giorno);
  return string(buf);
}

// --- il calendario delle date: gregoriano proleptico, giorni dall'epoca 1970-01-01 con
// l'algoritmo civile di Howard Hinnant (solo aritmetica intera: nessun fuso orario, nessun
// <chrono> C++20, lo stesso risultato su ogni piattaforma, anno 0 compreso)

static long long giorniDaCivile(long long y,int m,int d){
  y-=m<=2;
  const long long era=(y>=0?y:y-399)/400;
  const long long yoe=y-era*400;                                   // [0, 399]
  const long long doy=(153*(m+(m>2?-3:9))+2)/5+d-1;                // [0, 365]
  const long long doe=yoe*365+yoe/4-yoe/100+doy;                   // [0, 146096]
  return era*146097+doe-719468;
}

static void civileDaGiorni(long long z,long long& y,int& m,int& d){
  z+=719468;
  const long long era=(z>=0?z:z-146096)/146097;
  const long long doe=z-era*146097;                                // [0, 146096]
  const long long yoe=(doe-doe/1460+doe/36524-doe/146096)/365;     // [0, 399]
  const long long doy=doe-(365*yoe+yoe/4-yoe/100);                 // [0, 365]
  const long long mp=(5*doy+2)/153;                                // [0, 11]
  d=(int)(doy-(153*mp+2)/5+1);
  m=(int)(mp<10?mp+3:mp-9);
  y=yoe+era*400+(m<=2);
}

// i millisecondi di un istante: una data vale la sua mezzanotte; false se o non e' ne' una data
// ne' un datetime
static bool msIstante(const obj* o,long long& ms){
  if (const dateObj* d=dynamic_cast<const dateObj*>(o)) {
    ms=giorniDaCivile(d->anno,d->mese,d->giorno)*86400000LL;
    return true;
  }
  if (const datetimeObj* t=dynamic_cast<const datetimeObj*>(o)) {ms=t->ms;return true;}
  return false;
}

static int segno(long long a,long long b){return a<b?-1:(a>b?1:0);}

int dateObj::confronta(const obj* o,const char* msg) const {
  long long altro;
  if (!msIstante(o,altro)) erroreOperando(msg,o);
  return segno(giorniDaCivile(anno,mese,giorno)*86400000LL,altro);
}

obj* dateObj::eq(const obj* o) const {return confronta(o,"date = with a non date")==0?theTrue:theFalse;}
obj* dateObj::ne(const obj* o) const {return confronta(o,"date <> with a non date")!=0?theTrue:theFalse;}
obj* dateObj::lt(const obj* o) const {return confronta(o,"date < with a non date")<0?theTrue:theFalse;}
obj* dateObj::le(const obj* o) const {return confronta(o,"date <= with a non date")<=0?theTrue:theFalse;}
obj* dateObj::gt(const obj* o) const {return confronta(o,"date > with a non date")>0?theTrue:theFalse;}
obj* dateObj::ge(const obj* o) const {return confronta(o,"date >= with a non date")>=0?theTrue:theFalse;}

// YYYY-MM-DD HH:MM:SS, con .mmm solo se i millisecondi non sono zero
static string stampaOra(long long msGiorno){
  char buf[16];
  int h=(int)(msGiorno/3600000),m=(int)(msGiorno/60000%60),s=(int)(msGiorno/1000%60),ms=(int)(msGiorno%1000);
  if (ms) snprintf(buf,sizeof(buf),"%02d:%02d:%02d.%03d",h,m,s,ms);
  else snprintf(buf,sizeof(buf),"%02d:%02d:%02d",h,m,s);
  return string(buf);
}

string datetimeObj::print() const {
  long long giorni=ms>=0?ms/86400000:-((-ms+86399999)/86400000);   // divisione verso il basso
  long long y; int m,d;
  civileDaGiorni(giorni,y,m,d);
  char buf[16];
  snprintf(buf,sizeof(buf),"%04lld-%02d-%02d ",y,m,d);
  return string(buf)+stampaOra(ms-giorni*86400000);
}

int datetimeObj::confronta(const obj* o,const char* msg) const {
  long long altro;
  if (!msIstante(o,altro)) erroreOperando(msg,o);
  return segno(ms,altro);
}

obj* datetimeObj::eq(const obj* o) const {return confronta(o,"datetime = with a non datetime")==0?theTrue:theFalse;}
obj* datetimeObj::ne(const obj* o) const {return confronta(o,"datetime <> with a non datetime")!=0?theTrue:theFalse;}
obj* datetimeObj::lt(const obj* o) const {return confronta(o,"datetime < with a non datetime")<0?theTrue:theFalse;}
obj* datetimeObj::le(const obj* o) const {return confronta(o,"datetime <= with a non datetime")<=0?theTrue:theFalse;}
obj* datetimeObj::gt(const obj* o) const {return confronta(o,"datetime > with a non datetime")>0?theTrue:theFalse;}
obj* datetimeObj::ge(const obj* o) const {return confronta(o,"datetime >= with a non datetime")>=0?theTrue:theFalse;}

string clocktimeObj::print() const {return stampaOra(ms);}

int clocktimeObj::confronta(const obj* o,const char* msg) const {
  const clocktimeObj* oo=dynamic_cast<const clocktimeObj*>(o);
  if (oo==nullptr) erroreOperando(msg,o);
  return segno(ms,oo->ms);
}

obj* clocktimeObj::eq(const obj* o) const {return confronta(o,"clocktime = with a non clocktime")==0?theTrue:theFalse;}
obj* clocktimeObj::ne(const obj* o) const {return confronta(o,"clocktime <> with a non clocktime")!=0?theTrue:theFalse;}
obj* clocktimeObj::lt(const obj* o) const {return confronta(o,"clocktime < with a non clocktime")<0?theTrue:theFalse;}
obj* clocktimeObj::le(const obj* o) const {return confronta(o,"clocktime <= with a non clocktime")<=0?theTrue:theFalse;}
obj* clocktimeObj::gt(const obj* o) const {return confronta(o,"clocktime > with a non clocktime")>0?theTrue:theFalse;}
obj* clocktimeObj::ge(const obj* o) const {return confronta(o,"clocktime >= with a non clocktime")>=0?theTrue:theFalse;}

// i singleton degli oggetti che non richiedono tante copie ...
lockgc_ptr<obj> theTrue{new boolObj(true)};
lockgc_ptr<obj> theFalse(new boolObj(false));
lockgc_ptr<obj> theNil(new nilObj());

