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
#include <filesystem>
#include <algorithm>
#include <memory>
#include <random>
#include <unistd.h>
#include <sys/stat.h>

#include "pcodes.h"
#include "pcodes.c"
#include "cli.c"
#include "ricerca.cpp"
#include "timer.h"                 // il p-code di timer.cpl (change modulo-time)

using namespace std;

// ---------------------------------------------------------------------------------------------
// il programma

struct Ins {
  int code;
  string op;     // l'operando com'e' scritto nel .pcd
  long long n;   // l'operando come intero (0 se non lo e')
  bool callConFlag=false; // CALL con N o S nell'operando "<n> NS" (change formato-call); V non conta
  bool write003=false;    // change write-a-capo: LOADX Write di un .pcd fino alla 0.0.3
  bool spreadFlag=false;  // change argomenti-nome-verify: CALL con S (spread): resta opaca
};

static vector<Ins> prg;
static map<int,int> posLabel;            // numero di LABEL -> indice
static map<int,vector<int>> saltiVerso;  // numero di LABEL -> indici dei salti che la raggiungono
static vector<int> fineDi;               // FUNC/PROC/CLASS/WITH_TYPE/TRY -> indice della fine
static vector<int> inBlocco;             // profondita' dei blocchi begin (BEGIN...ENDBEGIN) di ogni pcode
static string nomeModulo;
// --no-overflow: gli obblighi overflow non si elencano; il cammino assume comunque che non ci sia
// overflow, come dopo ogni controllo implicito
static int noOverflowOpzione=0;
// change deduzione-tipi: --types; raccogliTipi durante l'esecuzione vera (non i riassunti); per ogni
// ANY_TYPE che dichiara una variabile, il nome e i tipi dedotti ("" se non si sa)
static int tipiOpzione=0;
static int effettiOpzione=0;       // change reads-modifies
static bool raccogliTipi=false;

static bool eSalto(int c){
  return c==P_GOTO || c==P_IF_FALSE || c==P_IF_AND || c==P_IF_OR || c==P_CASE || c==P_CASE_TYPE || c==P_CASE_STATE ||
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
// pila prima del pcode; un parametro valore "n=1" (change parametri-valore) conta il suo tipo. Una
// generica con un parametro valore non e' quindi "senza vincoli": le sue chiamate non si risolvono
static int vincoliGenerico(const string& s){
  int t=0;
  for (size_t p=s.find_first_of(":=");p!=string::npos;p=s.find_first_of(":=",p+1)) t+=atoi(s.c_str()+p+1);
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
struct Applicazione;

struct Ctx {
  vector<string> righe;
  int n=0;
  // change leggi-in-verify: i simboli dichiarati a richiesta (identita' degli oggetti, funzioni delle
  // applicazioni), l'ultima versione dello stato, le ipotesi di legge (solo nella seconda query) e
  // le applicazioni di func pure create nell'unita'
  set<string> dichiarati;
  map<string,vector<pair<struct Modulo*,string>>> classiDi;   // change redef-e-liskov: oggetto -> le classi chieste (classeTermine)
  int versioni=0;
  vector<string> leggi;
  vector<shared_ptr<Applicazione>> applicazioni;
  // change attributi-verify: come e' nata ogni versione dello stato (le altre sono basi: ingresso,
  // effetti, havoc). 1 scrittura dell'attributo K dell'oggetto id con val (etichetta, intero, bool,
  // identita'), 2 scrittura in un contenitore, 3 creazione dell'oggetto id (attributi nil), 4 unione
  // (le madri con le condizioni dei cammini). Le ipotesi "non nil" sugli attributi (solo nelle query
  // con le ipotesi, come le leggi)
  // tipo 9 (change delega): una variabile di modulo scritta: conta solo per gli oggetti che possono delegare
  // tipo 8 (change init-e-valori-enum-verify): una chiamata che fra gli attributi modifica solo quelli con un nome in nomi
  struct Versione { int tipo=0; int madre=-1; shared_ptr<const set<string>> nomi; int K=-1; string id; vector<string> val; bool approx=false;
                    vector<int> madri; vector<string> pcs; };
  map<int,Versione> vers;
  // le identita' degli oggetti creati in questa unita': due di loro sono certamente diversi
  set<string> creati;
  // change delega: la classe di un oggetto costruito nell'unita' o di this: un suo attributo (casellaVera) sta in una
  // casella. Di ogni altro oggetto non si sa: puo' delegare, e il suo x viene da un altro oggetto o da get_x
  map<string,pair<struct Modulo*,string>> classeDi;
  string stessoOggetto(const string& a,const string& b) const {
    return a!=b && creati.count(a) && creati.count(b)?"false":eEq(a,b);
  }
  // l'attributo K dell'oggetto p in una versione (attrIn), gia' calcolato
  struct Letto { vector<string> t; bool pulita=true; set<int> basi; };
  map<pair<pair<int,int>,string>,Letto> letti;
  // change attributi-importati: l'attributo (nome qualificato) di un oggetto di una classe importata in una versione
  map<pair<int,string>,shared_ptr<struct Val>> lettiEsterni;
  vector<string> ipotesiAttributi;
  // change contenitori-verify: le ipotesi segnalate sui contenitori (un marchio dichiarato, un valore
  // non congelato), e il contatore delle epoche di congelamento
  vector<string> ipotesiContenitori;
  int epoche=0;
  vector<string> ipotesiOsservatori;     // change eventi: un osservatore letto non mantiene l'evento
  void dichiara(const string& riga,const string& nome){
    if (dichiarati.insert(nome).second) righe.push_back(riga);
  }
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

// T_CLS/T_CLSN: una classe del modulo (il nome sta accanto al tipo: Val::di, Var::cls, Parm::cls)
enum Ty {T_INT, T_INTN, T_BOOL, T_BOOLN, T_ANY, T_OTHER, T_OTHERN, T_UNK, T_CLS, T_CLSN};

static Ty nonNil(Ty t){
  switch (t) {
    case T_INT: return T_INTN;
    case T_BOOL: return T_BOOLN;
    case T_OTHER: return T_OTHERN;
    case T_CLS: return T_CLSN;
    default: return t;
  }
}
static Ty conNil(Ty t){
  switch (t) {
    case T_INTN: return T_INT;
    case T_BOOLN: return T_BOOL;
    case T_OTHERN: return T_OTHER;
    case T_CLSN: return T_CLS;
    default: return t;
  }
}

// un tipo completo, per i container: t e cls come altrove (cls la classe o il genere), args i tipi
// degli elementi (array e dict: uno, il tipo dei valori; tuple: uno per posizione)
// change with-verify: with >= 0 e' un tipo with del modulo: t, cls e args sono la sua base, with
// l'indice del suo WITH_TYPE (il predicato e' fra quello e il suo ENDWITH)
struct TipoS { Ty t=T_UNK; string cls; vector<TipoS> args; int with=-1; };
typedef shared_ptr<const TipoS> PTipo;

static bool ugualiTipi(const TipoS& a,const TipoS& b){
  if (a.t!=b.t || a.cls!=b.cls || a.args.size()!=b.args.size() || a.with!=b.with) return false;
  for (size_t k=0;k<a.args.size();k++) if (!ugualiTipi(a.args[k],b.args[k])) return false;
  return true;
}
static bool ugualiPTipo(const PTipo& a,const PTipo& b){
  if (!a || !b) return !a && !b;
  return a==b || ugualiTipi(*a,*b);
}

struct Val;
struct Modulo;
typedef shared_ptr<const vector<Val>> PElementi;

struct Val {
  string tag="0", i="0", b="false";
  bool approx=false;  // il valore puo' non essere quello di un'esecuzione vera
  bool opaco=false;   // l'etichetta puo' essere 3: un valore che il verificatore non modella
  bool tipo=false;    // e' un tipo sulla pila (INT_TYPE...)
  Ty ty=T_UNK;
  string func;        // una func/proc del modulo
  string rif;         // LOADREF: la variabile passata per riferimento
  string nomeArg;     // change argomenti-nome-verify: NAMEDPARM: il nome dell'argomento che segue
  string classe;      // e' la classe del modulo con questo nome (il valore, non un'istanza)
  // di: un tipo T_CLS/T_CLSN, la sua classe; un valore, la classe dell'istanza (esatta, o lei o
  // una derivata) oppure "#str", "#array"... per un valore che non e' certo un'istanza
  string di;
  bool esatta=false;
  string generica;    // il template di una func/proc generica del modulo...
  bool istanziata=false;                // ...e, dopo GENERIC_INST, i suoi argomenti di tipo
  vector<PTipo> targs;
  PTipo tipoS;        // un tipo container sulla pila: il tipo completo (gli elementi)
  // un container: dich il tipo con cui e' marcato o uno che lo contiene (letto da uno slot di quel
  // tipo); elementi i valori di un letterale appena costruito (gli elementi di un array, i valori
  // di un dict, le posizioni di una tupla), validi finche' il letterale non finisce in uno slot
  PTipo dich;
  PElementi elementi;
  // change verifica-parametri-valore: modello e' il template di una classe generica del modulo (il
  // valore, non un'istanza); istTempl/istArgs un'istanziazione di quel template con i suoi
  // argomenti (i valori sulla pila di GENERIC_INST): il tipo (istTipo) o un'istanza esatta di
  // quella classe, costruita con il tipo
  string modello;
  string istTempl;
  PElementi istArgs;
  bool istTipo=false;
  bool canale=false;            // il nome predefinito channel, che aspetta il tipo degli elementi (change canali)
  // istDich: un valore letto da uno slot dichiarato con l'istanziazione (non costruito qui): nil o
  // un'istanza di una classe che ne deriva (o vi si conforma), e per checkIstanziazioni
  // dell'interprete la sua unica istanziazione di quel template e' questa. istNonNil: il tipo e' C[...]!
  bool istDich=false, istNonNil=false;
  // change leggi-in-verify: l'identita' di un oggetto (etichetta 3), il nome di una costante Int
  // dichiarata solo se un'applicazione la usa. Una copia del valore e' lo stesso oggetto; vuota =
  // sconosciuta (un'applicazione le da' una costante nuova: nessuna uguaglianza, prudente)
  string id;
  // change argomenti-builtin-verify: bi il built-in (indice in firmeBI), -1 se non lo e'; nativo il
  // contenitore di cui e' il valore (builtin per BUILTIN_MOD, math per il simbolo di import math)
  int bi=-1;
  // change domini-builtin-verify: il testo di una costante stringa (le stringhe sono immutabili:
  // vale per ogni copia; un'operazione lo perde); lunRic, sul valore di un metodo di array, la
  // lunghezza del ricevente se era un letterale appena costruito, -1 se non si sa
  bool haTesto=false;
  string testo;
  int lunRic=-1;
  string nativo;
  // change indici-chiavi-verify: sul valore di un metodo di un contenitore, il ricevente (per la sua
  // lunghezza e le sue chiavi alla chiamata)
  shared_ptr<const Val> ric;
  // change chiamate-metodi-verify: un metodo letto (LOADX) da un'istanza esatta di una classe non
  // generica del modulo: l'unita' che l'interprete eseguirebbe (<origine>.<m>); il ricevente in ric
  string metodo;
  // change stati-verify: un metodo protetto da uno stato letto da un'istanza di una classe del modulo
  // (esatta o no): la classe che lo dichiara, il k dello stato, il nome del metodo; il ricevente in ric
  string statoCls, statoMet;
  int statoK=0;
  // change moduli-verify: simbolo il modulo letto che e' il valore di un simbolo di import (q in q.f);
  // modF il modulo della func (func) o del metodo (metodo) quando non e' il modulo corrente
  Modulo* simbolo=nullptr;
  Modulo* modF=nullptr;
  // change contenitori-verify: marchioEsatto, dich e' esattamente il marchio del contenitore (un
  // letterale marcato alla prima memorizzazione, un costruttore tipizzato, Keys/Values); congelato
  // 1 il valore e' certamente congelato dal const profondo, 2 e' un oggetto costruito qui con
  // l'epoca epocaNuovo (non congelato se da allora non c'e' stato nessun const, effetto o ciclo:
  // Esec::congelo), 0 non si sa
  bool marchioEsatto=false;
  int congelato=0, epocaNuovo=-1;
  // change deduzione-tipi (solo per --types, nessun obbligo li usa): idxTipo l'ANY_TYPE di un tipo
  // scritto any o ?; suggMet/suggF il metodo o la func che il valore e'; sugg il tipo dichiarato di
  // un'unione letta o del risultato di una chiamata non risolta
  int idxTipo=-1;
  string daCls;                 // change contratti-ereditati: di un metodo letto con inherited, la base da cui viene
  string suggMet;
  PTipo sugg;
  // change reads-modifies: la variabile del modulo (o this) dal cui nome si e' arrivati al valore, solo sulla
  // pila (conti, conti["a"], conti.x); tm: thismodule
  pair<Modulo*,string> radice{nullptr,""};
  bool attrLocale=false;         // change delega (solo registrando gli effetti): un attributo local di this
  bool tm=false;
  // effF la funzione del modulo dichiarata dopo chi la legge per nome (la chiamata resta non risolta, ma si sa
  // quali effetti ha); natF per i File, che verify non modella: "T" il tipo, "V" un valore, "m:Open" un metodo
  string effF, natF;
  // change generatori: genInf un generatore il cui corpo non arriva mai alla fine; genLegato: gli effetti del
  // suo corpo sono gia' registrati (reads-modifies) dall'unita' che l'ha creato con una chiamata nota
  bool genInf=false, genLegato=false;
  int idxCompr=-1;    // il contenitore di una comprensione: il suo COMPR_APPEND
};
// la classe di un tipo, senza lo stato (C$k -> C): un'istanza ha come classe la classe
static string classeBase(const string& c){
  size_t d=c.find('$');
  return d==string::npos?c:c.substr(0,d);
}

// change iterable: la classe cls (di questo modulo o di uno letto) dichiara Iterable? 1 si', 0 no, -1 non si sa; fine:
// con 1, il suo Eof da' un bool! (una derivata non puo' allargarlo)
static int iterabileClasse(const string& cls,bool& fine,int prof=0);

// change moduli-verify: un modulo, il programma o uno importato. Le tabelle che lo descrivono (prg,
// unita, classiLette...) sono variabili globali quando il modulo e' quello corrente (M), altrimenti
// stanno in tab (struct Tabelle, in fondo al file): attiva() le scambia. Qui i dati che non cambiano
// con il modulo corrente: come si chiama, dove sta, se si e' letto, gli import e i nomi del modulo
struct Tabelle;
struct Modulo {
  string nomeQ;                 // il nome completo (change identita-moduli), come nell'interprete: il percorso dalla
                                // cartella del programma, con i punti; lo qualifica (pre of q.f, q.C)
  string prefisso;              // quello dei moduli che importa: "geo." per geo.base, vuoto per il programma
  string percorso;              // il .pcd
  // esito della lettura: 0 letto; 1 manca il .pcd ma c'e' il .cpl; 2 non c'e' nessuno dei due;
  // 3 con errori o non leggibile (un'altra versione, non p-code)
  // 4 un altro modulo letto prima, da un altro file, ha lo stesso nome completo (errore)
  int esito=0;
  int radice=0;                 // change cartella-lib: come sys::origini nell'interprete
  string errore;
  bool interno=false;                   // module local (change moduli-locali)
  Tabelle* tab=nullptr;
  // gli import: indice di IMPORT -> i moduli (nomi puntati); indice di FROM -> il modulo e i nomi
  map<int,vector<string>> importi;
  map<string,Modulo*> perNome;          // nome puntato importato -> modulo letto (non i nativi)
  map<string,Modulo*> simboli;          // simbolo di un import (il primo componente) -> modulo, o una cartella
  // change import-con-punti: import geo.base crea la cartella geo, con base in simboli; reale il modulo geo se e' importato
  // anche lui. E' di un solo importatore (di). Non ha tabelle: chi trova un simbolo passa da nomeDiCartella
  bool cartella=false;
  Modulo* reale=nullptr;
  Modulo* di=nullptr;
  map<string,string> scontri;           // nome puntato importato -> l'errore di importaIn nell'interprete
  map<string,pair<Modulo*,string>> presi;   // from q import x: x -> (q, x)
  // i nomi del modulo (codice di modulo, fuori dai corpi): variabili, costanti (const), local, quelli
  // dichiarati da func, proc, class, type, enum, import (costanti), e quelli presi con from (una
  // copia: costante solo se lo era nel suo modulo, che qui non si guarda)
  set<string> variabili, costanti, locali, dichiarati, daFrom;
  set<string> condivise;                // change thread-a-turno: le variabili shared
  set<string> nomiFile;                 // change reads-modifies: le variabili dichiarate file.File o file.MemFile
};
static Modulo principale;
static vector<string> radici;     // le cartelle di --path e lib/ (ricerca.cpp)
static Modulo* M=&principale;   // il modulo le cui tabelle sono nelle variabili globali
// change import-con-punti: il nome n del simbolo q. 1 un modulo della cartella (figlio); 0 un nome di q, che di una cartella
// diventa il modulo avvolto; -1 la cartella non ce l'ha e non avvolge niente
static int nomeDiCartella(Modulo*& q,const string& n,Modulo*& figlio){
  if (!q || !q->cartella) return 0;
  auto s=q->simboli.find(n);
  if (s!=q->simboli.end()) { figlio=s->second; return 1; }
  if (!q->reale) return -1;
  q=q->reale;
  return 0;
}
static void attiva(Modulo* m);
static map<string,unique_ptr<Modulo>> moduliLetti;   // i moduli letti, per percorso
// la guardia: rende corrente un modulo e ripristina il precedente all'uscita (anche per eccezioni)
struct InModulo {
  Modulo* prima;
  explicit InModulo(Modulo* m):prima(M){ attiva(m); }
  ~InModulo(){ attiva(prima); }
};
// il nome qualificato da un modulo: una classe o un enum di q visti da un altro modulo (q.C). Un nome
// gia' qualificato resta com'e' (di un terzo modulo), uno del modulo a perde la qualifica
static string qualifica(const Modulo* da,const Modulo* a,const string& c){
  if (c.empty() || da==a || c=="|") return c;               // "|": un'unione, non una classe
  if (c[0]=='#') return c.compare(0,3,"#e:")==0?"#e:"+qualifica(da,a,c.substr(3)):c;
  if (c[0]=='&' || c[0]=='@') return "";
  string suff;
  size_t d=c.find('$');
  string b=d==string::npos?c:c.substr(0,d);
  if (d!=string::npos) suff=c.substr(d);
  string q=b.find('.')==string::npos?da->nomeQ+"."+b:b;
  if (q.size()>a->nomeQ.size() && q.compare(0,a->nomeQ.size()+1,a->nomeQ+".")==0 &&
      q.find('.',a->nomeQ.size()+1)==string::npos) q=q.substr(a->nomeQ.size()+1);
  return q+suff;
}

// una chiamata di una func pura (o di un'astratta pura) del modulo: chiave = nome della func o
// "@a"; impl l'implementazione di un'astratta; args gli argomenti (con l'identita' assegnata); stato
// la versione dello stato prima della chiamata; risultato il valore dato alla chiamata
struct Applicazione {
  string chiave;
  bool conImpl=false;
  Val impl;
  vector<Val> args;
  int stato=0;
  Val risultato;
};

static long nIdentita=0;
static string nuovaIdentita(){ return "o"+to_string(nIdentita++); }
// change init-e-valori-enum-verify: ogni valore di un enum ha un'identita' fissa, ev<k>, uguale in ogni unita' e in
// ogni modulo; come termine e' il letterale -k (idTermine). nomiEv[k-1]: (chiave dell'enum, valore)
static vector<pair<string,string>> nomiEv;
static map<pair<string,string>,int> numeriEv;
static string identitaEnum(const string& chiave,const string& valore){
  auto i=numeriEv.insert({{chiave,valore},(int)nomiEv.size()+1});
  if (i.second) nomiEv.push_back({chiave,valore});
  return "ev"+to_string(i.first->second);
}
static bool eIdEnum(const string& id){ return id.compare(0,2,"ev")==0; }
static bool eEnum(const string& genere){ return genere.compare(0,3,"#e:")==0; }

static bool ugualiVal(const Val& a,const Val& b){
  return a.tag==b.tag && a.i==b.i && a.b==b.b && a.tipo==b.tipo && a.ty==b.ty && a.func==b.func && a.rif==b.rif && a.nomeArg==b.nomeArg &&
         a.classe==b.classe && a.di==b.di && a.esatta==b.esatta && a.generica==b.generica &&
         a.istanziata==b.istanziata && a.targs.size()==b.targs.size() &&
         equal(a.targs.begin(),a.targs.end(),b.targs.begin(),ugualiPTipo) &&
         ugualiPTipo(a.tipoS,b.tipoS) && ugualiPTipo(a.dich,b.dich) && a.elementi==b.elementi &&
         a.modello==b.modello && a.istTempl==b.istTempl && a.istArgs==b.istArgs && a.istTipo==b.istTipo &&
         a.istDich==b.istDich && a.istNonNil==b.istNonNil && a.haTesto==b.haTesto && a.testo==b.testo &&
         a.bi==b.bi && a.lunRic==b.lunRic && a.ric==b.ric && a.metodo==b.metodo && a.daCls==b.daCls &&
         a.marchioEsatto==b.marchioEsatto && a.congelato==b.congelato && a.epocaNuovo==b.epocaNuovo &&
         a.genInf==b.genInf && a.genLegato==b.genLegato;
}

static string tagE(const Val& v,int k){
  if (atomico(v.tag) && v.tag.size()==1 && v.tag[0]>='0' && v.tag[0]<='3')
    return v.tag[0]-'0'==k?"true":"false";
  return "(= "+v.tag+" "+to_string(k)+")";
}

static Val vNil(){ Val v; return v; }
static Val vInt(const string& i,bool approx=false){ Val v; v.tag="1"; v.i=i; v.approx=approx; return v; }
static Val vBool(const string& b,bool approx=false){ Val v; v.tag="2"; v.b=b; v.approx=approx; return v; }
static Val vOpaco(){ Val v; v.tag="3"; v.opaco=true; v.id=nuovaIdentita(); return v; }
static Val vOpacoDi(const char* genere){ Val v=vOpaco(); v.di=genere; v.esatta=true; return v; }
static Val vTipo(Ty t){ Val v; v.tipo=true; v.ty=t; return v; }

// il vincolo di un tipo dichiarato (le regole di --typecheck: nil senza !)
static string vincolo(Ty t,const Val& v){
  switch (t) {
    case T_INT: return eOr(tagE(v,0),tagE(v,1));
    case T_INTN: return tagE(v,1);
    case T_BOOL: return eOr(tagE(v,0),tagE(v,2));
    case T_BOOLN: return tagE(v,2);
    case T_OTHER: case T_CLS: return eOr(tagE(v,0),tagE(v,3));
    case T_OTHERN: case T_CLSN: return tagE(v,3);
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
    case T_OTHERN: case T_CLSN: v.tag="3"; v.opaco=true; v.id=nuovaIdentita(); return v;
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
  v.opaco=(t==T_ANY || t==T_UNK || t==T_OTHER || t==T_CLS);
  if (v.opaco) v.id=nuovaIdentita();
  return v;
}

// ---------------------------------------------------------------------------------------------
// gli obblighi

// change tipo-trovato-atteso: il tipo di un valore per la riga "found T, expected U": le etichette che puo' avere (0 nil,
// 1 int, 2 bool, 3 altro) si chiedono al solver solo quando l'obbligo non e' dimostrato
struct Trovato {
  string tag[4];
  string nome;               // il tipo quando l'etichetta e' 3, "" se non lo si sa
  string prima, dopo;        // un letterale: array[ ... ], gli elementi in el
  bool tupla=false;
  vector<Trovato> el;
};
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
  int fisso=-2;         // esito deciso senza solver (obbligo class): 1 proved, 0 refuted, -1 not proved
  string errore;        // il messaggio dell'interprete per un obbligo class confutato
  bool ipotesiC=false;  // change contenitori-verify: ok contiene un'ipotesi sui contenitori (libera
                        // senza le ipotesi: le interrogazioni senza sono certamente sat, si saltano)
  // change redef-e-liskov: gli obblighi di uno stesso gruppo escono come uno solo. Uno con motivo e' cio' che fa una
  // classe derivata nota: dimostrato non dice niente (ce ne possono essere altre), altrimenti e' una riga reason
  int gruppo=0;
  string motivo;
  // change contratti-ereditati: su un cammino certo e' confutato anche con valori approssimati, se nessun valore
  // possibile lo soddisfa
  bool sempre=false;
  string atteso;                        // change tipo-trovato-atteso: "" se non si sa scrivere
  shared_ptr<Trovato> trovato;
};

static vector<Obbligo> obblighi;

// ---------------------------------------------------------------------------------------------
// le unita'

// cls: la classe di un tipo T_CLS/T_CLSN; par: il tipo e' il parametro di tipo par della func
// generica (T, o T! con parNonNil), -1 altrimenti
struct Parm { string nome; Ty t=T_UNK; string cls; PTipo ts; int par=-1; bool parNonNil=false; bool def=false, rif=false, variadico=false;
              bool oggetti=false;      // change iterable: un'istanziazione che non si conosce (Iterable[str]): nil o un oggetto
              // change argomenti-nome-verify: il tipo degli elementi di un variadico, l'espressione
              // del default [defIni, defFine) (il pcode dopo PARM_DEFAULT fino a ENDPARM_DEFAULT)
              TipoS elem; int defIni=-1, defFine=-1; bool va=false;
              string istTempl; PElementi istArgs; bool istNonNil=false; };   // un'istanziazione (vector[int,10])

// change reads-modifies: che cosa una funzione puo' leggere e modificare delle variabili dei moduli. Si
// raccoglie eseguendo in silenzio ogni unita' (calcolaEffetti), poi si chiude sulle chiamate. Una voce e'
// (modulo, nome); (nullptr, "this.x") e' un attributo del ricevente di un metodo, che chi chiama traduce.
// ignotoL/ignotoS: c'e' codice che verify non segue (il primo motivo), quindi l'insieme puo' non bastare
typedef pair<Modulo*,string> Voce;
static const Voce voceThis(nullptr,"this"), voceNessuna(nullptr,"");
// change attributi-negli-effetti: "this.x" e' l'attributo x del ricevente. voceThis resta la provenienza di this stesso
static bool delRicevente(const Voce& v){ return !v.first && v!=voceNessuna; }
struct Punto { string unita; int riga=0; string testo; };
// change eventi: il this di un oggetto appena costruito (Init e gli inizializzatori): nessun altro lo vede ancora
static const Voce voceNuova(nullptr,"new");
struct Effetti {
  string nome;
  map<Voce,Punto> letti, scritti;
  vector<pair<shared_ptr<Effetti>,Voce>> chiama;     // la funzione chiamata e da dove viene il ricevente
  bool ignotoL=false, ignotoS=false, chiuso=false;
  // change init-e-valori-enum-verify: i nomi degli attributi che puo' scrivere, su qualunque oggetto; attrIgnoti: di piu'.
  // contratti: le unita' che una chiamata esegue attorno al corpo (invarianti, post ereditati), solo per questi
  set<string> attributi;
  bool attrIgnoti=false;
  // change eventi: e da dove viene l'oggetto di ciascuna di quelle scritture (voceThis: il this della funzione)
  map<pair<Voce,string>,Punto> attrSu;
  vector<shared_ptr<Effetti>> contratti;
  bool contenitori=false;    // change delega: puo' cambiare il contenuto di un oggetto o di un contenitore che altri vedono
  bool contenuto=false;      // change done-e-call (solo per i Done): puo' modificare oggetti diversi da this
  bool file=false;           // change istruzione-state (solo per i Done): apre o chiude un file
  Punto motivoL, motivoS;
};
// change done-e-call: un Done automatico gira a un LINE qualunque. doneEff: gli effetti dei Done delle classi
// dei moduli letti; nomeDone: un modulo letto dichiara una proc Done; doneIgnoto: un modulo non si e' potuto
// leggere, o Retrieve ne carica altri
static vector<shared_ptr<Effetti>> doneEff;
static map<pair<Modulo*,int>,bool> cicliFile;       // change istruzione-state (Esec::cicliAperti)
static long modiPersi=0;
static bool inVerifica=false;
static bool nomeDone=false, doneIgnoto=false, doneNoti=false;    // doneNoti: gli effetti di tutti sono calcolati
static bool eDone(const string& unita){ return unita.size()>5 && unita.compare(unita.size()-5,5,".Done")==0; }
// 0: nessun Done puo' cambiare qualcosa; 1: solo le variabili in solo (del modulo corrente; altre: di un altro
// modulo, che un parametro @ puo' raggiungere); 2: qualunque cosa
static int effettiDeiDone(set<string>& solo,bool& altre);
static Effetti* registro=nullptr;     // l'unita' che si sta registrando
static int registroMuto=0;            // effetti() non e' codice sconosciuto: si sa gia' che cosa fa
static int registroRiga=0;
// un modulo letto ha un tipo with il cui predicato chiama o legge qualcosa: un tipo non modellato puo' eseguirlo
static bool conTipiWith=false;
// noto: anche gli attributi che il codice puo' scrivere sono gia' registrati (change init-e-valori-enum-verify)
static int registroNoto=0;
struct Muto {
  bool si, noto;
  explicit Muto(bool s=true,bool n=false):si(s),noto(s&&n){ if (si) registroMuto++; if (noto) registroNoto++; }
  ~Muto(){ if (si) registroMuto--; if (noto) registroNoto--; }
};

struct Unita {
  int classeQui=-1;            // il CLASS o GENERIC_CLASS di un metodo
  shared_ptr<Effetti> eff=make_shared<Effetti>();   // change reads-modifies
  string nome;
  bool func=false, metodo=false, ok=true;
  int inizio=0, corpo=0, fine=0;      // FUNC/PROC, primo pcode del corpo, ENDFUNC/ENDPROC
  vector<Parm> parms;
  Ty ris=T_UNK;
  string risCls; PTipo risTs; int risPar=-1; bool risParNonNil=false;
  vector<string> parTipo;             // func generica: i nomi dei parametri di tipo, in ordine
  set<string> nomiDichiarati;         // parametri e var del corpo (e i parametri di tipo, il nome)
  string classe;                      // la classe non generica che la contiene ("" fuori o generica)
  // change eventi: giro il pcode EMITEVENT <fine>; la clausola modifies (senza, gli osservatori possono fare di tutto)
  bool evento=false, haModifica=false;
  int giro=-1;
  vector<string> modifica;
  bool conOsserva=false;              // un osservatore: controlla il pre dell'evento in testa al corpo (OBSERVER "<v> <e>")
  bool generatore=false;              // change generatori: ha GENERATOR, la chiamata da' un generatore
  bool genInfinito=false;             // ... e nessun cammino arriva alla fine del corpo (riassunti)
  bool risNonNil=false;               // func: ogni cammino arriva alla fine con result non nil
  int testaFine=0;                    // [corpo, testaFine): salvataggi old. e pre
  int codaInizio=0;                   // [codaInizio, fine): i post
  bool codaOk=false;
  // change contratti-ereditati: un metodo: i post che una derivata eredita ([inizio, POST)), quelli che non nominano
  // variabili del corpo ne' parametri assegnati dal corpo (leggiPromessa nell'interprete); se la testa ha dei pre
  vector<pair<int,int>> postEred;
  bool conPre=false;
  set<string> scrittiCorpo;           // nomi scritti nel corpo (prima dei post)
  set<string> rifScritti;             // change argomenti-nome-verify: parametri scritti o passati con @ nel corpo
  bool corpoSenzaChiamate=true;       // nessuna CALL, STORESLICE, STOREX nel corpo: i contenitori passati restano
};

static vector<Unita> unita;
static map<string,int> funcModulo;    // func/proc del modulo (non metodi, non generiche) -> unita'
// l'identita' della func del modulo n come valore (change leggi-in-verify)
static string idFunz(const string& n){
  auto f=funcModulo.find(n);
  return f==funcModulo.end()?"":"fn"+to_string(f->second);
}
// le func/proc astratte del modulo, che sono anche tipi nominali (change leggi-e-test), e per ogni
// func/proc del modulo le astratte che dichiara con <f> (IMPLEMENTS_FUNC); noto=false se un tipo di
// <f> non e' un nome semplice. Nei valori e nei tipi: "&f" una func/proc del modulo (Val::di),
// "@a" il tipo dell'astratta a (T_CLS/T_CLSN, come una classe)
static set<string> astratteModulo;
// confronto (change sort-e-compare): per <Compare[X]>, unico, i pcode di X (da, a)
struct Implementa { set<string> astratte; bool noto=true; pair<int,int> confronto={-1,-1}; };
static map<string,Implementa> implementaModulo;
// change leggi-in-verify: le func pure del modulo con risultato int/bool (chiave: il nome) e le
// astratte pure (chiave "@a"); le loro chiamate sono applicazioni dei simboli ap<k>t/ap<k>i/ap<k>b
struct InfoFunz { int k=0; bool stato=false; int npar=0; };
static map<string,InfoFunz> funzPure;
static map<string,int> funcGeneriche; // func/proc generiche del modulo senza vincoli -> unita'
// change verifica-parametri-valore
// le classi generiche del modulo: per ogni parametro, nell'ordine, se e' un parametro valore
static map<string,vector<bool>> classiGeneriche;
// change vincoli-verify: i template del modulo (GENERIC_CLASS, GENERIC_FUNC fuori dalle classi): il
// genere (1 proc, 2 func, 3 classe), i parametri, quali sono parametri valore e, per ogni parametro di
// tipo, i vincoli come tipi completi (T_UNK se verify non li sa valutare)
struct InfoTemplate { int genere=0; vector<string> par; vector<bool> valore; vector<vector<TipoS>> vincoli; };
static map<string,InfoTemplate> templateModulo;
// le func/proc generiche del modulo con parametri valore: i loro nomi e, per ogni parametro, il
// modello del suo tipo quando e' C[...] con C una classe generica del modulo (vector[T,n]): il
// template e, per ogni posizione, il nome del parametro della func scritto li' ("" altrimenti)
// altro: il tipo non e' un modello ma nomina un parametro della func (array[vector[T,n]]): puo'
// dedurlo anche lui
struct ModelloParm { string templ; vector<string> nomi; bool altro=false; };
struct InfoGenerica { vector<string> valori; vector<ModelloParm> parms; };
static map<string,InfoGenerica> modelliFunz;
// le variabili del modulo che solo il codice di modulo puo' scrivere: una chiamata non le cambia
static set<string> stabili;

// le classi del modulo (non generiche): le basi e le interfacce scritte come nomi semplici
struct InfoClasse {
  vector<string> basi;                // basi e interfacce (<I>): per is e --typecheck contano uguali
  bool basiNote=true;                 // ogni base e' un nome semplice (non m.A, non mia[int])
  bool semplice=true;                 // senza Init ne' inizializzatori: costruirla non esegue codice
};
static map<string,InfoClasse> classiModulo;

// la classe a deriva da b (o vi si conforma): 1 si', 0 no, -1 non si sa (una base di un altro
// modulo, o a non e' una classe del modulo)
static int implementaAstratta(const string& f,const string& a,int prof){
  if (f==a) return 1;
  auto it=implementaModulo.find(f);
  if (it==implementaModulo.end()) return 0;           // nessun <f>
  if (prof>100) return -1;
  bool ignoto=!it->second.noto;
  for (const string& x:it->second.astratte) {
    int r=implementaAstratta(x,a,prof+1);
    if (r==1) return 1;
    if (r<0) ignoto=true;
  }
  return ignoto?-1:0;
}

// change nomi-membri-verify: la tabella dei membri delle classi (definite piu' avanti)
//   nomeInClasse: -1 classe non decidibile (generica, di un altro modulo, basi incerte), 1 n e' un
//   membro, 2 non lo e' ma una classe del modulo derivata lo dichiara, 0 nessuna
static int nomeInClasse(const string& cls,const string& n);
//   esitoMembro (o.x / C.x): -1 non decidibile, 1 va bene, 0 errore (msg il messaggio), 3 assente
static int esitoMembro(const string& cls,const string& n,bool scrittura,bool istanza,string& msg);

// change stati-verify: un tipo C.Nome e' la classe "C$k" (k lo stato nella classe C che lo dichiara;
// '$' non sta in un nome). k1 e' annidato in k2 (o e' lui) nella classe cls
static bool statoDentro(const string& cls,int k1,int k2);

// change moduli-verify: il modulo letto di un nome qualificato (q.C: il modulo q, locale = C); nullptr
// per un nome del modulo corrente o di un modulo non letto
static Modulo* moduloDiNome(const string& c,string& locale);
// una base scritta q.A (q il simbolo di un import del modulo corrente): il modulo letto e A
static bool baseEsterna(const string& b,Modulo*& q,string& loc);
static int derivaDa(const string& a,const string& b,int prof=0){
  if (a==b) return 1;
  // change moduli-verify: due classi dello stesso modulo letto si confrontano nelle sue tabelle; una
  // classe di un altro modulo e una di questo (o di un terzo): non si sa
  {
    string la, lb;
    Modulo* ma=moduloDiNome(classeBase(a),la);
    Modulo* mb=moduloDiNome(classeBase(b),lb);
    if (ma) {
      // a e' di un altro modulo: si guarda da li', con b visto da quel modulo
      if (a.find('$')!=string::npos || b.find('$')!=string::npos || prof>100) return -1;
      Modulo* qui0=M;
      string b2=qualifica(qui0,ma,b);
      if (b2.empty()) return -1;
      InModulo g(ma);
      return derivaDa(la,b2,prof+1);
    }
  }
  // gli stati: C$k1 <= C$k2 se k1 e' annidato in k2; C$k <= B se C <= B; una classe sotto uno stato
  // dipende dall'istanza (non si sa)
  size_t sa=a.find('$'), sb=b.find('$');
  if (sb!=string::npos) {
    if (sa==string::npos || a.compare(0,sa,b,0,sb)!=0) return -1;
    return statoDentro(a.substr(0,sa),atoi(a.c_str()+sa+1),atoi(b.c_str()+sb+1))?1:-1;
  }
  if (sa!=string::npos) return derivaDa(a.substr(0,sa),b,prof);
  // le funzioni e i tipi delle astratte: una funzione sta nel tipo @a se lo implementa
  bool fa=!a.empty() && (a[0]=='&' || a[0]=='@'), fb=!b.empty() && b[0]=='@';
  if (fa || fb) return fa && fb ? implementaAstratta(a.substr(1),b.substr(1),prof) : 0;
  if (!a.empty() && a[0]=='#') return 0;            // non un'istanza: una stringa, un array...
  auto it=classiModulo.find(a);
  if (it==classiModulo.end() || prof>100) return -1;
  bool ignoto=!it->second.basiNote;
  for (const string& x:it->second.basi) {
    // change moduli-verify: una base q.A di un modulo letto, con il nome qualificato di q
    string x2=x;
    if (x.find('.')!=string::npos) { Modulo* q; string loc; x2=baseEsterna(x,q,loc)?q->nomeQ+"."+loc:""; }
    int r=x2.empty()?-1:derivaDa(x2,b,prof+1);
    if (r==1) return 1;
    if (r<0) ignoto=true;
  }
  return ignoto?-1:0;
}

// costruire la classe non esegue codice: niente Init ne' inizializzatori, nemmeno nelle basi
static bool classeSemplice(const string& a,int prof=0){
  auto it=classiModulo.find(a);
  if (it==classiModulo.end() || !it->second.basiNote || !it->second.semplice || prof>100) return false;
  for (const string& x:it->second.basi) if (!classeSemplice(x,prof+1)) return false;
  return true;
}

// i nomi che il codice di modulo dichiara, in qualunque punto (var, func, class, type, enum, i
// simboli di import e i nomi di from): uno STORE per nome di un altro nome fallisce sempre
static set<string> nomiModulo;

// ---------------------------------------------------------------------------------------------
// i built-in (change argomenti-builtin-verify): le firme come l'interprete le stampa (? At,
// ? "".Left, ? math.Sqrt, senza < > e " -- built-in"), per i built-in di builtin, i metodi dei tipi
// e i moduli nativi. Va tenuta allineata con l'interprete: verify_test.sh confronta questa tabella
// (VERIFY_FIRME=1) con le firme e i Dict stampati dall'interprete.
static const char* const testiFirme[]={
  "func any error.Value()",
  "func str error.Message()",
  "func str error.Module()",
  "func int error.Line()",
  "func any generator.Next()",
  "func bool generator.Eof()",
  "proc generator.Close()",
  "proc thread.Join()",                         // change thread-a-turno
  "func any thread.Result()",
  "func bool thread.Finished()",
  "proc channel.Send(any value)",               // change canali
  "func any channel.Next()",
  "func bool channel.Eof()",
  "proc channel.Close()",
  "func int channel.get_Len()",
  "proc builtin.Join(array[thread]! threads)",
  "func int builtin.JoinAny(array[thread]! threads)",
  "func bool builtin.typecheck(bool on)",
  "func int builtin.At(str! find, str! source, int! occurrence:=1)",
  "func int builtin.RAt(str! find, str! source, int! occurrence:=1)",
  "func int builtin.Asc(str! text)",
  "func str builtin.Chr(int! code)",
  "func str builtin.Str(any value)",
  "func int builtin.IntVal(str text, int fallback)",
  "func float builtin.FloatVal(str text, float fallback)",
  "func any builtin.Val(str text, any fallback)",
  "func any builtin.Max(any values ...)",
  "func any builtin.Min(any values ...)",
  // change attributi-per-nome: di ogni istanza (Clone e' una chiamata opaca)
  "func any instance.LoadAttr(str! name)",
  "proc instance.StoreAttr(str! name, any value)",
  "func any instance.AttrType(str! name)",
  "func str value.Print()",                     // il metodo di ogni valore non nil (change metodo-print)
  "func date builtin.MakeDate(int! year, int! month, int! day)",
  "func datetime builtin.MakeDateTime(int! year, int! month, int! day, int! hour:=0, int! minute:=0, int! second:=0, int! millisecond:=0)",
  "func clocktime builtin.MakeClockTime(int! hour, int! minute:=0, int! second:=0, int! millisecond:=0)",
  "func str str.Left(int! count)",
  "func str str.Right(int! count)",
  "func str str.Substr(int! start, int count)",
  "func int str.get_Len()",
  "func str str.Upper()",
  "func str str.Lower()",
  "func str str.Trim()",
  "func int str.At(str! find, int! occurrence:=1)",
  "func int str.RAt(str! find, int! occurrence:=1)",
  "func int array.get_Len()",
  "func any array.Clone()",
  "proc array.Append(any value)",
  "func any array.Sort(any order)",
  "proc array.Insert(int! index, any value)",
  "func any array.Remove(int! index)",
  "func int dict.get_Len()",
  "func any dict.Clone()",
  "func bool dict.Has(any! key)",
  "func any dict.Get(any! key, any fallback)",
  "func any dict.Remove(any! key)",
  "func array[str] dict.Keys()",
  "func array[any] dict.Values()",
  "proc dict.Clear()",
  "func int tuple.get_Len()",
  "func array[any] tuple.ToArray()",
  "func any tuple.Clone()",
  "func int date.Year()",
  "func int date.Month()",
  "func int date.Day()",
  "func int date.DayOfWeek()",
  "func int date.DayOfYear()",
  "func bool date.IsLeapYear()",
  "func int date.DaysInMonth()",
  "func date date.AddDays(int! days)",
  "func date date.AddMonths(int! months)",
  "func date date.AddYears(int! years)",
  "func int date.DaysTo(date! other)",
  "func date date.StartOfMonth()",
  "func date date.EndOfMonth()",
  "func str date.Format(str pattern:=\"YYYY-MM-DD\")",
  "func datetime date.WithTime(clocktime t)",
  "func int datetime.Year()",
  "func int datetime.Month()",
  "func int datetime.Day()",
  "func int datetime.Hour()",
  "func int datetime.Minute()",
  "func int datetime.Second()",
  "func int datetime.Millisecond()",
  "func int datetime.DayOfWeek()",
  "func int datetime.DayOfYear()",
  "func bool datetime.IsLeapYear()",
  "func int datetime.DaysInMonth()",
  "func date datetime.Date()",
  "func clocktime datetime.Time()",
  "func datetime datetime.AddDays(int! days)",
  "func datetime datetime.AddMonths(int! months)",
  "func datetime datetime.AddYears(int! years)",
  "func datetime datetime.AddHours(int! hours)",
  "func datetime datetime.AddMinutes(int! minutes)",
  "func datetime datetime.AddSeconds(int! seconds)",
  "func datetime datetime.AddMilliseconds(int! milliseconds)",
  "func int datetime.DaysTo(datetime! other)",
  "func int datetime.SecondsTo(datetime! other)",
  "func int datetime.MillisecondsTo(datetime! other)",
  "func str datetime.Format(str pattern:=\"YYYY-MM-DD HH:mm:ss\")",
  "func int clocktime.Hour()",
  "func int clocktime.Minute()",
  "func int clocktime.Second()",
  "func int clocktime.Millisecond()",
  "func clocktime clocktime.AddHours(int! hours)",
  "func clocktime clocktime.AddMinutes(int! minutes)",
  "func clocktime clocktime.AddSeconds(int! seconds)",
  "func clocktime clocktime.AddMilliseconds(int! milliseconds)",
  "func int clocktime.SecondsTo(clocktime! other)",
  "func int clocktime.MillisecondsTo(clocktime! other)",
  "func str clocktime.Format(str pattern:=\"HH:mm:ss\")",
  "func bool Socket.Bind(int! port:=50001, str! address:=\"127.0.0.1\")",
  "func bool Socket.Listen(int! conn:=1)",
  "func Socket Socket.Accept()",
  "func bool Socket.Connect(str! server, int! port:=50001)",
  "func bool Socket.Send(str! data)",
  "func str Socket.Recv(int len)",
  "func bool Socket.Write(str! text:=\"\", bool! newline:=true)",
  "func str Socket.ReadLine()",
  "func str Socket.Read(int! count)",
  "func str Socket.ReadAll()",
  "proc Socket.Close()",
  "proc Socket.SetTimeout(int! milliseconds)",
  "func bool Socket.get_TimedOut()",
  "func str Socket.get_Error()",
  "func str Socket.get_Addr()",
  "func int Socket.get_Port()",
  "func bool Socket.get_Closed()",
  "func bool Socket.get_Bound()",
  "func bool Socket.get_Listening()",
  "func bool Socket.get_Connected()",
  // change modulo-os
  "func bool file.Delete(str! name)",
  "func bool file.Rename(str! oldname, str! newname)",
  "func bool file.ReadOnly(str! name, bool set)",
  "func str file.Path(str! name)",
  "func str file.Name(str! name)",
  "func str file.Ext(str! name)",
  "func bool file.Touch(str! name)",
  "func datetime file.Time(str! name, bool! utc:=false)",
  "func bool file.SetTime(str! name, datetime! time, bool! utc:=false)",
  "func bool Pipe.Open()",
  "proc Pipe.Close()",
  "func bool Pipe.Eof()",
  "func str Pipe.Read()",
  "func str Pipe.Next()",
  "func str Pipe.ReadAll()",
  "proc Pipe.Write(str! data:=\"\", bool! newline:=true)",
  "proc Pipe.WriteLine(str! data:=\"\")",
  "func bool Pipe.get_Opened()",
  "func bool Pipe.get_Closed()",
  "func bool Pipe.get_Readable()",
  "func bool Pipe.get_Writable()",
  "func bool os.Delete(str! name)",
  "func bool os.Rename(str! oldname, str! newname)",
  "func bool os.ReadOnly(str! name, bool set)",
  "func bool os.Exist(str! name)",
  "func bool os.IsDir(str! name)",
  "func bool os.IsLink(str! name)",
  "func bool os.Copy(str! f1, str! f2)",
  "func bool os.Move(str! f1, str! f2)",
  "func bool os.Md(str! dir)",
  "func bool os.Rd(str! dir)",
  "func any os.Cd(str dir)",
  "func any os.Dir(str! name:=\"*\", bool! files:=true, bool! dirs:=true, bool! split:=false)",
  "func any os.DirCount(str! name:=\"*\", bool! files:=true, bool! dirs:=true, bool! split:=false, bool! recursive:=false)",
  "func int os.Exec(str|array[str]! cmd, int! show:=1, bool! wait:=false, str! run16:=\"\", str dir, Pipe|File input, Pipe|File output, Pipe|File error)",
  "func int os.Wait(int! pid, int timeout)",
  "func dict[str] os.SystemInfo()",
  "func str os.UserName()",
  "func str os.ProgramDataPath()",
  "func str os.Error()",
  // change modulo-term
  "func bool term.Open(bool! ctrl_c:=false, bool! mouse:=false)",
  "proc term.Close()",
  "func bool term.Opened()",
  "func str term.Error()",
  "func str term.Key(int timeout)",
  "func int term.MouseRow()",
  "func int term.MouseCol()",
  "func int term.Width()",
  "func int term.Height()",
  "proc term.Draw(array[str] lines, array[str] styles, int row, int col)",
  "proc term.Style(str! name, str fore, str back, bool! bold:=false, bool! underline:=false, bool! reverse:=false)",
  "func int term.TextWidth(str! text)",
  "func str term.Fit(str! text, int! width, str! fill:=\" \")",
  // change modulo-zip
  "func bool Zip.Open(str! name, str! mode:=\"r\")",
  "func bool Zip.Close()",
  "func bool Zip.ExtractFile(str! name, str save_as, bool! touch:=false, int@ crc32)",
  "func bool Zip.Extract(str! root:=\".\", array[str] files, bool! keep_relative_path:=true, bool! touch:=false, bool! unsafe:=false)",
  "func File Zip.OpenFile(str! name, str save_as, bool! touch:=false)",
  "func bool Zip.Has(str! name)",
  "func array[str] Zip.Dir(bool! files:=true, bool! dirs:=false)",
  "func bool Zip.CompressFile(str! name, str store_as, int! compression_level:=-1)",
  "func bool Zip.Compress(str dir, str! filter:=\"*\", array[str] files, bool! recursive:=true, bool! store_empty_dir:=false, bool! keep_relative_path:=true, str! prefix_path:=\"\", int! compression_level:=-1)",
  "func str Zip.get_Name()",
  "func str Zip.get_Mode()",
  "func str Zip.get_Error()",
  "func bool Zip.get_Opened()",
  "func bool Zip.get_Closed()",
  "func bool Zip.get_Readable()",
  "func bool Zip.get_Writable()",
  "func Zip zip.Open(str! name, str! mode:=\"r\")",
  "func int zip.Crc32(str! name)",
  "func str socket.GetHost()",
  "func str socket.GetHostByName(str! name)",
  "func str socket.GetHostByAddr(str! addr)",
  "func Server ipc.Register(str! name, any! obj, str! group:=\"\", bool multithread, int threads)",
  "func Proxy ipc.Object(str! name, str server, int! timeout:=0)",
  "func array[str] ipc.Servers(str server, str group)",
  "func int ipc.Serve(int milliseconds)",
  "proc Server.Unregister()",
  "func str Server.get_Name()",
  "func str Server.get_Group()",
  "proc File.Open(str! name, str! mode:=\"r\")",
  "proc File.Close()",
  "func bool File.get_Opened()",
  "func bool File.get_Closed()",
  "func bool File.get_Readable()",
  "func bool File.get_Writable()",
  "func bool File.Eof()",
  "func str File.Read()",
  "func str File.Next()",
  "func str File.ReadAll()",
  "proc File.Write(str! text:=\"\", bool! newline:=true)",
  "proc File.WriteLine(str! text)",
  "proc File.Save(any value)",
  "func any File.Retrieve(any fallback)",
  "proc File.SaveTerm()",
  "proc File.RetrieveTerm()",
  "proc File.SaveHeader(str! header:=\"Header\", int! major:=1, int! minor:=0)",
  "func bool File.RetrieveHeader(str! header:=\"Header\", int! major:=1, int! minor:=0, bool! raiseerror:=true)",
  "func bool File.QueryHeader(str@ header, int@ major, int@ minor)",
  "proc MemFile.SetText(str! text)",
  "func str MemFile.Text()",
  "func float math.Exp(float! x)",
  "func float math.Ln(float! x)",
  "func float math.Log(float! x, float! base:=10.0)",
  "func float math.Log2(float! x)",
  "func int|float math.Pow(int|float! base, int|float! exponent)",
  "func int|float math.Sqr(int|float! x)",
  "func float math.Sqrt(float! x)",
  "func float math.Cbrt(float! x)",
  "func float math.Power(float! base, float! exponent)",
  "func float math.Root(float! base, float! exponent)",
  "func float math.Hypot(float! x, float! y)",
  "func float math.Sin(float! x)",
  "func float math.Cos(float! x)",
  "func float math.Tan(float! x)",
  "func float math.Arcsin(float! x)",
  "func float math.Arccos(float! x)",
  "func float math.Arctan(float! x)",
  "func float math.Arctan2(float! y, float! x)",
  "func float math.ArcSin(float! x)",
  "func float math.ArcCos(float! x)",
  "func float math.ArcTan(float! x)",
  "func float math.Sinh(float! x)",
  "func float math.Cosh(float! x)",
  "func float math.Tanh(float! x)",
  "func float math.Radians(float! degrees)",
  "func float math.Degrees(float! radians)",
  "func int|float math.Abs(int|float! x)",
  "func int math.Sign(int|float! x)",
  "func int|float math.Min(int|float! a, int|float! b)",
  "func int|float math.Max(int|float! a, int|float! b)",
  "func int|float math.Clamp(int|float! x, int|float! low, int|float! high)",
  "func int math.Gcd(int! a, int! b)",
  "func int math.Lcm(int! a, int! b)",
  "func int math.Floor(int|float! x)",
  "func int math.Ceil(int|float! x)",
  "func int|float math.Round(int|float! x, int digits)",
  "func int math.Rand(int! range)",
  "proc math.Randomize(int seed)",
  "func int math.Trunc(int|float! x)",
  "func bool math.IsNan(float! x)",
  "func bool math.IsInf(float! x)",
  "func bool math.IsFinite(float! x)",
  "func File file.Open(str! name, str! mode:=\"r\")",
  "func bool file.Exist(str! name)",
  "func int file.Size(str! name)",
  "func date time.Date(bool! utc:=false)",
  "func int time.Milliseconds()",
  "func clocktime time.ClockTime(bool! utc:=false)",
  "func datetime time.DateTime(bool! utc:=false)",
  "func int time.Seconds()",
  "proc time.Sleep(int! milliseconds)",
  // change modulo-param
  "func array[str] param.Args()",
  "func int param.Count(bool! full:=false)",
  "func str param.Param(int! n:=0, bool! full:=false)",
  "func bool param.Opt(str! name)",
  "func str param.Val(str! name)",
  "func str param.RunningProgram()",
  "func str param.WorkingPath()",
};

// change metodo-print: stampare un'istanza esegue il Print della sua classe. nomePrint: un modulo letto
// dichiara il nome Print (o l'accessore get_Print), un modulo importato non si e' potuto leggere, o il
// programma rilegge valori con Retrieve; mentre i moduli si caricano non si sa ancora, e vale si'
static bool nomePrint=false;
static int inCaricamento=0;
static bool stampaEsegue(){ return nomePrint || inCaricamento>0; }

struct ParBI { string tipo, nome; bool def=false; string defTesto; bool va=false; };
struct FirmaBI {
  string testo, cont, nome, ris;   // cont: builtin, il tipo del metodo (str, array...) o il modulo nativo
  bool func=false;
  vector<ParBI> parms;
  bool puro=true;                  // come bi_puro dell'interprete: typecheck, time, file, File no
  bool muta=false;                 // modifica il ricevente (Append, Insert, Remove, Clear)
  bool conRif=false;               // ha parametri T@ (change intestazione-file): la chiamata resta opaca
  bool risNil=false;               // il risultato puo' essere nil: any, file.Open, le letture di un Socket, ipc.Register, param.Val... (i RETURN_NIL)
};
static vector<FirmaBI> firmeBI;
static map<pair<string,string>,int> indiceBI;   // (contenitore, nome) -> firma

// i nomi di theBuiltIn: una LOAD per nome di uno di questi non fallisce (error non e' una funzione)
static set<string> nomiBuiltin;

static void leggiFirme(){
  for (const char* t:testiFirme) {
    FirmaBI f;
    f.testo=t;
    string s=t;
    size_t p=s.find(' ');
    f.func=s.substr(0,p)=="func";
    string resto=s.substr(p+1);
    if (f.func) { p=resto.find(' '); f.ris=resto.substr(0,p); resto=resto.substr(p+1); }
    size_t par=resto.find('(');
    string qual=resto.substr(0,par);
    size_t d=qual.find('.');
    f.cont=qual.substr(0,d); f.nome=qual.substr(d+1);
    string lista=resto.substr(par+1,resto.size()-par-2);
    while (!lista.empty()) {
      size_t c=lista.find(", ");
      string x=lista.substr(0,c);
      lista=c==string::npos?"":lista.substr(c+2);
      ParBI q;
      size_t sp=x.find(' ');
      q.tipo=x.substr(0,sp);
      if (q.tipo.back()=='@') f.conRif=true;
      string n=x.substr(sp+1);
      size_t a=n.find(":=");
      if (a!=string::npos) { q.def=true; q.defTesto=n.substr(a+2); n=n.substr(0,a); }
      if (n.size()>4 && n.compare(n.size()-4,4," ...")==0) { q.va=true; n=n.substr(0,n.size()-4); }     // change numeri-dal-testo
      q.nome=n;
      f.parms.push_back(q);
    }
    f.puro=!(f.cont=="time" || f.cont=="file" || f.cont=="File" || f.cont=="MemFile" || f.cont=="socket" || f.cont=="Socket" || f.cont=="ipc" || f.cont=="Server" || f.cont=="zip" || f.cont=="Zip" || f.cont=="os" || f.cont=="Pipe" || (f.cont=="builtin" && f.nome=="typecheck") || f.nome=="StoreAttr" || f.cont=="thread" || f.nome=="Join" || f.nome=="JoinAny" ||
             (f.cont=="math" && (f.nome=="Rand" || f.nome=="Randomize")) || (f.cont=="term" && f.nome!="TextWidth" && f.nome!="Fit"));
    f.muta=(f.cont=="array" && (f.nome=="Append" || f.nome=="Insert" || f.nome=="Remove" || f.nome=="Sort")) ||
           (f.cont=="dict" && (f.nome=="Remove" || f.nome=="Clear"));
    static const set<string> nilSocket={"Accept","Recv","ReadLine","Read","ReadAll","GetHost","GetHostByName","GetHostByAddr"};
    f.risNil=f.ris=="any" || (f.cont=="file" && f.nome=="Open") || ((f.cont=="Socket" || f.cont=="socket") && nilSocket.count(f.nome)) ||
             (f.cont=="ipc" && (f.nome=="Register" || f.nome=="Object")) || (f.cont=="param" && (f.nome=="Param" || f.nome=="Val")) ||
             f.cont=="zip" || (f.cont=="Zip" && f.nome=="OpenFile") ||
             (f.cont=="file" && (f.nome=="Time" || f.nome=="ReadOnly")) ||          // change modulo-os
             (f.cont=="os" && (f.nome=="ReadOnly" || f.nome=="Exec" || f.nome=="Wait" || f.nome=="UserName")) ||
             (f.cont=="term" && (f.nome=="Key" || f.nome=="Width" || f.nome=="Height" || f.nome=="MouseRow" || f.nome=="MouseCol"));
    indiceBI[{f.cont,f.nome}]=(int)firmeBI.size();
    firmeBI.push_back(f);
    if (f.cont=="builtin") nomiBuiltin.insert(f.nome);
  }
  nomiBuiltin.insert("error");
  nomiBuiltin.insert("channel");                    // change canali
  nomiBuiltin.insert("Iterable");                   // change iterable
  nomiBuiltin.insert("Compare");                    // change sort-e-compare: scritta in cpl2, non ha una firma nella tabella
  // change write-a-capo: Write in un .pcd fino alla 0.0.3 ha un parametro solo. Non e' una firma da elencare
  for (const char* c:{"File","Socket"}) {
    FirmaBI f=firmeBI[indiceBI[{c,"Write"}]];
    f.testo.clear();
    f.parms.resize(1);
    f.parms[0].def=false;
    indiceBI[{c,"Write@0.0.3"}]=(int)firmeBI.size();
    firmeBI.push_back(f);
  }
}
// i moduli nativi: l'import di uno di questi nomi non legge mai un file
// change modulo-time: la classe time.Timer, scritta in cpl2 (timer.cpl), e' un modulo letto dal p-code interno, solo se
// qualcuno la nomina. Allora le attese (time.Sleep, term.Key) eseguono gli osservatori
static Modulo* theModuloTimer=nullptr;
static const set<string> moduliNativiBI={"time","file","math","socket","ipc","param","zip","os","term"};
// i simboli degli import di moduli nativi del modulo verificato (import math)
static set<string> nativiImportati;
// le costanti dei moduli nativi (math.Pi...): float
static const set<pair<string,string>> costantiBI={{"math","Pi"},{"math","PI"},{"math","E"},{"math","Inf"}};
// change modulo-zip: le costanti di testo (i modi di zip.Open)
static const map<pair<string,string>,string> costantiTestoBI={{{"zip","EXTRACT_FROM_ZIP"},"r"},{{"zip","CREATE_NEW_ZIP"},"w"},
  {{"zip","APPEND_TO_ZIP"},"a"},{{"zip","CREATE_ZIP_AT_END"},"x"},
  {{"os","PLATFORM_WIN"},"WINDOWS"},{{"os","PLATFORM_UNIX"},"UNIX"}};
// change modulo-os: di queste si sa solo che sono testo, che dipende dal sistema
static const set<pair<string,string>> costantiSistemaBI={{"os","SLASH"},{"os","NEW_LINE"}};

// il FUNC/PROC dichiarato da un GENERIC_FUNC in k (change funzioni-generiche), -1 se non c'e'
static int funzioneGenerica(int k){
  for (int g=k+1;g<(int)prg.size();g++)
    if (prg[g].code==P_FUNC || prg[g].code==P_PROC) return g;
  return -1;
}
static map<string,Ty> tipiModulo;     // variabili del modulo -> tipo dichiarato
static map<string,Ty> valoriModulo;   // variabili del modulo -> tipo dei valori possibili (nil se dichiarate senza valore)
static map<string,string> clsModulo;  // variabili del modulo dichiarate con una classe -> la classe
// variabili del modulo dichiarate con un'istanziazione di una classe generica del modulo -> template
// e argomenti, solo quelli che non dipendono dal contesto SMT dell'unita' del modulo (tipi e
// letterali): gli altri diventano valori ignoti (change verifica-parametri-valore)
struct IstModulo { string templ; PElementi args; bool nonNil=false; };
static map<string,IstModulo> istModulo;
static map<string,PTipo> tsModulo;    // variabili del modulo dichiarate con un container -> il tipo completo
// change costanti-modulo-verify: le costanti del modulo il cui valore alla dichiarazione vale in
// ogni unita' (nil, un intero o un booleano letterale, una stringa con il suo testo, un valore non
// nil di genere base): una func le legge con quel valore. costNonPortabili: dichiarate (CONST) con
// un valore che non lo e', o con due valori diversi
static map<string,Val> costModulo;
static set<string> costNonPortabili;
// la classe non generica cls blocca il nome n (CLASSUSE): nessun membro della gerarchia lo nasconde
static bool classeBloccaNome(const string& cls,const string& n);
// change chiamate-metodi-verify: il metodo m che l'interprete esegue su un'istanza di cls (la tabella
// dei membri: la ridefinizione piu' vicina) come nome di unita' <origine>.<m>; "" se cls non e' una
// classe non generica del modulo, la tabella e' incerta, m non e' un metodo, e' generico o local
static string metodoDiClasse(const string& cls,const string& m);
static bool membroCertoDi(const string& cls,const string& n);      // change reads-modifies
static bool tabellaCerta(const string& cls);
static bool basiDiClasse(const string& cls,vector<string>& basi);
static bool classeBloccaNome(const string& cls,const string& n);
// change attributi-verify: un attributo modellato di una classe del modulo (tabella certa): la chiave
// K delle sue funzioni (per la classe che lo dichiara), il tipo, se ha un valore iniziale, se e'
// protetto da uno stato; e se la gerarchia di una classe ha invarianti

struct Interrotto { string motivo; };

// effetto sulla pila di un pcode di espressione o di tipo; false se non lo si conosce
static bool effetto(const Ins& x,int& pop,int& push){
  long long n=x.n;
  pop=0; push=0;
  switch (x.code) {
    case P_LINE: case P_CONST: case P_ENUM: case P_CLASSUSE: case P_FOREACH_VAR: case P_FOREACH_KEY:
    case P_FOR_NEXT: case P_BEGIN: case P_ENDBEGIN: case P_LOCAL: case P_EFFECTS: return true;
    // stati delle classi (change stati-classi): nessun effetto sulla pila; STATE_PRE (il pre
    // implicito) non e' modellato in passo(), quindi e' opaco e conta come una chiamata
    case P_CLASS_WITH: case P_GUARD: case P_STATE_PRE: case P_LISKOV: case P_PROMISED: case P_DELEGATE: case P_OBSERVER: case P_EMITEVENT: return true;
    case P_REDEF: pop=1; return true;
    case P_CLASS_INVARIANT: return true;          // change invarianti: registra l'invariante a runtime
    case P_INVARIANT: pop=(int)n; return true;
    case P_NATIVE_ARGS: case P_NATIVE: return true;   // change librerie-native: vedi passo()
    case P_POSTS: return true;                   // contratti-ereditati: dove cominciano i post di un metodo
    case P_QUESTION: return true;                // elaborazione: elencate da stampaDomande
    case P_MODULE_LOCAL: return true;            // moduli-locali: lo legge leggiImportENomi
    case P_DEFAULT: return true;                 // var-default: segna l'attributo per Save
    case P_EMPTY: pop=1; push=2; return true;    // il tipo resta sotto
    case P_EMPTY_OF: push=1; return true;
    case P_GENERATOR: return true;               // generatori: da qui il corpo gira al primo Next
    case P_YIELD: pop=1; return true;
    case P_GENERATOR_TYPE: pop=1; push=1; return true;
    case P_START: pop=(int)n+1+(x.op.find_first_of("MC")!=string::npos); push=1; return true;   // change thread-a-turno; M: start-max, C: start-pool
    case P_OWN: case P_ENDOWN: case P_SHARED: return true;
    case P_OWN_WHEN: pop=1; return true;
    case P_THREAD_TYPE: pop=(int)n; push=1; return true;
    case P_PURE: return true;                    // funzioni-pure: marca la testata, nessun effetto
    case P_PURE_READ: return true;               // un controllo del modulo, nessun effetto sulla pila
    case P_PLUS: case P_MINUS: case P_MULT: case P_FDIV: case P_MOD: case P_IDIV: case P_LT: case P_LE:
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
    case P_STATE: pop=primaParola(x.op).back()==':'?2:1; return true;   // con il messaggio (change messaggio-di-state)
    case P_PRINT: case P_PRINT_CONT: case P_ASSERT: case P_PRE: case P_POST: case P_ASSUME: case P_IMPORT:
    case P_IMPLEMENTS: case P_INHERIT: case P_RAISE: case P_IMPLEMENTS_FUNC:
      pop=(int)n; return true;
    case P_FROM: pop=(int)n+1; return true;
    case P_GENERIC_INST: case P_MULTISLICE: pop=(int)n+1; push=1; return true;
    case P_MULTISTORESLICE: pop=(int)n+2; push=1; return true;
    case P_COMPR_APPEND: pop=x.op=="2"?2:1; return true;
    case P_FOREACH_INIT: pop=x.op=="2"?2:1; push=1; return true;
  }
  return false;
}

// il genere di un tipo base o di un container (in Val::di, Var::cls, TipoD::cls come il nome di una
// classe): i valori di un genere non sono mai di un altro, salvo un int dove si vuole un float
// (la promozione). "" per un tipo di cui non si sa il genere (le firme)
static string genereTipo(int code){
  switch (code) {
    case P_STR_TYPE: return "#str";
    case P_FLOAT_TYPE: return "#float";
    case P_DATE_TYPE: return "#date";
    case P_DATETIME_TYPE: return "#datetime";
    case P_TIME_TYPE: return "#clocktime";
    case P_ARRAY_TYPE: return "#array";
    case P_DICT_TYPE: return "#dict";
    case P_TUPLE_TYPE: return "#tuple";
    case P_GENERATOR_TYPE: return "#generator";
    case P_THREAD_TYPE: return "#thread";         // senza elemento (thread): args vuoto, qualunque thread
  }
  return "";
}
// change istruzione-state: file.File e file.MemFile sono i generi "#file" e "#memfile", con "$k" lo stato k
// change modulo-socket: "#socket" e' un genere dello stesso tipo, con i suoi quattro stati
static bool eSocket(const string& g){ return classeBase(g)=="#socket"; }
// change modulo-zip: "#zip", con gli stati di un File. Il modulo di un genere: due generi di moduli diversi sono estranei
static string moduloFile(const string& g){ string b=classeBase(g); return b=="#file" || b=="#memfile"?"file":b=="#socket"?"socket":b=="#zip"?"zip":b=="#pipe"?"pipe":""; }     // change modulo-os: un Pipe e' estraneo a un File
static int statoFile(const string& n,bool socket=false){
  if (socket) return n=="Closed"?0:n=="Bound"?1:n=="Listening"?2:n=="Connected"?3:-1;
  return n=="Opened"?0:n=="Closed"?1:n=="Readable"?2:n=="Writable"?3:-1;
}
static bool eFile(const string& g){ return !moduloFile(g).empty(); }
// il tipo n del modulo nativo m ha uno di questi generi: il genere, "" se no
static string genereFile(const string& m,const string& n){
  if (m=="file") return n=="File"?"#file":n=="MemFile"?"#memfile":n=="Pipe"?"#pipe":"";
  // change modulo-ipc: due generi senza stati. Un metodo di un Proxy e' sempre codice sconosciuto: mentre aspetta la
  // risposta il programma serve le chiamate degli altri
  if (m=="ipc") return n=="Server"?"#server":n=="Proxy"?"#proxy":"";
  if (m=="zip") return n=="Zip"?"#zip":"";
  return m=="socket" && n=="Socket"?"#socket":"";
}
static string nomeFile(const string& g){ string b=classeBase(g); return b=="#file"?"file.File":b=="#memfile"?"file.MemFile":b=="#zip"?"zip.Zip":b=="#pipe"?"file.Pipe":"socket.Socket"; }
static int statoDiFile(const string& g){ size_t d=g.find('$'); return d==string::npos || g[0]!='#'?-1:atoi(g.c_str()+d+1); }
// il tipo s sta nel tipo t (fileType, memFileType, statoFileType::accettaSottotipo)
static bool sottoFile(const string& s,const string& t){
  if (moduloFile(s)!=moduloFile(t)) return false;
  if (eSocket(t)) return statoDiFile(t)<0 || s==t;
  if (classeBase(t)=="#memfile" && classeBase(s)!="#memfile") return false;
  int a=statoDiFile(s), b=statoDiFile(t);
  return b<0 || a==b || (b==0 && a>=2);
}
static bool genereContenitore(const string& g){ return g=="#array" || g=="#dict" || g=="#tuple" || g=="#generator" || g=="#thread" || g=="#channel"; }

// un tipo letto da valutaTipi: t, la classe se t e' T_CLS/T_CLSN, il parametro di tipo (-1 se no)
// modello: il template di una classe generica del modulo; istTempl/istArgs/istNonNil:
// un'istanziazione; valore: un letterale (l'argomento valore di un'istanziazione)
struct TipoD { Ty t=T_UNK; string cls; PTipo s; int par=-1; bool parNonNil=false, oggetti=false;
               string modello, istTempl; PElementi istArgs; bool istNonNil=false; shared_ptr<const Val> valore;
               Modulo* simbolo=nullptr;      // change moduli-verify: il simbolo di un import (q in q.C)
               bool canale=false;            // change canali: il nome predefinito channel
               string modFile; };        // change istruzione-state: il simbolo di import file (o socket)
// change moduli-verify: il tipo del nome n del modulo letto q visto dal modulo corrente (una classe,
// un enum, un alias, qualificati); false se n non e' un tipo di q
static bool tipoDiAltroModulo(Modulo* q,const string& n,TipoD& d);
// change with-verify: un tipo with dentro un tipo composto (unione, contenitore, tupla, argomento di un
// generico) resta sconosciuto: verify modella solo un with come tipo intero di uno slot
static TipoS senzaWith(const TipoS& t){ if (t.with>=0) return TipoS(); return t; }
// il tipo completo di un TipoD (un parametro di tipo dentro un container e' sconosciuto)
static TipoS completoD(const TipoD& d){
  if (d.s) return *d.s;
  TipoS r; r.t=d.par>=0?T_UNK:d.t; r.cls=d.par>=0?"":d.cls; return r;
}
static TipoD tipoD(Ty t){ TipoD d; d.t=t; return d; }
struct InfoAttr { int K=-1; string nome; TipoD d; bool iniziale=false, guardato=false, libero=false; int guardiaK=0; string origine; };
static bool infoAttributo(const string& cls,const string& n,InfoAttr& a);
static bool gerarchiaInvarianti(const string& cls);
struct AttrEsterno { TipoD d; bool iniziale=false, scrivibile=false, guardato=false; string chiave; };
static bool attributoEsterno(const string& cls,const string& n,bool nudo,AttrEsterno& a);
static bool invariantiGerarchia(const string& cls,vector<pair<string,int>>& out,int prof=0);
static bool membroLocale(const string& cls,const string& n);
static int mioAttributo(const Unita& u,const string& n);
static bool senzaPrint(const string& cls);
static bool classeLetta(const string& cls);                // una classe non generica del modulo
// change delega: n e' un attributo che la classe ha di suo; un attributo inoltrato (della tabella dell'interfaccia), con il
// delegato e la sua classe quando nessun get_n lo sostituisce
static bool casellaVera(const string& cls,const string& n);
static bool inoltrato(const string& cls,const string& n);
static bool attributoInoltrato(const string& cls,const string& n,InfoAttr& a,string& delegato,string& clsDel);
// change stati-verify (definite con la tabella dei membri)
static bool metodoMembro(const string& cls,const string& n,string& origine,int& k);
static bool costruzioneNota(const string& cls,vector<pair<string,int>>& ini,int prof);
static int statoGenitore(const string& cls,int k);         // -1 se lo stato non c'e'
static map<string,int> unitaPerNome;
// change with-verify: per ogni WITH_TYPE valutato, l'unita' nascosta del suo predicato (corpo fra
// WITH_TYPE ed ENDWITH, non verificata come unita')
static map<int,Unita> unitaWith;                       // le unita' per nome (dopo dividiInUnita)

// i parametri valore delle classi generiche del modulo (change parametri-valore): "<Classe> <nome>",
// l'operando di LOAD_PARTIPO, -> il tipo dichiarato. Solo int, bool e i tipi base con un genere: un
// with, un'unione o un enum restano opachi
static map<string,TipoD> parametriValore;

// change unioni-alias-enum-verify: gli alias del modulo (type <tipo> <nome>: l'intervallo dei pcode
// del tipo) e gli enum del modulo (nome -> valori). Un enum e' il genere "#e:<nome>"
static map<string,pair<int,int>> aliasModulo;
static map<string,set<string>> enumModulo;
// change enum-di-classe-verify: gli enum di una classe non generica stanno in enumModulo con il nome
// "C:e" (C la classe che lo dichiara; ':' non sta in un nome), quindi il genere e' "#e:C:e", "#e:q.C:e"
// da un altro modulo. enumClassi: dove un enum si vede per nome nel corpo della classe (dopo la sua
// dichiarazione, fino a ENDCLASS: i tipi di attributi e parametri si valutano li'); genere "" in una
// classe generica (ogni istanziazione ha il suo: sconosciuto)
struct EnumClasse { int da, fine; string nome, genere; };
static vector<EnumClasse> enumClassi;
// l'enum n visto per nome nel pcode k del corpo di una classe, nullptr se non c'e'
static const EnumClasse* enumQui(int k,const string& n){
  for (const EnumClasse& e:enumClassi) if (e.nome==n && e.da<k && k<e.fine) return &e;
  return nullptr;
}
// il genere di C.n / o.n / n in un metodo, n un enum della classe cls (anche ereditato, anche di un
// modulo letto); "" se non lo e' o non si sa
static string enumDiClasse(const string& cls,const string& n);
static bool nelCorpoDi(const string& cls,int k);      // il pcode k e' nel corpo della classe cls
// il nome di un enum come lo stampa l'interprete: solo il suo, senza modulo ne' classe
static string nomeCortoEnum(const string& g){
  size_t p=g.find_last_of(".:");
  return p==string::npos?g:g.substr(p+1);
}
static bool risolviAlias(const string& n,TipoD& d);

// un'unione: le alternative (appiattite) in un TipoS di genere "|"; t e' il tipo dei valori dello
// slot: T_ANY (un'unione ammette tag diversi), T_UNK se un'alternativa non e' modellata (un with, una
// firma: il controllo dell'interprete puo' eseguire codice), T_ANY senza tipo completo se una e' any
static PTipo unione(const vector<TipoS>& alt,Ty& t){
  auto c=make_shared<TipoS>();
  c->t=T_OTHER; c->cls="|";
  bool qualunque=false;
  for (const TipoS& a:alt) {
    if (a.t==T_UNK || (a.t==T_OTHER && a.cls.empty()) || (a.t==T_OTHERN && a.cls.empty())) { t=T_UNK; return nullptr; }
    if (a.t==T_ANY) qualunque=true;
    if (a.cls=="|" && a.t==T_OTHER) { for (const TipoS& b:a.args) c->args.push_back(b); }
    else c->args.push_back(a);
  }
  t=T_ANY;
  if (qualunque) return nullptr;
  return c;
}
static bool eUnione(const TipoS& T){ return (T.t==T_OTHER || T.t==T_OTHERN) && T.cls=="|"; }
// un int scritto in uno slot di questo tipo diventa un float (adattaTipo): un'alternativa float e
// nessuna che accetti l'int
static bool promuoveInt(const TipoS& T){
  if (!eUnione(T)) return false;
  bool fl=false;
  for (const TipoS& a:T.args) {
    if (a.t==T_INT || a.t==T_INTN || a.t==T_ANY) return false;
    if (a.cls=="#float") fl=true;
  }
  return fl;
}

static bool valutaTipi(int a,int b,vector<TipoD>& pila,const vector<string>* parTipo=nullptr);

// il tipo di un alias del modulo (memorizzato; un alias che usa se' stesso, o un'istanziazione,
// resta sconosciuto)
static map<string,TipoD> memoAlias;     // per modulo (struct Modulo)
static set<string> memoAliasInCorso;
static bool risolviAlias(const string& n,TipoD& d){
  map<string,TipoD>& fatti=memoAlias;
  set<string>& inCorso=memoAliasInCorso;
  auto f=fatti.find(n);
  if (f!=fatti.end()) { d=f->second; return true; }
  auto a=aliasModulo.find(n);
  if (a==aliasModulo.end() || inCorso.count(n)) return false;
  inCorso.insert(n);
  vector<TipoD> pila;
  bool ok=valutaTipi(a->second.first,a->second.second,pila,nullptr) && pila.size()==1 &&
          pila[0].par<0 && pila[0].modello.empty() && !pila[0].istArgs;
  inCorso.erase(n);
  if (!ok) return false;
  fatti[n]=pila[0];
  d=pila[0];
  return true;
}

// change vincoli-verify: la tabella dei template del modulo. I vincoli sono i pcode fra il LINE della
// dichiarazione e il GENERIC_*, k oggetti per il parametro "T:k" (per "n=1" il tipo del valore)
static void leggiTemplate(){
  for (int k=0;k<(int)prg.size();k++) {
    int c=prg[k].code;
    if (c==P_CLASS || c==P_WITH_TYPE || c==P_FUNC || c==P_PROC || c==P_EVENT) { if (fineDi[k]>k) k=fineDi[k]; continue; }
    if (c!=P_GENERIC_CLASS && c!=P_GENERIC_FUNC) continue;
    InfoTemplate t;
    string nome;
    const string& op=prg[k].op;
    istringstream is(op);
    int fine=k;
    if (c==P_GENERIC_CLASS) { is >> nome; t.genere=3; fine=fineDi[k]; }
    else {
      int g=funzioneGenerica(k);
      if (g<0) continue;
      nome=prg[g].op; t.genere=prg[g].code==P_FUNC?2:1; fine=fineDi[g];
    }
    int s=k-1;
    while (s>=0 && prg[s].code!=P_LINE) s--;
    vector<TipoD> pila;
    bool ok=valutaTipi(s+1,k,pila,nullptr) && (int)pila.size()==vincoliGenerico(op);
    string w;
    size_t i=0;
    while (is >> w) {
      size_t p=w.find_first_of(":=");
      if (p==string::npos) break;
      int n=atoi(w.c_str()+p+1);
      t.par.push_back(w.substr(0,p));
      t.valore.push_back(w[p]=='=');
      vector<TipoS> v;
      if (w[p]==':') for (int j=0;j<n;j++) { TipoS x; if (ok && i+j<pila.size()) x=completoD(pila[i+j]); v.push_back(x); }
      t.vincoli.push_back(v);
      i+=n;
    }
    templateModulo[nome]=t;
    if (fine>k) k=fine;
  }
}

// GENERIC_CLASS "vector T:0 dim=1" all'indice g: i tipi dei parametri valore. I vincoli e i tipi
// sono i pcode fra il LINE della dichiarazione e g, nell'ordine dei parametri (k oggetti ciascuno)
static void leggiParametriValore(int g){
  const string& op=prg[g].op;
  if (op.find('=')==string::npos) return;
  int s=g-1;
  while (s>=0 && prg[s].code!=P_LINE) s--;
  vector<TipoD> pila;
  if (!valutaTipi(s+1,g,pila,nullptr) || (int)pila.size()!=vincoliGenerico(op)) return;
  istringstream is(op);
  string classe,w;
  is >> classe;
  size_t i=0;
  while (is >> w) {
    size_t p=w.find_first_of(":=");
    if (p==string::npos) return;
    int k=atoi(w.c_str()+p+1);
    if (w[p]=='=' && k==1) {
      TipoD d=pila[i];
      bool noto=d.t==T_INT || d.t==T_INTN || d.t==T_BOOL || d.t==T_BOOLN ||
                ((d.t==T_OTHER || d.t==T_OTHERN) && !d.cls.empty() && d.cls[0]=='#' && !d.s);
      // istanzia controlla il valore con le regole di is: mai nil
      if (noto) { d.t=nonNil(d.t); parametriValore[classe+" "+w.substr(0,p)]=d; }
    }
    i+=k;
  }
}

// valuta una sequenza di pcode di tipo [a,b): la pila dei tipi che restano. parTipo: i parametri
// di tipo di una func generica (LOAD T e' il parametro, sostituito quando una chiamata e' risolta)
// change stati-verify: n e' uno stato con nome della classe cls (tabella certa): la classe che lo
// dichiara e il suo k
static bool membroStato(const string& cls,const string& n,string& origine,int& k);

// change canali: channel e' il nome predefinito, se il modulo non dichiara niente con quel nome, nemmeno un membro
static bool canalePredefinito(){
  for (const Ins& x:prg) switch (x.code) {
    case P_LOAD: case P_LOADX: case P_STOREX: case P_STR_CONST: break;
    case P_PARM: case P_PARM_DEFAULT: case P_PARM_VA: case P_PARM_VD: case P_PARM_REF: case P_PARM_REF_DEFAULT:     // si vede solo nel corpo
    case P_LOAD_LOCAL: case P_STORE_LOCAL: break;
    default: if (primaParola(x.op)=="channel") return false;
  }
  return true;
}
static Modulo* simboloDi(const string& n);
static Modulo* moduloScritto(Modulo* m,const string& scritto);
// change with-verify: una base di un tipo with che verify modella: int, bool, any, un genere di base o
// un contenitore, una classe del modulo (non un'unione, non un altro with)
static bool baseWith(const TipoS& b){
  if (b.with>=0 || eUnione(b)) return false;
  switch (b.t) {
    case T_INT: case T_INTN: case T_BOOL: case T_BOOLN: case T_ANY: return true;
    case T_OTHER: case T_OTHERN: return !b.cls.empty();
    case T_CLS: case T_CLSN: return classiModulo.count(b.cls) && b.cls.find('$')==string::npos;
    default: return false;
  }
}
static bool valutaTipi(int a,int b,vector<TipoD>& pila,const vector<string>* parTipo){
  for (int k=a;k<b;k++) {
    const Ins& x=prg[k];
    switch (x.code) {
      case P_LINE: break;
      case P_INT_TYPE: pila.push_back(tipoD(T_INT)); break;
      case P_BOOL_TYPE: pila.push_back(tipoD(T_BOOL)); break;
      case P_ANY_TYPE: pila.push_back(tipoD(T_ANY)); break;
      case P_STR_TYPE: case P_FLOAT_TYPE: case P_DATE_TYPE: case P_DATETIME_TYPE: case P_TIME_TYPE:
        pila.push_back(tipoD(T_OTHER)); pila.back().cls=genereTipo(x.code); break;
      case P_NOT_TYPE:
        if (pila.empty()) return false;
        if (pila.back().istArgs) pila.back().istNonNil=true;
        pila.back().t=nonNil(pila.back().t);
        if (pila.back().par>=0 || pila.back().t==T_UNK) pila.back().parNonNil=true;     // anche un tipo non modellato: Iterable[str]!
        if (pila.back().s) { auto c=make_shared<TipoS>(*pila.back().s); c->t=nonNil(c->t); pila.back().s=c; }
        break;
      case P_THREAD_TYPE: if (x.n==0) {              // change thread-a-turno
        auto c=make_shared<TipoS>();
        c->t=T_OTHER; c->cls="#thread";
        pila.push_back(tipoD(T_OTHER)); pila.back().cls=c->cls; pila.back().s=c;
        break;
      }
      // fallthrough
      case P_ARRAY_TYPE: case P_DICT_TYPE: case P_GENERATOR_TYPE: {
        if (pila.empty()) return false;
        auto c=make_shared<TipoS>();
        c->t=T_OTHER; c->cls=genereTipo(x.code);
        // un generatore tiene il with degli elementi: yield lo controlla
        c->args.push_back(x.code==P_GENERATOR_TYPE || x.code==P_THREAD_TYPE?completoD(pila.back()):senzaWith(completoD(pila.back())));
        pila.back()=tipoD(T_OTHER); pila.back().cls=c->cls; pila.back().s=c;
        break;
      }
      case P_PARMNAME: if (pila.empty()) return false; break;
      case P_TUPLE_TYPE: case P_OR_TYPE: case P_FUNC_TYPE: case P_PROC_TYPE: {
        int pop,push;
        effetto(x,pop,push);
        if ((int)pila.size()<pop) return false;
        PTipo tupla;
        if (x.code==P_TUPLE_TYPE) {
          auto c=make_shared<TipoS>();
          c->t=T_OTHER; c->cls="#tuple";
          for (size_t j=pila.size()-pop;j<pila.size();j++) c->args.push_back(senzaWith(completoD(pila[j])));
          tupla=c;
        }
        PTipo u;
        Ty tu=T_UNK;
        if (x.code==P_OR_TYPE) {
          vector<TipoS> alt;
          for (size_t j=pila.size()-pop;j<pila.size();j++) alt.push_back(senzaWith(completoD(pila[j])));
          u=unione(alt,tu);
        }
        pila.resize(pila.size()-pop);
        pila.push_back(tipoD(x.code==P_OR_TYPE?tu:T_OTHER));
        pila.back().cls=genereTipo(x.code);
        pila.back().s=x.code==P_OR_TYPE?u:tupla;
        break;
      }
      case P_WITH_TYPE: {
        if (pila.empty()) return false;
        // change with-verify: la base, con il predicato (with); una base che verify non modella, o
        // un parametro di tipo, resta sconosciuta
        TipoS b=completoD(pila.back());
        if (pila.back().par>=0 || !baseWith(b)) pila.back()=tipoD(T_UNK);
        else {
          b.with=k;
          TipoD d=tipoD(b.t); d.cls=b.cls; d.s=make_shared<TipoS>(b);
          pila.back()=d;
        }
        k=fineDi[k];
        break;
      }
      case P_LOAD: case P_LOAD_LOCAL: case P_LOAD_MODULE: {
        TipoD d;
        string n=primaParola(x.op);                   // LOAD_LOCAL/LOAD_MODULE: "<nome> <pos>"
        if (parTipo) {
          auto p=find(parTipo->begin(),parTipo->end(),n);
          if (p!=parTipo->end()) d.par=(int)(p-parTipo->begin());
        }
        if (d.par<0 && classiModulo.count(n)) { d.t=T_CLS; d.cls=n; }
        if (d.par<0 && astratteModulo.count(n) && !classiModulo.count(n)) { d.t=T_CLS; d.cls="@"+n; }
        if (d.par<0 && classiGeneriche.count(n)) d.modello=n;
        if (d.par<0 && enumModulo.count(n) && !classiModulo.count(n)) { d.t=T_OTHER; d.cls="#e:"+n; }
        if (d.par<0 && aliasModulo.count(n) && !classiModulo.count(n) && !risolviAlias(n,d)) d=TipoD();
        // change moduli-verify: q in q.C, il simbolo di un import di un modulo letto
        if (d.par<0 && d.t==T_UNK && d.cls.empty() && !classiModulo.count(n) && !aliasModulo.count(n) &&
            !enumModulo.count(n) && !tipiModulo.count(n)) { d.simbolo=simboloDi(n); if ((n=="file" || n=="socket" || n=="ipc" || n=="zip") && nativiImportati.count(n)) d.modFile=n; }
        // change attributi-importati: un tipo preso con from
        if (d.par<0 && d.t==T_UNK && d.cls.empty() && !d.simbolo && M && !M->variabili.count(n)) {
          auto p=M->presi.find(n);
          if (p!=M->presi.end() && p->second.first && p->second.first->esito==0 && !tipoDiAltroModulo(p->second.first,p->second.second,d)) d=TipoD();
        }
        // change enum-di-classe-verify: nel corpo di una classe un suo enum nasconde i nomi del modulo
        if (d.par<0 && x.code==P_LOAD)
          if (const EnumClasse* e=enumQui(k,n)) { d=tipoD(e->genere.empty()?T_UNK:T_OTHER); d.cls=e->genere; }
        if (d.par<0 && x.code==P_LOAD && n=="channel") d.canale=canalePredefinito();
        pila.push_back(d);
        break;
      }
      // gli argomenti valore di un'istanziazione (vector[int,10])
      case P_INT_CONST: {
        errno=0;
        char* fine=nullptr;
        long long v=strtoll(x.op.c_str(),&fine,10);
        TipoD d;
        if (errno==0 && *fine=='\0') d.valore=make_shared<Val>(vInt(intLit(v)));
        else d.valore=make_shared<Val>(vOpaco());
        pila.push_back(d);
        break;
      }
      case P_TRUE: case P_FALSE: { TipoD d; d.valore=make_shared<Val>(vBool(x.code==P_TRUE?"true":"false")); pila.push_back(d); break; }
      case P_STR_CONST: case P_DATE_CONST: case P_DATETIME_CONST: case P_TIME_CONST:
        { TipoD d; d.valore=make_shared<Val>(vOpaco()); pila.push_back(d); break; }
      case P_LOAD_PARTIPO: pila.push_back(tipoD(T_UNK)); break;      // T di una classe o U di un metodo generico
      case P_LOADX: {
        if (pila.empty()) return false;
        // change stati-verify: C.Nome, uno stato con nome di una classe del modulo
        string o; int sk=0;
        TipoD& d=pila.back();
        if (d.simbolo) {
          Modulo* q=d.simbolo, *f=nullptr;
          int c=nomeDiCartella(q,x.op,f);
          if (c || q->esito!=0 || !tipoDiAltroModulo(q,x.op,d)) d=tipoD(T_UNK);
          d.simbolo=c>0 && f->esito==0?f:nullptr;
        }
        else if (d.t==T_CLS && d.par<0 && d.cls.find('$')==string::npos && membroStato(d.cls,x.op,o,sk)) d.cls=o+"$"+to_string(sk);
        // change enum-di-classe-verify: C.e; dentro il corpo di C solo un enum gia' dichiarato li' (gli
        // ereditati arrivano a ENDCLASS)
        else if (d.t==T_CLS && d.par<0 && !(d.s && d.s->with>=0) && !enumDiClasse(d.cls,x.op).empty()) {
          string g=enumDiClasse(d.cls,x.op);
          if (nelCorpoDi(d.cls,k) && !enumQui(k,x.op)) g.clear();
          d=tipoD(g.empty()?T_UNK:T_OTHER); d.cls=g;
        }
        else if (string g=genereFile(d.modFile,x.op);!g.empty()) { d=tipoD(T_OTHER); d.cls=g; }
        else if (d.t==T_OTHER && eFile(d.cls) && d.cls.find('$')==string::npos && statoFile(x.op,eSocket(d.cls))>=0) d.cls+="$"+to_string(statoFile(x.op,eSocket(d.cls)));
        else d=tipoD(T_UNK);
        break;
      }
      case P_GENERIC_INST: case P_MULTISLICE: {               // mia[int]: un tipo sconosciuto...
        int pop,push;
        effetto(x,pop,push);
        if ((int)pila.size()<pop) return false;
        if (pop==2 && pila[pila.size()-2].canale) {            // channel[T] (change canali)
          auto c=make_shared<TipoS>();
          c->t=T_OTHER; c->cls="#channel"; c->args.push_back(completoD(pila.back()));
          pila.pop_back();
          pila.back()=tipoD(T_OTHER); pila.back().cls=c->cls; pila.back().s=c;
          break;
        }
        TipoD r=tipoD(T_UNK);
        r.oggetti=true;
        // ...salvo un'istanziazione di una classe generica del modulo: i suoi argomenti come valori
        // (tipi o letterali; un parametro di tipo, un'istanziazione annidata: ignoti)
        const TipoD& tm=pila[pila.size()-pop];
        auto cg=classiGeneriche.find(tm.modello);
        if (!tm.modello.empty() && cg!=classiGeneriche.end() && (int)cg->second.size()==pop-1) {
          auto a=make_shared<vector<Val>>();
          for (size_t j=pila.size()-pop+1;j<pila.size();j++) {
            const TipoD& d=pila[j];
            Val v;
            if (d.valore) v=*d.valore;
            else if (d.par>=0 || d.istArgs || !d.modello.empty() || d.t==T_UNK) { v=vOpaco(); v.approx=true; }
            else if (d.t==T_CLS || d.t==T_CLSN) { if (d.t==T_CLS) v.classe=d.cls; else { v=vTipo(d.t); v.di=d.cls; } }
            else if (d.s && d.s->with>=0) { v=vOpaco(); v.approx=true; }    // change with-verify
            else { v=vTipo(d.t); v.di=d.cls; v.tipoS=d.s; }
            a->push_back(v);
          }
          r.istTempl=tm.modello; r.istArgs=a;
        }
        pila.resize(pila.size()-pop);
        pila.push_back(r);
        break;
      }
      default: return false;
    }
  }
  return true;
}

// change thread-a-turno: le variabili di un OWN "<Lfine> <1|0> a b"
static vector<string> nomiOwn(const Ins& x){
  istringstream is(x.op); string w; vector<string> v;
  is >> w >> w;
  while (is >> w) v.push_back(w);
  return v;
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
      case P_MULTISLICE: case P_MULTISTORESLICE: case P_YIELD: case P_STATE: case P_CASE_STATE: case P_START: case P_ENDOWN:
        mod=true; break;
      case P_OWN: for (const string& v:nomiOwn(x)) { w.insert(v); w.insert("m:"+v); } break;     // change thread-a-turno
      case P_PRINT: case P_PRINT_CONT: case P_DICT: case P_RAISE: case P_ASSERT: case P_PRE: case P_POST: case P_ASSUME:
      case P_INVARIANT: case P_COMPR_APPEND:
        if (stampaEsegue()) mod=true;                      // change metodo-print: un Print di classe
        break;
    }
  }
}

// ---------------------------------------------------------------------------------------------
// lo stato e l'esecuzione simbolica (D3)

// t: il tipo dichiarato (controlla le scritture); tv: i valori che lo slot puo' avere. Differiscono
// per var int! x senza valore: VAR non controlla, quindi lo slot resta nil finche' non si scrive
// ts: il tipo completo di uno slot container (gli elementi), nullptr altrimenti
// modello: lo slot e' dichiarato con un'istanziazione di una classe generica del modulo
// (vector[int,10], il template in istTempl e gli argomenti in istArgs): il controllo non esegue
// codice e non adatta il valore, che resta com'e'
struct Var { Val v; Ty t=T_UNK; Ty tv=T_UNK; string cls; PTipo ts; bool cost=false, rif=false, modello=false;
             string istTempl; PElementi istArgs; bool istNonNil=false; };

// il tipo dichiarato da un valore sulla pila: un tipo, o una classe del modulo usata come tipo
// (var aaa x: LOAD_LOCAL aaa); cls la classe per T_CLS/T_CLSN
static Ty tipoDa(const Val& t,string& cls){
  cls.clear();
  if (t.tipo) { if (t.ty==T_CLS || t.ty==T_CLSN || t.ty==T_OTHER || t.ty==T_OTHERN) cls=t.di; return t.ty; }
  if (!t.classe.empty()) { cls=t.classe; return T_CLS; }
  // change astratte-verify: un'astratta del modulo usata come tipo (var f k: LOAD_MODULE f), come in
  // valutaTipi: il tipo nominale @f
  if (!t.func.empty() && !t.modF && astratteModulo.count(t.func) && !classiModulo.count(t.func)) { cls="@"+t.func; return T_CLS; }
  return T_UNK;
}

// il tipo completo di un tipo sulla pila
static TipoS tipoCompleto(const Val& t){
  if (t.tipoS) return *t.tipoS;
  TipoS r; r.t=tipoDa(t,r.cls); return r;
}

// S <= T certamente (le regole di sottotipo di --typecheck tra tipi dichiarati); false se non lo
// si sa: per un container marcato basta (e' giudicato dal suo tipo), altrimenti resta sconosciuto
static bool sottotipoCerto(const TipoS& S,const TipoS& T){
  // change with-verify: due tipi with sono uguali solo se sono lo stesso (l'interprete li confronta
  // per identita'); un with sotto la sua base o sopra un altro tipo: non si sa
  if (S.with>=0 || T.with>=0) {
    if (S.with!=T.with) return T.t==T_ANY && T.with<0;
    TipoS a=S, b=T; a.with=-1; b.with=-1;
    return sottotipoCerto(a,b);
  }
  if (T.t==T_ANY) return true;
  // le unioni (sottotipo dell'interprete): ogni alternativa di S, sotto un'alternativa di T; il !
  // di T vuole che S escluda nil
  if (eUnione(S)) {
    if (T.t==T_OTHERN && S.t!=T_OTHERN) {
      for (const TipoS& a:S.args) if (a.t==T_ANY || conNil(a.t)==a.t) return false;
    }
    TipoS T2=T;
    if (eUnione(T)) T2.t=T_OTHER;
    for (const TipoS& a:S.args) if (!sottotipoCerto(a,T2)) return false;
    return true;
  }
  if (eUnione(T)) {
    for (const TipoS& a:T.args) {
      TipoS a2=a;
      if (T.t==T_OTHERN) a2.t=nonNil(a2.t);
      if (sottotipoCerto(S,a2)) return true;
    }
    return false;
  }
  if (S.t==T_UNK || T.t==T_UNK || S.t==T_ANY) return false;
  bool sN=S.t==T_INTN || S.t==T_BOOLN || S.t==T_OTHERN || S.t==T_CLSN;
  bool tN=T.t==T_INTN || T.t==T_BOOLN || T.t==T_OTHERN || T.t==T_CLSN;
  if (tN && !sN) return false;
  Ty sb=conNil(S.t), tb=conNil(T.t);
  if (sb!=tb) return false;
  if (sb==T_INT || sb==T_BOOL) return true;
  if (sb==T_CLS) return derivaDa(S.cls,T.cls)==1;
  if (eFile(S.cls) && eFile(T.cls)) return sottoFile(S.cls,T.cls);
  if (S.cls.empty() || S.cls!=T.cls) return false;
  if (!genereContenitore(S.cls)) return true;
  if (S.cls=="#thread" && T.args.empty()) return true;
  if (S.args.empty() || S.args.size()!=T.args.size()) return false;
  for (size_t k=0;k<S.args.size();k++) if (!sottotipoCerto(S.args[k],T.args[k])) return false;
  return true;
}

// change vincoli-verify: un tipo come testo, per VERIFY_UNITA ("" se non si sa scrivere)
static string stampaTipoV(const TipoS& T){
  switch (T.t) {
    case T_INT: return "int"; case T_INTN: return "int!"; case T_BOOL: return "bool"; case T_BOOLN: return "bool!";
    case T_ANY: return "any";
    case T_CLS: case T_CLSN: return T.cls+(T.t==T_CLSN?"!":"");
    case T_OTHER: case T_OTHERN: {
      string n=T.cls.empty()?"?":T.cls[0]=='#'?T.cls.substr(1):T.cls;
      if (!T.args.empty()) { n+="["; for (size_t k=0;k<T.args.size();k++) n+=(k?(eUnione(T)?"|":","):"")+stampaTipoV(T.args[k]); n+="]"; }
      return n+(T.t==T_OTHERN?"!":"");
    }
    default: return "";
  }
}

// change vincoli-verify: S <= T con le regole dell'interprete (sottotipo): 1 certamente, 0
// certamente no (tipi che verify modella per intero), -1 non si sa
static int sottotipo3(const TipoS& S,const TipoS& T){
  if (sottotipoCerto(S,T)) return 1;
  if (S.with>=0 || T.with>=0) return -1;          // change with-verify
  if (S.t==T_UNK || T.t==T_UNK) return -1;
  if (eUnione(S)) {
    if (S.t==T_OTHERN) return -1;
    int r=1;
    for (const TipoS& a:S.args) { int x=sottotipo3(a,T); if (x==0) return 0; if (x<0) r=-1; }
    return r;
  }
  if (eUnione(T)) {
    int r=0;
    for (const TipoS& a:T.args) {
      TipoS a2=a;
      if (T.t==T_OTHERN) a2.t=nonNil(a2.t);
      int x=sottotipo3(S,a2);
      if (x==1) return 1;
      if (x<0) r=-1;
    }
    return r;
  }
  if (S.t==T_ANY) return 0;                     // any sta solo in any
  auto firma=[](const TipoS& x){ return ((x.t==T_OTHER || x.t==T_OTHERN) && x.cls.empty()) ||
                                        ((x.t==T_CLS || x.t==T_CLSN) && (x.cls.empty() || x.cls[0]=='@')); };
  if (firma(S) || firma(T)) return -1;
  bool sN=S.t==T_INTN || S.t==T_BOOLN || S.t==T_OTHERN || S.t==T_CLSN;
  bool tN=T.t==T_INTN || T.t==T_BOOLN || T.t==T_OTHERN || T.t==T_CLSN;
  Ty sb=conNil(S.t), tb=conNil(T.t);
  if (sb!=tb) return 0;
  int r=1;
  if (sb==T_CLS) { int d=derivaDa(S.cls,T.cls); if (d==0) return 0; if (d<0) r=-1; }
  else if (sb==T_OTHER) {
    if (S.cls!=T.cls && !(eFile(S.cls) && eFile(T.cls) && sottoFile(S.cls,T.cls))) return 0;
    if (S.cls=="#thread" && T.args.empty()) return tN && !sN?0:r;
    if (S.args.size()!=T.args.size()) return 0;
    for (size_t k=0;k<S.args.size();k++) { int x=sottotipo3(S.args[k],T.args[k]); if (x==0) return 0; if (x<0) r=-1; }
  }
  if (tN && !sN) return 0;                      // T! vuole che S escluda nil
  return r;
}

struct Stato {
  bool vivo=true;
  string pc="true";
  bool approx=false;
  int stato=0;              // la versione dello stato degli oggetti: cambia a ogni effetto (leggi-in-verify)
  int epoca=0;              // change contenitori-verify: cambia a ogni possibile congelamento
  set<string> congelatiId;  // change contenitori-verify: le identita' certamente congelate qui
  map<string,Var> vars;
  vector<Val> pila;
};

struct Cornice { Stato entrata; set<string> w; bool mod=false; };

enum Modo { M_UNITA, M_TESTA, M_CODA };

static int inizioEspressione(int fineEsclusa,int bisogno,int limite);

static set<string> catenaInCorso;   // change stati-verify: le condizioni with.<k> in valutazione

// change deduzione-tipi: (ANY_TYPE, variabile) -> i tipi dedotti; l'ANY_TYPE di un attributo, o -1
static map<pair<int,string>,set<string>> tipiDedotti;
static set<pair<int,string>> nonAdatti;             // riga e nome di una scrittura che non puo' riuscire
static map<int,set<string>> comprTipi;             // COMPR_APPEND -> i tipi degli elementi della comprensione
static int anyDiAttributo(const string& cls,const string& n);
struct Obbligo;
static string chiedi(const Obbligo& o,const string& obiettivo,string& modello,bool conLeggi=false,bool conAttributi=false,
                     bool conContenitori=false,bool conOsservatori=false);
static const set<string>& casaStabili(Modulo* m);   // change moduli-verify (dopo struct Tabelle)
// i corpi delle classi del modulo e le loro tabelle (vedi leggiClassi e tabellaClasse)
struct Osservazione { string proc, var, evento; };         // change eventi
struct MembroClasse {
  string nome;
  bool evento=false;            // change eventi
  bool metodo=false;            // func/proc o template di metodo; altrimenti attributo, enum, stato
  string origine;               // la classe che lo ha dichiarato (per un metodo: la sua identita')
  int genere=0;                 // 1 proc, 2 func (procType dell'interprete), 0 altro
  int nParm=0;
  bool va=false, rif0=false;    // un variadico, il primo parametro per riferimento (accessori)
  bool pura=false, protetto=false;
  bool generico=false;
  bool enumerazione=false;      // change enum-di-classe-verify
  bool locale=false, costante=false;  // change nomi-membri-verify: LOCAL, CONST o un nome dichiarato
  vector<bool> valore;          // per parametro di tipo: e' un parametro valore (n=1)
  string vincoli;               // il p-code dei vincoli e dei tipi valore (confronto esatto)
  bool soloTipi=true;           // nessun vincolo e nessun parametro valore
  string tipoRis, tipoParm0;    // il p-code del tipo del risultato / del primo parametro
  // change attributi-verify: un attributo (var/const): il p-code del suo tipo [tipoDa, tipoA), se ha un
  // valore iniziale (campi.init), se quel valore esegue codice, se e' protetto da uno stato (GUARD)
  int tipoDa=-1, tipoA=-1;
  bool iniziale=false, inizialeCodice=false, guardato=false;
  // change stati-verify: statoK il k dello stato (membro di genere stato, il nome dello stato) o dello
  // stato che protegge un metodo (STATE_PRE); guardiaK lo stato del GUARD di un attributo; iniziale
  // costante: il pcode del letterale del valore iniziale (-1 se non e' un letterale scalare)
  int statoK=0, guardiaK=0;
  int letterale=-1;
  // change redef-e-liskov: il modulo in cui e' scritto (gli indici sono nel suo p-code); di un metodo i parametri e il
  // tipo del risultato [risDa, risA)
  struct Parametro { string nome; char modo=0; bool def=false, bang=false; int da=-1, a=-1; };   // modo: 0, '@', '.', '*'
  Modulo* mod=nullptr;
  vector<Parametro> parametri;
  int risDa=-1, risA=-1;
};
struct Ristretto { string nome; int da, a; };    // redef

struct TabClasse {
  vector<MembroClasse> layout;  // propri in ordine di dichiarazione, poi gli ereditati
  map<string,string> bloccati;  // nome -> classe che lo blocca
  bool incerto=false;           // una base o un'interfaccia (anche indiretta) non e' del modulo
  // change moduli-verify: membri che vengono da una base di un modulo letto (nomi qualificati, p-code
  // di un altro modulo): l'obbligo class C si decide, ma per gli altri usi la tabella e' incerta
  bool altri=false;
  string errore;                // il primo errore, "" se nessuno
  bool fatta=false, inCorso=false;
  int riga=0;
  // change redef-e-liskov: i membri che le derivate non possono restringere -> la classe che li vincola; i confronti
  // fra tipi, fatti dopo (controllaTipiClasse), nell'ordine dell'interprete: genere 'f' la firma di un metodo, 'r' un
  // redef, 'd' lo stesso attributo da due basi, 'a' un attributo di un'interfaccia, 'x' un errore gia' deciso
  map<string,string> vincolati;
  // change liskov-sui-membri: di un membro vincolato, se e' stato promesso da solo (liskov sul membro) e il motivo
  struct Vincolo { bool membro=false; string motivo; };
  map<string,Vincolo> perche;
  // change contratti-ereditati (calcolaPromesse): per nome di metodo, i metodi (Classe.nome, con il modulo se e' un
  // altro) il cui contratto le derivate devono mantenere, e quelli che deve mantenere il metodo di questa classe
  map<string,vector<string>> promesse, ereditate;
  // change interfaccia-esposta: di un contratto (Classe.nome) che arriva da un'interfaccia, quello che nomina un membro
  // local dell'interfaccia e non si chiede a questa classe: tutto (la testa) o alcuni post (posizioni in postEred)
  struct Escluso { bool tutto=false; set<int> post; };
  map<string,Escluso> escluse;
  // change delega: gli attributi delegati, propri ed ereditati, con la loro classe ("" se non si sa), e i membri
  // inoltrati, come nell'interprete (classObj::inoltro)
  struct Inoltro { string nome; char genere='a'; string delegato; MembroClasse membro; string da; };
  vector<string> delegati;
  map<string,string> classeDel;
  vector<Inoltro> inoltri;
  const Inoltro* inoltro(const string& n) const { for (const Inoltro& x:inoltri) if (x.nome==n) return &x; return nullptr; }
  // anche 'g' e 's': get_x e set_x al posto dell'attributo inoltrato x. delegato: " of the delegate f" nel messaggio
  struct Confronto { char genere; MembroClasse mio, suo; string dove, chi, errore, delegato, solo; };
  vector<Confronto> confronti;
  vector<Osservazione> osserva;  // change eventi: ereditate, poi proprie (controllaOsservatori)
  size_t prima=0;               // con un errore: i confronti che l'interprete fa prima di trovarlo
};

struct ClasseLetta {
  int inizio=-1, fine=-1;
  vector<string> eredita, conforme;  // basi (INHERIT) e interfacce (IMPLEMENTS), nomi semplici
  vector<pair<int,int>> iterabili;   // change iterable: le interfacce Iterable[X], con il p-code di X
  bool basiNote=true;
  vector<MembroClasse> propri;
  vector<string> usati;              // CLASSUSE
  // change attributi-verify: invarianti propri (CLASS_INVARIANT), valori iniziali propri che eseguono codice
  bool invarianti=false, inizializzatoriCodice=false;
  // change stati-verify: gli stati propri (CLASS_WITH "<k> <genitore> <riga> [Nome]"); Init; ogni
  // valore iniziale e' un letterale scalare (inizialiCostanti), nell'ordine (attributo, pcode)
  struct Stato { int genitore=0, riga=0; string nome; };
  map<int,Stato> stati;
  bool haInit=false, inizialiCostanti=true;
  vector<pair<string,int>> iniziali;
  // change invarianti-classe-verify: i k degli invarianti propri (CLASS_INVARIANT "<k> <riga> <n>")
  vector<int> invK;
  int liskov=-1;                     // change redef-e-liskov: LISKOV 1 o 0, -1 assente (un .pcd di prima)
  string motivo;                     // change liskov-sui-membri: il motivo di LISKOV; i membri di PROMISED con il loro
  map<string,string> promessi;
  vector<Ristretto> ristretti;       // REDEF
  vector<string> delegati;           // DELEGATE (change delega)
  vector<Osservazione> osserva;      // OBSERVER (change eventi)
};

static map<string,ClasseLetta> classiLette;

static TabClasse& tabellaClasse(const string& nome);
// change iterable: in j comincia Iterable[X] predefinita: la posizione del suo GENERIC_INST, o -1. Se il programma dichiara
// un Iterable suo lo si sa solo dopo (iterableDelProgramma)
static const int TIPO_BOOL=-2;       // al posto di una posizione: il tipo bool, che non e' scritto nel p-code
static bool tipoScritto(Modulo* mod,int da,int a,TipoS& t);
static string tipoStampato(const TipoS& t);
static int iterabileScritto(int j,int fine){
  if (prg[j].code!=P_LOAD || prg[j].op!="Iterable") return -1;
  int h=1;
  for (int k=j+1;k<fine && prg[k].code!=P_LINE;k++) {
    int po,pu;
    if (!effetto(prg[k],po,pu)) return -1;
    if (h-po<1) return prg[k].code==P_GENERIC_INST && prg[k].n==1 && h==2?k:-1;
    h+=pu-po;
  }
  return -1;
}
static bool iterableDelProgramma(){ return nomiModulo.count("Iterable")!=0; }
// change interfaccia-esposta: quello che nel contratto di g nomina un membro local della classe di t (nominaLocale
// nell'interprete)
static TabClasse::Escluso nominaLocali(const Unita& g,const TabClasse& t);
static void qualificaS(TipoS& t,Modulo* da,Modulo* a);
// change eventi: chi osserva un evento con questo nome, nei moduli letti. unita: la proc ("" se verify non la conosce);
// cls la classe che osserva ("" per una proc del modulo); T la classe della variabile, come la vede mod ("" non si
// sa), o modT il modulo osservato
struct Osservatore { Modulo* mod; string unita, cls, var, evento, T; Modulo* modT=nullptr; };
static const vector<Osservatore>& osservatori();
static const MembroClasse* membroDi(const TabClasse& t,const string& n);
static set<string> attributiNoti(const Unita& ev);
static vector<string> attributiDi(const string& cls);
static int mantiene(const Osservatore& o,const Unita& ev,string& motivo);
static bool riguarda(const Osservatore& o,const Unita& ev);
static string testoPre(const Unita& ev);
static int controllaOsservatore(const MembroClasse& p,const string& var,const TipoS& T,const string& evento,string& msg);
static int controllaFirmaOsservatore(const MembroClasse& p,const MembroClasse& ev,string& msg);
static MembroClasse membroUnita(const Unita& g);
// change uso-prima-assegnazione: se k e' un salto (o apre un try, il cui corpo puo' interrompersi) sposta in avanti
// il punto da cui un'istruzione si esegue di certo
static bool arrivaSalto(int k,int& salto);
// gli attributi di cls senza valore iniziale il cui tipo esclude nil (non dentro un with); false se non si sanno
static bool attributiSenza(const string& cls,vector<MembroClasse>& out);
// con prima>=0 solo cio' che Init fa di certo prima di quel pcode (le chiamate a inherited non contano)
static bool certoAssegnato(const string& cls,const string& n,int prof=0,int prima=-1);
static string classeDiInit(const string& cls);
static string dove(const Punto& p,const string& unita);
struct Esec {
  shared_ptr<Ctx> ctx;
  bool funzione;            // unita' di una func/proc: le variabili di modulo sono "m:<nome>"
  Unita* u;                 // l'unita' (nullptr per il modulo)
  Modo modo=M_UNITA;
  int profondita=0;
  // l'istanza di una legge (change leggi-in-verify): nessun obbligo registrato, un errore certo
  // chiude il cammino (la legge vale solo dove si valuta senza errori)
  bool modoLegge=false;
  int rigaChiamata=0; long seqChiamata=0; string nomeChiamata;
  Stato st;
  map<int,vector<Stato>> pend;
  set<int> teste;
  map<int,int> fineCiclo;
  vector<Cornice> cornici;
  map<size_t,vector<string>> foreachNomi;   // profondita' dell'iteratore -> variabili
  // change cicli-verify: il genere della collezione dell'iteratore a quella profondita' (a array,
  // d dict, t tupla, e enum, z parallelo, ? ignoto), per l'obbligo sulla chiave
  map<size_t,char> foreachGenere;
  map<size_t,vector<Val>> foreachZip;    // change modulo-zip: gli archivi del for each, da rileggere a ogni giro
  // change generatori: a quella profondita' 0 la collezione non e' un generatore, 1 e' uno i cui effetti
  // sono gia' registrati, 2 puo' essere un generatore qualunque; e se e' uno appena creato che non finisce
  map<size_t,int> foreachGen;
  map<size_t,bool> foreachInf;
  // change deduzione-tipi: l'ANY_TYPE di una variabile dichiarata senza valore (la testa di un ciclo) e i
  // tipi di elemento e chiave della collezione dell'iteratore a quella profondita'
  map<string,int> testaTipo;
  map<size_t,pair<string,string>> foreachTipi;
  int riga=0;
  long seq=0;
  // l'ultimo obbligo era un errore certo: l'ipotesi "nessun errore" e' false su tutto il cammino
  bool erroreCerto=false;
  vector<pair<string,Val>> ingressi;
  map<string,Val> valoriParametri;   // LOAD_PARTIPO di un parametro valore: una costante dell'unita'
  // change chiamate-metodi-verify: nella testa e nella coda di un metodo chiamato su un ricevente
  // esatto, this e' il ricevente
  bool haThis=false;
  // change interfaccia-esposta: this puo' essere di una classe che implementa la sua (<I>) senza derivarne: non ha i membri
  // local, ne' per forza Init, Done, Clone e Print. Nel corpo di un metodo no: lo esegue chi lo eredita
  bool thisConforme=false;
  bool forseConforme(const Val& r) const { return !r.esatta && (thisConforme || !haThis || r.id.empty() || r.id!=thisLegato.id); }
  Val thisLegato;
  // change stati-verify: il nome di this negli ingressi ("this"; nella valutazione di una condizione
  // di stato il nome del ricevente nell'unita' che la valuta, "" se non e' un ingresso)
  string nomeThis="this";

  Esec(shared_ptr<Ctx> c,bool f,Unita* un):ctx(c),funzione(f),u(un){}
  // change moduli-verify: il modulo del codice che questo Esec esegue (quello corrente alla
  // costruzione); una chiamata a un altro modulo cambia M per la testa e la coda del chiamato
  Modulo* casa=M;

  // invarianti di ciclo (change invarianti): il compilatore li mette subito dopo la LABEL della testa,
  // ognuno "LINE <sua riga> <condizione> [<messaggio>] INVARIANT n LINE <riga del ciclo>". Gli
  // intervalli [inizio, INVARIANT] di quelli riconosciuti (una condizione con un ciclo dentro, un
  // quantificatore, ferma la ricerca: quello e i seguenti si eseguono come assert)
  int modoInv=0;            // 0 obbligo e ipotesi, 1 solo obbligo, 2 solo ipotesi
  vector<pair<int,int>> invarianti(int label){
    vector<pair<int,int>> r;
    int p=label+1;
    while (p<(int)prg.size()) {
      int m=p;
      while (m<(int)prg.size() && prg[m].code!=P_INVARIANT && prg[m].code!=P_LABEL && !eSalto(prg[m].code)) m++;
      if (m>=(int)prg.size() || prg[m].code!=P_INVARIANT) {
        // una condizione con and/or ha LABEL e salti in avanti: si cerca l'INVARIANT dopo
        int q=m;
        while (q<(int)prg.size() && prg[q].code!=P_INVARIANT) {
          if (eSalto(prg[q].code)) {
            auto t=posLabel.find((int)prg[q].n);
            if (t==posLabel.end() || t->second<q) return r;          // un salto all'indietro: un ciclo
          }
          if (prg[q].code==P_LINE && q>p+1) return r;               // un'altra istruzione
          q++;
        }
        if (q>=(int)prg.size()) return r;
        m=q;
      }
      int s=inizioEspressione(m,(int)prg[m].n,p);
      if (s<0) return r;
      for (int j=p;j<s;j++) if (prg[j].code!=P_LINE) return r;
      r.push_back({p,m});
      if (m+1>=(int)prg.size() || prg[m+1].code!=P_LINE) return r;
      p=m+2;
      if (p>=(int)prg.size() || prg[p].code!=P_LINE) return r;    // nessun altro invariante
    }
    return r;
  }
  // esegue gli invarianti della testa del ciclo alla LABEL label (modo 1 obbligo, 2 ipotesi);
  // false se non ce ne sono
  bool eseguiInvarianti(int label,int modo){
    auto r=invarianti(label);
    if (r.empty()) return false;
    int rigaPrima=riga; long seqPrima=seq; int modoPrima=modoInv;
    modoInv=modo;
    for (auto& [s,m]:r) { if (!st.vivo) break; esegui(s,m+1); }
    modoInv=modoPrima; riga=rigaPrima; seq=seqPrima;
    return true;
  }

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
  // ---- change contenitori-verify: congelamento e marchio

  void eventoCongelo(){ st.epoca=++C().epoche; }
  void nuovoOggetto(Val& v){ v.congelato=2; v.epocaNuovo=st.epoca; }
  // 1 certamente congelato, 2 certamente no, 0 non si sa
  int congelo(const Val& v){
    if (v.congelato==1 || (!v.id.empty() && st.congelatiId.count(v.id))) return 1;
    if (v.congelato==2 && v.epocaNuovo==st.epoca && !st.approx) return 2;
    return 0;
  }
  // un'ipotesi segnalata sui contenitori: un booleano vero solo nelle query con le ipotesi
  string ipotesiContenitore(){
    string h=C().nuovo("Bool","hc");
    C().ipotesiContenitori.push_back(h);
    return h;
  }
  // l'obbligo modifiable su una scrittura in r (D4): certo se r e' congelato, nessuno se e' costruito
  // qui, altrimenti un'ipotesi segnalata
  int gruppoCorr=0;           // change redef-e-liskov: il gruppo e il motivo dell'obbligo che si sta registrando
  string motivoCorr;
  bool conIpotesiC=false;     // l'obbligo che si sta registrando ha un'ipotesi sui contenitori
  void obbligoIpotesi(const string& nome,const string& ok,const string& cattivo,bool approx){
    conIpotesiC=true;
    obbligo(nome,ok,cattivo,false,approx);
    conIpotesiC=false;
  }
  void obbligoModificabile(const Val& r){
    int c=congelo(r);
    if (c==2) return;
    if (c==1) {
      // certo anche su un valore approssimato: ogni valore che puo' essere qui e' congelato
      bool prima=erroreCerto;
      obbligo("modifiable","false","true",true,false);
      erroreCerto|=prima;
      return;
    }
    obbligoIpotesi("modifiable",ipotesiContenitore(),"false",r.approx);
  }
  // l'obbligo type of element su una scrittura di v in un array o un dict r di marchio noto (D2):
  // esatto, confutabile; un limite superiore (il tipo dello slot da cui r e' letto), confutabile solo
  // se v non entra nemmeno li', altrimenti un'ipotesi segnalata
  void obbligoElemento(const Val& r,const Val& v){
    if (!r.dich || (r.dich->cls!="#array" && r.dich->cls!="#dict" && r.dich->cls!="#channel") || r.dich->args.size()!=1) return;
    const TipoS& T=r.dich->args[0];
    if (T.t==T_ANY) return;
    bool approx=v.approx;      // il marchio non dipende dal valore del contenitore
    string e=entra(T,v,approx);
    tipiInizio(tipoMsg(T),v);
    obbligoElemento1(r,e,approx);
    tipiFine();
  }
  void obbligoElemento1(const Val& r,string e,bool approx){
    if (r.marchioEsatto) {
      if (e=="true") return;
      e=C().def("Bool",e);
      bool prima=erroreCerto;
      obbligo("type of element",e,eNot(e),true,approx);
      erroreCerto|=prima;
      return;
    }
    if (e=="false") {
      bool prima=erroreCerto;
      obbligo("type of element","false","true",true,approx);
      erroreCerto|=prima;
      return;
    }
    e=C().def("Bool",e);
    obbligoIpotesi("type of element",eAnd(e,ipotesiContenitore()),eNot(e),approx);
  }

  // change contratti-ereditati: la testa di una ridefinizione rieseguita con il pre della base (il nome dell'obbligo dei
  // suoi pre); la testa di un metodo di un ricevente non esatto, i cui pre una derivata puo' allargare: mai confutati,
  // e non si suppongono; l'obbligo si confuta anche con valori approssimati (Obbligo::sempre)
  string prePromessa;
  bool preAllargabile=false, sempreCorr=false;
  // ---- change tipo-trovato-atteso
  string attesoCorr;
  shared_ptr<Trovato> trovatoCorr;
  // il nome di una classe o di un enum come si legge dal programma verificato: Erba, q.Erba
  static string nomeMsg(string n){
    if (size_t p=n.find(':');p!=string::npos) { string c=nomeMsg(n.substr(0,p)); return c.empty()?"":c+"."+n.substr(p+1); }
    if (!n.empty() && (n[0]=='@' || n[0]=='&')) {
      n=n.substr(1);
      return M==&principale || n.find('.')!=string::npos?n:M->nomeQ+"."+n;
    }
    return qualifica(M,&principale,n);
  }
  static string tipoMsg(const TipoS& T){
    if (T.with>=0) { TipoS B=T; B.with=-1; string b=tipoMsg(B); return b.empty()?"":b+" with(...)"; }
    string bang=T.t==T_OTHERN || T.t==T_CLSN?"!":"", n;
    switch (T.t) {
      case T_INT: return "int";
      case T_INTN: return "int!";
      case T_BOOL: return "bool";
      case T_BOOLN: return "bool!";
      case T_ANY: return "any";
      case T_CLS: case T_CLSN: {
        size_t d=T.cls.find('$');
        if (d==string::npos) { n=nomeMsg(T.cls); return n.empty()?"":n+bang; }
        string b=T.cls.substr(0,d);
        auto c=classiLette.find(b);
        if (c==classiLette.end()) return "";
        auto s=c->second.stati.find(atoi(T.cls.c_str()+d+1));
        return s==c->second.stati.end() || s->second.nome.empty()?"":nomeMsg(b)+"."+s->second.nome+bang;
      }
      case T_OTHER: case T_OTHERN: break;
      default: return "";
    }
    if (eUnione(T)) {
      for (const TipoS& a:T.args) { string x=tipoMsg(a); if (x.empty()) return ""; n+=(n.empty()?"":"|")+x; }
      return bang.empty()?n:"("+n+")!";
    }
    if (T.cls.compare(0,3,"#e:")==0) { n=nomeMsg(T.cls.substr(3)); return n.empty()?"":n+bang; }
    if (eFile(T.cls)) {
      int k=statoDiFile(T.cls);
      static const char* f[]={".Opened",".Closed",".Readable",".Writable"};
      static const char* s[]={".Closed",".Bound",".Listening",".Connected"};     // statoDi
      if (k>3) return "";
      return nomeFile(T.cls)+(k<0?"":eSocket(T.cls)?s[k]:f[k])+bang;
    }
    if (T.cls=="#server" || T.cls=="#proxy") return (T.cls=="#server"?"ipc.Server":"ipc.Proxy")+bang;
    if (genereContenitore(T.cls)) {
      if (T.args.empty()) return T.cls=="#thread"?"thread"+bang:"";
      for (const TipoS& a:T.args) { string x=tipoMsg(a); if (x.empty()) return ""; n+=(n.empty()?"":", ")+x; }
      return T.cls.substr(1)+"["+n+"]"+bang;
    }
    return T.cls.size()>1 && T.cls[0]=='#'?T.cls.substr(1)+bang:"";
  }
  // un'istanziazione di una classe generica: vector[int, 10]
  static string istanzaMsg(const string& templ,const PElementi& args){
    string n=nomeMsg(templ), a;
    if (n.empty() || !args) return "";
    for (const Val& x:*args) {
      string s;
      if (x.tipo || !x.classe.empty()) s=tipoMsg(tipoCompleto(x));
      else if (x.tag=="1" && !x.approx && interoLetterale(x.i)) s=x.i.compare(0,3,"(- ")==0?"-"+x.i.substr(3,x.i.size()-4):x.i;
      else if (x.tag=="2" && (x.b=="true" || x.b=="false")) s=x.b;
      if (s.empty()) return "";
      a+=(a.empty()?"":", ")+s;
    }
    return a.empty()?"":n+"["+a+"]";
  }
  Trovato trovatoDi(const Val& v,int prof=0){
    Trovato r;
    for (int k=0;k<4;k++) r.tag[k]=tagE(v,k);
    // un tipo, una classe, una func usati come valori: l'etichetta non conta
    string cosa;
    if (!v.classe.empty()) cosa="class "+nomeMsg(v.classe);
    else if (v.tipo || v.istTipo || !v.modello.empty()) cosa="a type";
    else if (v.simbolo || !v.nativo.empty()) cosa="a module";
    else if (!v.func.empty() && v.di.compare(0,1,"@")!=0) {
      auto j=unitaPerNome.find(v.func);
      cosa=string(v.modF?"func or proc ":j!=unitaPerNome.end() && !unita[j->second].func?"proc ":"func ")+
           (v.modF?v.modF->nomeQ+"."+v.func:nomeMsg("&"+v.func));
    }
    else if (!v.metodo.empty() || v.ric || v.bi>=0 || !v.generica.empty()) cosa="a func or proc";
    if (!cosa.empty()) { for (string& t:r.tag) t="false"; r.tag[3]="true"; r.nome=cosa; return r; }
    if (v.istArgs) r.nome=istanzaMsg(v.istTempl,v.istArgs);
    else if (genereContenitore(v.di)) {
      string g=v.di.substr(1);
      if (v.elementi && !v.elementi->empty() && v.elementi->size()<=50 && prof<4) {
        r.prima=g+"["; r.dopo="]"; r.tupla=v.di=="#tuple";
        for (const Val& e:*v.elementi) r.el.push_back(trovatoDi(e,prof+1));
      }
      else if (v.dich) { TipoS T=*v.dich; T.t=conNil(T.t); r.nome=tipoMsg(T); }
      if (r.nome.empty() && r.el.empty()) r.nome=v.di=="#array" || v.di=="#dict"?g+"[any]":g;
    }
    else if (!v.di.empty() && v.di!="|") { TipoS T; T.t=v.di[0]=='#'?T_OTHER:T_CLS; T.cls=v.di[0]=='#'?v.di:classeBase(v.di); r.nome=tipoMsg(T); }
    else if (v.sugg) { TipoS T=*v.sugg; T.t=conNil(T.t); r.nome=tipoMsg(T); }
    return r;
  }
  // i tipi dell'obbligo che segue; vanno tolti dopo (tipiFine)
  void tipiInizio(const string& atteso,const Val& v){
    attesoCorr=atteso;
    if (!atteso.empty()) trovatoCorr=make_shared<Trovato>(trovatoDi(v));
  }
  void tipiFine(){ attesoCorr.clear(); trovatoCorr.reset(); }
  void obbligo(const string& nome,const string& ok,const string& cattivo,bool negato,bool approx,bool registra=true){
    if (!st.vivo) return;
    // un controllo implicito sempre vero non si elenca; assert, pre e post scritti si', anche ovvi
    bool scritto=nome.compare(0,8,"post of ")==0 || nome.compare(0,15,"pre wider than ")==0 || nome=="assert" || nome=="post" || nome=="invariant" || nome.compare(0,7,"pre of ")==0 ||
                 nome.compare(0,7,"import ")==0 || nome.compare(0,11,"constraint ")==0 ||
                 (nome.compare(0,6,"state ")==0 && nome.compare(0,9,"state of ")!=0 && nome.compare(0,10,"state for ")!=0) || nome.compare(0,13,"switch state ")==0;
    if (ok=="true" && !scritto) return;
    // la valutazione degli invarianti dopo l'havoc (modoInv 2) non registra niente: ogni valutazione
    // vera di un invariante avviene in uno stato d'ingresso o di fine giro, gia' controllati
    if (noOverflowOpzione && nome=="overflow") registra=false;
    bool mostra=registra && modoInv!=2 && !modoLegge;
    if (!prePromessa.empty()) mostra=mostra && nome==prePromessa;
    else mostra=mostra && (modo==M_UNITA || (modo==M_TESTA && (nome.compare(0,7,"pre of ")==0 || nome.compare(0,9,"state of ")==0)));
    if (mostra) {
      Obbligo o;
      o.riga=modo==M_UNITA?riga:rigaChiamata;
      o.seq=modo==M_UNITA?seq:seqChiamata;
      o.sempre=sempreCorr && !st.approx;
      o.nome=nome; o.ok=ok; o.cattivo=cattivo; o.negato=negato;
      o.pc=st.pc; o.approx=approx || st.approx;
      o.ingressi=ingressi; o.ctx=ctx;
      o.ipotesiC=conIpotesiC;
      o.gruppo=gruppoCorr; o.motivo=motivoCorr;
      o.atteso=attesoCorr; o.trovato=trovatoCorr;
      obblighi.push_back(o);
    }
    // l'esecuzione prosegue solo se non c'e' stato un errore. Un errore certo (l'ipotesi e' false)
    // non chiude il cammino: la verifica prosegue come se l'errore fosse corretto, per trovare
    // anche quelli dopo; chi lo chiama da' all'operazione un risultato qualunque (erroreCerto)
    string ipotesi=negato?ok:eNot(cattivo);
    if (ipotesi=="false" && modoLegge) { st.vivo=false; return; }
    if (ipotesi=="false") { erroreCerto=true; return; }
    assumi(ipotesi);
  }

  // il ricevente di una chiamata o di un accesso non modellato (CALL non risolta, LOADX, STOREX,
  // SLICE, STORESLICE): nil, un int o un bool li fanno fallire a runtime, quindi chi assume che
  // l'operazione finisca normalmente assume che sia un oggetto (etichetta 3). Cosi' un
  // controesempio raggiunge davvero l'obbligo (h = nil prima di h() non lo raggiungerebbe).
  // Un tipo sulla pila (etichetta 0 nel modello) e' un ricevente valido; un errore certo non
  // chiude il cammino (come in obbligo())
  // change metodo-print: il testo di v puo' eseguire il Print di una classe (puro, ma puo' modificare
  // gli oggetti che raggiunge)
  void stampaEffetti(const Val& v){
    if (!stampaEsegue() || !v.opaco || v.tipo) return;
    if (!v.di.empty() && v.di[0]=='#' && !genereContenitore(v.di)) return;
    effetti();
  }
  // v.Print e' di certo il metodo comune: v non dichiara un suo Print
  bool printComune(const Val& v){
    if (v.simbolo) {
      Modulo* q=v.simbolo, *f=nullptr;
      if (int c=nomeDiCartella(q,"Print",f)) return c<0;
      return !(q->variabili.count("Print") || q->costanti.count("Print") || q->dichiarati.count("Print") || q->daFrom.count("Print"));
    }
    if (!stampaEsegue() || !v.nativo.empty() || !v.opaco || !v.func.empty() || !v.metodo.empty() || v.bi>=0) return true;
    if (!v.classe.empty()) return senzaPrint(v.classe);
    if (!v.di.empty() && v.di[0]=='#') return !(v.tipo && v.di.compare(0,3,"#e:")==0);
    return v.esatta && senzaPrint(v.di);
  }
  void riceventeOggetto(const Val& v){
    if (v.tipo || v.istTipo) return;
    string h=tagE(v,3);
    if (h=="false") return;
    assumi(h);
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

  // un valore qualunque di uno slot: del tipo t e, per una classe, la classe o una derivata (per un
  // container: marcato con il tipo dello slot o con un suo sottotipo)
  // un valore qualsiasi di uno slot dichiarato con un'istanziazione: nil (senza !) o un'istanza la
  // cui istanziazione di quel template e' quella dichiarata
  Val valoreDichiarato(const Var& x,bool approx){
    Val v=nuovoDi(C(),x.istNonNil?T_OTHERN:T_OTHER,approx);
    if (x.istArgs) { v.istTempl=x.istTempl; v.istArgs=x.istArgs; v.istDich=true; }
    return v;
  }

  // change uso-prima-assegnazione: un valore nuovo per uno slot riscritto da codice che non si segue. Di un tipo che
  // esclude nil, chi aveva un valore non torna nil: ogni scrittura e' controllata
  Val rifatto(const Var& x){
    if (!nilEscluso(x.t) || x.tv==x.t || x.modello) return nuovoVar(x,x.tv);
    string p=tagE(x.v,0);
    if (p=="false") return nuovoVar(x,x.t);
    Val v=nuovoVar(x,x.tv);
    if (p!="true") C().assioma(eOr(p,eNot(tagE(v,0))));
    return v;
  }
  // la lettura del nome n, che forse non ha ancora un valore: l'obbligo use of n, poi non e' nil
  void usoDi(Var& x,const string& n){
    if (!nilEscluso(x.t) || x.modello) return;
    string nil=tagE(x.v,0);
    if (nil=="false") return;
    bool prima=erroreCerto;
    obbligo("use of "+nomeVisibile(n),eNot(nil),nil,true,x.v.approx);
    erroreCerto=prima;
    if (nil=="true") { x.v=nuovoVar(x,x.t); x.v.approx=true; }
    else if (x.t==T_INTN) x.v.tag="1";
    else if (x.t==T_BOOLN) x.v.tag="2";
    else if (!(x.ts && eUnione(*x.ts))) x.v.tag="3";
  }
  void usoDelNome(const string& chiave,const string& n){
    auto it=st.vars.find(chiave);
    if (it==st.vars.end() || n.find("old.")==0) return;
    usoDi(it->second,n);
    if (!st.pila.empty()) { PTipo s=cima().sugg; cima()=it->second.v; cima().sugg=s; }
  }
  Val nuovoVar(const Var& x,Ty t){
    if (x.modello) return valoreDichiarato(x,true);
    Val v=nuovoDi(C(),t,true);
    if (!x.cls.empty()) { v.di=classeBase(x.cls); v.esatta=false; }
    if (x.ts && genereContenitore(x.ts->cls)) v.dich=x.ts;
    if (x.ts) limitaUnione(v,*x.ts);
    return v;
  }
  // change deduzione-tipi: un valore qualunque di uno slot di un tipo unione ha l'etichetta di una delle
  // alternative (prima int|str poteva valere false, e un controesempio era impossibile); se una sola
  // alternativa e' un oggetto se ne conosce il genere o la classe. nil resta possibile (var senza valore)
  void limitaUnione(Val& v,const TipoS& T){
    if (!eUnione(T) || !v.opaco || v.tag=="3") return;
    bool i=false, b=false;
    const TipoS* o=nullptr;
    int n=0;
    for (const TipoS& a:T.args) {
      if (a.t==T_INT || a.t==T_INTN) i=true;
      else if (a.t==T_BOOL || a.t==T_BOOLN) b=true;
      else if ((a.t==T_OTHER || a.t==T_OTHERN || a.t==T_CLS || a.t==T_CLSN) && a.with<0) { o=&a; n++; }
      else return;
    }
    if (!i) C().assioma(eNot(tagE(v,1)));
    if (!b) C().assioma(eNot(tagE(v,2)));
    if (n==0) C().assioma(eNot(tagE(v,3)));
    if (n!=1 || o->cls.empty() || o->cls[0]=='@' || !v.di.empty()) return;
    v.di=classeBase(o->cls); v.esatta=false;
    if (genereContenitore(o->cls)) v.dich=make_shared<const TipoS>(*o);
  }

  // un'istanza (etichetta 3) v e' della classe cls o di una derivata: "true"/"false" se lo si sa,
  // altrimenti un booleano sconosciuto (e approx)
  string istanzaDi(const Val& v,const string& cls,bool& approx){
    // change stati-verify: uno stato C.Nome: un'istanza di C nella catena dello stato (la catena si
    // valuta solo se e' un'istanza di C, come staIn)
    size_t d=cls.find('$');
    if (d!=string::npos) {
      string c=cls.substr(0,d);
      string base=istanzaDi(v,c,approx);
      if (base=="false") return "false";
      string ch=catena(c,atoi(cls.c_str()+d+1),v,approx,eAnd(tagE(v,3),base));
      return eAnd(base,ch);
    }
    if (!v.di.empty()) {
      int r=derivaDa(v.di,cls);
      if (r==1) return "true";
      if (r==0 && (v.esatta || v.di[0]=='#')) return "false";
    }
    // change redef-e-liskov: la stessa domanda sullo stesso oggetto ha la stessa risposta (la classe non cambia)
    string loc=cls;
    Modulo* q=M;
    if (cls.find('.')!=string::npos) q=moduloDiNome(cls,loc);
    if (ottimista || v.id.empty() || !q || cls.empty() || cls[0]=='@' || cls[0]=='#') return ignoto(approx);
    approx=true;
    return classeTermine(v,q,loc);
  }
  // l'oggetto v e' un'istanza della classe c del modulo m, o di una derivata: un termine fisso per l'oggetto, con le
  // implicazioni fra le classi chieste per lui
  static bool derivaNota(Modulo* ma,const string& a,Modulo* mb,const string& b){
    InModulo g(ma);
    return derivaDa(a,qualifica(mb,ma,b))==1;
  }
  string classeTermine(const Val& v,Modulo* m,const string& c){
    static map<string,int> numeri;
    string p=idTermine(v);
    auto termine=[&](Modulo* mm,const string& cc){
      string q=mm->nomeQ+"."+cc;
      auto it=numeri.emplace(q,(int)numeri.size()).first;
      string f="cls"+to_string(it->second);
      C().dichiara("(declare-fun "+f+" (Int) Bool)",f);
      return "("+f+" "+p+")";
    };
    string t=termine(m,c);
    auto& gia=C().classiDi[p];
    for (auto& [mm,cc]:gia) if (mm==m && cc==c) return t;
    for (auto& [mm,cc]:gia) {
      if (derivaNota(mm,cc,m,c)) C().assioma("(=> "+termine(mm,cc)+" "+t+")");
      if (derivaNota(m,c,mm,cc)) C().assioma("(=> "+t+" "+termine(mm,cc)+")");
    }
    gia.push_back({m,c});
    return t;
  }

  // ---- change redef-e-liskov: chiamate e scritture su un'istanza di cui non si sa la classe esatta

  // una classe nota che l'oggetto puo' avere, e il metodo m che usa ("Classe.metodo" del suo modulo)
  struct Versione { Modulo* mod; string cls, metodo; };
  static string versioneDi(const string& cls,const string& m){
    for (const MembroClasse& x:classiLette[cls].propri) if (x.nome==m) return x.metodo && !x.generico?cls+"."+m:"";
    return metodoDiClasse(cls,m);
  }
  // la classe loc del modulo q e le derivate note (di q e del modulo corrente); di piu' classi con lo stesso metodo
  // solo quelle senza una base fra queste
  static vector<Versione> versioniNote(Modulo* q,const string& loc,const string& m){
    vector<Versione> v;
    vector<Modulo*> mm={q};
    if (q!=M) mm.push_back(M);
    for (Modulo* x:mm) {
      InModulo g(x);
      string base=qualifica(q,x,loc);
      vector<string> nomi;
      for (auto& [n,c]:classiLette) nomi.push_back(n);
      for (const string& n:nomi) {
        if (derivaDa(n,base)!=1) continue;
        string w=versioneDi(n,m);
        if (!w.empty()) v.push_back({x,n,w});
      }
    }
    vector<Versione> r;
    for (const Versione& a:v) {
      bool sotto=false;
      for (const Versione& b:v) if ((a.mod!=b.mod || a.cls!=b.cls) && a.mod==b.mod && a.metodo==b.metodo && derivaNota(a.mod,a.cls,b.mod,b.cls)) sotto=true;
      if (!sotto) r.push_back(a);
    }
    return r;
  }
  // l'oggetto r usa la versione k: e' della sua classe, e non di una classe nota con un'altra versione (tranne le sue basi)
  string usaVersione(const Val& r,const vector<Versione>& vs,size_t k,Modulo* q,const string& loc){
    const Versione& a=vs[k];
    string t=a.mod==q && a.cls==loc?"true":classeTermine(r,a.mod,a.cls);
    for (size_t j=0;j<vs.size();j++) {
      const Versione& b=vs[j];
      if (j==k || (a.mod==b.mod && a.metodo==b.metodo) || derivaNota(a.mod,a.cls,b.mod,b.cls)) continue;
      t=eAnd(t,eNot(classeTermine(r,b.mod,b.cls)));
    }
    return t;
  }
  static TipoS tipoParmS(const Parm& p){ if (p.ts) return *p.ts; TipoS t; t.t=p.t; t.cls=p.cls; return t; }
  static TipoS tipoRisS(const Unita& g){ if (g.risTs) return *g.risTs; TipoS t; t.t=g.ris; t.cls=g.risCls; return t; }
  static Unita* metodoUnita(const string& n){
    for (Unita& x:unita) if (x.metodo && x.nome==n) return &x;
    return nullptr;
  }
  // il metodo g accetta gli argomenti (numero, nomi, tipi): un termine
  string accettaArgomenti(const Unita& g,const vector<Val>& arg){
    vector<string> nomi; vector<bool> rif; int posVA=-1, posVD=-1;
    for (size_t j=0;j<g.parms.size();j++) {
      const Parm& p=g.parms[j];
      nomi.push_back(p.nome); rif.push_back(p.rif);
      if (p.variadico) (p.va?posVA:posVD)=(int)j;
    }
    Legame L;
    if (!abbina(nomi,rif,posVA,posVD,arg,"",L).empty()) return "false";
    string ok="true";
    bool ap=false;
    for (size_t j=0;j<g.parms.size();j++) {
      const Parm& p=g.parms[j];
      if (p.variadico) continue;
      if (L.fonte[j]<0) { if (!p.def && !p.rif && p.t!=T_UNK) ok=eAnd(ok,entra(tipoParmS(p),vNil(),ap)); continue; }
      const Val& v=L.vals[L.fonte[j]];
      if (p.rif) { if (v.rif.empty()) return "false"; continue; }
      if (p.t!=T_UNK || p.ts) ok=eAnd(ok,entra(tipoParmS(p),v,ap));
    }
    if (posVA>=0 && g.parms[posVA].elem.t!=T_UNK) for (int e:L.extra) ok=eAnd(ok,entra(g.parms[posVA].elem,L.vals[e],ap));
    if (posVD>=0 && g.parms[posVD].elem.t!=T_UNK) for (auto& x:L.extraNomi) ok=eAnd(ok,entra(g.parms[posVD].elem,L.vals[x.second],ap));
    return ok;
  }
  static string senzaModulo(string t){
    string m=nomeModulo+".";
    for (size_t i=0;(i=t.find(m,i))!=string::npos;) {
      if (i>0 && (isalnum((unsigned char)t[i-1]) || t[i-1]=='_' || t[i-1]=='.')) { i++; continue; }
      t.erase(i,m.size());
    }
    return t;
  }
  static string cheCosaPrende(const Unita& g){
    string r;
    int n=0;
    for (const Parm& p:g.parms) {
      string t=stampaTipoS(p.variadico?p.elem:tipoParmS(p),true);
      if (t.empty()) return "takes other parameters";
      r+=(n++?", ":"")+senzaModulo(t)+(p.rif?"@ ":" ")+p.nome+(p.variadico?p.va?" ...":"*":"");
    }
    return n==0?"takes no parameters":n==1?"takes "+r:"takes ("+r+")";
  }
  int nuovoGruppo(){ static int n=0; return ++n; }

  // la chiamata di un metodo su un ricevente di classe non esatta. Vincolato: tutte le derivate prendono gli stessi
  // parametri, quindi gli obblighi sugli argomenti sono quelli di una chiamata risolta, e in ris un valore del tipo
  // dichiarato (true). Aperto: l'obbligo call of, un motivo per ogni versione nota che non accetta gli argomenti (false)
  bool chiamataNonEsatta(const Val& callee,const vector<Val>& arg,Var& ris,Ty& risT){
    string m=callee.suggMet.substr(callee.suggMet.rfind('.')+1);
    Modulo* q=callee.modF?callee.modF:M;
    Modulo* qui0=M;
    string loc=classeBase(callee.ric->di);
    if (q!=M) { string l; if (moduloDiNome(loc,l)!=q) return false; loc=l; }
    if (m=="Init" || eDone(callee.suggMet)) return false;
    Val ric=traduci(*callee.ric,qui0,q);
    vector<Val> a2;
    for (const Val& a:arg) a2.push_back(traduci(a,qui0,q));
    string qual=q==qui0?"":q->nomeQ+".";
    {
      InModulo g0(q);
      if (!classiLette.count(loc)) return false;
      Unita* g=metodoUnita(callee.suggMet);
      if (!g || !g->ok) return false;
      if (tabellaClasse(loc).vincolati.count(m)) {
        Legame L;
        classeIgnota=true;
        int r=preparaLegame(*g,a2,nomeChiamato(*g,nullptr),qual+g->nome,nullptr,q==qui0,L);
        classeIgnota=false;
        if (r==1) {
          legameNoto=make_shared<Legame>(L);
          for (size_t j=0;j<g->parms.size();j++) {
            const Parm& p=g->parms[j];
            if (p.variadico || p.rif || (p.t==T_UNK && !p.ts)) continue;
            if (L.fonte[j]>=0) { controllaTipo(p.nome,p.t,p.cls,p.ts,L.vals[L.fonte[j]]); continue; }
            bool ap=false;
            // una derivata puo' avere un default che la base non ha
            if (!p.def && entra(tipoParmS(p),vNil(),ap)=="false") {
              tipiInizio(tipoMsg(tipoParmS(p)),vNil());
              obbligoFisso("type of "+p.nome,-1,"");
              tipiFine();
            }
          }
          for (const Parm& p:g->parms) {
            if (!p.variadico || p.elem.t==T_UNK) continue;
            Val c=vOpacoDi(p.va?"#array":"#dict");
            auto T=make_shared<TipoS>(); T->t=T_OTHER; T->cls=c.di; T->args.push_back(p.elem);
            c.dich=T; c.marchioEsatto=true;
            nuovoOggetto(c);
            if (p.va) for (int e:L.extra) obbligoElemento(c,L.vals[e]);
            else for (auto& x:L.extraNomi) obbligoElemento(c,L.vals[x.second]);
          }
        }
        if (!g->func) { risT=T_UNK; ris.v=vNil(); return true; }
        TipoS t=tipoRisS(*g);
        if (g->risPar>=0 || (t.t==T_UNK)) return false;
        // change interfaccia-esposta: Clone e Print possono essere quelli di ogni istanza
        if ((m=="Clone" || m=="Print") && forseConforme(*callee.ric) && t.t!=T_ANY &&
            (t.with>=0 || !(m=="Print" ? (t.t==T_OTHER || t.t==T_OTHERN) && t.cls=="#str"
                                       : (t.t==T_CLS || t.t==T_CLSN) && derivaDa(loc,t.cls)==1))) return false;
        if (q!=qui0) { qualificaS(t,q,qui0); if (t.t==T_UNK || t.with>=0) return false; }
        ris.ts=make_shared<const TipoS>(t);
        // come in chiamataRisolta: il valore di un'unione e' un any limitato alle sue alternative
        if (eUnione(t)) risT=T_ANY; else { ris.cls=t.cls; risT=t.t; }
        return true;
      }
    }
    vector<Versione> vs;
    { InModulo g0(qui0); vs=versioniNote(q,loc,m); }
    string perche;                      // change liskov-sui-membri: il motivo della classe che apre m
    {
      InModulo g0(q);
      auto o=classiLette.find(callee.suggMet.substr(0,callee.suggMet.rfind('.')));
      if (o!=classiLette.end() && !o->second.motivo.empty()) perche=" ('not liskov': "+o->second.motivo+")";
    }
    TipoS base; bool baseFunc=false;
    { InModulo g0(q); if (Unita* g=metodoUnita(callee.suggMet)) { base=tipoRisS(*g); baseFunc=g->func; } }
    gruppoCorr=nuovoGruppo();
    string tutti="true";
    for (size_t k=0;k<vs.size();k++) {
      string ok, mot, passa;
      {
        InModulo g0(vs[k].mod);
        Unita* g=metodoUnita(vs[k].metodo);
        if (!g || !g->ok) continue;
        vector<Val> a3;
        for (const Val& a:arg) a3.push_back(traduci(a,qui0,vs[k].mod));
        ok=passa=accettaArgomenti(*g,a3);
        string chi=(vs[k].mod==qui0?"":vs[k].mod->nomeQ+".")+vs[k].metodo;
        mot=chi+" "+cheCosaPrende(*g);
        if (vs[k].mod==q && ok!="false") {
          if (g->func!=baseFunc) { ok="false"; mot=chi+" is a "+(g->func?"func":"proc"); }
          else if (g->func && sottotipo3(tipoRisS(*g),base)==0) { ok="false"; mot=chi+" returns "+senzaModulo(stampaTipoS(tipoRisS(*g),true)); }
        }
      }
      if (ok=="true") continue;
      // un altro risultato non ferma la chiamata: dopo si suppongono accettati solo gli argomenti
      string usa=usaVersione(ric,vs,k,q,loc);
      if (passa!="true") tutti=eAnd(tutti,C().def("Bool",eOr(eNot(usa),passa)));
      ok=C().def("Bool",eOr(eNot(usa),ok));
      motivoCorr=mot+perche;
      obbligo("call of "+qual+loc+"."+m,ok,"false",false,true);
      motivoCorr.clear();
    }
    gruppoCorr=0;
    if (tutti!="false") assumi(tutti);
    return false;
  }
  // l'attributo n di r (di classe non esatta) riceve v: le classi derivate note che lo restringono (redef)
  void controllaRistretti(const Val& r,const string& di,const string& n,const Val& v){
    if (!classiLette.count(di)) return;
    vector<string> nomi;
    for (auto& [c,l]:classiLette) for (const Ristretto& x:l.ristretti) if (x.nome==n && c!=di) nomi.push_back(c);
    string tutti="true";
    for (const string& c:nomi) {
      if (derivaDa(c,di)!=1) continue;
      InfoAttr a;
      bool ap=false;
      string ok, tipo;
      if (infoAttributo(c,n,a)) { TipoS t=completoD(a.d); ok=entra(t,v,ap); tipo=senzaModulo(stampaTipoS(t,true)); }
      else ok=C().nuovo("Bool","b");
      if (ok=="true") continue;
      ok=C().def("Bool",eOr(eNot(classeTermine(r,M,c)),ok));
      motivoCorr=c+"."+n+" is "+(tipo.empty()?"narrower":tipo);
      obbligo("type of "+n,ok,"false",false,true);
      motivoCorr.clear();
      tutti=eAnd(tutti,ok);
    }
    if (tutti!="false") assumi(tutti);
  }
  bool classeIgnota=false;    // preparaLegame per un metodo vincolato: una derivata puo' avere parametri in piu'

  // true se il valore e' certamente sbagliato: lo slot riceve allora un valore qualunque del tipo
  bool controllaTipo(const string& nome,Ty t,const string& cls,const PTipo& ts,const Val& v){
    bool prima=erroreCerto;
    erroreCerto=false;
    TipoS T;
    if (ts) T=*ts; else { T.t=t; T.cls=cls; }
    controllaTipo1(nome,T,v);
    bool certo=erroreCerto;
    erroreCerto=prima || certo;
    return certo;
  }

  // ottimista: le incognite valgono true (per la condizione di un errore certo: controllaTipo1)
  bool ottimista=false;
  string ignoto(bool& approx){ if (ottimista) return "true"; approx=true; return C().nuovo("Bool","b"); }

  // v (tag 3) e' un valore del genere di T: "true"/"false" se lo si sa, altrimenti un booleano
  // sconosciuto (e approx). Per un container anche gli elementi: quelli di un letterale uno per
  // uno, uno marcato dal suo tipo
  string delGenere(const Val& v,const TipoS& T,bool& approx){
    if (v.di.empty()) return ignoto(approx);
    if (eFile(T.cls)) {                                  // change istruzione-state
      if (moduloFile(v.di)!=moduloFile(T.cls)) return "false";
      string ok="true";
      if (classeBase(T.cls)=="#memfile" && v.di!="#memfile") { if (v.esatta) return "false"; ok=ignoto(approx); }
      return statoDiFile(T.cls)<0?ok:eAnd(ok,modoFile(v,statoDiFile(T.cls),approx));
    }
    if (v.di[0]!='#' || v.di!=T.cls) return "false";   // un'istanza, o un altro genere
    if (!genereContenitore(T.cls)) return "true";
    if (v.elementi) {
      const vector<Val>& e=*v.elementi;
      string r="true";
      if (T.cls=="#tuple") {
        if (e.size()!=T.args.size()) return "false";
        for (size_t k=0;k<e.size();k++) r=eAnd(r,entra(T.args[k],e[k],approx));
        return r;
      }
      if (T.args.size()!=1) return ignoto(approx);
      for (const Val& x:e) r=eAnd(r,entra(T.args[0],x,approx));
      return r;
    }
    if (v.dich && sottotipoCerto(*v.dich,T)) return "true";
    if (T.cls=="#thread" && T.args.empty()) return "true";
    if ((T.cls=="#generator" || T.cls=="#thread" || T.cls=="#channel") && v.dich) {
      // change generatori: il valore non e' nil, conta l'elemento; il tipo e' quello con cui e' nato, per
      // sempre: se non e' un sottotipo, non entra
      TipoS B=T; B.t=conNil(T.t);
      if (sottotipoCerto(*v.dich,B)) return "true";
      if (v.marchioEsatto && sottotipo3(*v.dich,B)==0) return "false";
    }
    return ignoto(approx);
  }

  // v e' accettato da uno slot di tipo T (--typecheck, con la promozione): un termine SMT; i
  // tipi non modellati (unioni, with, firme) danno un booleano sconosciuto
  string entra(const TipoS& T,const Val& v,bool& approx){
    approx|=v.approx;
    if (T.with>=0) { TipoS B=T; B.with=-1; return conPredicato(T,v,entra(B,v,approx),approx); }   // change with-verify
    if (eUnione(T)) {
      // una alternativa, ciascuna con la sua regola su nil (staIn per l'assegnazione); (..)! esclude nil
      string r="false";
      for (const TipoS& a:T.args) r=eOr(r,entra(a,v,approx));
      return T.t==T_OTHERN?eAnd(eNot(tagE(v,0)),r):r;
    }
    switch (T.t) {
      case T_ANY: return "true";
      case T_INT: case T_INTN: case T_BOOL: case T_BOOLN: return vincolo(T.t,v);
      case T_CLS: case T_CLSN: {
        // nil (senza !) o un'istanza della classe o di una derivata
        string t3=v.opaco?tagE(v,3):"false";      // un valore non opaco non e' un oggetto
        string ok=eAnd(t3,t3=="false"?"false":istanzaDi(v,T.cls,approx));
        return T.t==T_CLS?eOr(tagE(v,0),ok):ok;
      }
      case T_OTHER: case T_OTHERN: {
        if (T.cls.empty()) break;
        // nil (senza !), un int dove si vuole un float, o un valore del genere
        string t3=v.opaco?tagE(v,3):"false";
        string ok=eAnd(t3,t3=="false"?"false":delGenere(v,T,approx));
        if (T.cls=="#float") ok=eOr(tagE(v,1),ok);
        return T.t==T_OTHER?eOr(tagE(v,0),ok):ok;
      }
      default: break;
    }
    return ignoto(approx);
  }

  // la fine di una func il cui risultato esclude nil: con -c l'interprete controlla un result mai
  // assegnato come result := nil (change risultato-assegnato), quindi l'obbligo "type of result"
  // e' che result non sia nil, sulla riga di ENDFUNC (quella dell'end, o dell'ultimo post)
  static bool mutevole(const TipoS& T){
    if (T.cls.find('$')!=string::npos) return true;
    if (T.with>=0) return T.t==T_ANY || T.t==T_CLS || T.t==T_CLSN || genereContenitore(T.cls) || eFile(T.cls);
    if (eUnione(T)) for (const TipoS& a:T.args) if (mutevole(a)) return true;
    return false;
  }
  void risultatoAllaFine(){
    if (!u || !u->func || u->generatore || !st.vivo || prg[u->fine].code!=P_ENDFUNC) return;   // un'astratta non arriva in fondo
    // solo i tipi modellati: T! con T parametro di tipo e' sconosciuto (una scrittura in result da'
    // un valore nuovo, che verify non sa se nil); l'interprete lo controlla comunque
    // change istruzione-state: uno stato, o un with su un oggetto: dopo result := ... il valore puo' essere cambiato
    TipoS T; if (u->risTs) T=*u->risTs; else { T.t=u->ris; T.cls=u->risCls; }
    auto r=st.vars.find("result");
    if (r==st.vars.end()) return;
    if (u->risPar<0 && mutevole(T)) {
      for (int k=u->fine;k>=u->corpo;k--) if (prg[k].code==P_LINE) { riga=(int)prg[k].n; break; }
      bool prima=erroreCerto;
      controllaTipo1("result",T,r->second.v);
      erroreCerto=prima;
      return;
    }
    if (u->risPar>=0 || u->ris==conNil(u->ris)) return;
    for (int k=u->fine;k>=u->corpo;k--) if (prg[k].code==P_LINE) { riga=(int)prg[k].n; break; }
    string ok=C().def("Bool",eNot(tagE(r->second.v,0)));
    tipiInizio(tipoMsg(T),r->second.v);
    obbligo("type of result",ok,eNot(ok),true,r->second.v.approx);
    tipiFine();
  }

  void controllaTipo1(const string& nome,const TipoS& T,const Val& v){
    // un obbligo solo per i tipi modellati: int, bool, le classi del modulo, i generi
    bool modellato=tipoControllato(T.t) || T.t==T_CLS || T.t==T_CLSN ||
                   ((T.t==T_OTHER || T.t==T_OTHERN) && !T.cls.empty());
    if (!modellato) return;
    bool approx=v.approx;
    string ok=C().def("Bool",entra(T,v,approx));
    if (raccogliTipi) nonEntra(nome,v,ok);
    if (ok!="true") tipiInizio(tipoMsg(T),v);
    controllaTipo2(nome,T,v,ok,approx);
    tipiFine();
  }
  void controllaTipo2(const string& nome,const TipoS& T,const Val& v,const string& ok,bool approx){
    // change moduli-verify: quando l'approssimazione viene solo da cio' che non si sa del tipo (una
    // classe di un altro modulo, un'istanza di classe ignota), fallisce di certo cio' che fallirebbe
    // per ogni risposta: la condizione con le incognite vere (ottimista), se il valore e' esatto
    if (approx && !v.approx) {
      bool a2=false;
      ottimista=true;
      string o2=entra(T,v,a2);
      ottimista=false;
      if (!a2) { obbligo("type of "+nomeVisibile(nome),ok,eNot(C().def("Bool",o2)),false,false); return; }
    }
    obbligo("type of "+nomeVisibile(nome),ok,eNot(ok),true,approx);
  }

  // dopo il controllo: lo slot di una classe contiene un'istanza della classe (o una derivata),
  // un container e' marcato (con il tipo dello slot, o era gia' marcato con un suo sottotipo) e
  // gli elementi del letterale non valgono piu' (il container si puo' modificare)
  void segnaClasse(Var& x){
    if (!x.cls.empty() && x.v.di.empty()) { x.v.di=classeBase(x.cls); x.v.esatta=false; }
    // change contenitori-verify: un letterale appena costruito (aperto) in uno slot di un tipo
    // contenitore del suo genere e' marcato esattamente con quel tipo (non congelato: un congelato
    // non si marca, ma allora la scrittura fallisce prima per modifiable)
    bool fresco=(x.v.elementi || x.v.idxCompr>=0) && !x.v.dich;
    x.v.elementi.reset(); x.v.idxCompr=-1;
    if (x.ts && genereContenitore(x.ts->cls) && x.v.di==x.ts->cls && !x.v.dich) {
      x.v.dich=x.ts;
      x.v.marchioEsatto=fresco && congelo(x.v)==2;
    }
  }

  // il valore che finisce in uno slot del tipo t (la promozione a float e i tipi sconosciuti)
  Val adatta(Ty t,const Val& v){
    if (t==T_CLS || t==T_CLSN) return v;   // un'istanza non si adatta
    if (t==T_OTHER || t==T_OTHERN) {
      if (v.tag=="3" || v.tag=="0" || eFile(v.di)) return v;       // un file non si promuove: resta lui
      return nuovoDi(C(),t,true);
    }
    if (t==T_UNK) return nuovoDi(C(),t,true);
    return v;
  }

  // adatta, piu' le unioni: un int in un'unione che lo promuove a float diventa un valore nuovo; un
  // contenitore non sa con quale alternativa e' marcato
  Val adattaS(const Var& x,const Val& v){
    Val r=adatta(x.t,v);
    if (x.ts && eUnione(*x.ts)) {
      if (promuoveInt(*x.ts) && tagE(v,1)=="true") { Val f=vOpacoDi("#float"); f.approx=v.approx; return f; }
      if (promuoveInt(*x.ts) && tagE(v,1)!="false") return nuovoDi(C(),T_ANY,true);
      r.dich.reset();
    }
    return r;
  }

  // gli effetti di una chiamata: variabili di modulo e parametri @ qualunque. I nuovi valori sono
  // approssimati (chi ne dipende lo e'), il cammino no: come per i controlli impliciti, si assume
  // che la chiamata termini normalmente, e un obbligo dopo di lei e' confutato se i suoi ingressi
  // lo raggiungono quando le chiamate prima terminano
  // ---- change reads-modifies: la registrazione degli effetti di un'unita'

  int pcodeCorrente=0;
  set<string> nomiFile;
  Punto qui(){ Punto p; p.unita=registro->nome; p.riga=registroRiga; return p; }
  void leggo(const Voce& v){ if (registro && v!=voceNessuna) registro->letti.insert({v,qui()}); }
  void scrivo(const Voce& v){ if (registro && v!=voceNessuna && v!=voceThis) registro->scritti.insert({v,qui()}); }
  void scriveAttributo(const Voce& su,const string& n){
    registro->attributi.insert(n);
    registro->attrSu.insert({{su,n},qui()});
  }
  // change attributi-negli-effetti: da dove viene this. Nel codice di un altro metodo eseguito qui (contratti, stati,
  // invarianti) e' il ricevente. dThis: l'attributo n di un this che viene da b
  Voce voceMio() const { return haThis?thisLegato.radice:voceThis; }
  static Voce dThis(const Voce& b,const string& n){ return b==voceThis?Voce(nullptr,"this."+n):b; }
  void ignoto(bool l,bool s){
    Punto p=qui();
    int c=pcodeCorrente<(int)prg.size()?prg[pcodeCorrente].code:-1;
    p.testo=c==P_CALL?"a call that verify does not follow":
            c==P_LOADX || c==P_STOREX?"an access that may call an accessor":
            c==P_SLICE || c==P_STORESLICE || c==P_MULTISLICE || c==P_MULTISTORESLICE?"an index that may call a method":
            c==P_EQ || c==P_NE?"a comparison that may call Eq":
            c==P_PRINT || c==P_PRINT_CONT?"a print that may call Print":
            c==P_FOREACH_NEXT?"a for each on a value that may be a generator":
            c==P_LOAD || c==P_STORE?"a name that may be of the module or of the class":"code that verify does not follow";
    if (l && !registro->ignotoL) { registro->ignotoL=true; registro->motivoL=p; }
    if (s && !registro->ignotoS) { registro->ignotoS=true; registro->motivoS=p; }
  }
  // dove sta un nome nudo letto o scritto per nome: 0 nel corpo (o altrove, senza effetti sul modulo), 1 una
  // variabile del modulo, 2 un membro della classe, 3 non si sa
  int doveSta(const string& n){
    if (u && u->nomiDichiarati.count(n) && st.vars.count(n)) return 0;
    bool var=M->variabili.count(n) && !M->costanti.count(n);
    if (M->daFrom.count(n)) {            // la copia di un nome di q: costante se lo e' in q
      auto p=M->presi.find(n);
      Modulo* q=p==M->presi.end()?nullptr:p->second.first;
      var=p==M->presi.end()?false:q->esito!=0 || (q->variabili.count(n) && !q->costanti.count(n));
    }
    if (u && u->metodo && !(!u->classe.empty() && classeBloccaNome(u->classe,n))) {
      if (!var) return 2;
      return !u->classe.empty() && membroNotoQui(u->classe,n)?2:3;
    }
    return var?1:0;
  }
  // o.n con o un'istanza di una classe letta: un suo membro, quindi nessun accessore
  static bool membroNotoQui(const string& c,const string& n){
    return classeLetta(c) && membroCertoDi(c,n);
  }
  static bool membroNoto(const Val& r,const string& n){
    string c=classeBase(r.di), loc;
    if (c.empty() || strchr("#@&",c[0])) return false;
    Modulo* q=moduloDiNome(c,loc);
    if (!q) return membroNotoQui(c,n);
    InModulo g(q);
    return membroNotoQui(loc,n);
  }
  void lega(const shared_ptr<Effetti>& e,const Voce& ric){ registro->chiama.push_back({e,ric}); }
  // le unita' che la costruzione di un'istanza esegue: inizializzatori, Init, invarianti
  bool legaCostruttore(const string& c,int prof=0){
    vector<string> basi;
    if (!basiDiClasse(c,basi) || prof>100) return false;
    if (prof==0) {
      if (!tabellaCerta(c)) return false;
      string init=metodoDiClasse(c,"Init");
      if (!init.empty()) { auto i=unitaPerNome.find(init); if (i==unitaPerNome.end()) return false; lega(unita[i->second].eff,voceNuova); }
      else if (membroCertoDi(c,"Init")) return false;
      vector<pair<string,int>> inv;
      if (!invariantiGerarchia(c,inv)) return false;
      for (auto& [k,n]:inv) { auto i=unitaPerNome.find(k+".invariant."+to_string(n)); if (i!=unitaPerNome.end()) lega(unita[i->second].eff,voceNessuna); }
    }
    for (const string& b:basi) if (!legaCostruttore(b,prof+1)) return false;
    auto i=unitaPerNome.find(c+".campi.init");
    if (i!=unitaPerNome.end()) lega(unita[i->second].eff,voceNuova);
    return true;
  }
  // il chiamato e' una funzione che si conosce (comunque siano gli argomenti): i suoi effetti si aggiungono
  // quando sono noti. false: codice sconosciuto
  bool legaChiamata(const Val& c){
    Voce ric=c.ric?c.ric->radice:voceNessuna;
    if (!c.classe.empty()) {
      string loc;
      Modulo* q=moduloDiNome(c.classe,loc);
      if (!q) return legaCostruttore(c.classe);
      InModulo g(q);
      return legaCostruttore(loc);
    }
    Modulo* q=c.modF?c.modF:M;
    if (q->esito!=0) return false;
    if (c.natF=="T") return true;
    if (c.natF.compare(0,2,"m:")==0) { scrivo(c.radice); return c.natF!="m:Retrieve"; }
    string n=!c.effF.empty()?c.effF:!c.func.empty()?c.func:!c.metodo.empty()?c.metodo:c.generica;
    // change eventi: un evento non si ridefinisce, quindi si conosce anche se il ricevente non e' esatto
    if (n.empty()) {
      InModulo g(q);
      auto i=unitaPerNome.find(c.suggMet);
      if (i==unitaPerNome.end() || !unita[i->second].evento) return false;
      n=c.suggMet;
    }
    InModulo g(q);
    auto i=unitaPerNome.find(n);
    if (i==unitaPerNome.end()) return false;
    lega(unita[i->second].eff,ric);
    if (unita[i->second].evento) return true;
    if (!contornoMetodo(unita[i->second],c.ric.get(),c.daCls,registro->contratti)) registro->attrIgnoti=true;
    return true;
  }
  // change init-e-valori-enum-verify: il codice che la chiamata del metodo g esegue oltre al corpo: gli invarianti della
  // classe del ricevente e i metodi delle basi di cui deve mantenere i post. false: non si sa
  static bool contornoMetodo(const Unita& g,const Val* ric,const string& daCls,vector<shared_ptr<Effetti>>& out){
    if (!g.metodo || !ric) return true;
    string cls=ric->di, via=daCls.empty()?cls:daCls, loc;
    if (moduloDiNome(cls,loc)) return false;
    vector<string> nomi;
    if (daCls.empty()) {                      // inherited si chiama da dentro: nessun invariante
      vector<pair<string,int>> inv;
      if (!ric->esatta || !invariantiGerarchia(cls,inv)) return false;
      for (auto& [k,n]:inv) nomi.push_back(k+".invariant."+to_string(n));
    }
    if (!classiLette.count(via)) return false;
    for (const string& x:tabellaClasse(via).ereditate[g.nome.substr(g.nome.rfind('.')+1)]) nomi.push_back(x);
    for (const string& x:nomi) {
      auto i=unitaPerNome.find(x);
      if (i==unitaPerNome.end()) return false;
      out.push_back(unita[i->second].eff);
    }
    return true;
  }
  // gli attributi che la chiamata di g puo' scrivere, in nomi; false se non si sa
  static bool attributiScritti(const Unita& g,const Val* ric,const string& daCls,set<string>& nomi){
    vector<shared_ptr<Effetti>> e={g.eff};
    if (!contornoMetodo(g,ric,daCls,e)) return false;
    for (auto& x:e) {
      if (!x->chiuso || x->ignotoS || x->attrIgnoti) return false;
      nomi.insert(x->attributi.begin(),x->attributi.end());
    }
    return true;
  }
  // change done-e-call: quello che un Done automatico puo' cambiare, a un LINE o durante una chiamata. Non e' un
  // effetto della funzione che si sta registrando
  void effettiDone(){
    set<string> solo; bool altre=false;
    int e=effettiDeiDone(solo,altre);
    if (e<2) for (auto& d:doneEff) if (d->file) {
      modiPersi++;
      Ctx::Versione v; v.tipo=6; v.madre=st.stato;
      st.stato=nuovaVersione(v);
      break;
    }
    if (e==0) return;
    if (e==2) { Muto m(true,true); effetti(); return; }
    for (auto it=st.vars.begin();it!=st.vars.end();) {
      Var& x=it->second;
      bool m=it->first.compare(0,2,"m:")==0;
      if (x.cost || (!x.rif && !solo.count(m?it->first.substr(2):it->first))) { ++it; continue; }
      if (funzione && m) { it=st.vars.erase(it); continue; }
      if (x.rif || !funzione) x.v=rifatto(x);
      ++it;
    }
  }
  // nel corpo di un Done: un'istruzione che puo' modificare un oggetto diverso da this
  // change delega: il contenuto di r cambia; non conta se e' un contenitore costruito qui o un attributo local di this
  void contenutoDi(const Val& r){
    if (!r.attrLocale && !(r.esatta && !r.id.empty() && r.radice==voceNessuna)) registro->contenitori=true;
  }
  void registraContenuto(const Ins& x){
    if (!u || !eDone(u->nome) || registro->contenuto) return;
    bool altro=false;
    switch (x.code) {
      case P_STORESLICE: case P_MULTISTORESLICE: case P_LOADREF: case P_CONST: altro=true; break;
      case P_STOREX: {
        if (st.pila.size()<2) break;
        const Val& r=cima(1);
        altro=!(r.simbolo || r.tm || (haThis && r.id==thisLegato.id && !r.id.empty() && membroNoto(r,primaParola(x.op))));
        break;
      }
      case P_CALL: {
        if (st.pila.size()<(size_t)x.n+1) break;
        const Val& c=cima((int)x.n);
        if (c.bi<0) { altro=c.natF.empty(); if (c.natF.compare(0,2,"m:")==0) registro->file=true; }
        else {
          const FirmaBI& f=firmeBI[c.bi]; altro=f.muta || f.cont=="generator";
          if (f.cont=="channel" && f.nome=="Send") altro=registro->file=true;      // change canali: cede
          if (f.nome=="Open" || f.nome=="Close" || f.nome=="SetText" || f.nome=="Bind" || f.nome=="Listen" || f.nome=="Connect" || f.nome=="Exec") registro->file=true;
        }
        break;
      }
      case P_START: case P_ENDOWN: altro=registro->file=true; break;           // change thread-a-turno
      default: break;
    }
    if (altro) registro->contenuto=true;
  }
  // le letture e le scritture dirette di un pcode; muto: il pcode puo' chiamare effetti(), ma si sa che non
  // esegue codice. Ritorna la voce del valore che lascera' sulla pila
  Voce registraPcode(const Ins& x,bool& muto){
    string n=primaParola(x.op);
    auto variabileDi=[](Modulo* q,const string& w){return q->esito!=0 || (q->variabili.count(w) && !q->costanti.count(w));};
    auto sotto=[&](size_t k)->const Val*{return st.pila.size()>k?&cima((int)k):nullptr;};
    bool predicato=u && u->nome.compare(0,5,"with@")==0;
    switch (x.code) {
      case P_LOAD_LOCAL: case P_LOAD_MODULE: case P_LOAD: case P_LOADREF: {
        if (x.code==P_LOAD_LOCAL && !predicato) break;
        int d=x.code==P_LOAD_MODULE?(M->variabili.count(n) && !M->costanti.count(n)) || M->daFrom.count(n)?doveSta(n):0:doveSta(n);
        Voce v=d==1?Voce(M,n):voceNessuna;
        if (d==2) {                                  // un membro: conta solo un attributo che puo' cambiare
          int a=mioAttributo(*u,n);
          if (a>0 || (a<0 && x.code==P_LOADREF)) v=dThis(voceMio(),n);
          else if (a<0) ignoto(true,false);
        }
        if (d==3) { ignoto(true,x.code==P_LOADREF); if (x.code==P_LOADREF) scriveAttributo(voceMio(),n); break; }
        leggo(v);
        if (x.code==P_LOADREF && d!=0) scriveAttributo(d==2?voceMio():voceNessuna,n);
        if (x.code==P_LOADREF) scrivo(v);             // @x: chi la riceve la puo' scrivere
        return v;
      }
      case P_STORE_MODULE: case P_STORE: case P_STORE_INIT: {
        int d=doveSta(n);
        if (d==2 || d==3) scriveAttributo(voceMio(),n);
        if (d==1) scrivo(Voce(M,n)); else if (d==2 && mioAttributo(*u,n)!=0) scrivo(dThis(voceMio(),n));
        if (d==3) ignoto(false,true);
        muto=d!=3;
        break;
      }
      case P_THIS: return voceMio();
      case P_LOADX: {
        const Val* r=sotto(0);
        if (!r) break;
        if (r->simbolo || r->tm) {
          Modulo* q=r->tm?M:r->simbolo, *f=nullptr;
          muto=true;
          if (nomeDiCartella(q,n,f) || q->esito!=0) break;
          if (!variabileDi(q,n)) break;
          leggo(Voce(q,n));
          return Voce(q,n);
        }
        { InfoAttr a; string f, fc; if (istanzaQui(*r) && attributoInoltrato(r->di,n,a,f,fc)) {
          muto=true;
          if (r->radice!=voceThis) return r->radice;
          if (f.empty()) { muto=false; return voceNessuna; }          // un get_x
          leggo(dThis(voceThis,f));
          return dThis(voceThis,f);
        } }
        muto=membroNoto(*r,n) || r->natF=="V" || !genereFile(r->nativo,n).empty();
        if (r->radice==voceThis) {                   // this.n
          if (mioAttributo(*u,n)<=0) return voceNessuna;
          leggo(dThis(voceThis,n));
          return dThis(voceThis,n);
        }
        return r->radice;
      }
      case P_STOREX: {
        const Val* r=sotto(1);
        if (!r) break;
        if (r->simbolo || r->tm) {
          Modulo* q=r->tm?M:r->simbolo, *f=nullptr;
          if (nomeDiCartella(q,n,f)==0) scrivo(Voce(q,n));
          muto=!conTipiWith;
          break;
        }
        muto=membroNoto(*r,n);
        scriveAttributo(r->radice,n);
        if (r->radice!=voceThis) scrivo(r->radice);
        else if (mioAttributo(*u,n)!=0) scrivo(dThis(voceThis,n));
        break;
      }
      // this[i] chiama Slice: da dove viene il suo risultato non si sa
      case P_SLICE: if (sotto(1) && sotto(1)->radice!=voceThis) return sotto(1)->radice; break;
      case P_MULTISLICE: if (sotto(x.n) && sotto(x.n)->radice!=voceThis) return sotto(x.n)->radice; break;
      case P_STORESLICE: if (sotto(2)) { scrivo(sotto(2)->radice); contenutoDi(*sotto(2)); } break;
      case P_MULTISTORESLICE: if (sotto(x.n+1)) { scrivo(sotto(x.n+1)->radice); contenutoDi(*sotto(x.n+1)); } break;
      case P_EQ: case P_NE: {
        const Val *b=sotto(0), *a=sotto(1);
        if (!a) break;
        if (b->tag=="0" || (!a->di.empty() && (a->di[0]=='&' || a->di[0]=='@'))) muto=true;
        else if (a->esatta && tabellaCerta(a->di)) {
          string m=metodoDiClasse(a->di,"Eq");
          auto i=unitaPerNome.find(m);
          if (!m.empty() && i!=unitaPerNome.end()) lega(unita[i->second].eff,a->radice);
          muto=(m.empty() && !inoltrato(a->di,"Eq")) || i!=unitaPerNome.end();
        }
        break;
      }
      // caricano o costruiscono un valore, senza eseguire codice del programma
      case P_LOAD_PARTIPO: case P_LOAD_INHERITED: case P_NOMI: case P_RIBALTA: case P_GENERIC_INST: case P_CLASS_WITH:
      case P_GUARD: muto=true; break;
      default: break;
    }
    return voceNessuna;
  }
  int pcOra=-1;                 // il pcode che si sta eseguendo
  void passo(int& k){
    pcOra=k;
    if (!registro || !funzione) { passo1(k); return; }
    const Ins& x=prg[k];
    if (profondita==0) registroRiga=riga;
    pcodeCorrente=k;
    bool muto=false, suThis=x.code==P_LOADX && !st.pila.empty() && cima().radice==voceThis;
    registraContenuto(x);
    Voce v=registraPcode(x,muto);
    int c=x.code;
    // i File: il tipo file.File, i nomi dichiarati con quel tipo, i loro metodi
    string f, n=primaParola(x.op);
    if (c==P_LOADX && !st.pila.empty()) {
      if (cima().natF=="V") f="m:"+n;
      else if (eFile(genereFile(cima().nativo,n))) f="T";
    }
    else if ((c==P_VAR || c==P_BLOCK_VAR) && !st.pila.empty() && cima().natF=="T") nomiFile.insert(n);
    else if ((c==P_VAR_STORE || c==P_BLOCK_VAR_STORE) && st.pila.size()>1 && cima(1).natF=="T") nomiFile.insert(n);
    else if (c==P_NOT_TYPE && !st.pila.empty() && cima().natF=="T") f="T";
    else if (c==P_LOAD_LOCAL && nomiFile.count(n)) f="V";
    else if (v.first==M && v.second==n && M->nomiFile.count(n)) f="V";
    { Muto m(muto); passo1(k); }
    if (st.pila.empty()) return;
    if (!f.empty()) cima().natF=f;
    if (c==P_LOAD && doveSta(n)==0 && (!u->metodo || classeBloccaNome(u->classe,n)) && !u->nomiDichiarati.count(n) &&
        cima().func.empty() && (funcModulo.count(n) || funcGeneriche.count(n))) cima().effF=n;
    if (c==P_LOAD_LOCAL || c==P_LOAD_REF_LOCAL || c==P_LOAD_MODULE || c==P_LOAD || c==P_LOADREF || c==P_THIS ||
        c==P_LOADX || c==P_SLICE || c==P_MULTISLICE) cima().radice=v;
    if (c==P_THISMODULE) cima().tm=true;
    // change delega
    if (c==P_LOAD || c==P_LOADX) cima().attrLocale=u->metodo && !u->classe.empty() && membroLocale(u->classe,n) && (c==P_LOADX?suThis:doveSta(n)==2);
  }

  // le variabili stabili del modulo di questo Esec (anche mentre e' corrente un altro modulo)
  const set<string>& stabiliDi(){ return casa==M?stabili:casaStabili(casa); }
  // change reads-modifies: con solo, le sole variabili del modulo che il chiamato puo' modificare; gli oggetti
  // e i parametri @ (che possono essere un altro nome di una di quelle) come sempre
  void effetti(const set<string>* solo=nullptr){
    if (registro && !registroMuto) ignoto(true,true);
    if (registro && !registroNoto) registro->attrIgnoti=true;
    modiPersi++;
    st.stato=++C().versioni;
    eventoCongelo();            // una chiamata puo' congelare (const su un parametro)
    for (auto it=st.vars.begin();it!=st.vars.end();) {
      Var& x=it->second;
      if (solo && !x.rif && !solo->count(it->first.compare(0,2,"m:")==0?it->first.substr(2):it->first)) { ++it; continue; }
      if (funzione && it->first.compare(0,2,"m:")==0 && !x.cost) { it=st.vars.erase(it); continue; }
      if (!x.cost && (x.rif || !funzione) && !(!funzione && !x.rif && stabiliDi().count(it->first))) x.v=rifatto(x);
      ++it;
    }
  }

  // v appartiene al tipo t (regole di is), per IS e CASE_TYPE: int, int!, bool, bool!, any si
  // decidono sul tag; gli altri tipi danno un booleano sconosciuto, come una chiamata (un with
  // esegue codice)
  // v appartiene a T con le regole di is: nil solo ad any, nessuna promozione; un contenitore solo
  // se il suo tipo lo prova (gli elementi seguono le regole di is); "" se T non e' modellato
  string appartieneS(const TipoS& T,const Val& v,bool& approx){
    if (T.with>=0) {                                  // change with-verify
      TipoS B=T; B.with=-1;
      string b=appartieneS(B,v,approx);
      if (b.empty()) return b;
      return conPredicato(T,v,b,approx);
    }
    switch (T.t) {
      case T_ANY: return "true";
      case T_INT: case T_INTN: return tagE(v,1);
      case T_BOOL: case T_BOOLN: return tagE(v,2);
      case T_CLS: case T_CLSN: {
        string t3=v.opaco?tagE(v,3):"false";
        return eAnd(t3,t3=="false"?"false":istanzaDi(v,T.cls,approx));
      }
      case T_OTHER: case T_OTHERN: {
        if (T.cls=="|") {
          string r="false";
          for (const TipoS& a:T.args) {
            string x=appartieneS(a,v,approx);
            if (x.empty()) return "";
            r=eOr(r,x);
          }
          return r;
        }
        if (T.cls.empty()) return "";
        string t3=v.opaco?tagE(v,3):"false";
        if (t3=="false") return "false";
        if (!genereContenitore(T.cls)) return eAnd(t3,delGenere(v,T,approx));
        if (!v.di.empty() && v.di!=T.cls) return "false";
        if (v.dich && sottotipoCerto(*v.dich,T)) return t3;
        return eAnd(t3,ignoto(approx));
      }
      default: return "";
    }
  }

  string appartiene(const Val& v,const Val& t,bool& approx){
    approx=v.approx;
    // change with-verify: un tipo with (base int, bool, any...) si decide con il predicato
    if (t.tipo && t.tipoS && t.tipoS->with>=0) {
      string r=appartieneS(*t.tipoS,v,approx);
      if (!r.empty()) return C().def("Bool",r);
    }
    if (t.tipo && (t.ty==T_INT || t.ty==T_INTN)) return tagE(v,1);
    if (t.tipo && (t.ty==T_BOOL || t.ty==T_BOOLN)) return tagE(v,2);
    if (t.tipo && t.ty==T_ANY) return "true";
    string cls;
    Ty ct=tipoDa(t,cls);
    if (ct==T_CLS || ct==T_CLSN) {
      // una classe del modulo: is non esegue codice (nil non appartiene a una classe)
      string t3=tagE(v,3);
      string k=t3=="false"?"false":istanzaDi(v,cls,approx);
      return C().def("Bool",eAnd(t3,k));
    }
    // i generi, gli enum, le unioni, gli alias (change unioni-alias-enum-verify): nessun codice
    if (t.tipo && (t.tipoS || ((ct==T_OTHER || ct==T_OTHERN) && !cls.empty()))) {
      string r=appartieneS(tipoCompleto(t),v,approx);
      if (!r.empty()) return C().def("Bool",r);
    }
    { Muto m(!conTipiWith); effetti(); }
    approx=true;
    return C().nuovo("Bool","b");
  }

  // s con le variabili di w (e, se mod, quelle toccate da una chiamata) qualunque
  Stato havoc(const Stato& s,const set<string>& w,bool mod){
    Stato salva=st;
    long mp=modiPersi;         // gli effetti del corpo si contano dove si esegue
    st=s;
    for (const string& n:w) {
      auto it=st.vars.find(n);
      if (it==st.vars.end()) continue;
      if (it->second.t==T_UNK) mod=true;
      if (funzione && n.compare(0,2,"m:")==0 && !it->second.cost) { st.vars.erase(it); continue; }
      if (!it->second.cost) it->second.v=rifatto(it->second);
    }
    effettiDone();
    if (mod) { Muto m(true,true); effetti(); }     // il corpo si esegue comunque: i suoi effetti si registrano li'
    st.stato=++C().versioni;   // il ciclo o il try possono aver scritto negli oggetti
    eventoCongelo();           // ... e congelato (un const nel corpo, a un altro giro)
    st.approx=true;
    Stato r=st;
    st=salva;
    modiPersi=mp;
    return r;
  }

  // ---- fusione alle LABEL

  Val unisciVal(const vector<const Val*>& vs,const vector<string>& pcs){
    bool tutti=true, approx=false, opaco=false;
    for (const Val* v:vs) { if (!ugualiVal(*v,*vs[0])) tutti=false; approx|=v->approx; opaco|=v->opaco; }
    if (tutti) {
      Val r=*vs[0]; r.approx=approx; r.opaco=opaco;
      for (const Val* v:vs) if (v->id!=r.id) r.id.clear();    // oggetti diversi: identita' sconosciuta
      if (r.id.empty() && !r.tipo && eEnum(r.di)) r.id=unisciId(vs,pcs);
      for (const Val* v:vs) { if (!ugualiPTipo(v->sugg,r.sugg)) r.sugg.reset(); if (v->suggMet!=r.suggMet || (v->ric && r.ric && v->ric->id!=r.ric->id)) r.suggMet.clear(); }
      return r;
    }
    for (const Val* v:vs) if (v->tipo || !v->func.empty() || !v->rif.empty() || !v->classe.empty() || !v->generica.empty() ||
                              !v->modello.empty() || v->istArgs) {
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
    // la classe resta se e' la stessa in ogni ramo (esatta solo se lo e' ovunque)
    // change istruzione-state: un ramo che di certo non da' un oggetto (nil, un int) non conta: classe e identita'
    // valgono solo con etichetta 3
    r.esatta=true;
    const Val* o=nullptr;
    for (const Val* v:vs) if (v->opaco || vs.size()<2) {
      if (!o) { o=v; r.di=v->di; r.id=v->id; }
      if (v->di!=r.di && moduloFile(v->di)=="file" && moduloFile(r.di)=="file") { r.di="#file"; r.esatta=false; }      // un MemFile e' anche un File
      else if (v->di!=r.di) r.di.clear();
      if (v->id!=r.id) r.id.clear();
      r.esatta&=v->esatta;
    }
    if (r.di.empty()) r.esatta=false;
    if (o && r.id.empty() && eEnum(r.di)) r.id=unisciId(vs,pcs);
    return r;
  }
  // change init-e-valori-enum-verify: l'identita' di un valore di enum dopo la fusione, quella del ramo percorso
  string unisciId(const vector<const Val*>& vs,const vector<string>& pcs){
    string t;
    for (int k=(int)vs.size()-1;k>=0;k--) {
      if (vs[k]->opaco && vs[k]->id.empty()) return "";
      string x=vs[k]->opaco?idTermine(*vs[k]):"0";
      t=k==(int)vs.size()-1?x:eIte(pcs[k],x,t);
    }
    if (atomico(t)) return C().dichiarati.count(t)?t:"";
    t=C().def("Int",t);
    C().dichiarati.insert(t);
    return t;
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
    r.stato=vivi[0]->stato;
    for (Stato* s:vivi) if (s->stato!=r.stato) {
      // change attributi-verify: l'unione ricorda le madri, per gli attributi e le lunghezze
      Ctx::Versione ver; ver.tipo=4;
      for (size_t j=0;j<vivi.size();j++) { ver.madri.push_back(vivi[j]->stato); ver.pcs.push_back(pcs[j]); }
      r.stato=nuovaVersione(ver);
      break;
    }
    r.pc=C().def("Bool",pc);
    r.epoca=vivi[0]->epoca;
    for (Stato* s:vivi) if (s->epoca!=r.epoca) { r.epoca=++C().epoche; break; }
    // congelate in ogni ramo
    for (const string& id:vivi[0]->congelatiId) {
      bool ovunque=true;
      for (Stato* s:vivi) if (!s->congelatiId.count(id)) ovunque=false;
      if (ovunque) r.congelatiId.insert(id);
    }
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
    } else if (st.vivo && !invarianti(p->second).empty()) {
      // il filtro with di un for each che salta un elemento: si torna alla testa come alla fine del giro
      Stato resta=st;
      assumi(c);
      st.approx|=approx;
      if (st.vivo) eseguiInvarianti(p->second,1);
      st=resta;
    }
    (void)tieni;
    assumi(eNot(c));
    st.approx|=approx;
  }

  // ---- variabili

  string chiaveModulo(const string& n){ return funzione?"m:"+n:n; }

  Val leggiModulo(const string& n){
    if (funzione) {
      // change moduli-verify: un nome preso con from da un modulo letto: una func, una classe, un
      // simbolo (le variabili sono copie del modulo: come le altre del modulo)
      auto pr=M->presi.find(n);
      if (pr!=M->presi.end() && pr->second.first->esito==0 && !M->variabili.count(n) && !tipiModulo.count(n)) {
        Var t;
        if (!varDi(pr->second.first,pr->second.second,t)) return valoreDi(pr->second.first,pr->second.second);
      }
      auto f=funcModulo.find(n);
      if (f!=funcModulo.end() && tipiModulo.find(n)==tipiModulo.end()) { Val v; v.tag="3"; v.opaco=true; v.func=n; v.di="&"+n; v.esatta=true; v.id=idFunz(n); return v; }
      if (tipiModulo.find(n)==tipiModulo.end()) {
        if (classiModulo.count(n)) { Val v=vOpaco(); v.classe=n; return v; }
        if (funcGeneriche.count(n) || modelliFunz.count(n)) { Val v=vOpaco(); v.generica=n; return v; }
        if (classiGeneriche.count(n)) { Val v=vOpaco(); v.modello=n; return v; }
      }
      auto it=st.vars.find("m:"+n);
      if (it!=st.vars.end()) return it->second.v;
      Val vc;
      if (leggiCostanteModulo(n,vc)) return vc;
      auto t=tipiModulo.find(n);
      auto tv=valoriModulo.find(n);
      Var x;
      x.t=t==tipiModulo.end()?T_UNK:t->second;
      x.tv=tv==valoriModulo.end()?T_UNK:tv->second;
      auto c=clsModulo.find(n);
      if (c!=clsModulo.end()) x.cls=c->second;
      istanziazioneModulo(x,n);
      auto ts=tsModulo.find(n);
      if (ts!=tsModulo.end()) x.ts=ts->second;
      x.v=nuovoVar(x,x.tv);
      // change contenitori-verify: una costante del modulo (non portabile: un contenitore, un'istanza)
      // e' congelata dal const profondo
      if (costNonPortabili.count(n)) x.v.congelato=1;
      st.vars["m:"+n]=x;
      // change with-verify: una variabile del modulo di un tipo with con un predicato stabile (non legge
      // il modulo, non chiama niente): vale ancora (nil se dichiarata senza valore)
      if (x.ts && x.ts->with>=0 && predicatoStabile(x.ts->with)) {
        bool ap=false;
        string h=entra(*x.ts,x.v,ap);
        assumi(x.tv==x.t?h:eOr(tagE(x.v,0),h));
      }
      // nel controesempio solo le variabili dichiarate (non i simboli di import, le classi...)
      if (t!=tipiModulo.end()) ingressi.push_back({n,x.v});
      return x.v;
    }
    return leggi(n);
  }

  Val leggi(const string& n){
    auto it=st.vars.find(n);
    if (it!=st.vars.end()) {
      if (!raccogliTipi || !it->second.ts || !eUnione(*it->second.ts)) return it->second.v;
      Val v=it->second.v; v.sugg=it->second.ts;     // change deduzione-tipi
      return v;
    }
    st.approx=true;
    return nuovoDi(C(),T_UNK,true);
  }

  // un intero scritto come letterale SMT: 12 o (- 12)
  static bool interoLetterale(const string& i){
    string d=i.size()>4 && i.compare(0,3,"(- ")==0 && i.back()==')'?i.substr(3,i.size()-4):i;
    return !d.empty() && d.find_first_not_of("0123456789")==string::npos;
  }

  // gli argomenti di un'istanziazione che valgono in ogni unita': tipi senza termini SMT e
  // letterali interi o booleani; gli altri diventano un valore ignoto (approssimato)
  static PElementi argomentiPortabili(const PElementi& a){
    if (!a) return a;
    auto r=make_shared<vector<Val>>();
    for (const Val& v:*a) {
      bool letterale=!v.approx && ((v.tag=="1" && interoLetterale(v.i)) || (v.tag=="2" && (v.b=="true" || v.b=="false")));
      bool tipo=(v.tipo && !v.istArgs) || !v.classe.empty();
      if (letterale || tipo) r->push_back(v);
      else { Val u=vOpaco(); u.approx=true; r->push_back(u); }
    }
    return r;
  }

  // change costanti-modulo-verify: il valore v di una costante, ripulito di cio' che vale solo
  // nell'unita' del modulo (l'identita', gli elementi...), se vale in ogni unita': nil, un intero o
  // un booleano letterale, o un valore non nil esatto di genere base (una stringa con il testo)
  static bool valorePortabile(const Val& v,Val& r){
    if (v.approx || v.tipo) return false;
    r=Val();
    if (v.tag=="0") return true;
    if (v.tag=="1" && interoLetterale(v.i)) { r.tag="1"; r.i=v.i; return true; }
    if (v.tag=="2" && (v.b=="true" || v.b=="false")) { r.tag="2"; r.b=v.b; return true; }
    static const set<string> generi={"#str","#float","#date","#datetime","#clocktime"};
    if (v.tag=="3" && eIdEnum(v.id) && !v.di.empty()) { r.tag="3"; r.opaco=true; r.di=v.di; r.esatta=true; r.id=v.id; return true; }
    if (v.tag=="3" && v.esatta && generi.count(v.di) && v.classe.empty() && v.func.empty() && v.bi<0) {
      r.tag="3"; r.opaco=true; r.di=v.di; r.esatta=true; r.haTesto=v.haTesto; r.testo=v.testo;
      return true;
    }
    return false;
  }

  // la lettura in una funzione della costante n del modulo con valore noto (costModulo): lo slot
  // m:<n> e' costante (gli effetti non lo toccano), il valore esatto, con un'identita' nuova
  // dell'unita', e non e' un ingresso del controesempio
  bool leggiCostanteModulo(const string& n,Val& out){
    auto c=costModulo.find(n);
    if (c==costModulo.end()) return false;
    Var x;
    auto t=tipiModulo.find(n);
    x.t=t==tipiModulo.end()?T_UNK:t->second;
    x.tv=x.t;
    auto cl=clsModulo.find(n);
    if (cl!=clsModulo.end()) x.cls=cl->second;
    auto ts=tsModulo.find(n);
    if (ts!=tsModulo.end()) x.ts=ts->second;
    x.cost=true;
    x.v=c->second;
    if (x.v.tag=="3" && !eIdEnum(x.v.id)) x.v.id=nuovaIdentita();
    st.vars["m:"+n]=x;
    out=x.v;
    return true;
  }

  // lo slot m:<n> di una funzione: dichiarato con un'istanziazione nel modulo
  bool istanziazioneModulo(Var& x,const string& n){
    auto it=istModulo.find(n);
    if (it==istModulo.end()) return false;
    x.modello=true; x.istTempl=it->second.templ; x.istArgs=it->second.args; x.istNonNil=it->second.nonNil;
    return true;
  }

  void scrivi(const string& chiave,const string& nome,const Val& v){
    auto it=st.vars.find(chiave);
    if (it==st.vars.end()) {
      if (funzione && chiave.compare(0,2,"m:")==0) {
        auto t=tipiModulo.find(nome);
        if (t!=tipiModulo.end()) {
          Var x; x.t=t->second; x.tv=valoriModulo[nome];
          auto c=clsModulo.find(nome);
          if (c!=clsModulo.end()) x.cls=c->second;
          auto ts=tsModulo.find(nome);
          if (ts!=tsModulo.end()) x.ts=ts->second;
          if (istanziazioneModulo(x,nome)) { x.v=valoreModello(nome,x,v); st.vars[chiave]=x; return; }
          bool certo=controllaTipo(nome,x.t,x.cls,x.ts,v);
          x.v=certo?nuovoVar(x,x.t):adattaS(x,v);
          segnaClasse(x);
          st.vars[chiave]=x;
          return;
        }
      }
      // uno slot che non si conosce: forse con un tipo che adatta il valore
      st.approx=true;
      return;
    }
    Var& x=it->second;
    if (x.modello) { x.v=valoreModello(nome,x,v); return; }
    bool certo=controllaTipo(nome,x.t,x.cls,x.ts,v);
    x.v=certo?nuovoVar(x,x.t):adattaS(x,v);
    segnaClasse(x);
    if (x.t==T_UNK) { Muto m(!conTipiWith); effetti(); }
  }

  // due argomenti di tipo di un'istanziazione: "true"/"false" se si sa se sono lo stesso tipo (per
  // la cache di istanzia, sottotipo nei due versi), "" se non lo si sa. Un tipo base (int, int!,
  // bool, str...) o una classe del modulo si confrontano; un container uguale e' uguale, diverso non
  // si sa (alias, covarianza); unioni, with, altri moduli non si sanno
  static string stessoTipo(const Val& a,const Val& b){
    if (!a.classe.empty() || !b.classe.empty()) {
      if (a.classe.empty() || b.classe.empty()) return (a.tipo || b.tipo) && !a.istArgs && !b.istArgs ? "false" : "";
      return a.classe==b.classe?"true":"false";
    }
    if (!a.tipo || !b.tipo || a.ty==T_UNK || b.ty==T_UNK || a.istArgs || b.istArgs) return "";
    if (a.tipoS || b.tipoS) return a.ty==b.ty && a.di==b.di && ugualiPTipo(a.tipoS,b.tipoS)?"true":"";
    return a.ty==b.ty && a.di==b.di?"true":"false";
  }

  // il valore v scritto in uno slot dichiarato con l'istanziazione x.istTempl[x.istArgs]: con -c il
  // valore e' nil o un'istanza di quella classe. Un'istanza esatta di un'istanziazione nota e'
  // della stessa classe solo con lo stesso template e argomenti uguali (la cache di istanzia: tipi
  // con sottotipo nei due versi, valori con valoriUguali): l'obbligo "type of <nome>". Un argomento
  // che non si sa rende l'obbligo approssimato; un valore senza istanziazione nota non ne da'. Dopo
  // un errore certo lo slot ha un valore qualsiasi (senza istanziazione)
  // gli argomenti di due istanziazioni dello stesso template: "true"/"false" se si sa se sono la
  // stessa classe (la cache di istanzia: tipi con sottotipo nei due versi, valori con
  // valoriUguali), "" se non lo si sa
  string stessaIstanziazione(const string& templ,const PElementi& x,const PElementi& y){
    if (x->size()!=y->size()) return "false";
    auto cg=classiGeneriche.find(templ);
    string ok="true";
    bool ignoto=false;
    for (size_t q=0;q<x->size();q++) {
      const Val& a=(*x)[q];
      const Val& b=(*y)[q];
      bool valore=cg!=classiGeneriche.end() && q<cg->second.size() && cg->second[q];
      string u;
      if (valore) {
        if ((a.tag=="1" || a.tag=="2") && (b.tag=="1" || b.tag=="2") && !a.approx && !b.approx)
          u=a.tag!=b.tag?"false":a.tag=="1"?eEq(a.i,b.i):eEq(a.b,b.b);
      } else u=stessoTipo(a,b);
      if (u=="false") return "false";      // un argomento diverso basta
      if (u.empty()) ignoto=true;
      else ok=eAnd(ok,u);
    }
    return ignoto?"":ok;
  }

  // il valore v scritto in uno slot dichiarato con l'istanziazione x.istTempl[x.istArgs]: con -c il
  // valore e' nil (se lo slot non ha !) o un'istanza di una classe che deriva da quella (o vi si
  // conforma). L'obbligo "type of <nome>" c'e' quando v e' nil o un'istanza di un'istanziazione
  // nota: costruita qui (esatta) o letta da uno slot dichiarato (istDich), che per
  // checkIstanziazioni ha quell'unica istanziazione del template, quindi e' la stessa classe solo
  // con gli stessi argomenti. Un valore qualsiasi non ne da' (come prima). Dopo un errore certo lo
  // slot ha un valore qualsiasi del suo tipo
  Val valoreModello(const string& nome,const Var& x,const Val& v){
    Val r=v; r.elementi.reset();
    if (!x.istArgs) return r;
    bool ist=v.istArgs && !v.istTipo;
    if (!ist && !(v.tag=="0" && x.istNonNil)) return r;
    string nilOk=x.istNonNil?"false":"true";
    string stessa;
    bool ignoto=false;
    if (ist) {
      if (v.istTempl!=x.istTempl) { if (v.istDich) ignoto=true; else stessa="false"; }
      else {
        stessa=stessaIstanziazione(x.istTempl,x.istArgs,v.istArgs);
        if (stessa.empty()) ignoto=true;
      }
    }
    if (ignoto) stessa=C().nuovo("Bool","b");
    string eNil=tagE(v,0);
    string ok=eOr(eAnd(eNil,nilOk),eAnd(eNot(eNil),ist?stessa:"false"));
    bool approx=ignoto || v.approx;
    if (ok=="false") approx=false;           // sbagliato qualunque sia il valore
    string atteso=istanzaMsg(x.istTempl,x.istArgs);
    tipiInizio(atteso.empty() || !x.istNonNil?atteso:atteso+"!",v);
    obbligo("type of "+nome,ok,eNot(ok),true,approx);
    tipiFine();
    if (erroreCerto) return valoreDichiarato(x,true);
    return r;
  }

  // conValore: VAR_STORE (controlla il tipo); senza, VAR: lo slot e' nil e nessuno lo controlla
  void dichiara(const string& n,Ty t,const string& cls,const PTipo& ts,const Val& v,bool conValore,const Val* tipoIst=nullptr){
    Var x; x.t=t; x.tv=conValore?t:conNil(t); x.cls=cls; x.ts=ts;
    if (tipoIst) { x.modello=true; x.istTempl=tipoIst->istTempl; x.istArgs=tipoIst->istArgs; x.istNonNil=tipoIst->istNonNil; }
    if (x.modello) x.v=conValore?valoreModello(n,x,v):v;
    else {
      bool certo=conValore && controllaTipo(n,t,cls,ts,v);
      x.v=certo?nuovoVar(x,t):adattaS(x,v);
      if (conValore) segnaClasse(x);
    }
    st.vars[n]=x;
    if (!funzione) {
      tipiModulo[n]=t;
      if (!cls.empty()) clsModulo[n]=cls; else clsModulo.erase(n);
      if (ts) tsModulo[n]=ts; else tsModulo.erase(n);
      if (x.modello) istModulo[n]={x.istTempl,argomentiPortabili(x.istArgs),x.istNonNil}; else istModulo.erase(n);
      auto p=valoriModulo.find(n);
      valoriModulo[n]=p==valoriModulo.end()?x.tv:(p->second==x.tv?x.tv:conNil(x.tv));
    }
  }

  // ---- operazioni

  // + - * fra interi, o un valore opaco se un operando non e' un intero
  // ---- change attributi-verify (D1): gli operatori sui generi di base. Un valore opaco con di
  // "#float", "#str"... ha, quando la sua etichetta e' 3, quel genere; con di un altro genere o una
  // classe non e' nessuno di questi; con di vuoto non si sa (noto false)
  static bool genereNoto(const Val& v){ return !v.opaco || !v.di.empty(); }
  string g3(const Val& v,const char* g){
    if (!v.opaco) return "false";
    if (v.di==g) return tagE(v,3);
    return "false";
  }
  string numero(const Val& v){ return eOr(tagE(v,1),g3(v,"#float")); }
  string unData(const Val& v){ return eOr(g3(v,"#date"),g3(v,"#datetime")); }
  // l'operando e' definito per l'interprete (basetypes.cpp, check_int/to_float/check_str e i
  // confronti delle date); anche le combinazioni di interi e booleani di prima
  string okAritmetica(int code,const Val& a,const Val& b){
    string interi=eAnd(tagE(a,1),tagE(b,1));
    if (code==P_IDIV) return interi;
    string ok=eOr(interi,eAnd(eAnd(numero(a),numero(b)),eOr(g3(a,"#float"),g3(b,"#float"))));
    if (code==P_PLUS) ok=eOr(ok,eAnd(g3(a,"#str"),g3(b,"#str")));
    return ok;
  }
  string okConfronto(const Val& a,const Val& b){
    string ok=eAnd(numero(a),numero(b));
    ok=eOr(ok,eAnd(g3(a,"#str"),g3(b,"#str")));
    ok=eOr(ok,eAnd(unData(a),unData(b)));
    ok=eOr(ok,eAnd(g3(a,"#clocktime"),g3(b,"#clocktime")));
    return ok;
  }
  // il genere del risultato con etichetta 3 di un'operazione definita: #float, #str o "" se puo'
  // essere l'uno o l'altro (o se un operando non e' noto)
  string genereRisultato(int code,const Val& a,const Val& b){
    // change attributi-importati: una stringa piu' un valore sconosciuto e' una stringa, o un errore
    if (code==P_PLUS && ((g3(a,"#str")!="false" && !genereNoto(b)) || (g3(b,"#str")!="false" && !genereNoto(a)))) return "#str";
    if (!genereNoto(a) || !genereNoto(b)) return "";
    bool f=g3(a,"#float")!="false" || g3(b,"#float")!="false";
    bool st=code==P_PLUS && g3(a,"#str")!="false" && g3(b,"#str")!="false";
    if (f && !st) return "#float";
    if (st && !f) return "#str";
    return "";
  }

  // a / b (change divisione-float): il risultato e' sempre un float, anche fra due int
  Val divisione(const Val& a,const Val& b){
    string entrambi=eAnd(tagE(a,1),tagE(b,1));
    if ((a.opaco && !a.di.empty()) || (b.opaco && !b.di.empty())) entrambi="false";
    string cattivo=eOr(eOr(tagE(a,0),tagE(a,2)),eAnd(tagE(a,1),eOr(tagE(b,0),tagE(b,2))));
    bool approx=a.approx || b.approx || a.opaco || b.opaco;
    string okOp=okAritmetica(P_FDIV,a,b);
    if (genereNoto(a) && genereNoto(b)) { cattivo=eNot(okOp); approx=a.approx || b.approx; }
    operando(okOp,cattivo,approx);
    obbligo("division by zero",eOr(eNot(entrambi),eNot(eEq(b.i,"0"))),eAnd(entrambi,eEq(b.i,"0")),false,approx);
    Val v=vOpacoDi("#float");
    v.approx=approx;
    return v;
  }

  Val aritmetica(int code,const Val& a,const Val& b){
    bool approx=a.approx || b.approx || a.opaco || b.opaco;
    string entrambi=eAnd(tagE(a,1),tagE(b,1));
    // un valore di un genere o di una classe (nil o un oggetto) non e' mai un int: nessun overflow
    if ((a.opaco && !a.di.empty()) || (b.opaco && !b.di.empty())) entrambi="false";
    string cattivo=eOr(eOr(tagE(a,0),tagE(a,2)),eAnd(tagE(a,1),eOr(tagE(b,0),tagE(b,2))));
    bool noti=genereNoto(a) && genereNoto(b);
    string okOp=okAritmetica(code,a,b);
    // con i generi noti l'errore e' certo quando l'operazione non e' definita, e l'approssimazione e'
    // solo quella dei valori (un float opaco e' comunque un float)
    if (noti) { cattivo=eNot(okOp); approx=a.approx || b.approx; }
    if (code==P_PLUS || code==P_MINUS || code==P_MULT || code==P_IDIV || code==P_MOD)
      operando(okOp,cattivo,approx);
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
    string g=v.opaco?genereRisultato(code,a,b):"";
    if (!g.empty()) { v.di=g; v.esatta=true; v.id=nuovaIdentita(); }
    else if (v.opaco) v.approx=true;
    return v;
  }

  Val confronto(int code,const Val& a,const Val& b){
    bool approx=a.approx || b.approx || a.opaco || b.opaco;
    string entrambi=eAnd(tagE(a,1),tagE(b,1));
    string cattivo=eOr(eOr(tagE(a,0),tagE(a,2)),eAnd(tagE(a,1),eOr(tagE(b,0),tagE(b,2))));
    string okOp=okConfronto(a,b);
    if (genereNoto(a) && genereNoto(b)) { cattivo=eNot(okOp); approx=a.approx || b.approx; }
    operando(okOp,cattivo,approx);
    const char* op=code==P_LT?"<":code==P_LE?"<=":code==P_GT?">":">=";
    string fresco=a.opaco || b.opaco?C().nuovo("Bool","b"):"false";
    Val v=vBool(C().def("Bool",eIte(entrambi,eOp(op,a.i,b.i),fresco)),a.approx || b.approx || a.opaco || b.opaco);
    return v;
  }

  // = e <>: con un nil sono sempre definiti (change uguaglianza-nil); un int o un bool a sinistra
  // con un valore non nil di altro tipo e' un errore (un float a destra di un int no: sconosciuto)
  Val uguale(bool diverso,const Val& a,const Val& b){
    bool approx=a.approx || b.approx || a.opaco || b.opaco;
    bool approxOp=approx;     // l'obbligo operand; il risultato resta approssimato (fresco)
    string conNil=eOr(tagE(a,0),tagE(b,0));
    string ok=eOr(conNil,eOr(eAnd(tagE(a,1),tagE(b,1)),eAnd(tagE(a,2),tagE(b,2))));
    // un'istanza di una classe a sinistra si confronta con ogni valore: Eq o l'identita' (change
    // uguaglianza-istanze); un errore dentro Eq e' quello di una chiamata, che si assume non avvenga
    if (!a.di.empty() && a.di[0]!='#' && a.di[0]!='&' && a.di[0]!='@') ok=eOr(ok,tagE(a,3));
    // change attributi-verify: numeri fra loro (1 = 1.0), stringhe, date e datetime, clocktime; un
    // valore di un enum a sinistra (identita', mai un errore)
    ok=eOr(ok,okConfronto(a,b));
    if (a.di.compare(0,3,"#e:")==0) ok=eOr(ok,tagE(a,3));
    string cattivo=eOr(eAnd(tagE(a,1),tagE(b,2)),eAnd(tagE(a,2),eOr(tagE(b,1),tagE(b,3))));
    // con un operando di base a sinistra e uno di genere noto a destra, il resto e' un errore certo
    static const char* base[]={"#float","#str","#date","#datetime","#clocktime"};
    if (genereNoto(a) && genereNoto(b)) {
      string sx=eOr(tagE(a,1),tagE(a,2));
      for (const char* g:base) sx=eOr(sx,g3(a,g));
      cattivo=eOr(cattivo,eAnd(eAnd(sx,eNot(tagE(b,0))),eNot(ok)));
      approxOp=a.approx || b.approx;
    }
    operando(ok,cattivo,approxOp);
    string fresco=ugualiEnum(a,b);
    if (!fresco.empty()) approx=a.approx || b.approx;
    else fresco=a.opaco || b.opaco?C().nuovo("Bool","b"):"false";
    string r=eIte(conNil,eAnd(tagE(a,0),tagE(b,0)),
             eIte(eAnd(tagE(a,1),tagE(b,1)),eEq(a.i,b.i),
             eIte(eAnd(tagE(a,2),tagE(b,2)),eEq(a.b,b.b),fresco)));
    if (diverso) r=eNot(r);
    return vBool(C().def("Bool",r),approx);
  }

  // ---- chiamate (D5)

  // ---- i built-in (change argomenti-builtin-verify)

  // dopo la lettura di un nome: il simbolo di un import di un modulo nativo (non nascosto da un
  // nome della func) diventa il contenitore delle sue funzioni
  // un alias o un enum del modulo letto come tipo: mette il tipo sulla pila
  bool tipoDiModulo(const string& nome){
    if (classiModulo.count(nome)) return false;
    if (enumModulo.count(nome)) { Val t=vTipo(T_OTHER); t.di="#e:"+nome; push(t); return true; }
    if (!aliasModulo.count(nome)) return false;
    TipoD d;
    if (!risolviAlias(nome,d)) { push(vTipo(T_UNK)); return true; }
    Val t=vTipo(d.t); t.di=d.cls; t.tipoS=d.s;
    push(t);
    return true;
  }

  // la collezione di un for each e' iterabile (nuovoIter: array, dict, tupla, un enum come tipo):
  // un termine; g il genere (a d t e, ? se ignoto)
  string iterabile(const Val& c,bool& approx,char& g){
    g='?';
    approx|=c.approx;
    if (c.tipo) {
      if (c.di.compare(0,3,"#e:")==0) { g='e'; return "true"; }
      return "false";
    }
    string t3=c.opaco?tagE(c,3):"false";
    if (t3=="false") return "false";
    if (c.di=="#array") { g='a'; return t3; }
    if (c.di=="#dict") { g='d'; return t3; }
    if (c.di=="#tuple") { g='t'; return t3; }
    if (c.di=="#generator") { g='g'; return t3; }
    if (c.di=="#channel") { g='c'; return t3; }            // change canali: aspettare non esegue codice
    if (c.di=="#zip") { g='f'; return eAnd(t3,modoFile(c,2,approx)); }     // change modulo-zip: aperto in lettura
    // change iterable: le righe di un file o di un canale, aperto in lettura quando il ciclo comincia; un'istanza di una classe
    // che dichiara Iterable. Una che non la dichiara puo' essere di una derivata che si', se non e' esatta
    if (c.di=="#file" || c.di=="#memfile" || c.di=="#pipe") { g='r'; return eAnd(t3,modoFile(c,2,approx)); }
    if (!c.di.empty()) {
      if (c.di[0]=='#') return "false";     // un altro genere
      bool fine=false;
      int r=iterabileClasse(c.di,fine);
      if (r==0 && (c.esatta || c.di[0]=='&' || c.di[0]=='@')) return "false";
      if (r==1) { g='i'; return fine?t3:eAnd(t3,C().nuovo("Bool","b")); }
    }
    return eAnd(t3,C().nuovo("Bool","b"));
  }
  // i valori dell'enum e (del modulo, o q.e di un modulo letto: change moduli-verify)
  static bool valoriEnum(const string& e,decltype(enumModulo)::mapped_type& out){
    string loc;
    Modulo* q=moduloDiNome(e,loc);
    if (q) { InModulo g(q); auto it=enumModulo.find(loc); if (it==enumModulo.end()) return false; out=it->second; return true; }
    auto it=enumModulo.find(e);
    if (it==enumModulo.end()) return false;
    out=it->second;
    return true;
  }
  // la lunghezza di un letterale appena costruito, di un enum (i suoi valori), -1 se non si sa
  int lunghezzaNota(const Val& c){
    if (c.tipo && c.di.compare(0,3,"#e:")==0) {
      decltype(enumModulo)::mapped_type vals;
      return valoriEnum(c.di.substr(3),vals)?(int)vals.size():-1;
    }
    if (c.elementi && (c.di=="#array" || c.di=="#dict" || c.di=="#tuple")) return (int)c.elementi->size();
    return -1;
  }

  // change nomi-membri-verify: o.x / o.x := v / C.x su una classe del modulo
  void controllaMembro(const Val& r,const string& n,bool scrittura){
    bool classe=!r.classe.empty();
    const string& cls=classe?r.classe:r.di;
    if (cls.empty() || cls[0]=='#' || cls[0]=='@' || cls[0]=='&') return;
    string msg;
    int e=esitoMembro(cls,n,scrittura,!classe,msg);
    // change interfaccia-esposta: chi implementa la classe puo' non averli
    if (e==1 && !classe && (n=="Init" || n=="Done") && forseConforme(r)) e=3;
    if (e<0 || e==1) return;
    string nome="member "+n+" of "+cls;
    bool prima=erroreCerto;
    if (e==0 || classe || r.esatta) obbligo(nome,"false","true",true,st.approx);
    else obbligo(nome,C().nuovo("Bool","b"),"false",false,true);
    erroreCerto|=prima;
  }

  void simboloNativo(const string& nome){
    if (!nativiImportati.count(nome)) return;
    // in un metodo solo se la classe blocca il nome: nessun membro della gerarchia lo nasconde
    if (u && ((u->metodo && !classeBloccaNome(u->classe,nome)) || u->nomiDichiarati.count(nome))) return;
    cima().nativo=nome;
  }

  // LOADX n su un contenitore noto (builtin, un modulo nativo) o su un valore di un genere con
  // metodi: il callee di una chiamata modellata. false: LOADX come prima
  bool caricaBuiltin(const string& n,int k){
    Val& r=cima();
    string cont=r.nativo;
    bool metodo=false;
    if (cont.empty()) {
      static const map<string,string> generi={{"#str","str"},{"#array","array"},{"#dict","dict"},
        {"#tuple","tuple"},{"#date","date"},{"#datetime","datetime"},{"#clocktime","clocktime"},
        {"#generator","generator"},{"#thread","thread"},{"#channel","channel"},{"#file","File"},{"#memfile","MemFile"},{"#socket","Socket"},{"#zip","Zip"},{"#pipe","Pipe"},{"#server","Server"}};
      // change modulo-ipc: leggere un metodo di un Proxy non esegue niente; la sua chiamata si', ed e' opaca
      if (r.di=="#proxy" && !r.tipo && n!="Print") { Val f=pop(); assumi(tagE(f,3)); push(vOpaco()); return true; }
      auto g=generi.find(r.di);
      if (g==generi.end() || r.tipo) return false;
      cont=g->second; metodo=true;
      if (cont=="MemFile" && !indiceBI.count({cont,n})) cont="File";
      // change istruzione-state: f.Opened, l'accessore
      if ((cont=="File" || cont=="Socket" || cont=="Zip" || cont=="Pipe") && statoFile(n,cont=="Socket")>=0) {
        Val f=pop();
        assumi(tagE(f,3));
        bool ap=false;
        string c=modoFile(f,statoFile(n,cont=="Socket"),ap);
        push(vBool(c,ap));
        return true;
      }
    }
    // change istruzione-state: file.File, il tipo
    if (string g=genereFile(cont,n);!g.empty()) {
      pop();
      Val t=vTipo(T_OTHER); t.di=g;
      push(t);
      return true;
    }
    if (auto t=costantiTestoBI.find({cont,n});t!=costantiTestoBI.end()) {
      pop();
      Val v=vOpacoDi("#str"); v.haTesto=true; v.testo=t->second;
      push(v);
      return true;
    }
    if (costantiSistemaBI.count({cont,n})) {
      pop();
      Val v=vOpacoDi("#str"); v.approx=true;
      push(v);
      return true;
    }
    if (costantiBI.count({cont,n})) {
      pop();
      Val v=nuovoDi(C(),T_OTHERN,false); v.di="#float"; v.esatta=true;
      push(v);
      return true;
    }
    auto it=indiceBI.find({cont,n});
    if (it==indiceBI.end()) return false;
    if (prg[k].write003 && (cont=="File" || cont=="Socket")) it=indiceBI.find({cont,n+"@0.0.3"});
    Val ric=pop();
    if (metodo) assumi(tagE(ric,3));     // nil, un int, un bool: errore a runtime, che si assume non avvenga
    Val v=vOpaco(); v.bi=it->second;
    if (cont=="array" && ric.elementi) v.lunRic=(int)ric.elementi->size();
    if (cont=="generator") { v.genInf=sempreAperto(k,ric); v.ric=make_shared<Val>(ric); }     // qui genInf: certamente aperto
    if (cont=="thread" || cont=="channel" || cont=="array" || cont=="dict" || cont=="tuple" || cont=="File" || cont=="MemFile" || cont=="Socket" || cont=="Zip" || cont=="Pipe" || cont=="Server") v.ric=make_shared<Val>(ric);
    push(v);
    return true;
  }

  // l'argomento v e' accettato dal parametro di tipo t (le regole di builtinArgs: adattaTipo e
  // tipoCompatibile, sempre)
  string accettaBI(const string& t,const Val& v,bool& approx){
    approx|=v.approx;
    if (t=="any") return "true";
    if (t=="any!") return eNot(tagE(v,0));
    bool nn=t.back()=='!';
    string b=nn?t.substr(0,t.size()-1):t;
    TipoS T;
    if (b=="int") T.t=nn?T_INTN:T_INT;
    else if (b=="bool") T.t=nn?T_BOOLN:T_BOOL;
    else if (b=="int|float") { T.t=nn?T_OTHERN:T_OTHER; T.cls="#float"; }   // #float accetta anche un int
    else if (b=="str" || b=="float" || b=="date" || b=="datetime" || b=="clocktime") { T.t=nn?T_OTHERN:T_OTHER; T.cls="#"+b; }
    else if (b=="array[str]") {                             // change modulo-zip
      T.t=nn?T_OTHERN:T_OTHER; T.cls="#array";
      TipoS e; e.t=T_OTHER; e.cls="#str"; T.args.push_back(e);
    }
    else if (b=="array[thread]") {                         // change thread-a-turno
      T.t=nn?T_OTHERN:T_OTHER; T.cls="#array";
      TipoS e; e.t=T_OTHER; e.cls="#thread"; T.args.push_back(e);
    }
    else if (b=="str|array[str]") {                         // change modulo-os: il comando di os.Exec
      bool a1=false,a2=false;
      string s=accettaBI("str!",v,a1), l=accettaBI("array[str]!",v,a2);
      if (s=="true" || l=="true") return "true";
      approx|=a1 || a2;
      return eOr(s,l);
    }
    else if (b=="Pipe|File") {
      T.t=T_OTHER; T.cls="#pipe";
      TipoS F=T; F.cls="#file";
      bool a1=false,a2=false;
      string p=entra(T,v,a1), f=entra(F,v,a2);
      if (p=="true" || f=="true") return "true";
      approx|=a1 || a2;
      return eOr(p,f);
    }
    else return ignoto(approx);
    return entra(T,v,approx);
  }

  // ---- change numeri-dal-testo

  // IntVal, FloatVal, Val: il numero, o fallback (nil se non passato), che non e' mai nil se fallback non lo e'
  Val numeroDalTesto(const string& n,const vector<Val>& arg){
    string fNil=arg.size()<2?"true":tagE(arg[1],0);
    if (n=="Val") {
      Val r=nuovoDi(C(),T_ANY,true);
      bool numero=arg.size()<2 || !arg[1].opaco || arg[1].di=="#float";
      if (numero) { r.di="#float"; r.esatta=true; }
      if (numero && (arg.size()<2 || eOr(tagE(arg[1],1),tagE(arg[1],3))=="true")) C().assioma(eNot(tagE(r,2)));
      C().assioma(eOr(fNil,eNot(tagE(r,0))));
      return r;
    }
    if (n=="IntVal") {
      Val r=nuovoDi(C(),fNil=="false"?T_INTN:T_INT,true);
      if (fNil!="false") C().assioma(eOr(fNil,eNot(tagE(r,0))));
      return r;
    }
    Val r;
    if (fNil=="false") r=vOpacoDi("#float");
    else {
      r=nuovoDi(C(),T_OTHER,true);
      r.di="#float"; r.esatta=true;
      C().assioma(eOr(tagE(r,0),tagE(r,3)));
      C().assioma(eOr(fNil,eNot(tagE(r,0))));
    }
    r.approx=true;
    return r;
  }

  // Max e Min: il valore esatto fra int, altrimenti uno dei valori
  Val estremo(bool massimo,const vector<Val>& arg){
    if (arg.empty()) return vNil();
    bool interi=true, noti=true, numeri=true;
    string tuttiNil="true";
    for (const Val& v:arg) {
      if (tagE(v,1)!="true") interi=false;
      if (!genereNoto(v) || v.tipo) noti=false;
      if (eOr(eOr(tagE(v,0),numero(v)),"false")!="true") numeri=false;
      tuttiNil=eAnd(tuttiNil,tagE(v,0));
    }
    // due valori vicini certamente non nil e non confrontabili: l'errore di <
    if (noti) for (size_t k=1;k<arg.size();k++) {
      const Val &a=arg[k-1],&b=arg[k];
      if (tagE(a,0)=="false" && tagE(b,0)=="false" && okConfronto(a,b)=="false") { operando("false","true",false); break; }
    }
    if (interi) {
      Val r=arg[0];
      for (size_t k=1;k<arg.size();k++) {
        const string& x=arg[k].i;
        r.i=C().def("Int",eIte(massimo?eOp("<",r.i,x):eOp("<",x,r.i),x,r.i));
        r.approx|=arg[k].approx;
      }
      return r;
    }
    Val r=nuovoDi(C(),T_ANY,true);
    if (numeri) { r.di="#float"; r.esatta=true; C().assioma(eNot(tagE(r,2))); }
    C().assioma(eEq(tagE(r,0),tuttiNil));
    return r;
  }

  // il risultato di un built-in: un valore qualunque del tipo dichiarato (approssimato: non e' il
  // valore vero), nil solo per any e file.Open
  Val risultatoBI(const FirmaBI& f){
    if (!f.func) return vNil();
    const string& t=f.ris;
    if (t=="int") return nuovoDi(C(),f.risNil?T_INT:T_INTN,true);
    if (t=="bool") return nuovoDi(C(),f.risNil?T_BOOL:T_BOOLN,true);
    if (t=="str" || t=="float" || t=="date" || t=="datetime" || t=="clocktime") {
      Val v=nuovoDi(C(),f.risNil?T_OTHER:T_OTHERN,true); v.di="#"+t; v.esatta=true;
      if (f.risNil) C().assioma(eOr(tagE(v,0),tagE(v,3)));     // Socket.Recv, param.Val...: il testo o nil
      return v;
    }
    if (t=="int|float") {
      // un int o un float
      Val v=nuovoDi(C(),T_ANY,true);
      C().assioma(eOr(tagE(v,1),tagE(v,3)));
      v.di="#float"; v.esatta=true;
      return v;
    }
    if (t=="array[str]" || t=="array[any]") {
      Val v=nuovoDi(C(),T_OTHERN,true); v.di="#array"; v.esatta=true;
      TipoS a; a.t=T_OTHERN; a.cls="#array";      // marcato array[str]/array[any], mai nil
      TipoS e; if (t=="array[str]") { e.t=T_OTHER; e.cls="#str"; } else e.t=T_ANY;
      a.args.push_back(e);
      v.dich=make_shared<const TipoS>(a);
      v.marchioEsatto=true;                       // change contenitori-verify: un array nuovo
      nuovoOggetto(v);
      return v;
    }
    if (t=="dict[str]") {                                  // change modulo-os: SystemInfo
      Val v=nuovoDi(C(),T_OTHERN,true); v.di="#dict"; v.esatta=true;
      TipoS a; a.t=T_OTHERN; a.cls="#dict";
      TipoS e; e.t=T_OTHER; e.cls="#str";
      a.args.push_back(e);
      v.dich=make_shared<const TipoS>(a);
      v.marchioEsatto=true;
      nuovoOggetto(v);
      return v;
    }
    if (t=="File") { Val v=nuovoDi(C(),T_OTHER,true); v.di="#file"; v.esatta=true; return v; }     // o nil
    if (t=="Server" || t=="Proxy") { Val v=nuovoDi(C(),T_OTHER,true); v.di=t=="Server"?"#server":"#proxy"; v.esatta=true; return v; }
    if (t=="Zip") { Val v=nuovoDi(C(),T_OTHER,true); v.di="#zip"; v.esatta=true; return v; }        // o nil
    if (t=="Socket") { Val v=nuovoDi(C(),T_OTHER,true); v.di="#socket"; v.esatta=true; return v; }
    return nuovoDi(C(),T_ANY,true);
  }

  // change domini-builtin-verify: le condizioni che l'interprete controlla nel corpo dei built-in
  // (i throw di dominio di interpreter.cpp: ognuna lo cita). pre of <f> e overflow, dopo gli
  // obblighi argument (un argomento del tipo sbagliato, gia' segnalato, non conta: la condizione
  // vale solo per un int, o per un float quando lo dice). Una condizione su un valore che verify non
  // modella (la lunghezza di un array, una data, una stringa calcolata, un float) ha un booleano
  // nuovo in ok e in cattivo solo cio' che fallisce certamente: refuted solo se l'errore e' certo
  string condInt(const Val& v,const string& c){ return eOr(eNot(tagE(v,1)),c); }   // nil, float: non qui
  string ignotoSe(const string& c){ return c=="false"?"true":eOr(eNot(c),C().nuovo("Bool","b")); }
  void preBI(const string& nome,const string& ok,const string& cattivo,bool approx){
    if (ok=="true") return;
    bool prima=erroreCerto;
    obbligo(nome,C().def("Bool",ok),cattivo=="true"||cattivo=="false"?cattivo:C().def("Bool",cattivo),false,approx,modo==M_UNITA);
    erroreCerto|=prima;
  }
  // una condizione su interi: ok = int -> c; i float (tag 3) quando ammessi danno un booleano nuovo
  void preIntBI(const string& nome,const vector<const Val*>& vs,const string& c,bool floatIgnoto,const char* tipoObbl=nullptr){
    string intero="true", fl="false";
    bool approx=false;
    for (const Val* v:vs) { intero=eAnd(intero,tagE(*v,1)); fl=eOr(fl,tagE(*v,3)); approx|=v->approx; }
    string ok=eOr(eNot(intero),c);
    if (floatIgnoto) ok=eAnd(ok,ignotoSe(fl));
    string cattivo=eAnd(intero,eNot(c));
    preBI(tipoObbl?tipoObbl:"pre of "+nome,ok,cattivo,approx);
  }
  // una stringa non vuota (find di At, text di Asc): decisa sul testo di una costante
  void preTestoBI(const string& nome,const Val& v,bool (*buono)(const string&)){
    if (!v.haTesto) { preBI("pre of "+nome,ignotoSe(tagE(v,3)),"false",v.approx); return; }
    bool b=buono(v.testo);
    preBI("pre of "+nome,b?"true":"false",b?"false":"true",v.approx);
  }
  static bool nonVuota(const string& t){ return !t.empty(); }
  static bool unSolo(const string& t){                // un carattere solo: un byte iniziale e le sue continuazioni
    if (t.empty()) return false;
    for (size_t i=1;i<t.size();i++) if (((unsigned char)t[i]&0xC0)!=0x80) return false;
    return true;
  }
  static bool unoStile(const string& t){ return t!=" " && unSolo(t); }
  static bool coloreBI(const string& t){              // terminale::colore
    static const set<string> C={"black","red","green","yellow","blue","magenta","cyan","white"};
    return C.count(t.compare(0,7,"bright-")==0?t.substr(7):t)>0;
  }
  static bool quadreChiuse(const string& p){          // formattaParti: "[" senza "]" e' un errore
    for (size_t i=0;i<p.size();i++) if (p[i]=='[') { size_t f=p.find(']',i+1); if (f==string::npos) return false; i=f; }
    return true;
  }
  static string fra(const string& lo,const string& x,const string& hi){ return eAnd(eOp("<=",lo,x),eOp("<=",x,hi)); }
  // dateValidaYmd: mese 1-12, giorno 1..giorni del mese (bisestile gregoriano); anno 0000-9999
  static string dataValida(const string& y,const string& m,const string& d){
    string bis=eAnd(eOp("=",eOp("mod",y,"4"),"0"),eOr(eNot(eOp("=",eOp("mod",y,"100"),"0")),eOp("=",eOp("mod",y,"400"),"0")));
    string dim=eIte(eOp("=",m,"2"),eIte(bis,"29","28"),
                    eIte(eOr(eOr(eOp("=",m,"4"),eOp("=",m,"6")),eOr(eOp("=",m,"9"),eOp("=",m,"11"))),"30","31"));
    return eAnd(eAnd(fra("0",y,"9999"),fra("1",m,"12")),fra("1",d,dim));
  }
  // oraValidaParti
  static string oraValida(const string& h,const string& mi,const string& se,const string& ms){
    return eAnd(eAnd(fra("0",h,"23"),fra("0",mi,"59")),eAnd(fra("0",se,"59"),fra("0",ms,"999")));
  }
  static string absE(const string& x){ return eIte(eOp(">=",x,"0"),x,"(- "+x+")"); }

  void condizioniBI(const FirmaBI& f,const string& nome,const vector<Val>& arg,const Val* ric){
    if (!st.vivo) return;
    const string& c=f.cont; const string& n=f.nome;
    Val zero=vInt("0");
    auto a=[&](size_t j)->const Val*{ return j<arg.size()?&arg[j]:nullptr; };
    // un parametro intero non passato: il suo default (0 per MakeDateTime/MakeClockTime, 1 per occurrence)
    vector<Val> def;
    auto ai=[&](size_t j,const char* d)->const Val*{
      if (j<arg.size()) return &arg[j];
      def.push_back(vInt(d)); return &def.back();
    };
    def.reserve(8);
    if ((c=="builtin" && (n=="At" || n=="RAt")) || (c=="str" && (n=="At" || n=="RAt"))) {
      // trovaOccorrenza: find cannot be empty, occurrence must be >= 1
      if (a(0)) preTestoBI(nome,*a(0),nonVuota);
      size_t jo=c=="builtin"?2:1;
      if (a(jo)) preIntBI(nome,{a(jo)},eOp(">=",a(jo)->i,"1"),false);
      return;
    }
    if (c=="builtin" && n=="Asc") { if (a(0)) preTestoBI(nome,*a(0),nonVuota); return; }   // Asc: empty string
    if (c=="builtin" && n=="Chr" && a(0)) {         // Chr: invalid code
      const string& x=a(0)->i;
      preIntBI(nome,{a(0)},eAnd(fra("0",x,"1114111"),eNot(fra("55296",x,"57343"))),false);
      return;
    }
    if (c=="str" && (n=="Left" || n=="Right") && a(0)) { preIntBI(nome,{a(0)},eOp(">=",a(0)->i,"0"),false); return; }   // nonNegativo
    if (c=="str" && n=="Substr") {
      if (a(0)) preIntBI(nome,{a(0)},eOp(">=",a(0)->i,"0"),false);
      if (a(1)) preIntBI(nome,{a(1)},eOp(">=",a(1)->i,"0"),false);
      return;
    }
    if (c=="builtin" && n=="MakeDate" && arg.size()>=3) {   // MakeDate: invalid date
      preIntBI(nome,{a(0),a(1),a(2)},dataValida(a(0)->i,a(1)->i,a(2)->i),false);
      return;
    }
    if (c=="builtin" && n=="MakeDateTime" && arg.size()>=3) {
      const Val *h=ai(3,"0"),*mi=ai(4,"0"),*se=ai(5,"0"),*ms=ai(6,"0");
      preIntBI(nome,{a(0),a(1),a(2),h,mi,se,ms},eAnd(dataValida(a(0)->i,a(1)->i,a(2)->i),oraValida(h->i,mi->i,se->i,ms->i)),false);
      return;
    }
    if (c=="builtin" && n=="MakeClockTime" && arg.size()>=1) {
      const Val *mi=ai(1,"0"),*se=ai(2,"0"),*ms=ai(3,"0");
      preIntBI(nome,{a(0),mi,se,ms},oraValida(a(0)->i,mi->i,se->i,ms->i),false);
      return;
    }
    if ((c=="date" || c=="datetime" || c=="clocktime") && n=="Format" && a(0)) {   // Format: unclosed [
      if (!a(0)->haTesto) { preBI("pre of "+nome,ignotoSe(tagE(*a(0),3)),"false",a(0)->approx); return; }
      preTestoBI(nome,*a(0),quadreChiuse);
      return;
    }
    if ((c=="date" || c=="datetime") && n.compare(0,3,"Add")==0 && a(0)) {
      // spostamentoAmmesso (LIM_GIORNI 3.700.000, LIM_MESI = /28, LIM_ANNI = /12), poi nuovaData /
      // nuovoIstante: fuori da 0000-9999, che dipende dalla data (non modellata)
      static const map<string,string> limiti={{"AddDays","3700000"},{"AddMonths","132142"},{"AddYears","11011"},
        {"AddHours","88800000"},{"AddMinutes","5328000000"},{"AddSeconds","319680000000"},{"AddMilliseconds","319680000000000"}};
      auto l=limiti.find(n);
      if (l==limiti.end()) return;
      string entro=eOp("<=",absE(a(0)->i),l->second);
      string intero=tagE(*a(0),1);
      preBI("pre of "+nome,eOr(eNot(intero),eAnd(entro,C().nuovo("Bool","b"))),eAnd(intero,eNot(entro)),a(0)->approx);
      return;
    }
    if (c=="array" && (n=="Insert" || n=="Remove") && a(0)) {   // index out of range
      // change indici-chiavi-verify: la lunghezza del ricevente alla chiamata (lunghezza())
      Lun L=ric?lunghezza(*ric):Lun{nuovaLun(),false};
      const string& i=a(0)->i;
      string entro=eAnd(eOp(">=",i,"0"),n=="Insert"?eOp("<=",i,L.t):eOp("<",i,L.t));
      string intero=tagE(*a(0),1);
      // la lunghezza nota (un letterale, un ingresso): l'errore e' certo fuori; ignota: solo un indice negativo
      preBI("pre of "+nome,eOr(eNot(intero),entro),eAnd(intero,L.esatta?eNot(entro):eOp("<",i,"0")),a(0)->approx);
      return;
    }
    if (c=="dict" && n=="Remove") { preBI("pre of "+nome,C().nuovo("Bool","b"),"false",false); return; }   // key not found
    if (c=="ipc" && n=="Register" && a(3)) {                 // change ipc-multithread
      string conN=a(4)?eNot(tagE(*a(4),0)):"false";
      string vero=eAnd(tagE(*a(3),2),a(3)->b), falso=eAnd(tagE(*a(3),2),eNot(a(3)->b)), nei=eOr(conN,vero);
      if (nei=="false") return;
      string numeri=eOr(eNot(conN),eAnd(eOp(">=",a(4)?a(4)->i:"1","1"),eNot(falso)));
      int k=congelo(*a(1));
      string libero=eNot(nei);
      preBI("pre of "+nome,eAnd(numeri,k==1?"true":k==2?libero:eOr(libero,C().nuovo("Bool","b"))),
            k==2?eOr(eNot(numeri),nei):eNot(numeri),a(3)->approx || (a(4) && a(4)->approx));
      return;
    }
    if (c=="time" && n=="Sleep" && a(0)) { preIntBI(nome,{a(0)},eOp(">=",a(0)->i,"0"),false); return; }   // change modulo-time
    if (c=="term") {                                       // change modulo-term: Key, Fit, Style
      if (n=="Key" && a(0)) preIntBI(nome,{a(0)},eOp(">=",a(0)->i,"0"),false);
      if (n=="Fit" && a(1)) preIntBI(nome,{a(1)},fra("0",a(1)->i,"1000000"),false);
      // il nome di uno stile e il riempimento: un carattere solo. Le colonne di uno non ASCII qui non si sanno
      const Val* u=n=="Style"?a(0):n=="Fit"?a(2):nullptr;
      if (u && (!u->haTesto || (n=="Fit" && u->testo.size()>1 && unSolo(u->testo)))) preBI("pre of "+nome,ignotoSe(tagE(*u,3)),"false",u->approx);
      else if (u) preTestoBI(nome,*u,n=="Fit"?unSolo:unoStile);
      if (n=="Style") for (size_t j=1;j<3;j++) if (a(j)) {
        if (a(j)->haTesto) preTestoBI(nome,*a(j),coloreBI);
        else preBI("pre of "+nome,ignotoSe(tagE(*a(j),3)),"false",a(j)->approx);
      }
      return;
    }
    if (c!="math") return;
    // math: un int e' promosso a float (mathReale: nan da argomenti non nan e' un errore)
    const Val* x=a(0);
    if (!x) return;
    const string& xi=x->i;
    if (n=="Sqrt" || n=="Ln" || n=="Log2") { preIntBI(nome,{x},eOp(">=",xi,"0"),true); return; }
    if (n=="Log") {
      if (!a(1)) { preIntBI(nome,{x},eOp(">=",xi,"0"),true); return; }
      const string& b=a(1)->i;
      string c2=eAnd(eAnd(eOp(">=",xi,"0"),eOp(">=",b,"0")),
                     eNot(eOr(eAnd(eOp("=",xi,"1"),eOp("=",b,"1")),eAnd(eOp("=",xi,"0"),eOp("=",b,"0")))));
      preIntBI(nome,{x,a(1)},c2,true);
      return;
    }
    if (n=="Arcsin" || n=="Arccos" || n=="ArcSin" || n=="ArcCos") { preIntBI(nome,{x},fra("(- 1)",xi,"1"),true); return; }
    if (n=="Rand") { preIntBI(nome,{x},eOp(">=",xi,"1"),false); return; }
    if (n=="Round" && a(1)) {                      // con digits un float, senza errori
      preBI("pre of "+nome,ignotoSe(eAnd(tagE(*x,3),tagE(*a(1),0))),"false",x->approx || a(1)->approx);
      return;
    }
    // Sin/Cos/Tan di inf, Floor/Ceil/Round/Trunc/Sign di nan, inf o fuori da int64: solo i float
    if (n=="Sin" || n=="Cos" || n=="Tan" || n=="Floor" || n=="Ceil" || n=="Round" || n=="Trunc" || n=="Sign") {
      preBI("pre of "+nome,ignotoSe(tagE(*x,3)),"false",x->approx);
      return;
    }
    if (n=="Clamp" && a(1) && a(2)) {              // Clamp: low is greater than high (int o float)
      preIntBI(nome,{a(1),a(2)},eOp("<=",a(1)->i,a(2)->i),true);
      return;
    }
    // gli int che traboccano (erroreTrabocco): overflow come per gli operatori
    if (n=="Abs") { preIntBI(nome,{x},eNot(eOp("=",xi,MINIMO)),false,"overflow"); return; }
    if (n=="Sqr") { preIntBI(nome,{x},nelRange(eOp("*",xi,xi)),false,"overflow"); return; }
    if (n=="Gcd" && a(1)) {                        // 2^63 solo con INT_MIN e 0 o INT_MIN
      const string& y=a(1)->i;
      string m1=eOp("=",xi,MINIMO), m2=eOp("=",y,MINIMO);
      string c2=eNot(eOr(eAnd(m1,eOr(eOp("=",y,"0"),m2)),eAnd(m2,eOp("=",xi,"0"))));
      preIntBI(nome,{x,a(1)},c2,false,"overflow");
      return;
    }
    if (n=="Lcm" && a(1)) {                        // sicuro se |a*b| sta in un int, altrimenti non si sa
      string p=absE(eOp("*",xi,a(1)->i));
      preBI("overflow",ignotoSe(eNot(eOp("<=",p,MASSIMO))),"false",x->approx || a(1)->approx);
      return;
    }
    // change math-vecchio-cpl: fra int Power e' sempre definita, Root no se la base e' negativa e 1/exponent non e' intero
    if (n=="Power" && a(1)) { preIntBI(nome,{x,a(1)},"true",true); return; }
    if (n=="Root" && a(1)) { preIntBI(nome,{x,a(1)},eOr(eOp(">=",xi,"0"),fra("(- 1)",a(1)->i,"1")),true); return; }
    if (n=="Pow" && a(1)) {
      const Val* e=a(1);
      string tutti=eAnd(tagE(*x,1),tagE(*e,1));
      // base e esponente int, esponente >= 0: il prodotto ripetuto (esponente costante fino a 8),
      // altrimenti non si sa; con un float (o un esponente negativo) il risultato e' un float:
      // nan per una base negativa e un esponente non intero
      long long k=-1;
      if (atomico(e->i) && e->i.find_first_not_of("0123456789")==string::npos && e->i.size()<3) k=stoll(e->i);
      if (k>=0 && k<=8) {
        string prod="1";
        for (long long q=0;q<k;q++) prod=q==0?xi:eOp("*",prod,xi);
        preBI("overflow",eOr(eNot(tutti),nelRange(prod)),eAnd(tutti,eNot(nelRange(prod))),x->approx || e->approx);
      } else preBI("overflow",ignotoSe(eAnd(tutti,eOp(">=",e->i,"0"))),"false",x->approx || e->approx);
      preBI("pre of "+nome,ignotoSe(eOr(tagE(*x,3),tagE(*e,3))),"false",x->approx || e->approx);
      return;
    }
  }

  // change argomenti-nome-verify: una chiamata a un built-in con argomenti per nome (o con @, sempre un
  // errore): l'abbinamento di builtinArgs, poi gli obblighi di sempre con gli argomenti nell'ordine dei
  // parametri (un default saltato vale il suo letterale). Un errore di abbinamento (anche troppi
  // argomenti posizionali) e' l'obbligo certo arguments of f, e la chiamata resta opaca
  bool genAperto=false;                  // change generatori: il ricevente del metodo chiamato e' certamente aperto
  void chiamataBuiltinPerNome(const FirmaBI& f,const vector<Val>& raw,const Val* ric){
    string nome=f.cont=="builtin"?f.nome:f.cont+"."+f.nome;
    bool perNome=false;
    for (const Val& v:raw) if (!v.nomeArg.empty() || !v.rif.empty()) perNome=true;
    // change modulo-zip: ExtractFile senza crc32 e' una chiamata come le altre; con @c cambia solo quella variabile
    if (f.conRif && f.cont=="Zip") {
      size_t valori=0;
      bool rif=false;
      for (const Val& a:raw) { if (a.nomeArg.empty()) valori++; rif|=!a.rif.empty() || a.nomeArg=="crc32"; }
      if (!rif && valori<f.parms.size()) {
        FirmaBI g=f;
        g.parms.pop_back(); g.conRif=false;
        chiamataBuiltinPerNome(g,raw,ric);
        return;
      }
    }
    if (f.conRif) {
      if (f.cont=="File" || f.cont=="Zip") condizioneFile(f,nome,raw,ric);
      bool note=f.cont=="Zip";
      for (const Val& a:raw) if (!a.rif.empty() && !st.vars.count(a.rif)) note=false;
      if (note && ric) scrivo(ric->radice);
      for (const Val& a:raw) if (!a.rif.empty()) {
        auto it=st.vars.find(a.rif);
        if (it!=st.vars.end() && !it->second.cost) it->second.v=nuovoDi(C(),it->second.tv,true);
      }
      if (!note) { Muto m; effetti(); }
      push(risultatoBI(f));
      return;
    }
    string errore;
    Legame L;
    bool conVA=!f.parms.empty() && f.parms.back().va;
    if (!perNome) {
      if (raw.size()>f.parms.size() && !conVA) errore="too many parameters calling "+f.nome;
    } else {
      vector<string> nomi;
      for (const ParBI& p:f.parms) nomi.push_back(p.nome);
      errore=abbina(nomi,{},conVA?(int)nomi.size()-1:-1,-1,raw,f.nome,L);
    }
    if (!errore.empty()) {
      if (errore=="?") interrompi("NAMEDPARM");
      obbligoFisso("arguments of "+nome,0,errore);
      for (const Val& a:raw) if (!a.rif.empty()) {
        auto it=st.vars.find(a.rif);
        if (it!=st.vars.end() && !it->second.cost) it->second.v=nuovoDi(C(),it->second.tv,true);
      }
      { Muto m; effetti(); }
      push(risultatoBI(f));
      return;
    }
    if (!perNome) { chiamataBuiltin(f,raw,ric); return; }
    int ultimo=-1;
    for (size_t j=0;j<L.fonte.size();j++) if (L.fonte[j]>=0) ultimo=(int)j;
    vector<Val> arg;
    vector<bool> passati;
    for (int j=0;j<=ultimo;j++) {
      const ParBI& p=f.parms[j];
      passati.push_back(L.fonte[j]>=0);
      if (L.fonte[j]>=0) { arg.push_back(L.vals[L.fonte[j]]); continue; }
      const string& d=p.defTesto;
      Val v;
      if (!p.def) v=vNil();
      else if (d=="true" || d=="false") v=vBool(d);
      else if (d.find('.')!=string::npos && d[0]!='"') v=vOpacoDi("#float");
      else if (!d.empty() && d[0]=='"') { v=vOpacoDi("#str"); v.haTesto=true; v.testo=d.substr(1,d.size()>=2?d.size()-2:0); }
      else v=vInt(d);
      arg.push_back(v);
    }
    chiamataBuiltin(f,arg,ric,&passati);
  }
  // change sort-e-compare: la func f del modulo dichiara <Compare[X]> con X adatto a elementi di tipo E (nullptr: array
  // aperto, va bene ogni X)? 1, 0 o -1 (non si sa)
  static int confrontoPer(const string& f,const TipoS* E,int prof=0){
    auto it=implementaModulo.find(f);
    if (it==implementaModulo.end()) return 0;
    if (prof>100) return -1;
    const Implementa& im=it->second;
    if (im.confronto.first>=0 && !nomiModulo.count("Compare")) {
      if (!E) return 1;
      vector<TipoD> pila;
      if (!valutaTipi(im.confronto.first,im.confronto.second,pila) || pila.size()!=1) return -1;
      return sottotipo3(*E,completoD(pila[0]));
    }
    int r=im.noto?0:-1;
    for (const string& a:im.astratte) { int x=confrontoPer(a,E,prof+1); if (x==1) return 1; if (x<0) r=-1; }
    return r;
  }
  // l'argomento di Sort, e senza argomento valori che < sa confrontare
  void condizioneSort(const Val& ric,const vector<Val>& arg){
    const TipoS* E=ric.dich && ric.dich->args.size()==1?&ric.dich->args[0]:nullptr;
    string nil=arg.empty()?"true":tagE(arg[0],0);
    if (nil!="true") {
      const Val& v=arg[0];
      int r=-1;
      bool func=v.di.size()>1 && v.di[0]=='&' && !v.modF;
      if (func && (E || ric.elementi)) {
        r=confrontoPer(v.di.substr(1),E);
        // un array[E] puo' avere un marchio piu' stretto: E! invece di E
        if (r==0 && E && !ric.marchioEsatto) {
          TipoS e=*E; e.t=nonNil(e.t);
          if (e.t==T_CLSN || !e.args.empty() || confrontoPer(v.di.substr(1),&e)!=0) r=-1;
        }
      } else if (func && confrontoPer(v.di.substr(1),nullptr)==0) r=0;
      // nil va bene, un int, un bool o un valore di un genere no
      bool genere=(!func && !v.opaco && v.di.empty()) || (v.di.size()>1 && v.di[0]=='#');
      string no=r==0?"true":genere?"true":eOr(tagE(v,1),tagE(v,2));
      bool approx=v.approx;
      string ok=r==1?"true":eOr(nil,no=="true"?"false":eAnd(eNot(no),C().nuovo("Bool","b")));
      ok=C().def("Bool",ok);
      bool prima=erroreCerto;
      obbligo("argument order of array.Sort",ok,eAnd(eNot(nil),no),true,approx);
      erroreCerto|=prima;
    }
    if (nil=="false") return;
    static const set<string> ordinati={"#str","#float","#date","#datetime","#clocktime"};
    auto confrontabile=[&](const TipoS& t){ return t.with<0 && (t.t==T_INT || t.t==T_INTN || ((t.t==T_OTHER || t.t==T_OTHERN) && ordinati.count(t.cls))); };
    bool ok=E && confrontabile(*E);
    if (!ok && !E && ric.elementi) {                       // un letterale: tutti int, o tutti dello stesso genere
      ok=true;
      string g;
      for (const Val& x:*ric.elementi) {
        if (tagE(x,0)=="true") continue;
        string h=tagE(x,1)=="true"?"#float":x.di;          // int e float si confrontano
        if ( !ordinati.count(h)) { ok=false; break; }
        if (!g.empty() && g!=h) { ok=false; break; }
        g=h;
      }
    }
    if (!ok) preBI("pre of array.Sort",eOr(eNot(nil),C().nuovo("Bool","b")),"false",true);
  }
  // change attributi-per-nome: o.LoadAttr(n), o.StoreAttr(n, v), o.AttrType(n) su un'istanza. Con il testo di n noto la
  // chiamata e' o.n o o.n := v: si esegue quel pcode al suo posto, con gli stessi obblighi, valore ed effetti
  void attributoPerNome(const FirmaBI& f,const vector<Val>& arg,const Val& r){
    const string pre="pre of instance."+f.nome;
    const bool scrive=f.nome=="StoreAttr", tipo=f.nome=="AttrType";
    const bool noto=!arg.empty() && arg[0].haTesto;
    const string n=noto?arg[0].testo:"";
    // i metodi di ogni istanza: un membro solo se la classe (o una derivata) lo dichiara
    static const set<string> comuni={"Clone","Print","LoadAttr","StoreAttr","AttrType"};
    if (noto && (n.empty() || n.find_first_of(". \t\r\n")!=string::npos)) {      // nessuna classe ha un membro cosi'
      bool prima=erroreCerto;
      obbligo(pre,"false","true",true,st.approx);
      erroreCerto|=prima;
      push(risultatoBI(f));
      return;
    }
    if (noto && !tipo && !comuni.count(n)) {
      const int k=pcOra;
      struct Al {Ins& x;Ins prima;Al(Ins& y,Ins nuovo):x(y),prima(y){x=nuovo;}~Al(){x=prima;}} al(prg[k],Ins{scrive?P_STOREX:P_LOADX,n,0});
      push(r);
      if (scrive) push(arg.size()>1?arg[1]:vNil());
      int q=k;
      passo(q);
      if (scrive) { pop(); push(vNil()); }
      return;
    }
    if (tipo) {
      const string cls=classeBase(r.di);
      const MembroClasse* m=noto && classiLette.count(cls) && !tabellaClasse(cls).incerto?membroDi(tabellaClasse(cls),n):nullptr;
      bool prima=erroreCerto;
      if (m && m->locale) controllaMembro(r,n,false);
      else if (m && (m->metodo || m->statoK>0 || m->enumerazione)) obbligo(pre,"false","true",true,st.approx);
      else if (string msg; !m && noto && esitoMembro(cls,n,false,true,msg)==3) controllaMembro(r,n,false);
      else if (!m) obbligoFisso(pre,-1,noto?"":"verify does not know the name");
      erroreCerto|=prima;
      push(risultatoBI(f));
      return;
    }
    obbligoFisso(pre,-1,noto?"":"verify does not know the name");
    // un attributo qualunque di this e' "this.?": non sta in nessuna lista, tranne quelle con this. Un accessore o uno
    // stato puo' leggere anche altro; che non cambi niente di visibile (e set_x nessuna variabile di modulo) si suppone,
    // come per p.x (change delega)
    const Voce suo=dThis(r.radice,"?");
    if (registro) ignoto(true,false);
    if (!scrive) {
      push(risultatoBI(f));
      cima().radice=suo;
      return;
    }
    scrivo(suo);
    if (registro) {
      registro->attrIgnoti=registro->contenitori=true;
      if (u && eDone(u->nome)) registro->contenuto=true;
    }
    { Muto m; static const set<string> nessuna; effetti(&nessuna); }
    push(vNil());
  }
  void chiamataBuiltin(const FirmaBI& f,const vector<Val>& arg,const Val* ric=nullptr,const vector<bool>* passati=nullptr){
    string nome=f.cont=="builtin"?f.nome:f.cont+"."+f.nome;
    for (size_t j=0;j<f.parms.size();j++) {
      const ParBI& p=f.parms[j];
      if (p.va) continue;                          // any ...: ogni valore va bene
      Val v;
      if (j<arg.size()) v=arg[j];
      else if (p.def) continue;
      if (passati && j<passati->size() && !(*passati)[j] && p.def) continue;   // il default: entra
      bool approx=false;
      string ok=accettaBI(p.tipo,v,approx);
      if (ok=="true") continue;
      ok=C().def("Bool",ok);
      bool prima=erroreCerto;
      tipiInizio(p.tipo,v);
      obbligo("argument "+p.nome+" of "+nome,ok,eNot(ok),true,approx);
      tipiFine();
      erroreCerto|=prima;
    }
    if (f.cont=="instance" && ric) { attributoPerNome(f,arg,*ric); return; }
    // change contenitori-verify: un metodo che modifica il ricevente: modifiable prima delle
    // condizioni di dominio (il corpo guarda per primo il congelamento), poi il tipo dell'elemento
    // scritto (Append(v), Insert(i, v))
    if (f.muta && ric) obbligoModificabile(*ric);
    if (f.cont=="array" && f.nome=="Sort" && ric) condizioneSort(*ric,arg);
    // change metodo-print: il testo di un valore, o di una chiave
    if (f.cont=="value" && ric) stampaEffetti(*ric);
    else if (!arg.empty() && ((f.cont=="builtin" && f.nome=="Str") ||
             (f.cont=="dict" && (f.nome=="Has" || f.nome=="Get" || f.nome=="Remove")))) stampaEffetti(arg[0]);
    if (f.cont=="thread" && ric) { metodoThread(f.nome,*ric); return; }          // change thread-a-turno
    if (f.cont=="channel" && ric) { scrivo(ric->radice); metodoCanale(f.nome,*ric,arg.empty()?vNil():arg[0]); return; }     // change canali
    if (f.cont=="generator" && ric) { scrivo(ric->radice); metodoGeneratore(f.nome,*ric,genAperto); return; }
    condizioniBI(f,nome,arg,ric);
    bool delFile=f.cont=="File" || f.cont=="MemFile" || f.cont=="file" || f.cont=="Zip" || f.cont=="zip";      // change istruzione-state, modulo-zip
    bool delSocket=f.cont=="Socket" || f.cont=="socket";                     // change modulo-socket
    if (f.cont=="Pipe") delFile=true;                                        // change modulo-os
    bool exec=f.cont=="os" && f.nome=="Exec";
    vector<string> modiPrima;
    if (exec) condizioneExec(nome,arg,modiPrima);
    if (f.cont=="os" && f.nome=="Wait" && arg.size()>1) preIntBI(nome,{&arg[1]},eOp("<=","0",arg[1].i),false);
    if (delFile) condizioneFile(f,nome,arg,ric);
    if (delSocket) condizioneSocket(f,nome,arg,ric);
    if (f.muta && ric) {
      if (f.cont=="array" && f.nome=="Append" && arg.size()>=1) obbligoElemento(*ric,arg[0]);
      else if (f.cont=="array" && f.nome=="Append") obbligoElemento(*ric,Val());
      if (f.cont=="array" && f.nome=="Insert" && arg.size()>=2) obbligoElemento(*ric,arg[1]);
    }
    // typecheck(false) spegne i controlli di tipo: dopo, un "refuted" non e' piu' certo
    if (f.cont=="builtin" && f.nome=="typecheck") st.approx=true;
    // change reads-modifies: un metodo che modifica il ricevente (anche un File); i built-in non puri non toccano
    // le variabili dei moduli, salvo Retrieve, che carica moduli ed esegue inizializzatori e invarianti
    if (ric && (f.muta || (!f.puro && f.cont!="value"))) scrivo(ric->radice);
    if (ric && f.muta && registro) contenutoDi(*ric);
    if ((f.cont=="ipc" && f.nome!="Serve") || f.cont=="Server") {}     // change modulo-ipc: non eseguono codice del programma
    else if (f.cont=="os") {}                                   // solo i Pipe di Exec: piu' sotto
    else if (f.cont=="time" || f.cont=="term") {               // change modulo-time: i timer scattano solo durante le attese
      if ((f.nome=="Sleep" || f.nome=="Key") && (theModuloTimer || doneIgnoto || inCaricamento>0)) effetti();
    }
    else if (f.cont=="builtin" && (f.nome=="Join" || f.nome=="JoinAny")) {      // chi aspetta non cambia niente di quello che vede
      if (f.nome=="JoinAny" && !arg.empty()) {
        Lun L=lunghezza(arg[0]);
        obbligo("pre of JoinAny","(> "+L.t+" 0)",L.esatta?"(<= "+L.t+" 0)":"false",L.esatta,arg[0].approx);
      }
    }
    else if (f.cont=="math") {}                                 // Rand e Randomize: solo lo stato del generatore
    else if (delSocket) {}                                      // l'effetto dipende dal risultato: piu' sotto
    else if (delFile && f.nome!="Retrieve") effettoFile(f,arg,ric);
    else if (!f.puro) { Muto m(f.nome!="Retrieve" && f.nome!="Serve",true); effetti(); }
    else if (f.muta) {
      // change indici-chiavi-verify: la lunghezza di un array dopo Append/Insert/Remove/Clear
      string l0; bool e0=false;
      if (ric && f.cont=="array" && !ric->id.empty()) { Lun L=lunghezza(*ric); l0=L.t; e0=L.esatta; }
      // change sort-e-compare: un confronto e' puro, ma puo' modificare gli oggetti che riceve; la lunghezza no
      if (f.nome=="Sort" && !arg.empty() && tagE(arg[0],0)!="true") { Muto m; effetti(); }
      int s0=st.stato;
      { Ctx::Versione ver; ver.tipo=2; ver.madre=s0; st.stato=nuovaVersione(ver); }   // gli oggetti cambiano: le applicazioni di func pure non valgono piu'
      for (auto& [id,L]:letterali) if (sCont(L.stato)==sCont(s0) && (!ric || id!=ric->id)) L.stato=st.stato;
      if (!l0.empty()) {
        const string& fn=f.nome;
        string d=fn=="Sort"?l0:fn=="Clear"?"0":fn=="Remove"?"(- "+l0+" 1)":"(+ "+l0+" 1)";
        Lun L1=lunghezza(*ric);
        // dopo un errore certo il cammino prosegue senza assumere il pre: un Remove su un array vuoto
        // non deve dare una lunghezza negativa (contraddizione in tutta l'unita')
        string f=eOp("=",L1.t,d);
        if (f!="true" && f!="false" && fn=="Remove") f="(=> "+eOp(">",l0,"0")+" "+f+")";
        fattoSulCammino(f);
        if (e0) lunEsatte.insert(L1.t);
      }
    }
    Val r=risultatoBI(f);
    if (delSocket) effettoSocket(f,r,ric);
    if (exec) effettoExec(arg,modiPrima,r);
    if (f.cont=="Zip" && f.nome=="Open" && ric) {          // aperto in quel modo, o rimasto chiuso
      bool ap=false;
      string m=modoAperto(arg,ap,true);
      if (!m.empty()) scriviModo(*ric,C().def("Int",eIte(r.b,m,"0")),true);
    }
    if (f.cont=="Zip" && f.nome=="OpenFile") {             // nil, o un file nuovo aperto in lettura
      if (r.id.empty()) r.id=nuovaIdentita();
      nuovoOggetto(r);
      oggettoNuovo(r,false);
      scriviModo(r,"1",false);
    }
    if (f.cont=="zip" && f.nome=="Crc32") C().assioma(eOr(tagE(r,0),eAnd(eOp("<=","0",r.i),eOp("<=",r.i,"4294967295"))));
    if (f.cont=="builtin" && (f.nome=="IntVal" || f.nome=="FloatVal" || f.nome=="Val")) r=numeroDalTesto(f.nome,arg);
    if (f.cont=="builtin" && (f.nome=="Max" || f.nome=="Min")) r=estremo(f.nome=="Max",arg);
    if (f.cont=="param" && f.nome=="Count") C().assioma(eOp(">=",r.i,"1"));      // il programma c'e' sempre
    if (f.cont=="math" && f.nome=="Rand" && !arg.empty() && tagE(arg[0],1)=="true")       // 0 <= risultato < range
      fattoSulCammino(eOr(eNot(eOp(">=",arg[0].i,"1")),eAnd(eOp(">=",r.i,"0"),eOp("<",r.i,arg[0].i))));
    if (f.cont=="math" && f.nome=="Round") {                    // senza digits (o nil) un int, con un int un float
      string d=arg.size()<2?"true":tagE(arg[1],0);
      if (d=="true") r=nuovoDi(C(),T_INTN,true);
      else if (tagE(arg[1],1)=="true") { r=vOpacoDi("#float"); r.approx=true; }
      else fattoSulCammino(eEq(r.tag,eIte(d,"1","3")));
    }
    if ((f.cont=="file" || f.cont=="zip") && f.nome=="Open") {                // nil, o un file nuovo aperto in quel modo
      if (r.id.empty()) r.id=nuovaIdentita();
      nuovoOggetto(r);
      oggettoNuovo(r,false);
      bool ap=false;
      string m=modoAperto(arg,ap,f.cont=="zip");
      if (!m.empty()) scriviModo(r,m,ap);
    }
    // change contenitori-verify: Clone() di un array, dict o tupla: una copia nuova dello stesso
    // genere e con lo stesso marchio, mai congelata
    if (f.nome=="Clone" && ric && (f.cont=="array" || f.cont=="dict" || f.cont=="tuple")) {
      r=vOpacoDi(("#"+f.cont).c_str());
      r.dich=ric->dich; r.marchioEsatto=ric->marchioEsatto;
      nuovoOggetto(r);
      // la lunghezza: quella di un letterale si copia; altrimenti non si sa (un'identita' nuova
      // non e' un ingresso: la sua lunghezza simbolica non e' esatta)
      auto l=ric->id.empty()?letterali.end():letterali.find(ric->id);
      if (l!=letterali.end() && sCont(l->second.stato)==sCont(st.stato)) letterali[r.id]=l->second;
      else if (f.cont!="tuple" || !ric->elementi) r.approx=true;
      if (f.cont=="tuple") r.elementi=ric->elementi;
    }
    // change sort-e-compare: il risultato e' l'array stesso
    if (f.cont=="array" && f.nome=="Sort" && ric) { r=*ric; r.elementi=nullptr; r.ric=nullptr; }
    // change indici-chiavi-verify: d.Has(k) e' ha(d, stato, k)
    if (f.cont=="dict" && f.nome=="Has" && ric && !arg.empty()) {
      bool esatta=false;
      string h=haChiave(*ric,arg[0],esatta);
      if (!h.empty()) { r.tag="2"; r.opaco=false; r.b=h; r.approx=!esatta || arg[0].approx; r.id.clear(); }
    }
    push(r);
  }

  // change moduli-verify: il simbolo di un import di un modulo letto (q in q.f) letto come nome: un
  // valore che porta il modulo. In un metodo solo se la classe blocca il nome (nessun membro lo nasconde)
  bool simboloModulo(const string& nome){
    auto s=M->simboli.find(nome);
    if (s==M->simboli.end() || s->second->esito!=0) return false;
    if (u && ((u->metodo && !classeBloccaNome(u->classe,nome)) || u->nomiDichiarati.count(nome))) return false;
    if (!funzione && st.vars.count(nome)) return false;
    Val v=vOpaco(); v.simbolo=s->second;
    push(v);
    return true;
  }
  // la variabile n del modulo q (letto): il suo tipo visto dal modulo corrente, e il valore di una
  // costante portabile; false se n non e' una variabile di q
  bool varDi(Modulo* q,const string& n,Var& x,Val* cost=nullptr,bool* haCost=nullptr){
    Modulo* qui0=M;
    {
      InModulo g(q);
      auto t=tipiModulo.find(n);
      if (t==tipiModulo.end() || funcModulo.count(n)) return false;
      x.t=t->second;
      auto tv=valoriModulo.find(n); x.tv=tv==valoriModulo.end()?x.t:tv->second;
      auto cl=clsModulo.find(n); if (cl!=clsModulo.end()) x.cls=cl->second;
      // change with-verify: una variabile di q di un tipo with: sconosciuto (come prima)
      auto ts=tsModulo.find(n);
      if (ts!=tsModulo.end() && ts->second && ts->second->with>=0) { x.t=T_UNK; x.tv=T_UNK; x.cls.clear(); }
      auto cm=costModulo.find(n);
      if (haCost) *haCost=cm!=costModulo.end();
      if (cost && cm!=costModulo.end()) *cost=cm->second;
    }
    x.cls=qualifica(q,qui0,x.cls);
    if ((x.t==T_CLS || x.t==T_CLSN) && x.cls.empty()) { x.t=T_UNK; x.tv=T_UNK; }
    if (cost && haCost && *haCost) *cost=traduci(*cost,q,qui0);
    return true;
  }
  // il valore del nome n del modulo q visto dal modulo corrente: una func (chiamabile, con il suo
  // modulo), una classe (q.C), il simbolo di un suo import, una variabile (un valore qualunque del suo
  // tipo: le func di q la possono cambiare; una costante portabile il suo valore); altro un valore qualunque
  Val valoreDi(Modulo* q,const string& n){
    int genere=0;
    {
      InModulo g(q);
      if (funcModulo.count(n) && !tipiModulo.count(n)) genere=1;
      else if (classiModulo.count(n) && !tipiModulo.count(n)) genere=2;
    }
    if (genere==1) { Val v=vOpaco(); v.func=n; v.modF=q; return v; }
    {
      TipoD d;
      if (tipoDiAltroModulo(q,n,d)) {
        Val t=vTipo(d.t); t.di=d.cls; t.tipoS=d.s;
        if (d.t==T_CLS) t.classe=d.cls;      // una classe: anche il costruttore (q.C())
        return t;
      }
    }
    auto s=q->simboli.find(n);
    if (s!=q->simboli.end() && s->second->esito==0) { Val v=vOpaco(); v.simbolo=s->second; return v; }
    Var x; Val c; bool hc=false;
    if (varDi(q,n,x,&c,&hc)) {
      if (hc) { if (eIdEnum(c.id)) c.di=x.cls; else if (c.tag=="3") c.id=nuovaIdentita(); return c; }
      return nuovoVar(x,x.tv);
    }
    return nuovoDi(C(),T_UNK,true);
  }
  // l'obbligo name x of q, deciso senza solver: il modulo dichiara x e non e' local; per una scrittura
  // e' una variabile (non const, non dichiarata da func, class, type, enum, import). Un nome preso da
  // q con from e' una copia, costante solo se lo era nel suo modulo: una scrittura non si decide
  void obbligoNomeModulo(Modulo* q,const string& n,bool scrittura){
    if (q->esito!=0) return;
    bool esiste=q->variabili.count(n) || q->costanti.count(n) || q->dichiarati.count(n) || q->daFrom.count(n);
    if (!esiste && nomiBuiltin.count(n)) return;      // q.At: forse il built-in, non si decide
    if (scrittura && esiste && q->daFrom.count(n) && !q->locali.count(n)) return;
    bool ok=esiste && !q->locali.count(n);
    if (ok && scrittura) ok=!q->costanti.count(n) && !q->dichiarati.count(n);
    obbligo("name "+n+" of "+q->nomeQ,ok?"true":"false",ok?"false":"true",true,false);
  }
  // l'obbligo import q: proved se il .pcd si e' letto; refuted se ha errori o se mancano .pcd e .cpl;
  // not proved se manca solo il .pcd (con --jit l'interprete lo compilerebbe)
  void obbligoImport(const string& nome){
    if (moduliNativiBI.count(nome)) return;
    auto it=M->perNome.find(nome);
    if (it==M->perNome.end()) return;
    int e=it->second->esito;
    // change moduli-locali: come controllaModuloLocale dell'interprete
    if (e==0 && it->second->interno) {
      Modulo* q=it->second;
      string pre=ricerca::prefisso(q->nomeQ);
      bool puo=q->radice==M->radice?pre==M->prefisso || M->nomeQ+"."==pre
                                   :ricerca::stessaCartella(ricerca::cartellaDi(q->percorso),ricerca::cartellaDi(M->percorso));
      if (!puo) {
        obbligoFisso("import "+nome,0,"module "+q->nomeQ+" is local to "+(pre.empty()?ricerca::cartellaDi(q->percorso):pre.substr(0,pre.size()-1)));
        return;
      }
    }
    // change import-con-punti: il modulo geo ha gia' un nome base
    if (auto s=M->scontri.find(nome);e==0 && s!=M->scontri.end()) { obbligoFisso("import "+nome,0,s->second); return; }
    if (e==4) { obbligoFisso("import "+nome,0,it->second->errore); return; }
    if (e==0) obbligo("import "+nome,"true","false",true,false);
    else if (e==1) obbligo("import "+nome,C().nuovo("Bool","b"),"false",false,true);
    else obbligo("import "+nome,"false","true",true,false);
  }

  // change moduli-verify: un valore che passa dal modulo da al modulo a (gli argomenti di una
  // chiamata, il risultato): le classi e gli enum qualificati (q.C), le func e i metodi con il loro
  // modulo; quello che vale solo nel modulo di partenza (generici, istanziazioni, tipi completi,
  // elementi, stati) si perde: un valore meno noto, mai sbagliato
  static Val traduci(Val v,Modulo* da,Modulo* a){
    if (da==a) return v;
    string di=v.di;
    v.di=qualifica(da,a,v.di);
    if (v.di.empty()) v.esatta=false;
    if (v.tipo && v.di.empty() && !di.empty()) v.ty=T_UNK;
    v.classe=qualifica(da,a,v.classe);
    if (!v.func.empty() || !v.metodo.empty()) { if (!v.modF) v.modF=da; if (v.modF==a) v.modF=nullptr; }
    // un generatore di un tipo base resta quello (change generatori)
    if (!((v.di=="#generator" || v.di=="#channel") && v.dich && v.dich->args.size()==1 && v.dich->args[0].with<0 && v.dich->args[0].args.empty() &&
          v.dich->args[0].t!=T_UNK && (v.dich->args[0].cls.empty() || (v.dich->args[0].cls[0]=='#' && v.dich->args[0].cls.compare(0,3,"#e:")!=0)))) v.dich.reset();
    v.generica.clear(); v.istanziata=false; v.targs.clear(); v.tipoS.reset(); v.elementi.reset();
    v.modello.clear(); v.istTempl.clear(); v.istArgs.reset(); v.istTipo=false; v.istDich=false; v.istNonNil=false;
    v.ric.reset(); v.statoCls.clear(); v.statoMet.clear(); v.statoK=0; v.lunRic=-1;
    return v;
  }
  // ---- change argomenti-nome-verify: l'abbinamento degli argomenti ai parametri

  // un obbligo deciso senza solver (come class C): 0 refuted con il messaggio dell'interprete, -1
  // not proved
  void obbligoFisso(const string& nome,int fisso,const string& errore){
    if (!st.vivo || modoLegge || modoInv==2 || modo!=M_UNITA) return;
    Obbligo o;
    o.riga=riga; o.seq=seq; o.nome=nome; o.ok="true"; o.cattivo="false"; o.negato=true;
    o.pc=st.pc; o.approx=st.approx; o.ctx=ctx;
    o.fisso=fisso; o.errore=errore; o.atteso=attesoCorr; o.trovato=trovatoCorr;
    obblighi.push_back(o);
  }
  // change astratte-verify: una func/proc astratta (chiusa da ABSTRACT, senza corpo). La sua chiamata
  // risolta e' l'errore certo implementation of f dell'interprete (abstract function called, che
  // viene dopo l'abbinamento degli argomenti); poi la chiamata si risolve come prima
  // change librerie-native: il corpo e' solo in C++, che non puo' cambiare niente di cpl2, e i contratti
  // non chiamano niente: la chiamata non ha effetti
  bool soloNativa(const Unita& g) const {
    bool si=g.generatore;          // change generatori: la chiamata di un generatore non esegue il corpo
    for (int q=g.corpo;q<g.fine;q++) {
      int c=prg[q].code;
      if (c==P_GENERATOR) return si;
      if (c==P_NATIVE) si=prg[q].op.compare(0,1,"-")==0;
      else if (c==P_CALL || c==P_LOADX || c==P_SLICE || c==P_MULTISLICE || c==P_IS || c==P_EQ || c==P_NE || c==P_STOREX) return false;
    }
    return si;
  }
  bool astratta(const Unita& g) const { return prg[g.fine].code==P_ABSTRACT; }
  // change vincoli-verify: un argomento di un'istanziazione scritta e' un tipo: 1 si', 0 certamente no
  // (in s il valore come lo stampa l'interprete), -1 non si sa
  static int argomentoTipo(const Val& y,string& s){
    if (y.tipo || !y.classe.empty() || y.istTipo) return 1;
    if (y.approx) return -1;
    if (y.haTesto) { s=y.testo; return 0; }
    if (y.opaco) return -1;
    if (y.tag=="2" && (y.b=="true" || y.b=="false")) { s=y.b; return 0; }
    if (y.tag=="1") {
      string i=y.i;
      if (i.compare(0,3,"(- ")==0 && i.back()==')') i="-"+i.substr(3,i.size()-4);
      if (i.empty() || i.find_first_not_of("-0123456789")!=string::npos) return -1;
      s=i; return 0;
    }
    return -1;
  }
  // change vincoli-verify: il tipo che l'inferenza dell'interprete deduce (tipoDi) da un valore con
  // etichetta 3: 1 esatto, 2 un limite superiore (il valore sta in un suo sottotipo), 0 non si sa
  int tipoDedotto(const Val& v,TipoS& T,int prof=0){
    if (v.di.empty() || prof>5) return 0;
    if (v.di[0]=='#') {
      if (v.di=="#array" || v.di=="#dict" || v.di=="#generator" || v.di=="#channel") {
        if (v.elementi) { T=TipoS(); T.t=T_OTHER; T.cls=v.di; TipoS a; a.t=T_ANY; T.args={a}; return 1; }
        if (v.dich) { T=*v.dich; return v.marchioEsatto?1:2; }
        return 0;
      }
      if (v.di=="#tuple") {
        if (v.elementi) {
          T=TipoS(); T.t=T_OTHER; T.cls="#tuple";
          for (const Val& e:*v.elementi) {
            TipoS a;
            if (e.tag=="1") a.t=T_INT;
            else if (e.tag=="2") a.t=T_BOOL;
            else if (e.tag!="3" || tipoDedotto(e,a,prof+1)!=1) return 0;
            T.args.push_back(a);
          }
          return 1;
        }
        if (v.dich) { T=*v.dich; return 2; }
        return 0;
      }
      if (v.di=="#container") return 0;
      T=TipoS(); T.t=T_OTHER; T.cls=v.di; return 1;            // #str, #float, #date..., un enum #e:
    }
    if (classiModulo.count(v.di) && v.di.find('$')==string::npos) { T=TipoS(); T.t=T_CLS; T.cls=v.di; return v.esatta?1:2; }
    return 0;
  }
  // S sta in ogni vincolo: 1, 0 certamente no, -1 non si sa
  static int neiVincoli(const TipoS& S,const vector<TipoS>& vs){
    int r=1;
    for (const TipoS& C:vs) { int x=sottotipo3(S,C); if (x==0) return 0; if (x<0) r=-1; }
    return r;
  }
  // change vincoli-verify: la chiamata senza argomenti di tipo della func generica g del modulo (il
  // template n) con argomenti posizionali: per ogni argomento di un parametro scritto T o T! con vincoli,
  // l'obbligo constraint T of n sul tipo del valore. Con ogni parametro di tipo dedotto esattamente,
  // in modo concorde, e i vincoli certamente veri, targs riceve l'istanziazione: true
  bool controllaInferiti(const string& n,const Unita& g,const vector<Val>& arg,vector<PTipo>& targs){
    auto it=templateModulo.find(n);
    if (it==templateModulo.end()) return false;
    const InfoTemplate& t=it->second;
    for (const Parm& p:g.parms) if (p.rif || p.variadico) return false;
    if (arg.size()>g.parms.size() || t.par.size()!=g.parTipo.size()) return false;
    vector<PTipo> ded(t.par.size());
    bool risolvibile=true;
    for (size_t j=0;j<arg.size();j++) {
      const Parm& p=g.parms[j];
      const Val& v=arg[j];
      if (p.par<0 || p.par>=(int)t.par.size()) continue;
      const vector<TipoS>& vs=t.vincoli[p.par];
      // la deduzione esatta (per risolvere): un'etichetta nota e un tipo esatto
      TipoS D; int e=0;
      if (v.tag=="1") { D.t=T_INT; e=1; }
      else if (v.tag=="2") { D.t=T_BOOL; e=1; }
      else if (v.tag=="3") e=tipoDedotto(v,D)==1?1:0;
      if (e==1) {
        if (ded[p.par] && !ugualiTipi(*ded[p.par],D)) risolvibile=false;
        else ded[p.par]=make_shared<TipoS>(D);
      }
      if (vs.empty() || tagE(v,0)=="true") continue;     // nil non deduce niente: cannot infer, fuori
      string ok=tagE(v,0), cattivo="false";
      auto parte=[&](const string& h,int r){
        if (h=="false") return;
        if (r==1) ok=eOr(ok,h);
        else if (r==0) cattivo=eOr(cattivo,h);
        else ok=eOr(ok,eAnd(h,C().nuovo("Bool","b")));
      };
      TipoS ti; ti.t=T_INT; TipoS tb; tb.t=T_BOOL;
      int ri=neiVincoli(ti,vs), rb=neiVincoli(tb,vs), r3=-1;
      TipoS X;
      int k=tipoDedotto(v,X);
      if (k==1) r3=neiVincoli(X,vs);
      else if (k==2) r3=neiVincoli(X,vs)==1?1:-1;
      parte(tagE(v,1),ri); parte(tagE(v,2),rb); parte(tagE(v,3),r3);
      if (ok!="true") risolvibile=false;
      obbligo("constraint "+t.par[p.par]+" of "+n,ok,cattivo,false,v.approx);
    }
    for (const PTipo& d:ded) if (!d) risolvibile=false;
    if (risolvibile) targs=ded;
    return risolvibile;
  }
  // change vincoli-verify: l'istanziazione scritta del template n con gli argomenti a, nell'ordine di
  // templateObj::istanzia: il numero (type arguments of), ogni argomento un tipo, poi per ogni
  // parametro con vincoli l'obbligo constraint T of n. Tutti decisi senza solver. true se l'esito e'
  // certamente buono (la chiamata si puo' risolvere)
  bool controllaIstanziazione(const string& n,const vector<Val>& a){
    auto it=templateModulo.find(n);
    if (it==templateModulo.end()) return false;
    const InfoTemplate& t=it->second;
    for (bool v:t.valore) if (v) return false;           // con parametri valore: come prima
    string pre=string(t.genere==3?"class ":t.genere==2?"func ":"proc ")+nomeModulo+"."+n;
    if (a.size()!=t.par.size()) {
      obbligoFisso("type arguments of "+n,0,pre+" takes "+to_string(t.par.size())+" type arguments, got "+to_string(a.size()));
      return false;
    }
    bool certo=true;
    for (const Val& y:a) {
      string v;
      int r=argomentoTipo(y,v);
      if (r==0) { obbligoFisso("type arguments of "+n,0,pre+": "+v+" is not a type"); return false; }
      if (r<0) certo=false;
    }
    for (size_t i=0;i<a.size();i++) {
      if (t.vincoli[i].empty()) continue;
      TipoS S=tipoCompleto(a[i]);
      int r=1;
      string errore;
      for (const TipoS& C:t.vincoli[i]) {
        int x=sottotipo3(S,C);
        if (x==0) {
          string sS=stampaTipoS(S,true), sC=stampaTipoS(C,true);
          if (!sS.empty() && !sC.empty()) errore=pre+": "+sS+" does not satisfy the constraint "+sC+" of "+t.par[i];
          r=0; break;
        }
        if (x<0) r=-1;
      }
      obbligoFisso("constraint "+t.par[i]+" of "+n,r,errore);
      if (r==0) return false;
      if (r<0) certo=false;
    }
    return certo;
  }
  void obbligoAstratta(const Unita& g,const string& qual=""){
    if (astratta(g)) obbligoFisso("implementation of "+qual+g.nome,0,"abstract function called");
  }
  // come l'interprete abbina gli argomenti (abbinaArgomenti): i valori senza marcatore, per ogni
  // parametro l'indice del suo valore (-1 non passato), gli avanzi dei variadici; errore: il
  // messaggio, "" se l'abbinamento riesce
  struct Legame {
    vector<Val> vals;
    vector<int> fonte;
    vector<int> extra;                        // gli avanzi posizionali ('...')
    vector<pair<string,int>> extraNomi;       // i nomi sconosciuti ('*')
    vector<string> chiavi;                    // per un parametro @: la chiave della variabile del chiamante
  };
  static string abbina(const vector<string>& nomi,const vector<bool>& rif,int posVA,int posVD,
                       const vector<Val>& raw,const string& chiamato,Legame& L){
    int pnp=(int)nomi.size();
    int limite=posVA>=0?posVA:(posVD>=0?posVD:pnp);
    L.fonte.assign(pnp,-1);
    auto err=[&](const string& m){ return m+" calling "+chiamato; };
    int k=0;
    for (size_t e=0;e<raw.size();e++) {
      int j=-1;
      if (!raw[e].nomeArg.empty()) {
        const string& nm=raw[e].nomeArg;
        for (int t=0;t<pnp;t++) if (nomi[t]==nm) { j=t; break; }
        if (j>=0 && (j==posVA || j==posVD)) return err("parameter '"+nm+"' is variadic");
        if (++e>=raw.size()) return "?";
        if (j<0) {
          if (posVD<0) return err("parameter '"+nm+"' not found");
          for (auto& x:L.extraNomi) if (x.first==nm) return err("parameter '"+nm+"' passed twice");
          if (!raw[e].rif.empty()) return err("parameter '"+nomi[posVD]+"' is not by reference");
          L.vals.push_back(raw[e]); L.extraNomi.push_back({nm,(int)L.vals.size()-1});
          continue;
        }
      } else {
        if (k>=limite) {
          if (posVA<0) return "too many parameters calling "+chiamato;
          if (!raw[e].rif.empty()) return err("parameter '"+nomi[posVA]+"' is not by reference");
          L.vals.push_back(raw[e]); L.extra.push_back((int)L.vals.size()-1);
          continue;
        }
        j=k++;
      }
      if (!raw[e].rif.empty() && (j>=(int)rif.size() || !rif[j])) return err("parameter '"+nomi[j]+"' is not by reference");
      if (L.fonte[j]>=0) return err("parameter '"+nomi[j]+"' passed twice");
      L.vals.push_back(raw[e]); L.fonte[j]=(int)L.vals.size()-1;
    }
    return "";
  }
  // un tipo come lo stampa l'interprete (stampaTipo), "" se non lo si sa stampare
  static string stampaTipoS(const TipoS& T,bool corto=false){
    string n;
    switch (T.t) {
      case T_INT: return "int";
      case T_INTN: return "int!";
      case T_BOOL: return "bool";
      case T_BOOLN: return "bool!";
      case T_ANY: return "any";
      case T_CLS: case T_CLSN:
        if (corto && T.cls.find('.')!=string::npos && T.cls.find('$')==string::npos) return T.cls+(T.t==T_CLSN?"!":"");   // di un altro modulo
        if (!classiModulo.count(T.cls) || T.cls.find('.')!=string::npos) return "";
        // change vincoli-verify: corto come nomeArgomento dei messaggi dei generici (m.C)
        if (corto) return nomeModulo+"."+T.cls+(T.t==T_CLSN?"!":"");
        return "<class "+nomeModulo+"."+T.cls+">"+(T.t==T_CLSN?"!":"");
      case T_OTHER: case T_OTHERN: break;
      default: return "";
    }
    string bang=T.t==T_OTHERN?"!":"";
    if (eUnione(T)) {
      if (!bang.empty()) return "";
      for (size_t k=0;k<T.args.size();k++) { string a=stampaTipoS(T.args[k],corto); if (a.empty()) return ""; n+=(k?"|":"")+a; }
      return n;
    }
    if (T.cls=="#str" || T.cls=="#float" || T.cls=="#date" || T.cls=="#datetime" || T.cls=="#clocktime") return T.cls.substr(1)+bang;
    if (T.cls=="#thread" && T.args.empty()) return "thread"+bang;
    if ((T.cls=="#array" || T.cls=="#dict" || T.cls=="#generator" || T.cls=="#thread" || T.cls=="#channel") && T.args.size()==1) {
      string a=stampaTipoS(T.args[0],corto);
      return a.empty()?"":T.cls.substr(1)+"["+a+"]"+bang;
    }
    if (T.cls=="#tuple" && !T.args.empty()) {
      for (size_t k=0;k<T.args.size();k++) { string a=stampaTipoS(T.args[k],corto); if (a.empty()) return ""; n+=(k?",":"")+a; }
      return "tuple["+n+"]"+bang;
    }
    return "";
  }
  // come si scrive il modulo di nome completo q: il suo simbolo, o il percorso nelle cartelle (geo.base)
  static string simboloScritto(const map<string,Modulo*>& simboli,const string& q){
    for (auto& [a,m]:simboli) {
      if (!m) continue;
      if (m->cartella?m->reale && m->reale->nomeQ==q:m->nomeQ==q) return a;
      if (m->cartella) { string s=simboloScritto(m->simboli,q); if (!s.empty()) return a+"."+s; }
    }
    return "";
  }
  // ---- change deduzione-tipi (--types): il tipo di un valore, scritto come nel sorgente
  // il nome di una classe, di un enum o di un'astratta: di un altro modulo (geo.base.punto), con il
  // simbolo dell'import (base.punto) o come lo si e' preso con from; "" se dal modulo non si raggiunge
  static string nomeSorgente(string n){
    if (size_t p=n.find(':');p!=string::npos) { string c=nomeSorgente(n.substr(0,p)); return c.empty()?"":c+"."+n.substr(p+1); }
    if (!n.empty() && n[0]=='@') n=n.substr(1);
    if (n.empty() || n[0]=='&' || n[0]=='#' || n.find('$')!=string::npos) return "";
    size_t p=n.find_last_of('.');
    if (p==string::npos) return n;
    string q=n.substr(0,p), x=n.substr(p+1);
    for (auto& [a,m]:M->presi) if (m.first && m.first->nomeQ==q && m.second==x) return a;
    string s=simboloScritto(M->simboli,q);
    return s.empty()?"":s+"."+x;
  }
  static string tipoSorgente(const TipoS& T){
    if (T.with>=0) return "";
    switch (T.t) {
      case T_INT: return "int";
      case T_INTN: return "int!";
      case T_BOOL: return "bool";
      case T_BOOLN: return "bool!";
      case T_ANY: return "any";
      case T_CLS: case T_CLSN: { string n=nomeSorgente(T.cls); return n.empty()?"":n+(T.t==T_CLSN?"!":""); }
      case T_OTHER: case T_OTHERN: break;
      default: return "";
    }
    string bang=T.t==T_OTHERN?"!":"", n;
    if (eUnione(T)) {
      if (!bang.empty()) return "";
      for (const TipoS& x:T.args) {
        string a=tipoSorgente(x);
        if (a.empty() || a.back()=='!') return "";      // int!|str non si scrive
        n+=(n.empty()?"":"|")+a;
      }
      return n;
    }
    if (T.cls.compare(0,3,"#e:")==0) { n=nomeSorgente(T.cls.substr(3)); return n.empty()?"":n+bang; }
    if (T.cls=="#str" || T.cls=="#float" || T.cls=="#date" || T.cls=="#datetime" || T.cls=="#clocktime") return T.cls.substr(1)+bang;
    if (T.cls=="#server" || T.cls=="#proxy") return !nativiImportati.count("ipc")?"":(T.cls=="#server"?"ipc.Server":"ipc.Proxy")+bang;
    if (eFile(T.cls)) return !nativiImportati.count(classeBase(T.cls)=="#pipe"?"file":moduloFile(T.cls))?"":nomeFile(T.cls)+bang;
    if (T.cls=="#array" || T.cls=="#dict" || T.cls=="#tuple" || T.cls=="#generator" || T.cls=="#thread" || T.cls=="#channel") {
      if (T.args.empty()) return T.cls=="#thread"?"thread"+bang:"";
      for (const TipoS& x:T.args) { string a=tipoSorgente(x); if (a.empty()) return ""; n+=(n.empty()?"":", ")+a; }
      return T.cls.substr(1)+"["+n+"]"+bang;
    }
    return "";
  }
  static string senzaNot(string t){ if (!t.empty() && t.back()=='!') t.pop_back(); return t; }
  // il tipo comune di piu' valori: uguale per tutti (nil non conta), any se sono diversi, "" se di uno
  // non si sa o se non ce n'e' nessuno
  string tipoComune(const vector<Val>& vs,int prof){
    string t;
    bool diversi=false;
    for (const Val& v:vs) {
      if (v.tag=="0" && !v.opaco && !v.tipo) continue;
      string a=scriviVal(v,prof+1);
      if (a.empty()) return "";
      if (t.empty()) t=a; else if (t!=a) diversi=true;
    }
    return diversi?"any":t;
  }
  string scriviIstanza(const Val& v){
    string n=nomeSorgente(v.istTempl), a;
    if (n.empty() || !v.istArgs) return "";
    for (const Val& x:*v.istArgs) {
      string s;
      if (x.tipo || !x.classe.empty()) s=tipoSorgente(tipoCompleto(x));
      else if (x.tag=="1" && !x.approx && interoLetterale(x.i)) s=x.i.compare(0,3,"(- ")==0?"-"+x.i.substr(3,x.i.size()-4):x.i;
      else if (x.tag=="2" && (x.b=="true" || x.b=="false")) s=x.b;
      if (s.empty()) return "";
      a+=(a.empty()?"":", ")+s;
    }
    return a.empty()?"":n+"["+a+"]";
  }
  // quali etichette puo' avere v qui lo dice il solver (un valore non modellato puo' averle tutte: vale
  // allora il tipo dichiarato da cui viene, sugg). Senza ! in fondo: nil resta ammesso
  string scriviVal(const Val& v,int prof=0){
    if (prof>5 || v.tipo || v.istTipo || v.simbolo || v.bi>=0 || v.ric || !v.classe.empty() || !v.func.empty() ||
        !v.modello.empty() || !v.generica.empty() || !v.nativo.empty() || !v.metodo.empty()) return "";
    bool puo[4];
    for (int k=0;k<4;k++) {
      string t=tagE(v,k), m;
      if (t=="true" || t=="false") { puo[k]=t=="true"; continue; }
      Obbligo o; o.pc=st.pc; o.ctx=ctx;
      puo[k]=chiedi(o,t,m)!="unsat";
    }
    string dich=v.sugg?senzaNot(tipoSorgente(*v.sugg)):"";
    string t;
    if (puo[3]) {
      string g;
      if (v.istArgs) g=scriviIstanza(v);
      else if (v.di=="#array" || v.di=="#dict" || v.di=="#tuple" || v.di=="#generator" || v.di=="#thread" || v.di=="#channel") {
        string nome=v.di.substr(1);
        if (v.dich) g=senzaNot(tipoSorgente(*v.dich));
        else if (v.elementi && v.di=="#tuple") {
          string a;
          for (const Val& e:*v.elementi) { string x=e.tag=="0" && !e.opaco?"any":scriviVal(e,prof+1); if (x.empty()) { a=""; break; } a+=(a.empty()?"":", ")+x; }
          if (!a.empty()) g=nome+"["+a+"]";
        }
        else if (v.elementi) { string a=tipoComune(*v.elementi,prof); if (!a.empty()) g=nome+"["+a+"]"; }
        else if (v.idxCompr>=0) {
          auto c=comprTipi.find(v.idxCompr);
          if (c!=comprTipi.end() && c->second.size()==1 && !c->second.begin()->empty()) g=nome+"["+*c->second.begin()+"]";
        }
      }
      else if (!v.di.empty()) {
        TipoS T; T.t=v.di[0]=='#'?T_OTHER:T_CLS; T.cls=v.di[0]=='#'?v.di:classeBase(v.di);
        g=tipoSorgente(T);
      }
      if (g.empty()) return dich;
      t=g;
    }
    if (puo[2]) t=t.empty()?"bool":"bool|"+t;
    if (puo[1]) t=t.empty()?"int":"int|"+t;
    return t;
  }
  // il FOREACH_INIT k di una comprensione: l'indice del suo COMPR_APPEND (subito prima del GOTO che
  // chiude il ciclo); -1 per gli altri cicli
  static int comprensione(int k){
    int n=k+1;
    while (n<(int)prg.size() && prg[n].code!=P_FOREACH_NEXT) n++;
    if (n==(int)prg.size()) return -1;
    auto p=posLabel.find((int)prg[n].n);
    if (p==posLabel.end()) return -1;
    int j=p->second-1;
    while (j>n && prg[j].code==P_LINE) j--;
    if (j<=n || prg[j].code!=P_GOTO) return -1;
    j--;
    while (j>n && prg[j].code==P_LINE) j--;
    return j>n && prg[j].code==P_COMPR_APPEND?j:-1;
  }
  // il tipo degli elementi (e delle chiavi) di una collezione percorsa da for each
  void tipoElementi(const Val& c,string& v,string& chiave){
    v=chiave="";
    if (c.di=="#array") chiave="int";
    if (c.di=="#dict") chiave="str";
    if (c.di=="#zip" && !c.tipo) { v=nativiImportati.count("file")?"file.MemFile":""; chiave="str"; return; }
    if (!c.tipo && (c.di=="#file" || c.di=="#memfile" || c.di=="#pipe")) { v="str"; return; }     // change iterable
    if (c.tipo) { if (c.di.compare(0,3,"#e:")==0) v=nomeSorgente(c.di.substr(3)); return; }
    if (c.di!="#array" && c.di!="#dict" && c.di!="#tuple" && c.di!="#generator" && c.di!="#channel") return;
    if (c.elementi) { v=tipoComune(*c.elementi,0); return; }
    if (!c.dich && c.idxCompr>=0) {
      auto t=comprTipi.find(c.idxCompr);
      if (t!=comprTipi.end() && t->second.size()==1) v=*t->second.begin();
    }
    if (!c.dich) return;
    for (const TipoS& x:c.dich->args) {
      string a=senzaNot(tipoSorgente(x));
      if (a.empty()) { v=""; return; }
      v=v.empty() || v==a?a:"any";
    }
  }
  // il tipo del risultato dichiarato da una func o da un metodo chiamato senza risolverlo (un parametro
  // puo' avere un metodo ridefinito: e' un'ipotesi, come il tipo statico di altri linguaggi)
  PTipo risultatoDichiarato(const Val& callee){
    string n=!callee.suggMet.empty()?callee.suggMet:callee.func;
    if (n.empty() || callee.modF) return nullptr;
    auto j=unitaPerNome.find(n);
    if (j==unitaPerNome.end()) return nullptr;
    const Unita& g=unita[j->second];
    if (!g.func || g.risPar>=0 || g.ris==T_UNK) return nullptr;
    if (g.risTs) return g.risTs;
    TipoS t; t.t=g.ris; t.cls=g.risCls;
    return make_shared<const TipoS>(t);
  }
  // il valore v, quando non e' nil, non puo' mai stare nel tipo dello slot nome (anche su un cammino
  // approssimato, dove l'obbligo e' solo not proved): elaborate non tiene un tipo cosi'
  void nonEntra(const string& nome,const Val& v,const string& ok){
    if (modo!=M_UNITA || modoLegge || modoInv==2 || !st.vivo || ok=="true" || tagE(v,0)=="true") return;
    Obbligo o; o.pc=st.pc; o.ctx=ctx;
    string m, nn=eNot(tagE(v,0));
    if (ok!="false" && chiedi(o,eAnd(ok,nn),m)!="unsat") return;
    if (chiedi(o,nn,m)=="unsat") return;          // qui non si arriva, o v e' sempre nil
    nonAdatti.insert({riga,nomeVisibile(nome)});
  }
  void registraTipo(int idx,const string& n,const string& t){
    if (!raccogliTipi || modo!=M_UNITA || modoLegge || modoInv==2 || !st.vivo || n.compare(0,4,"old.")==0) return;
    tipiDedotti[{idx,nomeVisibile(n)}].insert(t);
  }
  // l'inizializzatore di un attributo scritto any o ? (STORE/STORE_INIT in campi.init)
  void registraAttributo(const string& n){
    if (!raccogliTipi || modo!=M_UNITA || !u || st.pila.empty() || u->nome!=u->classe+".campi.init") return;
    int idx=anyDiAttributo(u->classe,n);
    if (idx>=0) registraTipo(idx,n,scriviVal(cima()));
  }

  // un tipo fatto solo di tipi base e contenitori (niente classi, unioni): due di questi sono lo
  // stesso tipo per l'interprete solo se sono scritti uguali
  static bool tipoStrutturale(const TipoS& T){
    if (T.t==T_CLS || T.t==T_CLSN || T.t==T_UNK || eUnione(T)) return false;
    if ((T.t==T_OTHER || T.t==T_OTHERN) && (T.cls.empty() || T.cls.compare(0,3,"#e:")==0)) return false;
    for (const TipoS& a:T.args) if (!tipoStrutturale(a)) return false;
    return true;
  }
  // la variabile del chiamante passata con @n: la chiave nello stato ("" se non si conosce)
  string chiaveRif(const string& n){
    if (st.vars.count(n)) return n;
    if (funzione && !u_dichiara(n) && tipiModulo.count(n)) { leggiModulo(n); if (st.vars.count("m:"+n)) return "m:"+n; }
    return "";
  }
  bool u_dichiara(const string& n){ return u && u->nomiDichiarati.count(n); }
  static TipoS tipoDiVar(const Var& x){
    if (x.ts) return *x.ts;
    TipoS t; t.t=x.t; t.cls=x.cls; return t;
  }
  // l'abbinamento di una chiamata a g: 1 riuscito (L pronto), 0 errore certo (l'obbligo arguments of
  // e' registrato), -1 non risolvibile (una referenza a una variabile che non si conosce, o non
  // ammessa). Poi i controlli di legaPassato, nell'ordine dei parametri
  int preparaLegame(const Unita& g,const vector<Val>& raw,const string& chiamato,const string& nomeObbligo,
                    const vector<PTipo>* targs,bool consentiRif,Legame& L){
    vector<string> nomi; vector<bool> rif; int posVA=-1, posVD=-1;
    for (size_t j=0;j<g.parms.size();j++) {
      const Parm& p=g.parms[j];
      nomi.push_back(p.nome); rif.push_back(p.rif);
      if (p.variadico) { if (p.va) { if (posVA<0) posVA=(int)j; } else if (posVD<0) posVD=(int)j; }
    }
    string e=abbina(nomi,rif,posVA,posVD,raw,chiamato,L);
    if (e=="?") return -1;
    if (!e.empty()) {
      if (chiamato.empty() || (classeIgnota && (e.compare(0,8,"too many")==0 || e.find("' not found")!=string::npos))) {
        obbligoFisso("arguments of "+nomeObbligo,-1,""); return 0;
      }
      obbligoFisso("arguments of "+nomeObbligo,0,e); return 0;
    }
    L.chiavi.assign(g.parms.size(),"");
    for (size_t j=0;j<g.parms.size();j++) {
      const Parm& p=g.parms[j];
      if (p.variadico || L.fonte[j]<0) continue;
      const Val& v=L.vals[L.fonte[j]];
      string coda=chiamato.empty()?"":" calling "+chiamato;
      if (!p.rif) continue;     // un @ a un parametro normale e' gia' un errore di abbina
      if (v.rif.empty()) {
        if (chiamato.empty()) { obbligoFisso("arguments of "+nomeObbligo,-1,""); return 0; }
        obbligoFisso("arguments of "+nomeObbligo,0,"parameter '"+p.nome+"' is by reference: pass @name"+coda);
        return 0;
      }
      if (!consentiRif) return -1;
      string ch=chiaveRif(v.rif);
      if (ch.empty()) return -1;
      // i tipi devono essere uguali (sottotipo nei due versi), sempre
      string cp; PTipo sp;
      Ty tp=tipoParm(p.t,p.cls,p.ts,p.par,p.parNonNil,targs,cp,sp);
      TipoS P; if (sp) P=*sp; else { P.t=tp; P.cls=cp; }
      TipoS X=tipoDiVar(st.vars[ch]);
      bool uguali=ugualiTipi(P,X) || (sottotipoCerto(P,X) && sottotipoCerto(X,P));
      if (!uguali) {
        bool diversi=(tipoStrutturale(P) && tipoStrutturale(X)) ||
                     ((P.t==T_CLS || P.t==T_CLSN) && (X.t==T_CLS || X.t==T_CLSN) && classiModulo.count(P.cls) &&
                      classiModulo.count(X.cls) && P.cls.find('.')==string::npos && X.cls.find('.')==string::npos) ||
                     (tipoStrutturale(P)!=tipoStrutturale(X) && (P.t==T_INT || P.t==T_INTN || P.t==T_BOOL || P.t==T_BOOLN ||
                                                                X.t==T_INT || X.t==T_INTN || X.t==T_BOOL || X.t==T_BOOLN) &&
                      !eUnione(P) && !eUnione(X));
        string sP=stampaTipoS(P), sX=stampaTipoS(X);
        if (diversi && !sP.empty() && !sX.empty() && !chiamato.empty()) {
          obbligoFisso("arguments of "+nomeObbligo,0,"parameter '"+p.nome+"' is "+sP+"@, @"+nomeVisibile(v.rif)+" is "+sX+coda);
          return 0;
        }
        obbligoFisso("arguments of "+nomeObbligo,-1,"");
      }
      L.chiavi[j]=ch;
    }
    return 1;
  }
  // il nome che l'interprete stampa nei messaggi di una chiamata a g (un metodo: il suo nome; una
  // istanziazione: f[int]); "" se non lo si sa
  string nomeChiamato(const Unita& g,const vector<PTipo>* targs){
    string n=g.nome;
    size_t d=n.rfind('.');
    if (g.metodo && d!=string::npos) n=n.substr(d+1);
    if (targs) {
      string a;
      for (size_t k=0;k<targs->size();k++) {
        if (!(*targs)[k]) return "";
        string t=stampaTipoS(*(*targs)[k]);
        if (t.empty() || t.find("<class")!=string::npos) return "";   // l'interprete stampa m.C
        a+=(k?", ":"")+t;
      }
      n+="["+a+"]";
    }
    return n;
  }

  // la chiamata di una func o di un metodo (di un'istanza esatta) di un altro modulo: risolta come una
  // del modulo, con le tabelle di quel modulo per la testa e la coda; false: non risolta
  bool chiamataAltroModulo(const Val& callee,const vector<Val>& arg,int narg,int qui){
    if (prg[qui].spreadFlag || profondita>=3) return false;
    (void)narg;
    Modulo* q=callee.modF;
    Modulo* qui0=M;
    if (q->esito!=0) return false;
    vector<Val> a2;
    for (const Val& a:arg) a2.push_back(traduci(a,qui0,q));
    Val r2;
    if (callee.ric) r2=traduci(*callee.ric,qui0,q);
    bool fatto=false;
    {
      InModulo g(q);
      Unita* gu=nullptr;
      if (!callee.func.empty()) { auto f=funcModulo.find(callee.func); if (f!=funcModulo.end()) gu=&unita[f->second]; }
      else if (callee.ric) for (Unita& x:unita) if (x.metodo && x.nome==callee.metodo) { gu=&x; break; }
      if (gu && gu->ok) {
        // change argomenti-nome-verify: con nomi e variadici; le referenze no (la variabile e' del
        // chiamante, in un altro modulo)
        Legame L;
        int r=preparaLegame(*gu,a2,nomeChiamato(*gu,nullptr),q->nomeQ+"."+gu->nome,nullptr,false,L);
        if (r==1) {
          obbligoAstratta(*gu,q->nomeQ+".");
          chiamataRisolta(*gu,L,qui,nullptr,callee.ric?&r2:nullptr,q->nomeQ+".");
          fatto=true;
        }
      }
    }
    if (fatto) cima()=traduci(cima(),q,qui0);
    return fatto;
  }

  // change generatori: il risultato di una chiamata nota (legaChiamata) porta con se' che gli effetti del suo
  // corpo, se e' un generatore, sono gia' registrati
  void chiamata(int k,int qui){
    legataQui=false;
    size_t dove=st.pila.size()-1-(size_t)min((long long)st.pila.size()-1,prg[qui].n);
    bool codice=!st.pila.empty() && (st.pila[dove].bi<0 || !firmeBI[st.pila[dove].bi].puro);
    if (codice) istanzaChiamata(dove);
    chiamata1(k,qui);
    if (codice) effettiDone();
    bool l=legataQui;
    legataQui=false;
    if (!st.pila.empty() && st.pila.back().genLegato!=l && !st.pila.back().tipo) st.pila.back().genLegato=l;
  }
  bool legataQui=false;
  // change done-e-call: i(...) e' i.Call(...): al posto dell'istanza il suo metodo Call, come lo legge LOADX
  void istanzaChiamata(size_t dove){
    const Val& c=st.pila[dove];
    if (c.tipo || !c.opaco || c.di.empty() || strchr("#@&",c.di[0]) || !c.classe.empty() || !c.func.empty() || !c.metodo.empty()) return;
    string loc, di=classeBase(c.di);
    Modulo* q=moduloDiNome(di,loc);
    bool certa, ha;
    if (q) { InModulo g(q); certa=tabellaCerta(loc); ha=membroCertoDi(loc,"Call") || inoltrato(loc,"Call"); }
    else { certa=tabellaCerta(di); ha=membroCertoDi(di,"Call") || inoltrato(di,"Call"); }
    if (ha) {
      static Ins leggi; leggi.code=P_LOADX; leggi.op="Call";
      vector<Val> sopra(st.pila.begin()+dove+1,st.pila.end());
      st.pila.resize(dove+1);
      if (prg.size()==prg.capacity()) return;             // leggiPcd ne riserva: le referenze a prg[k] restano buone
      prg.push_back(leggi);
      int k=(int)prg.size()-1;
      passo(k);
      prg.pop_back();
      st.pila.insert(st.pila.end(),sopra.begin(),sopra.end());
    } else if (certa && c.esatta) obbligoFisso("call of "+di,0,"class "+(q?di:nomeModulo+"."+di)+": Call not defined");
  }
  // ---- change eventi

  // l'evento che il chiamato e' (di un metodo, di this per nome, di un modulo), nel suo modulo
  static Unita* eventoDi(const Val& c){
    const string& n=!c.metodo.empty()?c.metodo:!c.suggMet.empty()?c.suggMet:c.func;
    if (n.empty()) return nullptr;
    auto i=unitaPerNome.find(n);
    return i!=unitaPerNome.end() && unita[i->second].evento?&unita[i->second]:nullptr;
  }
  // emettere: chi puo' farlo, l'invariante (gli osservatori possono chiamare l'oggetto), il pre, poi gli effetti degli
  // osservatori. Non si ridefinisce, quindi si risolve anche su un ricevente non esatto. false: non e' un evento
  bool emissione(const Val& callee,const vector<Val>& arg,int qui){
    Modulo* q=callee.modF && callee.modF!=M?callee.modF:nullptr;
    string nome, corto, di;
    {
      InModulo g0(q?q:M);
      Unita* g=eventoDi(callee);
      if (!g) return false;
      nome=(q?q->nomeQ+".":"")+g->nome;
      corto=prg[g->inizio].op;
      di=nomeModulo+(g->classe.empty()?"":"."+g->classe);
    }
    Unita* g=q?nullptr:eventoDi(callee);
    bool metodo=callee.ric!=nullptr;
    int mio=metodo?(haThis && !callee.ric->id.empty() && callee.ric->id==thisLegato.id?1:haThis?-1:0):q?0:1;
    if (mio!=1) obbligoFisso("emission of "+nome,mio,mio==0?"event "+corto+" can be emitted only by "+di:"the object may not be the one that runs this code");
    if (mio==1 && g && g->ok && profondita<3) {
      Legame L;
      if (preparaLegame(*g,arg,nomeChiamato(*g,nullptr),g->nome,nullptr,true,L)==1) {
        bool inv=metodo && u && !u->classe.empty() && haInvarianti(u->classe);
        if (inv) obbligoInvariante(u->classe,thisLegato);
        chiamataRisolta(*g,L,qui,nullptr,callee.ric.get());
        if (inv && modo==M_UNITA) ipotesiInvariante(u->classe,thisLegato);
        return true;
      }
    }
    for (const Val& a:arg) if (!a.rif.empty()) {
      auto it=st.vars.find(a.rif);
      if (it!=st.vars.end() && !it->second.cost) it->second.v=nuovoDi(C(),it->second.tv,true);
      if (funzione) st.vars.erase("m:"+a.rif);
    }
    effetti();
    push(vNil());
    return true;
  }
  // dopo gli osservatori: con modifies restano gli attributi della classe dell'evento, su chi emette, e le variabili del
  // modulo che la clausola non nomina. Se un osservatore letto non la mantiene, solo sotto un'ipotesi segnalata
  void effettiEmissione(const Unita& g,const Val* ric){
    Muto m;                                               // gia' registrata (legaChiamata)
    if (!inVerifica || registro || !g.haModifica) { effetti(); return; }
    bool tutti=true;
    for (const Osservatore& o:osservatori()) {
      string motivo;
      if (o.evento==prg[g.inizio].op && riguarda(o,g) && mantiene(o,g,motivo)!=1) tutti=false;
    }
    set<string> solo;
    for (const string& n:g.modifica) if (n.compare(0,4,"this")!=0) solo.insert(n);
    int prima=st.stato;
    string ho;
    map<string,Var> vecchie;
    if (!tutti) { ho=C().nuovo("Bool","ho"); C().ipotesiOsservatori.push_back(ho); vecchie=st.vars; }
    effetti(tutti?&solo:nullptr);
    for (auto& [n,x]:vecchie) {
      bool modulo=n.compare(0,2,"m:")==0;
      if (x.cost || x.rif || (funzione && !modulo) || solo.count(modulo?n.substr(2):n)) continue;
      auto it=st.vars.find(n);
      Val nuovo=it!=st.vars.end()?it->second.v:nuovoVar(x,x.tv);
      Var y=x;
      y.v=unisciVal({&x.v,&nuovo},{ho,eNot(ho)});
      st.vars[n]=y;
    }
    if (!ric) return;
    Ctx::Versione v; v.tipo=10; v.madre=prima; v.id=idTermine(*ric);
    v.nomi=make_shared<const set<string>>(attributiNoti(g));
    if (!tutti) v.pcs.push_back(ho);
    st.stato=nuovaVersione(v);
  }
  // l'unita' da eseguire: di un evento la testa, poi gli osservatori (qualunque cosa), poi la condizione di until
  void eseguiUnita(){
    if (!u->evento || u->giro<0) { esegui(u->corpo,u->fine); return; }
    esegui(u->corpo,u->giro);
    if (!st.vivo) return;
    if (registro && !registroMuto) registraEmissione();
    { Muto m(true,true); effetti(); }
    int e=-1;
    for (int k=u->giro+1;k<u->fine;k++) if (prg[k].code==P_IF_FALSE) e=k;
    if (e<0) return;
    esegui(u->giro+1,e);
    if (st.vivo) { Val c=pop(); richiediBool(c); }
  }
  // gli effetti di chi emette: quello che la clausola permette, e quelli degli osservatori letti. Un modulo importato non
  // vede quelli del programma che lo importa
  void registraEmissione(){
    Effetti& E=*registro;
    auto ignota=[&](const char* testo){
      Punto p=qui(); p.testo=testo;
      if (!E.ignotoL) { E.ignotoL=true; E.motivoL=p; }
      if (!E.ignotoS) { E.ignotoS=true; E.motivoS=p; }
      E.attrIgnoti=true;
    };
    if (M!=&principale) { ignota("an event that the modules importing this one may observe"); return; }
    if (!u->haModifica) { ignota("an event without modifies"); return; }
    for (const string& n:u->modifica) {
      if (n=="this") { if (!u->classe.empty()) for (const MembroClasse& m:tabellaClasse(u->classe).layout) if (!m.metodo && !m.costante) { scrivo(Voce(nullptr,"this."+m.nome)); scriveAttributo(voceThis,m.nome); } }
      else if (n.compare(0,5,"this.")==0) { scrivo(Voce(nullptr,n)); scriveAttributo(voceThis,n.substr(5)); }
      else if (M->variabili.count(n)) scrivo(Voce(M,n));
    }
    for (const Osservatore& o:osservatori()) {
      if (o.evento!=prg[u->inizio].op || !riguarda(o,*u)) continue;
      if (o.unita.empty()) { ignota("an observer that verify does not know"); continue; }
      InModulo g(o.mod);
      const Unita& p=unita[unitaPerNome[o.unita]];
      lega(p.eff,voceNessuna);
      Val r; r.di=o.cls; r.esatta=true;
      if (!o.cls.empty() && !contornoMetodo(p,&r,"",E.contratti)) E.attrIgnoti=true;
    }
  }
  // un osservatore: l'oggetto osservato e i parametri all'ingresso. pre: la testa dell'evento all'ingresso ("" se non si
  // valuta); nessuno: l'oggetto e' nil, e nessuno ha emesso
  struct Osservato { Unita* ev=nullptr; Val r; string nessuno, pre; map<string,Var> vars; vector<pair<string,string>> rif; string nome; };
  vector<Osservato> osservato;
  bool valutaPre(const Osservato& o,string& p){
    Esec f(ctx,true,o.ev);
    preparaContratto(f,o.r,o.vars);
    if (o.ev->classe.empty()) f.haThis=false;
    f.st.pc=eAnd(st.pc,eNot(o.nessuno));
    for (const auto& kv:o.vars) if (nilEscluso(kv.second.t)) f.st.pc=eAnd(f.st.pc,eNot(tagE(kv.second.v,0)));
    try { f.esegui(o.ev->corpo,o.ev->testaFine); } catch (Interrotto&) { return false; }
    chiudiContratto(f);
    p=f.st.vivo?C().def("Bool",f.st.pc):"false";
    return true;
  }
  // l'osservazione var.evento della proc p; 1 fatto, 0 l'evento non ha un pre, -1 non si sa (motivo)
  int leggiOsservato(const Unita& p,const string& var,const string& evento,Osservato& o,bool& tralascia,string& motivo){
    Modulo* q=nullptr;
    string cls;
    if (!p.classe.empty()) {
      InfoAttr a;
      if (!haThis || !infoAttributo(p.classe,var,a)) { motivo="the type of "+var+" is not known"; return -1; }
      o.r=leggiAttributo(thisLegato,var,a);
      cls=o.r.di;
    } else if (moduloScritto(M,var)) q=moduloScritto(M,var);
    else { o.r=leggiModulo(var); cls=o.r.di; }
    string loc=cls;
    if (!q) q=moduloDiNome(cls,loc);
    if (cls.empty() && !q) { motivo="the type of "+var+" is not known"; return -1; }
    if (q) {
      InModulo g(q);
      auto i=unitaPerNome.find(cls.empty()?evento:metodoDiClasse(loc,evento));
      o.nome=q->nomeQ+"."+(cls.empty()?"":loc+".")+evento;
      if (i!=unitaPerNome.end() && !unita[i->second].conPre) return 0;
      motivo="the event is in another module";
      return -1;
    }
    auto i=unitaPerNome.find(metodoDiClasse(loc,evento));
    if (i==unitaPerNome.end() || !unita[i->second].evento || !unita[i->second].ok) { motivo="the event is not known"; return -1; }
    o.ev=&unita[i->second];
    o.nome=o.ev->nome;
    // l'oggetto puo' essere di una classe che dichiara quell'evento per conto suo (<I>)
    for (auto& [k,c]:classiLette) {
      if (derivaDa(k,loc)==0) continue;
      auto j=unitaPerNome.find(metodoDiClasse(k,evento));
      if (j==unitaPerNome.end() || j->second==i->second || testoPre(unita[j->second])==testoPre(*o.ev)) continue;
      motivo="the pre of "+unita[j->second].nome+" is not the same";
      return -1;
    }
    if (!o.ev->conPre) return 0;
    o.nessuno=tagE(o.r,0);
    set<string> persi;
    for (size_t j=0;j<o.ev->parms.size();j++) {
      const Parm& e=o.ev->parms[j];
      Var x; x.t=e.t; x.tv=e.t; x.cls=e.cls; x.ts=e.ts;
      if (j<p.parms.size() && st.vars.count(p.parms[j].nome)) {
        x.v=adatta(x.t,st.vars[p.parms[j].nome].v);
        if (e.rif) o.rif.push_back({e.nome,p.parms[j].nome});
      } else { x.v=nuovoVar(x,x.t); persi.insert(e.nome); }
      segnaClasse(x);
      o.vars[e.nome]=x;
    }
    tralascia=false;
    for (int k=o.ev->corpo;k<o.ev->testaFine;k++)
      if ((prg[k].code==P_LOAD_LOCAL || prg[k].code==P_LOAD_REF_LOCAL) && persi.count(primaParola(prg[k].op))) tralascia=true;
    if (!valutaPre(o,o.pre)) { motivo="verify does not support its pre"; return -1; }
    return 1;
  }
  // all'ingresso di un osservatore il pre dell'evento vale: lo controlla l'interprete (OBSERVER in testa), salvo che
  // nomini un parametro tralasciato o che la proc ridefinisca un osservatore senza dirlo: allora vale per chi emette
  void apriOsservati(){
    if (!u || u->evento || M!=&principale) return;
    set<pair<string,string>> visti;
    for (const Osservatore& x:osservatori()) {
      if (x.mod!=M || x.unita!=u->nome || x.cls!=u->classe || !visti.insert({x.var,x.evento}).second) continue;
      Osservato o;
      bool tralascia=false;
      string motivo;
      int r=leggiOsservato(*u,x.var,x.evento,o,tralascia,motivo);
      if (o.nome.empty()) o.nome=x.var+"."+x.evento;
      if (r<0) { obbligoFisso("pre of "+o.nome+" at the end",-1,motivo); o.ev=nullptr; o.pre="true"; o.nessuno="false"; st.approx=true; }     // l'interprete controlla un pre che qui non si sa
      if (r==0) { o.ev=nullptr; o.pre="true"; o.nessuno="false"; }
      if (r==1 && u->conOsserva && !tralascia) assumi(eOr(o.nessuno,o.pre));
      osservato.push_back(o);
    }
  }
  // un pre dell'osservatore, o il suo stato: chi emette non lo garantisce, deve seguire dal pre dell'evento
  void obbligoOsservato(const string& cosa,const string& ok){
    if (osservato.empty() || modo!=M_UNITA || modoLegge || !prePromessa.empty()) return;
    for (const Osservato& o:osservato)
      obbligo(cosa+" of "+u->nome+" when observing "+o.nome,eOr(eOr(o.nessuno,eNot(o.pre)),ok),"false",false,true);
  }
  // alla fine: il prossimo osservatore deve trovarlo ancora vero, sull'oggetto dell'ingresso
  void chiudiOsservati(){
    if (!st.vivo) return;
    for (int k=u->fine;k>=u->corpo && !osservato.empty();k--) if (prg[k].code==P_LINE) { riga=(int)prg[k].n; break; }
    for (Osservato& o:osservato) {
      if (!o.ev) continue;
      for (auto& [e,p]:o.rif) o.vars[e].v=st.vars[p].v;
      string p, nome="pre of "+o.nome+" at the end";
      string pc0=st.pc, id=idTermine(o.r);
      // chi emette ha gli attributi della classe dell'evento nelle sue caselle, se nessuna classe letta li inoltra
      bool caselle=!o.ev->classe.empty() && !C().classeDi.count(id);
      for (auto& [k,c]:classiLette) if (caselle && derivaDa(k,o.ev->classe)!=0) for (const string& n:attributiDi(o.ev->classe)) if (!casellaVera(k,n)) caselle=false;
      if (caselle) { C().letti.clear(); C().classeDi[id]={M,o.ev->classe}; }
      st.pc=eAnd(st.pc,o.pre);
      bool ok=valutaPre(o,p);
      st.pc=pc0;
      if (caselle) { C().letti.clear(); C().classeDi.erase(id); }
      if (!ok) { obbligoFisso(nome,-1,"verify does not support its pre"); continue; }
      obbligo(nome,eOr(eOr(o.nessuno,eNot(o.pre)),p),"false",false,true);
    }
  }
  void osserva(int k){
    istringstream is(prg[k].op);
    string p, v, e;
    is >> p >> v >> e;
    if (!e.empty()) {
      if (funzione) return;
      int riga0=riga;
      for (int j=k;j>=0;j--) if (prg[j].code==P_LINE) { riga=(int)prg[j].n; break; }     // dentro il corpo, come l'interprete
      osservaModulo(p,v,e);
      riga=riga0;
      return;
    }
    if (modo!=M_TESTA || !u) return;                      // nell'unita': apriOsservati
    Osservato o;
    bool tralascia=false;
    string motivo;
    int r=leggiOsservato(*u,p,v,o,tralascia,motivo);
    if (o.nome.empty()) o.nome=p+"."+v;
    if (r==1 && !tralascia) obbligo("pre of "+o.nome,eOr(o.nessuno,o.pre),"false",false,true);
    else if (r<0) obbligo("pre of "+o.nome,C().nuovo("Bool","b"),"false",false,true);
  }
  // la dichiarazione di un osservatore del modulo (pcodeObserver::exec)
  void osservaModulo(const string& p,const string& v,const string& e){
    auto i=unitaPerNome.find(p);
    if (i==unitaPerNome.end()) return;
    MembroClasse m=membroUnita(unita[i->second]);
    string msg;
    int r=1;
    Modulo* q=moduloScritto(M,v);
    auto x=st.vars.find(v);
    if (nativiImportati.count(v)) { r=0; msg="module "+v+" has no event "+e; }
    else if (q) {
      if (q->esito!=0) r=-1;
      else {
        InModulo g(q);
        auto j=unitaPerNome.find(e);
        if (j==unitaPerNome.end() || !unita[j->second].evento) { r=0; msg="module "+nomeModulo+" has no event "+e; }
        else {
          MembroClasse ev=membroUnita(unita[j->second]);
          InModulo g2(&principale);
          r=controllaFirmaOsservatore(m,ev,msg);
        }
      }
    }
    else if (x==st.vars.end()) { r=0; msg=v+" is not declared"; }
    else if (!M->variabili.count(v)) { r=0; msg=v+" is not a variable"; }
    else r=controllaOsservatore(m,v,tipoDiVar(x->second),e,msg);
    obbligoFisso("observer of "+v+"."+e,r,r==0?"module "+nomeModulo+": "+p+" cannot observe "+v+"."+e+": "+msg:"");
  }
  // ---- i contratti ereditati (change contratti-ereditati)

  // il frame del metodo g sull'oggetto r per valutarne la testa o i post, con le variabili del modulo di adesso
  void preparaContratto(Esec& f,const Val& r,const map<string,Var>& vars){
    f.modo=M_UNITA; f.modoLegge=true; f.profondita=profondita+1;
    f.rigaChiamata=rigaChiamata; f.seqChiamata=seqChiamata; f.riga=riga;
    f.st.stato=st.stato; f.st.epoca=st.epoca; f.statoIngresso=statoIngresso;
    f.st.pc=st.pc; f.st.approx=st.approx;
    f.haThis=true; f.thisLegato=r; f.thisConforme=forseConforme(r);
    string nt=nomeIngresso(r);
    if (nt=="this" && !thisLibero()) nt.clear();
    f.nomeThis=nt;
    f.ingressi=ingressi; f.letterali=letterali; f.lunEsatte=lunEsatte;
    for (const auto& kv:vars) if (kv.first.compare(0,2,"m:")!=0) f.st.vars[kv.first]=kv.second;
    if (funzione) for (const auto& kv:st.vars) if (kv.first.compare(0,2,"m:")==0) f.st.vars.insert(kv);
  }
  // dopo la valutazione: gli ingressi che ha letto; una condizione che chiama codice ignoto ne ha gli effetti
  void chiudiContratto(const Esec& f){
    for (size_t j=ingressi.size();j<f.ingressi.size();j++) ingressi.push_back(f.ingressi[j]);
    if (f.st.stato!=st.stato) effetti();
  }
  // un contratto che vale dopo la chiamata: se all'ingresso valeva la testa (pc), alla fine valgono i post
  struct Attesa { Unita* g; Val r; map<string,Var> vars; string pc; bool approx=false; set<int> persi; };
  shared_ptr<Legame> legameNoto;           // quello di chiamataNonEsatta
  // i parametri di g dai valori della chiamata di s (stessi nomi); non passati: un valore qualunque del tipo, perche'
  // il default puo' essere di una derivata. false con referenze e variadici
  bool parametriContratto(const Unita& g,const Unita& s,const Legame& L,map<string,Var>& vars){
    for (const Parm& p:g.parms) {
      if (p.rif || p.variadico) return false;
      Var x; x.t=p.t; x.tv=p.t; x.cls=p.cls; x.ts=p.ts;
      int da=-1;
      for (size_t j=0;j<s.parms.size();j++) if (s.parms[j].nome==p.nome) da=L.fonte[j];
      x.v=da>=0?adatta(x.t,L.vals[da]):nuovoVar(x,x.t);
      segnaClasse(x);
      vars[p.nome]=x;
    }
    if (g.func) { Var x; x.t=conNil(g.ris); x.tv=x.t; x.cls=g.risCls; x.ts=g.risTs; x.v=vNil(); vars["result"]=x; }
    return true;
  }
  // t: la tabella da cui vengono i nomi; suoi: r e' forse di una classe che implementa quella di t
  vector<Attesa> preparaAttese(const vector<string>& nomi,const Unita& s,const Legame& L,const Val& r,const TabClasse& t,bool suoi){
    vector<Attesa> v;
    Muto m;
    for (const string& n:nomi) {
      Unita* g=metodoUnita(n);
      if (!g || !g->ok || g->postEred.empty()) continue;
      Attesa a; a.g=g; a.r=r;
      auto e=t.escluse.find(n);
      if (e!=t.escluse.end()) { if (e->second.tutto) continue; a.persi=e->second.post; }
      if (suoi) {
        TabClasse::Escluso x=nominaLocali(*g,t);
        if (x.tutto) continue;
        a.persi.insert(x.post.begin(),x.post.end());
      }
      map<string,Var> vars;
      if (!parametriContratto(*g,s,L,vars)) continue;
      Esec f(ctx,true,g);
      preparaContratto(f,r,vars);
      try { f.esegui(g->corpo,g->testaFine); } catch (Interrotto&) { continue; }
      if (!f.st.vivo || f.st.stato!=st.stato) continue;
      a.vars=f.st.vars; a.pc=C().def("Bool",f.st.pc);
      v.push_back(a);
    }
    return v;
  }
  void applicaAttese(const vector<Attesa>& v){
    Muto m;
    for (const Attesa& a:v) for (size_t np=0;np<a.g->postEred.size();np++) {
      if (!st.vivo) return;
      if (a.persi.count((int)np)) continue;
      auto [da,fine]=a.g->postEred[np];
      Esec f(ctx,true,a.g);
      preparaContratto(f,a.r,a.vars);
      f.modo=M_CODA;
      f.st.pc=eAnd(st.pc,a.pc);
      if (a.g->func) f.st.vars["result"].v=cima();
      try { f.esegui(da,fine+1); } catch (Interrotto&) { continue; }
      if (!f.st.vivo) continue;
      assumi(C().def("Bool",eOr(eNot(a.pc),f.st.pc)));
    }
  }
  // i pre di g, il metodo della classe dichiarata, su un ricevente che puo' essere di una derivata
  void preNonEsatto(Unita& g,const Legame& L,const Val& r,int qui){
    map<string,Var> vars;
    if (!parametriContratto(g,g,L,vars)) return;
    Muto m;
    Esec f(ctx,true,&g);
    preparaContratto(f,r,vars);
    f.modo=M_TESTA; f.modoLegge=modoLegge; f.preAllargabile=true;
    f.nomeChiamata=g.nome;
    f.rigaChiamata=modo==M_UNITA?riga:rigaChiamata;
    f.seqChiamata=modo==M_UNITA?qui:seqChiamata;
    try { f.esegui(g.corpo,g.testaFine); } catch (Interrotto&) {}
  }
  // all'ingresso di un metodo che ne ridefinisce altri: la testa di ognuno con i parametri passati, e i pre di questo
  // metodo, che con quelli della base devono valere
  vector<Attesa> daMantenere;
  void apriPromesse(){
    if (!u || !u->metodo || u->classe.empty() || !haThis) return;
    string m=u->nome.substr(u->classe.size()+1);
    if (m.find('.')!=string::npos || !classiLette.count(u->classe)) return;
    TabClasse& t=tabellaClasse(u->classe);
    auto it=t.ereditate.find(m);
    if (it==t.ereditate.end()) return;
    int riga0=riga;
    for (const string& n:it->second) {
      Unita* g=metodoUnita(n);
      if (!g) {                                           // di un altro modulo: non si confronta
        string loc, c=n.substr(0,n.rfind('.'));
        Modulo* q=moduloDiNome(c,loc);
        bool pre=false, post=false;
        if (q) { InModulo g0(q); if (Unita* h=metodoUnita(loc+"."+m)) { pre=h->conPre; post=!h->postEred.empty(); } }
        if (u->conPre) { (void)pre; obbligoFisso("pre wider than "+n,-1,"the contract is in another module"); }
        if (post) obbligoFisso("post of "+n,-1,"the contract is in another module");
        continue;
      }
      if (!g->ok || (g->postEred.empty() && !u->conPre)) continue;
      Attesa a; a.g=g; a.r=thisLegato;
      auto e=t.escluse.find(n);
      if (e!=t.escluse.end()) {
        if (e->second.tutto) {                            // il suo pre e' un dettaglio interno: non si confronta
          if (u->conPre) obbligoFisso("pre wider than "+n,-1,"the contract names a local member");
          continue;
        }
        a.persi=e->second.post;
      }
      for (const Parm& p:g->parms) { auto v=st.vars.find(p.nome); if (v!=st.vars.end()) a.vars[p.nome]=v->second; }
      if (g->func) { auto v=st.vars.find("result"); if (v!=st.vars.end()) { a.vars["result"]=v->second; a.vars["result"].t=g->ris; } }
      bool ok=true;
      Esec f(ctx,true,g);
      preparaContratto(f,thisLegato,a.vars);
      try { f.esegui(g->corpo,g->testaFine); } catch (Interrotto&) { ok=false; }
      if (!ok) {
        if (u->conPre) obbligoFisso("pre wider than "+n,-1,"verify does not support its contract");
        if (!g->postEred.empty()) obbligoFisso("post of "+n,-1,"verify does not support its contract");
        continue;
      }
      if (!f.st.vivo) continue;                           // il pre della base e' sempre falso
      chiudiContratto(f);
      if (u->conPre) {
        Esec h(ctx,true,u);
        preparaContratto(h,thisLegato,st.vars);
        h.st.pc=f.st.pc; h.st.approx=f.st.approx;
        h.modoLegge=false; h.prePromessa="pre wider than "+n;
        try { h.esegui(u->corpo,u->testaFine); } catch (Interrotto&) { obbligoFisso("pre wider than "+n,-1,"verify does not support its contract"); }
        chiudiContratto(h);
      }
      a.vars=f.st.vars; a.pc=f.st.pc; a.approx=f.st.approx;
      if (!g->postEred.empty()) daMantenere.push_back(a);
    }
    riga=riga0;
  }
  // alla fine: i post da mantenere, prima degli invarianti come nell'interprete
  void chiudiPromesse(){
    if (daMantenere.empty() || !st.vivo) return;
    for (int k=u->fine;k>=u->corpo;k--) if (prg[k].code==P_LINE) { riga=(int)prg[k].n; break; }
    for (Attesa& a:daMantenere) for (size_t np=0;np<a.g->postEred.size();np++) {
      if (a.persi.count((int)np)) continue;
      auto [da,fine]=a.g->postEred[np];
      // un parametro @ nomina la variabile di chi chiama, con il valore di adesso
      for (const Parm& p:a.g->parms) if (p.rif) { auto v=st.vars.find(p.nome); if (v!=st.vars.end()) a.vars[p.nome].v=v->second.v; }
      if (a.g->func) a.vars["result"].v=st.vars["result"].v;
      Esec f(ctx,true,a.g);
      preparaContratto(f,thisLegato,a.vars);
      f.st.pc=eAnd(st.pc,a.pc);
      f.st.approx=st.approx || a.approx;
      bool ok=true;
      try { f.esegui(da,fine); } catch (Interrotto&) { ok=false; }
      string nome="post of "+a.g->nome;
      if (!ok || !f.st.vivo || f.st.pila.size()<(size_t)prg[fine].n) { obbligoFisso(nome,-1,ok?"its condition always fails here":"verify does not support its contract"); continue; }
      if (prg[fine].n==2) f.pop();
      Val c=f.pop();
      chiudiContratto(f);
      string pc0=st.pc, v=eAnd(tagE(c,2),c.b);
      bool ap0=st.approx, ec0=erroreCerto;
      st.pc=f.st.pc; st.approx=f.st.approx; sempreCorr=true;
      obbligo(nome,v,eNot(v),true,c.approx || c.opaco);
      st.pc=pc0; st.approx=ap0; erroreCerto=ec0; sempreCorr=false;
    }
  }

  void chiamata1(int k,int qui){
    long long n=prg[qui].n;
    int narg=(int)n;
    if ((int)st.pila.size()<narg+1) interrompi("stack");
    vector<Val> arg(st.pila.end()-narg,st.pila.end());
    Val callee=st.pila[st.pila.size()-narg-1];
    st.pila.resize(st.pila.size()-narg-1);
    bool lega=registro && callee.bi<0 && legaChiamata(callee);
    legataQui=lega || !registro;
    Muto muto(lega,true);                                               // change reads-modifies
    if (callee.bi>=0 && !prg[qui].spreadFlag) { genAperto=callee.genInf; chiamataBuiltinPerNome(firmeBI[callee.bi],arg,callee.ric.get()); return; }
    // change contenitori-verify: un costruttore tipizzato (array[int](1, 2), dict[int]("a":1)): un
    // contenitore nuovo marcato esattamente con il tipo; ogni elemento (di un dict i valori, alternati
    // alle chiavi) deve entrarci. Non esegue codice
    if (callee.tipo && callee.tipoS && !prg[qui].callConFlag &&
        (callee.tipoS->cls=="#array" || callee.tipoS->cls=="#dict") && callee.tipoS->args.size()==1) {
      bool d=callee.tipoS->cls=="#dict";
      Val v=vOpacoDi(d?"#dict":"#array");
      v.dich=callee.tipoS; v.marchioEsatto=true;
      nuovoOggetto(v);
      for (size_t j=0;j<arg.size();j++) if (!d || j%2==1) obbligoElemento(v,arg[j]);
      // la lunghezza e le chiavi, come per un letterale
      Letterale L; L.stato=st.stato;
      if (d) {
        L.completo=true;
        for (size_t j=0;j+1<arg.size();j+=2) { string c; if (chiaveCostante(arg[j],c)) L.chiavi.insert(c); else L.completo=false; }
      } else L.lun=(int)arg.size();
      letterali[v.id]=L;
      push(v);
      return;
    }
    if (callee.tipo && callee.tipoS && callee.di=="#channel" && !prg[qui].callConFlag) {        // change canali: channel[int](10)
      string ok=arg.size()==1?eAnd(tagE(arg[0],1),eOp("<=","1",arg[0].i)):"false";
      if (ok!="true") {
        ok=C().def("Bool",ok);
        bool prima=erroreCerto;
        obbligo("capacity of channel",ok,eNot(ok),true,!arg.empty() && arg[0].approx);
        erroreCerto|=prima;
      }
      Val v=vOpacoDi("#channel");
      v.dich=callee.tipoS; v.marchioEsatto=true;
      nuovoOggetto(v);
      push(v);
      return;
    }
    if (callee.tipo && (callee.di=="#server" || callee.di=="#proxy"))      // change modulo-ipc
      obbligoFisso("call of "+string(callee.di=="#server"?"ipc.Server":"ipc.Proxy"),0,callee.di=="#server"?"ipc.Server: use ipc.Register":"ipc.Proxy: use ipc.Object");
    // change istruzione-state: file.File(), file.MemFile()
    if (callee.tipo && eFile(callee.di) && callee.di.find('$')==string::npos) {
      if (narg>0) obbligoFisso("arguments of "+nomeFile(callee.di),0,nomeFile(callee.di)+": the constructor takes no parameters");
      push(fileNuovo(callee.di.c_str(),callee.di=="#memfile"?"3":"0",false));
      return;
    }
    if (!prg[qui].spreadFlag && emissione(callee,arg,qui)) return;       // change eventi
    // change moduli-verify: una func o un metodo di un altro modulo letto
    if (callee.modF && callee.modF!=M && !eDone(callee.metodo)) { if (chiamataAltroModulo(callee,arg,narg,qui)) return; }
    auto f=funcModulo.find(callee.func);
    // change argomenti-nome-verify: con argomenti per nome, referenze e variadici (non con lo spread):
    // l'abbinamento dell'interprete; un errore e' l'obbligo certo arguments of f e la chiamata resta
    // opaca. Gli errori di abbinamento si danno anche oltre la profondita' 3
    bool spread=prg[qui].spreadFlag;
    if (!spread && !callee.func.empty() && !callee.modF && f!=funcModulo.end()) {
      Unita& g=unita[f->second];
      if (g.ok) {
        Legame L;
        int r=preparaLegame(g,arg,nomeChiamato(g,nullptr),g.nome,nullptr,true,L);
        if (r==1) obbligoAstratta(g);
        if (r==1 && profondita<3) { chiamataRisolta(g,L,qui); return; }
      }
    }
    // change chiamate-metodi-verify: un metodo di un ricevente esatto, con this legato al ricevente
    // change done-e-call: non un Done, che la seconda volta non esegue il corpo
    if (!spread && !callee.metodo.empty() && !callee.modF && callee.ric && !eDone(callee.metodo)) {
      for (Unita& g:unita) {
        if (!g.metodo || g.nome!=callee.metodo) continue;
        if (g.ok) {
          Legame L;
          int r=preparaLegame(g,arg,nomeChiamato(g,nullptr),g.nome,nullptr,true,L);
          if (r==1) obbligoAstratta(g);
          if (r==1 && profondita<3) {
            // change contratti-ereditati: valgono anche i post che il metodo deve mantenere
            string via=callee.daCls.empty()?classeBase(callee.ric->di):callee.daCls, m=g.nome.substr(g.nome.rfind('.')+1);
            vector<Attesa> att;
            if (classiLette.count(via)) { TabClasse& tv=tabellaClasse(via); att=preparaAttese(tv.ereditate[m],g,L,*callee.ric,tv,false); }
            daClsChiamata=callee.daCls;
            const bool filo=avvio;
            chiamataRisolta(g,L,qui,nullptr,callee.ric.get());
            if (filo) return;
            applicaAttese(att);
            if (!callee.daCls.empty() && g.nome==g.classe+".Init") dopoInitBase(g.classe);
            return;
          }
        }
        break;
      }
    }
    // un'istanziazione di una func generica del modulo (f[int](x)): risolta con i tipi sostituiti
    auto fg=funcGeneriche.find(callee.generica);
    // change vincoli-verify: il template chiamato senza argomenti di tipo (inferenza): i vincoli sul
    // tipo dedotto da ogni argomento; risolta quando la deduzione e' esatta e i vincoli valgono
    if (!spread && !callee.istanziata && fg!=funcGeneriche.end() && !prg[qui].callConFlag) {
      Unita& g=unita[fg->second];
      vector<PTipo> targs;
      if (g.ok && controllaInferiti(callee.generica,g,arg,targs)) {
        Legame L;
        int r=preparaLegame(g,arg,nomeChiamato(g,&targs),g.nome,&targs,true,L);
        if (r==1) obbligoAstratta(g);
        if (r==1 && profondita<3) { chiamataRisolta(g,L,qui,&targs); return; }
      }
    }
    if (!spread && callee.istanziata && fg!=funcGeneriche.end()) {
      Unita& g=unita[fg->second];
      if (g.ok && callee.targs.size()==g.parTipo.size()) {
        Legame L;
        int r=preparaLegame(g,arg,nomeChiamato(g,&callee.targs),g.nome,&callee.targs,true,L);
        if (r==1) obbligoAstratta(g);
        if (r==1 && profondita<3) { chiamataRisolta(g,L,qui,&callee.targs); return; }
      }
    }
    // il costruttore di una classe del modulo: senza argomenti, e senza Init ne' inizializzatori
    // non esegue codice; altrimenti gli effetti di una chiamata. Il valore e' un'istanza esatta
    // change moduli-verify: il costruttore di una classe di un modulo letto: senza codice se lo e' nel
    // suo modulo (gli attributi non si seguono fra moduli), poi un'istanza esatta
    {
      string loc;
      Modulo* q=!callee.classe.empty() && !prg[qui].callConFlag?moduloDiNome(callee.classe,loc):nullptr;
      if (q) {
        bool semplice=false;
        valoriCostruzioneIn(q,loc);
        { InModulo g(q); vector<pair<string,int>> ini; semplice=narg==0 && costruzioneNota(loc,ini,0) && !haInvarianti(loc); }
        if (q==theModuloTimer && narg>0 && loc=="Timer") preIntBI("time.Timer",{&arg[0]},eOp(">=",arg[0].i,"0"),false);   // change modulo-time
        if (!semplice) effetti();
        Val v=vOpaco(); v.di=callee.classe; v.esatta=true;
        nuovoOggetto(v);      // change contenitori-verify: un oggetto nuovo non e' congelato
        oggettoNuovo(v,false);
        push(v);
        return;
      }
    }
    if (!callee.classe.empty() && classiLette.count(callee.classe)) valoriCostruzione(callee.classe,"");
    // change init-e-valori-enum-verify: con Init, o inizializzatori che eseguono codice, la costruzione si esegue
    if (!callee.classe.empty() && !spread) {
      vector<pair<string,int>> ini;
      if (narg>0 || !costruzioneNota(callee.classe,ini,0)) {
        Val v=vOpaco(); v.di=callee.classe; v.esatta=true;
        bool precisa=false;
        if (costruisci(callee.classe,arg,qui,v,precisa)) { push(v); return; }
      }
    }
    if (!callee.classe.empty() && !prg[qui].callConFlag) {
      // change stati-verify: anche con valori iniziali letterali (costruzioneNota)
      vector<pair<string,int>> ini;
      bool semplice=narg==0 && costruzioneNota(callee.classe,ini,0);
      if (!semplice) effetti();
      Val v=vOpaco(); v.di=callee.classe; v.esatta=true;
      nuovoOggetto(v);               // change contenitori-verify
      oggettoNuovo(v,semplice);      // change attributi-verify
      if (semplice) valoriIniziali(v,ini);
      // change invarianti-classe-verify: dopo la costruzione l'interprete controlla gli invarianti
      // (dopo Init: l'obbligo e' nell'unita' di Init); con valori iniziali noti si decide, con
      // inizializzatori che eseguono codice no
      if (haInvarianti(callee.classe) && metodoDiClasse(callee.classe,"Init").empty()) {
        if (semplice) obbligoInvariante(callee.classe,v);
        else {
          bool ap=true, noto=false;
          string q=invarianteDi(callee.classe,v,ap,noto);
          obbligo("invariant of "+callee.classe,q,"false",false,true);
        }
      }
      push(v);
      return;
    }
    // il costruttore di un'istanziazione di una classe generica del modulo: un'istanza esatta di
    // quella classe (Init e gli inizializzatori possono girare: gli effetti di una chiamata)
    if (callee.istTipo && callee.istArgs && !prg[qui].callConFlag) {
      effetti();
      Val v=vOpaco();
      v.istTempl=callee.istTempl; v.istArgs=callee.istArgs;
      push(v);
      return;
    }
    // un template di func/proc chiamato senza argomenti di tipo: l'inferenza deduce i parametri
    // valore dalle istanze passate, e due valori diversi sono un errore
    if (!callee.generica.empty() && !callee.istanziata && !prg[qui].callConFlag) {
      auto mf=modelliFunz.find(callee.generica);
      if (mf!=modelliFunz.end()) controllaInferenza(callee.generica,mf->second,arg);
    }
    // un valore del tipo di un'astratta del modulo (t1 f, poi f(i)): l'implementazione ha una firma
    // sottotipo di quella dell'astratta, quindi il risultato e' del tipo dell'astratta, o nil (una
    // func puo' non assegnare result). Il resto come una chiamata non risolta
    if (!callee.di.empty() && callee.di[0]=='@' && !prg[qui].callConFlag) {
      auto f=funcModulo.find(callee.di.substr(1));
      if (f!=funcModulo.end() && unita[f->second].func) {
        const Unita& g=unita[f->second];
        int stato0=st.stato;
        riceventeOggetto(callee);
        effetti();
        // il tipo del risultato dell'astratta; non nil se lo esclude (con -c l'implementazione che
        // finisce con result nil si ferma: change risultato-assegnato)
        Var rv; rv.cls=g.risCls; rv.ts=g.risTs;
        Val r=nuovoVar(rv,g.risPar>=0?T_UNK:g.ris);
        // un'astratta pura: l'applicazione della sua funzione all'implementazione e agli argomenti
        applica(callee.di,&callee,arg,r,stato0);
        push(r);
        return;
      }
    }
    // change stati-verify: un metodo protetto da uno stato, non risolto (ricevente non esatto, o oltre
    // la profondita'): l'obbligo state of prima degli effetti della chiamata
    // change redef-e-liskov: prima gli argomenti, come l'interprete (STATE_PRE viene dopo l'abbinamento)
    Var risV; Ty risT=T_UNK;
    legameNoto=nullptr;
    bool risNoto=!spread && callee.ric && callee.metodo.empty() && !callee.suggMet.empty() && chiamataNonEsatta(callee,arg,risV,risT);
    // change contratti-ereditati: un metodo vincolato: il contratto della classe dichiarata vale per ogni derivata
    vector<Attesa> attese;
    if (legameNoto && !callee.modF && profondita<3) {
      Unita& g=*metodoUnita(callee.suggMet);
      TabClasse& tr=tabellaClasse(classeBase(callee.ric->di));
      string mn=g.nome.substr(g.nome.rfind('.')+1);
      bool suoi=forseConforme(*callee.ric);
      vector<string> pr=tr.promesse[mn];
      if (g.conPre && find(pr.begin(),pr.end(),g.nome)!=pr.end()) preNonEsatto(g,*legameNoto,*callee.ric,qui);
      if (!suoi || (mn!="Clone" && mn!="Print")) attese=preparaAttese(pr,g,*legameNoto,*callee.ric,tr,suoi);
    }
    legameNoto=nullptr;
    if (callee.statoK>0 && callee.ric) obbligoStato(callee);
    // non risolta: il chiamato e' un oggetto (riceventeOggetto)
    riceventeOggetto(callee);
    for (const Val& a:arg) if (!a.rif.empty()) {
      auto it=st.vars.find(a.rif);
      if (it!=st.vars.end() && !it->second.cost) it->second.v=nuovoDi(C(),it->second.tv,true);
      if (funzione) st.vars.erase("m:"+a.rif);
    }
    effetti();
    if (risNoto && risT==T_UNK) push(risV.v);                          // una proc: nil
    else if (risNoto) {
      Val v=nuovoVar(risV,risT);
      push(v);
      // come per una chiamata risolta: con -c il tipo e' controllato alla fine della func
      if (risV.ts->with>=0) { bool ap=false; assumi(entra(*risV.ts,v,ap)); }
      else if (moduloLocale(risV.cls) && risV.cls.find('$')!=string::npos) ipotesiStato(risV.cls,v);
    }
    else push(nuovoDi(C(),T_UNK,true));
    applicaAttese(attese);
    if (raccogliTipi) cima().sugg=risultatoDichiarato(callee);
    (void)k;
  }

  // l'inferenza di un template chiamato senza argomenti di tipo (templateObj::inferisci): per
  // ogni parametro valore n, il valore dedotto da ogni argomento il cui parametro e' scritto
  // C[..., n, ...] e' l'argomento di quella posizione nell'istanziazione dell'istanza passata. I
  // valori devono essere uguali (stesso tipo e =, senza allargamenti: valoriUguali), altrimenti
  // "cannot infer n of ...". Un argomento nil non deduce niente; uno di cui non si sa
  // l'istanziazione rende l'obbligo approssimato (mai confutato, mai dimostrato se i noti sono
  // uguali)
  void controllaInferenza(const string& nome,const InfoGenerica& g,const vector<Val>& arg){
    for (const string& n:g.valori) {
      vector<pair<string,Val>> noti;      // la condizione perche' deduca (non nil) e il valore
      int ignoti=0;
      bool approx=false;
      for (size_t j=0;j<arg.size() && j<g.parms.size();j++) {
        const ModelloParm& mp=g.parms[j];
        if (mp.altro) { ignoti++; continue; }
        if (mp.templ.empty()) continue;
        auto cg=classiGeneriche.find(mp.templ);
        if (cg==classiGeneriche.end()) continue;
        for (size_t q=0;q<mp.nomi.size();q++) {
          if (mp.nomi[q]!=n) continue;
          if (q>=cg->second.size() || !cg->second[q]) { ignoti++; continue; }
          const Val& a=arg[j];
          if (a.tag=="0") continue;                       // nil non deduce niente
          if (a.istArgs && !a.istTipo && a.istTempl==mp.templ && q<a.istArgs->size()) {
            const Val& w=(*a.istArgs)[q];
            if ((w.tag=="1" && interoLetterale(w.i)) || (w.tag=="2" && (w.b=="true" || w.b=="false"))) {
              noti.push_back({tagE(a,3),w});
              approx|=a.approx;
              continue;
            }
          }
          ignoti++;
        }
      }
      if (noti.empty()) continue;                         // la chiamata non e' modellata
      // due argomenti che deducono danno lo stesso valore (stesso tipo e =, senza allargamenti)
      string ok="true";
      for (size_t a=0;a<noti.size();a++)
        for (size_t b=a+1;b<noti.size();b++) {
          const Val& x=noti[a].second;
          const Val& y=noti[b].second;
          string u=x.tag!=y.tag?"false":x.tag=="1"?eEq(x.i,y.i):eEq(x.b,y.b);
          ok=eAnd(ok,eOr(eNot(eAnd(noti[a].first,noti[b].first)),u));
        }
      // e almeno uno deduce (tutti nil: "cannot infer n of ...: give its type arguments"), quando
      // non ci sono altre fonti
      if (ignoti==0) {
        string qualcuno="false";
        for (const auto& c:noti) qualcuno=eOr(qualcuno,c.first);
        ok=eAnd(ok,qualcuno);
      }
      string ob="infer "+n+" of "+nome;
      if (ignoti>0) obbligo(ob,eAnd(ok,C().nuovo("Bool","b")),eNot(ok),false,true);
      else obbligo(ob,ok,eNot(ok),true,ok=="false"?false:approx);
    }
  }

  // il tipo di un parametro (o del risultato) di g; con targs, un parametro di tipo e' sostituito
  // (e il tipo completo in ts, per un container)
  static Ty tipoParm(Ty t,const string& cls,const PTipo& ts0,int par,bool parNonNil,const vector<PTipo>* targs,
                     string& c,PTipo& ts){
    c=cls; ts=ts0;
    if (par<0 || !targs || par>=(int)targs->size() || !(*targs)[par]) return t;
    const TipoS& a=*(*targs)[par];
    if (eUnione(a)) {                     // un'unione: i valori sono any, il controllo sul tipo completo
      auto x=make_shared<TipoS>(a);
      if (parNonNil) x->t=T_OTHERN;
      c.clear(); ts=x;
      return T_ANY;
    }
    Ty r=parNonNil?nonNil(a.t):a.t;
    c=a.cls;
    ts.reset();
    if (genereContenitore(a.cls)) { auto x=make_shared<TipoS>(a); x->t=r; ts=x; }
    return r;
  }

  // change argomenti-nome-verify: il default letterale di un parametro (INT_CONST, UMINUS, NIL, TRUE,
  // FALSE, STR_CONST, FLOAT_CONST, le date): false per un'espressione che puo' eseguire codice
  bool defaultLetterale(const Parm& p,Val& v){
    if (p.defIni<0 || p.defFine<=p.defIni) return false;
    for (int k=p.defIni;k<p.defFine;k++) {
      int c=prg[k].code;
      if (c!=P_INT_CONST && c!=P_UMINUS && c!=P_NIL && c!=P_TRUE && c!=P_FALSE && c!=P_STR_CONST && c!=P_FLOAT_CONST &&
          c!=P_DATE_CONST && c!=P_DATETIME_CONST && c!=P_TIME_CONST) return false;
    }
    size_t s0=st.pila.size();
    for (int k=p.defIni;k<p.defFine;k++) { int q=k; passo(q); }
    if (st.pila.size()!=s0+1) { st.pila.resize(s0); return false; }
    v=pop();
    return true;
  }
  // un letterale appena costruito (per identita'): in quella versione dello stato si sa la sua
  // lunghezza (array, tupla) o le sue chiavi (dict: completo se tutte costanti)
  struct Letterale { int stato=0; int lun=-1; set<string> chiavi; bool completo=false; };
  // change init-e-valori-enum-verify: eseguire il corpo di un inizializzatore o di Init su un oggetto nuovo, dallo stato di
  // adesso. Nessun obbligo registrato: quelli del corpo sono della sua unita', qui sono ipotesi (se la costruzione
  // finisce non c'e' stato un errore). false se non si segue (pcode non modellati, un errore certo, un ciclo o altro
  // che renda approssimato il cammino): chi chiama torna agli effetti di una chiamata
  struct Corsa { string pc; int stato=0; set<string> congelati; map<string,Letterale> letterali; set<string> lunEsatte; };
  string daClsChiamata;
  bool corri(Unita& g,const Val& ric,const map<string,Var>* parametri,Corsa& c){
    if (registro || profondita>=3 || !g.ok || !st.vivo) return false;
    Esec f(ctx,true,&g);
    f.modoLegge=true; f.profondita=profondita+1;
    f.rigaChiamata=rigaChiamata; f.seqChiamata=seqChiamata;
    f.st.pc=st.pc; f.st.approx=st.approx; f.st.stato=st.stato; f.st.epoca=st.epoca; f.st.congelatiId=st.congelatiId;
    f.statoIngresso=statoIngresso;
    f.haThis=true; f.thisLegato=ric; f.nomeThis="";
    if (modo==M_UNITA) f.ingressi=ingressi;
    f.letterali=letterali; f.lunEsatte=lunEsatte;
    if (funzione) for (const auto& kv:st.vars) if (kv.first.compare(0,2,"m:")==0) f.st.vars.insert(kv);
    if (parametri) for (const Parm& p:g.parms) {
      auto i=parametri->find(p.nome);
      if (i==parametri->end()) return false;
      f.st.vars[p.nome]=i->second;
    }
    size_t nIngr=ingressi.size();
    try { f.esegui(g.corpo,g.fine); } catch (Interrotto&) { return false; }
    if (!f.st.vivo || (f.st.approx && !st.approx)) return false;
    if (modo==M_UNITA) for (size_t j=nIngr;j<f.ingressi.size();j++) ingressi.push_back(f.ingressi[j]);
    c.pc=f.st.pc; c.stato=f.st.stato; c.congelati=f.st.congelatiId; c.letterali=f.letterali; c.lunEsatte=f.lunEsatte;
    return true;
  }
  // lo stato degli oggetti alla fine della corsa
  void riprendi(const Corsa& c){
    st.pc=c.pc; st.stato=c.stato; st.congelatiId=c.congelati; letterali=c.letterali; lunEsatte=c.lunEsatte;
  }
  static bool conInizializzatori(const string& cls,vector<string>& out,int prof=0){      // nell'ordine dell'interprete
    vector<string> basi;
    if (!basiDiClasse(cls,basi) || prof>100) return false;
    for (const string& b:basi) if (!conInizializzatori(b,out,prof+1)) return false;
    string n=cls+".campi.init";
    if (unitaPerNome.count(n) && find(out.begin(),out.end(),n)==out.end()) out.push_back(n);
    return true;
  }
  // C(args): l'oggetto con gli attributi nil, gli inizializzatori (basi prima), poi Init. In precisa se tutto e' stato
  // eseguito. false (e niente di fatto, salvo l'obbligo di un abbinamento sbagliato) se la costruzione non si risolve
  bool costruisci(const string& cls,const vector<Val>& arg,int qui,Val& v,bool& precisa){
    if (registro || profondita>=3 || !tabellaCerta(cls)) return false;
    vector<string> campi;
    if (!conInizializzatori(cls,campi)) return false;
    string in=metodoDiClasse(cls,"Init");
    Unita* g=nullptr;
    Legame L;
    if (!in.empty()) {
      auto i=unitaPerNome.find(in);
      if (i==unitaPerNome.end() || !unita[i->second].ok) return false;
      g=&unita[i->second];
      if (preparaLegame(*g,arg,"Init",g->nome,nullptr,true,L)!=1) return false;
    } else if (!arg.empty() || membroCertoDi(cls,"Init")) return false;
    precisa=true;
    nuovoOggetto(v);
    // gli argomenti non sono piu' sulla pila, ma esistono da prima dell'oggetto
    size_t np=st.pila.size();
    for (const Val& a:arg) if (a.nomeArg.empty() && a.rif.empty()) st.pila.push_back(a);
    oggettoNuovo(v,true);
    st.pila.resize(np);
    for (const string& n:campi) {
      Unita& u=unita[unitaPerNome[n]];
      Val r=v; r.esatta=false;          // a meta' costruzione i T! con un valore iniziale possono essere ancora nil
      Corsa c;
      bool ok=corri(u,r,nullptr,c);
      set<string> solo;
      bool noti=u.eff->chiuso && !u.eff->ignotoS;
      if (noti) for (auto& [w,p]:u.eff->scritti) if (w.first==casa) solo.insert(w.second);
      { InModulo gc(casa); effetti(noti?&solo:nullptr); }
      if (ok) riprendi(c); else precisa=false;
    }
    if (g) {
      bool ok=false;
      chiamataRisolta(*g,L,qui,nullptr,&v,"",true,&ok);
      pop();
      if (!ok) precisa=false;
    }
    nuovoOggetto(v);
    // gli invarianti: quelli della classe che dichiara Init sono obblighi della sua unita'
    if (haInvarianti(cls) && (!g || g->classe!=cls)) {
      if (precisa) obbligoInvariante(cls,v);
      else {
        bool ap=true, noto=false;
        string q=invarianteDi(cls,v,ap,noto);
        obbligo("invariant of "+cls,q,"false",false,true);
      }
    }
    return true;
  }

  // il parametro @ n nel corpo di g: letto prima di una scrittura certa (legge), scritto su ogni cammino (sempre)
  static void usoRiferimento(const Unita& g,const string& n,bool& legge,bool& sempre){
    legge=sempre=false;
    int salto=g.corpo;                       // fin dove arriva un salto gia' incontrato
    for (int k=g.corpo;k<g.fine;k++) {
      const Ins& x=prg[k];
      if (arrivaSalto(k,salto)) continue;
      if (primaParola(x.op)!=n) continue;
      if (x.code==P_STORE_REF_LOCAL && k>=salto) { sempre=true; return; }
      if (x.code==P_LOAD_REF_LOCAL || x.code==P_LOADREF || x.code==P_LOAD || x.code==P_LOAD_LOCAL) legge=true;
    }
  }
  void chiamataRisolta(Unita& g,const Legame& L,int qui,const vector<PTipo>* targs=nullptr,const Val* ricevente=nullptr,
                       const string& qual="",bool inLinea=false,bool* riuscita=nullptr){
    string daCls=daClsChiamata;
    daClsChiamata.clear();
    const bool filo=avvio;                // change thread-a-turno
    avvio=false;
    size_t np=g.parms.size();
    vector<Ty> tp(np);
    vector<string> cp(np);
    vector<PTipo> sp(np);
    for (size_t j=0;j<np;j++)
      tp[j]=tipoParm(g.parms[j].t,g.parms[j].cls,g.parms[j].ts,g.parms[j].par,g.parms[j].parNonNil,targs,cp[j],sp[j]);
    string risCls;
    PTipo risTs;
    Ty ris=tipoParm(g.ris,g.risCls,g.risTs,g.risPar,g.risParNonNil,targs,risCls,risTs);
    // il valore di ogni parametro: passato, il default letterale, nil (senza default); un default
    // calcolato o un parametro di cui non si sa: un valore qualunque del tipo (noto=false). Si
    // controllano come l'interprete con -c (anche nil per un T! non passato)
    vector<Val> val(np);
    vector<bool> noto(np,true), argCerto(np,false);
    vector<Val> arg;                    // gli argomenti nell'ordine dei parametri, per applica
    bool tutti=true;
    for (size_t j=0;j<np;j++) {
      const Parm& p=g.parms[j];
      if (p.variadico) { tutti=false; continue; }
      if (!L.chiavi.empty() && !L.chiavi[j].empty()) { val[j]=st.vars[L.chiavi[j]].v; tutti=false; continue; }
      if (L.fonte[j]>=0) { val[j]=L.vals[L.fonte[j]]; arg.push_back(val[j]); }
      else {
        tutti=false;
        if (p.def) { if (!defaultLetterale(p,val[j])) { noto[j]=false; continue; } }
        else if (p.rif) { val[j]=vNil(); noto[j]=false; continue; }   // una cella privata nil: il tipo non si controlla qui
        else val[j]=vNil();
      }
      argCerto[j]=controllaTipo(p.nome,tp[j],cp[j],sp[j],val[j]);
    }
    if (!tutti) arg.clear();
    // i variadici: un contenitore nuovo, marcato array[T]/dict[T], con la lunghezza (le chiavi) nota
    vector<Letterale> lettVar(np);
    for (size_t j=0;j<np;j++) {
      const Parm& p=g.parms[j];
      if (!p.variadico) continue;
      Val c=vOpacoDi(p.va?"#array":"#dict");
      if (p.elem.t!=T_UNK) {
        auto T=make_shared<TipoS>(); T->t=T_OTHER; T->cls=p.va?"#array":"#dict"; T->args.push_back(p.elem);
        c.dich=T; c.marchioEsatto=true;
      }
      nuovoOggetto(c);
      Letterale Lc; Lc.stato=st.stato;
      if (p.va) {
        for (int e:L.extra) obbligoElemento(c,L.vals[e]);
        Lc.lun=(int)L.extra.size();
      } else {
        Lc.completo=true;
        for (auto& [nn,e]:L.extraNomi) { obbligoElemento(c,L.vals[e]); Lc.chiavi.insert(nn); }
      }
      letterali[c.id]=Lc;
      lettVar[j]=Lc;
      val[j]=c;
    }
    int stato0=st.stato;
    Esec testa(ctx,true,&g);
    testa.modo=M_TESTA;
    testa.modoLegge=modoLegge;
    testa.st.stato=st.stato;
    testa.profondita=profondita+1;
    // gli ingressi sono quelli dell'unita' chiamante: un "pre of f" confutato ne stampa i valori
    testa.ingressi=ingressi;
    testa.rigaChiamata=modo==M_UNITA?riga:rigaChiamata;
    testa.seqChiamata=modo==M_UNITA?qui:seqChiamata;
    testa.nomeChiamata=qual+g.nome;
    if (ricevente) { testa.haThis=true; testa.thisLegato=*ricevente; testa.thisConforme=forseConforme(*ricevente); }
    testa.st.pc=st.pc;
    testa.st.approx=st.approx;
    testa.st.vivo=st.vivo;
    for (size_t j=0;j<np;j++) {
      const Parm& p=g.parms[j];
      Var x; x.t=tp[j]; x.tv=x.t; x.cls=cp[j]; x.ts=sp[j];
      if (p.variadico) { x.t=T_OTHER; x.tv=T_OTHER; x.cls=p.va?"#array":"#dict"; x.ts.reset(); x.v=val[j]; }
      else if (!L.chiavi.empty() && !L.chiavi[j].empty()) x.v=val[j];        // la variabile del chiamante (tipi uguali)
      else x.v=noto[j] && !argCerto[j]?adatta(x.t,val[j]):nuovoVar(x,x.t);
      if (!p.variadico) segnaClasse(x);
      testa.st.vars[p.nome]=x;
      if (p.variadico) testa.letterali[val[j].id]=lettVar[j];
    }
    bool codaOk=g.codaOk;
    try {
      testa.esegui(g.corpo,g.testaFine);
      st.pc=testa.st.pc;
      if (!testa.st.vivo) st.vivo=false;
    } catch (Interrotto&) {
      obbligo("pre of "+qual+g.nome,"false","false",false,true);
      codaOk=false;
    }
    if (filo) {                           // il corpo gira nel thread: niente effetti, niente post
      if (g.generatore) {                 // change start-sui-generatori: un canale del tipo di yield
        threadNuovo.dich.reset();
        if (risTs && risTs->cls=="#generator" && risTs->args.size()==1 && risTs->args[0].t!=T_UNK && qual.empty() && !(g.risPar>=0 && !targs)) {
          TipoS C=*risTs; C.t=T_OTHERN; C.cls="#channel";
          threadNuovo.dich=make_shared<const TipoS>(C); threadNuovo.marchioEsatto=true;
        }
        push(vNil());
        return;
      }
      TipoS T; T.t=T_OTHERN; T.cls="#thread";
      if (g.func) { TipoS e; e.t=ris; e.cls=risCls; T.args.push_back(risTs?*risTs:e); }
      threadNuovo.dich=make_shared<const TipoS>(T);
      threadNuovo.marchioEsatto=!g.func || (qual.empty() && ris!=T_UNK && !(g.risPar>=0 && !targs));
      if (g.func && (ris==T_UNK || !qual.empty())) { T.args.clear(); threadNuovo.dich=make_shared<const TipoS>(T); }
      push(vNil());
      return;
    }
    // change init-e-valori-enum-verify: Init si esegue (i pre sono gia' obblighi della testa)
    Corsa corsa;
    // change uso-prima-assegnazione: @v senza ancora un valore a un parametro che il corpo legge prima di scriverlo
    vector<char> rifSempre(np,0);
    for (size_t j=0;j<np && !L.chiavi.empty();j++) {
      auto it=L.chiavi[j].empty()?st.vars.end():st.vars.find(L.chiavi[j]);
      if (it==st.vars.end() || !nilEscluso(it->second.t) || it->second.modello) continue;
      bool legge=true, sempre=false;
      if (!g.evento && !g.generatore && !astratta(g)) usoRiferimento(g,g.parms[j].nome,legge,sempre);
      rifSempre[j]=sempre;
      string nil=tagE(it->second.v,0);
      if (legge && nil!="false") {
        size_t p=L.chiavi[j].find(':');
        obbligo("use of "+nomeVisibile(p==string::npos?L.chiavi[j]:L.chiavi[j].substr(p+1)),eNot(nil),"false",false,it->second.v.approx);
      }
    }
    bool eseguita=inLinea && st.vivo && codaOk && corri(g,*ricevente,np?&testa.st.vars:nullptr,corsa);
    if (riuscita) *riuscita=eseguita;
    int prima=st.stato;
    // change reads-modifies: se si sa che cosa il chiamato puo' modificare, le altre variabili restano
    if (g.evento) effettiEmissione(g,ricevente);
    else if (!soloNativa(g)) {
      Muto m;                                               // la chiamata e' gia' registrata (legaChiamata)
      set<string> solo;
      bool noti=g.eff->chiuso && !g.eff->ignotoS;
      if (noti) for (auto& [v,p]:g.eff->scritti) if (v.first==casa) solo.insert(v.second);
      InModulo gc(casa);
      effetti(noti?&solo:nullptr);
      set<string> nomi;
      if (!eseguita && attributiScritti(g,ricevente,daCls,nomi)) {
        Ctx::Versione v; v.tipo=8; v.madre=prima; v.nomi=make_shared<const set<string>>(nomi);
        st.stato=nuovaVersione(v);
      }
    }   // gli effetti sulle variabili del chiamante, nel suo modulo
    // change argomenti-nome-verify: una variabile passata con @ a un parametro che il corpo scrive (o
    // ripassa con @) e' un valore qualunque del suo tipo dichiarato
    for (size_t j=0;j<np && !L.chiavi.empty();j++) {
      if (L.chiavi[j].empty() || !g.rifScritti.count(g.parms[j].nome)) continue;
      auto it=st.vars.find(L.chiavi[j]);
      if (it!=st.vars.end() && !it->second.cost) { it->second.v=rifSempre[j] || !nilEscluso(it->second.t)?nuovoVar(it->second,it->second.t):rifatto(it->second); segnaClasse(it->second); }
    }
    if (eseguita) { riprendi(corsa); push(vNil()); return; }
    Val r=vNil();
    if (g.func) {
      // il risultato: un valore del tipo o nil (la func puo' non assegnare result), salvo che il
      // corpo lo assegni su ogni cammino con un valore non nil (Unita::risNonNil, dai riassunti), o
      // che il tipo escluda nil: con -c la func che finisce con result nil si ferma (change
      // risultato-assegnato)
      Var rv; rv.cls=risCls; rv.ts=risTs;
      bool nonNilR=g.risNonNil || ris!=conNil(ris) || (g.risPar>=0 && g.risParNonNil);
      Ty rt=conNil(ris);
      if (nonNilR) rt=nonNil(rt);
      r=nuovoVar(rv,rt);
      if (g.generatore) {                                  // change generatori: un oggetto nuovo, del tipo dichiarato
        if (r.dich) r.marchioEsatto=true;
        r.genInf=g.genInfinito;
        r.approx=false;                                    // non nil e del tipo dichiarato, di certo
      }
      if (nonNilR && rt==conNil(rt)) C().assioma(eNot(tagE(r,0)));   // any, tipi sconosciuti
      // change with-verify: un risultato di un tipo with: con -c il valore e' stato controllato. Change
      // istruzione-state: alla fine della func, quindi vale adesso (prima di un Done automatico) anche per uno stato e
      // per un predicato che dipende dal contenuto
      if (risTs && risTs->with>=0) { bool ap=false; assumi(entra(*risTs,r,ap)); }
      else if (!risTs && (risCls[0]=='#' || moduloLocale(risCls)) && risCls.find('$')!=string::npos) ipotesiStato(risCls,r);
      // una func pura: il risultato e' l'applicazione della sua funzione agli argomenti; e, se
      // implementa astratte pure del modulo, quella di ciascuna con lei come implementazione
      if (!g.metodo && !targs) {
        if (!astratteModulo.count(g.nome)) applica(g.nome,nullptr,arg,r,stato0);
        auto im=implementaModulo.find(g.nome);
        if (im!=implementaModulo.end() && im->second.noto) {
          Val gv=vOpaco(); gv.func=g.nome; gv.di="&"+g.nome; gv.esatta=true; gv.id=idFunz(g.nome);
          for (const string& a:im->second.astratte) applica("@"+a,&gv,arg,r,stato0);
        }
      }
    }
    // change stati-verify: anche per una proc (proc chiudi() >> Chiuso: il post vale dopo la chiamata)
    if (codaOk && st.vivo) {
      Esec coda(ctx,true,&g);
      coda.modo=M_CODA;
      coda.modoLegge=modoLegge;
      coda.st.stato=st.stato;
      coda.profondita=profondita+1;
      coda.rigaChiamata=testa.rigaChiamata;
      coda.seqChiamata=testa.seqChiamata;
      if (ricevente) { coda.haThis=true; coda.thisLegato=*ricevente; coda.thisConforme=forseConforme(*ricevente); }
      coda.st.pc=st.pc;
      coda.st.approx=st.approx;
      for (auto& kv:testa.st.vars) {
        if (kv.first.compare(0,2,"m:")==0) continue;
        Var x=kv.second;
        if (g.scrittiCorpo.count(kv.first)) x.v=nuovoDi(C(),x.tv,true);
        coda.st.vars[kv.first]=x;
      }
      // change argomenti-nome-verify: un parametro @ nomina il valore nuovo della variabile del
      // chiamante (old.p resta quello salvato nella testa); un variadico, se il corpo non chiama
      // niente, ha ancora la sua lunghezza
      for (size_t j=0;j<np;j++) {
        const Parm& p=g.parms[j];
        if (!L.chiavi.empty() && !L.chiavi[j].empty()) {
          auto it=st.vars.find(L.chiavi[j]);
          auto cv=coda.st.vars.find(p.nome);
          if (it!=st.vars.end() && cv!=coda.st.vars.end()) cv->second.v=it->second.v;
        }
        if (p.variadico && g.corpoSenzaChiamate && !g.scrittiCorpo.count(p.nome)) {
          Letterale Lc=lettVar[j]; Lc.stato=coda.st.stato;
          coda.letterali[val[j].id]=Lc;
        }
      }
      if (g.func) {
        Var rv; rv.t=conNil(ris); rv.tv=rv.t; rv.cls=risCls; rv.ts=risTs; rv.v=r;
        coda.st.vars["result"]=rv;
      }
      try {
        coda.esegui(g.codaInizio,g.fine);
        if (coda.st.vivo) st.pc=coda.st.pc;
      } catch (Interrotto&) {}
    }
    push(r);
  }

  // ---- applicazioni di func pure (change leggi-in-verify)

  // ---- change indici-chiavi-verify: lunghezze e chiavi dei contenitori

  map<string,Letterale> letterali;
  int statoIngresso=0;          // la versione dello stato all'ingresso dell'unita': gli ingressi
  set<string> lunEsatte;        // termini lun(id, stato) legati da uguaglianze a una lunghezza esatta
  struct Lun { string t; bool esatta=false; };
  string nuovaLun(){
    string n=C().nuovo("Int","n");
    C().assioma(eAnd(eOp(">=",n,"0"),eOp("<=",n,"4611686018427387904")));
    return n;
  }
  // la lunghezza di un array, una tupla o un dict: un numero (letterale, tupla di tipo), lun(id,
  // stato) (un oggetto con identita'), o un intero nuovo. esatta: ogni valore del termine e'
  // possibile in un'esecuzione vera (un ingresso nella versione d'ingresso, una costante), quindi
  // un indice fuori e' un errore certo per qualche ingresso
  Lun lunghezza(const Val& r){
    // gli elementi di una tupla (immutabile); di un array valgono solo nella versione dello stato in
    // cui e' stato costruito (la tabella dei letterali): il ricevente di un metodo li conserva
    if (r.elementi && r.di=="#tuple") return {to_string(r.elementi->size()),true};
    if (r.di=="#tuple" && r.dich && r.dich->cls=="#tuple" && !r.dich->args.empty())
      return {to_string(r.dich->args.size()),true};
    if (!r.id.empty()) {
      auto l=letterali.find(r.id);
      if (l!=letterali.end() && sCont(l->second.stato)==sCont(st.stato)) {
        if (l->second.lun>=0) return {to_string(l->second.lun),true};
        if (l->second.completo) return {to_string(l->second.chiavi.size()),true};
      }
      C().dichiara("(declare-fun lun (Int Int) Int)","lun");
      int sc=sCont(st.stato);
      string t="(lun "+idTermine(r)+" "+to_string(sc)+")";
      if (C().dichiarati.insert("lun:"+t).second) C().assioma(eAnd(eOp(">=",t,"0"),eOp("<=",t,"4611686018427387904")));
      return {t,modo==M_UNITA && (sc==statoIngresso || lunEsatte.count(t)) && !r.approx};
    }
    return {nuovaLun(),false};
  }
  // una chiave costante come la stampa l'interprete (dictObj usa print() della chiave)
  static bool chiaveCostante(const Val& v,string& c){
    if (v.approx) return false;
    if (v.haTesto) { c=v.testo; return true; }
    if (v.opaco) return false;
    if (v.tag=="0") { c="nil"; return true; }
    if (v.tag=="2" && (v.b=="true" || v.b=="false")) { c=v.b; return true; }
    if (v.tag=="1" && interoLetterale(v.i)) {
      c=v.i.compare(0,3,"(- ")==0?"-"+v.i.substr(3,v.i.size()-4):v.i;
      return true;
    }
    return false;
  }
  // la chiave come termini: etichetta, intero, bool, identita' (una stringa costante: il suo testo)
  map<string,string> testiChiave;
  vector<string> termineChiave(const Val& k){
    if (k.haTesto) {
      auto it=testiChiave.find(k.testo);
      if (it==testiChiave.end()) it=testiChiave.emplace(k.testo,"tk"+to_string(testiChiave.size())).first;
      C().dichiara("(declare-const "+it->second+" Int)",it->second);
      return {"3","0","false",it->second};
    }
    return argomento(k);
  }
  // ha(d, stato, k): d ha la chiave k in questa versione dello stato; "" se d non ha identita'
  string haChiave(const Val& d,const Val& k,bool& esatta){
    if (d.id.empty()) return "";
    C().dichiara("(declare-fun ha (Int Int Int Int Bool Int) Bool)","ha");
    vector<string> t=termineChiave(k);
    int sc=sCont(st.stato);
    esatta=modo==M_UNITA && sc==statoIngresso && !d.approx;
    return "(ha "+idTermine(d)+" "+to_string(sc)+" "+t[0]+" "+t[1]+" "+t[2]+" "+t[3]+")";
  }
  // una scrittura in un contenitore: nuova versione dello stato; le lunghezze e le chiavi dei
  // letterali (oggetti raggiungibili solo con la loro identita') restano, la lunghezza del
  // contenitore scritto anche se e' un array o una tupla
  void scritturaContenitore(const Val& c,const Val* chiave){
    int s0=st.stato;
    string lun0; bool e0=false;
    if (!c.id.empty() && !chiave && c.di!="#dict") { Lun L=lunghezza(c); lun0=L.t; e0=L.esatta; }
    { Ctx::Versione ver; ver.tipo=2; ver.madre=s0; st.stato=nuovaVersione(ver); }
    for (auto& [id,L]:letterali) if (sCont(L.stato)==sCont(s0)) L.stato=st.stato;
    if (!lun0.empty()) {
      Lun L1=lunghezza(c);
      fattoSulCammino(eOp("=",L1.t,lun0));
      if (e0) lunEsatte.insert(L1.t);
    }
    if (chiave && !c.id.empty()) {
      auto l=letterali.find(c.id);
      string kc;
      if (l!=letterali.end() && sCont(l->second.stato)==sCont(st.stato)) {
        if (chiaveCostante(*chiave,kc)) l->second.chiavi.insert(kc); else l->second.completo=false;
      }
      bool e;
      string h=haChiave(c,*chiave,e);
      if (!h.empty()) fattoSulCammino(h);
    }
  }
  // un fatto vero dopo un'operazione su questo cammino: si aggiunge alla condizione del cammino (un
  // assioma varrebbe in tutta l'unita')
  void fattoSulCammino(const string& f){ assumi(f); }
  // a[i] / a[i] := v su un array o una tupla: l'obbligo index
  void obbligoIndice(const Val& r,const Val& i){
    Lun L=lunghezza(r);
    string intero=tagE(i,1);
    string entro=eAnd(eOp(">=",i.i,"0"),eOp("<",i.i,L.t));
    string ok=eAnd(intero,entro);
    if (ok=="true") return;
    string cattivo=eOr(eNot(intero),eAnd(intero,L.esatta?eNot(entro):eOp("<",i.i,"0")));
    bool prima=erroreCerto;
    bool lett=ok=="false";
    obbligo("index",lett?ok:C().def("Bool",ok),lett?"true":(cattivo=="true"||cattivo=="false"?cattivo:C().def("Bool",cattivo)),false,i.approx || r.approx);
    erroreCerto|=prima;
  }
  // d[k] in lettura: l'obbligo key
  void obbligoChiave(const Val& d,const Val& k){
    string kc;
    if (!d.id.empty()) {
      auto l=letterali.find(d.id);
      if (l!=letterali.end() && sCont(l->second.stato)==sCont(st.stato) && chiaveCostante(k,kc)) {
        if (l->second.chiavi.count(kc)) return;
        if (l->second.completo) {
          bool prima=erroreCerto;
          obbligo("key","false","true",true,d.approx);
          erroreCerto|=prima;
          return;
        }
      }
    }
    bool e=false;
    string h=haChiave(d,k,e);
    if (h.empty()) h=C().nuovo("Bool","b");
    bool prima=erroreCerto;
    obbligo("key",C().def("Bool",h),"false",false,true);
    erroreCerto|=prima;
  }
  // SLICE / STORESLICE su un valore di genere noto: true se modellato (niente effetti)
  // un elemento letto: un valore qualunque, congelato se lo e' il contenitore (const profondo)
  Val elementoLetto(const Val& r){
    Val v=nuovoDi(C(),T_UNK,true);
    // di un contenitore marcato (o letto da uno slot tipizzato) un elemento ha il tipo degli elementi
    // del marchio, o di un suo sottotipo: come il valore di uno slot di quel tipo
    if (r.dich && (r.dich->cls=="#array" || r.dich->cls=="#dict") && r.dich->args.size()==1) {
      const TipoS& T=r.dich->args[0];
      if (T.t!=T_UNK && T.t!=T_ANY && !eUnione(T)) {
        Var x; x.t=T.t; x.tv=T.t; x.cls=T.cls; x.ts=make_shared<const TipoS>(T);
        v=nuovoVar(x,x.t);
        v.approx=true;
      }
    }
    if (congelo(r)==1) v.congelato=1;
    return v;
  }
  bool indicizza(bool scrittura){
    int po=scrittura?3:2;
    if ((int)st.pila.size()<po) return false;
    const Val r=cima(po-1);
    if (r.tipo || !r.classe.empty() || !r.modello.empty() || !r.generica.empty() || r.di.empty() || r.di[0]!='#') return false;
    const Val i=cima(po-2);
    if (r.di=="#array" || r.di=="#tuple") {
      assumi(tagE(r,3));
      obbligoIndice(r,i);
      if (scrittura) {
        // change contenitori-verify: prima il congelamento, poi il tipo dell'elemento (come elemento())
        if (r.di=="#array") { obbligoModificabile(r); obbligoElemento(r,cima()); }
        Val v=pop(); pop(); pop(); scritturaContenitore(r,nullptr); v.elementi.reset(); push(v);
      }
      else { pop(); pop(); push(elementoLetto(r)); }
      return true;
    }
    if (r.di=="#dict") {
      assumi(tagE(r,3));
      stampaEffetti(i);                                    // change metodo-print: la chiave e' il suo testo
      if (scrittura) {
        obbligoModificabile(r); obbligoElemento(r,cima());
        Val v=pop(); Val k=pop(); pop(); scritturaContenitore(r,&k); v.elementi.reset(); push(v);
      }
      else { obbligoChiave(r,i); pop(); pop(); push(elementoLetto(r)); }
      return true;
    }
    if (r.di.compare(0,3,"#e:")==0) return false;
    // change modulo-zip: z["a.txt"], un MemFile in lettura. Che il file ci sia non si sa mai
    if (r.di=="#zip" && !scrittura) {
      assumi(tagE(r,3));
      bool ap=false;
      string ok=eAnd(modoFile(r,2,ap),accettaBI("str!",i,ap));
      bool prima=erroreCerto;
      obbligo("key",C().def("Bool",eAnd(ok,C().nuovo("Bool","b"))),ap?"false":C().def("Bool",eNot(ok)),false,ap);
      erroreCerto|=prima;
      pop(); pop();
      push(fileNuovo("#memfile","1",false));
      return true;
    }
    // un altro genere (stringa, float, data...): slice not implemented
    bool prima=erroreCerto;
    obbligo("index","false","true",true,r.approx);
    erroreCerto|=prima;
    if (scrittura) { Val v=pop(); pop(); pop(); push(v); }
    else { pop(); pop(); push(nuovoDi(C(),T_UNK,true)); }
    return true;
  }

  // l'identita' di un oggetto come termine (dichiarata la prima volta che serve)
  string idTermine(const Val& v){
    if (v.id.empty()) return C().nuovo("Int","on");   // "on": "o<n>" sono le identita' (nuovaIdentita)
    C().dichiara("(declare-const "+v.id+" Int)",v.id);
    if (eIdEnum(v.id) && C().dichiarati.insert("val:"+v.id).second) C().assioma("(= "+v.id+" (- "+v.id.substr(2)+"))");
    return v.id;
  }
  // ---- change init-e-valori-enum-verify: i valori degli enum

  // il nome dell'enum di un genere #e:... uguale da ogni modulo
  static string chiaveEnum(const string& genere){
    string e=genere.substr(3), loc;
    Modulo* q=moduloDiNome(e,loc);
    return q?q->nomeQ+" "+loc:M->nomeQ+" "+e;
  }
  // l'identita' di v, un valore non nil dell'enum: quella di uno dei suoi valori (se non si sa quale, l'ultimo quando
  // non e' nessuno degli altri: cosi' nessun modello inventa un valore che l'enum non ha). "" se non si conosce
  string idDiEnum(const Val& v){
    if (v.id.empty() || eIdEnum(v.id)) return v.id;
    decltype(enumModulo)::mapped_type vals;
    if (!valoriEnum(v.di.substr(3),vals) || vals.empty()) return "";
    string ch=chiaveEnum(v.di), p=idTermine(v), r;
    for (const string& n:vals) {
      Val w; w.id=identitaEnum(ch,n);
      string t=idTermine(w);
      r=r.empty()?t:eIte(eEq(p,t),t,r);
    }
    return C().def("Int",r);
  }
  // a = b fra due valori di enum (non nil), "" se non si decide
  string ugualiEnum(const Val& a,const Val& b){
    if (a.tipo || b.tipo || !eEnum(a.di) || !eEnum(b.di)) return "";
    if (chiaveEnum(a.di)!=chiaveEnum(b.di)) return "false";
    string x=idDiEnum(a), y=idDiEnum(b);
    if (x.empty() || y.empty()) return "";
    if (eIdEnum(x) && eIdEnum(y)) { idTermine(a); idTermine(b); return x==y?"true":"false"; }
    if (eIdEnum(x)) idTermine(a);
    if (eIdEnum(y)) idTermine(b);
    return eEq(x,y);
  }
  // ---- change attributi-verify: i valori degli attributi

  // la versione dello stato per le lunghezze e le chiavi dei contenitori: le scritture di attributi
  // e le creazioni di oggetti non le cambiano (un'unione di madri con la stessa versione nemmeno)
  int sCont(int s){
    for (;;) {
      auto it=C().vers.find(s);
      if (it==C().vers.end()) return s;
      const Ctx::Versione& v=it->second;
      if (v.tipo==1 || v.tipo==3 || v.tipo==5 || v.tipo==6 || v.tipo==9) { s=v.madre; continue; }
      if (v.tipo==4) {
        int r=-1;
        for (int m:v.madri) { int x=sCont(m); if (r<0) r=x; else if (r!=x) return s; }
        return r<0?s:r;
      }
      return s;
    }
  }
  int nuovaVersione(const Ctx::Versione& v){
    int s=++C().versioni;
    C().vers[s]=v;
    return s;
  }
  // l'attributo K dell'oggetto p in una versione base: le funzioni atK_t/i/b/o, con il tipo
  // dichiarato come assioma
  vector<string> baseAttr(const InfoAttr& a,const string& p,int s){
    string nm="at"+to_string(a.K)+"_";
    C().dichiara("(declare-fun "+nm+"t (Int Int) Int)",nm+"t");
    C().dichiara("(declare-fun "+nm+"i (Int Int) Int)",nm+"i");
    C().dichiara("(declare-fun "+nm+"b (Int Int) Bool)",nm+"b");
    C().dichiara("(declare-fun "+nm+"o (Int Int) Int)",nm+"o");
    string args=" "+p+" "+to_string(s)+")";
    vector<string> r={"("+nm+"t"+args,"("+nm+"i"+args,"("+nm+"b"+args,"("+nm+"o"+args};
    if (C().dichiarati.insert("atv:"+r[0]).second) {
      C().assioma("(<= 0 "+r[0]+")"); C().assioma("(<= "+r[0]+" 3)");
      C().assioma(nelRange(r[1]));
      Val v; v.tag=r[0]; v.i=r[1]; v.b=r[2];
      C().assioma(vincolo(conNil(a.d.t),v));     // nil possibile: var T! x senza valore iniziale
      // change attributi-importati: di un'unione, l'etichetta di una delle alternative
      if (a.d.s) { v.opaco=true; limitaUnione(v,*a.d.s); }
    }
    return r;
  }
  // l'attributo K dell'oggetto p nella versione s, risalendo la catena (D4). pulita: ogni scrittura
  // attraversata e' esatta; basi le versioni base raggiunte
  // Il risultato si ricorda: con le versioni 8 le catene attraversano le chiamate, e risalire ogni ramo di ogni
  // unione costerebbe un tempo esponenziale
  vector<string> attrIn(const InfoAttr& a,const string& p,int s,bool& pulita,set<int>& basi){
    pair<pair<int,int>,string> chiave={{a.K,s},p};
    auto f=C().letti.find(chiave);
    if (f==C().letti.end()) {
      Ctx::Letto l;
      l.t=attrIn1(a,p,s,l.pulita,l.basi);
      static const char* sorte[]={"Int","Int","Bool","Int"};
      for (int j=0;j<4;j++) if (l.t[j].size()>300) l.t[j]=C().def(sorte[j],l.t[j]);
      f=C().letti.insert({chiave,l}).first;
    }
    pulita=pulita && f->second.pulita;
    basi.insert(f->second.basi.begin(),f->second.basi.end());
    return f->second.t;
  }
  vector<string> attrIn1(const InfoAttr& a,const string& p,int s,bool& pulita,set<int>& basi){
    auto it=C().vers.find(s);
    // change delega (D16): di un oggetto che puo' delegare ogni scrittura, di un altro oggetto, di un contenitore o di una
    // variabile, puo' cambiare l'attributo; nota: la classe si conosce, e l'attributo e' inoltrato
    bool nota=false, vera=false;
    { auto c=C().classeDi.find(p); if (c!=C().classeDi.end()) { nota=true; InModulo g(c->second.first); vera=casellaVera(c->second.second,a.nome); } }
    // change eventi: dopo un'emissione restano solo gli attributi di chi emette che il modifies non nomina
    if (it==C().vers.end() || it->second.tipo==7 || (it->second.tipo==10 && !(it->second.id==p && it->second.nomi->count(a.nome))) || (it->second.tipo==8 && it->second.nomi->count(a.nome)) ||
        (!vera && (it->second.tipo==2 || it->second.tipo==8 || it->second.tipo==9 || (it->second.tipo==1 && (nota || it->second.id!=p)) ||
                   (it->second.tipo==3 && nota && it->second.id==p)))) { basi.insert(s); return baseAttr(a,p,s); }
    const Ctx::Versione& v=it->second;
    switch (v.tipo) {
      case 1: {
        // change stati-verify: la scrittura di questo stesso oggetto (identita' uguale come termine)
        // decide da sola: le versioni prima non contano
        if (v.K==a.K && C().stessoOggetto(p,v.id)=="true") { if (v.approx) pulita=false; return v.val; }
        vector<string> m=attrIn(a,p,v.madre,pulita,basi);
        if (v.K!=a.K) return m;
        if (v.approx) pulita=false;
        string c=C().stessoOggetto(p,v.id);
        vector<string> r;
        for (int j=0;j<4;j++) r.push_back(eIte(c,v.val[j],m[j]));
        return r;
      }
      case 3: {
        if (C().stessoOggetto(p,v.id)=="true") return {"0","0","false","0"};
        vector<string> m=attrIn(a,p,v.madre,pulita,basi);
        string c=C().stessoOggetto(p,v.id);
        return {eIte(c,"0",m[0]),eIte(c,"0",m[1]),eIte(c,"false",m[2]),eIte(c,"0",m[3])};
      }
      case 4: {
        vector<string> r=attrIn(a,p,v.madri.back(),pulita,basi);
        for (int k=(int)v.madri.size()-2;k>=0;k--) {
          vector<string> m=attrIn(a,p,v.madri[k],pulita,basi);
          for (int j=0;j<4;j++) r[j]=eIte(v.pcs[k],m[j],r[j]);
        }
        return r;
      }
      case 10: {
        vector<string> m=attrIn(a,p,v.madre,pulita,basi);
        if (v.pcs.empty()) return m;
        basi.insert(s);
        vector<string> b=baseAttr(a,p,s), r;
        for (int j=0;j<4;j++) r.push_back(eIte(v.pcs[0],m[j],b[j]));
        return r;
      }
      default: return attrIn(a,p,v.madre,pulita,basi);
    }
  }
  static bool nilEscluso(Ty t){ return t==T_INTN || t==T_BOOLN || t==T_OTHERN || t==T_CLSN; }
  // il nome di un ingresso (parametro, this, un attributo letto all'ingresso) con questa identita'
  string nomeIngresso(const Val& r){
    if (r.id.empty()) return "";
    if (haThis && r.id==thisLegato.id) return nomeThis;
    for (const auto& [n,v]:ingressi) if (v.id==r.id) return n;
    return "";
  }
  // this e' un ingresso qualunque, salvo durante la costruzione (Init e i valori iniziali partono
  // da valori precisi)
  bool thisLibero(){
    if (!u) return false;
    const string& n=u->nome;
    auto finisce=[&](const string& f){ return n.size()>=f.size() && n.compare(n.size()-f.size(),f.size(),f)==0; };
    return !finisce(".Init") && !finisce(".campi.init");
  }
  bool inInizializzatori(){
    return u && u->nome.find(".campi.init")!=string::npos;
  }
  // change uso-prima-assegnazione: r e' this, dentro Init o un inizializzatore: i suoi T! possono non avere ancora un valore
  bool inCostruzione(const Val& r){
    if (!u || !haThis || r.id.empty() || r.id!=thisLegato.id) return false;
    const string& n=u->nome;
    return inInizializzatori() || (n.size()>5 && n.compare(n.size()-5,5,".Init")==0);
  }
  // r e' un'istanza (non la classe, non un tipo) di una classe del modulo con l'attributo n modellato
  static bool istanzaQui(const Val& r){
    return !r.tipo && !r.istTipo && r.classe.empty() && !r.di.empty() && !strchr("#@&",r.di[0]);
  }
  bool attributoDi(const Val& r,const string& n){
    if (r.tipo || r.istTipo || !r.classe.empty() || r.di.empty() || r.di[0]=='#' || r.di[0]=='@' || r.di[0]=='&') return false;
    InfoAttr a;
    return infoAttributo(r.di,n,a);
  }
  // in un metodo di una classe del modulo, un nome nudo che l'unita' non dichiara e che e' un
  // attributo della classe: e' quello di this (methVars: locali, poi membri, poi modulo)
  bool statoNudo(const string& n){
    if (!haThis || !u || !u->metodo || u->classe.empty() || u->nomiDichiarati.count(n) || st.vars.count(n)) return false;
    string o; int sk=0;
    if (membroStato(u->classe,n,o,sk)) {
      bool ap=false;
      string v=catena(o,sk,thisLegato,ap);
      push(vBool(v,ap));
      return true;
    }
    if (metodoMembro(u->classe,n,o,sk)) {
      Val v=vOpaco(); v.ric=make_shared<const Val>(thisLegato); v.suggMet=metodoDiClasse(u->classe,n);
      if (sk>0) { v.statoCls=o; v.statoK=sk; v.statoMet=n; }
      push(v);
      return true;
    }
    return false;
  }
  bool attributoNudo(const string& n,InfoAttr& a){
    if (!haThis || !u || !u->metodo || u->classe.empty() || u->nomiDichiarati.count(n) || st.vars.count(n)) return false;
    return infoAttributo(u->classe,n,a);
  }
  // change attributi-importati: leggere un attributo non esegue codice (vedi attributoEsterno)
  bool attributoNudoEsterno(const string& n,AttrEsterno& a){
    if (!haThis || !u || !u->metodo || u->classe.empty() || u->nomiDichiarati.count(n) || st.vars.count(n)) return false;
    return attributoEsterno(u->classe,n,true,a);
  }
  Val leggiEsterno(const Val& r,const string& n,const AttrEsterno& a){
    pair<int,string> ch(st.stato,r.id+"|"+a.chiave);
    auto f=C().lettiEsterni.find(ch);
    if (!r.id.empty() && f!=C().lettiEsterni.end()) return *f->second;
    Var x; x.t=a.d.t; x.tv=conNil(a.d.t); x.cls=a.d.cls; x.ts=a.d.s;
    Val v=nuovoVar(x,x.tv);
    v.approx=true;
    // come in leggiAttributo: un T! con un valore iniziale non e' nil, ma e' un'ipotesi
    if (nilEscluso(a.d.t) && !a.guardato && !(a.iniziale && inInizializzatori())) C().ipotesiAttributi.push_back(eNot(tagE(v,0)));
    if (raccogliTipi && a.d.s && eUnione(*a.d.s)) v.sugg=a.d.s;
    if (!r.id.empty()) C().lettiEsterni[ch]=make_shared<Val>(v);
    if (a.guardato) { x.v=v; usoDi(x,n); return x.v; }
    return v;
  }
  // una scrittura: il tipo si controlla, poi gli effetti di prima
  void scriviEsterno(const string& n,const AttrEsterno& a,const Val& v){
    if (a.d.t!=T_UNK) controllaTipo(n,a.d.t,a.d.cls,a.d.s,v);
  }
  Val leggiAttributo(const Val& r,const string& n,const InfoAttr& a){
    // change invarianti-classe-verify: un'istanza letta da fuori rispetta i suoi invarianti
    // (un'ipotesi segnalata, alla versione corrente)
    if (!(haThis && r.id==thisLegato.id) && !r.di.empty() && r.di[0]!='#' && r.di[0]!='@' && r.di[0]!='&') ipotesiInvariante(r.di,r);
    string p=idTermine(r);
    bool pulita=true;
    set<int> basi;
    vector<string> t=attrIn(a,p,st.stato,pulita,basi);
    // D9: un T! non e' nil (fuori dalla costruzione, che lo controlla: change uso-prima-assegnazione; in Init, se ha un
    // valore iniziale; gli inizializzatori delle basi girano prima): un fatto su un'istanza esatta (costruita del
    // tutto), altrimenti un'ipotesi segnalata. Non un attributo dentro un with
    bool forse=nilEscluso(a.d.t) && (a.guardato || (inCostruzione(r) && (!a.iniziale || (inInizializzatori() && a.origine==u->classe))));
    if (nilEscluso(a.d.t) && !forse)
      for (int b:basi) {
        string nn=eNot(eEq(baseAttr(a,p,b)[0],"0"));
        if (r.esatta) { if (C().dichiarati.insert("nnf:"+nn).second) C().assioma(nn); }
        else if (C().dichiarati.insert("nnh:"+nn).second) C().ipotesiAttributi.push_back(nn);
      }
    string nome=nomeIngresso(r);
    if (nome=="this" && !thisLibero()) nome.clear();
    bool ingresso=modo==M_UNITA && !nome.empty() && !r.approx;
    // change stati-verify: senza versioni base il valore viene tutto da scritture precise (un oggetto
    // creato qui): esatto anche se non e' un ingresso
    bool esatto=pulita && (basi.empty() || (ingresso && basi.size()==1 && *basi.begin()==statoIngresso && a.libero &&
                !gerarchiaInvarianti(r.di)));
    Val v;
    v.tag=C().def("Int",t[0]); v.i=C().def("Int",t[1]); v.b=C().def("Bool",t[2]);
    v.approx=!esatto;
    Ty ty=a.d.t;
    v.opaco=ty==T_OTHER || ty==T_OTHERN || ty==T_CLS || ty==T_CLSN || ty==T_ANY;
    if (v.opaco && !interoLetterale(t[3])) { v.id=C().def("Int",t[3]); C().dichiarati.insert(v.id); }
    Var x; x.t=ty; x.tv=ty; x.cls=a.d.cls; x.ts=a.d.s; x.v=v;
    segnaClasse(x);
    // change attributi-importati: di un'unione il genere del suo solo oggetto. Senza assiomi sull'etichetta: il valore puo'
    // venire da una scrittura, controllata solo sul suo cammino
    if (a.d.s && eUnione(*a.d.s) && x.v.di.empty()) {
      Val w=vOpaco(); w.tag=C().nuovo("Int","u");
      limitaUnione(w,*a.d.s);
      x.v.di=w.di; x.v.esatta=false;
    }
    // gia' assegnato di certo da questo Init: non torna nil, qualunque codice sia girato nel frattempo
    if (forse && !a.guardato && !inInizializzatori() && pcOra>=0 && certoAssegnato(u->classe,n,0,pcOra)) {
      if (ty==T_INTN) x.v.tag="1";
      else if (ty==T_BOOLN) x.v.tag="2";
      else if (!(x.ts && eUnione(*x.ts))) x.v.tag="3";
      else usoDi(x,n);
    }
    else if (forse) {
      // senza chiamate di mezzo, all'ingresso di Init un T! senza valore iniziale e' nil
      if (inCostruzione(r) && pulita && basi.size()==1 && *basi.begin()==statoIngresso) x.v.approx=false;
      usoDi(x,n);
    }
    // nel controesempio: l'attributo all'ingresso di un ingresso
    if (ingresso && basi.count(statoIngresso)) {
      string q=nome+"."+n;
      bool c=false;
      for (const auto& in:ingressi) if (in.first==q) c=true;
      if (!c) {
        vector<string> b=baseAttr(a,p,statoIngresso);
        Val w; w.tag=b[0]; w.i=b[1]; w.b=b[2]; w.opaco=v.opaco;
        if (eEnum(a.d.cls)) w.di=a.d.cls;
        if (v.opaco) { w.id=C().def("Int",b[3]); C().dichiarati.insert(w.id); }
        ingressi.push_back({q,w});
      }
    }
    return x.v;
  }
  // r.n := v (D5): preciso su this in un metodo o su un'istanza esatta senza invarianti, se
  // l'attributo non e' protetto da uno stato; altrimenti gli effetti di una chiamata
  void scriviAttributo(const Val& r,const string& n,const InfoAttr& a,const Val& v){
    // change stati-verify: un attributo protetto si scrive solo nello stato del suo GUARD
    // (controllaGuardia, prima del controllo di tipo); la scrittura resta precisa se la condizione non
    // ha eseguito chiamate opache
    bool guardiaPulita=!a.guardato;
    if (a.guardato && a.guardiaK>0 && statoGenitore(a.origine,a.guardiaK)>=0) {
      int e0=effettiCatena;
      bool ap=false;
      string g=catena(a.origine,a.guardiaK,r,ap);
      obbligo("state for "+n,g,eNot(g),true,ap);
      guardiaPulita=effettiCatena==e0;
    }
    Var x; x.t=a.d.t; x.tv=a.d.t; x.cls=a.d.cls; x.ts=a.d.s;
    gruppoCorr=nuovoGruppo();
    bool certo=controllaTipo(n,x.t,x.cls,x.ts,v);
    if (!certo && !r.esatta) controllaRistretti(r,classeBase(r.di),n,v);      // change redef-e-liskov
    gruppoCorr=0;
    Val w=certo?nuovoVar(x,x.t):adattaS(x,v);
    // change invarianti-classe-verify: su un'istanza esatta gli invarianti si valutano (D4): la
    // scrittura resta precisa anche se la gerarchia ne ha
    bool suThis=haThis && r.id==thisLegato.id;
    vector<pair<string,int>> inv;
    bool invNoti=r.esatta && invariantiGerarchia(r.di,inv);
    bool preciso=guardiaPulita && !r.id.empty() && (suThis || (r.esatta && (invNoti || !gerarchiaInvarianti(r.di))));
    // su un ricevente non esatto di una classe del modulo con invarianti noti: anche una derivata li
    // ha (calcolaInvarianti), quindi violarli e' un errore certo se la scrittura e' da fuori; che
    // valgano non si sa (una derivata puo' averne altri): l'obbligo si confuta, non si dimostra
    if (!preciso && guardiaPulita && !r.id.empty() && !suThis && !r.esatta && invariantiGerarchia(r.di,inv) && !inv.empty()) {
      ipotesiInvariante(r.di,r);
      Ctx::Versione ver;
      ver.tipo=1; ver.madre=st.stato; ver.K=a.K; ver.id=idTermine(r); ver.val=argomento(w);
      ver.approx=w.approx || certo;
      st.stato=nuovaVersione(ver);
      bool ap=false, noto=false;
      string q=invarianteDi(r.di,r,ap,noto);
      string fuori=haThis?eNot(eEq(idTermine(r),idTermine(thisLegato))):"true";
      obbligo("invariant of "+r.di,C().nuovo("Bool","b"),eAnd(fuori,eNot(q)),false,ap);
    }
    // change reads-modifies: qui il codice eseguito e' quello di invarianti di classi derivate, che non si contano
    if (!preciso) { Muto m; effetti(); return; }
    Ctx::Versione ver;
    ver.tipo=1; ver.madre=st.stato; ver.K=a.K; ver.id=idTermine(r); ver.val=argomento(w);
    ver.approx=w.approx || certo;
    st.stato=nuovaVersione(ver);
    // una scrittura da fuori: l'interprete controlla gli invarianti dopo (dopoScritturaInvariante)
    if (!suThis && invNoti && !inv.empty()) obbligoInvariante(r.di,r);
  }
  // change var-default: il valore vuoto di un tipo (valoreVuoto dell'interprete). 1 noto, 0 il tipo
  // certamente non ne ha uno, -1 non si sa
  int valoreVuoto(const TipoS& T,Val& v){
    switch (T.t) {
      case T_INT: case T_INTN: v=vInt("0"); return 1;
      case T_BOOL: case T_BOOLN: v=vBool("false"); return 1;
      case T_ANY: case T_CLS: case T_CLSN: return 0;
      case T_OTHER: case T_OTHERN: break;
      default: return -1;
    }
    if (T.cls=="#tuple" || T.cls=="|" || T.cls.compare(0,3,"#e:")==0) return 0;
    if (T.cls.empty()) return -1;
    v=vOpacoDi(T.cls.c_str());
    if (T.cls=="#str") v.haTesto=true;
    if (T.cls=="#array" || T.cls=="#dict") {
      v.elementi=make_shared<vector<Val>>();
      nuovoOggetto(v);
      Letterale L; L.stato=st.stato;
      if (T.cls=="#dict") L.completo=true; else L.lun=0;
      letterali[v.id]=L;
    }
    return 1;
  }
  // EMPTY/EMPTY_OF: l'obbligo default of x quando il valore non e' noto
  Val vuotoDi(const string& n,const TipoS& T){
    Val v;
    int r=valoreVuoto(T,v);
    if (r==1) return v;
    string m;
    if (r==0) {
      m=stampaTipoS(T,true);
      if (m.empty()) m=T.cls.compare(0,3,"#e:")==0?nomeCortoEnum(T.cls):T.cls;     // un enum, una classe di un altro modulo
      m=nomeVisibile(n)+": type "+m+" has no default value";
    }
    obbligoFisso("default of "+nomeVisibile(n),r,m);
    // dopo l'errore certo il codice si verifica come se fosse corretto: un valore qualunque del tipo
    Var x; x.t=x.tv=T.t; x.cls=T.cls; x.ts=make_shared<TipoS>(T);
    x.v=nuovoVar(x,r==0?T.t:T_ANY);
    return x.v;
  }
  // un oggetto nuovo (D6): diverso da ogni oggetto raggiungibile prima; con nil la creazione
  // (attributi nil, per una classe senza valori iniziali ne' Init)
  void segnaClasseDi(const Val& o,const string& p){
    string cls=classeBase(o.di), loc;
    if (cls.empty() || strchr("#@&",cls[0])) return;
    Modulo* q=moduloDiNome(cls,loc);
    C().classeDi[p]=q?make_pair(q,loc):make_pair(M,cls);
  }
  // change delega: una variabile di modulo e' cambiata
  void variabileScritta(){
    if (classiLette.empty()) return;
    Ctx::Versione v; v.tipo=9; v.madre=st.stato;
    st.stato=nuovaVersione(v);
  }
  void oggettoNuovo(const Val& o,bool attributiNil){
    string p=idTermine(o);
    auto distinto=[&](const Val& v){
      if (v.id.empty() || v.id==o.id || tagE(v,3)=="false" || eEnum(v.di)) return;
      fattoSulCammino(eNot(eEq(p,idTermine(v))));
    };
    for (const auto& [k,x]:st.vars) distinto(x.v);
    for (const Val& v:st.pila) distinto(v);
    for (const auto& in:ingressi) distinto(in.second);
    if (haThis) distinto(thisLegato);
    C().creati.insert(p);
    segnaClasseDi(o,p);
    if (attributiNil) {
      Ctx::Versione ver; ver.tipo=3; ver.madre=st.stato; ver.id=p;
      st.stato=nuovaVersione(ver);
    }
  }
  // change stati-verify: i valori iniziali letterali di un oggetto appena creato (costruzioneNota):
  // una scrittura precisa per attributo, il letterale adattato al tipo (un valore qualunque del tipo
  // se non entra certamente)
  void valoriIniziali(const Val& o,const vector<pair<string,int>>& ini){
    for (const auto& [an,pc]:ini) {
      InfoAttr a;
      if (!infoAttributo(o.di,an,a)) continue;
      const Ins& x=prg[pc];
      Val lit;
      switch (x.code) {
        case P_INT_CONST: {
          errno=0; char* f=nullptr; long long v=strtoll(x.op.c_str(),&f,10);
          lit=errno==0 && *f=='\0'?vInt(intLit(v)):nuovoDi(C(),T_INTN,true);
          break;
        }
        case P_TRUE: lit=vBool("true"); break;
        case P_FALSE: lit=vBool("false"); break;
        case P_STR_CONST: lit=vOpacoDi("#str"); lit.haTesto=true; lit.testo=x.op; break;
        case P_FLOAT_CONST: lit=vOpacoDi("#float"); break;
        case P_EMPTY_OF: {                      // change var-default
          TipoS T; if (a.d.s) T=*a.d.s; else { T.t=a.d.t; T.cls=a.d.cls; }
          if (valoreVuoto(T,lit)!=1) lit=nuovoDi(C(),T_ANY,true);
          break;
        }
        default: break;                         // NIL
      }
      Var xv; xv.t=a.d.t; xv.tv=a.d.t; xv.cls=a.d.cls; xv.ts=a.d.s;
      TipoS T; if (a.d.s) T=*a.d.s; else { T.t=a.d.t; T.cls=a.d.cls; }
      bool ap=false;
      Val w=entra(T,lit,ap)=="true"?adattaS(xv,lit):nuovoVar(xv,xv.t);
      Ctx::Versione ver;
      ver.tipo=1; ver.madre=st.stato; ver.K=a.K; ver.id=idTermine(o); ver.val=argomento(w); ver.approx=w.approx;
      st.stato=nuovaVersione(ver);
    }
  }

  // ---- change stati-verify: gli stati delle classi

  // la condizione dello stato k di cls sul ricevente r: il result della func nascosta with.<k>
  // eseguita con this = r su una copia dello stato (come le leggi: nessun obbligo registrato, un
  // errore certo chiude il cammino). pc: le ipotesi della valutazione (nessun errore); una chiamata
  // opaca nella condizione da' i suoi effetti a chi valuta
  struct Cond { string v, pc="true"; bool approx=false; };
  map<string,Cond> memoCatena;
  int effettiCatena=0;
  Cond condizione(const string& cls,int k,const Val& r){ return condizioneUnita(cls+".with."+to_string(k),r); }
  Cond condizioneUnita(const string& nu,const Val& r){
    Cond c;
    string chiave=nu+" "+idTermine(r)+" "+to_string(st.stato);
    auto m=memoCatena.find(chiave);
    if (m!=memoCatena.end()) return m->second;
    auto ui=unitaPerNome.find(nu);
    if (ui==unitaPerNome.end() || !unita[ui->second].ok || profondita>=3 || catenaInCorso.count(nu)) {
      if (registro && !registroMuto) ignoto(true,true);
      c.v=C().nuovo("Bool","b"); c.approx=true; return c;
    }
    Unita& g=unita[ui->second];
    Esec f(ctx,true,&g);
    f.modo=modo; f.modoLegge=true; f.profondita=profondita+1;
    f.rigaChiamata=rigaChiamata; f.seqChiamata=seqChiamata;
    f.st.stato=st.stato; f.statoIngresso=statoIngresso;
    f.haThis=true; f.thisLegato=r; f.thisConforme=forseConforme(r);
    string nt=nomeIngresso(r);
    if (nt=="this" && !thisLibero()) nt.clear();
    f.nomeThis=nt;
    f.ingressi=ingressi; f.letterali=letterali; f.lunEsatte=lunEsatte;
    if (funzione) for (const auto& kv:st.vars) if (kv.first.compare(0,2,"m:")==0) f.st.vars.insert(kv);
    Var rv; rv.t=T_BOOL; rv.tv=T_BOOL; rv.v=vNil();
    f.st.vars["result"]=rv;
    size_t nIngr=ingressi.size();
    catenaInCorso.insert(nu);
    bool interrotto=false;
    try { f.esegui(g.corpo,g.fine); } catch (Interrotto&) { interrotto=true; }
    catenaInCorso.erase(nu);
    if (interrotto) { c.v=C().nuovo("Bool","b"); c.approx=true; return c; }
    if (!f.st.vivo) { c.v="false"; c.pc="false"; return c; }   // sbaglia sempre: l'interprete si ferma
    auto it=f.st.vars.find("result");
    Val v=it==f.st.vars.end()?vNil():it->second.v;
    c.v=C().def("Bool",eAnd(tagE(v,2),v.b));
    c.pc=f.st.pc;
    c.approx=v.approx || f.st.approx;
    for (size_t j=nIngr;j<f.ingressi.size();j++) ingressi.push_back(f.ingressi[j]);
    effettiDone();
    if (f.st.stato!=st.stato) { effettiCatena++; c.approx=true; Muto m(true,true); effetti(); }   // gia' registrati da f
    else memoCatena[chiave]=c;
    return c;
  }
  // change with-verify: l'unita' nascosta del predicato del WITH_TYPE in k
  static Unita& unitaDelWith(int k){
    auto it=unitaWith.find(k);
    if (it!=unitaWith.end()) return it->second;
    Unita g;
    g.nome="with@"+to_string(k); g.inizio=k; g.corpo=k+1; g.fine=fineDi[k]; g.testaFine=g.corpo; g.codaInizio=g.fine;
    g.nomiDichiarati.insert("this");
    return unitaWith[k]=g;
  }
  // il predicato non legge variabili del modulo e non chiama niente: vale per un valore finche' il
  // valore non cambia (un'ipotesi anche lontano dal controllo)
  static bool predicatoStabile(int k){
    for (int j=k+1;j<fineDi[k];j++) {
      int c=prg[j].code;
      if (c==P_CALL || c==P_LOADX || c==P_SLICE || c==P_MULTISLICE || c==P_IS || c==P_CASE_TYPE || c==P_CASE_STATE) return false;
      if ((c==P_LOAD || c==P_LOAD_LOCAL || c==P_LOAD_MODULE) && primaParola(prg[j].op)!="this") {
        string n=primaParola(prg[j].op);
        if (tipiModulo.count(n) || !(funcModulo.count(n) || classiModulo.count(n) || aliasModulo.count(n) || enumModulo.count(n))) return false;
      }
    }
    return true;
  }
  // change with-verify: il predicato del tipo with in k su v, come withType::valuta: this e' v, i nomi
  // del modulo sono visibili (letti dallo stato del chiamante). v vale true se il predicato da' true;
  // pc e' la condizione per arrivare alla fine senza errori (un errore fa fallire il controllo)
  Cond predicatoWith(int k,const Val& v){
    Cond c;
    string nu="with@"+to_string(k);
    string chiave=nu+" "+M->nomeQ+" "+idTermine(v)+" "+to_string(st.stato);
    auto m=memoCatena.find(chiave);
    if (m!=memoCatena.end()) return m->second;
    // il predicato e' nel p-code del modulo corrente; da codice di un altro modulo (una chiamata
    // verso q) le variabili lette sarebbero quelle sbagliate: non si sa
    if (casa!=M || k<0 || k>=(int)prg.size() || prg[k].code!=P_WITH_TYPE || profondita>=3 || catenaInCorso.count(nu)) {
      if (registro && !registroMuto) ignoto(true,true);
      c.v=C().nuovo("Bool","b"); c.approx=true; return c;
    }
    Unita& g=unitaDelWith(k);
    Esec f(ctx,true,&g);
    f.modo=modo; f.modoLegge=true; f.profondita=profondita+1;
    f.rigaChiamata=rigaChiamata; f.seqChiamata=seqChiamata;
    f.st.stato=st.stato; f.statoIngresso=statoIngresso;
    f.ingressi=ingressi; f.letterali=letterali; f.lunEsatte=lunEsatte;
    f.haThis=haThis; f.thisLegato=thisLegato; f.thisConforme=thisConforme;
    Var tv; tv.t=T_ANY; tv.tv=T_ANY; tv.v=v; tv.cost=true;
    f.st.vars["this"]=tv;
    // i nomi del modulo che il predicato legge (LOAD x in un tipo scritto in una funzione, LOAD_LOCAL
    // in un type del modulo): il valore che hanno qui, con il nome semplice e come slot m:
    for (int j=g.corpo;j<g.fine;j++) {
      int cj=prg[j].code;
      if (cj!=P_LOAD && cj!=P_LOAD_LOCAL && cj!=P_LOAD_MODULE) continue;
      string n=primaParola(prg[j].op);
      if (n=="this" || f.st.vars.count(n)) continue;
      Var x;
      bool trovato=false;
      if (funzione) {
        if (!u_dichiara(n) && (tipiModulo.count(n) || funcModulo.count(n) || classiModulo.count(n) || costModulo.count(n))) {
          x.t=T_ANY; x.tv=T_ANY; x.v=leggiModulo(n); trovato=true;
        }
      } else {
        auto it=st.vars.find(n);
        if (it!=st.vars.end()) { x=it->second; trovato=true; }
      }
      if (trovato) { x.cost=true; f.st.vars[n]=x; f.st.vars["m:"+n]=x; }
    }
    f.st.pc=st.pc;
    size_t nIngr=ingressi.size();
    catenaInCorso.insert(nu);
    bool interrotto=false;
    try { f.esegui(g.corpo,g.fine); } catch (Interrotto&) { interrotto=true; }
    catenaInCorso.erase(nu);
    if (interrotto || (f.st.vivo && f.st.pila.empty())) { c.v=C().nuovo("Bool","b"); c.approx=true; return c; }
    if (!f.st.vivo) { c.v="false"; c.pc="false"; return c; }    // un errore certo: il controllo fallisce
    Val r=f.st.pila.back();
    c.v=C().def("Bool",eAnd(tagE(r,2),r.b));                     // non un bool: "the predicate is not a bool"
    c.pc=f.st.pc;
    c.approx=r.approx || f.st.approx;
    for (size_t j=nIngr;j<f.ingressi.size();j++) ingressi.push_back(f.ingressi[j]);
    effettiDone();
    if (f.st.stato!=st.stato) { c.approx=true; Muto m(true,true); effetti(); }
    else memoCatena[chiave]=c;
    return c;
  }
  // change with-verify: v sta nel tipo with T (la base con le regole di entra o di is, poi il
  // predicato, che si valuta solo dove la base accetta)
  string conPredicato(const TipoS& T,const Val& v,const string& base,bool& approx){
    if (base=="false") return base;
    Val w=v;
    // con una base float il predicato vede il valore promosso
    TipoS B=T; B.with=-1;
    if ((B.t==T_OTHER || B.t==T_OTHERN) && B.cls=="#float" && tagE(v,1)!="false") { w=vOpacoDi("#float"); w.approx=true; }
    Cond c=predicatoWith(T.with,w);
    approx|=c.approx;
    // il pc del predicato contiene le sue ipotesi di assenza di errori: valgono solo dove si valuta
    return C().def("Bool",eAnd(base,eAnd(c.pc,c.v)));
  }
  // la catena dello stato k di cls su r, dalla piu' esterna (classObj::statoVale): vera se l'istanza
  // e' nello stato. Una condizione si valuta solo se le esterne sono vere, e solo quando vale quando:
  // le sue ipotesi valgono li'
  string catena(const string& cls,int k,const Val& r,bool& approx,const string& quando="true"){
    approx|=r.approx;
    vector<int> ks;
    for (int j=k,n=0;j>0 && n<100;n++) {
      ks.insert(ks.begin(),j);
      j=statoGenitore(cls,j);
      if (j<0) { approx=true; return C().nuovo("Bool","b"); }
    }
    string pre=quando, tutto="true";
    for (int j:ks) {
      Cond c=condizione(cls,j,r);
      approx|=c.approx;
      if (c.pc!="true") assumi(eOr(eNot(pre),c.pc));
      tutto=eAnd(tutto,c.v);
      pre=eAnd(pre,c.v);
    }
    return C().def("Bool",tutto);
  }
  // l'obbligo state of C.m alla chiamata di un metodo protetto: confutabile solo su un ricevente
  // esatto (su una derivata il metodo puo' essere ridefinito fuori dagli stati: nessun controllo)
  // change invarianti-classe-verify: gli invarianti di cls su r (le funzioni nascoste invariant.<k> di
  // ogni classe della gerarchia, con this = r), valutati quando vale quando. noto false: la gerarchia
  // non e' nota (un bool qualunque)
  string invarianteDi(const string& cls,const Val& r,bool& approx,bool& noto,const string& quando="true"){
    vector<pair<string,int>> inv;
    noto=invariantiGerarchia(cls,inv);
    approx|=r.approx;
    if (!noto) { approx=true; return C().nuovo("Bool","b"); }
    string pre=quando, tutto="true";
    for (auto& [c,k]:inv) {
      Cond d=condizioneUnita(c+".invariant."+to_string(k),r);
      approx|=d.approx;
      if (d.pc!="true") assumi(eOr(eNot(pre),d.pc));
      tutto=eAnd(tutto,d.v);
      pre=eAnd(pre,d.v);
    }
    return C().def("Bool",tutto);
  }
  // la gerarchia e' nota e ha invarianti (una gerarchia non nota, con basi generiche o di altri
  // moduli, non da' obblighi: verify non sa se ne ha)
  bool haInvarianti(const string& cls){
    vector<pair<string,int>> inv;
    return invariantiGerarchia(cls,inv) && !inv.empty();
  }
  // l'obbligo invariant of C su r (la classe dell'unita' per this, altrimenti quella di r)
  void obbligoInvariante(const string& cls,const Val& r){
    bool ap=false, noto=false;
    string v=invarianteDi(cls,r,ap,noto);
    obbligo("invariant of "+cls,v,noto?eNot(v):"false",noto,ap);
  }
  // l'ipotesi segnalata: l'invariante vale su r (quando r e' un'istanza)
  set<string> invAssunti;
  void ipotesiInvariante(const string& cls,const Val& r){
    if (!haInvarianti(cls)) return;
    string chiave=cls+" "+idTermine(r)+" "+to_string(st.stato);
    if (!invAssunti.insert(chiave).second) return;
    bool ap=false, noto=false;
    string q=tagE(r,3);
    string v=invarianteDi(cls,r,ap,noto,q);
    if (!noto) return;
    string h=eOr(eNot(q),v);
    if (C().dichiarati.insert("inv:"+h).second) C().ipotesiAttributi.push_back(h);
  }
  // fine di un metodo (e di Init): l'invariante su this
  void invarianteAllaFine(){
    if (u && eDone(u->nome)) return;                       // change done-e-call: dopo Done non si controllano
    if (st.vivo && u) for (int k=u->fine;k>=u->corpo;k--) if (prg[k].code==P_LINE) { riga=(int)prg[k].n; break; }
    invarianteQui();
  }
  // change uso-prima-assegnazione: alla fine di Init ogni attributo T! ha un valore. All'ingresso sono nil
  void valoriAllaFine(){
    if (!u || !u->metodo || u->classe.empty() || u->nome!=u->classe+".Init" || !haThis || !st.vivo || modo!=M_UNITA) return;
    for (int k=u->fine;k>=u->corpo;k--) if (prg[k].code==P_LINE) { riga=(int)prg[k].n; break; }
    vector<MembroClasse> senza;
    if (!attributiSenza(u->classe,senza)) return;
    for (const MembroClasse& m:senza) {
      string nome="value of "+u->classe+"."+m.nome;
      InfoAttr a;
      if (certoAssegnato(u->classe,m.nome)) { obbligoFisso(nome,1,""); continue; }
      if (!infoAttributo(u->classe,m.nome,a)) { obbligoFisso(nome,-1,""); continue; }
      string p=idTermine(thisLegato);
      bool pulita=true; set<int> basi;
      vector<string> v=attrIn(a,p,st.stato,pulita,basi);
      string entra=eEq(baseAttr(a,p,statoIngresso)[0],"0"), nil=eEq(v[0],"0");
      bool noto=pulita && (basi.empty() || (basi.size()==1 && *basi.begin()==statoIngresso));
      obbligo(nome,eOr(eNot(entra),eNot(nil)),eAnd(entra,nil),true,!noto);
    }
  }
  // alla costruzione di una classe che non ha un Init suo (se lo ha, gli obblighi sono della sua unita')
  void valoriCostruzione(const string& cls,const string& qual){
    vector<MembroClasse> senza;
    if (!attributiSenza(cls,senza)) return;
    string in=classeDiInit(cls);
    if (in==cls) return;
    vector<MembroClasse> base;
    vector<pair<string,int>> ini;
    bool codice=!in.empty() || !costruzioneNota(cls,ini,0);     // codice che potrebbe assegnarlo
    if (!in.empty()) {
      string loc; Modulo* q=moduloDiNome(in,loc);
      InModulo g(q?q:M);
      attributiSenza(q?loc:in,base);
    }
    for (const MembroClasse& m:senza) {
      bool sua=false;
      for (const MembroClasse& b:base) if (b.nome==m.nome && b.tipoDa==m.tipoDa && b.mod==m.mod) sua=true;
      if (sua || certoAssegnato(cls,m.nome)) continue;
      obbligoFisso("value of "+qual+cls+"."+m.nome,codice?-1:0,codice?"":cls+": attribute "+m.nome+" has no value");
    }
  }
  void valoriCostruzioneIn(Modulo* q,const string& loc){
    InModulo g(q);
    valoriCostruzione(loc,q->nomeQ+".");
  }
  // dopo inherited(...) in Init: la base ha dato un valore ai suoi (l'obbligo e' suo: qui un'ipotesi segnalata)
  void dopoInitBase(const string& cls){
    vector<MembroClasse> senza;
    if (!haThis || !attributiSenza(cls,senza)) return;
    for (const MembroClasse& m:senza) {
      InfoAttr a;
      if (!infoAttributo(cls,m.nome,a)) continue;
      bool pulita=true; set<int> basi;
      vector<string> v=attrIn(a,idTermine(thisLegato),st.stato,pulita,basi);
      C().ipotesiAttributi.push_back(eOr(eNot(st.pc),eNot(eEq(v[0],"0"))));
    }
  }
  void invarianteQui(){
    if (u && u->evento) return;                             // change eventi: si controlla a ogni emissione
    if (!u || !u->metodo || u->classe.empty() || !haThis || !st.vivo || modo!=M_UNITA) return;
    string m=u->nome.substr(u->classe.size()+1);
    if (m.find('.')!=string::npos) return;                  // with.<k>, invariant.<k>, campi.init
    if (!haInvarianti(u->classe)) return;
    if (membroLocale(u->classe,m)) return;
    obbligoInvariante(u->classe,thisLegato);
  }

  void obbligoStato(const Val& callee){
    const Val& r=*callee.ric;
    bool ap=false;
    string v=catena(callee.statoCls,callee.statoK,r,ap);
    bool esatto=r.esatta;
    obbligo("state of "+callee.statoCls+"."+callee.statoMet,v,esatto?eNot(v):"false",esatto,ap);
  }

  // un argomento come quattro termini normalizzati: etichetta, intero, bool, identita' (ognuno
  // conta solo per la sua etichetta, cosi' due valori uguali danno termini uguali)
  vector<string> argomento(const Val& v){
    string t1=tagE(v,1), t2=tagE(v,2), t3=tagE(v,3);
    string i=t1=="false"?"0":t1=="true"?v.i:eIte(t1,v.i,"0");
    string b=t2=="false"?"false":t2=="true"?v.b:eIte(t2,v.b,"false");
    string o=t3=="false"?"0":t3=="true"?idTermine(v):eIte(t3,idTermine(v),"0");
    return {v.tag,i,b,o};
  }
  // r e' il risultato della chiamata della func pura di chiave ch: r = F(stato, impl, argomenti).
  // E' un fatto (una func pura e' una funzione dei suoi argomenti e, se ne riceve oggetti, dello
  // stato), quindi un assioma; l'applicazione si registra per le leggi
  void applica(const string& ch,const Val* impl,const vector<Val>& arg,const Val& r,int stato){
    auto f=funzPure.find(ch);
    if (f==funzPure.end() || (int)arg.size()!=f->second.npar) return;
    for (const Val& a:arg) if (a.tipo || a.istTipo) return;
    if (impl && (impl->tipo || impl->istTipo)) return;
    auto ap=make_shared<Applicazione>();
    ap->chiave=ch; ap->stato=stato;
    string args, sorte;
    if (f->second.stato) { args+=" "+to_string(stato); sorte+=" Int"; }
    if (impl) {
      ap->conImpl=true; ap->impl=*impl;
      if (ap->impl.id.empty()) ap->impl.id=nuovaIdentita();
      args+=" "+idTermine(ap->impl); sorte+=" Int";
    }
    for (const Val& a0:arg) {
      Val a=a0;
      if (a.id.empty() && tagE(a,3)!="false") a.id=nuovaIdentita();
      for (const string& t:argomento(a)) args+=" "+t;
      sorte+=" Int Int Bool Int";
      ap->args.push_back(a);
    }
    string F="ap"+to_string(f->second.k);
    string dom="("+(sorte.empty()?string():sorte.substr(1))+")";
    C().dichiara("(declare-fun "+F+"t "+dom+" Int)",F+"t");
    C().dichiara("(declare-fun "+F+"i "+dom+" Int)",F+"i");
    C().dichiara("(declare-fun "+F+"b "+dom+" Bool)",F+"b");
    auto app=[&](const string& s){ return args.empty()?F+s:"("+F+s+args+")"; };
    C().assioma(eEq(r.tag,app("t")));
    C().assioma(eEq(r.i,app("i")));
    C().assioma(eEq(r.b,app("b")));
    ap->risultato=r;
    C().applicazioni.push_back(ap);
  }

  // ---- change generatori

  // il codice [a,b) contiene un for each che puo' percorrere un generatore, cioe' eseguire codice qualunque: il
  // ciclo gia' aperto (il suo FOREACH_INIT e' prima di a) lo sa foreachGen; per uno dentro si guarda da
  // dove viene la collezione: un letterale o una variabile di un tipo che non e' un generatore ne' una classe
  bool forseGeneratori(int a,int b){
    int aperti=0;
    for (int k=a;k<b;k++) {
      if (prg[k].code==P_FOREACH_INIT) {
        aperti++;
        if (prg[k].op=="2") return true;
        const Ins& x=prg[k-1];
        if (x.code==P_ARRAY || x.code==P_DICT || x.code==P_TUPLE) continue;
        if (x.code!=P_LOAD_LOCAL && x.code!=P_LOAD_MODULE) return true;
        string n=primaParola(x.op);
        auto it=st.vars.find(x.code==P_LOAD_MODULE && funzione?"m:"+n:n);
        string g;
        if (it!=st.vars.end()) g=it->second.cost?it->second.v.di:it->second.cls;
        else if (x.code==P_LOAD_MODULE || !funzione) { auto c=clsModulo.find(n); if (c!=clsModulo.end()) g=c->second; }
        if (g.empty() && enumModulo.count(n)) continue;
        if (g.empty() || g=="#generator" || g[0]!='#') return true;     // un'istanza: change iterable
      } else if (prg[k].code==P_FOREACH_NEXT && --aperti<0) {
        aperti=0;
        auto g=foreachGen.find(st.pila.size());
        if (g==foreachGen.end() || g->second!=0) return true;
      }
    }
    return false;
  }
  // la versione dello stato per la fine dei generatori: cambia solo con codice sconosciuto (effetti) e
  // con Next, Eof, Close; non con le scritture in oggetti e contenitori
  int sGen(int s){
    for (;;) {
      auto it=C().vers.find(s);
      if (it==C().vers.end()) return s;
      const Ctx::Versione& v=it->second;
      if ((v.tipo>=1 && v.tipo<=3) || v.tipo==5 || v.tipo==6 || v.tipo==9) { s=v.madre; continue; }
      if (v.tipo==4) {
        int r=-1;
        for (int m:v.madri) { int x=sGen(m); if (r<0) r=x; else if (r!=x) return s; }
        return r<0?s:r;
      }
      return s;
    }
  }
  // i cicli (la LABEL della testa) il cui corpo non tocca il modo di nessun file: lo si vede dalle esecuzioni in
  // silenzio prima della verifica, che ne sanno di meno e quindi non trovano meno effetti. modiPersi conta gli effetti
  vector<pair<int,pair<int,long>>> cicliAperti;
  // ---- change istruzione-state: il modo di un file: 0 chiuso, 1 in lettura, 2 in scrittura, 3 tutti e due. Le versioni 5
  // (Open, Close, SetText, un file nuovo) danno il modo di un file, le 6 (un Done) lo fanno dimenticare a tutti; le
  // altre che non sono basi non lo cambiano. esatto: il modo viene solo da versioni 5 di questo file
  string modoIn(const string& p,int s,bool& esatto){
    auto it=C().vers.find(s);
    if (it!=C().vers.end() && it->second.tipo!=6 && it->second.tipo!=8 && it->second.tipo!=10) {
      const Ctx::Versione& v=it->second;
      if (v.tipo==5) {
        string c=eEq(p,v.id);
        if (c=="true") { if (v.approx) esatto=false; return v.val[0]; }
        if (v.approx) esatto=false;
        return eIte(c,v.val[0],modoIn(p,v.madre,esatto));
      }
      if (v.tipo==4) {
        string r=modoIn(p,v.madri.back(),esatto);
        for (int k=(int)v.madri.size()-2;k>=0;k--) r=eIte(v.pcs[k],modoIn(p,v.madri[k],esatto),r);
        return r;
      }
      return modoIn(p,v.madre,esatto);
    }
    esatto=false;
    C().dichiara("(declare-fun modo (Int Int) Int)","modo");
    string m="(modo "+p+" "+to_string(s)+")";
    if (C().dichiarati.insert("lim:"+m).second) C().assioma("(<= 0 "+m+" 3)");
    return m;
  }
  // f (un file, quando ha etichetta 3) e' nello stato k
  string modoFile(const Val& f,int k,bool& approx){
    if (f.id.empty()) { approx=true; return C().nuovo("Bool","b"); }
    bool esatto=true;
    string m=modoIn(idTermine(f),st.stato,esatto);
    if (!esatto || f.approx) approx=true;
    string r=eSocket(f.di)?eEq(m,to_string(k)):k==0?eNot(eEq(m,"0")):k==1?eEq(m,"0"):k==2?eOr(eEq(m,"1"),eEq(m,"3")):eOr(eEq(m,"2"),eEq(m,"3"));
    return r=="true" || r=="false"?r:C().def("Bool",r);
  }
  void scriviModo(const Val& f,const string& m,bool approx){
    modiPersi++;
    Ctx::Versione v; v.tipo=5; v.madre=st.stato; v.id=idTermine(f); v.val={m}; v.approx=approx;
    st.stato=nuovaVersione(v);
  }
  Val fileNuovo(const char* genere,const string& m,bool approx){
    Val v=vOpacoDi(genere);
    nuovoOggetto(v);
    oggettoNuovo(v,false);
    scriviModo(v,m,approx);
    return v;
  }
  // il modo di Open: il letterale (o il default), altrimenti r oppure w/a; "" se non e' un modo
  string modoAperto(const vector<Val>& arg,bool& approx,bool zip=false){
    if (arg.size()<2) return "1";
    if (arg[1].haTesto) return arg[1].testo=="r"?"1":arg[1].testo=="w" || arg[1].testo=="a" || (zip && arg[1].testo=="x")?"2":"";
    approx=true;
    string m=C().nuovo("Int","i");
    C().assioma("(<= 1 "+m+" 2)");
    return m;
  }
  // i metodi di File e MemFile, e file.Open: la condizione sul modo, poi quello nuovo. Nessuno esegue codice del
  // programma, salvo Retrieve (chiamataBuiltin)
  void condizioneFile(const FirmaBI& f,const string& nome,const vector<Val>& arg,const Val* ric){
    static const set<string> leggono={"Read","Next","ReadAll","Eof","Retrieve","RetrieveTerm","RetrieveHeader","QueryHeader",
      "ExtractFile","Extract","OpenFile","Has","Dir"};                  // di Zip (change modulo-zip: zipLeggere, zipScrivere)
    static const set<string> scrivono={"Write","WriteLine","Save","SaveTerm","SaveHeader","CompressFile","Compress"};
    if (f.cont=="Pipe" && f.nome=="Open") return;          // una domanda, non un'apertura
    int k=leggono.count(f.nome)?2:scrivono.count(f.nome)?3:f.nome=="Open" && ric?1:-1;
    if (k>=0 && ric) {
      bool ap=false;
      string v=modoFile(*ric,k,ap);
      preBI("pre of "+nome,v,ap?"false":eNot(v),ap);
    }
    size_t liv=f.nome=="CompressFile"?2:f.nome=="Compress"?7:99;
    if (arg.size()>liv) preIntBI(nome,{&arg[liv]},eAnd(eOp("<=","-1",arg[liv].i),eOp("<=",arg[liv].i,"9")),false);
    if (f.nome=="Open") { bool ap=false; if (modoAperto(arg,ap,f.cont=="Zip" || f.cont=="zip").empty()) preBI("pre of "+nome,"false","true",false); }
  }
  void effettoFile(const FirmaBI& f,const vector<Val>& arg,const Val* ric){
    if (!ric || ((f.cont=="Zip" || f.cont=="Pipe") && f.nome=="Open")) return;       // Zip.Open: dipende dal risultato (chiamataBuiltin)
    bool ap=false;
    string m=f.nome=="Close"?"0":f.nome=="SetText"?"3":f.nome=="Open"?modoAperto(arg,ap):"";
    if (!m.empty()) scriviModo(*ric,m,ap);
  }
  // change modulo-os: gli ingressi e le uscite di os.Exec (capoDi in interpreter.cpp), i parametri 5, 6 e 7. Un Pipe
  // passato a input dev'essere chiuso, e senza wait, o in lettura (una catena); a output e error chiuso. Un File nel modo
  // giusto. prima: i modi dei Pipe prima della chiamata, "" per gli altri valori
  static bool canaleNoto(const Val& a){ return !a.tipo && !a.id.empty() && eFile(a.di) && moduloFile(a.di)!="zip" && moduloFile(a.di)!="socket"; }
  void condizioneExec(const string& nome,const vector<Val>& arg,vector<string>& prima){
    prima.assign(3,"");
    // il comando: un testo va sempre bene, di una lista si sa solo se e' un letterale
    if (!arg.empty() && arg[0].di!="#str" && tagE(arg[0],3)!="false") {
      const Val& c=arg[0];
      string ok="", cattivo="false";
      if (c.di=="#array" && c.elementi) {
        if (c.elementi->empty()) { ok="false"; cattivo="true"; }
        else {
          const Val& p=(*c.elementi)[0];
          if (p.haTesto) { ok=p.testo.empty()?"false":"true"; cattivo=p.testo.empty()?"true":"false"; }
        }
      }
      if (ok.empty()) { bool a=true; ok=ignoto(a); }
      preBI("pre of "+nome,ok,cattivo,cattivo=="false");
    }
    string attesa=arg.size()>2?eAnd(tagE(arg[2],2),arg[2].b):"false";
    bool attesaApprox=arg.size()>2 && arg[2].approx;
    for (int k=0;k<3;k++) {
      if (arg.size()<=(size_t)(5+k)) break;
      const Val& a=arg[5+k];
      string t=tagE(a,3);
      if (t=="false") continue;                              // nil: quello di cpl2
      if (!a.di.empty() && !canaleNoto(a) && !eFile(a.di)) continue;       // gia' un errore del parametro
      if (!canaleNoto(a)) { bool ap=true; preBI("pre of "+nome,eOr(eNot(t),ignoto(ap)),"false",true); continue; }
      bool ap=a.approx;
      string ok;
      if (classeBase(a.di)=="#pipe") {
        bool es=true;
        string m=modoIn(idTermine(a),st.stato,es);
        ap|=!es;
        prima[k]=m;
        ok=k==0?eOr(eEq(m,"1"),eAnd(eEq(m,"0"),eNot(attesa))):eEq(m,"0");
        if (k==0) ap|=attesaApprox;
        // lo stesso Pipe in ingresso e in uscita
        if (k>0 && !arg[5].id.empty() && tagE(arg[5],3)!="false")
          ok=eAnd(ok,eNot(eAnd(tagE(arg[5],3),eEq(idTermine(arg[5]),idTermine(a)))));
      } else {
        ok=modoFile(a,k==0?2:3,ap);
        if (classeBase(a.di)=="#memfile") ok="false";
        else if (!a.esatta) { bool b=true; ok=eAnd(ok,ignoto(b)); }          // puo' essere un MemFile
      }
      ok=eOr(eNot(t),ok);
      preBI("pre of "+nome,ok,ap?"false":eNot(ok),ap);
    }
  }
  // riuscito (il risultato non e' nil): i Pipe sono aperti, quello di una catena e' chiuso. nil: il programma non e' partito,
  // e non e' cambiato niente, o l'ha interrotto un segnale
  void effettoExec(const vector<Val>& arg,const vector<string>& prima,const Val& r){
    bool ignoti=false;
    for (int k=0;k<3;k++) {
      if (arg.size()<=(size_t)(5+k)) break;
      const Val& a=arg[5+k];
      if (tagE(a,3)=="false") continue;
      scrivo(a.radice);
      if (!canaleNoto(a)) { ignoti=true; continue; }
      if (prima[k].empty()) continue;                        // un File: il modo resta
      string dopo=k==0?eIte(eEq(prima[k],"1"),"0","2"):"1";
      string b=C().nuovo("Bool","b");
      scriviModo(a,C().def("Int",eIte(eOr(eNot(tagE(r,0)),b),dopo,prima[k])),true);
    }
    if (ignoti) { Muto m; effetti(); }
  }
  // change modulo-socket: il modo di un socket e' il suo stato (0 Closed, 1 Bound, 2 Listening, 3 Connected), che cambia
  // solo con Bind, Listen, Connect e Close. Le condizioni sono quelle di socketIn e dei metodi in interpreter.cpp;
  // non si controllano il carattere 0 di Send e i messaggi troppo lunghi
  void condizioneSocket(const FirmaBI& f,const string& nome,const vector<Val>& arg,const Val* ric){
    static const map<string,int> vuole={{"Bind",0},{"Connect",0},{"Listen",1},{"Accept",2},
      {"Send",3},{"Recv",3},{"Write",3},{"ReadLine",3},{"Read",3},{"ReadAll",3}};
    auto k=vuole.find(f.nome);
    if (k==vuole.end() && f.nome!="SetTimeout") return;
    if (k!=vuole.end() && ric) {
      bool ap=false;
      string v=modoFile(*ric,k->second,ap);
      preBI("pre of "+nome,v,ap?"false":eNot(v),ap);
    }
    size_t i=f.nome=="Connect"?1:0;
    if (arg.size()<=i) return;
    const string& a=arg[i].i;
    if (f.nome=="Bind") preIntBI(nome,{&arg[i]},eAnd(eOp("<=","0",a),eOp("<=",a,"65535")),false);
    else if (f.nome=="Connect") preIntBI(nome,{&arg[i]},eAnd(eOp("<=","1",a),eOp("<=",a,"65535")),false);
    else if (f.nome=="Listen") preIntBI(nome,{&arg[i]},eOp("<=","1",a),false);
    else if (f.nome=="Recv" || f.nome=="Read" || f.nome=="SetTimeout") preIntBI(nome,{&arg[i]},eOp("<=","0",a),false);
  }
  void effettoSocket(const FirmaBI& f,Val& r,const Val* ric){
    if (f.nome=="Close" && ric) scriviModo(*ric,"0",false);
    else if (f.nome=="Accept") {                           // nil, o un socket nuovo, connesso
      if (r.id.empty()) r.id=nuovaIdentita();
      nuovoOggetto(r);
      oggettoNuovo(r,false);
      scriviModo(r,"3",false);
    }
    else if (ric && (f.nome=="Bind" || f.nome=="Listen" || f.nome=="Connect")) {
      const char* si=f.nome=="Bind"?"1":f.nome=="Listen"?"2":"3";
      scriviModo(*ric,C().def("Int",eIte(r.b,si,f.nome=="Listen"?"1":"0")),true);
    }
  }
  // cls ("C$k", "#file$k") vale su r, quando r e' un oggetto di quel tipo
  bool moduloLocale(const string& cls){ string loc; return !moduloDiNome(classeBase(cls),loc); }
  string statoVale(const string& cls,const Val& r,bool& approx,const string& quando){
    int k=atoi(cls.c_str()+cls.find('$')+1);
    return cls[0]=='#'?modoFile(r,k,approx):catena(classeBase(cls),k,r,approx,quando);
  }
  void ipotesiStato(const string& cls,const Val& r){
    bool ap=false;
    string t=tagE(r,3);
    assumi(eOr(eNot(t),statoVale(cls,r,ap,t)));
  }
  // lo stato di nome n di r, per state e switch state: 1 cond la condizione (r e' un oggetto), 0 non ce l'ha di certo
  // (msg quello dell'interprete, se la classe e' esatta), -1 non si sa
  int statoNome(const Val& r,const string& n,string& cond,bool& approx,string& msg){
    if (r.tipo || r.istTipo || r.simbolo || !r.classe.empty() || !r.func.empty() || !r.opaco) return 0;
    if (r.di.empty()) return -1;
    if (eFile(r.di)) {
      int k=statoFile(n,eSocket(r.di));
      if (k>=0) { cond=modoFile(r,k,approx); return 1; }
      if (r.esatta) msg="class "+nomeFile(r.di)+" has no state "+n;
      return 0;
    }
    if (strchr("#@&",r.di[0])) return 0;
    string di=classeBase(r.di), o; int k=0;
    if (!moduloLocale(di) || !tabellaCerta(di)) return -1;
    if (membroStato(di,n,o,k)) { cond=catena(o,k,r,approx,tagE(r,3)); return 1; }
    if (!r.esatta) return -1;                                 // una derivata puo' averlo
    msg="class "+nomeModulo+"."+di+" has no state "+n;
    return 0;
  }
  // il generatore g e' finito, qui
  string finito(const Val& g){
    if (g.id.empty()) return C().nuovo("Bool","b");
    C().dichiara("(declare-fun fin (Int Int) Bool)","fin");
    return "(fin "+idTermine(g)+" "+to_string(sGen(st.stato))+")";
  }
  set<string> finCerti;                  // i termini fin certamente veri (dopo Close)
  // il ricevente del LOADX k (Next) e' certamente ancora aperto: un generatore che non finisce, appena
  // creato o in una variabile locale che lo riceve una volta sola e che si usa solo con Next, Eof, for each, e
  // Close (o un try, che puo' averne fermato un errore) solo dove non puo' venire prima di k
  bool sempreAperto(int k,const Val& g){
    if (!g.genInf || k<1) return false;
    if (prg[k-1].code==P_CALL) return true;
    if (prg[k-1].code!=P_LOAD_LOCAL) return false;
    if (modo!=M_UNITA || modoLegge || (funzione && !u)) return false;
    string n=primaParola(prg[k-1].op);
    int a=funzione?u->corpo:0, b=funzione?u->fine:(int)prg.size();
    if (!funzione) {                     // una variabile del modulo: nessun altro codice la vede
      if (M!=&principale) return false;
      for (auto& [p,m]:moduliLetti) {
        if (m->esito!=0) return false;
        for (auto& [w,q]:m->perNome) if (q==&principale) return false;
      }
    }
    auto nomina=[&](int j){
      switch (prg[j].code) {
        case P_LOAD: case P_LOAD_MODULE: case P_LOADREF: case P_STORE: case P_STORE_LOCAL: case P_STORE_MODULE:
        case P_STORE_REF_LOCAL: case P_VAR: case P_BLOCK_VAR: case P_CATCH: case P_FOREACH_VAR: case P_FOREACH_KEY:
        case P_FOR_TO: case P_FOR_DOWNTO: case P_FOR_NEXT: case P_LOAD_LOCAL: case P_VAR_STORE: case P_BLOCK_VAR_STORE:
          return primaParola(prg[j].op)==n;
      }
      return false;
    };
    int d=-1;
    vector<int> chiusi;
    vector<pair<int,int>> cicli;
    for (int j=a;j<b;j++) {
      int c=prg[j].code;
      if (c==P_THISMODULE && !funzione) return false;
      if (c==P_LOADX && prg[j].op=="Retrieve") return false;
      if (!funzione && (c==P_FUNC || c==P_PROC || c==P_EVENT || c==P_CLASS || c==P_GENERIC_CLASS || c==P_WITH_TYPE)) {
        for (int q=j;q<fineDi[j];q++)
          if ((prg[q].code!=P_LOAD_LOCAL && nomina(q)) || prg[q].code==P_THISMODULE || (prg[q].code==P_LOADX && prg[q].op=="Retrieve")) return false;
        j=fineDi[j];
        continue;
      }
      if (c==P_WITH_TYPE) { j=fineDi[j]; continue; }
      if (c==P_GOTO || c==P_IF_FALSE) {
        auto p=posLabel.find((int)prg[j].n);
        if (p!=posLabel.end() && p->second<j) cicli.push_back({p->second,j});
      }
      if (c==P_TRY) {                    // dopo un errore preso da un catch il generatore puo' essere finito
        auto p=posLabel.find(atoi(prg[j].op.c_str()));
        if (p==posLabel.end()) return false;
        chiusi.push_back(p->second);
        continue;
      }
      if (!nomina(j)) continue;
      if (c==P_VAR_STORE || c==P_BLOCK_VAR_STORE) { if (d>=0) return false; d=j; continue; }
      if (c!=P_LOAD_LOCAL || j+1>=b) return false;
      const Ins& y=prg[j+1];
      if (y.code==P_FOREACH_INIT && y.op!="2") continue;
      if (y.code!=P_LOADX || (y.op!="Next" && y.op!="Eof" && y.op!="Close")) return false;
      if (j+2>=b || prg[j+2].code!=P_CALL) return false;
      if (y.op=="Close") chiusi.push_back(j);
    }
    if (d<0 || d>k) return false;
    for (int j:chiusi) {
      if (j<d) continue;
      if (j<k) return false;
      for (auto& [s,e]:cicli) if (s<=j && j<=e && s<=k && k<=e && !(s<=d && d<=e)) return false;
    }
    return true;
  }
  // il codice del generatore g (non si sa quale): gli effetti di una chiamata sconosciuta. Per reads e
  // modifies sono gia' contati se l'ha creato questa unita' con una chiamata nota
  void effettiGeneratore(bool legato){ Muto m(legato); effetti(); }
  // il valore dato da Next, o da un giro di for each
  Val elementoGeneratore(const Val& g){
    if (!g.dich || g.dich->args.size()!=1) return nuovoDi(C(),T_ANY,true);
    const TipoS& T=g.dich->args[0];
    Var x; x.t=x.tv=T.t; x.cls=T.cls; x.ts=make_shared<TipoS>(T);
    Val v=nuovoVar(x,T.t);
    if (T.with>=0 && predicatoStabile(T.with)) { bool ap=false; assumi(entra(T,v,ap)); }
    return v;
  }
  // ---- change thread-a-turno

  // i valori ceduti a un thread, o quelli di una variabile shared alla fine di own: chi li raggiungeva non li puo' piu'
  // usare, e del loro contenuto non si sa niente. Il codice degli altri thread non tocca altro
  void cedi(){
    modiPersi++;
    st.stato=++C().versioni;
    eventoCongelo();
    if (registro) registro->attrIgnoti=registro->contenitori=true;
  }
  // le variabili di un own: un valore qualunque, all'inizio (le altre le hanno cambiate) e alla fine
  void dimenticaShared(const Ins& x,bool inizio){
    for (const string& n:nomiOwn(x)) {
      // letta subito: due rami che la leggono per primi (una condizione con and) devono vedere lo stesso valore
      if (funzione) { st.vars.erase("m:"+n); if (inizio && tipiModulo.count(n)) leggiModulo(n); continue; }
      auto it=st.vars.find(n);
      if (it!=st.vars.end()) { it->second.v=rifatto(it->second); segnaClasse(it->second); }
    }
  }
  void fineOwn(int k){
    int prof=0;
    for (int j=k-1;j>=0;j--) {
      if (prg[j].code==P_ENDOWN) prof++;
      if (prg[j].code==P_OWN && prof--==0) { dimenticaShared(prg[j],false); break; }
    }
    cedi();
  }
  // start f(...): gli argomenti e la testa di f come in una chiamata, poi un thread. Il corpo gira altrove
  bool avvio=false;
  Val threadNuovo;
  void avvia(int k){
    size_t n=(size_t)prg[k].n;
    const bool conMax=prg[k].op.find('M')!=string::npos;          // change start-max: il numero sta sotto il chiamato
    const bool pool=prg[k].op.find('C')!=string::npos;            // change start-pool
    if (st.pila.size()<n+1+(conMax || pool)) interrompi("stack");
    Val callee=cima((int)n);
    if (conMax || pool) {
      Val m=cima((int)n+1);
      st.pila.erase(st.pila.end()-(ptrdiff_t)(n+2));
      TipoS T; T.t=T_INTN;
      controllaTipo(pool?"pool":"max",T_INTN,"",make_shared<TipoS>(T),m);
      if (pool) { string b=eOp("<=","1",m.i); obbligo("pre of start pool",b,eNot(b),true,m.approx); }
    }
    if (registro) for (size_t j=0;j<=n;j++) {
      const Val& a=cima((int)j);
      if (a.opaco && (j<n || a.ric)) { const Val& o=j<n?a:*a.ric; if (o.radice!=voceNessuna) { scrivo(o.radice); contenutoDi(o); } }
    }
    const int che=nuovoDaStart(callee);
    if (che<0) { threadNuovo=vOpaco(); threadNuovo.approx=true; assumi(tagE(threadNuovo,3)); }      // un thread o un canale
    else {
      TipoS T; T.t=T_OTHERN; T.cls="#thread";
      threadNuovo=vOpacoDi(che?"#channel":"#thread");
      if (!che) threadNuovo.dich=make_shared<const TipoS>(T);       // un thread, non si sa di che tipo e' il risultato
    }
    if (callee.bi<0) obbligoStart(callee,pool?(che==1?"start: pool cannot be used with a generator":""):!conMax?"":che==1?"start: max cannot be used with a generator":dentroOwn(k)?"start: max cannot be used inside own":"");
    else obbligoFisso("start of "+firmeBI[callee.bi].nome,0,"start: only a func, a proc or a method written in cpl2 can be started, not <"+firmeBI[callee.bi].testo+" -- built-in>");
    if (callee.bi<0 && (!callee.func.empty() || !callee.metodo.empty() || !callee.generica.empty()) && !eDone(callee.metodo)) {
      if (registro && !legaChiamata(callee)) ignoto(true,true);
      Muto m;
      avvio=true;
      chiamata1(0,k);
      avvio=false;
      pop();
    } else {
      if (registro && callee.bi<0 && !legaChiamata(callee)) ignoto(true,true);
      st.pila.resize(st.pila.size()-n-1);
    }
    cedi();
    nuovoOggetto(threadNuovo);
    push(threadNuovo);
  }
  // change start-sui-generatori: 1 start da' un canale (un generatore), 0 un thread, -1 non si sa che cosa si lancia
  int nuovoDaStart(const Val& c){
    string n=!c.effF.empty()?c.effF:!c.func.empty()?c.func:!c.metodo.empty()?c.metodo:c.generica;
    Modulo* q=c.modF?c.modF:M;
    if (n.empty() || q->esito!=0) return -1;
    InModulo g(q);
    auto i=unitaPerNome.find(n);
    return i==unitaPerNome.end()?-1:unita[i->second].generatore;
  }
  // le variabili di modulo che f usa, anche attraverso le chiamate: costanti (non contano fra gli effetti) o shared
  // vietato: l'errore di start max, se e' certo
  static bool dentroOwn(int k){
    for (int prof=0;--k>=0;) {
      if (prg[k].code==P_ENDOWN) prof++;
      else if (prg[k].code==P_OWN && prof--==0) return true;
    }
    return false;
  }
  void obbligoStart(const Val& c,const string& vietato){
    if (registro || !st.vivo || modoLegge || modo!=M_UNITA) return;
    if (!c.classe.empty()) {
      obbligoFisso("start of "+c.classe,0,"start: only a func, a proc or a method written in cpl2 can be started, not <class "+(c.classe.find('.')==string::npos?nomeModulo+".":"")+c.classe+">");
      return;
    }
    string n=!c.effF.empty()?c.effF:!c.func.empty()?c.func:!c.metodo.empty()?c.metodo:c.generica;
    Modulo* q=c.modF?c.modF:M;
    string nome=(q!=M?q->nomeQ+".":"")+n;
    vector<const Effetti*> eff;
    bool noto=q->esito==0 && !n.empty();
    vector<shared_ptr<Effetti>> intorno;
    if (noto) {
      InModulo g(q);
      auto i=unitaPerNome.find(n);
      noto=i!=unitaPerNome.end();
      if (noto) {
        eff.push_back(unita[i->second].eff.get());
        if (!contornoMetodo(unita[i->second],c.ric.get(),c.daCls,intorno)) noto=false;
        for (auto& e:intorno) eff.push_back(e.get());
      }
    }
    string certo=vietato, forse;
    for (const Effetti* E:eff) {
      for (int s=0;s<2;s++) for (auto& [v,p]:s?E->scritti:E->letti) {
        if (!v.first || v.first->condivise.count(v.second) || !certo.empty()) continue;
        certo="'"+(v.first==M?"":v.first->nomeQ+".")+v.second+"' is not shared: a thread cannot use it ("+dove(p,"")+")";
      }
      if (forse.empty() && (E->ignotoL || E->ignotoS)) { const Punto& p=E->ignotoL?E->motivoL:E->motivoS; forse=dove(p,"")+": "+p.testo; }
    }
    if (!noto && forse.empty()) forse=n.empty()?"verify does not know what runs in the thread":"it may run code that verify does not follow";
    obbligoFisso(n.empty()?"start":"start of "+nome,!certo.empty()?0:forse.empty()?1:-1,!certo.empty()?certo:forse);
  }
  void metodoThread(const string& n,const Val& t){
    if (n=="Join") { push(vNil()); return; }
    if (n=="Finished") { push(nuovoDi(C(),T_BOOLN,true)); return; }
    // Result: di una proc e' un errore; un valore ceduto, quindi un oggetto che qui non si conosceva
    if (t.dich && t.marchioEsatto && t.dich->args.empty()) {
      bool prima=erroreCerto;
      obbligoFisso("pre of thread.Result",0,"Result: the thread runs a proc, it has no result");
      erroreCerto=prima;
    }
    push(elementoGeneratore(t));
  }
  // change canali: aspettare un canale non cambia niente di cio' che questo codice puo' vedere (il resto sta dietro own). Un
  // canale chiuso da altri non si prevede: Send e Next non danno obblighi
  void metodoCanale(const string& n,const Val& c,const Val& v){
    if (n=="Next") { push(elementoGeneratore(c)); return; }
    if (n=="Eof") { push(nuovoDi(C(),T_BOOLN,true)); return; }
    if (n=="Send") {
      obbligoElemento(c,v);
      if (v.opaco) {                                       // un oggetto: ceduto
        if (registro && v.radice!=voceNessuna) { scrivo(v.radice); contenutoDi(v); }
        cedi();
      }
    }
    push(vNil());
  }
  void metodoGeneratore(const string& n,const Val& g,bool aperto){
    string f=finito(g);
    bool certo=finCerti.count(f)>0;
    if (n=="Eof") {
      if (certo) { push(vBool("true")); return; }
      if (aperto) { effettiGeneratore(g.genLegato); push(vBool("false")); return; }
      effettiGeneratore(g.genLegato);
      string f2=finito(g);
      fattoSulCammino("(=> "+f+" "+f2+")");
      push(vBool(f2,true));
      return;
    }
    if (n=="Next") {
      bool prima=erroreCerto;
      if (certo) obbligo("pre of generator.Next","false","true",true,false);
      else if (aperto) obbligo("pre of generator.Next","true","false",true,false);
      else obbligo("pre of generator.Next",C().def("Bool",eNot(f)),"false",false,true);
      erroreCerto|=prima;
      effettiGeneratore(g.genLegato);
      push(elementoGeneratore(g));
      return;
    }
    // Close: non esegue codice del programma; il generatore e' finito
    st.stato=++C().versioni;
    if (!g.id.empty()) { f=finito(g); fattoSulCammino(f); finCerti.insert(f); }
    push(vNil());
  }

  // ---- il ciclo principale

  void esegui(int a,int b){
    // teste dei cicli: LABEL raggiunte da un salto all'indietro
    for (int k=a;k<b;k++) if (eSalto(prg[k].code)) {
      long long l=prg[k].code==P_CASE || prg[k].code==P_CASE_TYPE || prg[k].code==P_CASE_STATE || prg[k].code==P_FOR_TEST || prg[k].code==P_FOREACH_NEXT ||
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
      while (!cicliAperti.empty() && k>cicliAperti.back().first) {        // la fine di un ciclo: ha toccato i file?
        auto& c=cicliAperti.back().second;
        auto t=cicliFile.insert({{M,c.first},true}).first;
        if (c.second!=modiPersi) t->second=false;
        cicliAperti.pop_back();
      }
      if (x.code==P_LINE) { riga=(int)x.n; if (st.vivo) effettiDone(); continue; }
      if (x.code==P_LABEL) {
        int l=(int)x.n;
        vector<Stato> v;
        auto p=pend.find(l);
        if (p!=pend.end()) { v=p->second; pend.erase(p); }
        if (st.vivo) v.push_back(st);
        unisci(v);
        if (st.vivo && teste.count(l)) {
          // con invarianti: obbligo all'ingresso, havoc, ipotesi (poi la testa non si riesegue)
          auto inv=invarianti(k);
          if (!inv.empty()) eseguiInvarianti(k,1);
          set<string> w; bool mod=false;
          scritti(k,fineCiclo[l]+1,funzione,w,mod);
          if (forseGeneratori(k,fineCiclo[l]+1)) mod=true;
          int prima=st.stato;
          st=havoc(st,w,mod);
          // change istruzione-state: un ciclo che non tocca il modo dei file (while not f.Eof(): ? f.Read()): una base
          // nuova per tutto il resto, ma il modo e' quello di prima
          auto pulito=cicliFile.find({M,k});
          if (inVerifica && pulito!=cicliFile.end() && pulito->second) {
            Ctx::Versione ver; ver.tipo=7; ver.madre=prima;
            st.stato=nuovaVersione(ver);
          }
          if (modo==M_UNITA && !modoLegge && profondita==0) cicliAperti.push_back({fineCiclo[l],{k,modiPersi}});
          if (!inv.empty()) { eseguiInvarianti(k,2); k=inv.back().second; }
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
        if (forseGeneratori(k,fineDi[k]+1)) c.mod=true;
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
      if (x.code==P_FUNC || x.code==P_PROC || x.code==P_EVENT) {
        // nel codice di modulo: la dichiarazione; il corpo e' un'altra unita'
        if (st.vivo) {
          if (x.code==P_FUNC) pop();
          Var v; v.cost=true; v.v=vOpaco(); v.v.func=x.op; v.v.di="&"+x.op; v.v.esatta=true; v.v.id=idFunz(x.op);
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
          Var v; v.cost=true; v.v=vOpaco();
          if (funcGeneriche.count(prg[g].op) || modelliFunz.count(prg[g].op)) v.v.generica=prg[g].op;
          st.vars[prg[g].op]=v;
        }
        k=fineDi[g];
        continue;
      }
      if (x.code==P_CLASS || x.code==P_GENERIC_CLASS) {
        // una classe generica (change classi-generiche): toglie i vincoli, dichiara il template
        if (st.vivo) {
          if (x.code==P_GENERIC_CLASS) for (int j=vincoliGenerico(x.op);j>0;j--) pop();
          Var v; v.cost=true; v.v=vOpaco();
          if (x.code==P_CLASS && classiModulo.count(primaParola(x.op))) v.v.classe=primaParola(x.op);
          if (x.code==P_GENERIC_CLASS && classiGeneriche.count(primaParola(x.op))) v.v.modello=primaParola(x.op);
          st.vars[primaParola(x.op)]=v;
        }
        k=fineDi[k];
        continue;
      }
      if (!st.vivo) {
        if (x.code==P_WITH_TYPE) k=fineDi[k];
        continue;
      }
      erroreCerto=false;
      passo(k);
      // dopo un errore certo il risultato dell'operazione e' fittizio: chi lo usa non e' esatto
      if (erroreCerto && st.vivo && !st.pila.empty()) st.pila.back().approx=true;
    }
  }

  // una LOAD o uno STORE per nome di un nome mai dichiarato: non dal modulo e (in una func/proc del
  // modulo, non in un metodo, dove potrebbe essere un campo) non dalla func stessa
  bool maiDichiarato(const string& n){ return dichiarazione(n)==0; }
  // change nomi-membri-verify: 1 dichiarato (o non decidibile), 0 mai, 2 forse (un membro che
  // solo una classe derivata dichiara: il nome nudo di un metodo lo trova su un'istanza di quella)
  int dichiarazione(const string& n){
    if (nomiModulo.count(n)) return 1;
    if (u && u->nomiDichiarati.count(n)) return 1;
    if (u && u->metodo) {
      int r=nomeInClasse(u->classe,n);
      if (r<0 || r==1) return 1;
      if (r==2) return 2;
    }
    return 0;
  }
  // l'obbligo name x per un nome che forse non c'e' (dichiarazione 2): not proved
  void nomeForse(const string& n){
    obbligo("name "+nomeVisibile(n),C().nuovo("Bool","b"),"false",false,true);
  }

  // GENERIC_INST n / MULTISLICE n (e SLICE su un template, change vincoli-verify)
  void passoIstanzia(const Ins& x){
        // MULTISLICE n (change indici-multipli) su un generico del modulo e' GENERIC_INST n; su ogni
        // altro valore l'indicizzazione con piu' indici, opaca come SLICE (sotto)
        // f[int]: l'istanziazione di una func generica del modulo senza vincoli non esegue codice
        // (la firma contiene solo tipi); ricorda gli argomenti di tipo per risolvere la chiamata
        int n=(int)x.n;
        if ((int)st.pila.size()<n+1) interrompi("stack");
        vector<Val> a(st.pila.end()-n,st.pila.end());
        Val t=st.pila[st.pila.size()-n-1];
        st.pila.resize(st.pila.size()-n-1);
        if (t.canale && n==1) {                              // channel[T] (change canali)
          auto c=make_shared<TipoS>();
          c->t=T_OTHER; c->cls="#channel"; c->args.push_back(tipoCompleto(a[0]));
          Val r=vTipo(T_OTHER); r.di=c->cls; r.tipoS=c;
          push(r);
          return;
        }
        // change vincoli-verify: i vincoli dell'istanziazione scritta; risolta solo se valgono
        bool vincoliOk=true;
        if (!t.generica.empty() && !t.istanziata) vincoliOk=controllaIstanziazione(t.generica,a);
        else if (!t.modello.empty()) controllaIstanziazione(t.modello,a);
        if (!t.generica.empty() && !t.istanziata && funcGeneriche.count(t.generica) && vincoliOk) {
          Val r=vOpaco();
          r.generica=t.generica;
          r.istanziata=true;
          for (const Val& y:a) r.targs.push_back(make_shared<TipoS>(senzaWith(tipoCompleto(y))));
          push(r);
          return;
        }
        // vector[int,10]: il corpo della classe puo' girare (la prima volta), quindi gli effetti di
        // una chiamata; il tipo ricorda gli argomenti
        auto cg=classiGeneriche.find(t.modello);
        if (!t.modello.empty() && cg!=classiGeneriche.end() && cg->second.size()==a.size()) {
          effetti();
          Val r=vOpaco();
          r.istTempl=t.modello;
          r.istArgs=make_shared<vector<Val>>(a);
          r.istTipo=true;
          push(r);
          return;
        }
        if (x.code==P_MULTISLICE) riceventeOggetto(t);       // il contenitore indicizzato
        effetti();
        push(nuovoDi(C(),T_UNK,true));
        return;
      }
  void passo1(int& k){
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
      // valori che certo non sono istanze (contano per il tipo di uno slot di una classe)
      case P_STR_CONST: { Val v=vOpacoDi("#str"); v.haTesto=true; v.testo=x.op; push(v); return; }
      case P_FLOAT_CONST: push(vOpacoDi("#float")); return;
      case P_DATE_CONST: push(vOpacoDi("#date")); return;
      case P_DATETIME_CONST: push(vOpacoDi("#datetime")); return;
      case P_TIME_CONST: push(vOpacoDi("#clocktime")); return;
      case P_INT_TYPE: push(vTipo(T_INT)); return;
      case P_BOOL_TYPE: push(vTipo(T_BOOL)); return;
      case P_ANY_TYPE: push(vTipo(T_ANY)); cima().idxTipo=k; return;
      case P_STR_TYPE: case P_FLOAT_TYPE: case P_DATE_TYPE: case P_DATETIME_TYPE: case P_TIME_TYPE: {
        Val t=vTipo(T_OTHER); t.di=genereTipo(x.code); push(t); return;
      }
      case P_NOT_TYPE: {
        Val t=pop();
        if (t.istTipo) { t.istNonNil=true; push(t); return; }   // vector[int,10]!
        if (t.tipo && t.tipoS && eUnione(*t.tipoS)) {           // (int|str)!: i valori restano any
          auto c=make_shared<TipoS>(*t.tipoS); c->t=T_OTHERN; t.tipoS=c; push(t); return;
        }
        string cls;
        Ty ty=tipoDa(t,cls);
        Val r=vTipo(t.tipo || !cls.empty()?nonNil(ty):T_UNK);
        r.di=cls;
        r.idxTipo=t.idxTipo;
        if (t.tipoS) { auto c=make_shared<TipoS>(*t.tipoS); c->t=r.ty; r.tipoS=c; }
        push(r);
        return;
      }
      case P_ARRAY_TYPE: case P_DICT_TYPE: case P_GENERATOR_TYPE: case P_THREAD_TYPE: case P_TUPLE_TYPE: case P_OR_TYPE: case P_FUNC_TYPE:
      case P_PROC_TYPE: {
        int po,pu; effetto(x,po,pu);
        if ((int)st.pila.size()<po) interrompi("stack");
        vector<Val> el(st.pila.end()-po,st.pila.end());
        st.pila.resize(st.pila.size()-po);
        Val t=vTipo(x.code==P_OR_TYPE?T_UNK:T_OTHER);
        t.di=genereTipo(x.code);
        if (x.code==P_OR_TYPE) {
          vector<TipoS> alt;
          for (const Val& e:el) alt.push_back(senzaWith(tipoCompleto(e)));
          Ty tu;
          PTipo u=unione(alt,tu);
          t=vTipo(tu); t.tipoS=u;
        }
        if (x.code==P_ARRAY_TYPE || x.code==P_DICT_TYPE || x.code==P_TUPLE_TYPE || x.code==P_GENERATOR_TYPE || x.code==P_THREAD_TYPE) {
          // il tipo completo: gli elementi (un nome di posizione della tupla non conta)
          auto c=make_shared<TipoS>();
          c->t=T_OTHER; c->cls=t.di;
          for (const Val& e:el) c->args.push_back(x.code==P_GENERATOR_TYPE || x.code==P_THREAD_TYPE?tipoCompleto(e):senzaWith(tipoCompleto(e)));
          t.tipoS=c;
        }
        push(t);
        return;
      }
      case P_PARMNAME: return;
      case P_WITH_TYPE: {
        // change with-verify: la base con il predicato (come in valutaTipi)
        Val t=pop();
        TipoS b=tipoCompleto(t);
        Val r=vTipo(T_UNK);
        if (t.tipo || !t.classe.empty()) {
          if (baseWith(b)) { b.with=k; r=vTipo(b.t); r.di=b.cls; r.tipoS=make_shared<TipoS>(b); }
        }
        k=fineDi[k];
        push(r);
        return;
      }
      case P_POP: pop(); return;
      case P_PRINT: case P_PRINT_CONT: for (long long j=0;j<x.n;j++) stampaEffetti(pop()); return;
      case P_CONST: {
        auto it=st.vars.find(nome);
        if (it!=st.vars.end()) {
          it->second.cost=true;
          // change contenitori-verify: il const profondo congela il valore e cio' che contiene (anche
          // per gli altri nomi dello stesso oggetto: una nuova epoca)
          if (tagE(it->second.v,3)!="false") {
            eventoCongelo(); it->second.v.congelato=1;
            if (!it->second.v.id.empty() && !it->second.v.approx) st.congelatiId.insert(it->second.v.id);
          }
          // change costanti-modulo-verify: il valore di una costante del modulo per le funzioni (non
          // di un tipo with: il suo predicato esegue codice)
          if (!funzione && !costNonPortabili.count(nome)) {
            Val r;
            auto c=costModulo.find(nome);
            if (it->second.t!=T_UNK && valorePortabile(it->second.v,r) && (c==costModulo.end() || ugualiVal(c->second,r)))
              costModulo[nome]=r;
            else { costModulo.erase(nome); costNonPortabili.insert(nome); }
          }
        }
        return;
      }
      case P_LOAD_LOCAL: case P_LOAD_REF_LOCAL:
        if (x.code==P_LOAD_LOCAL && !funzione && tipoDiModulo(nome)) return;
        if (x.code==P_LOAD_LOCAL && !funzione && simboloModulo(nome)) return;     // change moduli-verify
        push(leggi(nome)); usoDelNome(nome,nome); simboloNativo(nome); return;
      case P_LOAD_MODULE:
        if (tipoDiModulo(nome)) return;
        if (simboloModulo(nome)) return;                                         // change moduli-verify
        push(leggiModulo(nome)); usoDelNome(chiaveModulo(nome),nome); simboloNativo(nome); return;
      case P_LOAD_RESULT: push(leggi("result")); return;
      case P_LOAD: {
        auto it=st.vars.find(nome);
        InfoAttr att; AttrEsterno es;
        if (it!=st.vars.end()) { push(it->second.v); usoDelNome(nome,nome); }
        else if (attributoNudo(nome,att)) push(leggiAttributo(thisLegato,nome,att));
        else if (attributoNudoEsterno(nome,es)) push(leggiEsterno(thisLegato,nome,es));
        // change stati-verify: in un metodo un nome nudo che e' uno stato della classe (il predicato su
        // this) o un suo metodo (legato a this, senza codice)
        else if (statoNudo(nome)) return;
        // change enum-di-classe-verify: in un metodo un enum della classe (costante, non ridefinibile)
        else if (string g=u && u->metodo && !u->nomiDichiarati.count(nome)?enumDiClasse(u->classe,nome):"";!g.empty()) {
          Val t=vTipo(T_OTHER); t.di=g; push(t); return;
        }
        // change moduli-verify: il simbolo di un import di un modulo letto (in un metodo solo se la
        // classe blocca il nome)
        else if (!st.vars.count(nome) && simboloModulo(nome)) return;
        // change attributi-verify: in un metodo, il simbolo di un import di un modulo nativo che la
        // classe blocca (nessun membro lo nasconde)
        else if (u && u->metodo && !u->nomiDichiarati.count(nome) && nativiImportati.count(nome) &&
                 classeBloccaNome(u->classe,nome)) { Val v=vOpaco(); v.nativo=nome; push(v); }
        // change chiamate-metodi-verify: in un metodo un tipo del modulo (classe, alias, enum) solo se la
        // classe blocca il nome: nessun membro della gerarchia lo nasconde
        else if (u && (!u->metodo || classeBloccaNome(u->classe,nome)) && !u->nomiDichiarati.count(nome) && tipoDiModulo(nome)) return;
        else if (funzione && u && (!u->metodo || classeBloccaNome(u->classe,nome)) && !u->nomiDichiarati.count(nome) &&
                 classiModulo.count(nome) && !tipiModulo.count(nome)) push(leggiModulo(nome));
        // change costanti-modulo-verify: una costante del modulo letta per nome (una func dichiarata
        // prima di lei; in un metodo solo se la classe blocca il nome)
        else if (funzione && u && !u->nomiDichiarati.count(nome) && costModulo.count(nome) &&
                 (!u->metodo || classeBloccaNome(u->classe,nome))) push(leggiModulo(nome));
        else {
          // un nome che ne' il modulo ne' la func dichiarano e che non e' un built-in: a runtime
          // "name not found"
          if (maiDichiarato(nome) && !nomiBuiltin.count(nome))
            obbligo("name "+nomeVisibile(nome),"false","true",true,st.approx);
          else if (dichiarazione(nome)==2 && !nomiBuiltin.count(nome)) nomeForse(nome);
          // un built-in (mai dichiarato, quindi e' lui): il callee di una chiamata modellata
          auto b=indiceBI.find({"builtin",nome});
          if (nome=="channel" && maiDichiarato(nome)) { Val v=vOpaco(); v.canale=true; push(v); return; }     // change canali
          if (maiDichiarato(nome) && b!=indiceBI.end()) { Val v=vOpaco(); v.bi=b->second; push(v); return; }
          st.approx=true;
          push(nuovoDi(C(),T_UNK,true));
        }
        return;
      }
      case P_LOADREF: {
        // @x di un nome mai dichiarato: "x name not found"; di un built-in: "@x: not a variable"
        if (maiDichiarato(nome)) obbligo("name "+nomeVisibile(nome),"false","true",true,st.approx);
        else if (dichiarazione(nome)==2) nomeForse(nome);
        // change argomenti-nome-verify: il cammino non diventa approssimato: ogni chiamata, risolta o
        // no, rende qualunque la variabile se il chiamato la puo' scrivere
        { Val v=vOpaco(); v.rif=nome; push(v); return; }
      }
      case P_BUILTIN_MOD: { Val v=vOpaco(); v.nativo="builtin"; push(v); return; }
      case P_THIS:
        if (haThis) { push(thisLegato); return; }
        // in un metodo di una classe del modulo: un'istanza della classe o di una derivata
        if (u && !u->classe.empty()) { Val v=vOpaco(); v.di=u->classe; push(v); assumi(tagE(v,3)); return; }
        push(vOpaco()); return;
      case P_THISMODULE: push(vOpaco()); return;
      case P_NAMEDPARM: { Val v; v.nomeArg=x.op; push(v); return; }   // un marcatore (change argomenti-nome-verify)
      // il valore che resta sulla pila e' quello nello slot, forse marcato ora: niente piu' elementi
      case P_STORE_LOCAL: case P_STORE_REF_LOCAL:
        scrivi(nome,nome,cima()); cima().elementi.reset();
        if (!funzione || x.code==P_STORE_REF_LOCAL) variabileScritta();
        return;
      case P_STORE_MODULE: scrivi(chiaveModulo(nome),nome,cima()); cima().elementi.reset(); variabileScritta(); return;
      case P_STORE: {
        registraAttributo(nome);
        InfoAttr att;
        if (st.vars.count(nome)) { scrivi(nome,nome,cima()); if (!funzione) variabileScritta(); }
        else if (attributoNudo(nome,att)) scriviAttributo(thisLegato,nome,att,cima());
        else if (maiDichiarato(nome)) {
          // un nome che ne' il modulo ne' la func dichiarano: a runtime "name not found" (o, per
          // un built-in, "names of a native module cannot be assigned")
          obbligo("name "+nomeVisibile(nome),"false","true",true,st.approx);
        } else {
          if (dichiarazione(nome)==2) nomeForse(nome);
          AttrEsterno es;
          if (attributoNudoEsterno(nome,es) && !(es.d.t==T_UNK)) scriviEsterno(nome,es,cima());
          // per nome: un campo o una variabile di modulo; e' come una chiamata
          effetti();
        }
        cima().elementi.reset();
        return;
      }
      case P_STORE_RESULT: scrivi("result","result",cima()); cima().elementi.reset(); return;
      case P_VAR: case P_BLOCK_VAR: {
        Val t=cima();
        string cls;
        Ty ty=tipoDa(t,cls);
        if (t.idxTipo>=0 && raccogliTipi) testaTipo[nome]=t.idxTipo;
        dichiara(nome,ty,cls,t.tipoS,vNil(),false,t.istTipo?&t:nullptr);
        return;
      }
      case P_EMPTY: {
        if (st.pila.empty()) break;
        TipoS T=tipoCompleto(cima());
        push(vuotoDi(nome,T));
        return;
      }
      case P_EMPTY_OF: {
        InfoAttr a; TipoS T;
        if (attributoNudo(nome,a)) { if (a.d.s) T=*a.d.s; else { T.t=a.d.t; T.cls=a.d.cls; } }
        push(vuotoDi(nome,T));
        return;
      }
      case P_VAR_STORE: case P_BLOCK_VAR_STORE: {
        Val v=pop();
        Val t=cima();
        string cls;
        Ty ty=tipoDa(t,cls);
        if (raccogliTipi && t.idxTipo>=0) registraTipo(t.idxTipo,nome,scriviVal(v));
        dichiara(nome,ty,cls,t.tipoS,v,true,t.istTipo?&t:nullptr);
        return;
      }
      case P_GENERIC_INST: case P_MULTISLICE: passoIstanzia(x); return;
      case P_FDIV: {
        Val b=pop(), a=pop();
        push(divisione(a,b));
        return;
      }
      case P_PLUS: case P_MINUS: case P_MULT: case P_IDIV: case P_MOD: {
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
        // un'istanza a sinistra puo' chiamare il suo Eq, che esegue codice qualunque (change
        // uguaglianza-istanze): conta come una chiamata; i generi di base (#str, ...) no
        if (a.opaco && b.tag!="0" && (a.di.empty() || a.di[0]!='#')) effetti();       // con nil a destra Eq non si chiama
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
        // change attributi-verify: il meno di un float e' un float
        string okM=eOr(tagE(a,1),g3(a,"#float"));
        string cattivoM=eOr(tagE(a,0),tagE(a,2));
        if (genereNoto(a)) { cattivoM=eNot(okM); approx=a.approx; }
        operando(okM,cattivoM,approx);
        string r=C().def("Int","(- "+a.i+")");
        obbligo("overflow",eOr(eNot(tagE(a,1)),eNot(eEq(a.i,MINIMO))),eAnd(tagE(a,1),eEq(a.i,MINIMO)),false,approx);
        Val v;
        v.tag=C().def("Int",eIte(tagE(a,1),"1","3"));
        v.i=r; v.approx=a.approx || a.opaco; v.opaco=a.opaco && v.tag!="1";
        if (v.opaco && genereNoto(a) && g3(a,"#float")!="false") { v.di="#float"; v.esatta=true; v.id=nuovaIdentita(); v.approx=a.approx; }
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
        else if (st.vivo) eseguiInvarianti(p->second,1);   // fine del giro: gli invarianti della testa
        st.vivo=false;
        return;
      }
      // change istruzione-state
      case P_CASE_STATE: {
        const Val s=cima();
        string cond="false", msg, n=x.op.substr(x.op.find(' ')+1);
        bool approx=s.approx;
        int e=statoNome(s,n,cond,approx,msg);
        string t3=s.opaco && !s.tipo?tagE(s,3):"false";
        if (e<0) { effetti(); cond=C().nuovo("Bool","b"); approx=true; }
        else if (e==0) {                                 // un errore, se non e' nil
          bool prima=erroreCerto;
          string ok=s.tipo?"false":tagE(s,0);
          if (ok=="false" && !msg.empty()) obbligoFisso("case "+n,0,"switch state: "+msg);
          else obbligo("case "+n,ok,eNot(ok),true,s.approx);
          erroreCerto=prima;
          t3="false";
        }
        salta((int)x.n,k,C().def("Bool",eAnd(t3,cond)),approx);
        return;
      }
      case P_STATE: {
        string cond="false", msg, n=primaParola(x.op);
        bool conMsg=n.back()==':';                     // change messaggio-di-state
        if (conMsg) { pop(); n.pop_back(); }
        const Val r=pop();
        bool approx=r.approx;
        string t3=r.opaco && !r.tipo?tagE(r,3):"false";
        if (n=="-") {
          // la fine di uno switch state senza else: nessun case era vero. A runtime non succede niente
          if (r.di.empty() || (r.di[0]=='#' && !eFile(r.di)) || r.tipo) return;
          Stato qui=st;
          int rg=riga;
          bool prima=erroreCerto;
          riga=atoi(x.op.c_str()+2);
          obbligo("switch state covers every state",C().def("Bool",eNot(t3)),"false",false,true);
          riga=rg; erroreCerto=prima;
          st=qui;
          return;
        }
        int e=statoNome(r,n,cond,approx,msg);
        string nome="state "+(x.op.size()>n.size()+1?x.op.substr(n.size()+1+conMsg)+".":string())+n;
        if (e<0) { effetti(); obbligo(nome,C().def("Bool",eAnd(t3,C().nuovo("Bool","b"))),r.opaco?eNot(t3):"true",false,approx); return; }
        if (e==0 && !msg.empty() && t3=="true") { obbligoFisso(nome,0,"state: "+msg); erroreCerto=true; return; }
        string ok=C().def("Bool",eAnd(t3,cond));
        obbligo(nome,ok,eNot(ok),true,approx);
        return;
      }
      case P_CASE: {
        Val c=pop();
        Val& s=cima();
        bool approx=s.approx || (c.tag!="0" && (c.approx || s.opaco || c.opaco));        // case nil: basta l'etichetta
        string fresco=ugualiEnum(s,c);
        if (!fresco.empty()) approx=s.approx || c.approx;
        else fresco=approx?C().nuovo("Bool","b"):"false";
        string m=eAnd(eEq(s.tag,c.tag),eOr(tagE(s,0),eOr(eAnd(tagE(s,1),eEq(s.i,c.i)),
                 eOr(eAnd(tagE(s,2),eEq(s.b,c.b)),eAnd(tagE(s,3),fresco)))));
        salta((int)x.n,k,C().def("Bool",m),approx);
        return;
      }
      case P_ASSERT: case P_POST: case P_PRE: case P_ASSUME: case P_INVARIANT: {
        if (x.n==2) pop();
        Val c=pop();
        string ok=eAnd(tagE(c,2),c.b);
        bool approx=c.approx || c.opaco;
        if (x.code==P_ASSERT) obbligo("assert",ok,eNot(ok),true,approx);
        else if (x.code==P_INVARIANT) {
          // in testa a un ciclo riconosciuto (invarianti()): all'ingresso e alla fine del giro un
          // obbligo, dopo l'havoc un'ipotesi; altrove (repeat, una condizione non riconosciuta) un
          // obbligo seguito dall'ipotesi, come assert
          if (modoInv==2) assumi(ok);
          else obbligo("invariant",ok,eNot(ok),true,approx);
        }
        else if (x.code==P_POST) {
          if (modo==M_CODA) assumi(ok);
          else obbligo("post",ok,eNot(ok),true,approx);
        } else if (x.code==P_PRE) {
          // il pre di un blocco begin e' un obbligo dove si entra nel blocco (testa e coda di una
          // funzione non contengono blocchi)
          if (inBlocco[k]>0) { if (modo==M_UNITA) obbligo("pre",ok,eNot(ok),true,approx); else assumi(ok); }
          else if (!prePromessa.empty()) obbligo(prePromessa,ok,eNot(ok),true,approx);
          else if (modo==M_TESTA && preAllargabile) obbligo("pre of "+nomeChiamata,ok,"false",false,approx);
          else if (modo==M_TESTA) obbligo("pre of "+nomeChiamata,ok,eNot(ok),true,approx);
          else { obbligoOsservato("pre",ok); assumi(ok); }
        } else assumi(ok);
        return;
      }
      case P_CALL: chiamata(0,k); return;
      case P_ARRAY: case P_DICT: case P_TUPLE: {
        // un letterale: aperto, con gli elementi che si conoscono (di un dict i valori: le chiavi
        // sono alternate ai valori e diventano comunque stringhe)
        int po,pu; effetto(x,po,pu);
        if ((int)st.pila.size()<po) interrompi("stack");
        auto el=make_shared<vector<Val>>();
        for (int j=(int)st.pila.size()-po;j<(int)st.pila.size();j++)
          if (x.code!=P_DICT || (j-((int)st.pila.size()-po))%2==1) el->push_back(st.pila[j]);
        vector<Val> argLett(st.pila.end()-po,st.pila.end());
        st.pila.resize(st.pila.size()-po);
        if (x.code==P_DICT) for (int j=0;j<po;j+=2) stampaEffetti(argLett[j]);     // change metodo-print: le chiavi
        Val v=vOpacoDi(x.code==P_ARRAY?"#array":x.code==P_DICT?"#dict":"#tuple");
        v.elementi=el;
        nuovoOggetto(v);      // change contenitori-verify
        // change indici-chiavi-verify: lunghezza e chiavi del letterale, in questa versione dello stato
        if (x.code==P_DICT) {
          Letterale L; L.stato=st.stato; L.completo=true;
          for (int j=0;j<po;j+=2) {
            string c;
            if (chiaveCostante(argLett[j],c)) L.chiavi.insert(c); else L.completo=false;
          }
          letterali[v.id]=L;
        } else { Letterale L; L.stato=st.stato; L.lun=(int)el->size(); letterali[v.id]=L; }
        push(v);
        return;
      }
      case P_NOMI: pop(); push(vOpaco()); return;
      // change contratti-ereditati: inherited(...), inherited.m(...) e X.m(...): il metodo delle basi, su this
      case P_LOAD_INHERITED: {
        istringstream is(x.op); string c, m, mt, via; int b=-1;
        is >> c >> m >> b;
        if (is.fail()) b=-1;
        bool punto=k+1<(int)prg.size() && prg[k+1].code==P_LOADX;
        if (punto) m=prg[k+1].op;
        auto cl=classiLette.find(c);
        bool noto=haThis && u && u->metodo && u->classe==c && cl!=classiLette.end() && cl->second.basiNote && !eDone("."+m);
        if (noto) for (int j=0;j<(int)cl->second.eredita.size();j++) {
          if (b>=0 && j!=b) continue;
          const string& base=cl->second.eredita[j];
          if (!classiLette.count(base) || tabellaClasse(base).incerto || tabellaClasse(base).altri) { noto=false; break; }
          string n=metodoDiClasse(base,m);
          if (n.empty()) continue;
          if (mt.empty()) { mt=n; via=base; } else if (mt!=n) noto=false;
        }
        if (!noto || mt.empty()) break;
        Val v=vOpaco(); v.metodo=mt; v.suggMet=mt; v.daCls=via; v.ric=make_shared<const Val>(thisLegato);
        push(v);
        if (punto) k++;
        return;
      }
      case P_LOAD_PARTIPO: {
        // un parametro valore della classe generica (dim di class [T, int dim] vector): lo stesso
        // valore in tutta l'unita' (l'istanziazione dell'istanza non cambia), del tipo dichiarato e
        // mai nil; un ingresso, come un parametro. T e gli altri restano opachi
        auto d=parametriValore.find(x.op);
        if (d==parametriValore.end()) break;
        auto v=valoriParametri.find(x.op);
        if (v==valoriParametri.end()) {
          Val n=nuovoDi(C(),d->second.t,false);
          if (!d->second.cls.empty()) { n.di=d->second.cls; n.esatta=true; }
          v=valoriParametri.emplace(x.op,n).first;
          ingressi.push_back({secondaParola(x.op),n});
        }
        push(v->second);
        return;
      }
      case P_STOREX:
        // change contenitori-verify: o.x := v su un'istanza (di una classe nota): modifiable, prima di
        // ogni altro controllo (pcodeStoreX: il flag di congelamento si guarda per primo). Nel costruire
        // (Init, inizializzatori) this non e' ancora congelato
        if (st.pila.size()>=2) {
          const Val& r=cima(1);
          bool costruendo=u && haThis && r.id==thisLegato.id && !r.id.empty() &&
                          (u->nome.size()>5 && (u->nome.compare(u->nome.size()-5,5,".Init")==0 ||
                           (u->nome.size()>11 && u->nome.compare(u->nome.size()-11,11,".campi.init")==0)));
          if (!r.tipo && r.classe.empty() && !r.simbolo && !r.di.empty() && r.di[0]!='#' && r.di[0]!='@' &&
              r.di[0]!='&' && !costruendo) obbligoModificabile(r);
        }
        // change moduli-verify: q.x := v su un modulo letto: name x of q e il tipo dichiarato in q
        if (st.pila.size()>=2 && cima(1).simbolo) {
          Modulo* q=cima(1).simbolo, *figlio=nullptr;
          string n=primaParola(x.op);
          Var t;
          if (nomeDiCartella(q,n,figlio)) {              // change import-con-punti: non e' una variabile
            obbligo("name "+n+" of "+q->nomeQ,"false","true",true,false);
            Val v=pop(); pop();
            push(v);
            return;
          }
          obbligoNomeModulo(q,n,true);
          // un tipo non modellato (with: il predicato esegue codice) o un nome che non e' una variabile
          // di q: gli effetti di una chiamata
          if (varDi(q,n,t) && t.t!=T_UNK) controllaTipo(n,t.t,t.cls,nullptr,cima());
          else effetti();
          Val v=pop(); pop();
          v.elementi.reset();
          push(v);
          return;
        }
        if (st.pila.size()>=2 && attributoDi(cima(1),primaParola(x.op))) {
          string n=primaParola(x.op);
          InfoAttr a; infoAttributo(cima(1).di,n,a);
          riceventeOggetto(cima(1));
          controllaMembro(cima(1),n,true);
          Val v=pop(), r=pop();
          scriviAttributo(r,n,a,v);
          v.elementi.reset();
          push(v);
          return;
        }
        // change attributi-importati: il tipo del valore; il resto come prima
        if (st.pila.size()>=2 && istanzaQui(cima(1))) {
          string n=primaParola(x.op);
          AttrEsterno es;
          if (attributoEsterno(cima(1).di,n,false,es) && es.scrivibile) { riceventeOggetto(cima(1)); scriviEsterno(n,es,cima()); }
        }
        break;
      case P_STORE_INIT: {
        registraAttributo(nome);
        eventoCongelo();      // change contenitori-verify: un attributo costante congela il valore
        InfoAttr a;
        if (!st.pila.empty() && attributoNudo(nome,a)) { scriviAttributo(thisLegato,nome,a,cima()); cima().elementi.reset(); return; }
        AttrEsterno es;
        if (!st.pila.empty() && attributoNudoEsterno(nome,es)) scriviEsterno(nome,es,cima());
        break;
      }
      case P_LOADX: {
        // change metodo-print: ogni valore non nil ha Print; il ricevente puo' essere anche un int o un bool
        if (x.op=="Print" && !st.pila.empty()) {
          bool comune=printComune(cima());
          if (comune || (!cima().simbolo && cima().classe.empty() && !cima().tipo && !classeLetta(classeBase(cima().di)))) {
            Val r=pop();
            string h=eNot(tagE(r,0));
            if (!r.tipo && !r.istTipo && h!="false") assumi(h);
            Val v=vOpaco();
            if (comune) { v.bi=indiceBI.at({"value","Print"}); v.ric=make_shared<const Val>(r); }
            else effetti();                                // forse un accessore get_Print
            push(v);
            return;
          }
        }
        // change attributi-per-nome: nessuna classe li dichiara, quindi sono quelli di ogni istanza
        if ((x.op=="LoadAttr" || x.op=="StoreAttr" || x.op=="AttrType") && !st.pila.empty() && istanzaQui(cima())) {
          riceventeOggetto(cima());
          Val r=pop();
          Val v=vOpaco(); v.bi=indiceBI.at({"instance",x.op}); v.ric=make_shared<const Val>(r);
          push(v);
          return;
        }
        // change moduli-verify: q.x su un modulo letto
        if (!st.pila.empty() && x.op=="Timer" && cima().nativo=="time" && theModuloTimer) cima().simbolo=theModuloTimer;   // change modulo-time
        if (!st.pila.empty() && cima().simbolo) {
          Modulo* q=cima().simbolo, *figlio=nullptr;
          pop();
          if (int c=nomeDiCartella(q,x.op,figlio)) {     // change import-con-punti
            // un modulo interno lo raggiunge solo il codice di chi l'ha importato
            bool ok=c>0 && (!figlio->interno || q->di==M);
            obbligo("name "+x.op+" of "+q->nomeQ,ok?"true":"false",ok?"false":"true",true,false);
            Val v=ok?vOpaco():nuovoDi(C(),T_UNK,true);
            if (ok && figlio->esito==0) v.simbolo=figlio; else v.approx=true;
            push(v);
            return;
          }
          if (q->esito!=0) { push(nuovoDi(C(),T_UNK,true)); return; }
          obbligoNomeModulo(q,x.op,false);
          push(valoreDi(q,x.op));
          return;
        }
        if (!st.pila.empty() && caricaBuiltin(x.op,k)) return;
        // change chiamate-metodi-verify: un metodo di un'istanza esatta di una classe del modulo:
        // legarlo non esegue codice (gli accessori valgono solo per i nomi che non sono membri)
        // change moduli-verify: un metodo di un'istanza esatta di una classe di un modulo letto
        if (!st.pila.empty() && cima().esatta && !cima().tipo) {
          string loc;
          Modulo* q=moduloDiNome(cima().di,loc);
          if (q) {
            string mt;
            { InModulo g(q); mt=metodoDiClasse(loc,x.op); }
            if (!mt.empty()) {
              Val r=pop();
              Val v=vOpaco(); v.metodo=mt; v.suggMet=mt; v.modF=q; v.ric=make_shared<const Val>(r);
              push(v);
              return;
            }
          }
        }
        // change redef-e-liskov: e di un'istanza non esatta
        if (!st.pila.empty() && !cima().esatta && !cima().tipo && !cima().istTipo && cima().classe.empty() && cima().di.find('$')==string::npos) {
          string loc, mt;
          Modulo* q=moduloDiNome(cima().di,loc);
          if (q) { InModulo g(q); mt=metodoDiClasse(loc,x.op); }
          if (!mt.empty()) {
            riceventeOggetto(cima());
            Val r=pop();
            Val v=vOpaco(); v.suggMet=mt; v.modF=q; v.ric=make_shared<const Val>(r);
            push(v);
            return;
          }
        }
        if (!st.pila.empty() && cima().esatta && !cima().tipo) {
          string mt=metodoDiClasse(cima().di,x.op);
          if (!mt.empty()) {
            controllaMembro(cima(),x.op,false);
            Val r=pop();
            Val v=vOpaco(); v.metodo=mt; v.suggMet=mt; v.ric=make_shared<const Val>(r);
            string o; int sk=0;
            if (metodoMembro(r.di,x.op,o,sk) && sk>0) { v.statoCls=o; v.statoK=sk; v.statoMet=x.op; }
            push(v);
            return;
          }
        }
        // change stati-verify
        if (!st.pila.empty() && !cima().tipo && !cima().istTipo) {
          string o; int sk=0;
          // C.Nome letto dalla classe: il tipo dello stato
          if (!cima().classe.empty() && membroStato(cima().classe,x.op,o,sk)) {
            pop();
            Val t=vTipo(T_CLS); t.di=o+"$"+to_string(sk);
            push(t);
            return;
          }
          if (cima().classe.empty()) {
            // o.Nome: il predicato dello stato (la catena), nessun codice oltre la condizione
            if (membroStato(cima().di,x.op,o,sk)) {
              riceventeOggetto(cima());
              controllaMembro(cima(),x.op,false);
              Val r=pop();
              bool ap=false;
              string v=catena(o,sk,r,ap,tagE(r,3));
              push(vBool(v,ap));
              return;
            }
            // un metodo di un'istanza non esatta: legarlo non esegue codice (un metodo resta un
            // metodo nelle derivate); protetto, la chiamata da' l'obbligo state of
            if (!metodoDiClasse(cima().di,x.op).empty() && metodoMembro(cima().di,x.op,o,sk)) {
              riceventeOggetto(cima());
              controllaMembro(cima(),x.op,false);
              Val r=pop();
              Val v=vOpaco(); v.ric=make_shared<const Val>(r); v.suggMet=metodoDiClasse(r.di,x.op);
              if (sk>0) { v.statoCls=o; v.statoK=sk; v.statoMet=x.op; }
              push(v);
              return;
            }
          }
        }
        // change enum-di-classe-verify: C.e (anche da un alias di C) e o.e, un enum della classe
        if (!st.pila.empty() && !cima().istTipo) {
          const Val& c=cima();
          bool istanza=c.classe.empty() && !c.tipo;
          string g=!c.classe.empty()?enumDiClasse(c.classe,x.op):
                   c.tipo && c.ty!=T_CLS?"":enumDiClasse(c.di,x.op);
          if (!g.empty()) {
            if (istanza) riceventeOggetto(cima());
            pop();
            Val t=vTipo(T_OTHER); t.di=g;
            push(t);
            return;
          }
        }
        // change attributi-verify: un attributo di un'istanza di una classe del modulo: leggerlo non
        // esegue codice (non e' un accessore: e' un membro)
        if (!st.pila.empty() && attributoDi(cima(),x.op)) {
          InfoAttr a; infoAttributo(cima().di,x.op,a);
          riceventeOggetto(cima());
          controllaMembro(cima(),x.op,false);
          Val r=pop();
          push(leggiAttributo(r,x.op,a));
          if (raccogliTipi && a.d.s && eUnione(*a.d.s)) cima().sugg=a.d.s;
          return;
        }
        // change attributi-importati
        if (!st.pila.empty() && istanzaQui(cima())) {
          AttrEsterno es;
          if (attributoEsterno(cima().di,x.op,false,es)) {
            riceventeOggetto(cima());
            Val r=pop();
            push(leggiEsterno(r,x.op,es));
            return;
          }
        }
        // change delega: un attributo inoltrato: quello del delegato, se la classe e' esatta e nessun get_x lo
        // sostituisce; altrimenti un valore del tipo che ha nell'interfaccia. Si suppone che get_x non cambi niente
        // di visibile (l'obbligo nella classe che lo dichiara)
        if (!st.pila.empty() && istanzaQui(cima())) {
          InfoAttr a, d; string f, fc;
          if (attributoInoltrato(cima().di,x.op,a,f,fc)) {
            riceventeOggetto(cima());
            Val r=pop();
            InfoAttr b;
            if (r.esatta && !f.empty() && infoAttributo(r.di,f,d) && infoAttributo(fc,x.op,b)) {
              Val w=leggiAttributo(r,f,d);
              riceventeOggetto(w);
              if (w.di==fc || (!w.di.empty() && infoAttributo(w.di,x.op,b))) { push(leggiAttributo(w,x.op,b)); return; }
            }
            push(leggiAttributo(r,x.op,a));
            return;
          }
        }
        // change istruzione-state: file.File.Opened, il tipo
        if (!st.pila.empty() && cima().tipo && eFile(cima().di) && cima().di.find('$')==string::npos && statoFile(x.op,eSocket(cima().di))>=0) {
          cima().di+="$"+to_string(statoFile(x.op,eSocket(cima().di)));
          return;
        }
        // un valore di un enum del modulo (colore.rosso): nessun codice, un valore esatto non nil
        if (!st.pila.empty() && cima().tipo && cima().di.compare(0,3,"#e:")==0) {
          decltype(enumModulo)::mapped_type vals;
          if (valoriEnum(cima().di.substr(3),vals) && vals.count(x.op)) {
            Val t=pop();
            Val v=vOpacoDi(t.di.c_str());
            v.id=identitaEnum(chiaveEnum(t.di),x.op);
            push(v);
            return;
          }
        }
        // l'accessore Len di str, array, dict e tuple: un int >= 0, nessun codice eseguito. Sul
        // nil e' un errore a runtime: il cammino assume che non ci sia, come gli altri controlli
        if (x.op=="Len" && !st.pila.empty()) {
          const string& g=cima().di;
          if (g=="#str" || g=="#channel") {
            Val r=pop();
            assumi(tagE(r,3));
            Val n=vInt(C().nuovo("Int","i"),true);
            C().assioma(nelRange(n.i));
            C().assioma("(<= 0 "+n.i+")");
            push(n);
            return;
          }
          if (g=="#array" || g=="#dict" || g=="#tuple") {
            // change indici-chiavi-verify: la lunghezza simbolica, la stessa di a[i]
            Val r=pop();
            assumi(tagE(r,3));
            Lun L=lunghezza(r);
            push(vInt(L.t,!L.esatta || r.approx));
            return;
          }
        }
        break;
      }
      case P_FOR_TO: case P_FOR_DOWNTO: {
        // forInit: "i: for start, end and step must be int", "the for step with to must be
        // positive" (downto: negative): l'obbligo for <i>, poi assunto
        Val passo_=pop(), fine=pop(), inizio=pop();
        if (raccogliTipi && testaTipo.count(nome)) registraTipo(testaTipo[nome],nome,"int");
        bool approx=inizio.approx || fine.approx || passo_.approx;
        string interi=eAnd(tagE(inizio,1),eAnd(tagE(fine,1),tagE(passo_,1)));
        string ok=eAnd(interi,eOp(x.code==P_FOR_TO?">":"<",passo_.i,"0"));
        if (interoLetterale(passo_.i) && tagE(passo_,1)=="true") {   // un passo letterale: deciso subito
          long long q=stoll(passo_.i.compare(0,3,"(- ")==0?"-"+passo_.i.substr(3,passo_.i.size()-4):passo_.i);
          if ((x.code==P_FOR_TO && q<=0) || (x.code==P_FOR_DOWNTO && q>=0)) ok="false";
        }
        bool prima=erroreCerto;
        obbligo("for "+nomeVisibile(nome),ok=="false"?ok:C().def("Bool",ok),"",true,approx);
        erroreCerto|=prima;
        if (approx) st.approx=true;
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
        // pcodeForNext: "i: the for variable must be int" (il corpo puo' averla cambiata)
        {
          bool prima=erroreCerto;
          string ok=tagE(v,1);
          obbligo("for "+nomeVisibile(nome),ok=="true"||ok=="false"?ok:C().def("Bool",ok),"",true,v.approx);
          erroreCerto|=prima;
        }
        Val r=aritmetica(P_PLUS,v,passo_);
        scrivi(nome,nome,r);
        return;
      }
      case P_FOREACH_INIT: {
        int po,pu; effetto(x,po,pu);
        vector<Val> coll;
        for (int j=0;j<po;j++) coll.insert(coll.begin(),pop());
        // nuovoIter: "for each on a non-iterable value: 5"; zipIter: "parallel for each on
        // collections of different lengths"
        // ok la condizione, cattivo cio' che fallisce certamente (un valore di genere ignoto: nil, un
        // int, un bool; lunghezze ignote: niente)
        string ok="true", cattivo="false";
        bool approx=false;
        char genere='?';
        int gen=0;
        vector<int> lun;
        for (const Val& c:coll) {
          char g;
          string o=iterabile(c,approx,g);
          ok=eAnd(ok,o);
          cattivo=eOr(cattivo,g=='?' || g=='i'?(c.tipo?"false":eNot(c.opaco?tagE(c,3):"false")):eNot(o));
          genere=g;
          if (g=='g' || g=='?' || g=='i') gen=max(gen,c.genLegato?1:2);
          lun.push_back(lunghezzaNota(c));
        }
        if (coll.size()==2) {
          genere='z';
          if (lun[0]>=0 && lun[1]>=0) { string l=lun[0]==lun[1]?"true":"false"; ok=eAnd(ok,l); cattivo=eOr(cattivo,eNot(l)); }
          else ok=eAnd(ok,C().nuovo("Bool","b"));
        }
        if (ok!="true") {
          bool prima=erroreCerto;
          bool lett=ok=="false";
          obbligo("for each",lett?ok:C().def("Bool",ok),lett?"true":C().def("Bool",cattivo),false,approx);
          erroreCerto|=prima;
        }
        // il cammino diventa approssimato al ciclo (FOREACH_NEXT, dopo la LABEL), non qui: l'obbligo
        // sulla chiave (FOREACH_KEY) viene prima e puo' essere confutato
        // change deduzione-tipi: il contenitore di una comprensione non e' piu' il letterale vuoto: i suoi
        // elementi non si conoscono (senza, var array[str] a := [1 for each ...] risultava dimostrato)
        if (int j=comprensione(k); j>=0 && !st.pila.empty() && (cima().di=="#array" || cima().di=="#dict")) {
          cima().elementi.reset(); cima().idxCompr=j;
        }
        if (raccogliTipi) {
          string v,ch="int";
          if (coll.size()==2) { string x2; tipoElementi(coll[0],v,x2); tipoElementi(coll[1],ch,x2); }
          else tipoElementi(coll[0],v,ch);
          foreachTipi[st.pila.size()+1]={v,ch};
        }
        push(vOpaco());
        foreachZip[st.pila.size()].clear();
        for (const Val& c:coll) if (c.di=="#zip" && !c.tipo) foreachZip[st.pila.size()].push_back(c);
        foreachNomi[st.pila.size()].clear();
        foreachGenere[st.pila.size()]=genere;
        foreachGen[st.pila.size()]=gen;
        foreachInf[st.pila.size()]=coll.size()==1 && coll[0].genInf && prg[k-1].code==P_CALL;
        return;
      }
      case P_FOREACH_VAR:
        if (raccogliTipi && testaTipo.count(nome)) registraTipo(testaTipo[nome],nome,foreachTipi[st.pila.size()].first);
        foreachNomi[st.pila.size()].push_back(nome); return;
      case P_FOREACH_KEY: {
        if (raccogliTipi && testaTipo.count(nome)) registraTipo(testaTipo[nome],nome,foreachTipi[st.pila.size()].second);
        foreachNomi[st.pila.size()].push_back(nome);
        // pcodeForeachKey: "k: tuples have no key" (enums have no key)
        char g=foreachGenere.count(st.pila.size())?foreachGenere[st.pila.size()]:'?';
        if (g=='t' || g=='e' || g=='g' || g=='i' || g=='r' || g=='c') {    // generators have no key
          bool prima=erroreCerto;
          obbligo("for each","false","",true,false);
          erroreCerto|=prima;
        } else if (g=='?') {
          bool prima=erroreCerto;
          obbligo("for each",C().nuovo("Bool","b"),"",true,true);
          erroreCerto|=prima;
        }
        return;
      }
      case P_FOREACH_NEXT: {
        st.approx=true;
        // change generatori: ogni giro (e quello che scopre la fine) esegue il corpo del generatore
        if (int g=foreachGen.count(st.pila.size())?foreachGen[st.pila.size()]:2) effettiGeneratore(g==1);
        // change modulo-zip: a ogni giro l'archivio dev'essere ancora aperto in lettura
        for (const Val& z:foreachZip[st.pila.size()]) {
          bool ap=false, prima=erroreCerto;
          string v=modoFile(z,2,ap);
          obbligo("for each",v,eNot(v),true,ap);
          erroreCerto|=prima;
        }
        if (!foreachInf[st.pila.size()]) salta((int)x.n,k,C().nuovo("Bool","b"),true);
        // ogni giro assegna con le regole di STORE: con --typecheck il valore e' del tipo
        // dichiarato (for each int! v: mai nil, anche se BLOCK_VAR lo dichiara senza valore)
        const vector<string> nomi=foreachNomi[st.pila.size()];
        for (const string& n:nomi) {
          auto it=st.vars.find(n);
          if (it==st.vars.end()) continue;
          it->second.v=nuovoVar(it->second,it->second.t);
          // change modulo-zip: un MemFile in lettura e il suo nome, mai nil. Il file e' nuovo: il modo degli altri non cambia
          if (foreachGenere[st.pila.size()]=='f' && (it->second.t==T_ANY || eFile(it->second.cls) || it->second.cls=="#str")) {
            int persi=modiPersi;
            it->second.v=&n==&nomi[0]?fileNuovo("#memfile","1",false):vOpacoDi("#str");
            it->second.v.approx=true;
            modiPersi=persi;
          }
          // change iterable: una riga di un file, mai nil
          if (foreachGenere[st.pila.size()]=='r' && (it->second.t==T_ANY || it->second.cls=="#str")) {
            it->second.v=vOpacoDi("#str");
            it->second.v.approx=true;
          }
          // il predicato del tipo with della variabile: con -c l'assegnazione l'ha controllato
          const PTipo& T=it->second.ts;
          if (T && T->with>=0 && (nomi.size()==1 || predicatoStabile(T->with))) { bool ap=false; assumi(entra(*T,it->second.v,ap)); }
        }
        return;
      }
      // change indici-chiavi-verify: array, tuple e dict non eseguono codice
      case P_SLICE:
        if (st.pila.size()>=2 && cima(1).canale) { Ins g=x; g.code=P_GENERIC_INST; g.n=1; passoIstanzia(g); return; }     // change canali
        if (indicizza(false)) return;
        // change vincoli-verify: q[a_any] con un nome come argomento e' SLICE: su un template del
        // modulo e' l'istanziazione con un argomento (come GENERIC_INST 1)
        if (st.pila.size()>=2 && ((!cima(1).generica.empty() && !cima(1).istanziata) || !cima(1).modello.empty()) &&
            templateModulo.count(cima(1).generica.empty()?cima(1).modello:cima(1).generica)) {
          Ins g=x; g.code=P_GENERIC_INST; g.n=1;
          passoIstanzia(g);
          return;
        }
        break;
      case P_STORESLICE: if (indicizza(true)) return; break;
      case P_COMPR_APPEND: {
        if (raccogliTipi && modo==M_UNITA && !modoLegge) comprTipi[k].insert(scriviVal(cima()));
        int po,pu; effetto(x,po,pu);
        if (po==2) stampaEffetti(cima(1));                 // change metodo-print: la chiave
        for (int j=0;j<po;j++) pop();
        { Ctx::Versione ver; ver.tipo=2; ver.madre=st.stato; st.stato=nuovaVersione(ver); }     // la comprensione cresce: la sua lunghezza cambia (indici-chiavi-verify)
        return;
      }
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
      case P_LISKOV: return;                    // redef-e-liskov (REDEF e' nel corpo di una classe, che si salta)
      case P_CLASS_WITH: case P_GUARD: return;  // stati-classi: registrano lo stato a runtime
      case P_STATE_PRE: {
        // change stati-verify: il pre implicito di un metodo protetto, "<Classe> <k> <metodo>":
        // nell'unita' del metodo un'ipotesi (l'interprete la controlla all'ingresso, comunque il metodo
        // sia chiamato), nella testa rieseguita a una chiamata su un ricevente esatto l'obbligo
        istringstream is(x.op); string c, m; int sk=0;
        is >> c >> sk >> m;
        if (!haThis || statoGenitore(c,sk)<0 || modo==M_CODA) { effetti(); return; }
        bool ap=false;
        string v=catena(c,sk,thisLegato,ap);
        if (modo==M_TESTA && !preAllargabile) obbligo("state of "+c+"."+m,v,eNot(v),true,ap);
        else { obbligoOsservato("state",v); assumi(v); }
        return;
      }
      case P_CLASS_INVARIANT: return;           // invarianti di classe: nessun obbligo (le funzioni nascoste sono unita')
      // change librerie-native: NATIVE_ARGS controlla i tipi dei parametri, gia' ipotesi dell'unita'. Il
      // C++ non puo' cambiare niente di cpl2, quindi NATIVE non ha effetti: con il corpo di riserva si
      // verifica quello, senza ("- f firma") il risultato e' un valore qualunque del tipo dichiarato
      case P_NATIVE_ARGS: return;
      case P_NATIVE: {
        if (x.op.compare(0,1,"-")!=0) return;
        auto r=st.vars.find("result");
        if (r==st.vars.end()) return;
        r->second.v=nuovoVar(r->second,r->second.t);
        r->second.v.approx=true;
        return;
      }
      case P_MODULE_LOCAL: case P_QUESTION: case P_EFFECTS: case P_POSTS: return;
      // change generatori: fra la chiamata e il primo Next, e a ogni yield, gira altro codice; le variabili
      // locali restano. Non sono effetti di questa funzione (reads, modifies)
      case P_GENERATOR:
        { Muto m; effetti(); }
        if (haThis && u && u->metodo && modo==M_UNITA && !u->classe.empty()) ipotesiInvariante(u->classe,thisLegato);
        return;
      case P_YIELD: {
        Val v=pop();
        if (u && u->risTs && u->risTs->args.size()==1) {
          const TipoS& T=u->risTs->args[0];
          if (T.t!=T_UNK) controllaTipo("yield",T.t,T.cls,make_shared<TipoS>(T),v);
        }
        if (haThis && u && u->metodo && modo==M_UNITA) invarianteQui();
        { Muto m; effetti(); }
        if (haThis && u && u->metodo && modo==M_UNITA && !u->classe.empty()) ipotesiInvariante(u->classe,thisLegato);
        return;
      }
      // change thread-a-turno
      case P_START: avvia(k); return;
      case P_OWN: dimenticaShared(x,true); return;
      case P_OWN_WHEN: { Val c=pop(); richiediBool(c); assumi(c.b); return; }
      case P_ENDOWN: fineOwn(k); return;
      case P_SHARED: return;
      case P_EMITEVENT: return;                 // change eventi: l'inizio (il giro: eseguiUnita)
      case P_OBSERVER: osserva(k); return;
      case P_PURE: return;                      // funzioni-pure: solo un marcatore per l'interprete
      case P_PURE_READ: return;                 // il controllo di una lettura in una funzione pura: nessun effetto
      // change leggi-e-test: <f> di una func/proc controlla solo la dichiarazione; un test senza
      // --laws salta a Lfine (operando "<tipo> Lfine"), quindi i suoi pezzi non si raggiungono
      case P_IMPLEMENTS_FUNC: for (long long j=0;j<x.n;j++) pop(); return;
      case P_TEST: {
        size_t b=x.op.find(' ');
        int l=b==string::npos?-1:atoi(x.op.c_str()+b+1);
        auto p=posLabel.find(l);
        if (p==posLabel.end()) interrompi("label");
        if (p->second>k) pend[l].push_back(st);
        st.vivo=false;
        return;
      }
      case P_IMPORT: case P_FROM: {
        int po,pu; effetto(x,po,pu);
        for (int j=0;j<po;j++) pop();
        // change moduli-verify: l'obbligo import q; con from i nomi presi (name x of q) dichiarati qui
        // con il loro valore. Dopo un errore certo si prosegue come se il modulo ci fosse
        auto im=M->importi.find(k);
        if (im==M->importi.end()) return;
        if (x.code==P_IMPORT) { for (const string& q:im->second) obbligoImport(q); return; }
        obbligoImport(im->second[0]);
        auto mq=M->perNome.find(im->second[0]);
        for (size_t i=1;i<im->second.size();i++) {
          const string& n=im->second[i];
          Var v; v.t=T_UNK; v.tv=T_UNK;
          if (mq!=M->perNome.end() && mq->second->esito==0) {
            Modulo* q=mq->second;
            obbligoNomeModulo(q,n,false);
            Var t;
            if (varDi(q,n,t)) { v.t=t.t; v.tv=t.tv; v.cls=t.cls; }
            v.v=valoreDi(q,n);
            v.cost=q->costanti.count(n) || q->dichiarati.count(n);
          } else { v.v=nuovoDi(C(),T_UNK,true); }
          st.vars[chiaveModulo(n)]=v;
        }
        return;
      }
      case P_IMPORTID: push(vOpaco()); return;
      case P_IMPORTIDX: return;
    }
    // un pcode che solleva o esegue codice qualunque: valore opaco ed effetti di chiamata
    int po,pu;
    if (!effetto(x,po,pu)) interrompi(x.code==P_COMMENT?"COMMENT":pcodetxt[x.code]);
    if ((x.code==P_LOADX || x.code==P_STOREX || x.code==P_SLICE || x.code==P_STORESLICE || x.code==P_MULTISTORESLICE) && po>0)
      riceventeOggetto(cima(po-1));            // il contenitore, sotto indice e valore
    // change nomi-membri-verify: dopo riceventeOggetto, cosi' il controesempio non e' un ricevente nil
    if ((x.code==P_LOADX || x.code==P_STOREX) && po>0) controllaMembro(cima(po-1),primaParola(x.op),x.code==P_STOREX);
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
  if (c==P_FUNC || c==P_PROC || c==P_EVENT) { apre=-1; chiude1=P_ENDFUNC; chiude2=P_ENDPROC; }
  else if (c==P_CLASS || c==P_GENERIC_CLASS) { apre=c; chiude1=P_ENDCLASS; }
  else if (c==P_WITH_TYPE) { apre=P_WITH_TYPE; chiude1=P_ENDWITH; }
  else if (c==P_TRY) { apre=P_TRY; chiude1=P_ENDFINALLY; }
  else return k;
  int prof=0;
  for (int j=k+1;j<(int)prg.size();j++) {
    int d=prg[j].code;
    if ((apre==-1 && (d==P_FUNC || d==P_PROC || d==P_EVENT)) || d==apre) prof++;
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

// change verifica-parametri-valore: GENERIC_FUNC all'indice g, la sua FUNC/PROC a k. Per ogni parametro
// il cui tipo e' esattamente [LOAD C] [un pcode per argomento] GENERIC_INST m [NOT_TYPE], con C
// una classe generica del modulo, il modello: C e il nome scritto in ogni posizione (LOAD n)
static void leggiModelli(int g,int k){
  InfoGenerica info;
  istringstream is(prg[g].op);
  string w;
  while (is >> w) { size_t p=w.find('='); if (p!=string::npos) info.valori.push_back(w.substr(0,p)); }
  if (info.valori.empty()) return;
  int s=k+1;
  for (int j=k+1;j<(int)prg.size() && prg[j].code!=P_ENDPARM;j++) {
    int c=prg[j].code;
    if (c==P_PARM_REF || c==P_PARM_REF_DEFAULT || c==P_PARM_VA || c==P_PARM_VD) return;
    if (c!=P_PARM && c!=P_PARM_DEFAULT) continue;
    ModelloParm mp;
    int e=j;
    if (e-1>=s && prg[e-1].code==P_NOT_TYPE) e--;
    if (e-1>=s && prg[e-1].code==P_GENERIC_INST) {
      int m=(int)prg[e-1].n;
      int t=e-1-m-1;
      int tc=t>=s?prg[t].code:-1;
      if (t==s && (tc==P_LOAD || tc==P_LOAD_LOCAL || tc==P_LOAD_MODULE) && classiGeneriche.count(primaParola(prg[t].op))) {
        mp.templ=primaParola(prg[t].op);
        for (int q=t+1;q<e-1;q++) {
          int qc=prg[q].code;
          mp.nomi.push_back(qc==P_LOAD || qc==P_LOAD_LOCAL || qc==P_LOAD_MODULE?primaParola(prg[q].op):"");
        }
      }
    }
    if (mp.templ.empty()) {
      // un tipo che nomina un parametro della func senza essere un modello puo' dedurlo
      vector<string> nomiPar;
      istringstream ip(prg[g].op);
      string wp;
      while (ip >> wp) nomiPar.push_back(wp.substr(0,wp.find_first_of(":=")));
      for (int q=s;q<j;q++) {
        int qc=prg[q].code;
        if ((qc==P_LOAD || qc==P_LOAD_LOCAL || qc==P_LOAD_MODULE) &&
            find(nomiPar.begin(),nomiPar.end(),primaParola(prg[q].op))!=nomiPar.end()) mp.altro=true;
      }
    }
    info.parms.push_back(mp);
    if (c==P_PARM_DEFAULT) { while (j<(int)prg.size() && prg[j].code!=P_ENDPARM_DEFAULT) j++; }
    s=j+1;
  }
  modelliFunz[prg[k].op]=info;
}

// change verifica-parametri-valore: una variabile del modulo e' stabile se nessun codice fuori dal
// codice di modulo puo' scriverla: nessuna scrittura per nome (ne' un @x) nei corpi di func, proc,
// classi e predicati with, nessun STOREX con quel nome (thismodule.x, o il modulo letto in una
// variabile), e nessun import di un modulo non nativo (che potrebbe importare questo e scriverla).
// Le scritture del codice di modulo le segue l'esecuzione simbolica
static void calcolaStabili(){
  stabili.clear();
  for (const Ins& x:prg) {
    if ((x.code==P_IMPORTID || x.code==P_IMPORTIDX) && x.op!="time" && x.op!="file" && x.op!="socket" && x.op!="ipc" && x.op!="param" && x.op!="zip" && x.op!="os" && x.op!="term") return;
  }
  vector<int> dentro(prg.size()+1,0);
  for (int k=0;k<(int)prg.size();k++) {
    int c=prg[k].code, f=-1;
    if (c==P_FUNC || c==P_PROC || c==P_EVENT || c==P_CLASS || c==P_GENERIC_CLASS || c==P_WITH_TYPE) f=fineDi[k];
    else if (c==P_GENERIC_FUNC) { int g=funzioneGenerica(k); if (g>=0) f=fineDi[g]; }
    if (f>=k) { dentro[k]++; dentro[f+1]--; }
  }
  set<string> nonStabili;
  int d=0;
  for (int k=0;k<(int)prg.size();k++) {
    d+=dentro[k];
    const Ins& x=prg[k];
    string n=primaParola(x.op);
    switch (x.code) {
      case P_STOREX: nonStabili.insert(n); break;
      case P_STORE: case P_STORE_LOCAL: case P_STORE_MODULE: case P_STORE_REF_LOCAL: case P_VAR: case P_VAR_STORE:
      case P_BLOCK_VAR: case P_BLOCK_VAR_STORE: case P_FOR_TO: case P_FOR_DOWNTO: case P_FOR_NEXT:
      case P_FOREACH_VAR: case P_FOREACH_KEY: case P_CATCH: case P_LOADREF: case P_STORE_INIT:
        if (d>0) nonStabili.insert(n);
        else if (x.code==P_VAR || x.code==P_VAR_STORE || x.code==P_BLOCK_VAR || x.code==P_BLOCK_VAR_STORE) stabili.insert(n);
        break;
    }
  }
  for (const string& n:nonStabili) stabili.erase(n);
}

static void leggiClassi();
static void collegaImport(Modulo* n);
static void dividiInUnita(){
  // i simboli degli import di moduli nativi: IMPORTID x seguito da IMPORT (non un nome puntato)
  for (int k=0;k+1<(int)prg.size();k++)
    if (prg[k].code==P_IMPORTID && moduliNativiBI.count(prg[k].op)) {
      int j=k+1;
      while (j<(int)prg.size() && (prg[j].code==P_IMPORTID || (prg[j].code==P_IMPORTIDX && j>k+1))) j++;
      if (j<(int)prg.size() && prg[j].code==P_IMPORT && prg[k+1].code!=P_IMPORTIDX) nativiImportati.insert(prg[k].op);
    }
  fineDi.assign(prg.size(),0);
  for (int k=0;k<(int)prg.size();k++) fineDi[k]=fineCorrispondente(k);
  // change moduli-verify: i moduli importati. Prima delle unita' (change redef-e-liskov): i tipi dei parametri e dei
  // risultati possono nominare una loro classe
  collegaImport(M);
  inBlocco.assign(prg.size(),0);
  for (int k=0,d=0;k<(int)prg.size();k++) {
    if (prg[k].code==P_BEGIN) d++;
    inBlocco[k]=d;
    if (prg[k].code==P_ENDBEGIN && d>0) d--;
  }
  int classe=-1, fineClasse=-1;
  string nomeClasse;
  map<int,int> generiche;                          // FUNC/PROC di un GENERIC_FUNC -> il GENERIC_FUNC
  for (int k=0;k<(int)prg.size();k++)
    if (prg[k].code==P_GENERIC_FUNC) { int g=funzioneGenerica(k); if (g>=0) generiche[g]=k; }
  // le classi del modulo: CLASS, le basi (LOAD <nome>), INHERIT n, le interfacce, IMPLEMENTS m
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code!=P_CLASS) continue;
    int it;
    InfoClasse c;
    vector<string> pila;
    for (int j=k+1;j<fineDi[k];j++) {
      const Ins& x=prg[j];
      if (x.code==P_LINE) break;
      if ((it=iterabileScritto(j,fineDi[k]))>=0) { pila.push_back("Iterable"); j=it; }
      else if (x.code==P_LOAD || x.code==P_LOAD_LOCAL || x.code==P_LOAD_MODULE) pila.push_back(primaParola(x.op));
      // change moduli-verify: q.A, una classe di un modulo importato (il simbolo si risolve dopo)
      else if (x.code==P_LOADX && !pila.empty()) pila.back()+="."+x.op;
      else if (x.code==P_INHERIT || x.code==P_IMPLEMENTS) {
        if ((long long)pila.size()<x.n) { c.basiNote=false; break; }
        for (auto b=pila.end()-x.n;b!=pila.end();++b) if (*b!="Iterable") c.basi.push_back(*b);
        pila.resize(pila.size()-x.n);
      }
      else if (x.code==P_LISKOV) break;
      else { c.basiNote=false; break; }               // m.A, mia[int]...: una base che non si conosce
    }
    for (int j=k+1;j<fineDi[k];j++)
      if ((prg[j].code==P_PROC || prg[j].code==P_FUNC) && (prg[j].op=="Init" || prg[j].op=="campi.init"))
        c.semplice=false;
    classiModulo[primaParola(prg[k].op)]=c;
  }
  // change stati-verify: i corpi delle classi prima delle unita', perche' i tipi dei parametri possono
  // nominare uno stato (C.Nome)
  leggiClassi();
  // i nomi dichiarati dal codice di modulo (fuori dai corpi di func, proc e classi)
  for (int k=0;k<(int)prg.size();k++) {
    const Ins& x=prg[k];
    switch (x.code) {
      case P_FUNC: case P_PROC: case P_EVENT:
        nomiModulo.insert(x.op);
        if (prg[fineDi[k]].code==P_ABSTRACT) astratteModulo.insert(x.op);
        k=fineDi[k];
        break;
      case P_IMPLEMENTS_FUNC: {                       // "n nome", dopo gli n tipi
        istringstream is(x.op);
        int n=0; string f;
        is >> n >> f;
        Implementa& im=implementaModulo[f];
        for (int j=k-n;j<k;j++) {
          int c=j>=0?prg[j].code:-1;
          if (c==P_LOAD || c==P_LOAD_LOCAL || c==P_LOAD_MODULE) im.astratte.insert(primaParola(prg[j].op));
          else im.noto=false;
        }
        if (n==1 && k>0 && prg[k-1].code==P_GENERIC_INST && prg[k-1].n==1) {       // change sort-e-compare
          int j=k-1;
          while (j>=0 && prg[j].code!=P_LINE) j--;
          int c=prg[j+1].code;
          if ((c==P_LOAD || c==P_LOAD_LOCAL || c==P_LOAD_MODULE) && primaParola(prg[j+1].op)=="Compare") im.confronto={j+2,k-1};
        }
        break;
      }
      case P_CLASS: case P_GENERIC_CLASS: nomiModulo.insert(primaParola(x.op)); k=fineDi[k]; break;
      case P_GENERIC_FUNC: {
        int g=funzioneGenerica(k);
        if (g>=0) { nomiModulo.insert(prg[g].op); k=fineDi[g]; }
        break;
      }
      case P_WITH_TYPE: k=fineDi[k]; break;
      case P_VAR: case P_VAR_STORE: case P_BLOCK_VAR: case P_BLOCK_VAR_STORE: case P_CATCH:
      case P_TYPEDECL: case P_ENUM:
        nomiModulo.insert(primaParola(x.op));
        if (x.code==P_ENUM) {
          istringstream is(x.op); string e,v;
          is >> e;
          set<string>& vs=enumModulo[e];
          while (is >> v) vs.insert(v);
        } else if (x.code==P_TYPEDECL) {
          // il tipo: i pcode dal LINE precedente (type e' un'istruzione di modulo, su una riga)
          int a=k-1;
          while (a>=0 && prg[a].code!=P_LINE) a--;
          aliasModulo[x.op]={a+1,k};
        }
        break;
      case P_IMPORTID: nomiModulo.insert(x.op); break;   // il primo componente di un import, i nomi di from
    }
  }
  leggiTemplate();                                 // change vincoli-verify
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code==P_CLASS || prg[k].code==P_GENERIC_CLASS) { classe=k; fineClasse=fineDi[k]; nomeClasse=primaParola(prg[k].op); }
    if (prg[k].code==P_GENERIC_CLASS) {
      leggiParametriValore(k);
      istringstream is(prg[k].op);
      string c,w;
      is >> c;
      vector<bool> val;
      while (is >> w) val.push_back(w.find('=')!=string::npos);
      classiGeneriche[c]=val;
    }
    if (k>fineClasse) classe=-1;
    if (prg[k].code!=P_FUNC && prg[k].code!=P_PROC && prg[k].code!=P_EVENT) continue;
    if (prg[k].op.compare(0,4,"law.")==0) continue;   // una legge (change leggi-e-test): non e' un'unita'
    Unita u;
    u.func=prg[k].code==P_FUNC;
    u.metodo=classe>=0;
    u.nome=u.metodo?nomeClasse+"."+prg[k].op:prg[k].op;
    if (u.metodo && prg[classe].code==P_CLASS) u.classe=nomeClasse;
    u.classeQui=classe;
    u.inizio=k;
    u.fine=fineDi[k];
    auto gen=generiche.find(k);
    if (gen!=generiche.end()) {
      // GENERIC_FUNC "T:0 U:1": i nomi dei parametri di tipo
      istringstream is(prg[gen->second].op);
      string w;
      while (is >> w) { u.parTipo.push_back(w.substr(0,w.find_first_of(":="))); u.nomiDichiarati.insert(u.parTipo.back()); }
      u.nomiDichiarati.insert(prg[k].op);
    }
    const vector<string>* pt=u.parTipo.empty()?nullptr:&u.parTipo;
    if (u.func) {
      int s=k-1;
      while (s>=0 && prg[s].code!=P_LINE && prg[s].code!=P_ENDFUNC && prg[s].code!=P_ENDPROC && prg[s].code!=P_ABSTRACT &&
             prg[s].code!=P_LOCAL && prg[s].code!=P_PROMISED && prg[s].code!=P_EFFECTS && prg[s].code!=P_INHERIT && prg[s].code!=P_POP && prg[s].code!=P_GENERIC_FUNC) s--;
      vector<TipoD> p;
      if (valutaTipi(s+1,k,p,pt) && !p.empty()) {
        u.ris=p.back().t; u.risCls=p.back().cls; u.risTs=p.back().s; u.risPar=p.back().par; u.risParNonNil=p.back().parNonNil;
      }
    }
    vector<TipoD> pila;
    int j=k+1;
    for (;j<u.fine && prg[j].code!=P_ENDPARM;j++) {
      const Ins& x=prg[j];
      if (x.code==P_PARM || x.code==P_PARM_DEFAULT || x.code==P_PARM_REF || x.code==P_PARM_REF_DEFAULT ||
          x.code==P_PARM_VA || x.code==P_PARM_VD) {
        Parm p;
        p.nome=x.op;
        if (pila.empty()) { u.ok=false; break; }
        p.t=pila.back().t; p.cls=pila.back().cls; p.ts=pila.back().s; p.par=pila.back().par; p.parNonNil=pila.back().parNonNil; p.oggetti=pila.back().oggetti;
        p.istTempl=pila.back().istTempl; p.istArgs=pila.back().istArgs; p.istNonNil=pila.back().istNonNil;
        pila.pop_back();
        p.def=x.code==P_PARM_DEFAULT || x.code==P_PARM_REF_DEFAULT;
        p.rif=x.code==P_PARM_REF || x.code==P_PARM_REF_DEFAULT;
        p.variadico=x.code==P_PARM_VA || x.code==P_PARM_VD;
        // un variadico e' sempre un container (mai nil all'ingresso: preparaUnita), ma lo slot ha
        // il tipo array[T]/dict[T] senza !, quindi il corpo puo' assegnargli nil
        if (p.variadico) {
          // change argomenti-nome-verify: il tipo degli elementi (sconosciuto per un parametro di tipo)
          if (p.par>=0) p.elem.t=T_UNK;
          else if (p.ts) p.elem=senzaWith(*p.ts);      // change with-verify: un with negli elementi: fuori
          else { p.elem.t=p.t; p.elem.cls=p.cls; }
          p.va=x.code==P_PARM_VA;
          p.t=T_OTHER; p.cls=x.code==P_PARM_VA?"#array":"#dict"; p.ts.reset(); p.par=-1;
        }
        if (p.def) { p.defIni=j+1; while (j<u.fine && prg[j].code!=P_ENDPARM_DEFAULT) j++; p.defFine=j; }
        u.parms.push_back(p);
        u.nomiDichiarati.insert(p.nome);
        continue;
      }
      if (!valutaTipi(j,j+1,pila,pt)) { u.ok=false; break; }
      if (x.code==P_WITH_TYPE) j=fineDi[j];       // change with-verify: il predicato non e' un tipo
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
    for (int q=u.corpo;q<u.fine;q++) if (prg[q].code==P_GENERATOR) { u.generatore=u.risNonNil=true; break; }
    u.codaInizio=u.fine;
    u.codaOk=true;
    // change eventi
    u.evento=prg[k].code==P_EVENT;
    for (int q=u.corpo;q<u.fine;q++) {
      if (prg[q].code==P_EMITEVENT && prg[q].op[0]!='-') u.giro=q;
      if (prg[q].code==P_OBSERVER) { u.conOsserva=true; u.testaFine=max(u.testaFine,q+1); }
    }
    if (u.evento) for (int q=u.fine+1;q<=u.fine+2 && q<(int)prg.size();q++) if (prg[q].code==P_EFFECTS && primaParola(prg[q].op)==prg[k].op) {
      istringstream is(prg[q].op);
      string w;
      is >> w;
      while (is >> w) if (w.compare(0,9,"modifies=")==0) {
        istringstream l(w.substr(9));
        u.haModifica=w!="modifies=?";
        while (getline(l,w,',')) u.modifica.push_back(w);
      }
    }
    if (primoPost>=0) {
      int s=inizioEspressione(primoPost,(int)prg[primoPost].n,u.testaFine);
      if (s<0) u.codaOk=false;
      else u.codaInizio=s;
    }
    // change contratti-ereditati
    {
      int z=u.corpo;
      set<string> corpo, scritti;
      for (;z<u.fine && prg[z].code!=P_POSTS;z++) {
        int c=prg[z].code;
        if (c==P_VAR || c==P_VAR_STORE || c==P_BLOCK_VAR || c==P_BLOCK_VAR_STORE || c==P_CATCH) {
          string n=primaParola(prg[z].op);
          if (n.compare(0,4,"old.")!=0 || c!=P_VAR_STORE) corpo.insert(n);
        }
        if (c==P_STORE || c==P_STORE_LOCAL || c==P_LOADREF || c==P_FOR_TO || c==P_FOR_DOWNTO || c==P_FOREACH_VAR || c==P_FOREACH_KEY)
          scritti.insert(primaParola(prg[z].op));
        if (c==P_PRE && inBlocco[z]==0) u.conPre=true;
      }
      for (const Parm& p:u.parms) if (scritti.count(p.nome) && !p.rif) corpo.insert(p.nome); else corpo.erase(p.nome);
      bool buono=true;
      for (int q=z+1, da=z+1;q<u.fine;q++) {
        if ((prg[q].code==P_LOAD || prg[q].code==P_LOAD_LOCAL) && corpo.count(primaParola(prg[q].op))) buono=false;
        if (prg[q].code!=P_POST) continue;
        if (buono) u.postEred.push_back({da,q});
        da=q+1; buono=true;
      }
    }
    for (int q=u.corpo;q<u.fine;q++) {
      int c=prg[q].code;
      if (c==P_VAR || c==P_VAR_STORE || c==P_BLOCK_VAR || c==P_BLOCK_VAR_STORE || c==P_CATCH)
        u.nomiDichiarati.insert(primaParola(prg[q].op));
    }
    bool mod=false;
    // il corpo dopo la testa: i salvataggi old.x della testa non sono scritture del corpo (la coda
    // rieseguita alla chiamata deve vedere il valore salvato, non uno qualunque)
    scritti(u.testaFine,u.codaInizio,true,u.scrittiCorpo,mod);
    // change argomenti-nome-verify: un parametro per referenza scritto, o ripassato con @, cambia la
    // variabile del chiamante; un contenitore passato resta com'e' se il corpo non chiama niente
    for (int q=u.testaFine;q<u.codaInizio && q<(int)prg.size();q++) {
      const Ins& x=prg[q];
      if (x.code==P_STORE_REF_LOCAL || x.code==P_LOADREF || x.code==P_STORE_LOCAL || x.code==P_STORE) u.rifScritti.insert(primaParola(x.op));
      if (x.code==P_CALL || x.code==P_STORESLICE || x.code==P_MULTISTORESLICE || x.code==P_STOREX || x.code==P_COMPR_APPEND || x.code==P_START ||
          x.code==P_PRINT || x.code==P_PRINT_CONT || x.code==P_DICT)      // possono eseguire un Print (metodo-print)
        u.corpoSenzaChiamate=false;
    }
    if (u.evento) for (const Parm& p:u.parms) if (p.rif) u.rifScritti.insert(p.nome);
    unita.push_back(u);
    if (!u.metodo && gen==generiche.end()) funcModulo[prg[k].op]=(int)unita.size()-1;
    // una func generica senza parametri valore: le chiamate alle sue istanziazioni si risolvono
    // (change vincoli-verify: anche con vincoli, quando sono certamente soddisfatti)
    if (!u.metodo && gen!=generiche.end() && prg[gen->second].op.find('=')==string::npos)
      funcGeneriche[prg[k].op]=(int)unita.size()-1;
    if (!u.metodo && gen!=generiche.end()) leggiModelli(gen->second,k);
  }
  calcolaStabili();
}

// ---------------------------------------------------------------------------------------------
// le leggi come ipotesi (change leggi-in-verify)

// una legge a una riga usabile: la func nascosta law.<s>.<n> come unita' (parametri della legge,
// poi il soggetto), la chiave del soggetto in funzPure e gli schemi: per ogni chiamata del soggetto
// nella legge con argomenti che sono parametri della legge, l'indice del parametro di ogni argomento
struct Legge { string nome, soggetto, chiave; Unita u; vector<vector<int>> schemi; };
static vector<Legge> leggiUsabili;
static vector<pair<string,string>> leggiEscluse;   // nome, motivo (VERIFY_UNITA)

static bool tipoLeggeAmmesso(Ty t){
  return t==T_INT || t==T_INTN || t==T_BOOL || t==T_BOOLN || t==T_ANY || t==T_CLS || t==T_CLSN;
}

static void funzioniPure(){
  int k=0;
  for (auto& [n,idx]:funcModulo) {
    const Unita& u=unita[idx];
    if (!u.func || u.metodo || !u.ok || u.corpo>=(int)prg.size() || prg[u.corpo].code!=P_PURE) continue;
    if (!(u.ris==T_INT || u.ris==T_INTN || u.ris==T_BOOL || u.ris==T_BOOLN) || u.risPar>=0) continue;
    InfoFunz f;
    bool ok=true;
    for (const Parm& p:u.parms) {
      if (p.rif || p.variadico) ok=false;
      if (!(p.t==T_INT || p.t==T_INTN || p.t==T_BOOL || p.t==T_BOOLN)) f.stato=true;
    }
    if (!ok) continue;
    f.k=k++;
    f.npar=(int)u.parms.size();
    funzPure[astratteModulo.count(n)?"@"+n:n]=f;
  }
}

static void leggiDelModulo(){
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code!=P_FUNC || prg[k].op.compare(0,4,"law.")!=0) continue;
    Legge L;
    L.nome=prg[k].op.substr(4);
    size_t d=L.nome.rfind('.');
    if (d==string::npos) continue;
    L.soggetto=L.nome.substr(0,d);
    L.u.nome=prg[k].op; L.u.func=true; L.u.inizio=k; L.u.fine=fineDi[k];
    vector<TipoD> pila;
    int j=k+1;
    bool ok=true;
    for (;j<L.u.fine && prg[j].code!=P_ENDPARM;j++) {
      if (prg[j].code==P_PARM) {
        if (pila.empty()) { ok=false; break; }
        Parm p; p.nome=prg[j].op; p.t=pila.back().t; p.cls=pila.back().cls; pila.pop_back();
        L.u.parms.push_back(p);
        continue;
      }
      if (!valutaTipi(j,j+1,pila)) { ok=false; break; }
      if (prg[j].code==P_WITH_TYPE) j=fineDi[j];  // change with-verify
    }
    L.u.corpo=j+1;
    auto escludi=[&](const char* m){ leggiEscluse.push_back({L.nome,m}); };
    if (!ok || L.u.parms.empty()) { escludi("parameters"); continue; }
    Parm sogg=L.u.parms.back();
    L.u.parms.pop_back();
    if (L.u.corpo>=L.u.fine || prg[L.u.corpo].code!=P_PURE) { escludi("not a one-line law"); continue; }
    L.chiave=astratteModulo.count(L.soggetto)?"@"+L.soggetto:L.soggetto;
    auto f=funzPure.find(L.chiave);
    if (f==funzPure.end()) { escludi("the subject is not a pure func with an int or bool result"); continue; }
    bool tipiOk=true;
    for (const Parm& p:L.u.parms) if (!tipoLeggeAmmesso(p.t)) tipiOk=false;
    if (!tipiOk) { escludi("parameter type"); continue; }
    map<string,int> indice;
    for (int q=0;q<(int)L.u.parms.size();q++) indice[L.u.parms[q].nome]=q;
    int np=f->second.npar;
    for (int q=L.u.corpo;q+np+1<L.u.fine;q++) {
      if (prg[q].code!=P_LOAD_LOCAL || primaParola(prg[q].op)!=sogg.nome) continue;
      vector<int> sc;
      for (int a=0;a<np;a++) {
        const Ins& x=prg[q+1+a];
        auto it=x.code==P_LOAD_LOCAL?indice.find(primaParola(x.op)):indice.end();
        if (it==indice.end()) break;
        sc.push_back(it->second);
      }
      const Ins& c=prg[q+1+np];
      if ((int)sc.size()!=np || c.code!=P_CALL || c.n!=np || c.callConFlag) continue;
      set<int> legati(sc.begin(),sc.end());
      if ((int)legati.size()==(int)L.u.parms.size()) L.schemi.push_back(sc);
    }
    if (L.schemi.empty()) { escludi("no call of the subject binds every parameter"); continue; }
    L.u.parms.push_back(sogg);     // il soggetto resta l'ultimo parametro dell'unita'
    leggiUsabili.push_back(L);
  }
}

// un'istanza della legge L sull'applicazione ap con lo schema sc: la legge eseguita con i parametri
// legati agli argomenti; l'ipotesi e' "argomenti dei tipi della legge e valutazione senza errori
// implicano risultato true"
static void istanzia(shared_ptr<Ctx> ctx,Legge& L,const vector<int>& sc,const Applicazione& ap,set<string>& fatte){
  Esec e(ctx,true,&L.u);
  e.modoLegge=true;
  e.profondita=1;
  e.st.stato=ap.stato;
  size_t np=L.u.parms.size()-1;
  vector<const Val*> leg(np,nullptr);
  string guardia="true";
  for (size_t j=0;j<sc.size();j++) {
    const Val& a=ap.args[j];
    if (!leg[sc[j]]) { leg[sc[j]]=&a; continue; }
    auto x=e.argomento(*leg[sc[j]]), y=e.argomento(a);
    for (int q=0;q<4;q++) guardia=eAnd(guardia,eEq(x[q],y[q]));
  }
  string chiave=L.nome+" "+to_string(ap.stato);
  for (size_t p=0;p<np;p++) for (const string& t:e.argomento(*leg[p])) chiave+=" "+t;
  if (ap.conImpl) chiave+=" "+e.idTermine(ap.impl);
  if (!fatte.insert(chiave).second) return;
  for (size_t p=0;p<np;p++) {
    const Parm& pa=L.u.parms[p];
    const Val& v=*leg[p];
    if (pa.t==T_INT || pa.t==T_INTN) guardia=eAnd(guardia,tagE(v,1));
    else if (pa.t==T_BOOL || pa.t==T_BOOLN) guardia=eAnd(guardia,tagE(v,2));
    else if (pa.t==T_CLS || pa.t==T_CLSN) { bool ap_=false; guardia=eAnd(guardia,eAnd(tagE(v,3),e.istanzaDi(v,pa.cls,ap_))); }
    Var x; x.t=pa.t; x.tv=pa.t; x.cls=pa.cls; x.v=v;
    e.st.vars[pa.nome]=x;
  }
  Val s;
  if (ap.conImpl) { s=ap.impl; s.func.clear(); s.di=L.chiave; s.esatta=false; }
  else { s=vOpaco(); s.func=L.soggetto; s.di="&"+L.soggetto; s.esatta=true; s.id=idFunz(L.soggetto); }
  Var xs; xs.t=T_ANY; xs.tv=T_ANY; xs.v=s;
  e.st.vars[L.u.parms.back().nome]=xs;
  Var r; r.t=T_ANY; r.tv=T_ANY; r.v=vNil();
  e.st.vars["result"]=r;
  try { e.esegui(L.u.corpo,L.u.fine); } catch (Interrotto&) { return; }
  if (!e.st.vivo) return;
  auto it=e.st.vars.find("result");
  if (it==e.st.vars.end()) return;
  const Val& v=it->second.v;
  string tesi=eAnd(tagE(v,2),v.b);
  string ipotesi=eAnd(guardia,e.st.pc);
  if (ipotesi=="false" || tesi=="true") return;
  ctx->leggi.push_back("(assert (=> "+ipotesi+" "+tesi+"))");
}

// istanzia le leggi sulle applicazioni dell'unita', due giri (le istanze ne creano di nuove)
static void istanziaLeggi(shared_ptr<Ctx> ctx){
  if (leggiUsabili.empty()) return;
  set<string> fatte;
  size_t da=0;
  for (int giro=0;giro<2;giro++) {
    size_t a=ctx->applicazioni.size();
    for (size_t q=da;q<a;q++) {
      shared_ptr<Applicazione> ap=ctx->applicazioni[q];
      for (Legge& L:leggiUsabili) if (L.chiave==ap->chiave)
        for (const auto& sc:L.schemi) istanzia(ctx,L,sc,*ap,fatte);
    }
    da=a;
  }
}

// ---------------------------------------------------------------------------------------------
// il solver (D6)

static string solver="z3";
static string dirTemp;
static int nQuery=0;

// le differenze fra Linux e Windows (MinGW-w64) stanno tutte in queste funzioni
#ifdef _WIN32
static const char separatorePath=';';
static const char* const barre="/\\:";
// su Windows non c'e' il permesso di esecuzione (X_OK non e' valido per access): basta che il file
// ci sia, anche con .exe sottinteso
static bool eseguibile(const string& p){
  error_code e;
  return filesystem::is_regular_file(p,e) || filesystem::is_regular_file(p+".exe",e);
}
#else
static const char separatorePath=':';
static const char* const barre="/";
static bool eseguibile(const string& p){ return access(p.c_str(),X_OK)==0; }
#endif

static bool trovaSolver(const string& s){
  if (s.find_first_of(barre)!=string::npos) return eseguibile(s);
  const char* path=getenv("PATH");
  if (!path) return false;
  string p(path);
  size_t a=0;
  while (a<=p.size()) {
    size_t b=p.find(separatorePath,a);
    if (b==string::npos) b=p.size();
    string d=p.substr(a,b-a);
    if (d.empty()) d=".";
    if (eseguibile(d+"/"+s)) return true;
    a=b+1;
  }
  return false;
}

// una parola per la shell: '...' per sh, "..." con le barre rovesciate per cmd.exe
static string virgolette(const string& s){
#ifdef _WIN32
  string r="\"";
  for (char c:s) r+=c=='/'?'\\':c;
  return r+"\"";
#else
  string r="'";
  for (char c:s) { if (c=='\'') r+="'\\''"; else r+=c; }
  return r+"'";
#endif
}

static int eseguiComando(const string& cmd){
#ifdef _WIN32
  // cmd.exe /c toglie la prima e l'ultima virgoletta: una coppia in piu' (come in jit.cpp)
  return system(("\""+cmd+"\"").c_str());
#else
  return system(cmd.c_str());
#endif
}

// una directory temporanea nuova; "" se non si puo' creare
static string creaDirTemp(){
#ifdef _WIN32
  // niente mkdtemp: un nome a caso in TEMP, ritentato se esiste gia'
  error_code e;
  filesystem::path base=filesystem::temp_directory_path(e);
  if (e) return "";
  random_device rd;
  for (int i=0;i<100;i++) {
    char nome[32];
    snprintf(nome,sizeof(nome),"verify-%08x",(unsigned)rd());
    if (filesystem::create_directory(base/nome,e)) return (base/nome).string();
    if (e) return "";
  }
  return "";
#else
  const char* t=getenv("TMPDIR");
  string tmpl=string(t && *t?t:"/tmp")+"/verifyXXXXXX";
  return mkdtemp(&tmpl[0])?tmpl:"";
#endif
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

// change init-e-valori-enum-verify: un ingresso di un enum di cui la query usa il valore, e il valore del modello con il
// suo nome (le stesse regole di idDiEnum: un numero che non e' un valore dell'enum vale come il primo dei suoi nomi)
static bool conValoreEnum(const Obbligo& o,const Val& v){
  decltype(enumModulo)::mapped_type vals;
  return !v.tipo && eEnum(v.di) && !v.id.empty() && o.ctx->dichiarati.count(v.id) && Esec::valoriEnum(v.di.substr(3),vals) && !vals.empty();
}
static string nomeValoreEnum(const string& di,const string& n){
  decltype(enumModulo)::mapped_type vals;
  Esec::valoriEnum(di.substr(3),vals);
  string e=nomeCortoEnum(di), ch=Esec::chiaveEnum(di);
  for (const string& w:vals) if ("-"+identitaEnum(ch,w).substr(2)==n) return e+"."+w;
  return e+"."+*vals.begin();
}
// "sat", "unsat", "unknown"; in modello i valori degli ingressi
static string chiedi(const Obbligo& o,const string& obiettivo,string& modello,bool conLeggi,bool conAttributi,
                     bool conContenitori,bool conOsservatori){
  string f=dirTemp+"/q"+to_string(nQuery++)+".smt2";
  {
    ofstream q(f);
    q << "(set-option :produce-models true)\n";
    for (const string& r:o.ctx->righe) q << r << "\n";
    if (conLeggi) for (const string& r:o.ctx->leggi) q << r << "\n";
    if (conAttributi) for (const string& r:o.ctx->ipotesiAttributi) q << "(assert " << r << ")\n";
    if (conContenitori) for (const string& r:o.ctx->ipotesiContenitori) q << "(assert " << r << ")\n";
    if (conOsservatori) for (const string& r:o.ctx->ipotesiOsservatori) q << "(assert " << r << ")\n";
    q << "(assert " << o.pc << ")\n";
    q << "(assert " << obiettivo << ")\n";
    q << "(check-sat)\n";
    for (const auto& in:o.ingressi) q << "(get-value (" << in.second.tag << " " << in.second.i << " " << in.second.b << (conValoreEnum(o,in.second)?" "+in.second.id:string()) << "))\n";
  }
  string out=f+".out";
  string cmd=virgolette(solver)+" -T:10 "+virgolette(f)+" > "+virgolette(out)+" 2>&1";
  int rc=eseguiComando(cmd);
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
      if (!leggiSexp(s,p,e) || !e.lista || e.figli.size()<3) break;
      string t=valoreSexp(e.figli[0].figli.size()==2?e.figli[0].figli[1]:Sexp());
      string i=valoreSexp(e.figli[1].figli.size()==2?e.figli[1].figli[1]:Sexp());
      string b=valoreSexp(e.figli[2].figli.size()==2?e.figli[2].figli[1]:Sexp());
      string v=t=="0"?"nil":t=="1"?i:t=="2"?b:"<other value>";
      if (t=="3" && e.figli.size()==4) v=nomeValoreEnum(in.second.di,valoreSexp(e.figli[3].figli.size()==2?e.figli[3].figli[1]:Sexp()));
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
static cliLista cartellePath;              // change cartella-lib
static const cliOpzione tabOpzioni[]={
  {"all",0,NULL,"also list the proved obligations",CLI_OPZIONE,&tuttiOpzione},
  {"no-overflow",0,NULL,"do not check integer overflow (assume it never happens)",CLI_OPZIONE,&noOverflowOpzione},
  {"types",0,NULL,"only print the types deduced for the variables declared with ? or any",CLI_OPZIONE,&tipiOpzione},
  {"effects",0,NULL,"only print the module variables that each function reads and modifies",CLI_OPZIONE,&effettiOpzione},
  {"solver",0,NULL,"the SMT solver to run (default: z3 in the PATH)",CLI_VALORE,&solverOpzione},
  {"path",'p',NULL,"search this folder too for the imported modules, before lib (can be repeated)",CLI_LISTA,&cartellePath},
  {"help",'h',NULL,"print this usage",CLI_OPZIONE,&helpOpzione},
};
static const int nOpzioni=sizeof(tabOpzioni)/sizeof(tabOpzioni[0]);

static void uso(FILE* out){
  fprintf(out,"usage: cpl2-verify [options] <file.pcd>\n");
  fprintf(out,"Proves the contracts, assertions and runtime checks of a cpl2 program without running it.\n");
  cliOpzioni(tabOpzioni,nOpzioni,out);
}

// ---------------------------------------------------------------------------------------------
// le dichiarazioni di classe (change verifica-dichiarazioni-classi): le regole che l'interprete
// controlla a ENDCLASS (pcodeEndClass::exec: expandBaseClasses, checkNomiBloccati,
// checkMetodiSpeciali, checkAccessori, checkImplementClasses), ripetute su una tabella dei membri
// letta dal corpo della classe nel p-code. Stessi messaggi, stesso ordine. Le classi generiche e le
// basi che non sono classi del modulo non si decidono (incerto). Chi cambia una regola
// nell'interprete la cambia anche qui.

static TabClasse& tabellaClasse(const string& nome);
static string metodoDiClasse(const string& cls,const string& m){
  if (cls.empty() || cls[0]=='#' || cls[0]=='@' || cls[0]=='&' || !classiLette.count(cls)) return "";
  const TabClasse& t=tabellaClasse(cls);
  if (t.incerto || t.altri) return "";
  for (const MembroClasse& x:t.layout)
    if (x.nome==m) return t.altri?"":x.metodo && !x.generico && !x.locale && !x.origine.empty()?x.origine+"."+m:"";
  return "";
}

// change reads-modifies: n e' un attributo o un metodo di cls (non uno stato, che esegue la sua condizione)
static bool tabellaCerta(const string& cls){ return classiLette.count(cls) && !tabellaClasse(cls).incerto; }
static bool basiDiClasse(const string& cls,vector<string>& basi){
  auto it=classiLette.find(cls);
  if (it==classiLette.end() || !it->second.basiNote) return false;
  basi=it->second.eredita;
  return true;
}
static bool membroCertoDi(const string& cls,const string& n){
  if (!classiLette.count(cls)) return false;
  for (const MembroClasse& x:tabellaClasse(cls).layout) if (x.nome==n) return x.metodo || x.statoK==0;
  return false;
}

static bool classeBloccaNome(const string& cls,const string& n){
  if (cls.empty()) return false;
  auto c=classiLette.find(cls);
  if (c==classiLette.end()) return false;
  for (const string& x:c->second.usati) if (x==n) return true;
  return false;
}
static map<string,TabClasse> tabClassi;

static string nomeTipoSemplice(const string& chiave){
  // la chiave e' il p-code del tipo (codici separati da spazi); un tipo base, con ! in coda
  static const map<int,string> base={{P_INT_TYPE,"int"},{P_STR_TYPE,"str"},{P_BOOL_TYPE,"bool"},
    {P_FLOAT_TYPE,"float"},{P_DATE_TYPE,"date"},{P_DATETIME_TYPE,"datetime"},{P_TIME_TYPE,"clocktime"},
    {P_ANY_TYPE,"any"}};
  istringstream is(chiave);
  vector<int> c; int x;
  while (is >> x) c.push_back(x);
  if (c.empty()) return "any";
  auto it=base.find(c[0]);
  if (it==base.end()) return "";
  if (c.size()==1) return it->second;
  if (c.size()==2 && c[1]==P_NOT_TYPE && c[0]!=P_ANY_TYPE) return it->second+"!";
  return "";
}

static string chiaveTipo(int da,int a){
  string s;
  for (int j=da;j<a;j++) s+=to_string(prg[j].code)+(prg[j].op.empty()?"":":"+prg[j].op)+" ";
  return s;
}
static string chiaveSemplice(int da,int a){     // solo i codici: per nomeTipoSemplice
  string s;
  for (int j=da;j<a;j++) s+=to_string(prg[j].code)+" ";
  return s;
}

static int rigaPrecedente(int k){
  for (int j=k;j>=0;j--) if (prg[j].code==P_LINE) return j;
  return -1;
}

// i parametri della func o proc in j; ritorna il suo ENDPARM
static int leggiParametri(MembroClasse& m,int j,int fine){
  int e=j+1;
  int primoParm=-1, daParm=j+1;
  while (e<fine && prg[e].code!=P_ENDPARM) {
    int d=prg[e].code;
    if (d==P_PARM || d==P_PARM_DEFAULT || d==P_PARM_REF || d==P_PARM_REF_DEFAULT || d==P_PARM_VA || d==P_PARM_VD) {
      if (primoParm<0) {
        primoParm=e;
        m.tipoParm0=chiaveTipo(j+1,e)+"|"+chiaveSemplice(j+1,e);
        m.rif0=d==P_PARM_REF || d==P_PARM_REF_DEFAULT;
      }
      m.nParm++;
      m.parametri.push_back({primaParola(prg[e].op),(char)(d==P_PARM_REF || d==P_PARM_REF_DEFAULT?'@':d==P_PARM_VA?'.':d==P_PARM_VD?'*':0),
                             d==P_PARM_DEFAULT || d==P_PARM_REF || d==P_PARM_REF_DEFAULT,prg[e-1].code==P_NOT_TYPE,daParm,e});
      if (d==P_PARM_VA || d==P_PARM_VD) m.va=true;
      if (d==P_PARM_DEFAULT || d==P_PARM_REF_DEFAULT) while (e<fine && prg[e].code!=P_ENDPARM_DEFAULT) e++;
      daParm=e+1;
    }
    e++;
  }
  return e;
}
static void leggiClassi(){
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code!=P_CLASS) continue;
    ClasseLetta c;
    c.inizio=k; c.fine=fineDi[k];
    int j=k+1, it;
    vector<string> pila;
    vector<pair<int,int>> iterabili;
    for (;j<c.fine;j++) {
      const Ins& x=prg[j];
      if (x.code==P_LINE) break;
      if ((it=iterabileScritto(j,c.fine))>=0) { pila.push_back("Iterable"); iterabili.push_back({j+1,it}); j=it; }
      else if (x.code==P_LOAD || x.code==P_LOAD_LOCAL || x.code==P_LOAD_MODULE) pila.push_back(primaParola(x.op));
      else if (x.code==P_LOADX && !pila.empty()) pila.back()+="."+x.op;    // change moduli-verify: q.A
      else if (x.code==P_INHERIT || x.code==P_IMPLEMENTS) {
        if ((long long)pila.size()<x.n) { c.basiNote=false; break; }
        vector<string>& v=x.code==P_INHERIT?c.eredita:c.conforme;
        for (auto b=pila.end()-x.n;b!=pila.end();++b) if (*b!="Iterable" || iterabili.empty()) v.push_back(*b);
        if (x.code==P_IMPLEMENTS) c.iterabili=iterabili;
        else if (!iterabili.empty()) c.basiNote=false;     // Iterable come base: i suoi metodi astratti si ereditano
        pila.resize(pila.size()-x.n);
      }
      else if (x.code==P_LISKOV) {
        c.liskov=atoi(x.op.c_str());
        size_t s=x.op.find(' ');
        if (s!=string::npos) c.motivo=x.op.substr(s+1);
        break;
      }
      else { c.basiNote=false; break; }
    }
    int generica=-1;
    int tipoDa=-1, tipoA=-1;
    for (j=k+1;j<c.fine;j++) {
      const Ins& x=prg[j];
      auto attributo=[&](const string& n,bool costante=false,int da=-1,int a=-1){
        if (n.empty() || n.find('.')!=string::npos) return;
        MembroClasse m; m.nome=n; m.costante=costante; m.tipoDa=da; m.tipoA=a; c.propri.push_back(m);
      };
      auto proprio=[&](const string& n)->MembroClasse*{
        for (MembroClasse& m:c.propri) if (m.nome==n) return &m;
        return nullptr;
      };
      switch (x.code) {
        case P_VAR: case P_VAR_STORE: case P_BLOCK_VAR: case P_BLOCK_VAR_STORE: {
          // il tipo resta sulla pila per tutta la lista (VAR x VAR y POP): il p-code dopo il LINE
          int pr=prg[j-1].code;
          if (pr!=P_DEFAULT && pr!=P_VAR && pr!=P_VAR_STORE && pr!=P_BLOCK_VAR && pr!=P_BLOCK_VAR_STORE) { tipoDa=rigaPrecedente(j)+1; tipoA=j; }
          attributo(primaParola(x.op),false,tipoDa,tipoA);
          break;
        }
        case P_GUARD: {
          istringstream is(x.op); string k,n;
          is >> k;
          while (is >> n) if (MembroClasse* m=proprio(n)) { m->guardato=true; m->guardiaK=atoi(k.c_str()); }
          break;
        }
        case P_CLASS_INVARIANT: c.invarianti=true; c.invK.push_back(atoi(x.op.c_str())); break;
        case P_ENUM: {
          string e=primaParola(x.op);
          attributo(e,true);
          if (MembroClasse* m=proprio(e)) m->enumerazione=true;
          break;
        }
        case P_CLASS_WITH: {
          istringstream is(x.op); string a,b,r,n;
          is >> a >> b >> r >> n;
          ClasseLetta::Stato& sd=c.stati[atoi(a.c_str())];
          sd.genitore=atoi(b.c_str()); sd.riga=atoi(r.c_str()); sd.nome=n;
          if (!n.empty()) { attributo(n,true); if (MembroClasse* m=proprio(n)) m->statoK=atoi(a.c_str()); }
          break;
        }
        case P_CONST: if (MembroClasse* m=proprio(primaParola(x.op))) m->costante=true; break;
        case P_REDEF: {
          istringstream is(x.op); string n;
          while (is >> n) c.ristretti.push_back({n,rigaPrecedente(j)+1,j});
          break;
        }
        case P_OBSERVER: {
          istringstream is(x.op); Osservazione o;
          if (is >> o.proc >> o.var >> o.evento) c.osserva.push_back(o);
          break;
        }
        case P_PROMISED: {                               // change liskov-sui-membri: "a b[: motivo]"
          size_t p=x.op.find(':');
          istringstream is(x.op.substr(0,p)); string n;
          while (is >> n) c.promessi[n]=p==string::npos?"":x.op.substr(min(p+2,x.op.size()));
          break;
        }
        case P_DELEGATE: {
          istringstream is(x.op); string n;
          while (is >> n) c.delegati.push_back(n);
          break;
        }
        case P_LOCAL: {
          istringstream is(x.op); string n;
          while (is >> n) if (MembroClasse* m=proprio(n)) m->locale=true;
          break;
        }
        case P_CLASSUSE: {
          istringstream is(x.op); string n;
          while (is >> n) c.usati.push_back(n);
          break;
        }
        case P_GENERIC_FUNC: generica=j; break;
        case P_FUNC: case P_PROC: case P_EVENT: {
          int fine=fineDi[j];
          // change attributi-verify: i valori iniziali (LINE, espressione, STORE/STORE_INIT x, POP);
          // un'espressione che puo' eseguire codice (chiamate, membri, Eq...) lo dice
          if (x.op=="campi.init") {
            static const set<int> semplici={P_LINE,P_INT_CONST,P_FLOAT_CONST,P_STR_CONST,P_DATE_CONST,
              P_TIME_CONST,P_DATETIME_CONST,P_TRUE,P_FALSE,P_NIL,P_PLUS,P_MINUS,P_MULT,P_FDIV,P_IDIV,P_MOD,
              P_UMINUS,P_NOT,P_LT,P_LE,P_GT,P_GE,P_LOAD,P_LOAD_LOCAL,P_LOAD_MODULE,P_THIS,P_ARRAY,P_DICT,P_TUPLE,P_EMPTY_OF};
            static const set<int> letterali={P_INT_CONST,P_FLOAT_CONST,P_STR_CONST,P_TRUE,P_FALSE,P_NIL,P_EMPTY_OF};
            bool codice=false;
            vector<int> espr;                     // i pcode dell'espressione corrente (senza LINE)
            for (int e=j+1;e<fine;e++) {
              int d=prg[e].code;
              // -? come corpo della classe (change domande-classi): TODO POP, senza STORE
              if (d==P_POP && codice) { c.inizializzatoriCodice=true; c.inizialiCostanti=false; }
              if (d==P_ENDPARM || d==P_POP) { codice=false; espr.clear(); continue; }
              if (d==P_LINE) continue;
              if (d==P_STORE || d==P_STORE_INIT) {
                string an=primaParola(prg[e].op);
                if (MembroClasse* m=proprio(an)) {
                  m->iniziale=true; m->inizialeCodice=codice;
                  // change stati-verify: un letterale scalare da solo
                  if (espr.size()==1 && letterali.count(prg[espr[0]].code)) { m->letterale=espr[0]; c.iniziali.push_back({an,espr[0]}); }
                  else c.inizialiCostanti=false;
                } else c.inizialiCostanti=false;
                if (codice) c.inizializzatoriCodice=true;
                espr.clear();
                continue;
              }
              espr.push_back(e);
              if (!semplici.count(d)) codice=true;
            }
          }
          if (x.op=="Init") c.haInit=true;
          if (x.op.find('.')==string::npos) {
            MembroClasse m;
            m.nome=x.op; m.metodo=true; m.genere=x.code==P_FUNC?2:1; m.evento=x.code==P_EVENT; m.costante=true;
            int e=leggiParametri(m,j,fine);
            for (int q=e+1;q<=e+2 && q<=fine;q++) {
              if (prg[q].code==P_PURE) m.pura=true;
              if (prg[q].code==P_STATE_PRE) { m.protetto=true; m.statoK=atoi(secondaParola(prg[q].op).c_str()); }
            }
            if (m.genere==2) {
              int r=rigaPrecedente(j);
              int da=max(r,generica)+1;
              m.risDa=da; m.risA=j;
              m.tipoRis=chiaveTipo(da,j)+"|"+chiaveSemplice(da,j);
            }
            if (generica>=0) {
              m.generico=true;
              istringstream is(prg[generica].op); string w;
              while (is >> w) {
                size_t p=w.find_first_of(":=");
                bool val=p!=string::npos && w[p]=='=';
                m.valore.push_back(val);
                if (val || (p!=string::npos && atoi(w.c_str()+p+1)>0)) m.soloTipi=false;
              }
              int r=rigaPrecedente(generica);
              m.vincoli=chiaveTipo(r+1,generica)+"|"+prg[generica].op;
            }
            c.propri.push_back(m);
          }
          generica=-1;
          j=fine;
          break;
        }
        default: break;
      }
    }
    for (MembroClasse& m:c.propri) m.mod=M;
    classiLette[primaParola(prg[k].op)]=c;
  }
  // change enum-di-classe-verify: gli enum dei corpi delle classi (le classi non si annidano)
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code!=P_CLASS && prg[k].code!=P_GENERIC_CLASS) continue;
    string cls=primaParola(prg[k].op);
    for (int j=k+1;j<fineDi[k];j++) {
      if (prg[j].code!=P_ENUM) continue;
      istringstream is(prg[j].op); string e,v;
      is >> e;
      bool generica=prg[k].code==P_GENERIC_CLASS;
      enumClassi.push_back({j,fineDi[k],e,generica?"":"#e:"+cls+":"+e});
      if (generica) continue;
      set<string>& vs=enumModulo[cls+":"+e];
      while (is >> v) vs.insert(v);
    }
    k=fineDi[k];
  }
}

static bool tipoScritto(Modulo* mod,int da,int a,TipoS& t);
static string tipoStampato(const TipoS& t);
static bool ereditaDaLetta(const string& a,const string& b,int prof);
// change liskov-sui-membri: come classObj::percheVincolato; chi e' il nome qualificato della classe che vincola n in d
static string percheVincolato(const TabClasse& d,const string& n,const string& chi){
  auto it=d.perche.find(n);
  string m=it==d.perche.end() || it->second.motivo.empty()?"":it->second.motivo;
  if (it!=d.perche.end() && it->second.membro) return n+" is 'liskov' in "+chi+(m.empty()?"":": "+m);
  return "allowed only if "+chi+" is 'not liskov'"+(m.empty()?"":"; "+chi+" is 'liskov': "+m);
}
static TabClasse& tabellaClasse(const string& nome){
  TabClasse& t=tabClassi[nome];
  if (t.fatta || t.inCorso) return t;
  t.inCorso=true;
  const ClasseLetta& c=classiLette[nome];
  string qn=nomeModulo+"."+nome;
  auto errore=[&](const string& msg){ if (t.errore.empty()) { t.errore="class "+qn+": "+msg; t.prima=t.confronti.size(); } };
  auto pos=[&](const string& n)->int{
    for (int i=0;i<(int)t.layout.size();i++) if (t.layout[i].nome==n) return i;
    return -1;
  };
  // un nome gia' qualificato (una classe di un modulo letto, change moduli-verify) resta com'e'
  auto qual=[](const string& c){ return c.find('.')==string::npos?nomeModulo+"."+c:c; };
  if (!c.basiNote) t.incerto=true;
  set<string> propri;
  for (MembroClasse m:c.propri) {
    if (pos(m.nome)>=0) continue;                 // l'interprete l'avrebbe fermato prima (name already in context)
    m.origine=nome;
    propri.insert(m.nome);
    t.layout.push_back(m);
  }
  vector<TabClasse*> basi;
  vector<string> nomiBasi, basiLocali;
  set<string> trovati;                            // i redef che hanno trovato il loro attributo
  vector<unique_ptr<TabClasse>> esterne;   // le tabelle delle basi di altri moduli, qualificate
  for (const string& b0:c.eredita) {
    string b=b0;
    TabClasse* pd=nullptr;
    Modulo* q=nullptr; string loc;
    if (baseEsterna(b0,q,loc)) {
      // change moduli-verify: la tabella della base nel suo modulo, con le origini qualificate
      unique_ptr<TabClasse> e(new TabClasse);
      bool c2=false;
      Modulo* qui0=M;
      {
        InModulo g(q);
        if (!classiLette.count(loc)) c2=true;
        else {
          TabClasse& d=tabellaClasse(loc);
          if (d.inCorso) c2=true; else *e=d;
        }
      }
      if (c2) { t.incerto=true; continue; }
      auto qq=[&](const string& o){ return qualifica(q,qui0,o); };
      for (MembroClasse& m:e->layout) m.origine=qq(m.origine);
      map<string,string> bl;
      for (auto& [n,cl]:e->bloccati) bl[n]=qq(cl);
      e->bloccati=bl;
      for (auto& [n,cl]:e->vincolati) cl=qq(cl);
      for (auto& [n,v]:e->promesse) for (string& p:v) p=qq(p.substr(0,p.rfind('.')))+"."+n;
      b=q->nomeQ+"."+loc;
      t.altri=true;
      pd=e.get();
      esterne.push_back(move(e));
    }
    else if (!classiLette.count(b)) { t.incerto=true; continue; }
    TabClasse& d=pd?*pd:tabellaClasse(b);
    if (d.inCorso) { t.incerto=true; continue; }   // un ciclo: l'interprete non ci arriva
    if (d.incerto) t.incerto=true;
    if (d.altri) t.altri=true;
    basi.push_back(&d);
    basiLocali.push_back(pd?"":b);
    if (pd && (!d.delegati.empty() || !d.inoltri.empty())) t.incerto=true;     // change delega: non qualificati
    string dq=qual(b);
    nomiBasi.push_back(dq);
    for (const MembroClasse& v:d.layout) {
      int p=pos(v.nome);
      // change redef-e-liskov: il redef di un attributo della base, false se non c'e'
      auto stretto=[&](MembroClasse& nv)->bool{
        for (const Ristretto& x:c.ristretti) {
          if (x.nome!=v.nome) continue;
          trovati.insert(x.nome);
          if (v.metodo || v.tipoDa<0) { errore("redef "+x.nome+": it is not an attribute in base class "+dq); return true; }
          auto vi=d.vincolati.find(x.nome);
          if (vi!=d.vincolati.end()) { errore("redef "+x.nome+": "+percheVincolato(d,x.nome,qual(vi->second))); return true; }
          nv.tipoDa=x.da; nv.tipoA=x.a; nv.mod=M;
          t.confronti.push_back({'r',nv,v,dq,"","",""});
          return true;
        }
        return false;
      };
      if (p<0) { MembroClasse nv=v; if (!c.ristretti.empty()) stretto(nv); t.layout.push_back(nv); continue; }
      const MembroClasse& es=t.layout[p];
      const string& n=v.nome;
      if (v.metodo && es.metodo && (v.evento || es.evento) && !(v.origine==es.origine && v.mod==es.mod)) {       // change eventi
        if (!propri.count(n)) errore("event '"+n+"' inherited from "+qual(es.origine)+" and "+qual(v.origine));
        else if (v.evento) errore("event '"+n+"' of base class "+qual(v.origine)+" cannot be redefined");
        else errore("'"+n+"' is a method in base class "+dq+" and cannot be redefined as an event");
        continue;
      }
      if (propri.count(n)) {
        if (!v.metodo) { errore("attribute '"+n+"' already defined in base class "+dq); continue; }
        if (!es.metodo) { errore("'"+n+"' is a method in base class "+dq+" and cannot be redefined as an attribute"); continue; }
        if (es.protetto && !es.generico) { errore(n+" redefines a method inside a with: a redefinition can only widen the state"); continue; }
        if (v.pura && !es.pura) { errore(n+" redefines a pure method and must be pure"); continue; }
        if (v.generico!=es.generico) {
          if (v.generico) errore(n+" is generic in "+qual(v.origine)+" but not in "+qn);
          else errore(n+" is generic in "+qn+" but not in "+qual(v.origine));
          continue;
        }
        if (v.generico) {
          if (v.valore.size()!=es.valore.size()) {
            errore(n+" takes "+to_string(v.valore.size())+" type parameters in "+qual(v.origine)+
                   " but "+to_string(es.valore.size())+" in "+qn);
            continue;
          }
          bool fermo=false;
          for (size_t i=0;i<es.valore.size() && !fermo;i++)
            if (v.valore[i]!=es.valore[i]) {
              // i nomi dei parametri dall'operando di GENERIC_FUNC (dopo "|")
              auto nomePar=[&](const MembroClasse& m){
                string op=m.vincoli.substr(m.vincoli.find('|')+1);
                istringstream is(op); string w;
                for (size_t q=0;q<=i;q++) is >> w;
                return w.substr(0,w.find_first_of(":="));
              };
              if (v.valore[i]) errore(n+" has a value parameter "+nomePar(v)+" in "+qual(v.origine)+" but not in "+qn);
              else errore(n+" has a value parameter "+nomePar(es)+" in "+qn+" but not in "+qual(v.origine));
              fermo=true;
            }
          if (fermo) continue;
          // tipi valore e vincoli: uguali scritti uguali; senza vincoli ne' valori nella ridefinizione
          // sono piu' larghi; altrimenti non si sa (sottotipo fra vincoli: non modellato)
          if (v.vincoli!=es.vincoli && !es.soloTipi) t.incerto=true;
        }
        // change redef-e-liskov: un membro vincolato si ridefinisce con la stessa firma
        if (c.liskov>=0 && n!="Init" && d.vincolati.count(n)) t.confronti.push_back({'f',es,v,qual(v.origine),qual(d.vincolati[n]),"",""," ("+percheVincolato(d,n,qual(d.vincolati[n]))+")"});
        continue;
      }
      // gia' ereditato da un'altra base
      string da1=qual(es.origine), da2=qual(v.origine);
      if (v.metodo && es.metodo) {
        if (v.origine==es.origine) continue;
        errore("method '"+n+"' inherited from "+da1+" and "+da2+" must be redefined in the class");
        continue;
      }
      if (!v.metodo && !es.metodo) {
        if (v.origine==es.origine) {
          MembroClasse nv=es;
          if (stretto(nv)) continue;
          if (v.mod!=es.mod || v.tipoDa!=es.tipoDa) {
            string altra;
            for (size_t q=0;q+1<basi.size() && altra.empty();q++) for (const MembroClasse& y:basi[q]->layout) if (y.nome==n) altra=nomiBasi[q];
            t.confronti.push_back({'d',es,v,altra,dq,"",""});
          }
          continue;
        }
        errore("attribute '"+n+"' inherited from both "+da1+" and "+da2);
        continue;
      }
      errore("'"+n+"' inherited from "+da1+" and "+da2+" as both a method and an attribute");
    }
  }
  for (const Ristretto& x:c.ristretti)
    if (!trovati.count(x.nome) && !t.incerto) errore("redef "+x.nome+": no base class has this attribute");
  // nomi bloccati: i propri, poi quelli delle basi (vince il primo)
  for (const string& n:c.usati) t.bloccati.emplace(n,nome);
  for (TabClasse* d:basi) for (auto& [n,b]:d->bloccati) t.bloccati.emplace(n,b);
  for (const MembroClasse& m:t.layout) {
    auto it=t.bloccati.find(m.nome);
    if (it==t.bloccati.end()) continue;
    if (it->second!=nome) errore("name '"+m.nome+"' is blocked by class "+qual(it->second)+" (module name used in its methods)");
    else errore("name '"+m.nome+"' is a module name used in its methods and a member of base class "+qual(m.origine));
    break;
  }
  // metodi speciali (un membro ereditato da una base ignota non si vede: allora si tace)
  auto speciale=[&](const string& n,int genere,int nParm,const string& msg){
    int p=pos(n);
    if (p<0) return;
    const MembroClasse& m=t.layout[p];
    if (m.generico) { errore(n+" cannot be generic"); return; }
    if (m.genere!=genere || (nParm>=0 && m.nParm!=nParm)) errore(msg);
  };
  speciale("Init",1,-1,"Init must be a proc");
  speciale("Slice",2,1,"Slice must be a func with one parameter");
  speciale("Storeslice",1,2,"Storeslice must be a proc with two parameters");
  speciale("Eq",2,1,"Eq must be a func with one parameter");
  speciale("Clone",2,0,"Clone must be a func with no parameters");
  speciale("Print",2,0,"Print must be a func with no parameters");
  { int p=pos("Print");
    if (p>=0 && t.layout[p].genere==2 && !t.layout[p].generico && t.layout[p].nParm==0 && !t.layout[p].pura) errore("Print must be pure"); }
  speciale("Done",1,0,"Done must be a proc with no parameters");
  { int p=pos("Call"); speciale("Call",p>=0 && t.layout[p].genere==1?1:2,-1,"Call must be a func or a proc"); }
  speciale("Multislice",2,-1,"Multislice must be a func");
  speciale("Multistoreslice",1,-1,"Multistoreslice must be a proc with at least two parameters");
  { int p=pos("Multistoreslice");
    if (p>=0 && t.layout[p].genere==1 && !t.layout[p].generico && t.layout[p].nParm<2)
      errore("Multistoreslice must be a proc with at least two parameters"); }
  // accessori
  vector<string> ordine;
  map<string,pair<int,int>> acc;
  for (int p=0;p<(int)t.layout.size();p++) {
    const MembroClasse& m=t.layout[p];
    const string& n=m.nome;
    bool get=n.compare(0,4,"get_")==0, set=n.compare(0,4,"set_")==0;
    if ((!get && !set) || n.size()==4) continue;
    if (m.generico) { errore(n+" cannot be generic"); continue; }
    if (get && (m.genere!=2 || m.nParm!=0)) { errore(n+" must be a func with no parameters"); continue; }
    if (set && (m.genere!=1 || m.nParm!=1 || m.va || m.rif0)) { errore(n+" must be a proc with one parameter"); continue; }
    string x=n.substr(4);
    if (!acc.count(x)) { ordine.push_back(x); acc[x]={-1,-1}; }
    (get?acc[x].first:acc[x].second)=p;
  }
  for (const string& x:ordine) {
    if (pos(x)>=0) { errore(x+" is both a member and an accessor"); continue; }
    auto [g,s]=acc[x];
    if (g<0 || s<0) continue;
    // change moduli-verify: i tipi scritti in un altro modulo non si confrontano come testo
    if (t.layout[g].origine.find('.')!=string::npos || t.layout[s].origine.find('.')!=string::npos) {
      if (t.layout[g].origine!=t.layout[s].origine) t.incerto=true;
      continue;
    }
    const string& tg=t.layout[g].tipoRis;
    const string& ts=t.layout[s].tipoParm0;
    string kg=tg.substr(0,tg.find('|')), ks=ts.substr(0,ts.find('|'));
    string ng=nomeTipoSemplice(tg.substr(tg.find('|')+1)), ns=nomeTipoSemplice(ts.substr(ts.find('|')+1));
    if (ng=="any") kg="any";
    if (ns=="any") ks="any";
    if (kg==ks) continue;
    if (!ng.empty() && !ns.empty() && ng!=ns) errore("get_"+x+" and set_"+x+" have different types ("+ng+", "+ns+")");
    else if (ng.empty() || ns.empty()) t.incerto=true;    // un tipo non modellato
  }
  // un membro della classe (o del suo delegato) accanto a quello suo di dove (controllaMembro)
  auto confronta=[&](const MembroClasse& mio,const MembroClasse& m,const string& dove,const TabClasse& tv,const string& del){
    const map<string,string>& vinc=tv.vincolati;
    auto vi=vinc.find(m.nome);
    if (c.liskov<0 || vi==vinc.end()) return;
    string chi=qual(vi->second), solo=" ("+percheVincolato(tv,m.nome,chi)+")", d=del.empty()?"":" of the delegate "+del;
    if (mio.metodo!=m.metodo)
      t.confronti.push_back({'x',mio,m,"","",m.nome+d+" is "+(mio.metodo?"a method, not an attribute":"an attribute, not a method")+" as in "+dove+solo,""});
    else if (m.metodo && mio.generico!=m.generico)
      t.confronti.push_back({'x',mio,m,"","",m.nome+d+" is generic in "+(m.generico?dove+" but not in "+qn:qn+" but not in "+dove),""});
    else if (m.metodo) t.confronti.push_back({'f',mio,m,dove,chi,"",d,solo});
    else if (m.tipoDa>=0 && mio.tipoDa>=0) t.confronti.push_back({'a',mio,m,dove,chi,"",d,solo});
  };
  // ---- change delega (ereditaInoltri, inoltraMembro, controllaMezzi)
  auto mezzi=[&](const MembroClasse& m,const string& dove,const TabClasse& tv){
    const map<string,string>& vinc=tv.vincolati;
    auto vi=vinc.find(m.nome);
    if (c.liskov<0 || vi==vinc.end() || m.tipoDa<0) return;
    string solo=" ("+percheVincolato(tv,m.nome,qual(vi->second))+")";
    int g=pos("get_"+m.nome), s=pos("set_"+m.nome);
    if (g>=0 && t.layout[g].genere==2 && t.layout[g].nParm==0) t.confronti.push_back({'g',t.layout[g],m,dove,qual(vi->second),"","",solo});
    if (s>=0 && t.layout[s].genere==1 && t.layout[s].nParm==1) t.confronti.push_back({'s',t.layout[s],m,dove,qual(vi->second),"","",solo});
  };
  for (const string& d:c.delegati) {
    int p=pos(d);
    if (p<0) continue;
    const MembroClasse& m=t.layout[p];
    TipoS T;
    t.delegati.push_back(d);
    t.classeDel[d]="";
    if (!tipoScritto(M,m.tipoDa,m.tipoA,T)) t.incerto=true;
    else if ((T.t==T_CLS || T.t==T_CLSN) && T.with<0 && T.cls.find('$')==string::npos && T.cls[0]!='@') t.classeDel[d]=T.cls;
    else {
      string s=T.with>=0?"":tipoStampato(T);
      if (s.empty()) t.incerto=true;
      else errore("the type of the delegate "+d+" is "+s+", not a class");
    }
    if (c.conforme.empty() && c.iterabili.empty() && !t.incerto && c.basiNote) errore("the delegate "+d+" needs an interface: class "+nome+" <...>");
  }
  for (size_t bi=0;bi<basi.size();bi++) {
    TabClasse& d=*basi[bi];
    const string& dq=nomiBasi[bi];
    for (const string& x:d.delegati) if (find(t.delegati.begin(),t.delegati.end(),x)==t.delegati.end()) {
      t.delegati.push_back(x); t.classeDel[x]=d.classeDel[x];
    }
    for (const TabClasse::Inoltro& x:d.inoltri) {
      int p=pos(x.nome);
      if (p<0) {
        if (const TabClasse::Inoltro* y=t.inoltro(x.nome)) {
          if (y->delegato!=x.delegato) errore(x.nome+" is forwarded by two base classes, to "+y->delegato+" and "+x.delegato);
        } else t.inoltri.push_back(x);
        if (x.genere=='a') mezzi(x.membro,dq,d);
        continue;
      }
      const MembroClasse mio=t.layout[p];
      if (x.genere!='m') { errore("'"+x.nome+"' is forwarded by base class "+dq+" and cannot be redefined"); continue; }
      if (!mio.metodo) { errore("'"+x.nome+"' is a method in base class "+dq+" and cannot be redefined as an attribute"); continue; }
      if (mio.origine!=nome) {
        bool sotto=false;
        for (size_t q=0;q<basi.size();q++)
          if (q!=bi && !basiLocali[q].empty() && !basiLocali[bi].empty() && ereditaDaLetta(basiLocali[q],basiLocali[bi],0))
            for (const MembroClasse& y:basi[q]->layout) if (y.nome==x.nome && y.origine==mio.origine) sotto=true;
        if (!sotto) errore("method '"+x.nome+"' inherited from two base classes, one of which forwards it, must be redefined in the class");
        continue;
      }
      if (x.membro.pura && !mio.pura) { errore(x.nome+" redefines a pure method and must be pure"); continue; }
      confronta(mio,x.membro,dq,d,"");
    }
  }
  // il membro m di i, che la classe non ha: false se nessun delegato lo ha
  auto inoltra=[&](const string& i,TabClasse& ti,const MembroClasse& m)->bool{
    if (t.delegati.empty() || m.evento) return false;      // un evento lo dichiara chi lo emette (change eventi)
    const TabClasse::Inoltro* y=t.inoltro(m.nome);
    if (!y) {
      TabClasse::Inoltro x;
      x.nome=m.nome; x.da=i;
      x.genere=m.metodo?'m':m.statoK>0?'s':m.enumerazione?'v':'a';
      bool trovato=x.genere=='v';
      if (trovato) x.membro=m;
      else for (const string& d:t.delegati) {
        const string& dc=t.classeDel[d];
        if (dc.empty() || !classiLette.count(dc)) { t.incerto=true; continue; }
        if (dc==nome) continue;                            // se stessa: ha solo cio' che la classe ha gia'
        TabClasse& td=tabellaClasse(dc);
        if (td.incerto || td.altri || td.inCorso) { t.incerto=true; continue; }
        const MembroClasse* k=nullptr;
        for (const MembroClasse& z:td.layout) if (z.nome==m.nome && !z.locale && !z.evento) k=&z;
        if (!k) if (const TabClasse::Inoltro* z=td.inoltro(m.nome)) k=&z->membro;
        if (!k || (x.genere=='s' && (k->metodo || k->statoK<=0))) continue;
        if (trovato) { errore(m.nome+" of "+qual(i)+" is in the classes of two delegates, "+x.delegato+" and "+d); return true; }
        trovato=true; x.delegato=d; x.membro=*k;
      }
      if (!trovato) return false;
      t.inoltri.push_back(x);
      y=&t.inoltri.back();
    }
    if (y->genere=='v' || y->genere=='s') return true;
    confronta(y->membro,m,qual(i),ti,y->delegato);
    if (!m.metodo) mezzi(m,qual(i),ti);
    return true;
  };
  // conformita'. Prima Iterable[X] (change iterable): una tabella fatta a mano, con i tre metodi di predefiniti.cpl
  vector<pair<string,TabClasse*>> conformi;
  TabClasse iterabile;
  if (!c.iterabili.empty()) {
    TipoS X;
    bool f;
    int altre=0;
    for (const vector<string>* v:{&c.eredita,&c.conforme}) for (const string& b:*v) if (iterabileClasse(b,f)!=0) altre++;
    if (iterableDelProgramma() || c.iterabili.size()>1 || altre || !tipoScritto(M,c.iterabili[0].first,c.iterabili[0].second,X)) t.incerto=true;
    else {
      string chi="builtin.Iterable["+tipoStampato(X)+"]";
      for (int k=0;k<3;k++) {
        MembroClasse m;
        m.nome=k==0?"Next":k==1?"Eof":"Close"; m.metodo=true; m.genere=k==2?1:2; m.origine=chi; m.mod=M;
        if (k==0) { m.risDa=c.iterabili[0].first; m.risA=c.iterabili[0].second; }
        if (k==1) m.risDa=m.risA=TIPO_BOOL;
        iterabile.layout.push_back(m);
        iterabile.vincolati[m.nome]=chi;
      }
      conformi.push_back({chi,&iterabile});
    }
  }
  for (const string& i:c.conforme) {
    if (!classiLette.count(i)) { t.incerto=true; continue; }
    conformi.push_back({i,&tabellaClasse(i)});
  }
  for (auto& [i,tp]:conformi) {
    TabClasse& ti=*tp;
    if (ti.inCorso || ti.incerto) { t.incerto=true; if (ti.inCorso) continue; }
    vector<MembroClasse> chiesti=ti.layout;
    for (const TabClasse::Inoltro& x:ti.inoltri) chiesti.push_back(x.membro);
    for (const MembroClasse& m:chiesti)
      if (m.nome=="Init" || m.nome=="Done" || m.locale) continue;       // change interfaccia-esposta
      else if (pos(m.nome)<0) {
        if (m.nome=="Clone" || m.nome=="Print") continue;
        if (inoltra(i,ti,m)) continue;
        if (t.incerto) continue;                          // potrebbe venire da una base ignota
        if (t.errore.empty()) { t.errore="class "+qn+" does not implement "+qual(i)+"."+m.nome; t.prima=t.confronti.size(); }
        break;
      }
      else if (t.layout[pos(m.nome)].locale)
        t.confronti.push_back({'x',t.layout[pos(m.nome)],m,"","",m.nome+" is local, but "+qual(i)+" exposes it",""});
      else if (t.layout[pos(m.nome)].evento!=m.evento)     // change eventi
        t.confronti.push_back({'x',t.layout[pos(m.nome)],m,"","",m.nome+(m.evento?" must be an event, as in ":" is an event, but not in ")+qual(i),""});
      // change redef-e-liskov: la firma dei metodi, il tipo degli attributi
      else confronta(t.layout[pos(m.nome)],m,qual(i),ti,"");
  }
  // change redef-e-liskov: chi vincola ogni membro (calcolaVincolati)
  auto vincola=[&](const string& n){
    auto pr=c.promessi.find(n);
    if (c.liskov==1 || pr!=c.promessi.end()) {
      t.vincolati[n]=nome;
      t.perche[n]={pr!=c.promessi.end(),pr!=c.promessi.end()?pr->second:c.motivo};
      return;
    }
    auto eredita=[&](TabClasse& d){
      auto it=d.vincolati.find(n);
      if (it!=d.vincolati.end() && t.vincolati.emplace(n,it->second).second) t.perche[n]=d.perche[n];
    };
    for (TabClasse* d:basi) eredita(*d);
    for (auto& [i,tp]:conformi) eredita(*tp);
  };
  for (const MembroClasse& m:t.layout) vincola(m.nome);
  for (const TabClasse::Inoltro& x:t.inoltri) vincola(x.nome);     // change delega
  // change contratti-ereditati: come calcolaPromesse. Un metodo inoltrato (origine "") non ne ha uno suo
  vector<MembroClasse> conContratto=t.layout;
  for (const TabClasse::Inoltro& x:t.inoltri) if (x.genere=='m') { conContratto.push_back(x.membro); conContratto.back().origine=""; }
  for (const MembroClasse& m:conContratto) {
    if (!m.metodo || m.generico || m.nome=="Init" || m.nome=="Done" || m.nome.find('.')!=string::npos) continue;
    vector<string> tutte;
    auto prendi=[&](TabClasse& d,bool interfaccia){
      auto it=d.promesse.find(m.nome);
      if (it!=d.promesse.end()) for (const string& p:it->second) if (find(tutte.begin(),tutte.end(),p)==tutte.end()) {
        tutte.push_back(p);
        // change interfaccia-esposta (promessaEsposta)
        TabClasse::Escluso x;
        auto e=d.escluse.find(p);
        if (e!=d.escluse.end()) x=e->second;
        if (interfaccia) if (const Unita* g=Esec::metodoUnita(p)) {
          TabClasse::Escluso y=nominaLocali(*g,d);
          x.tutto|=y.tutto; x.post.insert(y.post.begin(),y.post.end());
        }
        if (x.tutto || !x.post.empty()) t.escluse[p]=x;
      }
    };
    for (TabClasse* d:basi) prendi(*d,false);
    for (const string& i:c.conforme) if (classiLette.count(i)) prendi(tabellaClasse(i),true);
    string mio=m.origine.empty()?"":m.origine+"."+m.nome;
    if (c.liskov>=0) for (const string& p:tutte) if (p!=mio) t.ereditate[m.nome].push_back(p);
    if ((c.liskov==1 || c.promessi.count(m.nome)) && !mio.empty() && find(tutte.begin(),tutte.end(),mio)==tutte.end()) tutte.push_back(mio);
    if (!tutte.empty()) t.promesse[m.nome]=tutte;
  }
  // change eventi (controllaOsservatori)
  {
    auto aggiungi=[&](const Osservazione& o){
      for (const Osservazione& x:t.osserva) if (x.proc==o.proc && x.var==o.var && x.evento==o.evento) return;
      t.osserva.push_back(o);
    };
    for (TabClasse* d:basi) for (const Osservazione& o:d->osserva) aggiungi(o);
    for (const Osservazione& o:c.osserva) aggiungi(o);
    for (const Osservazione& o:t.osserva) {
      int p=pos(o.proc), v=pos(o.var);
      if (p<0) continue;
      if (v<0 && t.incerto) continue;
      if (v<0 || t.layout[v].metodo || t.layout[v].enumerazione || t.layout[v].statoK>0)
        t.confronti.push_back({'x',t.layout[p],t.layout[p],"","",o.proc+" cannot observe "+o.var+"."+o.evento+": "+o.var+" is not an attribute of the class",""});
      else t.confronti.push_back({'o',t.layout[p],t.layout[v],o.evento,o.var,"",""});
    }
  }
  // la riga dell'errore dell'interprete: il primo LINE prima di ENDCLASS
  int r=rigaPrecedente(c.fine);
  t.riga=r>=0?(int)prg[r].n:0;
  t.inCorso=false;
  t.fatta=true;
  return t;
}

// ---- change redef-e-liskov: i confronti fra tipi delle dichiarazioni (checkFirma, restringi, checkImplementClasses)

// il tipo scritto in [da, a) del modulo mod, visto dal modulo corrente; false se non e' modellato
static bool conosciuto(const TipoS& t,bool fuori){
  if (t.t==T_UNK || (fuori && t.with>=0) || ((t.t==T_OTHER || t.t==T_OTHERN) && t.cls.empty())) return false;
  for (const TipoS& x:t.args) if (!conosciuto(x,fuori)) return false;
  return true;
}
static bool tipoScritto(Modulo* mod,int da,int a,TipoS& t){
  if (da==TIPO_BOOL) { t=TipoS(); t.t=T_BOOL; return true; }
  Modulo* qui0=M;
  vector<TipoD> pila;
  {
    InModulo g(mod?mod:M);
    if (!valutaTipi(da,a,pila) || pila.size()!=1 || pila[0].par>=0 || !pila[0].modello.empty() || pila[0].istArgs) return false;
    t=completoD(pila[0]);
  }
  if (!conosciuto(t,mod && mod!=qui0)) return false;
  if (mod && mod!=qui0) qualificaS(t,mod,qui0);
  return conosciuto(t,false);
}
static string tipoStampato(const TipoS& t){
  if ((t.t==T_CLS || t.t==T_CLSN) && t.cls.find('.')!=string::npos) return t.cls+(t.t==T_CLSN?"!":"");
  if (t.cls.compare(0,3,"#e:")==0) return nomeCortoEnum(t.cls)+(t.t==T_OTHERN?"!":"");
  return Esec::stampaTipoS(t,true);
}
// 1 il primo e' un sottotipo del secondo (con uguali anche il contrario), 0 no, -1 non si sa; in sa e sb come li stampa
// l'interprete (vuoti se non si sa)
static int confrontaTipi(Modulo* ma,int da,int a,Modulo* mb,int db,int b,bool uguali,string& sa,string& sb){
  bool with=false;
  for (int k=da;k<a;k++) if (ma==M && prg[k].code==P_WITH_TYPE) with=true;
  if (ma==mb && !with && da>=0 && db>=0) {
    InModulo g(ma);
    if (chiaveTipo(da,a)==chiaveTipo(db,b)) return 1;
  }
  TipoS A, B;
  if (!tipoScritto(ma,da,a,A) || !tipoScritto(mb,db,b,B)) return -1;
  sa=tipoStampato(A); sb=tipoStampato(B);
  int r=sottotipo3(A,B);
  if (r==0 || !uguali) return r;
  int q=sottotipo3(B,A);
  return q==0?0:min(r,q);
}
static int accettaNil(const TipoS& t){
  if (eUnione(t)) { if (t.t==T_OTHERN) return 0; for (const TipoS& a:t.args) if (accettaNil(a)==1) return 1; return 0; }
  return t.t==T_UNK?-1:t.t==conNil(t.t)?1:0;
}
// change eventi: p osserva var.evento, con var del tipo T (controllaOsservatore, controllaFirmaOsservatore)
static int controllaFirmaOsservatore(const MembroClasse& p,const MembroClasse& ev,string& msg){
  int esito=1;
  if (p.va) { msg="an observer cannot have variadic parameters"; return 0; }
  for (size_t j=0;j<p.parametri.size();j++) {
    const MembroClasse::Parametro& a=p.parametri[j];
    string q="parameter "+a.nome, sa, sb;
    if (j>=ev.parametri.size()) {
      if (a.modo!='@' && !a.def) { msg="the added "+q+" needs a default value"; return 0; }
      continue;
    }
    const MembroClasse::Parametro& b=ev.parametri[j];
    if (a.modo!=b.modo) { msg=q+" is "+(a.modo=='@'?"by reference, not by value":"by value, not by reference"); return 0; }
    int r=confrontaTipi(ev.mod,b.da,b.a,p.mod,a.da,a.a,a.modo=='@',sb,sa);
    if (r==0 && !sa.empty() && !sb.empty()) { msg=q+" is "+sa+", the event gives "+sb; return 0; }
    if (r!=1) esito=-1;
  }
  return esito;
}
static int controllaOsservatore(const MembroClasse& p,const string& var,const TipoS& T,const string& evento,string& msg){
  if (!((T.t==T_CLS || T.t==T_CLSN) && T.with<0 && T.cls.find('$')==string::npos && T.cls[0]!='@')) {
    string s=T.with>=0?"":T.t==T_ANY?"any":tipoStampato(T);
    if (s.empty()) return -1;
    msg="the type of "+var+" is "+s+", not a class";
    return 0;
  }
  string loc;
  Modulo* q=moduloDiNome(T.cls,loc);
  if (!q) loc=T.cls;
  MembroClasse ev;
  {
    InModulo g(q?q:M);
    if (!classiLette.count(loc)) return -1;
    TabClasse& t=tabellaClasse(loc);
    const MembroClasse* e=membroDi(t,evento);
    if ((!e || !e->evento) && t.incerto) return -1;
    if (!e || !e->evento) { msg=nomeModulo+"."+loc+" has no event "+evento; return 0; }
    ev=*e;
  }
  return controllaFirmaOsservatore(p,ev,msg);
}
// l'esito dei confronti della classe: 1 bene, 0 l'errore in msg, -1 non si sa
static int controllaTipiClasse(const string& nome,const TabClasse& t,string& msg){
  int esito=1;
  string qn="class "+nomeModulo+"."+nome+": ";
  size_t quanti=t.errore.empty()?t.confronti.size():t.prima;
  for (size_t k=0;k<quanti;k++) {
    const TabClasse::Confronto& c=t.confronti[k];
    const MembroClasse &m=c.mio, &s=c.suo;
    const string& n=s.nome;
    const string& solo=c.solo;
    string sa, sb;
    if (c.genere=='x') { msg=qn+c.errore; return 0; }
    if (c.genere=='o') {                                   // change eventi: mio la proc, suo la variabile
      TipoS T; string e;
      int r=tipoScritto(s.mod,s.tipoDa,s.tipoA,T)?controllaOsservatore(m,c.chi,T,c.dove,e):-1;
      if (r==0) { msg=qn+m.nome+" cannot observe "+c.chi+"."+c.dove+": "+e; return 0; }
      if (r!=1) esito=-1;
      continue;
    }
    if (c.genere=='g' || c.genere=='s') {                  // change delega (controllaMezzi)
      bool g=c.genere=='g';
      int r=g?confrontaTipi(m.mod,m.risDa,m.risA,s.mod,s.tipoDa,s.tipoA,false,sa,sb):
              confrontaTipi(s.mod,s.tipoDa,s.tipoA,m.mod,m.parametri[0].da,m.parametri[0].a,false,sb,sa);
      if (r==0 && !sa.empty() && !sb.empty()) { msg=qn+m.nome+" is "+sa+", not "+sb+" as attribute "+n+" of "+c.dove+solo; return 0; }
      if (r!=1) esito=-1;
      continue;
    }
    if (c.genere!='f') {
      int r=confrontaTipi(m.mod,m.tipoDa,m.tipoA,s.mod,s.tipoDa,s.tipoA,c.genere!='r',sa,sb);
      if (r==0 && (c.genere=='d' || (!sa.empty() && !sb.empty()))) {
        msg=qn+(c.genere=='r'?"redef "+n+": "+sa+" is not a subtype of "+sb+", its type in "+c.dove:
                c.genere=='d'?"attribute '"+n+"' has different types in "+c.dove+" and "+c.chi+": narrow it with redef":
                "attribute "+n+c.delegato+" is "+sa+", not "+sb+" as in "+c.dove+solo);
        return 0;
      }
      if (r!=1) esito=-1;
      continue;
    }
    auto errore=[&](const string& e){ msg=qn+n+c.delegato+" does not keep the signature of "+c.dove+"."+n+": "+e+solo; return 0; };
    if (m.genere!=s.genere) return errore(m.genere==2?"it is a func, not a proc":"it is a proc, not a func");
    auto modo=[](char q){ return string(q=='@'?"by reference":q=='.'?"variadic":q=='*'?"named variadic":"by value"); };
    for (size_t i=0;i<s.parametri.size();i++) {
      const MembroClasse::Parametro& ps=s.parametri[i];
      string p="parameter "+ps.nome;
      if (i>=m.parametri.size()) return errore(p+" is missing");
      const MembroClasse::Parametro& pm=m.parametri[i];
      if (pm.nome!=ps.nome) return errore("parameter "+to_string(i+1)+" is named "+pm.nome+", not "+ps.nome);
      if (pm.modo!=ps.modo) return errore(p+" is "+modo(pm.modo)+", not "+modo(ps.modo));
      if (!m.generico) {
        int r=confrontaTipi(m.mod,pm.da,pm.a,s.mod,ps.da,ps.a,true,sa,sb);
        if (r==0 && !sa.empty() && !sb.empty()) return errore(p+" is "+sa+", not "+sb);
        if (r!=1) esito=-1;
      }
      if (ps.def && !pm.def) return errore(p+" needs a default value");
    }
    for (size_t i=s.parametri.size();i<m.parametri.size();i++) {
      const MembroClasse::Parametro& pm=m.parametri[i];
      if (pm.def || pm.modo!=0) continue;
      TipoS w;
      int nil=pm.bang?0:m.generico?1:tipoScritto(m.mod,pm.da,pm.a,w)?accettaNil(w):-1;
      if (nil==0) return errore("the added parameter "+pm.nome+" needs a default value");
      if (nil<0) esito=-1;
    }
    if (m.genere==2 && !m.generico) {
      int r=confrontaTipi(m.mod,m.risDa,m.risA,s.mod,s.risDa,s.risA,false,sa,sb);
      if (r==0 && !sa.empty() && !sb.empty()) return errore("the result is "+sa+", not a subtype of "+sb);
      if (r!=1) esito=-1;
    }
  }
  return esito;
}

static int iterabileClasse(const string& cls0,bool& fine,int prof){
  string cls=classeBase(cls0), loc;
  if (prof==0) fine=false;
  if (prof>50 || cls.empty() || cls[0]=='#') return -1;
  if (cls[0]=='&' || cls[0]=='@') return 0;                 // una func
  Modulo* q=moduloDiNome(cls,loc);
  if (!q) baseEsterna(cls,q,loc);
  if (q) { InModulo g(q); return iterabileClasse(loc,fine,prof+1); }
  auto it=classiLette.find(cls);
  if (it==classiLette.end()) return -1;
  int r=0;
  if (!it->second.iterabili.empty()) r=iterableDelProgramma()?-1:1;
  if (!it->second.basiNote) r=-1;
  if (r!=1) for (const vector<string>* v:{&it->second.eredita,&it->second.conforme}) for (const string& b:*v) {
    int x=iterabileClasse(b,fine,prof+1);
    if (x==1) { r=1; break; }
    if (x<0) r=-1;
  }
  if (r==1 && prof<=1) {
    fine=false;
    TabClasse& t=tabellaClasse(cls);
    TipoS b;
    const MembroClasse* m=membroDi(t,"Eof");
    if (m && m->metodo && m->genere==2 && tipoScritto(m->mod?m->mod:M,m->risDa,m->risA,b)) fine=b.t==T_BOOLN;
  }
  return r;
}

static string nomeModuloDi(const string& fn){
  size_t s=fn.find_last_of("/\\");
  string base=s==string::npos?fn:fn.substr(s+1);
  size_t d=base.rfind('.');
  return d==string::npos?base:base.substr(0,d);
}

// ---------------------------------------------------------------------------------------------
// i riassunti delle func: prima della verifica, per ogni func del modulo (non metodo) si esegue
// il corpo e si chiede al solver se un cammino arriva alla fine con result nil. Se no, le chiamate
// risolte sanno che il risultato non e' nil (una func che non assegna result restituisce nil).
// L'esecuzione simbolica contiene ogni esecuzione con --typecheck, quindi "unsat" vale davvero.
// Gli obblighi di queste esecuzioni non si registrano: la verifica vera viene dopo

static void preparaUnita(Esec& e,const Unita& u){
  e.riga=0;
  for (int k=u.inizio;k>=0;k--) if (prg[k].code==P_LINE) { e.riga=(int)prg[k].n; break; }
  for (const Parm& p:u.parms) {
    Var x; x.t=p.t; x.tv=p.t; x.rif=p.rif; x.cls=p.cls; x.ts=p.ts;
    if (p.istArgs) { x.modello=true; x.istTempl=p.istTempl; x.istArgs=p.istArgs; x.istNonNil=p.istNonNil; }
    x.v=x.modello?e.valoreDichiarato(x,false):nuovoDi(e.C(),p.variadico?nonNil(p.t):p.t,false);
    // T! con T parametro di tipo: il tipo e' sconosciuto, ma l'argomento non e' nil (-c)
    if (p.oggetti && !p.variadico && !x.modello) e.C().assioma(eOr(tagE(x.v,0),tagE(x.v,3)));
    if (p.parNonNil && !x.modello) e.C().assioma(eNot(tagE(x.v,0)));
    if (p.ts && !p.variadico) e.limitaUnione(x.v,*p.ts);
    e.segnaClasse(x);
    e.st.vars[p.nome]=x;
    e.ingressi.push_back({p.nome,x.v});
    // change with-verify: un parametro di un tipo with: con -c base e predicato sono stati controllati
    // al legame, nello stato di ingresso
    if (x.ts && x.ts->with>=0 && !p.variadico) { bool ap=false; e.assumi(e.entra(*x.ts,x.v,ap)); }
  }
  if (u.func) { Var r; r.t=u.ris; r.tv=conNil(u.ris); r.cls=u.risCls; r.ts=u.risTs; r.v=vNil(); e.st.vars["result"]=r; }
  // change attributi-verify: in un metodo di una classe del modulo this e' sempre lo stesso oggetto
  // (un'istanza della classe o di una derivata), cosi' i suoi attributi si ritrovano
  if (u.metodo && !u.classe.empty()) { e.haThis=true; e.thisLegato=vOpaco(); e.thisLegato.radice=voceThis; e.thisLegato.di=u.classe; e.segnaClasseDi(e.thisLegato,e.idTermine(e.thisLegato)); }
  // change stati-verify: un parametro dichiarato C.Nome (con -c controllato alla chiamata) e' nil o
  // un'istanza nello stato
  for (const Parm& p:u.parms) {
    if (p.cls.find('$')==string::npos || p.ts || p.variadico) continue;
    e.ipotesiStato(p.cls,e.st.vars[p.nome].v);
  }
  // change invarianti-classe-verify: all'ingresso di un metodo (non Init, non le funzioni nascoste)
  // l'invariante vale su this: un'ipotesi segnalata (un metodo chiamato da dentro trova l'istanza a meta')
  if (e.haThis) {
    string m=u.nome.substr(u.classe.size()+1);
    if (m!="Init" && m.find('.')==string::npos) e.ipotesiInvariante(u.classe,e.thisLegato);
  }
}

// change nomi-membri-verify
static bool ereditaDaLetta(const string& a,const string& b,int prof=0){   // a deriva (INHERIT) da b
  if (a==b) return true;
  auto it=classiLette.find(a);
  if (it==classiLette.end() || prof>100) return false;
  for (const string& x:it->second.eredita) if (ereditaDaLetta(x,b,prof+1)) return true;
  return false;
}
static const MembroClasse* membroDi(const TabClasse& t,const string& n);
static map<string,bool> memoGerInv;     // per modulo (struct Modulo)
static bool gerarchiaInvarianti(const string& cls){
  map<string,bool>& fatti=memoGerInv;
  auto f=fatti.find(cls);
  if (f!=fatti.end()) return f->second;
  fatti[cls]=true;                       // un ciclo (l'interprete non ci arriva): prudente
  auto it=classiLette.find(cls);
  bool r=it==classiLette.end() || !it->second.basiNote || it->second.invarianti;
  if (!r) for (const vector<string>* v:{&it->second.eredita,&it->second.conforme})
    for (const string& b:*v) if (gerarchiaInvarianti(b)) r=true;
  fatti[cls]=r;
  return r;
}
// change invarianti-classe-verify: gli invarianti della gerarchia di cls nell'ordine dell'interprete
// (calcolaInvarianti: quelli di ogni base, INHERIT, senza ripetizioni, poi i propri), come (classe, k).
// false se la gerarchia non e' nota (una base che non e' una classe del modulo, basi incerte)
static bool invariantiGerarchia(const string& cls,vector<pair<string,int>>& out,int prof){
  auto it=classiLette.find(cls);
  if (it==classiLette.end() || !it->second.basiNote || prof>100) return false;
  for (const string& b:it->second.eredita) {
    vector<pair<string,int>> v;
    if (!invariantiGerarchia(b,v,prof+1)) return false;
    for (auto& x:v) if (find(out.begin(),out.end(),x)==out.end()) out.push_back(x);
  }
  for (int k:it->second.invK) out.push_back({cls,k});
  return true;
}
static bool membroLocale(const string& cls,const string& n){
  const MembroClasse* m=membroDi(tabellaClasse(cls),n);
  return m && m->locale;
}
static vector<string> chiaviAttributi;            // K -> "<classe>.<nome>"
static map<string,pair<bool,InfoAttr>> memoInfoAttr;   // per modulo (struct Modulo)
// change interfaccia-esposta: l'attributo x di una classe che implementa I e quello di I sono, sullo stesso oggetto, la
// stessa casella: un rappresentante solo per tutte le classi legate cosi' ("" segna la tabella gia' fatta). Un membro
// local resta distinto; se i tipi non sono scritti uguali (solo con un'interfaccia not liskov) l'attributo non e'
// modellato ("!<rappresentante>")
static map<string,string> attributiUniti;
static bool stessoTesto(const MembroClasse& a,const MembroClasse& b){
  string x, y;
  for (int j=a.tipoDa;j<a.tipoA;j++) if (prg[j].code!=P_LINE) x+=to_string(prg[j].code)+" "+prg[j].op+" "+to_string(prg[j].n)+";";
  for (int j=b.tipoDa;j<b.tipoA;j++) if (prg[j].code!=P_LINE) y+=to_string(prg[j].code)+" "+prg[j].op+" "+to_string(prg[j].n)+";";
  return x==y;
}
static string attributoUnito(string ch){
  if (!attributiUniti.count("")) {
    attributiUniti[""]="";
    auto radice=[](string x){ for (auto i=attributiUniti.find(x);i!=attributiUniti.end();i=attributiUniti.find(x)) x=i->second; return x; };
    vector<string> diversi;
    for (auto& [cls,c]:classiLette) for (const string& i:c.conforme) {
      if (!classiLette.count(i)) continue;
      TabClasse &t=tabellaClasse(cls), &ti=tabellaClasse(i);
      for (const MembroClasse& m:ti.layout) {
        const MembroClasse* mio=membroDi(t,m.nome);
        if (!mio || mio->metodo || m.metodo || mio->locale || m.locale || mio->tipoDa<0 || m.tipoDa<0 || mio->mod!=m.mod) continue;
        string a=radice(mio->origine+"."+m.nome), b=radice(m.origine+"."+m.nome);
        if (a!=b) attributiUniti[a]=b;
        if (!stessoTesto(*mio,m) && !(c.liskov>=0 && ti.vincolati.count(m.nome))) diversi.push_back(b);
      }
    }
    for (const string& x:diversi) attributiUniti["!"+radice(x)]="";
  }
  for (auto i=attributiUniti.find(ch);i!=attributiUniti.end();i=attributiUniti.find(ch)) ch=i->second;
  return ch;
}
static bool infoAttributo(const string& cls,const string& n,InfoAttr& a){
  map<string,pair<bool,InfoAttr>>& fatti=memoInfoAttr;
  string q=cls+"."+n;
  auto f=fatti.find(q);
  if (f!=fatti.end()) { a=f->second.second; return f->second.first; }
  bool ok=false;
  if (classiLette.count(cls)) {
    TabClasse& t=tabellaClasse(cls);
    const MembroClasse* m=t.incerto || t.altri?nullptr:membroDi(t,n);
    if (m && !m->metodo && m->tipoDa>=0) {
      vector<TipoD> pila;
      if (valutaTipi(m->tipoDa,m->tipoA,pila) && pila.size()==1 && pila[0].par<0 && pila[0].modello.empty() &&
          !pila[0].istArgs && pila[0].t!=T_UNK && !(pila[0].s && pila[0].s->with>=0)) {   // with: fuori (with-verify)
        string ch=attributoUnito(m->origine+"."+n);
        if (attributiUniti.count("!"+ch)) { fatti[q]={false,a}; return false; }
        int K=-1;
        for (int j=0;j<(int)chiaviAttributi.size();j++) if (chiaviAttributi[j]==ch) K=j;
        if (K<0) { K=(int)chiaviAttributi.size(); chiaviAttributi.push_back(ch); }
        a.K=K; a.nome=n; a.d=pila[0]; a.iniziale=m->iniziale; a.guardato=m->guardato;
        a.guardiaK=m->guardiaK; a.origine=m->origine;
        a.libero=!m->locale && !m->costante && !m->guardato;
        ok=true;
      }
    }
  }
  fatti[q]={ok,a};
  return ok;
}
// change uso-prima-assegnazione (vedi le dichiarazioni prima di Esec)
static bool arrivaSalto(int k,int& salto){
  const Ins& x=prg[k];
  if (x.code==P_TRY) { salto=max(salto,fineDi[k]+1); return true; }
  if (!eSalto(x.code)) return false;
  auto t=posLabel.find((int)x.n);
  salto=t==posLabel.end()?(int)prg.size():max(salto,t->second);
  return true;
}
static bool attributiSenza(const string& cls,vector<MembroClasse>& out){
  if (!classiLette.count(cls)) return false;
  const TabClasse& t=tabellaClasse(cls);
  if (t.incerto || t.inCorso) return false;
  for (const MembroClasse& m:t.layout) {
    if (m.metodo || m.enumerazione || m.tipoDa<0 || m.iniziale || m.guardato || !m.mod || m.nome.find('.')!=string::npos) continue;
    InModulo g(m.mod);
    vector<TipoD> pila;
    if (valutaTipi(m.tipoDa,m.tipoA,pila) && pila.size()==1 && Esec::nilEscluso(pila[0].t)) out.push_back(m);
  }
  return true;
}
// la classe che dichiara l'Init di cls (q.C se di un altro modulo), "" se non ce n'e'
static string classeDiInit(const string& cls){
  if (!classiLette.count(cls)) return "";
  const MembroClasse* m=membroDi(tabellaClasse(cls),"Init");
  return m && m->metodo?m->origine:"";
}
// Init di cls assegna n su ogni cammino: x := v o this.x := v fuori dai rami, o inherited(...) a un Init che lo fa
static bool certoAssegnato(const string& cls,const string& n,int prof,int prima){
  if (prof>20) return false;
  string in=classeDiInit(cls);
  if (in.empty()) return false;
  if (in!=cls) {
    string loc; Modulo* q=moduloDiNome(in,loc);
    InModulo g(q?q:M);
    return certoAssegnato(q?loc:in,n,prof+1);
  }
  auto i=unitaPerNome.find(cls+".Init");
  if (i==unitaPerNome.end() || !unita[i->second].ok) return false;
  const Unita& u=unita[i->second];
  bool nascosto=u.nomiDichiarati.count(n);                 // un parametro o una variabile con lo stesso nome
  int salto=u.testaFine;
  for (int k=u.testaFine;k<(prima<0?u.fine:min(prima,u.fine));k++) {
    const Ins& x=prg[k];
    if (arrivaSalto(k,salto) || k<salto) continue;
    if (x.code==P_STORE && primaParola(x.op)==n && !nascosto) return true;
    if (x.code==P_STOREX && primaParola(x.op)==n) {
      int e=inizioEspressione(k,1,u.testaFine);
      if (e>u.testaFine && prg[e-1].code==P_THIS) return true;
    }
    if (x.code==P_LOAD_INHERITED && prima<0) {
      istringstream is(x.op); string c,m; int b=-1;
      is >> c >> m >> b;
      if (is.fail()) b=-1;
      if (prg[k+1].code==P_LOADX) m=prg[k+1].op;
      if (m!="Init") continue;
      const vector<string>& basi=classiLette[cls].eredita;
      for (int j=0;j<(int)basi.size();j++) {
        if (b>=0 && b!=j) continue;
        Modulo* q=nullptr; string loc;
        bool altra=baseEsterna(basi[j],q,loc);
        InModulo g(altra?q:M);
        if (certoAssegnato(altra?loc:basi[j],n,prof+1)) return true;
      }
    }
  }
  return false;
}
static const MembroClasse* membroDi(const TabClasse& t,const string& n){
  for (const MembroClasse& m:t.layout) if (m.nome==n) return &m;
  return nullptr;
}

// change attributi-negli-effetti: n e' un attributo non costante della classe del metodo u: 1 si', 0 no, -1 non si sa
// (una base che non si conosce). Di una classe generica si guardano le dichiarazioni nel suo corpo
static bool basiLette(const string& cls,int prof=0){
  auto it=classiLette.find(cls);
  if (it==classiLette.end() || !it->second.basiNote || prof>100) return false;
  for (const string& b:it->second.eredita)
    if (classiLette.count(b)?!basiLette(b,prof+1):!tabellaClasse(cls).altri) return false;
  return true;
}
static int mioAttributo(const Unita& u,const string& n){
  if (!u.metodo || u.classeQui<0) return 0;
  if (!u.classe.empty()) {
    const TabClasse& t=tabellaClasse(u.classe);
    if (const MembroClasse* m=membroDi(t,n)) return !m->metodo && !m->costante;
    return t.incerto && !basiLette(u.classe)?-1:0;
  }
  int r=0;
  bool basi=false;
  for (int k=u.classeQui+1;k<fineDi[u.classeQui];k++) {
    int c=prg[k].code;
    if (c==P_FUNC || c==P_PROC || c==P_EVENT) { if (prg[k].op==n) return 0; k=fineDi[k]; continue; }
    if (c==P_VAR && prg[k].op==n) r=1;
    if (c==P_CONST && prg[k].op==n) return 0;
    if (c==P_INHERIT) basi=true;
  }
  return r || !basi?r:-1;
}

// ---- change delega
static bool casellaVera(const string& cls,const string& n){
  if (!classiLette.count(cls)) return false;
  const TabClasse& t=tabellaClasse(cls);
  const MembroClasse* m=t.incerto?nullptr:membroDi(t,n);
  return m && !m->metodo;
}
static bool inoltrato(const string& cls,const string& n){
  return classiLette.count(cls) && tabellaClasse(cls).inoltro(n);
}
static bool attributoInoltrato(const string& cls,const string& n,InfoAttr& a,string& delegato,string& clsDel){
  if (cls.find('$')!=string::npos || !classiLette.count(cls)) return false;
  const TabClasse& t=tabellaClasse(cls);
  if (t.incerto || t.altri || t.inCorso) return false;
  const TabClasse::Inoltro* x=t.inoltro(n);
  if (!x || x->genere!='a' || !infoAttributo(x->da,n,a)) return false;
  delegato.clear();
  if (!membroDi(t,"get_"+n)) { delegato=x->delegato; auto c=t.classeDel.find(delegato); clsDel=c==t.classeDel.end()?"":c->second; }
  return true;
}

static bool nelCorpoDi(const string& cls,int k){
  auto c=classiLette.find(cls);
  return c!=classiLette.end() && c->second.inizio<k && k<c->second.fine;
}
static string enumDiClasse(const string& cls0,const string& n){
  string cls=classeBase(cls0), loc;
  if (cls.empty() || cls[0]=='#' || cls[0]=='@' || cls[0]=='&') return "";
  if (Modulo* q=moduloDiNome(cls,loc)) {
    Modulo* qui0=M;
    string g;
    { InModulo gm(q); g=enumDiClasse(loc,n); }
    return g.empty()?"":qualifica(q,qui0,g);
  }
  if (!classiLette.count(cls)) return "";
  // una base di un altro modulo va bene: qui servono solo il nome e l'origine, gia' qualificata
  TabClasse& t=tabellaClasse(cls);
  const MembroClasse* m=t.incerto?nullptr:membroDi(t,n);
  return m && m->enumerazione?"#e:"+m->origine+":"+n:"";
}

// ---- change stati-verify: gli stati delle classi
static const ClasseLetta::Stato* statoDi(const string& cls,int k){
  auto c=classiLette.find(cls);
  if (c==classiLette.end()) return nullptr;
  auto s=c->second.stati.find(k);
  return s==c->second.stati.end()?nullptr:&s->second;
}
static bool statoDentro(const string& cls,int k1,int k2){
  for (int j=k1,n=0;j>0 && n<1000;n++) {
    if (j==k2) return true;
    const ClasseLetta::Stato* s=statoDi(cls,j);
    if (!s) return false;
    j=s->genitore;
  }
  return false;
}
// il membro n della tabella di cls, se la classe e' del modulo, non generica e la tabella e' certa
static const MembroClasse* membroCerto(const string& cls,const string& n){
  if (cls.empty() || cls[0]=='#' || cls[0]=='@' || cls[0]=='&' || cls.find('$')!=string::npos || !classiLette.count(cls)) return nullptr;
  TabClasse& t=tabellaClasse(cls);
  if (t.incerto || t.altri) return nullptr;
  return membroDi(t,n);
}
static bool membroStato(const string& cls,const string& n,string& origine,int& k){
  const MembroClasse* m=membroCerto(cls,n);
  if (!m || m->metodo || m->statoK<=0) return false;
  origine=m->origine; k=m->statoK;
  return statoDi(origine,k)!=nullptr;
}
// m e' un metodo (non generico) di cls; protetto da uno stato: la classe che lo dichiara e il k
static bool metodoMembro(const string& cls,const string& n,string& origine,int& k){
  const MembroClasse* m=membroCerto(cls,n);
  if (!m || !m->metodo || m->generico) return false;
  origine=m->origine; k=0;
  if (m->protetto && m->statoK>0 && statoDi(origine,m->statoK)) k=m->statoK;
  return true;
}
// costruire cls senza argomenti non esegue codice e ne da' i valori iniziali: niente Init, ogni valore
// iniziale un letterale scalare, nelle basi (prima) e nella classe; le interfacce senza Init ne' valori
static bool costruzioneNota(const string& cls,vector<pair<string,int>>& ini,int prof){
  auto it=classiModulo.find(cls);
  auto c=classiLette.find(cls);
  if (it==classiModulo.end() || c==classiLette.end() || !it->second.basiNote || prof>100) return false;
  if (c->second.haInit || !c->second.inizialiCostanti) return false;
  for (const string& b:c->second.eredita) if (!costruzioneNota(b,ini,prof+1)) return false;
  for (const string& b:c->second.conforme) if (!classeSemplice(b)) return false;
  for (const auto& x:c->second.iniziali) ini.push_back(x);
  return true;
}
static int anyDiAttributo(const string& cls,const string& n){
  auto t=tabClassi.find(cls);
  if (t==tabClassi.end()) return -1;
  for (const MembroClasse& m:t->second.layout) if (m.nome==n && !m.metodo && m.origine==cls && m.tipoDa>=0) {
    int idx=-1;
    for (int j=m.tipoDa;j<m.tipoA;j++) {
      if (prg[j].code==P_LINE) continue;
      if (prg[j].code==P_ANY_TYPE && idx<0) idx=j;
      else if (prg[j].code!=P_NOT_TYPE || idx<0) return -1;
    }
    return idx;
  }
  return -1;
}
static int statoGenitore(const string& cls,int k){
  const ClasseLetta::Stato* s=statoDi(cls,k);
  return s?s->genitore:-1;
}
static int nomeInClasse(const string& cls,const string& n){
  if (cls.empty() || !classiLette.count(cls)) return -1;
  TabClasse& t=tabellaClasse(cls);
  if (t.incerto || t.altri) return -1;
  if (membroDi(t,n)) return 1;
  for (auto& [d,c]:classiLette)
    if (d!=cls && ereditaDaLetta(d,cls)) {
      TabClasse& td=tabellaClasse(d);
      if (td.incerto || td.altri || membroDi(td,n)) return 2;
    }
  return 0;
}
static bool classeLetta(const string& cls){ return classiLette.count(cls)>0; }
// change metodo-print: la classe cls (del modulo, tabella nota) non ha un membro Print ne' get_Print
static bool senzaPrint(const string& cls){
  if (cls.empty() || !classiLette.count(cls)) return false;
  TabClasse& t=tabellaClasse(cls);
  return !t.incerto && !t.altri && !membroDi(t,"Print") && !membroDi(t,"get_Print");
}
static bool nominaLocale(int da,int a,const TabClasse& t){
  for (int q=da;q<a;q++) {
    if (prg[q].code==P_LOAD) {
      const MembroClasse* m=membroDi(t,primaParola(prg[q].op));
      if (m && m->locale) return true;
    }
    else if (prg[q].code==P_STATE_PRE) {
      string c=primaParola(prg[q].op);
      for (int k=atoi(secondaParola(prg[q].op).c_str());k>0;k=statoGenitore(c,k)) {
        const Unita* w=Esec::metodoUnita(c+".with."+to_string(k));
        if (!w || nominaLocale(w->corpo,w->fine,t)) return true;
      }
    }
  }
  return false;
}
static TabClasse::Escluso nominaLocali(const Unita& g,const TabClasse& t){
  TabClasse::Escluso x;
  x.tutto=nominaLocale(g.corpo,g.testaFine,t);
  for (size_t j=0;j<g.postEred.size();j++) if (nominaLocale(g.postEred[j].first,g.postEred[j].second,t)) x.post.insert((int)j);
  return x;
}
static int esitoMembro(const string& cls,const string& n,bool scrittura,bool istanza,string& msg){
  if (cls.empty() || !classiLette.count(cls)) return -1;
  TabClasse& t=tabellaClasse(cls);
  if (t.incerto || t.altri) return -1;
  string qn=nomeModulo+"."+cls;
  if (const MembroClasse* m=membroDi(t,n)) {
    // pcodeLoadX/StoreX: prima il controllo dei nomi locali (controllaLocale), poi la costante
    if (m->locale) { msg=n+" is local to class "+qn; return 0; }
    if (scrittura && m->costante) { msg=n+": a constant cannot be assigned"; return 0; }
    return 1;
  }
  if (istanza) {
    if (t.inoltro(n)) return scrittura && t.inoltro(n)->genere!='a'?-1:1;       // change delega
    // instanceObj::load: senza Clone nella classe, o.Clone e' il Clone di base (cloneDiDefault);
    // scriverlo non e' modellato
    if (n=="Clone") return scrittura?-1:1;
    if (n=="Print" && !scrittura) return 1;               // change metodo-print: il metodo comune
    // gli accessori (instanceObj::leggiAccessore/scriviAccessore): get_x / set_x
    const MembroClasse* g=membroDi(t,"get_"+n);
    const MembroClasse* s=membroDi(t,"set_"+n);
    if (g && !g->metodo) g=nullptr;
    if (s && !s->metodo) s=nullptr;
    if (scrittura ? s!=nullptr : g!=nullptr) return 1;
    if (g || s) { msg="class "+qn+": "+n+(scrittura?" is read-only":" is write-only"); return 0; }
    msg="name '"+n+"' not found in istance of class "+qn;
  } else {
    if (n=="Print" && !scrittura) return 1;               // change metodo-print
    msg="name '"+n+"' not found in class "+qn;
  }
  return 3;
}

// change reads-modifies: gli effetti di ogni unita' del modulo corrente. I moduli che importa sono gia' chiusi
static int rigaFirma(const Unita& u){
  for (int k=u.inizio;k>=0;k--) if (prg[k].code==P_LINE) return (int)prg[k].n;
  return 0;
}
// i nomi dichiarati fra a e b con il tipo file.File o file.MemFile (con o senza !), fuori dalle funzioni
static void nomiDiFile(int a,int b,set<string>& nomi){
  bool tipo=false;
  for (int k=a;k<b;k++) {
    int c=prg[k].code;
    if (k>a && (c==P_FUNC || c==P_PROC || c==P_EVENT || c==P_CLASS || c==P_GENERIC_CLASS) && fineDi[k]>k) { k=fineDi[k]; tipo=false; continue; }
    if (c==P_LINE) tipo=false;
    else if (c==P_LOADX && k>0 && eFile(genereFile(primaParola(prg[k-1].op),prg[k].op)) &&
             nativiImportati.count(primaParola(prg[k-1].op))) tipo=true;
    else if (c==P_NOT_TYPE) {}
    else if (tipo && (c==P_PARM || c==P_PARM_DEFAULT || c==P_VAR || c==P_VAR_STORE)) { nomi.insert(primaParola(prg[k].op)); if (c!=P_VAR && c!=P_VAR_STORE) tipo=false; }
  }
}
static int effettiDeiDone(set<string>& solo,bool& altre){
  if (inCaricamento>0 || doneIgnoto) return 2;
  if (!nomeDone) return 0;
  if (!doneNoti) return 2;
  for (auto& e:doneEff) {
    if (!e->chiuso || e->ignotoS || e->contenuto) return 2;
    for (auto& [v,p]:e->scritti) if (v.first==M) solo.insert(v.second); else if (v.first) altre=true;
  }
  return solo.empty() && !altre?0:1;
}
static bool aggiungiAttributi(Effetti& E,const Effetti& c,bool noto){
  bool ig=!noto || c.attrIgnoti || c.ignotoS, cambiato=ig && !E.attrIgnoti;
  E.attrIgnoti|=ig;
  if (c.contenitori && !E.contenitori) E.contenitori=cambiato=true;
  for (const string& n:c.attributi) cambiato|=E.attributi.insert(n).second;
  return cambiato;
}
static void calcolaEffetti(){
  for (Unita& u:unita) if (u.metodo && eDone(u.nome)) doneEff.push_back(u.eff);
  nomiDiFile(0,(int)prg.size(),M->nomiFile);
  for (Unita& u:unita) {
    Effetti& E=*u.eff;
    E.nome=(M==&principale?"":M->nomeQ+".")+u.nome;
    registro=&E; registroMuto=0; registroRiga=rigaFirma(u);
    Esec e(make_shared<Ctx>(),true,&u);
    e.riga=registroRiga;
    try {
      if (!u.ok) throw Interrotto{"parameters"};
      preparaUnita(e,u);
      nomiDiFile(u.inizio,u.corpo,e.nomiFile);
      // i default: li valuta la chiamata, ma sono codice di questa funzione
      for (const Parm& p:u.parms) if (p.def) {
        Esec d(make_shared<Ctx>(),true,&u);
        d.riga=e.riga; d.st=e.st; d.haThis=e.haThis; d.thisLegato=e.thisLegato; d.thisConforme=e.thisConforme; d.ctx=e.ctx;
        d.esegui(p.defIni,p.defFine);
      }
      e.eseguiUnita();
      e.risultatoAllaFine();
      e.invarianteAllaFine();
    } catch (Interrotto& i) {
      Punto p; p.unita=E.nome; p.riga=registroRiga; p.testo="code that verify does not support";
      if (!E.ignotoL) { E.ignotoL=true; E.motivoL=p; }
      if (!E.ignotoS) { E.ignotoS=true; E.motivoS=p; }
    }
    registro=nullptr; registroMuto=0;
  }
  set<Effetti*> nostri;
  for (Unita& u:unita) nostri.insert(u.eff.get());
  for (bool cambiato=true;cambiato;) {
    cambiato=false;
    for (Unita& u:unita) {
      Effetti& E=*u.eff;
      for (auto& c:E.contratti) {
        cambiato|=aggiungiAttributi(E,*c,c->chiuso || nostri.count(c.get()));
        if (c.get()!=&E) for (auto& [v,p]:c->attrSu) if (E.attrSu.insert({{delRicevente(v.first)?voceNessuna:v.first,v.second},p}).second) cambiato=true;
      }
      for (auto& [c,ric0]:E.chiama) {
        const Voce& ric=ric0==voceNuova?voceNessuna:ric0;
        // change eventi: le scritture sul this del chiamato sono sul ricevente; quelle su un oggetto nuovo non contano
        if (c.get()!=&E) for (auto& [v,p]:c->attrSu) {
          if (v.first==voceThis && ric0==voceNuova) continue;
          const Voce& w=v.first==voceThis?ric:delRicevente(v.first) && ric!=voceThis?voceNessuna:v.first;
          if (E.attrSu.insert({{w,v.second},p}).second) cambiato=true;
        }
        bool noto=c->chiuso || nostri.count(c.get());          // un modulo che non e' ancora stato chiuso: non si sa
        if (c.get()==&E) continue;
        cambiato|=aggiungiAttributi(E,*c,noto);
        for (int s=0;s<2;s++) {
          auto& a=s?E.scritti:E.letti;
          for (auto& [v,p]:s?c->scritti:c->letti) {
            const Voce& w=delRicevente(v) && ric!=voceThis?ric:v;
            if (w!=voceNessuna && a.insert({w,p}).second) cambiato=true;
          }
          bool& ig=s?E.ignotoS:E.ignotoL;
          if (!ig && (!noto || (s?c->ignotoS:c->ignotoL))) {
            ig=cambiato=true;
            Punto p; p.unita=c->nome; p.testo="code that verify does not follow";
            (s?E.motivoS:E.motivoL)=noto?(s?c->motivoS:c->motivoL):p;
          }
        }
      }
    }
  }
  for (Unita& u:unita) u.eff->chiuso=true;
}
// il modulo di una clausola: l'ultima componente del nome di un import (anche di un from)
static Modulo* moduloDiClausola(const string& n){
  for (auto& [w,q]:principale.perNome) if (w==n) return q;
  return nullptr;
}
static string dove(const Punto& p,const string& unita);
// change delega (D17): chi legge o scrive p.x suppone di toccare un attributo. Un get_x (set_x) che sostituisce un attributo
// inoltrato puo' invece fare qualunque cosa: not proved se modifica qualcosa di visibile, o se non si sa; mai refuted,
// perche' il programma non si ferma. Un attributo local si puo' scrivere. Per set_x contano solo le variabili di modulo:
// dopo p.x := v gli attributi si dimenticano gia' (scriviAttributo)
static void obblighiAccessori(){
  for (auto& [cls,c]:classiLette) {
    const TabClasse& t=tabellaClasse(cls);
    if (t.incerto || t.altri) continue;
    for (const TabClasse::Inoltro& x:t.inoltri) for (int s=0;s<2 && x.genere=='a';s++) {
      string n=string(s?"set_":"get_")+x.nome;
      const MembroClasse* m=membroDi(t,n);
      auto i=unitaPerNome.find(cls+"."+n);
      if (!m || !m->metodo || m->origine!=cls || i==unitaPerNome.end()) continue;
      const Unita& u=unita[i->second];
      const Effetti& E=*u.eff;
      Obbligo o;
      o.riga=rigaFirma(u); o.seq=-1; o.nome=n+(s?" changes no module variable":" changes nothing visible");
      o.ok="true"; o.cattivo="false"; o.negato=true; o.pc="true"; o.approx=false; o.ctx=make_shared<Ctx>();
      set<string> visti;
      for (auto& [v,p]:E.scritti) if (!delRicevente(v)) visti.insert(v.first==M?v.second:v.first?v.first->nomeQ+"."+v.second:v.second);
      if (!s) for (const string& w:E.attributi) {
        // solo il nome si conosce: conta come local se lo e' qui e nessun'altra classe ne ha uno visibile
        bool locale=membroLocale(cls,w), variabile=M->variabili.count(w) && !membroDi(t,w);
        for (auto& [d,k]:classiLette) if (const MembroClasse* y=membroDi(tabellaClasse(d),w)) if (!y->locale) locale=false;
        if (!locale && !variabile) visti.insert(w);
      }
      if (!visti.empty()) {
        o.errore="it changes";
        const char* sep=" ";
        for (const string& w:visti) { o.errore+=sep+w; sep=", "; }
      } else if (E.ignotoS) o.errore=dove(E.motivoS,E.nome)+": "+E.motivoS.testo;
      else if (!s && E.attrIgnoti) o.errore="it runs code that verify does not follow";
      else if (!s && E.contenitori) o.errore="it changes the content of an object or of a container";
      o.fisso=o.errore.empty()?1:-1;
      obblighi.push_back(o);
    }
  }
}
static bool raggiunge(Modulo* da,Modulo* a,set<Modulo*>& visti){
  if (da==a) return true;
  if (!da || !visti.insert(da).second) return false;
  for (auto& [w,q]:da->perNome) if (raggiunge(q,a,visti)) return true;
  return false;
}
static bool raggiunge(Modulo* da,Modulo* a){ set<Modulo*> v; return raggiunge(da,a,v); }
// come si scrive una voce nelle clausole del programma: la variabile, o il modulo importato che la contiene (lui o
// quello che lo importa)
static string nomeInClausola(const Voce& v){
  if (v.first==&principale) return v.second;
  string per;
  for (auto& [w,q]:principale.perNome) {
    if (q==v.first) return w;
    if (per.empty() && raggiunge(q,v.first)) per=w;
  }
  return per.empty()?v.first->nomeQ:per;
}
static string dove(const Punto& p,const string& unita){
  string s=p.riga>0?"line "+to_string(p.riga):"";
  if (p.unita!=unita) s+=(s.empty()?"in ":" of ")+p.unita;
  return s;
}
static string elencoVoci(const map<Voce,Punto>& m){
  set<string> s;
  const bool tutti=m.count(Voce(nullptr,"this.?"))>0;        // change attributi-per-nome: un attributo qualunque
  for (auto& [v,p]:m) s.insert(!delRicevente(v)?nomeInClausola(v):tutti?"this":v.second);
  string r;
  for (const string& x:s) r+=(r.empty()?"":", ")+x;
  return r;
}
// verify --effects: per ogni func, proc e metodo le liste da scrivere nella firma
static void stampaEffettiCalcolati(){
  for (const Unita& u:unita) {
    if (prg[u.inizio].op.find('.')!=string::npos || prg[u.fine].code==P_ABSTRACT || u.evento) continue;
    for (int s=0;s<2;s++) {
      const Effetti& E=*u.eff;
      string l=elencoVoci(s?E.scritti:E.letti);
      printf("%s:%d: %s of %s: ",nomeModulo.c_str(),rigaFirma(u),s?"modifies":"reads",u.nome.c_str());
      if (s?E.ignotoS:E.ignotoL) {
        const Punto& p=s?E.motivoS:E.motivoL;
        printf("not known: %s: %s%s\n",dove(p,E.nome).c_str(),p.testo.c_str(),l.empty()?"":("; at least "+l).c_str());
      } else printf("%s\n",l.empty()?"nil":l.c_str());
    }
  }
}
// gli obblighi reads of f / modifies of f: gli effetti calcolati stanno nelle liste scritte. Quello che e' in
// modifies si puo' anche leggere
static void obblighiEffetti(){
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code!=P_EFFECTS) continue;
    int f=k;
    while (f>=0 && prg[f].code!=P_ENDFUNC && prg[f].code!=P_ENDPROC && prg[f].code!=P_ABSTRACT) f--;
    const Unita* u=nullptr;
    for (const Unita& x:unita) if (x.fine==f) u=&x;
    if (!u || prg[f].code==P_ABSTRACT) continue;
    istringstream is(prg[k].op);
    string w;
    vector<string> liste[2];
    bool scritta[2]={false,false};
    is >> w;
    while (is >> w) {
      int s=w.compare(0,9,"modifies=")==0;
      scritta[s]=true;
      istringstream l(w.substr(w.find('=')+1));
      while (getline(l,w,',')) liste[s].push_back(w);
    }
    const Effetti& E=*u->eff;
    for (int s=0;s<2;s++) {
      if (!scritta[s]) continue;
      vector<string> ammessi=liste[s];
      if (s==0) ammessi.insert(ammessi.end(),liste[1].begin(),liste[1].end());
      Obbligo o;
      o.riga=rigaFirma(*u); o.seq=-1; o.nome=string(s?"modifies of ":"reads of ")+u->nome;
      o.ok="true"; o.cattivo="false"; o.negato=true; o.pc="true"; o.approx=false; o.ctx=make_shared<Ctx>();
      if (liste[s].size()==1 && liste[s][0]=="?") {
        o.fisso=-1; o.errore=u->evento?"the list is still ?: for an event write what the observers may modify":"the list is still ?: elaborate can fill it";
        obblighi.push_back(o);
        continue;
      }
      map<string,Punto> fuori;
      const Punto* uno=nullptr;                 // change attributi-per-nome: un attributo di this con un nome che non si sa
      for (auto& [v,p]:s?E.scritti:E.letti) {
        const bool mio=delRicevente(v);
        bool si=false;
        for (const string& a:ammessi) {
          if ((mio || v.first==&principale) && v.second==a) si=true;
          if (mio && a=="this") si=true;
          Modulo* q=mio || v.first==&principale?nullptr:moduloDiClausola(a);
          if (q && raggiunge(q,v.first)) si=true;
        }
        if (!si && mio && v.second=="this.?") uno=&p;
        else if (!si) fuori.insert({mio || v.first==&principale?v.second:v.first->nomeQ+"."+v.second,p});
      }
      // change attributi-negli-effetti: un this.x che non e' un attributo della classe
      string estraneo; int e=1;
      for (const string& a:liste[s]) if (a.compare(0,5,"this.")==0) {
        int c=mioAttributo(*u,a.substr(5));
        if (c<=0 && (estraneo.empty() || (c==0 && e<0))) { estraneo=a.substr(5); e=c; }
      }
      if (!estraneo.empty() && (e==0 || fuori.empty())) {
        o.fisso=e;
        o.errore=e==0?"'"+estraneo+"' is not a variable attribute of "+u->nome.substr(0,u->nome.find('.'))
                     :"a base of "+u->nome.substr(0,u->nome.find('.'))+" is not known: "+estraneo+" may not be one of its attributes";
        obblighi.push_back(o);
        continue;
      }
      if (u->evento) continue;                  // change eventi: la clausola la mantiene chi osserva (obblighiOsservatori)
      const bool ig=s?E.ignotoS:E.ignotoL;
      o.fisso=!fuori.empty()?0:ig || uno?-1:1;
      if (!fuori.empty()) {
        o.errore="not in the list:";
        const char* sep=" ";
        for (auto& [n,p]:fuori) { o.errore+=sep+n+" ("+dove(p,E.nome)+")"; sep=", "; }
      } else if (uno && (s || !ig)) o.errore=dove(*uno,E.nome)+": an attribute whose name verify does not know";
      else if (ig) {
        const Punto& p=s?E.motivoS:E.motivoL;
        o.errore=dove(p,E.nome)+": "+p.testo;
      }
      obblighi.push_back(o);
    }
  }
}

// ---- change eventi: chi osserva e la clausola modifies degli eventi

static MembroClasse membroUnita(const Unita& g){
  MembroClasse m;
  m.nome=g.nome; m.metodo=true; m.genere=g.func?2:1; m.evento=g.evento; m.mod=M;
  leggiParametri(m,g.inizio,g.fine);
  return m;
}
static string testoPre(const Unita& ev){
  string s;
  for (int k=ev.corpo;k<ev.testaFine;k++)
    if (prg[k].code!=P_LINE && prg[k].code!=P_LABEL && prg[k].code!=P_EMITEVENT) s+=to_string(prg[k].code)+" "+prg[k].op+" "+to_string(prg[k].n)+";";
  return s;
}
static const vector<Osservatore>& osservatori(){
  static vector<Osservatore> tutti;
  static bool fatti=false;
  if (fatti) return tutti;
  fatti=true;
  vector<Modulo*> moduli={&principale};
  for (auto& [p,m]:moduliLetti) if (m->esito==0) moduli.push_back(m.get());
  for (Modulo* m:moduli) {
    InModulo g(m);
    vector<string> classi;
    for (auto& [n,c]:classiLette) classi.push_back(n);
    for (const string& n:classi) {
      TabClasse& t=tabellaClasse(n);
      for (const Osservazione& x:t.osserva) {
        Osservatore o{m,"",n,x.var,x.evento,""};
        string w=metodoDiClasse(n,x.proc);
        // un metodo ereditato si controlla nella sua classe, dove l'osservazione e' la stessa
        if (!w.empty() && w!=n+"."+x.proc && !t.altri) continue;
        if (!w.empty() && unitaPerNome.count(w)) o.unita=w;
        for (const MembroClasse& a:t.layout) if (a.nome==x.var) {
          TipoS T;
          if (tipoScritto(a.mod,a.tipoDa,a.tipoA,T) && (T.t==T_CLS || T.t==T_CLSN)) o.T=T.cls;
        }
        tutti.push_back(o);
      }
    }
    for (int k=0;k<(int)prg.size();k++) {
      if (prg[k].code==P_CLASS) { k=fineDi[k]; continue; }
      if (prg[k].code!=P_OBSERVER) continue;
      istringstream is(prg[k].op);
      Osservazione x;
      if (!(is >> x.proc >> x.var >> x.evento)) continue;
      Osservatore o{m,"","",x.var,x.evento,""};
      bool generica=false;
      for (int j=0;j<k;j++) if (prg[j].code==P_GENERIC_CLASS && fineDi[j]>k) generica=true;
      if (!generica) {                                    // in una classe generica: non si conosce
        if (unitaPerNome.count(x.proc)) o.unita=x.proc;
        o.modT=moduloScritto(m,x.var);
      }
      tutti.push_back(o);
    }
  }
  return tutti;
}
// un oggetto puo' essere insieme di a (modulo ma) e di b (modulo mb)
static bool insieme(Modulo* ma,const string& a,Modulo* mb,const string& b){
  vector<Modulo*> moduli={ma};
  if (mb!=ma) moduli.push_back(mb);
  if (ma!=&principale && mb!=&principale) moduli.push_back(&principale);
  for (Modulo* m:moduli) {
    InModulo g(m);
    string x=qualifica(ma,m,a), y=qualifica(mb,m,b);
    if (derivaDa(x,y)!=0 || derivaDa(y,x)!=0) return true;
    for (auto& [k,c]:classiLette) if (derivaDa(k,x)!=0 && derivaDa(k,y)!=0) return true;
  }
  return false;
}
// o puo' osservare l'evento ev del modulo corrente (hanno lo stesso nome)
static bool riguarda(const Osservatore& o,const Unita& ev){
  if (o.modT) return ev.classe.empty() && o.modT==M;
  if (ev.classe.empty()) return false;
  if (o.T.empty()) return true;
  string loc;
  Modulo* q;
  { InModulo g(o.mod); q=moduloDiNome(o.T,loc); }
  return insieme(q?q:o.mod,q?loc:o.T,M,ev.classe);
}
static vector<string> attributiDi(const string& cls){
  vector<string> v;
  for (const MembroClasse& m:tabellaClasse(cls).layout) if (!m.metodo && !m.enumerazione && m.statoK==0) v.push_back(m.nome);
  return v;
}
// gli attributi che gli osservatori non possono cambiare
static set<string> attributiNoti(const Unita& ev){
  set<string> s;
  if (ev.classe.empty()) return s;
  for (const string& n:ev.modifica) if (n=="this") return s;
  for (const string& n:attributiDi(ev.classe)) if (find(ev.modifica.begin(),ev.modifica.end(),"this."+n)==ev.modifica.end()) s.insert(n);
  return s;
}
// l'osservatore o lascia stare quello che il modifies di ev (del modulo corrente) non nomina: 1 si', 0 no, -1 non si sa
static int mantiene(const Osservatore& o,const Unita& ev,string& motivo){
  if (!ev.haModifica) return 1;
  if (o.unita.empty()) { motivo="verify does not know the observer"; return -1; }
  vector<shared_ptr<Effetti>> e;
  bool noto=true;
  {
    InModulo g(o.mod);
    const Unita& p=unita[unitaPerNome[o.unita]];
    e.push_back(p.eff);
    Val r; r.di=o.cls; r.esatta=true;
    if (!o.cls.empty()) noto=Esec::contornoMetodo(p,&r,"",e);
  }
  set<string> vietati=attributiNoti(ev);
  bool se=!o.cls.empty() && !ev.classe.empty() && insieme(o.mod,o.cls,M,ev.classe);      // puo' osservare se stesso
  map<string,string> certi, dubbi;
  for (auto& x:e) {
    for (auto& [v,p]:x->attrSu) {
      if (!vietati.count(v.second)) continue;
      const bool suo=v.first==voceThis && x==e[0];
      if (suo && !se) continue;
      bool osservato=o.cls.empty()?v.first==Voce(o.mod,o.var):v.first==Voce(nullptr,"this."+o.var);
      (osservato?certi:dubbi).insert({v.second,dove(p,e[0]->nome)});
    }
    for (auto& [v,p]:x->scritti)
      if (v.first==M && find(ev.modifica.begin(),ev.modifica.end(),v.second)==ev.modifica.end()) certi.insert({v.second,dove(p,e[0]->nome)});
  }
  auto elenco=[](const map<string,string>& m){
    string s;
    for (auto& [n,d]:m) s+=(s.empty()?"":", ")+n+" ("+d+")";
    return s;
  };
  if (!certi.empty()) { motivo="the observer changes "+elenco(certi); return 0; }
  if (!dubbi.empty()) { motivo="the observer may change "+elenco(dubbi); return -1; }
  for (auto& x:e) if (!x->chiuso || x->ignotoS || x->attrIgnoti) {
    motivo=x->ignotoS?dove(x->motivoS,e[0]->nome)+": "+x->motivoS.testo:"it runs code that verify does not follow";
    return -1;
  }
  if (!noto) { motivo="it runs code that verify does not follow"; return -1; }
  return 1;
}
// ogni osservatore del programma contro il modifies del suo evento
static void obblighiOsservatori(){
  for (Osservatore o:osservatori()) {
    if (o.mod!=&principale || o.unita.empty()) continue;
    string T=o.T, loc;
    if (T.empty() && !o.modT && o.cls.empty()) { auto c=clsModulo.find(o.var); if (c!=clsModulo.end()) T=c->second; }
    Modulo* q=o.modT;
    if (!q && !T.empty()) q=moduloDiNome(T,loc);
    if (!o.modT && T.empty()) continue;                     // l'errore, o il dubbio, e' gia' nella dichiarazione
    if (!q) loc=T;
    Obbligo x;
    x.riga=rigaFirma(unita[unitaPerNome[o.unita]]); x.seq=-1;
    x.ok="true"; x.cattivo="false"; x.negato=true; x.pc="true"; x.approx=false; x.ctx=make_shared<Ctx>();
    {
      InModulo g(q?q:&principale);
      auto i=unitaPerNome.find(o.modT?o.evento:metodoDiClasse(loc,o.evento));
      if (i==unitaPerNome.end() || !unita[i->second].evento || !unita[i->second].haModifica) continue;
      x.nome="modifies of "+(q && q!=&principale?q->nomeQ+".":string())+unita[i->second].nome;
      x.fisso=mantiene(o,unita[i->second],x.errore);
    }
    obblighi.push_back(x);
  }
}

static void riassunti(){
  size_t n0=obblighi.size();
  {
    // il codice di modulo registra i tipi delle variabili del modulo, che le func leggono
    Esec e(make_shared<Ctx>(),false,nullptr);
    try { e.esegui(0,(int)prg.size()-1); } catch (Interrotto&) {}
  }
  calcolaEffetti();           // change reads-modifies: prima dei riassunti, che cosi' ne approfittano
  if (M==&principale) doneNoti=true;
  // una func che chiama una gia' riassunta puo' riassumersi al giro dopo
  for (int giro=0;giro<4;giro++) {
    bool cambiato=false;
    for (Unita& u:unita) {
      if (!u.func || u.metodo || !u.ok || u.risNonNil) continue;
      // change librerie-native: con la libreria gira il C++, che puo' restituire nil anche quando il
      // corpo di riserva non lo fa
      bool nativa=false;
      // change oggetti-cpp: un corpo "native auto" (ha un'impronta) e' lo stesso corpo, tradotto dal compilatore
      for (int q=u.corpo;q<u.fine && !nativa;q++) nativa=prg[q].code==P_NATIVE && prg[q].op.find(" #")==string::npos;
      if (nativa) continue;
      Esec e(make_shared<Ctx>(),true,&u);
      preparaUnita(e,u);
      try { e.esegui(u.corpo,u.fine); } catch (Interrotto&) { continue; }
      bool nonNil=!e.st.vivo;           // nessun cammino arriva alla fine
      if (!nonNil) {
        auto r=e.st.vars.find("result");
        if (r==e.st.vars.end()) continue;
        string nilAllaFine=tagE(r->second.v,0);
        if (nilAllaFine=="false") nonNil=true;
        else if (nilAllaFine!="true") {
          Obbligo o;
          o.pc=e.st.pc; o.ctx=e.ctx;
          string modello;
          nonNil=chiedi(o,nilAllaFine,modello)=="unsat";
        }
      }
      if (nonNil) { u.risNonNil=true; cambiato=true; }
    }
    if (!cambiato) break;
  }
  // change generatori: un generatore il cui corpo non arriva mai alla fine
  for (Unita& u:unita) {
    if (!u.generatore || !u.ok) continue;
    Esec e(make_shared<Ctx>(),true,&u);
    preparaUnita(e,u);
    try { e.esegui(u.corpo,u.fine); } catch (Interrotto&) { continue; }
    u.genInfinito=!e.st.vivo;
    if (e.st.vivo && e.st.pc!="true") {
      Obbligo o; o.pc=e.st.pc; o.ctx=e.ctx;
      string modello;
      u.genInfinito=chiedi(o,"true",modello)=="unsat";
    }
  }
  obblighi.resize(n0);
  tipiModulo.clear(); valoriModulo.clear(); clsModulo.clear(); tsModulo.clear(); istModulo.clear();
  costModulo.clear(); costNonPortabili.clear();
}

// change moduli-verify: un modulo (il programma o un modulo importato) e' l'insieme delle tabelle
// globali che lo descrivono. Le tabelle del modulo corrente (M) stanno nelle variabili globali, quelle
// degli altri nei campi della loro struttura: cambiare modulo scambia i contenuti (std::swap, costo
// costante), cosi' il codice che legge prg, unita, classiLette... non cambia. I riferimenti agli
// elementi restano validi (lo scambio non sposta i buffer)
struct Tabelle {
  decltype(::prg) prg;
  decltype(::posLabel) posLabel;
  decltype(::saltiVerso) saltiVerso;
  decltype(::fineDi) fineDi;
  decltype(::inBlocco) inBlocco;
  decltype(::nomeModulo) nomeModulo;
  decltype(::unita) unita;
  decltype(::funcModulo) funcModulo;
  decltype(::astratteModulo) astratteModulo;
  decltype(::implementaModulo) implementaModulo;
  decltype(::funzPure) funzPure;
  decltype(::funcGeneriche) funcGeneriche;
  decltype(::classiGeneriche) classiGeneriche;
  decltype(::templateModulo) templateModulo;
  decltype(::modelliFunz) modelliFunz;
  decltype(::stabili) stabili;
  decltype(::classiModulo) classiModulo;
  decltype(::nomiModulo) nomiModulo;
  decltype(::nativiImportati) nativiImportati;
  decltype(::tipiModulo) tipiModulo;
  decltype(::valoriModulo) valoriModulo;
  decltype(::clsModulo) clsModulo;
  decltype(::istModulo) istModulo;
  decltype(::tsModulo) tsModulo;
  decltype(::costModulo) costModulo;
  decltype(::costNonPortabili) costNonPortabili;
  decltype(::unitaPerNome) unitaPerNome;
  decltype(::unitaWith) unitaWith;
  decltype(::parametriValore) parametriValore;
  decltype(::aliasModulo) aliasModulo;
  decltype(::enumModulo) enumModulo;
  decltype(::enumClassi) enumClassi;
  decltype(::leggiUsabili) leggiUsabili;
  decltype(::leggiEscluse) leggiEscluse;
  decltype(::classiLette) classiLette;
  decltype(::tabClassi) tabClassi;
  decltype(::memoAlias) memoAlias;
  decltype(::memoAliasInCorso) memoAliasInCorso;
  decltype(::memoGerInv) memoGerInv;
  decltype(::memoInfoAttr) memoInfoAttr;
  decltype(::attributiUniti) attributiUniti;
  // scambia le tabelle globali con quelle di questa struttura
  void scambia(){
    std::swap(::prg,prg);
    std::swap(::posLabel,posLabel);
    std::swap(::saltiVerso,saltiVerso);
    std::swap(::fineDi,fineDi);
    std::swap(::inBlocco,inBlocco);
    std::swap(::nomeModulo,nomeModulo);
    std::swap(::unita,unita);
    std::swap(::funcModulo,funcModulo);
    std::swap(::astratteModulo,astratteModulo);
    std::swap(::implementaModulo,implementaModulo);
    std::swap(::funzPure,funzPure);
    std::swap(::funcGeneriche,funcGeneriche);
    std::swap(::classiGeneriche,classiGeneriche);
    std::swap(::templateModulo,templateModulo);
    std::swap(::modelliFunz,modelliFunz);
    std::swap(::stabili,stabili);
    std::swap(::classiModulo,classiModulo);
    std::swap(::nomiModulo,nomiModulo);
    std::swap(::nativiImportati,nativiImportati);
    std::swap(::tipiModulo,tipiModulo);
    std::swap(::valoriModulo,valoriModulo);
    std::swap(::clsModulo,clsModulo);
    std::swap(::istModulo,istModulo);
    std::swap(::tsModulo,tsModulo);
    std::swap(::costModulo,costModulo);
    std::swap(::costNonPortabili,costNonPortabili);
    std::swap(::unitaPerNome,unitaPerNome);
    std::swap(::unitaWith,unitaWith);
    std::swap(::parametriValore,parametriValore);
    std::swap(::aliasModulo,aliasModulo);
    std::swap(::enumModulo,enumModulo);
    std::swap(::enumClassi,enumClassi);
    std::swap(::leggiUsabili,leggiUsabili);
    std::swap(::leggiEscluse,leggiEscluse);
    std::swap(::classiLette,classiLette);
    std::swap(::tabClassi,tabClassi);
    std::swap(::memoAlias,memoAlias);
    std::swap(::memoAliasInCorso,memoAliasInCorso);
    std::swap(::memoGerInv,memoGerInv);
    std::swap(::memoInfoAttr,memoInfoAttr);
    std::swap(::attributiUniti,attributiUniti);
  }
};
static const set<string>& casaStabili(Modulo* m){ return m->tab->stabili; }
// lo scambio delle tabelle di un modulo con le globali (Modulo::tab)
static void attiva(Modulo* m){
  if (m==M) return;
  M->tab->scambia();              // le tabelle di M tornano nella sua struttura
  m->tab->scambia();              // quelle di m vanno nelle globali
  M=m;
}

// la lettura di un .pcd nelle tabelle del modulo corrente: 0 letto, 1 non si apre, 2 un'altra
// versione del p-code (in versione), 3 non e' p-code cpl2, 4 con errori (PCODEEND <n>, n > 0)
static int leggiPcd(istream& in,string& versione);
static int leggiPcd(const string& fn,string& versione){
  ifstream in(fn);            // in modo testo, come loadPcd: su Windows il .pcd ha le righe \r\n
  return in.good()?leggiPcd(in,versione):1;
}
static int leggiPcd(istream& in,string& versione){
  string line;
  // le versioni note: la 0.0.2 ha il const superficiale, che verify non modella; fino alla 0.0.3 Write ha un parametro solo
  if (!getline(in,line) || (line!="#cpl2" PCODE_VERSIONE && line!="#cpl20.0.4" && line!="#cpl20.0.3" && line!="#cpl20.0.2")) {
    if (line.compare(0,5,"#cpl2")==0) { versione=line.substr(5); return 2; }  // change formato-call
    return 3;
  }
  bool finito=false;
  bool v004=line!="#cpl2" PCODE_VERSIONE, puntato=false;  // change import-con-punti: come caricaPcd nell'interprete
  bool v003=v004 && line!="#cpl20.0.4";                   // change write-a-capo
  while (getline(in,line)) {
    if (line.empty()) continue;
    Ins x;
    x.code=(unsigned char)line[0]-31;
    x.op=line.substr(1);
    x.n=atoll(x.op.c_str());
    if (x.code==P_CALL || x.code==P_START) {
      size_t sp=x.op.find(' ');
      string fl=sp==string::npos?"":x.op.substr(sp+1);
      x.callConFlag=fl.find_first_of("NS")!=string::npos;
      x.spreadFlag=fl.find('S')!=string::npos;
    }
    if (x.code<0 || x.code>MAX_PCODE || pcodetxt[x.code][0]=='\0') return 4;   // anche un codice libero (4, 75)
    if (x.code==P_CHECK) continue;                       // change opzioni-check: verify controlla sempre tutto
    if (v004) {
      if (x.code==P_IMPORTIDX) puntato=true;
      else if (x.code==P_FROM) puntato=false;
      else if (x.code==P_IMPORT && puntato) return 5;
    }
    x.write003=v003 && x.code==P_LOADX && x.op=="Write";
    prg.push_back(x);
    if ((x.op=="Print" && x.code!=P_LOADX && x.code!=P_STR_CONST) || x.op=="get_Print" ||
        (x.code==P_ENUM && (x.op+" ").find(" Print ")!=string::npos) || (x.code==P_LOADX && x.op=="Retrieve")) nomePrint=true;
    if (x.code==P_PROC && x.op=="Done") nomeDone=true;       // change done-e-call
    if (x.code==P_LOADX && x.op=="Retrieve") doneIgnoto=true;
    if (x.code==P_LABEL) posLabel[(int)x.n]=(int)prg.size()-1;
    if (x.code==P_PCODEEND) { finito=x.n==0; break; }    // PCODEEND <n>: n errori di compilazione, come loadPcd
  }
  if (!finito) return 4;
  prg.reserve(prg.size()+64);                          // istanzaChiamata (change done-e-call)
  for (int k=0,dentro=0;k<(int)prg.size();k++) {        // change reads-modifies
    int c=prg[k].code;
    if (c==P_WITH_TYPE) dentro++;
    else if (c==P_ENDWITH) dentro--;
    else if (dentro>0 && (c==P_CALL || c==P_LOADX || c==P_SLICE || c==P_MULTISLICE ||
             ((c==P_LOAD || c==P_LOAD_LOCAL || c==P_LOAD_MODULE) && prg[k].op.compare(0,4,"this")!=0))) conTipiWith=true;
  }
  for (int k=0;k<(int)prg.size();k++) if (eSalto(prg[k].code)) saltiVerso[(int)prg[k].n].push_back(k);
  return 0;
}

// change moduli-verify: i moduli letti (per percorso) e per nome qualificato
static map<string,Modulo*> moduliPerNome;
static Modulo* moduloDiNome(const string& c,string& locale){
  if (c.empty() || c[0]=='#' || c[0]=='&' || c[0]=='@') return nullptr;
  size_t d=c.find_last_of('.');
  if (d==string::npos) return nullptr;
  auto it=moduliPerNome.find(c.substr(0,d));
  if (it==moduliPerNome.end() || it->second==M || it->second->esito!=0) return nullptr;
  locale=c.substr(d+1);
  return it->second;
}
static bool baseEsterna(const string& b,Modulo*& q,string& loc){
  size_t d=b.rfind('.');
  if (d==string::npos) return false;
  q=d==b.find('.') && b.compare(0,d,"time")==0?simboloDi("time"):moduloScritto(M,b.substr(0,d));
  if (q && (q->esito!=0 || q->cartella)) q=nullptr;
  loc=b.substr(d+1);
  return q!=nullptr;
}
// il modulo che m scrive geo.base (o geo); nullptr se non e' un modulo importato
static Modulo* moduloScritto(Modulo* m,const string& scritto){
  const map<string,Modulo*>* dove=&m->simboli;
  for (size_t da=0;;) {
    size_t p=scritto.find('.',da);
    auto s=dove->find(scritto.substr(da,p==string::npos?p:p-da));
    if (s==dove->end()) return nullptr;
    if (p==string::npos) return s->second->cartella?s->second->reale:s->second;
    if (!s->second->cartella) return nullptr;
    dove=&s->second->simboli;
    da=p+1;
  }
}
// change import-con-punti: come importaIn nell'interprete (chi cambia l'uno cambia l'altro)
static vector<unique_ptr<Modulo>> theCartelle;
static void importaIn(Modulo* chi,const string& scritto,Modulo* m){
  map<string,Modulo*>* dove=&chi->simboli;
  auto scontro=[&](Modulo* mo,const string& n){
    if (mo->esito==0 && !mo->locali.count(n) && (mo->variabili.count(n) || mo->costanti.count(n) || mo->dichiarati.count(n) || mo->daFrom.count(n)))
      chi->scontri[scritto]="import "+scritto+": module "+mo->nomeQ+" already has a name '"+n+"'";
  };
  for (size_t da=0;;) {
    size_t p=scritto.find('.',da), p2=p==string::npos?p:scritto.find('.',p+1);
    string n=scritto.substr(da,p==string::npos?p:p-da);
    Modulo*& s=(*dove)[n];
    if (p==string::npos) {
      if (s && s->cartella && !s->reale) { for (auto& [f,x]:s->simboli) scontro(m,f); s->reale=m; }
      else if (!s) s=m;
      return;
    }
    if (!s || !s->cartella) {
      theCartelle.emplace_back(new Modulo);
      Modulo* c=theCartelle.back().get();
      c->cartella=true; c->reale=s; c->di=chi;
      string coda=scritto.substr(p), pieno=m->nomeQ;
      c->nomeQ=pieno.size()>coda.size() && pieno.compare(pieno.size()-coda.size(),string::npos,coda)==0?pieno.substr(0,pieno.size()-coda.size()):scritto.substr(0,p);
      s=c;
    }
    if (s->reale) scontro(s->reale,scritto.substr(p+1,p2==string::npos?p2:p2-p-1));
    dove=&s->simboli;
    da=p+1;
  }
}
static Modulo* simboloDi(const string& n){
  if (n=="time" && theModuloTimer && nativiImportati.count(n)) return theModuloTimer;      // change modulo-time
  auto s=M->simboli.find(n);
  return s==M->simboli.end() || s->second->esito!=0?nullptr:s->second;
}
static void qualificaS(TipoS& t,Modulo* da,Modulo* a){
  if (!t.cls.empty()) { string c=qualifica(da,a,t.cls); if (c.empty()) t.t=T_UNK; t.cls=c; }
  for (TipoS& x:t.args) qualificaS(x,da,a);
}
// un tipo valutato nel modulo q, visto da qui0. Quello che vale solo in q (generici, istanziazioni, parametri) si perde: un
// tipo sconosciuto; e cosi' un with di q (change with-verify: il suo predicato e' nel p-code di q)
static void portaTipo(TipoD& d,Modulo* q,Modulo* qui0){
  if (q==qui0 && d.par<0 && d.modello.empty() && d.istTempl.empty() && !(d.s && d.s->with>=0)) return;
  if (!d.modello.empty() || !d.istTempl.empty() || d.par>=0 || (d.s && d.s->with>=0)) { d=tipoD(T_UNK); return; }
  if (!d.cls.empty()) { string c=qualifica(q,qui0,d.cls); if (c.empty()) d.t=T_UNK; d.cls=c; }
  if (d.s) { auto c=make_shared<TipoS>(*d.s); qualificaS(*c,q,qui0); d.s=c; }
}
static bool tipoDiAltroModulo(Modulo* q,const string& n,TipoD& d){
  Modulo* qui0=M;
  d=TipoD();
  {
    InModulo g(q);
    if (classiModulo.count(n)) { d.t=T_CLS; d.cls=n; }
    else if (enumModulo.count(n)) { d.t=T_OTHER; d.cls="#e:"+n; }
    else if (aliasModulo.count(n)) { if (!risolviAlias(n,d)) d=tipoD(T_UNK); }
    else return false;
  }
  portaTipo(d,q,qui0);
  return true;
}
// change attributi-importati: l'attributo n di un'istanza di cls, quando infoAttributo non lo conosce perche' la classe e'
// di un modulo letto, o ha una base di un altro modulo. Se ne sa il tipo dichiarato, non chi lo scrive: a ogni versione
// dello stato vale un valore qualunque di quel tipo. nudo: letto per nome in un metodo (anche un local)
static bool attributoEsterno(const string& cls,const string& n,bool nudo,AttrEsterno& a){
  Modulo* qui0=M;
  string loc;
  Modulo* q=moduloDiNome(classeBase(cls),loc);
  if (!q) loc=classeBase(cls);
  MembroClasse m;
  {
    unique_ptr<InModulo> g(q?new InModulo(q):nullptr);
    if (!classiLette.count(loc)) return false;
    const TabClasse& t=tabellaClasse(loc);
    if (t.incerto || t.inCorso || (!q && !t.altri)) return false;
    const MembroClasse* x=membroDi(t,n);
    if (!x || x->metodo || x->tipoDa<0 || !x->mod || (x->locale && !nudo)) return false;
    m=*x;
    a.chiave=(q?q->nomeQ:qui0->nomeQ)+":"+x->origine+"."+n;
  }
  {
    InModulo g(m.mod);
    vector<TipoD> pila;
    a.d=valutaTipi(m.tipoDa,m.tipoA,pila) && pila.size()==1?pila[0]:tipoD(T_UNK);
    if (a.d.istArgs) a.d=tipoD(T_UNK);
  }
  portaTipo(a.d,m.mod,qui0);
  a.iniziale=m.iniziale; a.guardato=m.guardato;
  a.scrivibile=!m.costante && !m.guardato && !m.locale;
  return true;
}
static string dirDi(const string& p){
  size_t s=p.find_last_of("/\\");
  return s==string::npos?".":p.substr(0,s);
}
static bool esisteFile(const string& p){ ifstream f(p); return f.good(); }

// gli import e i nomi del modulo corrente (Modulo::importi, i nomi; non i moduli: caricaImportati)
static void leggiImportENomi(Modulo* m){
  for (int k=0;k<(int)prg.size();k++) {
    if (prg[k].code!=P_IMPORT && prg[k].code!=P_FROM) continue;
    // all'indietro: IMPORTID [IMPORTIDX...] per ogni nome, in ordine
    int quanti=(int)prg[k].n+(prg[k].code==P_FROM?1:0);
    vector<string> nomi;
    int j=k-1;
    vector<string> rov;
    while (j>=0 && (int)rov.size()<quanti) {
      string n;
      while (j>=0 && prg[j].code==P_IMPORTIDX) { n="."+prg[j].op+n; j--; }
      if (j<0 || prg[j].code!=P_IMPORTID) break;
      n=prg[j].op+n; j--;
      rov.push_back(n);
    }
    if ((int)rov.size()!=quanti) continue;
    nomi.assign(rov.rbegin(),rov.rend());
    m->importi[k]=nomi;
  }
  // i nomi del codice di modulo, fuori dai corpi
  for (int k=0;k<(int)prg.size();k++) {
    const Ins& x=prg[k];
    string n=primaParola(x.op);
    switch (x.code) {
      case P_FUNC: case P_PROC: case P_EVENT: case P_CLASS: case P_GENERIC_CLASS:
        m->dichiarati.insert(n);
        if (fineDi[k]>k) k=fineDi[k];
        break;
      case P_GENERIC_FUNC: {
        int g=funzioneGenerica(k);
        if (g>=0) { m->dichiarati.insert(primaParola(prg[g].op)); if (fineDi[g]>k) k=fineDi[g]; }
        break;
      }
      case P_WITH_TYPE: if (fineDi[k]>k) k=fineDi[k]; break;
      case P_VAR: case P_VAR_STORE: if (n.find('.')==string::npos) m->variabili.insert(n); break;
      case P_CONST: m->costanti.insert(n); break;
      case P_LOCAL: { istringstream is(x.op); string w; while (is >> w) m->locali.insert(w); break; }
      case P_SHARED: { istringstream is(x.op); string w; while (is >> w) m->condivise.insert(w); break; }     // change thread-a-turno
      case P_MODULE_LOCAL: m->interno=true; break;
      case P_TYPEDECL: case P_ENUM: m->dichiarati.insert(n); break;
      case P_IMPORT: {
        auto it=m->importi.find(k);
        if (it!=m->importi.end()) for (const string& q:it->second) {
          m->dichiarati.insert(q.substr(0,q.find('.')));
        }
        break;
      }
      case P_FROM: {
        auto it=m->importi.find(k);
        if (it!=m->importi.end()) for (size_t i=1;i<it->second.size();i++) m->daFrom.insert(it->second[i]);
        break;
      }
    }
  }
}

static int leggiPcd(const string& fn,string& versione);
static void eseguiModuloInSilenzio();
static Modulo* caricaModulo(Modulo* m,const string& q);
// legge i moduli che il modulo corrente n importa (non i nativi) e ne ricava simboli e nomi presi
static void caricaTimer();
static void collegaImport(Modulo* n){
  leggiImportENomi(n);
  // change modulo-time: import time con un LOADX Timer, o from time import Timer
  if (!theModuloTimer) for (auto& [k,nomi]:n->importi) {
    bool c=false;
    if (prg[k].code==P_FROM) c=nomi[0]=="time" && find(nomi.begin()+1,nomi.end(),"Timer")!=nomi.end();
    else if (nativiImportati.count("time")) for (const Ins& x:prg) c|=x.code==P_LOADX && x.op=="Timer";
    if (c) { caricaTimer(); break; }
  }
  for (auto& [k,nomi]:n->importi) {
    size_t fino=prg[k].code==P_FROM?1:nomi.size();
    for (size_t i=0;i<fino;i++) {
      if (moduliNativiBI.count(nomi[i]) || n->perNome.count(nomi[i])) continue;
      n->perNome[nomi[i]]=caricaModulo(n,nomi[i]);
    }
  }
  for (auto& [k,nomi]:n->importi) {
    if (prg[k].code==P_IMPORT) {
      for (const string& q2:nomi) if (n->perNome.count(q2)) {
        // una cartella con il nome di un modulo nativo (math.x) non si modella: i suoi nomi restano sconosciuti
        if (q2.find('.')!=string::npos && moduliNativiBI.count(q2.substr(0,q2.find('.')))) continue;
        importaIn(n,q2,n->perNome[q2]);
        // il simbolo di un modulo interno e' un nome local di chi lo importa (change moduli-locali)
        if (n->perNome[q2]->interno && q2.find('.')==string::npos) n->locali.insert(q2);
      }
    } else if (nomi[0]=="time" && theModuloTimer) {        // change modulo-time
      for (size_t i=1;i<nomi.size();i++) if (nomi[i]=="Timer") n->presi[nomi[i]]={theModuloTimer,nomi[i]};
    } else if (n->perNome.count(nomi[0]))
      for (size_t i=1;i<nomi.size();i++) n->presi[nomi[i]]={n->perNome[nomi[0]],nomi[i]};
  }
}
static void caricaTimer(){
  Modulo* n=new Modulo;
  moduliLetti["<time>"].reset(n);
  theModuloTimer=n;
  n->nomeQ="time";
  moduliPerNome["time"]=n;
  n->tab=new Tabelle;
  InModulo g(n);
  nomeModulo="time";
  string versione;
  struct caricando { caricando(){inCaricamento++;} ~caricando(){inCaricamento--;} } guardiaPrint;
  istringstream in(string((const char*)thePcodeTimer,sizeof(thePcodeTimer)-1));
  leggiPcd(in,versione);
  dividiInUnita();
  for (int j=0;j<(int)unita.size();j++) unitaPerNome[unita[j].nome]=j;
  for (auto& [c,t]:classiLette) tabellaClasse(c);
  eseguiModuloInSilenzio();
}
// il modulo importato da m con il nome puntato q: letto una volta per percorso, con i suoi import
static Modulo* caricaModulo(Modulo* m,const string& q){
  // come sys::loadModule nell'interprete (change cartella-lib)
  string completo=m->prefisso+q;
  if (m->radice==0 && completo==principale.nomeQ) return &principale;      // un import incrociato: in cache c'e' gia' il programma
  string pcd=dirDi(m->percorso)+"/"+ricerca::percorso(q,"");
  int rad=m->radice;
  if (!ricerca::presente(pcd)) {
    string altro;
    if (int r=ricerca::inRadici(q,radici,altro)) { rad=r; pcd=altro; completo=q; }
  }
  auto it=moduliLetti.find(pcd);
  // il nome completo prima del file, come nell'interprete: il file puo' essere gia' letto con un altro nome
  if (auto stesso=moduliPerNome.find(completo);it!=moduliLetti.end() && stesso!=moduliPerNome.end() && stesso->second!=it->second.get() &&
      stesso->second->radice!=rad && !ricerca::stessoFile(stesso->second->percorso,pcd)) {
    unique_ptr<Modulo>& u=moduliLetti[completo+" "+pcd];     // non e' un percorso: solo per tenerlo
    if (!u) {
      u.reset(new Modulo);
      u->nomeQ=completo; u->radice=rad; u->percorso=pcd; u->esito=4; u->tab=new Tabelle;
      u->errore="module "+completo+" is already loaded from "+stesso->second->percorso+", cannot load "+pcd;
    }
    return u.get();
  }
  if (it!=moduliLetti.end()) return it->second.get();
  string conflitto;
  if (!radici.empty()) {
    if (rad!=0 && ricerca::stessoFile(principale.percorso,pcd)) return &principale;
    for (auto& [p,l]:moduliLetti) if (l->radice!=rad && l->esito!=4 && ricerca::stessoFile(p,pcd)) return l.get();
    auto altro=moduliPerNome.find(completo);
    if (altro!=moduliPerNome.end() && altro->second->radice!=rad)
      conflitto="module "+completo+" is already loaded from "+altro->second->percorso+", cannot load "+pcd;
  }
  string base=pcd.substr(0,pcd.size()-4);
  Modulo* n=new Modulo;
  moduliLetti[pcd].reset(n);
  n->nomeQ=completo;
  n->radice=rad;
  n->percorso=pcd;
  if (!conflitto.empty()) { n->esito=4; n->errore=conflitto; n->tab=new Tabelle; return n; }
  size_t punto=completo.find_last_of('.');
  if (punto!=string::npos) n->prefisso=completo.substr(0,punto+1);
  moduliPerNome[n->nomeQ]=n;
  n->tab=new Tabelle;
  InModulo g(n);
  nomeModulo=n->nomeQ;
  string versione;
  struct caricando { caricando(){inCaricamento++;} ~caricando(){inCaricamento--;} } guardiaPrint;
  int r=leggiPcd(pcd,versione);
  if (r!=0) nomePrint=doneIgnoto=true;
  if (r==1) { n->esito=esisteFile(base+".cpl")?1:2; return n; }
  if (r!=0) { n->esito=3; prg.clear(); posLabel.clear(); saltiVerso.clear(); return n; }
  if (esisteFile(base+".cpl")) {
    error_code e1, e2;
    auto tp=filesystem::last_write_time(pcd,e1), tc=filesystem::last_write_time(base+".cpl",e2);
    if (!e1 && !e2 && tc>tp) fprintf(stderr,"verify: note: %s is older than %s.cpl\n",pcd.c_str(),base.c_str());
  }
  dividiInUnita();
  for (int j=0;j<(int)unita.size();j++) unitaPerNome[unita[j].nome]=j;
  for (auto& [c,t]:classiLette) tabellaClasse(c);
  eseguiModuloInSilenzio();
  return n;
}
// il codice di un modulo importato, in silenzio: i riassunti delle sue func, poi il codice di modulo
// per i tipi delle variabili e le costanti (restano: le usano le chiamate dagli altri moduli)
static void eseguiModuloInSilenzio(){
  size_t n0=obblighi.size();
  riassunti();
  {
    Esec e(make_shared<Ctx>(),false,nullptr);
    try { e.esegui(0,(int)prg.size()-1); } catch (Interrotto&) {}
  }
  obblighi.resize(n0);
}

// le domande =? del modulo (change elaborazione): non sono obblighi, non contano nel riepilogo
static void stampaDomande(){
  const char* stati[]={"open","outdated","ko","ask","ok"};
  int conti[5]={0,0,0,0,0}, riga=0;
  for (const Ins& x:prg) {
    if (x.code==P_LINE) riga=(int)x.n;
    if (x.code!=P_QUESTION) continue;
    istringstream is(x.op);
    string esito, scritta, calcolata, frase;
    is >> esito >> scritta >> calcolata;
    is.get();
    getline(is,frase);
    int q=4;
    if (esito=="open") q=0;
    else if (scritta!=calcolata) q=1;
    else if (esito=="ko") q=2;
    else if (esito=="ask") q=3;
    conti[q]++;
    if (q!=4 || tuttiOpzione) printf("%s:%d: question \"%s\" %s\n",nomeModulo.c_str(),riga,frase.c_str(),stati[q]);
  }
  if (conti[0]+conti[1]+conti[2]+conti[3]+conti[4]>0)
    printf("verify: questions: %d open, %d outdated, %d ko, %d ask, %d ok\n",conti[0],conti[1],conti[2],conti[3],conti[4]);
}

// change tipo-trovato-atteso: il tipo trovato fra i valori che non soddisfano l'obbligo (dove). nil si nomina solo da
// solo: un tipo senza ! lo comprende
static string scriviTrovato(const Obbligo& o,const string& dove,const Trovato& T,bool attributi){
  bool puo[4];
  for (int k=0;k<4;k++) {
    string m;
    puo[k]=T.tag[k]=="true" || (T.tag[k]!="false" && chiedi(o,eAnd(dove,T.tag[k]),m,false,attributi)!="unsat");
  }
  string r;
  auto metti=[&](const string& n){ r+=(r.empty()?"":"|")+n; };
  if (puo[3]) {
    string n=T.nome;
    if (!T.el.empty()) {
      vector<string> v;
      for (const Trovato& e:T.el) {
        string x=scriviTrovato(o,dove,e,attributi);
        if (x.empty()) x="any";
        if (T.tupla || find(v.begin(),v.end(),x)==v.end()) v.push_back(x);
      }
      if (!T.tupla && v.size()>1) v.erase(remove(v.begin(),v.end(),string("nil")),v.end());   // array[int] comprende nil
      for (const string& x:v) n+=(n.empty()?"":T.tupla?", ":"|")+x;
      n=T.prima+n+T.dopo;
    }
    if (n.empty()) return "any";
    if (puo[1]) metti("int");
    if (puo[2]) metti("bool");
    metti(n);
    return r;
  }
  if (puo[1]) metti("int");
  if (puo[2]) metti("bool");
  return r.empty() && puo[0]?"nil":r;
}
static void stampaTipi(const Obbligo& o,bool attributi){
  if (!o.trovato || o.atteso.empty()) return;
  string t=scriviTrovato(o,o.fisso!=-2?"true":eNot(o.ok),*o.trovato,attributi);
  if (!t.empty() && t!=o.atteso) printf("  found %s, expected %s\n",t.c_str(),o.atteso.c_str());
}

int main(int argc,char** argv){
  initpcodetxt();
  leggiFirme();
  // il controllo di sincronia con l'interprete (verify_test.sh): la tabella, una firma per riga
  if (getenv("VERIFY_FIRME")) {
    for (const FirmaBI& f:firmeBI) if (!f.testo.empty()) printf("%s %s <%s -- built-in>\n",f.cont.c_str(),f.nome.c_str(),f.testo.c_str());
    return 0;
  }
  const char* pos[1];
  cliScansione sc;
  vector<const char*> cartelle(argc);
  cartellePath={cartelle.data(),0};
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
  string manca;
  radici=ricerca::radici(argv[0],cartellePath.v,cartellePath.n,manca);
  if (!manca.empty()) { fprintf(stderr,"verify: path not found: %s\n",manca.c_str()); return 2; }
  string fn=pos[0];
  {
    size_t s=fn.find_last_of("/\\");
    string base=s==string::npos?fn:fn.substr(s+1);
    if (base.find('.')==string::npos) fn+=".pcd";
  }
  string versione;
  switch (leggiPcd(fn,versione)) {
    case 1: fprintf(stderr,"verify: cannot open p-code file: %s\n",fn.c_str()); return 2;
    case 2: fprintf(stderr,"verify: %s: p-code version %s, expected " PCODE_VERSIONE "\n",fn.c_str(),versione.c_str()); return 2;
    case 3: fprintf(stderr,"verify: %s is not cpl2 p-code\n",fn.c_str()); return 2;
    case 4: fprintf(stderr,"verify: %s has errors\n",fn.c_str()); return 2;
    case 5: fprintf(stderr,"verify: %s: compiled when 'import a.b' defined 'b' instead of 'a.b': recompile the source\n",fn.c_str()); return 2;
  }
  solver=solverOpzione?solverOpzione:"z3";
  if (!trovaSolver(solver)) { fprintf(stderr,"verify: solver not found: %s\n",solver.c_str()); return 2; }
  nomeModulo=nomeModuloDi(fn);
  principale.tab=new Tabelle;
  principale.percorso=fn;
  principale.nomeQ=nomeModulo;
  moduliPerNome[nomeModulo]=&principale;

  dirTemp=creaDirTemp();
  if (dirTemp.empty()) { fprintf(stderr,"verify: cannot create a temporary directory\n"); return 2; }

  dividiInUnita();
  for (int j=0;j<(int)unita.size();j++) unitaPerNome[unita[j].nome]=j;
  if (getenv("VERIFY_UNITA"))
    for (auto& [pp,mm]:moduliLetti)
      fprintf(stderr,"module %s: %s%s\n",mm->nomeQ.c_str(),pp.c_str(),
              mm->esito==0?"":mm->esito==1?" (no .pcd, .cpl present)":mm->esito==2?" (missing)":mm->esito==4?" (name already used)":" (errors)");
  for (auto& [n,c]:classiLette) tabellaClasse(n);
  funzioniPure();
  leggiDelModulo();
  if (getenv("VERIFY_UNITA")) {
    // change vincoli-verify: i template con i loro vincoli (? un vincolo che verify non sa valutare)
    for (auto& [n,t]:templateModulo) {
      fprintf(stderr,"template %s %s",t.genere==3?"class":t.genere==2?"func":"proc",n.c_str());
      for (size_t i=0;i<t.par.size();i++) {
        fprintf(stderr," %s%s",t.par[i].c_str(),t.valore[i]?"=":"");
        for (const TipoS& v:t.vincoli[i]) { string x=stampaTipoV(v); fprintf(stderr,"<%s>",x.empty()?"?":x.c_str()); }
      }
      fprintf(stderr,"\n");
    }
    for (const Legge& L:leggiUsabili) fprintf(stderr,"law %s: used (%d patterns)\n",L.nome.c_str(),(int)L.schemi.size());
    for (const auto& [n,m]:leggiEscluse) fprintf(stderr,"law %s: not used: %s\n",n.c_str(),m.c_str());
    for (const Unita& u:unita)
      fprintf(stderr,"%s %s [%d,%d) testa [%d,%d) coda [%d,%d)%s\n",u.func?"func":"proc",u.nome.c_str(),
              u.inizio,u.fine+1,u.corpo,u.testaFine,u.codaInizio,u.fine,u.codaOk?"":" (coda non usabile)");
    for (auto& [n,t]:tabClassi) {
      fprintf(stderr,"class %s%s:",n.c_str(),t.incerto?" (incerta)":"");
      for (const MembroClasse& m:t.layout)
        fprintf(stderr," %s%s%s%s%s",m.nome.c_str(),m.metodo?(m.genere==1?"()":"():"):"",m.pura?" pure":"",
                m.generico?" generic":"",m.origine!=n?(" <"+m.origine).c_str():"");
      // change attributi-verify: gli attributi tipizzati ([tipo] = valore iniziale, = codice se esegue
      // codice, guarded) e gli invarianti della gerarchia
      for (const MembroClasse& m:t.layout) if (!m.metodo && m.tipoDa>=0) {
        string d;
        for (int j=m.tipoDa;j<m.tipoA;j++) if (prg[j].code!=P_LINE) d+=(d.empty()?"":" ")+string(pcodetxt[prg[j].code]);
        fprintf(stderr," %s[%s]%s%s",m.nome.c_str(),d.c_str(),m.iniziale?(m.inizialeCodice?" = codice":" ="):"",m.guardato?" guarded":"");
      }
      if (gerarchiaInvarianti(n)) {
        // change invarianti-classe-verify: l'elenco nell'ordine dell'interprete, o ? se non noto
        vector<pair<string,int>> inv;
        if (!invariantiGerarchia(n,inv)) fprintf(stderr," invariants ?");
        else { fprintf(stderr," invariants"); for (auto& [c,k]:inv) fprintf(stderr," %s.%d",c.c_str(),k); }
      }
      // change stati-verify: gli stati propri (k<genitore Nome) e il k dei membri protetti
      if (auto cl=classiLette.find(n); cl!=classiLette.end())
        for (auto& [k,sd]:cl->second.stati) fprintf(stderr," with%d<%d%s%s",k,sd.genitore,sd.nome.empty()?"":" ",sd.nome.c_str());
      for (const MembroClasse& m:t.layout)
        if (m.statoK>0 || m.guardiaK>0) fprintf(stderr," %s@%d",m.nome.c_str(),m.statoK>0?m.statoK:m.guardiaK);
      if (!t.bloccati.empty()) { fprintf(stderr," blocked"); for (auto& [b,c]:t.bloccati) fprintf(stderr," %s<%s",b.c_str(),c.c_str()); }
      fprintf(stderr,"\n");
      if (!t.errore.empty()) fprintf(stderr,"  %s\n",t.errore.c_str());
    }
  }
  // l'obbligo class di ogni classe del modulo: deciso dalla tabella, senza solver
  for (auto& [n,t]:tabClassi) {
    Obbligo o;
    o.riga=t.riga; o.seq=-1; o.nome="class "+n; o.ok="true"; o.cattivo="false"; o.negato=true;
    o.pc="true"; o.approx=false; o.ctx=make_shared<Ctx>();
    o.fisso=!t.errore.empty()?0:t.incerto?-1:1;
    o.errore=t.errore;
    // change redef-e-liskov: i confronti fra tipi, nell'ordine dell'interprete
    string msg;
    int r=controllaTipiClasse(n,t,msg);
    if (r==0) { o.fisso=0; o.errore=msg; }
    else if (r<0 && o.fisso==1) o.fisso=-1;
    obblighi.push_back(o);
  }

  riassunti();
  inVerifica=true;
  if (effettiOpzione) {       // change reads-modifies
    stampaEffettiCalcolati();
    error_code e;
    filesystem::remove_all(dirTemp,e);
    return 0;
  }
  obblighiEffetti();
  obblighiAccessori();
  raccogliTipi=tipiOpzione;

  // il codice di modulo per primo: registra i tipi delle variabili del modulo
  {
    Esec e(make_shared<Ctx>(),false,nullptr);
    try { e.esegui(0,(int)prg.size()-1); }
    catch (Interrotto& i) {
      e.obbligo("unsupported "+i.motivo,"false","false",false,true);
    }
    istanziaLeggi(e.ctx);
  }
  for (Unita& u:unita) {
    Esec e(make_shared<Ctx>(),true,&u);
    if (!u.ok) {
      e.riga=0;
      for (int k=u.inizio;k>=0;k--) if (prg[k].code==P_LINE) { e.riga=(int)prg[k].n; break; }
      e.obbligo("unsupported parameters","false","false",false,true);
      continue;
    }
    preparaUnita(e,u);
    try {
      e.apriPromesse();
      e.apriOsservati();
      e.eseguiUnita();
      e.risultatoAllaFine();
      e.chiudiPromesse();
      e.chiudiOsservati();
      e.valoriAllaFine();
      e.invarianteAllaFine();
    }
    catch (Interrotto& i) {
      e.obbligo("unsupported "+i.motivo,"false","false",false,true);
    }
    istanziaLeggi(e.ctx);
  }
  obblighiOsservatori();            // change eventi: il modulo e' gia' stato eseguito, i tipi delle variabili si sanno

  if (tipiOpzione) {
    for (auto& [c,t]:tipiDedotti) {
      int riga=0;
      for (int k=c.first;k>=0 && riga==0;k--) if (prg[k].code==P_LINE) riga=(int)prg[k].n;
      printf("%s:%d: type of %s: %s\n",nomeModulo.c_str(),riga,c.second.c_str(),t.size()==1 && !t.begin()->empty()?t.begin()->c_str():"unknown");
    }
    for (auto& [riga,n]:nonAdatti) printf("%s:%d: type of %s: mismatch\n",nomeModulo.c_str(),riga,n.c_str());
    error_code e;
    filesystem::remove_all(dirTemp,e);
    return 0;
  }

  stable_sort(obblighi.begin(),obblighi.end(),[](const Obbligo& a,const Obbligo& b){
    return a.riga!=b.riga?a.riga<b.riga:a.seq<b.seq;
  });
  int dimostrati=0, confutati=0, aperti=0, conLeggi=0, conAttr=0, conCont=0, conOss=0;
  for (size_t io=0;io<obblighi.size();io++) {
    const Obbligo& o=obblighi[io];
    string mod1, mod2;
    if (o.fisso!=-2) {
      const char* g=o.fisso==1?"proved":o.fisso==0?"refuted":"not proved";
      if (o.fisso==1) dimostrati++; else if (o.fisso==0) confutati++; else aperti++;
      if (o.fisso!=1 || tuttiOpzione) printf("%s:%d: %s %s\n",nomeModulo.c_str(),o.riga,o.nome.c_str(),g);
      if (o.fisso==0) printf("  error: %s\n",o.errore.c_str());
      if (o.fisso==-1 && !o.errore.empty()) printf("  reason: %s\n",o.errore.c_str());   // change reads-modifies
      if (o.fisso!=1) stampaTipi(o,false);
      continue;
    }
    // change redef-e-liskov: i motivi delle classi derivate note, dimostrati o no
    string motivi;
    size_t jo=io+(o.motivo.empty()?1:0);
    for (;o.gruppo>0 && jo<obblighi.size() && obblighi[jo].gruppo==o.gruppo && !obblighi[jo].motivo.empty();jo++) {
      const Obbligo& x=obblighi[jo];
      string mx;
      bool ax=!x.ctx->ipotesiAttributi.empty();
      if (chiedi(x,eNot(x.ok),mx)=="unsat" || (ax && chiedi(x,eNot(x.ok),mx,false,true)=="unsat")) continue;
      motivi+=(motivi.empty()?"":", ")+x.motivo;
    }
    if (o.gruppo>0) io=max(io,jo-1);
    if (!o.motivo.empty()) {
      if (motivi.empty()) continue;
      aperti++;
      printf("%s:%d: %s not proved\n  reason: %s\n",nomeModulo.c_str(),o.riga,o.nome.c_str(),motivi.c_str());
      continue;
    }
    string esito=o.ipotesiC?"sat":chiedi(o,eNot(o.ok),mod1);
    string giudizio, cex;
    bool possibile=false;
    // change attributi-verify: un'unita' con ipotesi sugli attributi (non nil) le usa, dopo la query
    // senza ipotesi, anche per confutare: un controesempio rispetta le ipotesi
    bool A=!o.ctx->ipotesiAttributi.empty();
    if (esito=="sat" && A && !o.ipotesiC) {
      string ea=chiedi(o,eNot(o.ok),mod2,false,true);
      if (ea=="unsat") { giudizio="proved assuming attributes"; esito=""; }
      else { esito=ea; mod1=mod2; }
    }
    if (!giudizio.empty()) {}
    else if (esito=="unsat") giudizio="proved";
    else if (esito=="sat" && !o.approx) {
      if (o.negato) { giudizio="refuted"; cex=mod1; }
      else if (o.cattivo!="false" && chiedi(o,o.cattivo,mod2,false,A)=="sat") { giudizio="refuted"; cex=mod2; }
      else { giudizio="not proved"; cex=mod1; possibile=true; }
    } else {
      giudizio="not proved";
      if (esito=="sat") { cex=mod1; possibile=true; }
    }
    // non dimostrato: con le ipotesi di legge (change leggi-in-verify), poi con leggi e attributi
    // (un controesempio, se c'e', e' allora uno che rispetta le ipotesi)
    if (giudizio=="not proved" && !o.ctx->leggi.empty() && !o.ipotesiC) {
      string e2=chiedi(o,eNot(o.ok),mod2,true);
      if (e2=="unsat") { giudizio="proved assuming laws"; cex.clear(); possibile=false; }
      else if (A) {
        string e3=chiedi(o,eNot(o.ok),mod2,true,true);
        if (e3=="unsat") { giudizio="proved assuming laws and attributes"; cex.clear(); possibile=false; }
        else if (e3=="sat") { cex=mod2; possibile=true; }
      }
      else if (e2=="sat") { cex=mod2; possibile=true; }
    }
    // change contenitori-verify: le ipotesi sui contenitori (un marchio dichiarato, un valore non
    // congelato), da sole e poi con le altre dell'unita'. Solo per un obbligo che ne ha una: ogni
    // ipotesi e' un booleano libero che compare solo nel suo obbligo (assunta dopo, non vincola
    // niente), quindi non aiuta gli altri
    if (giudizio=="not proved" && o.ipotesiC) {
      bool L=!o.ctx->leggi.empty();
      string e4=chiedi(o,eNot(o.ok),mod2,false,false,true);
      if (e4=="unsat") { giudizio="proved assuming containers"; cex.clear(); possibile=false; }
      else if (e4=="sat" && o.ipotesiC && !L && !A) { cex=mod2; possibile=true; }
      else if (L || A) {
        string e5=chiedi(o,eNot(o.ok),mod2,L,A,true);
        if (e5=="unsat") {
          giudizio=string("proved assuming ")+(L?"laws, ":"")+(A?"attributes, ":"")+"containers";
          size_t v=giudizio.rfind(", ");
          giudizio.replace(v,2," and ");
          cex.clear(); possibile=false;
        }
        else if (e5=="sat" && o.ipotesiC) { cex=mod2; possibile=true; }
      }
    }
    // change eventi: un osservatore letto non mantiene il suo evento; prima da sola, poi con le altre ipotesi
    if (giudizio=="not proved" && !o.ctx->ipotesiOsservatori.empty()) {
      bool L=!o.ctx->leggi.empty();
      string e6=chiedi(o,eNot(o.ok),mod2,false,false,o.ipotesiC,true);
      if (e6=="unsat") giudizio=o.ipotesiC?"proved assuming containers and observers":"proved assuming observers";
      else if ((L || A) && chiedi(o,eNot(o.ok),mod2,L,A,o.ipotesiC,true)=="unsat") {
        vector<string> nomi;
        if (L) nomi.push_back("laws");
        if (A) nomi.push_back("attributes");
        if (o.ipotesiC) nomi.push_back("containers");
        giudizio="proved assuming "+nomi[0];
        for (size_t j=1;j<nomi.size();j++) giudizio+=", "+nomi[j];
        giudizio+=" and observers";
      }
      if (giudizio!="not proved") { cex.clear(); possibile=false; }
    }
    if (giudizio=="not proved" && o.sempre && possibile && chiedi(o,o.ok,mod2,false,A)=="unsat") { giudizio="refuted"; possibile=false; }
    if (!motivi.empty() && giudizio!="refuted") { giudizio="not proved"; cex.clear(); }
    bool dimostrato=giudizio.compare(0,6,"proved")==0;
    if (dimostrato) {
      dimostrati++;
      if (giudizio.find("laws")!=string::npos) conLeggi++;
      if (giudizio.find("attributes")!=string::npos) conAttr++;
      if (giudizio.find("containers")!=string::npos) conCont++;
      if (giudizio.find("observers")!=string::npos) conOss++;
    }
    else if (giudizio=="refuted") confutati++;
    else aperti++;
    if (!dimostrato || tuttiOpzione) {
      printf("%s:%d: %s %s\n",nomeModulo.c_str(),o.riga,o.nome.c_str(),giudizio.c_str());
      if (!dimostrato && motivi.empty()) stampaTipi(o,A);
      if (!cex.empty()) printf("  %scounterexample: %s\n",possibile?"possible ":"",cex.c_str());
      if (!motivi.empty() && giudizio!="refuted") printf("  reason: %s\n",motivi.c_str());
    }
  }
  string leggiUsate;
  if (conLeggi>0) leggiUsate=to_string(conLeggi)+" assuming laws";
  if (conAttr>0) leggiUsate+=(leggiUsate.empty()?"":", ")+to_string(conAttr)+" assuming attributes";
  if (conCont>0) leggiUsate+=(leggiUsate.empty()?"":", ")+to_string(conCont)+" assuming containers";
  if (conOss>0) leggiUsate+=(leggiUsate.empty()?"":", ")+to_string(conOss)+" assuming observers";
  if (!leggiUsate.empty()) leggiUsate=" ("+leggiUsate+")";
  stampaDomande();
  printf("verify: %d proved%s, %d refuted, %d not proved\n",dimostrati,leggiUsate.c_str(),confutati,aperti);
  error_code e;
  filesystem::remove_all(dirTemp,e);
  return confutati>0?1:0;
}
