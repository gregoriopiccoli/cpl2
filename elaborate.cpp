// elaborate: svolge i -? ed esamina i =? di un sorgente cpl2 con un assistente esterno (change elaborazione).
//
//   ./cpl2-elaborate prog.cpl            riscrive prog.cpl: -? diventa codice sotto un =?, =? riceve prove ed esito
//
// L'assistente e' un comando scelto dall'utente: riceve la richiesta su stdin e risponde su stdout con pezzi di
// testo. Non scrive file: le voci le controlla e le mette al loro posto questo programma, quindi l'esame di un =?
// non puo' cambiare le istruzioni. Tutto si prova in una cartella temporanea (compiler, verify, interpreter -l);
// il sorgente si scrive una volta sola, alla fine. Le istruzioni per l'assistente sono in docs/elaborazione in
// cpl2.md. Il compilatore, verify e l'interprete sono quelli accanto a elaborate.

#include <algorithm>
#include <chrono>
#include <climits>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <thread>
#include <vector>
#include "pcodes.h"
#include "cli.c"
#include "ricerca.cpp"
#include "jit.cpp"
#ifndef _WIN32
#include <fcntl.h>
#include <signal.h>
#include <sys/resource.h>
#include <unistd.h>
#endif
using namespace std;
namespace fs=std::filesystem;

static const int TENTATIVI=3;
static const int SECONDI=10;

static int elencaOpzione,tipiOpzione,effettiOpzione,codiceOpzione,provaOpzione,runOpzione,helpOpzione;
static cliLista cartellePath;              // change cartella-lib
static const char *rigaOpzione,*assistenteOpzione,*rispostaOpzione;
static const cliOpzione tabOpzioni[]={
  {"list",0,nullptr,"list the marks and write nothing",CLI_OPZIONE,&elencaOpzione},
  {"line",0,nullptr,"<n>: only the mark on line n, whatever its verdict",CLI_VALORE,&rigaOpzione},
  {"types",0,nullptr,"only replace the type ? of the variables with the type of their value (no assistant)",CLI_OPZIONE,&tipiOpzione},
  {"effects",0,nullptr,"only fill the lists reads ? and modifies ? of the functions (no assistant)",CLI_OPZIONE,&effettiOpzione},
  {"dry-run",0,nullptr,"print the resulting source, do not write it",CLI_OPZIONE,&provaOpzione},
  {"assistant",0,nullptr,"<command>: reads a request on stdin, answers on stdout (default: CPL2_ASSISTANT)",CLI_VALORE,&assistenteOpzione},
  {"answer",0,nullptr,"<file>: with --line, use the answer in this file (-: stdin) instead of an assistant",CLI_VALORE,&rispostaOpzione},
  {"code",0,nullptr,"with --line, print the code a =? is about, without the question and the comments",CLI_OPZIONE,&codiceOpzione},
  {"run",0,nullptr,"run laws and tests even if the program uses the module file",CLI_OPZIONE,&runOpzione},
  {"path",'p',nullptr,"<folder>: search it too for the imported modules, before lib (can be repeated)",CLI_LISTA,&cartellePath},
  {"help",'h',nullptr,"print this help",CLI_OPZIONE,&helpOpzione},
};
static const int nOpzioni=sizeof(tabOpzioni)/sizeof(tabOpzioni[0]);

static void uso(FILE* f){
  fprintf(f,"usage: cpl2-elaborate [options] <source>\n"
            "writes the code asked by -? \"...\", answers the questions =? \"...\", deduces the types ? and fills reads ? and modifies ? of a cpl2 source\n");
  for (const cliOpzione& o:tabOpzioni) {
    string n=string("--")+o.lungo+(o.corto?string(", -")+o.corto:"");
    fprintf(f,"  %-14s %s\n",n.c_str(),o.descrizione);
  }
}

// --- il sorgente: token, istruzioni, unita' (func, proc, begin) ---------------------------------

struct Tok { string s; char k; int r=0,c=0; };   // r, c: la riga (da 1) e il byte da cui comincia; k: 'i' nome o parola, 's' stringa, 'n' numero, '#' data o impronta, 'p' segno
struct Ist {                              // un'istruzione, dalla riga r0 alla riga r1
  vector<Tok> t;
  int r0=0,r1=0,unita=0,prof=0;
  bool sola=true;                         // nessun'altra istruzione sulle sue righe
};
struct Unita {
  char tipo;                              // 'M' modulo, 'f' func, 'p' proc, 'b' begin, 'l' legge, 'c' classe
  string nome;                            // C.m per un metodo
  bool metodo=false;
  int r0=0,r1=0,fine=0,padre=0,prof=0;    // righe della testata, dell'end; profondita' dei blocchi nel corpo
  bool freccia=false;                     // testata con >>
};
struct Testo {
  vector<string> righe;                   // senza fine riga
  vector<string> senzaCommenti;
  vector<Ist> ist;
  vector<Unita> unita;
  string errore;                          // stringa o commento non chiusi, blocchi sbilanciati
};

static bool lettera(char c){return isalnum((unsigned char)c) || c=='_' || (c&0x80);}

static Testo analizza(const vector<string>& righe){
  Testo T;
  T.righe=righe;
  bool commento=false;
  int parentesi=0;
  Ist x;
  vector<Ist> grezze;
  auto chiudi=[&]{ if (!x.t.empty()) grezze.push_back(x); x=Ist(); parentesi=0; };
  for (int r=1;r<=(int)righe.size();r++) {
    const string& s=righe[r-1];
    string pulita;
    size_t i=0;
    bool continua=false;                  // la riga finisce con '\' (change continuazione-riga)
    auto metti=[&](const string& t,char k){ if (x.t.empty()) x.r0=r; x.r1=r; x.t.push_back({t,k,r,(int)i}); };
    while (i<s.size()) {
      if (commento) {
        size_t p=s.find("*/",i);
        if (p==string::npos) break;
        commento=false; i=p+2; continue;
      }
      char c=s[i];
      if (c==' ' || c=='\t' || c=='\r') { pulita+=c; i++; continue; }
      if (s.compare(i,2,"/*")==0) { commento=true; i+=2; continue; }
      if (s.compare(i,2,"--")==0 || s.compare(i,2,"//")==0) break;
      if (c=='\\') { pulita+=c; i++; continua=true; continue; }   // altrove che in fondo e' un errore del compilatore
      size_t a=i;
      if (c=='"' || c=='\'') {
        size_t p=s.find(c,i+1);
        if (p==string::npos) { if (T.errore.empty()) T.errore="unterminated string"; p=s.size()-1; }
        metti(s.substr(i+1,p>i?p-i-1:0),'s'); i=p+1;
      } else if (c=='#') {
        bool domanda=!x.t.empty() && x.t[0].s=="=?";
        size_t p=i+1;
        if (domanda) while (p<s.size() && lettera(s[p])) p++;
        else { while (p<s.size() && s[p]!='#') p++; if (p<s.size()) p++; }
        metti(s.substr(i,p-i),'#'); i=p;
      } else if (isdigit((unsigned char)c)) {
        size_t p=i;
        while (p<s.size() && (isdigit((unsigned char)s[p]) || s[p]=='_' || (s[p]=='.' && s.compare(p,3,"...")!=0))) p++;
        metti(s.substr(i,p-i),'n'); i=p;
      } else if (lettera(c)) {
        size_t p=i;
        while (p<s.size() && lettera(s[p])) p++;
        metti(s.substr(i,p-i),'i'); i=p;
      } else if (c==';') { pulita+=c; i++; if (parentesi==0) chiudi(); continue; }
      else {
        static const char* doppi[]={"...",">>",">=","<=",":=","<>","->"};
        string t(1,c);
        for (const char* d:doppi) if (s.compare(i,strlen(d),d)==0) { t=d; break; }
        if (x.t.empty() && s.compare(i,2,"=?")==0) t="=?";
        if (x.t.empty() && s.compare(i,2,"??")==0) t="??";
        metti(t,'p');
        if (t=="(" || t=="[" || t=="{") parentesi++;
        if ((t==")" || t=="]" || t=="}") && parentesi>0) parentesi--;
        i+=t.size();
      }
      pulita+=s.substr(a,i-a);
    }
    T.senzaCommenti.push_back(pulita);
    if (parentesi==0 && !continua) chiudi();
  }
  if (parentesi>0 && T.errore.empty()) T.errore="a bracket is not closed";
  chiudi();
  if (commento && T.errore.empty()) T.errore="a comment is not closed";

  // istruzioni e blocchi, come tracciaBlocchi del compilatore
  struct Blocco { string parola; int unita; string classe; };
  vector<Blocco> pila;
  T.unita.push_back({'M',""});
  T.unita[0].fine=(int)righe.size();
  auto corrente=[&]{ for (int k=(int)pila.size()-1;k>=0;k--) if (pila[k].unita>0) return pila[k].unita; return 0; };
  auto apriUnita=[&](char tipo,const string& nome,bool metodo,const Ist& q){
    Unita u{tipo,nome};
    u.metodo=metodo; u.r0=q.r0; u.r1=q.r1; u.fine=0; u.padre=corrente(); u.prof=(int)pila.size()+1;
    int liv=0;
    for (const Tok& t:q.t) { if (t.k!='p') continue; if (strchr("([{",t.s[0])) liv++; if (strchr(")]}",t.s[0])) liv--; if (liv==0 && t.s==">>") u.freccia=true; }
    T.unita.push_back(u);
    return (int)T.unita.size()-1;
  };
  for (size_t n=0;n<grezze.size();n++) {
    Ist q=grezze[n];
    if (n>0 && grezze[n-1].r1>=q.r0) q.sola=false;
    if (n+1<grezze.size() && grezze[n+1].r0<=q.r1) q.sola=false;
    string p=q.t[0].k=='s'?"":q.t[0].s;
    if (p=="end" || p=="until") {
      if (pila.empty()) { if (T.errore.empty()) T.errore="an 'end' without its block"; }
      else { if (pila.back().unita>0) T.unita[pila.back().unita].fine=q.r1; pila.pop_back(); }
      q.unita=corrente(); q.prof=(int)pila.size();
      T.ist.push_back(q);
      continue;
    }
    q.unita=corrente(); q.prof=(int)pila.size();
    T.ist.push_back(q);
    bool inClasse=!pila.empty() && (pila.back().parola=="class" || pila.back().parola=="with");
    string classe=inClasse?pila.back().classe:"";
    if (p=="if" || p=="for" || p=="while" || p=="switch" || p=="try" || p=="repeat" || (p=="with" && inClasse) ||
        (p=="own" && q.t.size()>1 && q.t[1].k=='i'))         // change thread-a-turno
      pila.push_back({p,0,classe});
    else if (p=="class") {
      string nome; int liv=0;
      for (size_t k=1;k<q.t.size() && nome.empty();k++) {
        if (q.t[k].s=="[") liv++; else if (q.t[k].s=="]") liv--; else if (liv==0 && q.t[k].k=='i') nome=q.t[k].s;
      }
      int u=apriUnita('c',nome,false,q);
      pila.push_back({p,u,nome});
    }
    else if (p=="begin") { int u=apriUnita('b',"",false,q); pila.push_back({p,u,""}); }
    else if (p=="func" || p=="proc" || (p=="..." && q.t.size()>1)) {
      bool ripresa=p=="...";
      if (ripresa) p=q.t[1].s;
      string nome; int liv=0; bool corpo=true;
      for (size_t k=1;k<q.t.size();k++) {
        const string& s=q.t[k].k=='s'?"":q.t[k].s;
        if (s=="(" || s=="[" || s=="{") { if (liv==0 && s=="(" && nome.empty() && q.t[k-1].k=='i' && k>1) nome=q.t[k-1].s; liv++; }
        else if (s==")" || s=="]" || s=="}") liv--;
        else if (liv==0 && s=="abstract") corpo=false;
        else if (liv==0 && s=="native" && !(k+1<q.t.size() && q.t[k+1].s=="auto")) corpo=false;
        else if (liv==0 && s=="..." && k+1==q.t.size()) corpo=false;
      }
      if (ripresa) { nome=""; for (size_t k=2;k<q.t.size();k++) nome+=q.t[k].s; corpo=true; }
      else if (inClasse) nome=classe+"."+nome;
      if (corpo) { int u=apriUnita(p=="func"?'f':'p',nome,nome.find('.')!=string::npos,q); pila.push_back({p,u,""}); }
    }
    else if (p=="law") {
      size_t k=0; int liv=0;
      while (k<q.t.size() && q.t[k].s!="(") k++;
      for (;k<q.t.size();k++) { if (q.t[k].s=="(") liv++; if (q.t[k].s==")" && --liv==0) break; }
      if (k+1==q.t.size()) { int u=apriUnita('l',"",false,q); pila.push_back({p,u,""}); }
    }
  }
  if (!pila.empty() && T.errore.empty()) T.errore="'"+pila.back().parola+"' has no matching 'end'";
  return T;
}
static string prima(const Ist& q){return q.t[0].k=='s'?"":q.t[0].s;}
// i metodi della classe c (indice in unita), anche quelli con il corpo separato, "... proc C.m"
static bool metodoDi(const Testo& T,int c,const Unita& m){
  return (m.tipo=='f' || m.tipo=='p') && (m.padre==c || (m.metodo && m.padre==0 && m.nome.compare(0,T.unita[c].nome.size()+1,T.unita[c].nome+".")==0));
}
// la riga fa parte del codice dell'unita' (di una classe, anche i corpi separati)
static bool rigaDi(const Testo& T,int iu,int r){
  const Unita& u=T.unita[iu];
  if (r>=u.r0 && r<=u.fine) return true;
  if (u.tipo=='c') for (const Unita& m:T.unita) if (metodoDi(T,iu,m) && r>=m.r0 && r<=m.fine) return true;
  return false;
}

// --- file e processi ----------------------------------------------------------------------------

static bool leggiFile(const fs::path& p,string& s){
  ifstream f(p,ios::binary);
  if (!f) return false;
  stringstream b; b<<f.rdbuf(); s=b.str();
  return true;
}
static bool scriviFile(const fs::path& p,const string& s){
  ofstream f(p,ios::binary);
  f<<s; f.close();
  return bool(f);
}
static vector<string> dividi(const string& s){
  vector<string> v; string r;
  for (char c:s) { if (c=='\n') { if (!r.empty() && r.back()=='\r') r.pop_back(); v.push_back(r); r.clear(); } else r+=c; }
  if (!r.empty()) v.push_back(r);
  return v;
}
static string unisci(const vector<string>& v,const string& aCapo="\n"){string s; for (const string& r:v) s+=r+aCapo; return s;}
static string rifila(const string& s){
  size_t a=s.find_first_not_of(" \t\r\n"), b=s.find_last_not_of(" \t\r\n");
  return a==string::npos?"":s.substr(a,b-a+1);
}
static string rientro(const string& s){size_t a=s.find_first_not_of(" \t"); return s.substr(0,a==string::npos?s.size():a);}

static fs::path radice,lavoro;            // gli strumenti; la cartella temporanea
struct Pulizia { ~Pulizia(){ error_code e; if (!lavoro.empty()) fs::remove_all(lavoro,e); } };
static string strumento(const char* n){
#ifdef _WIN32
  return jitQuota((radice/(string(n)+".exe")).string());
#else
  return jitQuota((radice/n).string());
#endif
}
// lancia un comando della shell; secondi 0: senza limite. Ritorna il codice d'uscita, -1 non partito o ucciso, -2 tempo scaduto
static int lancia(string cmd,const fs::path& dir,const fs::path& in,const fs::path& out,const fs::path& err,int secondi){
  if (!in.empty()) cmd="("+cmd+") < "+jitQuota(in.string()); else cmd="("+cmd+")";
  if (!out.empty()) cmd+=" > "+jitQuota(out.string());
  if (!err.empty()) cmd+=" 2> "+jitQuota(err.string());
  fflush(nullptr);
#ifdef _WIN32
  if (!dir.empty()) cmd="cd /d "+jitQuota(dir.string())+" && "+cmd;
  return system(("\""+cmd+"\"").c_str());            // senza limite di tempo
#else
  pid_t p=fork();
  if (p<0) return -1;
  if (p==0) {
    if (secondi>0) {
      setpgid(0,0);
      rlimit l{(rlim_t)2<<30,(rlim_t)2<<30}, f{(rlim_t)10<<20,(rlim_t)10<<20};   // 2 GB di memoria, 10 MB per file
      setrlimit(RLIMIT_AS,&l); setrlimit(RLIMIT_FSIZE,&f);
    }
    if (!dir.empty() && chdir(dir.c_str())!=0) _exit(127);
    execl("/bin/sh","sh","-c",cmd.c_str(),(char*)nullptr);
    _exit(127);
  }
  int st=0;
  if (secondi<=0) { while (waitpid(p,&st,0)<0 && errno==EINTR) {} }
  else {
    auto fine=chrono::steady_clock::now()+chrono::seconds(secondi);
    while (waitpid(p,&st,WNOHANG)==0) {
      if (chrono::steady_clock::now()>fine) { kill(-p,SIGKILL); kill(p,SIGKILL); waitpid(p,&st,0); return -2; }
      this_thread::sleep_for(chrono::milliseconds(20));
    }
    kill(-p,SIGKILL);                                 // un figlio rimasto in giro
  }
  return WIFEXITED(st)?WEXITSTATUS(st):-1;
#endif
}

// --- il programma nella cartella temporanea -----------------------------------------------------

static string nomeBase;                   // prog
static const char* usaFile;               // il modulo nativo pericoloso (file, socket, ipc, zip, os) che il programma o un modulo importato importa

static bool haPcode(const string& pcd,int codice,const string& op){return pcd.find("\n"+string(1,(char)(codice+31))+op+"\n")!=string::npos;}
static void cercaPericolosi(const string& pcd){
  for (const char* m:{"file","socket","ipc","zip","os","term"}) if (usaFile==nullptr && haPcode(pcd,P_IMPORTID,m)) usaFile=m;
}

// change cartella-lib: i moduli di --path e di lib non si copiano, verify e l'interprete li trovano da soli. Si guarda che cosa
// importano, leggendo i nomi nel p-code
static vector<string> radici;
static void guardaLibreria(const string& pcd,set<string>& visti){
  string s;
  if (!visti.insert("="+pcd).second || !leggiFile(pcd,s)) return;
  cercaPericolosi(s);
  vector<string> nomi;
  for (const string& r:dividi(s)) {
    if (r.empty()) continue;
    if ((unsigned char)r[0]==P_IMPORTID+31) nomi.push_back(r.substr(1));
    else if ((unsigned char)r[0]==P_IMPORTIDX+31 && !nomi.empty()) nomi.back()+="."+r.substr(1);
  }
  for (const string& n:nomi) {                         // anche i nomi presi da un from: non sono file, non si trovano
    string f=ricerca::percorso(n,ricerca::cartellaDi(pcd));
    if (ricerca::presente(f) || ricerca::inRadici(n,radici,f)) guardaLibreria(f,visti);
  }
}
static string opzioniPath(){
  string r;
  for (int i=0;i<cartellePath.n;i++) r+=" --path "+jitQuota(radici[i]);
  return r;
}

// copia i moduli importati (i sorgenti, o il .pcd se il sorgente non c'e') e li compila
static void copiaModuli(const fs::path& origine,const fs::path& rel,const vector<string>& righe,set<string>& visti){
  Testo T=analizza(righe);
  auto uno=[&](const string& nome){
    string f=nome; replace(f.begin(),f.end(),'.','/');
    fs::path r=(rel/f).lexically_normal();
    if (!visti.insert(r.string()).second) return;
    error_code e;
    fs::path cpl=origine/r, qui=lavoro/r;
    cpl+=".cpl"; qui+=".cpl";
    fs::path pcd=origine/r, qp=lavoro/r;
    pcd+=".pcd"; qp+=".pcd";
    string s;
    if (leggiFile(cpl,s)) {
      fs::create_directories(qui.parent_path(),e);
      scriviFile(qui,s);
      copiaModuli(origine,r.parent_path(),dividi(s),visti);
      lancia(strumento(ricerca::COMPILATORE)+" "+jitQuota(qui.string()),"","",lavoro/"mod.out",lavoro/"mod.err",0);
    } else if (fs::exists(pcd,e)) { fs::create_directories(qp.parent_path(),e); fs::copy_file(pcd,qp,e); }
    else if (string p; ricerca::inRadici(nome,radici,p)) guardaLibreria(p,visti);
    if (leggiFile(qp,s)) { cercaPericolosi(s); }
  };
  for (const Ist& q:T.ist) {
    string p=prima(q), nome;
    if (p!="import" && p!="from") continue;
    for (size_t k=1;k<q.t.size();k++) {
      const string& s=q.t[k].s;
      if (s=="," || (p=="from" && s=="import")) { if (!nome.empty()) uno(nome); nome.clear(); if (p=="from") break; }
      else nome+=s;
    }
    if (!nome.empty() && p=="import") uno(nome);
  }
}

struct Domanda { string esito,scritta,calcolata; };
struct Compilato { bool ok=false; string errori; map<int,Domanda> domande; };   // per riga
static Compilato compila(const vector<string>& righe){
  Compilato c;
  fs::path cpl=lavoro/(nomeBase+".cpl"), pcd=lavoro/(nomeBase+".pcd");
  scriviFile(cpl,unisci(righe));
  int rc=lancia(strumento(ricerca::COMPILATORE)+" "+jitQuota(nomeBase+".cpl"),lavoro,"",lavoro/"comp.out",lavoro/"comp.err",0);
  leggiFile(lavoro/"comp.err",c.errori);
  c.ok=rc==0;
  if (!c.ok) { if (c.errori.empty()) c.errori="the compiler could not be run"; return c; }
  string s;
  leggiFile(pcd,s);
  cercaPericolosi(s);
  int riga=0;
  for (const string& r:dividi(s)) {
    if (r.empty()) continue;
    int cod=(unsigned char)r[0]-31;
    if (cod==P_LINE) riga=atoi(r.c_str()+1);
    if (cod!=P_QUESTION) continue;
    istringstream is(r.substr(1));
    Domanda d; is>>d.esito>>d.scritta>>d.calcolata;
    c.domande[riga]=d;
  }
  return c;
}

// --- i segni ------------------------------------------------------------------------------------

struct Segno {
  bool domanda;                           // =? (altrimenti -?)
  int riga,ist;                           // ist: indice in Testo::ist, -1 dentro un'espressione
  string frase,stato;
};
static vector<Segno> segni(const Testo& T,const Compilato& c){
  vector<Segno> v;
  for (int k=0;k<(int)T.ist.size();k++) {
    const Ist& q=T.ist[k];
    if (prima(q)=="=?" && q.t.size()>1) {
      Segno s{true,q.r0,k,q.t[1].s,"open"};
      auto d=c.domande.find(q.r0);
      if (d!=c.domande.end() && d->second.esito!="open") s.stato=d->second.scritta==d->second.calcolata?d->second.esito:"outdated";
      v.push_back(s);
      continue;
    }
    for (size_t j=0;j+2<q.t.size();j++)
      if (q.t[j].s=="-" && q.t[j].k=='p' && q.t[j+1].s=="?" && q.t[j+1].k=='p' && q.t[j+2].k=='s') {
        bool sola=j==0 && q.t.size()==3;
        v.push_back({false,q.r0,sola?k:-1,q.t[j+2].s,sola?"to write":"inside an expression: not elaborated"});
      }
  }
  return v;
}

// --- la risposta dell'assistente ----------------------------------------------------------------

struct Risposta {
  string esito;
  vector<string> commenti,testa,codice;
  vector<vector<string>> dopo;            // leggi e test: una riga, o una legge con corpo (testata e corpo, senza end)
  vector<pair<int,string>> punti;         // riga, istruzione
  bool haCodice=false;
};
static string testoIst(const Ist& q){
  string r; for (const Tok& t:q.t) r+=t.k=='s'?"\""+t.s+"\" ":t.s+" ";
  return r;
}
static string testoTok(const string& s){  // un'istruzione senza differenze di spazi, per riconoscere un doppione
  string r;
  for (const Ist& q:analizza({s}).ist) for (const Tok& t:q.t) r+=t.k=='s'?"\""+t.s+"\" ":t.s+" ";
  return r;
}
// una voce di una riga: un'istruzione sola, che comincia con una delle parole ammesse
static string controllaVoce(const string& s,const set<string>& ammesse,const char* voce){
  Testo t=analizza({s});
  string elenco; for (const string& a:ammesse) elenco+=(elenco.empty()?"":" or ")+a;
  if (t.ist.size()!=1 || !ammesse.count(prima(t.ist[0]))) return string("'")+voce+"' needs one "+elenco+" statement: "+s;
  if (!t.errore.empty()) return t.errore+": "+s;
  if (s.size()>1800) return "line too long: "+s.substr(0,60)+"...";
  return "";
}
static bool haParola(const Testo& t,const string& p){
  for (const Ist& q:t.ist) for (const Tok& x:q.t) if (x.k=='i' && x.s==p) return true;
  return false;
}
static bool haMeno(const Testo& t){       // -? "..."
  for (const Ist& q:t.ist) for (size_t j=0;j+2<q.t.size();j++) if (q.t[j].s=="-" && q.t[j+1].s=="?" && q.t[j+2].k=='s') return true;
  return false;
}
// una legge con corpo: "after law s.n(...)" senza condizione, le istruzioni, "end law"
static string controllaLegge(vector<string> l){
  l.push_back("end");
  Testo t=analizza(l);
  if (!t.errore.empty()) return "in the law: "+t.errore;
  for (size_t k=1;k+1<t.ist.size();k++) if (t.ist[k].prof==0) return "in the law: an 'end' without its block";
  for (const Ist& q:t.ist) if (prima(q)=="=?") return "a law cannot contain =?";
  if (haParola(t,"assume")) return "'assume' is not allowed";
  if (haMeno(t)) return "a law cannot contain -?";
  for (const string& r:l) if (r.size()>1800) return "line too long: "+r.substr(0,60)+"...";
  return "";
}
// i membri di una classe scritti dall'assistente (change domande-classi)
static string controllaMembri(vector<string> l){
  l.insert(l.begin(),"class x"); l.push_back("end");
  Testo t=analizza(l);
  if (!t.errore.empty()) return "in the code: "+t.errore;
  if (t.ist.size()==2) return "the code is empty";
  static const set<string> membri={"var","const","func","proc","enum","with","invariant","redef"};
  for (size_t k=1;k+1<t.ist.size();k++) {
    const string p=prima(t.ist[k]);
    if (t.ist[k].prof==0) return "in the code: an 'end' without its block";
    if (p=="=?") return "the code cannot contain =?";
    if (t.ist[k].prof==1 && p!="end" && !membri.count(p)) return "the code of a class can only contain its members, not: "+(p.empty()?t.ist[k].t[0].s:p);
  }
  for (const char* p:{"assume","native"}) if (haParola(t,p)) return string("'")+p+"' is not allowed";
  if (haMeno(t)) return "the code cannot contain -?";
  return "";
}
static string leggiRisposta(const string& testo,bool domanda,bool classe,Risposta& R){
  bool inCodice=false, inLegge=false;
  for (const string& grezza:dividi(testo)) {
    string r=rifila(grezza);
    if (inCodice) {
      if (r=="end code") inCodice=false; else R.codice.push_back(grezza);
      continue;
    }
    if (inLegge) {
      if (r!="end law") { R.dopo.back().push_back(grezza); continue; }
      inLegge=false;
      string e=controllaLegge(R.dopo.back());
      if (!e.empty()) return e;
      continue;
    }
    if (r.empty() || r.compare(0,3,"```")==0) continue;
    size_t b=r.find(' ');
    string voce=r.substr(0,b), resto=b==string::npos?"":rifila(r.substr(b));
    string e;
    if (voce=="code" && resto.empty()) {
      if (domanda) return "'code' is not allowed for =?: the existing statements cannot be changed";
      if (R.haCodice) return "'code' is repeated";
      R.haCodice=inCodice=true;
    }
    else if (voce=="verdict") {
      if (!domanda) return "'verdict' is not allowed for -?: the question is answered by a later run";
      if (resto!="ok" && resto!="ko" && resto!="ask") return "the verdict must be ok, ko or ask, not '"+resto+"'";
      if (!R.esito.empty()) return "'verdict' is repeated";
      R.esito=resto;
    }
    else if (voce=="comment") { if (resto.size()>1800) return "comment too long"; R.commenti.push_back(resto); }
    else if (voce=="head") { e=classe?controllaVoce(resto,{"invariant"},"head"):controllaVoce(resto,{"pre","post"},"head"); R.testa.push_back(resto); }
    else if (voce=="after") {
      Testo t=analizza({resto});
      R.dopo.push_back({resto});
      if (t.ist.size()==1 && t.unita.size()==2 && t.unita[1].tipo=='l') inLegge=true;   // solo la testata
      else e=controllaVoce(resto,{"law","test"},"after");
    }
    else if (voce=="at") {
      size_t c=resto.find(' ');
      string n=resto.substr(0,c), s=c==string::npos?"":rifila(resto.substr(c));
      if (n.empty() || n.find_first_not_of("0123456789")!=string::npos || n.size()>7) return "'at' needs a line number: "+r;
      e=classe?controllaVoce(s,{"assert","invariant","pre","post"},"at"):controllaVoce(s,{"assert","invariant"},"at"); R.punti.push_back({atoi(n.c_str()),s});
    }
    else return "unknown line in the answer: "+r;
    if (!e.empty()) return e;
  }
  if (inCodice) return "'code' without 'end code'";
  if (inLegge) return "'after law' without a condition needs its body and 'end law'";
  if (domanda && R.esito.empty()) return "the answer has no 'verdict'";
  if (!domanda && !R.haCodice) return "the answer has no 'code'";
  if (R.haCodice && classe) return controllaMembri(R.codice);
  if (R.haCodice) {
    Testo t=analizza(R.codice);
    if (!t.errore.empty()) return "in the code: "+t.errore;
    if (t.ist.empty()) return "the code is empty";
    if (haParola(t,"assume")) return "'assume' is not allowed";
    for (const Ist& q:t.ist) {
      string p=prima(q);
      if (q.prof==0 && (p=="pre" || p=="post")) return "put contracts in 'head', not in the code: "+p;
      if (p=="=?") return "the code cannot contain =?";
    }
    if (haMeno(t)) return "the code cannot contain -?";
  }
  return "";
}

// --- il sorgente con la risposta ----------------------------------------------------------------

struct Esito {                            // il sorgente candidato e dove sta l'unita' della domanda
  vector<string> righe;
  int rigaDomanda=0;
  vector<int> dove;                       // la riga nuova di ogni riga di prima (indice: la riga)
  vector<string> pre;                     // i pre aggiunti: cambiano che cosa e' ammesso per chi chiama
};
static string segnaposto;                 // l'impronta provvisoria degli esiti scritti in questo lancio

static bool nomeDi(const Ist& q,const string& nome){   // law nome.x, test nome
  return q.t.size()>1 && (prima(q)=="law" || prima(q)=="test") && q.t[1].s==nome;
}
static string applica(const Testo& T,const Segno& s,const Risposta& R,Esito& E){
  const Ist& q=T.ist[s.ist];
  const Unita& u=T.unita[q.unita];
  const bool classe=u.tipo=='c';
  bool nuovoBlocco=false;
  if (!s.domanda && !classe) {              // in una classe -? e' l'unica riga: lo controlla il compilatore
    // unica istruzione del corpo, a parte i contratti: il codice va nel corpo; altrimenti in un begin
    nuovoBlocco=u.tipo!='f' && u.tipo!='p' && u.tipo!='b';
    for (int k=0;k<(int)T.ist.size();k++) {
      if (k==s.ist || T.ist[k].unita!=q.unita || T.ist[k].r0>=u.fine) continue;
      string p=prima(T.ist[k]);
      if (p!="pre" && p!="post") nuovoBlocco=true;
    }
    if (q.prof!=u.prof) nuovoBlocco=true;
  }
  bool dichiarata=classe || ((u.tipo=='f' || u.tipo=='p') && !u.metodo && !nuovoBlocco);
  if (!R.dopo.empty() && !dichiarata) return "laws and tests need a func or proc of the module: use 'head' and 'at' here";
  for (const vector<string>& d:R.dopo) if (!nomeDi(analizza({d[0]}).ist[0],u.nome)) return "laws and tests must be about "+u.nome+": "+d[0];

  const string ind=rientro(T.righe[q.r0-1]);
  map<int,vector<string>> prima_;         // righe da mettere prima di una riga: gli invariant, poi gli assert
  // quello che c'e' gia' non si ripete
  set<string> gia;
  for (const Ist& k:T.ist) if ((k.r0>=u.r0 && k.r0<=u.fine) || prima(k)=="law" || prima(k)=="test") { string r; for (const Tok& t:k.t) r+=t.k=='s'?"\""+t.s+"\" ":t.s+" "; gia.insert(r); }
  set<string> commentiGia;
  for (int r=u.r0;r<=u.fine && r>0;r++) { string c=rifila(T.righe[r-1]); if (c.compare(0,2,"--")==0) commentiGia.insert(rifila(c.substr(2))); }

  vector<string> testa;
  string in=nuovoBlocco?ind+"  ":ind;
  for (const string& c:R.commenti) if (!commentiGia.count(rifila(c))) testa.push_back(in+"-- "+c);
  for (const string& h:R.testa) if (nuovoBlocco || !gia.count(testoTok(h))) {
    testa.push_back(in+h);
    if (h.compare(0,3,"pre")==0) E.pre.push_back(h);
  }
  string riga="=? \""+s.frase+"\"";
  if (s.frase.find('"')!=string::npos) riga="=? '"+s.frase+"'";
  vector<pair<int,string>> punti=R.punti;
  stable_partition(punti.begin(),punti.end(),[](const pair<int,string>& x){return x.second.compare(0,9,"invariant")==0;});
  for (auto& [n,a]:punti) {
    const Ist* k=nullptr;
    for (const Ist& x:T.ist) if (x.r0==n) { k=&x; break; }
    if (!s.domanda) return "'at' is not allowed for -?: write asserts and invariants in the code";
    if (classe && a[0]=='p') {              // un contratto in testa a un metodo, dopo la sua domanda
      int dopoRiga=0; bool gia1=false;
      for (int m=0;m<(int)T.unita.size();m++) if (T.unita[m].r0==n && metodoDi(T,q.unita,T.unita[m])) {
        dopoRiga=T.unita[m].r1+1;
        for (const Ist& x:T.ist) if (x.unita==m && x.r0>T.unita[m].r1) { if (prima(x)=="=?") dopoRiga=x.r1+1; break; }
        for (const Ist& x:T.ist) if (x.unita==m && testoTok(a)==testoIst(x)) gia1=true;
      }
      if (gia1) continue;
      if (dopoRiga==0) return "'at "+to_string(n)+" "+a.substr(0,a.find(' '))+"': line "+to_string(n)+" is not the first line of a method of "+u.nome;
      prima_[dopoRiga].push_back(rientro(T.righe[n-1])+"  "+a);
      if (a.compare(0,3,"pre")==0) E.pre.push_back(a);
      continue;
    }
    if (k==nullptr || n<=q.r0 || n==u.fine || !rigaDi(T,q.unita,n)) return "'at "+to_string(n)+"' is not the first line of a statement of this body";
    string p=prima(*k), c=rientro(T.righe[n-1]);
    if (gia.count(testoTok(a))) continue;
    if (a.compare(0,9,"invariant")==0) {
      if (p!="for" && p!="while" && p!="repeat") return "'at "+to_string(n)+" invariant': line "+to_string(n)+" is not the head of a loop";
      prima_[k->r1+1].push_back(c+"  "+a);
    } else prima_[n].push_back(c+a);
  }
  vector<string>& o=E.righe;
  if (s.domanda) {
    // resta tutto: cambia solo l'esito sulla riga della domanda
    const string& vecchia=T.righe[q.r0-1];
    string pulita=T.senzaCommenti[q.r0-1], coda;
    size_t f=pulita.find_last_not_of(" \t");
    if (f!=string::npos && vecchia.compare(0,f+1,pulita,0,f+1)==0) coda=rifila(vecchia.substr(f+1));
    riga+=" "+R.esito+" #"+segnaposto+(coda.empty()?"":"  "+coda);
  }
  // dopo l'end e le leggi e i test che lo seguono
  int dopo=u.fine;
  if (!R.dopo.empty())
    for (const Ist& k:T.ist) if (k.r0==dopo+1 && nomeDi(k,u.nome)) {
      dopo=k.r1;
      for (const Unita& l:T.unita) if (l.tipo=='l' && l.r0==k.r0) dopo=l.fine;   // una legge con corpo
    }
  // un -? che diventa il corpo: la domanda va in testa, prima dei contratti
  int inTesta=0;
  if (!s.domanda && !nuovoBlocco)
    for (const Ist& k:T.ist) if (k.unita==q.unita && k.r0>u.r1) { inTesta=k.r0; break; }
  size_t comune=string::npos;
  for (const string& c:R.codice) if (!rifila(c).empty()) comune=min(comune,rientro(c).size());
  auto codice=[&](const string& i){ for (const string& c:R.codice) o.push_back(rifila(c).empty()?"":i+c.substr(min(comune,c.size()))); };
  E.dove.assign(T.righe.size()+1,0);
  for (int r=1;r<=(int)T.righe.size();r++) {
    if (prima_.count(r)) for (const string& x:prima_[r]) o.push_back(x);
    if (r==inTesta) { E.rigaDomanda=(int)o.size()+1; o.push_back(ind+riga); for (const string& x:testa) o.push_back(x); }
    E.dove[r]=(int)o.size()+1;
    if (r!=q.r0) o.push_back(T.righe[r-1]);
    else if (s.domanda) { E.rigaDomanda=(int)o.size()+1; o.push_back(ind+riga); for (const string& x:testa) o.push_back(x); }
    else if (nuovoBlocco) {
      o.push_back(ind+"begin");
      E.rigaDomanda=(int)o.size()+1;
      o.push_back(ind+"  "+riga);
      for (const string& x:testa) o.push_back(x);
      codice(ind+"  ");
      o.push_back(ind+"end");
    } else codice(ind);
    if (r==dopo) for (const vector<string>& x:R.dopo) if (!gia.count(testoTok(x[0]))) {
      const string fuori=rientro(T.righe[u.fine-1]);
      o.push_back(fuori+x[0]);
      if (analizza({x[0]}).unita.size()<2) continue;
      size_t m=string::npos;
      for (size_t k=1;k<x.size();k++) if (!rifila(x[k]).empty()) m=min(m,rientro(x[k]).size());
      for (size_t k=1;k<x.size();k++) if (!rifila(x[k]).empty()) o.push_back(fuori+"  "+x[k].substr(m));
      o.push_back(fuori+"end");
    }
  }
  if (nuovoBlocco) E.pre.clear();          // il blocco non ha chiamanti
  return "";
}

// --- le prove -----------------------------------------------------------------------------------

struct Prove {
  int post=0,postDimostrati=0,test=0;     // dell'unita' della domanda
  int invarianti=0,campioni=0;            // di una classe: invariant, test ... for each
  bool classe=false;
  vector<string> saltate;                 // leggi senza campioni adatti
  vector<string> falliti,confutati;       // righe del rapporto
  vector<string> postConfutati;
  bool eseguito=false,verificato=false;
  string nota;                            // perche' non si e' eseguito, o come e' finito il programma
  string errore;                          // la risposta non va bene
  string fermo;                           // il programma si ferma nel codice della domanda
};
static Prove prova(const vector<string>& righe,int rigaDomanda){
  Prove P;
  Testo T=analizza(righe);
  int iu=0;
  for (const Ist& q:T.ist) if (q.r0==rigaDomanda) iu=q.unita;
  const Unita& u=T.unita[iu];
  P.classe=u.tipo=='c';
  bool delModulo=P.classe || ((u.tipo=='f' || u.tipo=='p') && !u.metodo);
  if (u.freccia && !P.classe) P.post++;
  if (P.classe) for (const Unita& m:T.unita) if (m.freccia && metodoDi(T,iu,m)) P.post++;
  for (const Ist& q:T.ist) {
    if (prima(q)=="post" && (q.unita==iu || (P.classe && metodoDi(T,iu,T.unita[q.unita])))) P.post++;
    if (P.classe && q.unita==iu && prima(q)=="invariant") P.invarianti++;
    if (delModulo && prima(q)=="test" && nomeDi(q,u.nome)) {
      P.test++;
      if (q.t.size()>3 && q.t[2].s=="for" && q.t[3].s=="each") P.campioni++;
    }
  }
  string out,err;
  // verify
  int rc=lancia(strumento(ricerca::VERIFICATORE)+opzioniPath()+" --all "+jitQuota(nomeBase),lavoro,"",lavoro/"ver.out",lavoro/"ver.err",0);
  leggiFile(lavoro/"ver.out",out); leggiFile(lavoro/"ver.err",err);
  if (rc==0 || rc==1) {
    P.verificato=true;
    for (const string& r:dividi(out)) {
      size_t a=nomeBase.size();
      if (r.compare(0,a+1,nomeBase+":")!=0) continue;
      int n=atoi(r.c_str()+a+1);
      if (!rigaDi(T,iu,n) || r.find(" question ")!=string::npos) continue;
      size_t b=r.find(": ",a);
      string cosa=b==string::npos?"":r.substr(b+2);
      if (cosa.compare(0,11,"post proved")==0) P.postDimostrati++;
      if (cosa.size()>8 && cosa.compare(cosa.size()-8,8," refuted")==0) {
        P.confutati.push_back(r);
        if (cosa=="post refuted" || cosa=="assert refuted" || cosa=="invariant refuted" ||
            (P.classe && cosa.compare(0,13,"invariant of ")==0)) P.postConfutati.push_back(r);
      }
    }
  } else P.nota="verify not available: "+rifila(err);
  // leggi e test
  if (usaFile && !runOpzione) { P.nota=string("not run: the program uses the module ")+usaFile+" (--run to run it)"; return P; }
  rc=lancia(strumento(ricerca::INTERPRETE)+opzioniPath()+" -c --no-native --laws "+jitQuota(nomeBase),lavoro,
#ifdef _WIN32
            "NUL","NUL",
#else
            "/dev/null","/dev/null",
#endif
            lavoro/"run.err",SECONDI);
  leggiFile(lavoro/"run.err",err);
  if (rc==-2) { P.errore="the program did not finish in "+to_string(SECONDI)+" seconds"; return P; }
  vector<string> r=dividi(err);
  string altro;                           // un errore che ha fermato il programma
  for (size_t k=0;k<r.size();k++) {
    size_t b=r[k].find(": ");
    string m=b==string::npos?"":r[k].substr(b+2);
    bool legge=m.compare(0,4,"law ")==0, test=m.compare(0,5,"test ")==0 && r[k][0]!=' ';
    if (r[k].compare(0,nomeBase.size()+1,nomeBase+":")==0 && (legge || test)) {
      if (legge && delModulo && m.compare(0,u.nome.size()+5,"law "+u.nome+".")==0 && m.find(" skipped: ")!=string::npos) P.saltate.push_back(r[k]);
      if (m.find(" failed")==string::npos && m.find(": no laws")==string::npos) continue;          // skipped
      istringstream is(m.substr(legge?m.find(" failed for ")+12:5));
      string f; is>>f; if (!f.empty() && f.back()==':') f.pop_back();
      if (delModulo && f==u.nome) P.falliti.push_back(r[k]);
    }
    else if (r[k].compare(0,nomeBase.size()+1,nomeBase+":")==0 || r[k].find(".pcd")!=string::npos || r[k].find("native")!=string::npos) altro=r[k];
  }
  // una legge saltata da un test ma eseguita da un altro va bene
  map<string,int> salti;
  auto legge=[](const string& x){size_t a=x.find("law "); return x.substr(a,x.find(" skipped: ")-a);};
  for (const string& x:P.saltate) salti[legge(x)]++;
  P.saltate.erase(remove_if(P.saltate.begin(),P.saltate.end(),[&](const string& x){return salti[legge(x)]<P.campioni;}),P.saltate.end());
  if (rc!=0 && !altro.empty()) {
    P.nota="the program stops before the end: "+altro;
    int n=atoi(altro.c_str()+min(altro.size(),nomeBase.size()+1));
    if (rigaDi(T,iu,n) && altro.find("program not implemented: ToDo")==string::npos) P.fermo="the program stops in this code: "+altro;
  }
  else if (rc<0) P.errore="the program was killed (too much memory or output?)";
  else P.eseguito=true;
  return P;
}
static string giudica(const Prove& P,const string& esito,const Risposta& R){
  if (!P.errore.empty()) return P.errore;
  auto elenco=[](const vector<string>& v){string s; for (const string& x:v) s+="\n  "+x; return s;};
  if (!P.fermo.empty() && (esito.empty() || esito=="ok")) return P.fermo;
  if (esito.empty()) {                    // un -? svolto
    if (!P.falliti.empty()) return "laws or tests of this code fail:"+elenco(P.falliti);
    if (!P.postConfutati.empty()) return "verify refutes a contract of this code:"+elenco(P.postConfutati);
    return "";
  }
  if (esito=="ask") return R.commenti.empty()?"'verdict ask' needs a 'comment' with the question":"";
  if (esito=="ko") return P.falliti.empty() && P.confutati.empty()?"'verdict ko' needs a failing test or law, or something refuted by verify; nothing fails"+(P.nota.empty()?"":"\n  "+P.nota):"";
  if (!P.falliti.empty()) return "'verdict ok', but laws or tests fail:"+elenco(P.falliti);
  if (!P.postConfutati.empty()) return "'verdict ok', but verify refutes a contract:"+elenco(P.postConfutati);
  if (P.classe) {
    if (!P.saltate.empty()) return "'verdict ok', but some laws never run: add samples of the missing types:"+elenco(P.saltate);
    if (P.eseguito && P.campioni>0) return "";
    return "'verdict ok' about a class needs laws run by a 'test ... for each [...]' (a post or an invariant alone is not enough)"+(P.nota.empty()?"":"\n  "+P.nota);
  }
  if (P.post==0 && !(P.eseguito && P.test>0)) return "'verdict ok' needs at least a post, or a test (a law counts when a 'test f for each [...]' runs it)"+(P.nota.empty()?"":"\n  "+P.nota);
  return "";
}

// --- le richieste -------------------------------------------------------------------------------

static string riferimento(){              // la sintassi di cpl2, se c'e' il documento
  string s;
  if (leggiFile(radice/"docs"/"cpl2 per LLM.md",s)) return "\n\n=== cpl2 REFERENCE ===\n"+s;
  return "\n";
}
static string numerate(const vector<string>& v){
  string s; int n=0;
  for (const string& r:v) { char b[16]; snprintf(b,sizeof(b),"%5d  ",++n); s+=b+r+"\n"; }
  return s;
}
static string codiceUnita(const Testo& T,int iu){   // senza commenti e domande
  const Unita& u=T.unita[iu];
  string s;
  set<int> via;
  for (const Ist& q:T.ist) if (prima(q)=="=?") for (int r=q.r0;r<=q.r1;r++) via.insert(r);
  for (int r=1;r<=(int)T.righe.size();r++) if (rigaDi(T,iu,r) && !via.count(r) && !rifila(T.senzaCommenti[r-1]).empty()) s+=T.senzaCommenti[r-1]+"\n";
  return s;
}
static const char* VOCI=
  "Answer only with these lines, one item per line, no other text:\n";
static string richiestaDescrivi(const Testo& T,int iu){
  return "You read code written in cpl2, a small typed language. Say in a few plain sentences what this code really does, "
         "including the unusual inputs (nil, zero, negative numbers, empty containers). Do not guess what it was meant to do.\n\n"
         "=== CODE ===\n"+codiceUnita(T,iu)+riferimento();
}
static string richiestaEsamina(const Testo& T,const Segno& s,const Unita& u,const string& descrizione){
  bool classe=u.tipo=='c', modulo=classe || ((u.tipo=='f' || u.tipo=='p') && !u.metodo);
  string r="You check whether a piece of cpl2 code does what its author asked. You cannot change the code: you give a verdict "
    "and the evidence, that the cpl2 tools run again. A verdict without evidence is discarded.\n\n"
    "=== QUESTION (line "+to_string(s.riga)+", about lines "+to_string(max(1,u.r0))+"-"+to_string(u.fine)+") ===\n"+s.frase+
    "\n\n=== WHAT THE CODE DOES, described without reading the question ===\n"+rifila(descrizione)+
    "\n\n=== SOURCE ===\n"+numerate(T.righe)+"\n=== ANSWER ===\n"+VOCI+
    "verdict ok|ko|ask      ok: no error found; ko: it does not do it; ask: the question is ambiguous\n"
    "comment <text>         a short explanation, in the language of the question, without line numbers (they change); for ask, what to clarify\n"
    +(classe?"head invariant <cond>  what is true of every instance between two calls; it runs after every call from outside\n"
      "at <line> pre <cond>   the line is the first line of a method of this class: a condition its callers must respect\n"
      "at <line> post <cond>  the same: a promise of that method\n":
      "head pre <cond>        a condition the callers must respect (only if the question implies it)\n"
      "head post <cond>       a promise on every result; cheap, because it runs at every call\n")+
    "at <line> assert <cond>       before that line\n"
    "at <line> invariant <cond>    the line is the head of a loop\n";
  if (classe) r+="after law "+u.nome+".<name>(<params>)     a law with a body: the statements, one or more 'post <cond>', then a line 'end law'\n"
    "after test "+u.nome+" for each [<samples>]      runs the laws on every combination of the samples\n"
    "Inside a law the class is called "+u.nome+": build an instance, call several methods, and promise in the post what the question says. "
    "If the class is generic, the law writes the arguments (as in C[3]()), and it proves only those: use the unusual ones too. Write laws that "
    "could fail on wrong code. A post can only call pure methods: put the result of any other call in a variable first. A parameter gets only the samples of its type; every law needs samples for all its parameters.\n"
    "This evidence stays in the source and people read it: at most three laws and one 'for each' with at most 8 samples. Do not repeat laws and "
    "tests already in the source: they are run anyway. If those are enough, add nothing.\n";
  else if (modulo) r+="after law "+u.nome+".<name>(<params>) <cond>    a promise that is expensive or relates several calls\n"
    "after test "+u.nome+" for each [<samples>]      runs the laws on every combination of the samples\n"
    "after test "+u.nome+"(<args>) = <value>         one case\n"
    "Write laws that could fail on wrong code, and include the unusual cases among the samples. In a law a parameter may be nil: "
    "guard with 'x <> nil implies ...'. A func used in a law must be pure.\n"
    "This evidence stays in the source and people read it: keep it short. One or two laws, one 'for each' with at most 8 samples, and at most 3 "
    "single tests, only for cases that the laws do not decide. Do not repeat a case, nor laws and tests already in the source: they are run anyway. "
    "If those are enough, add nothing.\n";
  if (classe) r+="ok needs at least a law run by a 'test "+u.nome+" for each', and nothing failing; ko needs a failing law or test, or something refuted by "
     "verify; ask needs a comment. Never use assume.\n";
  else r+="ok needs at least a post"+string(modulo?" or a test":"")+" and nothing failing; ko needs a failing "+(modulo?"test or law":"contract that verify refutes")+
     "; ask needs a comment. Never use assume.\n";
  return r+riferimento();
}
static string richiestaSvolgi(const Testo& T,const Segno& s,const Unita& u){
  if (u.tipo=='c') return "You write the body of a class in cpl2, a small typed language. It replaces the mark -? \"...\" on line "+to_string(s.riga)+" of this source.\n\n"
    "=== REQUEST ===\n"+s.frase+"\n\n=== SOURCE ===\n"+numerate(T.righe)+"\n=== ANSWER ===\n"+VOCI+
    "code                   then the members of the class, then a line 'end code'\n"
    "comment <text>         only if something must be explained\n"
    "after law "+u.nome+".<name>(<params>)     a law with a body: statements that build an instance and use it, 'post <cond>', then a line 'end law'\n"
    "after test "+u.nome+" for each [<samples>]      runs the laws on the samples; at most two laws and 8 samples\n"
    "A post can only call pure methods: in a law put the result of any other call in a variable first.\n"
    "The code has only the members: attributes (var, const), methods (func, proc), invariants, enums, states (with). Do not repeat the header of the "
    "class or its final 'end'. Contracts (pre, post) go at the start of the methods. Write the operations that the request names, that the bases "
    "or interfaces in the header require and that the rest of the source uses, and nothing else. Special methods: Init (constructor), Slice and "
    "Storeslice (x[i]), Eq (=). There is no return and no break in cpl2: a func assigns 'result'. Do not use assume, native, import or class.\n"+riferimento();
  return "You write a piece of cpl2 code. It replaces the mark -? \"...\" on line "+to_string(s.riga)+" of this source.\n\n"
    "=== REQUEST ===\n"+s.frase+"\n\n=== SOURCE ===\n"+numerate(T.righe)+"\n=== ANSWER ===\n"+VOCI+
    "code                   then the statements, then a line 'end code'\n"
    "head pre <cond>        a contract of this code\nhead post <cond>\n"
    "comment <text>         only if something must be explained\n"+
    ((u.tipo=='f' || u.tipo=='p') && !u.metodo?"after law "+u.nome+".<name>(<params>) <cond>\nafter test "+u.nome+"(<args>) = <value>\nAt most 3 tests, for the cases that matter.\n":string())+
    "The code only replaces the mark: do not repeat the header or the final 'end' of the body. If other statements stay around it, the code "
    "goes in a 'begin' block: a variable declared in the code is not visible after it, so assign variables declared before. There is no "
    "return and no break in cpl2: a func assigns 'result'. Do not use assume, import, func, proc or class.\n"+riferimento();
}

// il rapporto si stampa alla fine, con i numeri di riga del sorgente risultante: ogni risposta sposta le righe
struct Nota { int riga; string testo; vector<string> sotto; };
static vector<Nota> note;
static void sposta(const vector<int>& dove){
  auto nuova=[&](int n){return n>0 && n<(int)dove.size()?dove[n]:n;};
  for (Nota& x:note) {
    x.riga=nuova(x.riga);
    for (string& s:x.sotto) {              // m:<riga>:
      size_t p=0;
      while ((p=s.find(nomeBase+":",p))!=string::npos) {
        size_t a=p+nomeBase.size()+1, b=a;
        while (b<s.size() && isdigit((unsigned char)s[b])) b++;
        p=a;
        if (b>a && b<s.size() && s[b]==':' && b-a<8) s.replace(a,b-a,to_string(nuova(atoi(s.c_str()+a))));
      }
    }
  }
}

// --- il tipo ? delle variabili (change deduzione-tipi) ------------------------------------------
// var ? x := e prende il tipo di e, che lo dice verify --types: nessun assistente. any scritto per esteso resta

struct TipoIgnoto {
  int riga,r,c;                           // la riga dell'istruzione; dove sta il ?
  vector<string> nomi;
  bool ciclo=false,valori=true,nonNil=false;   // testa di un ciclo; ogni nome ha un valore; ?! o ? not
  bool fatto=false,misti=false;
  string rifiuto,tipo;
};
static vector<TipoIgnoto> tipiIgnoti(const Testo& T){
  vector<TipoIgnoto> v;
  for (const Ist& q:T.ist) {
    const vector<Tok>& t=q.t;
    auto nome=[&](size_t k){return k<t.size() && t[k].k=='i';};
    auto parola=[&](size_t k,const char* p){return t[k].k=='i' && t[k].s==p;};
    for (size_t j=1;j<t.size();j++) {
      if (t[j].k!='p' || t[j].s!="?") continue;
      bool lista=(j==1 && (parola(0,"var") || parola(0,"const"))) || (j==2 && parola(0,"var") && parola(1,"default"));
      bool testa=(j==1 && parola(0,"for")) || parola(j-1,"each") || parola(j-1,"all") || parola(j-1,"exists");
      if (!lista && !testa && t[j-1].k=='p' && t[j-1].s=="," && nome(j-2)) {   // for each int v, ? k in a
        int liv=0;
        for (int k=(int)j-3;k>=0 && liv>=0;k--) {
          if (t[k].k=='p' && t[k].s=="]") liv++;
          else if (t[k].k=='p' && t[k].s=="[") liv--;
          else if (liv==0 && (parola(k,"each") || parola(k,"all") || parola(k,"exists"))) { testa=true; break; }
          else if (liv==0 && !(t[k].k=='i' && t[k].s!="in") && t[k].s!="." && t[k].s!="|" && t[k].s!="!" && t[k].s!="?") break;
        }
      }
      if (!lista && !testa) continue;
      TipoIgnoto x; x.riga=q.r0; x.r=t[j].r; x.c=t[j].c; x.ciclo=testa;
      size_t k=j+1;
      if (k<t.size() && ((t[k].k=='p' && t[k].s=="!") || parola(k,"not"))) { x.nonNil=true; k++; }
      if (!nome(k) || t[k].s=="with") continue;                    // ?|int, ? with ...: un tipo composto
      x.nomi.push_back(t[k].s);
      if (lista) {
        int liv=0;
        x.valori=k+1<t.size() && t[k+1].s==":=";
        for (k++;k<t.size();k++) {
          if (t[k].k!='p') continue;
          if (strchr("([{",t[k].s[0])) liv++;
          else if (strchr(")]}",t[k].s[0])) liv--;
          else if (liv==0 && t[k].s=="," && nome(k+1) && (k+2==t.size() || t[k+2].s==":=" || t[k+2].s=="," || t[k+2].k=='i')) {
            x.nomi.push_back(t[k+1].s);
            if (k+2==t.size() || t[k+2].s!=":=") x.valori=false;
          }
        }
      }
      v.push_back(x);
    }
  }
  return v;
}
struct Verificato { bool ok=false; string errore; multiset<string> confutati,aperti; };
static vector<string> tipiDedotti(){       // verify --types sul programma compilato per ultimo
  string out;
  lancia(strumento(ricerca::VERIFICATORE)+opzioniPath()+" --types "+jitQuota(nomeBase),lavoro,"",lavoro/"ver.out",lavoro/"ver.err",0);
  leggiFile(lavoro/"ver.out",out);
  return dividi(out);
}
static bool nonAdatto(const string& r){return r.size()>10 && r.compare(r.size()-10,10,": mismatch")==0;}
static Verificato verifica(){             // il programma compilato per ultimo
  Verificato v;
  string out,err;
  int rc=lancia(strumento(ricerca::VERIFICATORE)+opzioniPath()+" "+jitQuota(nomeBase),lavoro,"",lavoro/"ver.out",lavoro/"ver.err",0);
  leggiFile(lavoro/"ver.out",out); leggiFile(lavoro/"ver.err",err);
  v.ok=rc==0 || rc==1;
  if (!v.ok) { v.errore=rifila(err); return v; }
  for (const string& r:dividi(out)) {
    if (r.compare(0,nomeBase.size()+1,nomeBase+":")!=0) continue;
    if (r.size()>8 && r.compare(r.size()-8,8," refuted")==0) v.confutati.insert(r);
    if (r.find(": type of ")!=string::npos && r.size()>11 && r.compare(r.size()-11,11," not proved")==0) v.aperti.insert(r);
  }
  for (const string& r:tipiDedotti()) if (nonAdatto(r)) v.confutati.insert(r);
  return v;
}
// sostituisce i ? delle righe (di soloRiga, se non e' 0): a giri, perche' il tipo di una variabile ne fa conoscere
// altri. Una sostituzione resta se il risultato si compila e verify non confuta niente di nuovo. Ritorna quanti
// ? restano; le note dicono che cosa e' successo
static int deduciTipi(vector<string>& righe,int soloRiga,bool& cambiato){
  vector<TipoIgnoto> L;
  for (const TipoIgnoto& x:tipiIgnoti(analizza(righe))) if (soloRiga==0 || x.riga==soloRiga) L.push_back(x);
  if (L.empty()) return 0;
  auto metti=[&](vector<string>& v,const vector<int>& quali){      // da destra: le colonne a sinistra non cambiano
    vector<int> o=quali;
    sort(o.begin(),o.end(),[&](int a,int b){return L[a].r!=L[b].r?L[a].r<L[b].r:L[a].c>L[b].c;});
    for (int k:o) v[L[k].r-1].replace(L[k].c,1,L[k].tipo);
  };
  Verificato base;
  multiset<string> apertiPrima;
  string guasto;
  for (int giro=0;;giro++) {
    compila(righe);
    if (giro==0) {
      base=verifica();
      if (!base.ok) { guasto="verify not available: "+base.errore; break; }
      apertiPrima=base.aperti;
    }
    map<pair<int,string>,set<string>> tipi;
    for (const string& r:tipiDedotti()) {                          // m:5: type of x: int
      if (nonAdatto(r)) continue;
      size_t a=r.find(": type of "), b=r.rfind(": ");
      if (a==string::npos || b<=a+9) continue;
      tipi[{atoi(r.c_str()+nomeBase.size()+1),r.substr(a+10,b-a-10)}].insert(r.substr(b+2));
    }
    vector<int> nuovi;
    for (int k=0;k<(int)L.size();k++) {
      TipoIgnoto& x=L[k];
      if (x.fatto || !x.rifiuto.empty() || !x.valori) continue;
      set<string> s;
      for (const string& n:x.nomi) {
        // la riga del p-code e' quella dell'istruzione o, fra parentesi, quella del ?
        auto p=tipi.find({x.r,n});
        if (p==tipi.end()) p=tipi.find({x.riga,n});
        if (p==tipi.end()) s.insert("unknown"); else s.insert(p->second.begin(),p->second.end());
      }
      x.misti=s.size()>1 && !s.count("unknown") && x.nomi.size()>1;
      if (s.size()!=1 || s.count("unknown")) continue;
      x.tipo=*s.begin();
      if (x.nonNil && x.tipo.find('|')!=string::npos && x.tipo.back()!=']') { x.rifiuto="the type "+x.tipo+" cannot be followed by !"; continue; }
      nuovi.push_back(k);
    }
    if (nuovi.empty()) break;
    auto prova1=[&](const vector<int>& quali){                     // "" se va bene
      vector<string> v=righe;
      metti(v,quali);
      Compilato c=compila(v);
      if (!c.ok) return "it does not compile: "+rifila(c.errori.substr(0,c.errori.find('\n')));
      Verificato n=verifica();
      if (!n.ok) return "verify: "+n.errore;
      for (const string& r:n.confutati) if (n.confutati.count(r)>base.confutati.count(r)) return r;
      base=n;
      righe=v;
      for (int k:quali) {
        L[k].fatto=cambiato=true;
        for (TipoIgnoto& y:L) if (!y.fatto && y.r==L[k].r && y.c>L[k].c) y.c+=(int)L[k].tipo.size()-1;
      }
      return string();
    };
    // tutti insieme; se qualcosa non va si dimezza finche' non resta solo il colpevole
    function<void(const vector<int>&)> gruppo=[&](const vector<int>& quali){
      string perche=prova1(quali);
      if (perche.empty()) return;
      if (quali.size()==1) { L[quali[0]].rifiuto="with "+L[quali[0]].tipo+": "+perche; return; }
      size_t m=quali.size()/2;
      gruppo({quali.begin(),quali.begin()+m});
      gruppo({quali.begin()+m,quali.end()});
    };
    gruppo(nuovi);
  }
  int restano=0;
  size_t prime=note.size();
  for (int k=0;k<(int)L.size();k++) {
    const TipoIgnoto& x=L[k];
    string n;
    for (const string& s:x.nomi) n+=(n.empty()?"":", ")+s;
    if (x.fatto) { note.push_back({x.riga,"? "+n+": "+x.tipo,{}}); continue; }
    restano++;
    string perche=!guasto.empty()?guasto:!x.rifiuto.empty()?x.rifiuto:!x.valori?"no initial value":x.misti?"the values have different types":
                  "the type of the value is not known";
    note.push_back({x.riga,"? "+n+" left: "+perche,{}});
  }
  // le assegnazioni che il nuovo tipo fa controllare e che verify non sa dimostrare
  if (cambiato) for (const string& r:base.aperti) if (!apertiPrima.count(r)) {
    int riga=atoi(r.c_str()+nomeBase.size()+1);                  // sotto il ? della stessa riga, o l'ultimo prima
    size_t q=prime;
    for (size_t k=prime;k<note.size();k++) if (note[k].riga<=riga) q=k;
    note[q].sotto.push_back(r);
  }
  return restano;
}

// --- reads ? e modifies ? (change reads-modifies) -----------------------------------------------
// la lista la da' verify --effects: nessun assistente. Le righe lunghe si spezzano con '\'

struct ListaIgnota { int riga,r,c; bool modifies; };
static vector<ListaIgnota> listeIgnote(const Testo& T){
  vector<ListaIgnota> v;
  for (const Ist& q:T.ist) {
    const vector<Tok>& t=q.t;
    if (t.empty() || t[0].k!='i' || (t[0].s!="func" && t[0].s!="proc")) continue;
    for (size_t j=1;j<t.size();j++) {
      if (t[j].k!='p' || t[j].s!="?" || t[j-1].k!='i' || (t[j-1].s!="reads" && t[j-1].s!="modifies")) continue;
      ListaIgnota x; x.riga=q.r0; x.r=t[j].r; x.c=t[j].c; x.modifies=t[j-1].s=="modifies";
      v.push_back(x);
    }
  }
  return v;
}
// riempie le liste delle funzioni (di quella alla riga soloRiga, se non e' 0) sul programma compilato per ultimo.
// Ritorna quante restano
static int riempiListe(vector<string>& righe,int soloRiga,bool& cambiato){
  const size_t LARGHEZZA=100;
  vector<ListaIgnota> L;
  for (const ListaIgnota& x:listeIgnote(analizza(righe))) if (soloRiga==0 || x.riga==soloRiga) L.push_back(x);
  if (L.empty()) return 0;
  string out,err;
  int rc=lancia(strumento(ricerca::VERIFICATORE)+opzioniPath()+" --effects "+jitQuota(nomeBase),lavoro,"",lavoro/"ver.out",lavoro/"ver.err",0);
  leggiFile(lavoro/"ver.out",out); leggiFile(lavoro/"ver.err",err);
  map<pair<int,bool>,pair<string,string>> liste;                  // riga, modifies -> nome, lista
  for (const string& r:dividi(out)) {                             // m:5: reads of f: a, b
    if (r.compare(0,nomeBase.size()+1,nomeBase+":")!=0) continue;
    size_t a=r.find(": "), b=a==string::npos?a:r.find(" of ",a), c=b==string::npos?b:r.find(": ",b);
    if (c==string::npos) continue;
    liste[{atoi(r.c_str()+nomeBase.size()+1),r.compare(a+2,8,"modifies")==0}]={r.substr(b+4,c-b-4),r.substr(c+2)};
  }
  auto elementi=[](const string& s){
    vector<string> v; string w; istringstream is(s);
    while (getline(is,w,',')) { w.erase(0,w.find_first_not_of(' ')); if (w!="nil") v.push_back(w); }
    return v;
  };
  int restano=0;
  size_t prime=note.size();
  vector<int> dove(righe.size()+1);
  for (size_t k=0;k<dove.size();k++) dove[k]=(int)k;
  for (int k=(int)L.size()-1;k>=0;k--) {                          // dall'ultima: le posizioni prima non cambiano
    const ListaIgnota& x=L[k];
    string che=x.modifies?"modifies":"reads";
    auto p=liste.find({x.riga,x.modifies});
    if (p==liste.end() || p->second.second.compare(0,11,"not known: ")==0) {
      restano++;
      string nome=p==liste.end()?"":" of "+p->second.first;
      string perche=p!=liste.end()?p->second.second.substr(11):rc!=0 && rc!=1?"verify not available: "+rifila(err):"the function has no body";
      note.push_back({x.riga,che+" ?"+nome+" left: "+perche,{}});
      continue;
    }
    vector<string> v=elementi(p->second.second);
    string& riga=righe[x.r-1];
    string prima=riga.substr(0,x.c), dopo=riga.substr(x.c+1), tutta;
    size_t rientro=prima.find_first_not_of(" \t");
    if (rientro==string::npos) rientro=prima.size();
    vector<string> nuove;
    string corrente=prima;
    for (size_t j=0;j<v.size();j++) {
      string w=v[j]+(j+1<v.size()?",":"");
      tutta+=(j?", ":"")+v[j];
      if (j>0) {
        if (corrente.size()+1+w.size()+2>LARGHEZZA) { nuove.push_back(corrente+" \\"); corrente=prima.substr(0,rientro)+"    "; }
        else corrente+=" ";
      }
      corrente+=w;
    }
    if (v.empty()) { corrente+="nil"; tutta="nil"; }
    nuove.push_back(corrente+dopo);
    righe.erase(righe.begin()+x.r-1);
    righe.insert(righe.begin()+x.r-1,nuove.begin(),nuove.end());
    for (size_t j=x.r+1;j<dove.size();j++) dove[j]+=(int)nuove.size()-1;
    note.push_back({x.riga,che+" of "+p->second.first+": "+tutta,{}});
    cambiato=true;
  }
  // "left: line 12 of f: ...": anche la riga del motivo si sposta, se f e' di questo sorgente
  set<string> nostre;
  for (auto& [k,p]:liste) nostre.insert(p.first);
  for (size_t k=prime;k<note.size();k++) {
    string& s=note[k].testo;
    size_t a=s.find(" left: line ");
    if (a==string::npos) continue;
    a+=12;
    size_t b=s.find_first_not_of("0123456789",a), c=s.find(':',a);
    if (b==string::npos || c==string::npos) continue;
    if (s[b]!=':' && (s.compare(b,4," of ")!=0 || !nostre.count(s.substr(b+4,c-b-4)))) continue;
    int n=atoi(s.c_str()+a);
    if (n>0 && n<(int)dove.size()) s.replace(a,b-a,to_string(dove[n]));
  }
  sposta(dove);
  return restano;
}

static string assistente;
static bool chiedi(const string& richiesta,string& risposta){
  scriviFile(lavoro/"request.txt",richiesta);
  int rc=lancia(assistente,"",lavoro/"request.txt",lavoro/"answer.txt","",0);
  risposta.clear();
  leggiFile(lavoro/"answer.txt",risposta);
  if (rc!=0) { fprintf(stderr,"elaborate: the assistant failed (exit %d)\n",rc); return false; }
  return true;
}

// ------------------------------------------------------------------------------------------------

int main(int argc,char** argv){
  const char* pos[1];
  cliScansione sc;
  vector<const char*> cartelle(argc);
  cartellePath={cartelle.data(),0};
  cliInizia(&sc,argc,argv);
  cliScansiona(&sc,tabOpzioni,nOpzioni,pos,1);
  if (sc.errore!=CLI_ERRORE_NESSUNO) {
    char m[600]; cliMessaggioErrore(&sc,m,sizeof(m));
    fprintf(stderr,"%s\n",m); uso(stderr); return 2;
  }
  if (helpOpzione) { uso(stdout); return 0; }
  if (sc.nPosizionali!=1) { uso(stderr); return 2; }
  string manca;
  radici=ricerca::radici(argv[0],cartellePath.v,cartellePath.n,manca);
  if (!manca.empty()) { fprintf(stderr,"elaborate: path not found: %s\n",manca.c_str()); return 2; }
  int soloRiga=0;
  if (rigaOpzione) {
    soloRiga=atoi(rigaOpzione);
    if (soloRiga<=0) { fprintf(stderr,"elaborate: --line needs a line number, not %s\n",rigaOpzione); return 2; }
  }
  if (rispostaOpzione && (assistenteOpzione || elencaOpzione || codiceOpzione)) {
    fprintf(stderr,"elaborate: --answer and %s cannot be combined\n",assistenteOpzione?"--assistant":elencaOpzione?"--list":"--code");
    return 2;
  }
  if ((tipiOpzione || effettiOpzione) && (rispostaOpzione || codiceOpzione || assistenteOpzione)) {
    fprintf(stderr,"elaborate: %s and %s cannot be combined\n",tipiOpzione?"--types":"--effects",rispostaOpzione?"--answer":codiceOpzione?"--code":"--assistant");
    return 2;
  }
  if (codiceOpzione && elencaOpzione) { fprintf(stderr,"elaborate: --code and --list cannot be combined\n"); return 2; }
  if ((rispostaOpzione || codiceOpzione) && !soloRiga) { fprintf(stderr,"elaborate: %s needs --line\n",rispostaOpzione?"--answer":"--code"); return 2; }
  // change skill-elaborate: una risposta gia' scritta. Si legge subito: se manca non si comincia
  string scritta;
  if (rispostaOpzione) {
    if (strcmp(rispostaOpzione,"-")==0) { char b[4096]; size_t n; while ((n=fread(b,1,sizeof(b),stdin))>0) scritta.append(b,n); }
    else if (!leggiFile(rispostaOpzione,scritta)) { fprintf(stderr,"elaborate: cannot open answer: %s\n",rispostaOpzione); return 2; }
  }
  fs::path file=pos[0];
  if (!file.has_extension()) file+=".cpl";
  string originale;
  if (!leggiFile(file,originale)) { fprintf(stderr,"elaborate: cannot open source: %s\n",file.string().c_str()); return 2; }
  error_code ec;
  file=fs::canonical(file,ec);                          // un collegamento resta un collegamento
  const string mostrato=pos[0];
  const string aCapo=originale.find("\r\n")!=string::npos?"\r\n":"\n";
  nomeBase=file.stem().string();
  radice=ricerca::eseguibile(argv[0]).parent_path();
  for (const char* s:{ricerca::COMPILATORE,ricerca::VERIFICATORE,ricerca::INTERPRETE}) {
#ifdef _WIN32
    fs::path p=radice/(string(s)+".exe");
#else
    fs::path p=radice/s;
#endif
    if (!fs::exists(p,ec)) { fprintf(stderr,"elaborate: %s not found: %s\n",s,p.string().c_str()); return 2; }
  }
  random_device caso;
  Pulizia pulizia;
  for (int k=0;k<100 && lavoro.empty();k++) {
    char n[40]; snprintf(n,sizeof(n),"elaborate-%08x",(unsigned)caso());
    fs::path d=fs::temp_directory_path(ec)/n;
    if (fs::create_directory(d,ec)) lavoro=d;
  }
  if (lavoro.empty()) { fprintf(stderr,"elaborate: cannot create a temporary directory\n"); return 2; }
  fs::permissions(lavoro,fs::perms::owner_all,ec);

  vector<string> righe=dividi(originale);
  set<string> visti{nomeBase};
  copiaModuli(file.parent_path(),"",righe,visti);
  Compilato c=compila(righe);
  if (!c.ok) { fprintf(stderr,"%selaborate: %s does not compile\n",c.errori.c_str(),mostrato.c_str()); return 2; }
  Testo T=analizza(righe);
  if (!T.errore.empty()) { fprintf(stderr,"elaborate: %s: %s\n",mostrato.c_str(),T.errore.c_str()); return 2; }
  vector<Segno> S=segni(T,c);

  // i ? per primi: cambiano il codice, e quindi l'impronta delle domande
  bool cambiato=false, tipiRiga=false;
  int lasciati=0;
  if (!rispostaOpzione && !codiceOpzione) {
    for (const TipoIgnoto& x:tipiIgnoti(T)) if (x.riga==soloRiga) tipiRiga=true;
    if ((soloRiga==0 || tipiRiga) && (tipiOpzione || !effettiOpzione)) lasciati=deduciTipi(righe,soloRiga,cambiato);
    // change reads-modifies: poi le liste, con i tipi gia' dedotti
    bool listeRiga=false;
    for (const ListaIgnota& x:listeIgnote(analizza(righe))) if (x.riga==soloRiga) listeRiga=true;
    if ((soloRiga==0 || listeRiga) && (effettiOpzione || !tipiOpzione)) {
      compila(righe);
      lasciati+=riempiListe(righe,soloRiga,cambiato);
    }
    tipiRiga|=listeRiga;
    if (cambiato && !elencaOpzione) {
      c=compila(righe);
      T=analizza(righe);
      vector<Segno> prima=S;
      S=segni(T,c);
      if (tipiOpzione || effettiOpzione || tipiRiga) for (size_t k=0;k<S.size() && k<prima.size();k++)
        if (S[k].stato=="outdated" && prima[k].stato!="outdated") note.push_back({S[k].riga,"=? \""+S[k].frase+"\" is now outdated",{}});
    }
  }
  if (tipiOpzione || effettiOpzione || tipiRiga) S.clear();

  if (elencaOpzione) {
    stable_sort(note.begin(),note.end(),[](const Nota& a,const Nota& b){return a.riga<b.riga;});
    size_t n=0;
    auto noteFino=[&](int riga){ for (;n<note.size() && note[n].riga<=riga;n++) printf("%s:%d: %s\n",mostrato.c_str(),note[n].riga,note[n].testo.c_str()); };
    for (const Segno& s:S) if (noteFino(s.riga); soloRiga==0 || s.riga==soloRiga)
      printf("%s:%d: %s \"%s\" %s\n",mostrato.c_str(),s.riga,s.domanda?"=?":"-?",s.frase.c_str(),s.stato.c_str());
    noteFino(INT_MAX);
    return 0;
  }
  if (codiceOpzione) {
    for (const Segno& s:S) if (s.riga==soloRiga) {
      if (!s.domanda) { fprintf(stderr,"elaborate: line %d is a -?: there is no code yet\n",soloRiga); return 2; }
      fputs(codiceUnita(T,T.ist[s.ist].unita).c_str(),stdout);
      return 0;
    }
    fprintf(stderr,"elaborate: no mark on line %d\n",soloRiga);
    return 2;
  }
  vector<Segno> daFare;
  FILE* rapporto=provaOpzione?stderr:stdout;
  auto nota=[&](const Segno& s,const string& resto){ note.push_back({s.riga,string(s.domanda?"=?":"-?")+" \""+s.frase+"\" "+resto,{}}); };
  auto stampaNote=[&]{
    stable_sort(note.begin(),note.end(),[](const Nota& a,const Nota& b){return a.riga<b.riga;});
    for (const Nota& x:note) {
      fprintf(rapporto,"%s:%d: %s\n",mostrato.c_str(),x.riga,x.testo.c_str());
      for (const string& s:x.sotto) fprintf(rapporto,"  %s\n",s.c_str());
    }
  };
  for (const Segno& s:S) {
    if (soloRiga?s.riga!=soloRiga:(s.domanda && s.stato!="open" && s.stato!="outdated")) continue;
    string perche;
    if (s.ist<0) perche="inside an expression";
    else if (!T.ist[s.ist].sola || T.ist[s.ist].r0!=T.ist[s.ist].r1) perche="it must be alone on its line";
    else if (T.unita[T.ist[s.ist].unita].tipo=='l') perche="inside a law";
    if (perche.empty()) daFare.push_back(s);
    else { nota(s,"left: "+perche); lasciati++; }
  }
  if (soloRiga && daFare.empty() && lasciati==0 && !cambiato) { fprintf(stderr,"elaborate: no mark on line %d\n",soloRiga); return 2; }
  if (daFare.empty() && !cambiato) {
    if (lasciati==0) fprintf(rapporto,"elaborate: nothing to do\n");
    stampaNote();
    if (provaOpzione) fputs(originale.c_str(),stdout);
    return lasciati>0?1:0;
  }
  const char* a=assistenteOpzione?assistenteOpzione:getenv("CPL2_ASSISTANT");
  if (rispostaOpzione || daFare.empty()) a="";
  else if (a==nullptr || *a=='\0') {
    fprintf(stderr,"elaborate: no assistant: use --assistant or set CPL2_ASSISTANT%s\n",cambiato?" (--types only deduces the types, --effects only fills the lists)":"");
    return 2;
  }
  assistente=a;
  do { char n[12]; snprintf(n,sizeof(n),"%08x",(unsigned)caso()); segnaposto=n; } while (originale.find("#"+segnaposto)!=string::npos);

  // dal basso in alto: le righe aggiunte non spostano i segni ancora da elaborare
  bool interrotto=false;
  for (int k=(int)daFare.size()-1;k>=0 && !interrotto;k--) {
    T=analizza(righe);
    Segno s=daFare[k];
    s.ist=-1;
    for (int j=0;j<(int)T.ist.size();j++) if (T.ist[j].r0==s.riga) s.ist=j;
    const Unita u=T.unita[T.ist[s.ist].unita];
    string descrizione,richiesta,motivo;
#ifndef _WIN32
    if (!rispostaOpzione && isatty(2)) fprintf(stderr,"elaborate: asking about %s \"%s\"...\n",s.domanda?"=?":"-?",s.frase.c_str());
#endif
    if (rispostaOpzione) {}                 // niente richieste
    else if (s.domanda) {
      if (!chiedi(richiestaDescrivi(T,T.ist[s.ist].unita),descrizione)) { interrotto=true; break; }
      richiesta=richiestaEsamina(T,s,u,descrizione);
    } else richiesta=richiestaSvolgi(T,s,u);
    string aggiunta;
    bool fatto=false;
    for (int t=0;t<(rispostaOpzione?1:TENTATIVI) && !fatto && !interrotto;t++) {
      string risposta;
      if (rispostaOpzione) risposta=scritta;
      else if (!chiedi(richiesta+aggiunta,risposta)) { interrotto=true; break; }
      Risposta R; Esito E; Prove P;
      motivo=leggiRisposta(risposta,s.domanda,u.tipo=='c',R);
      if (motivo.empty()) motivo=applica(T,s,R,E);
      if (motivo.empty()) {
        Compilato n=compila(E.righe);
        if (!n.ok) motivo="the result does not compile:\n"+rifila(n.errori);
        else if (!n.domande.count(E.rigaDomanda)) motivo="the question is not where it should be";   // non dovrebbe succedere
      }
      if (motivo.empty()) { P=prova(E.righe,E.rigaDomanda); motivo=giudica(P,R.esito,R); }
      if (!motivo.empty()) {
        aggiunta="\n\n=== YOUR PREVIOUS ANSWER ===\n"+rifila(risposta)+"\n\n=== IT WAS REJECTED ===\n"+motivo+"\nAnswer again, completely.\n";
        continue;
      }
      fatto=cambiato=true;
      righe=E.righe;
      sposta(E.dove);
      nota(s,s.domanda?R.esito:"written: now an open =?");
      note.back().riga=E.rigaDomanda;
      vector<string>& sotto=note.back().sotto;
      if (P.post+P.test+P.invarianti>0) {
        string x="checks: "+to_string(P.post)+" post";
        if (P.verificato && P.post) x+=" ("+to_string(min(P.post,P.postDimostrati))+" proved)";
        if (P.invarianti) x+=", "+to_string(P.invarianti)+" invariant"+(P.invarianti==1?"":"s");
        x+=", "+to_string(P.test)+(P.test==1?" test":" tests");
        if (P.test>0) x+=P.eseguito?" (run)":" (not run)";
        sotto.push_back(x);
      }
      for (const string& x:P.falliti) sotto.push_back(x);
      for (const string& x:P.saltate) sotto.push_back(x);
      for (const string& x:P.confutati) sotto.push_back(x);
      for (const string& x:E.pre) sotto.push_back("new condition for the callers: "+x);
      if (!P.nota.empty()) sotto.push_back(P.nota);
    }
    if (!fatto && !interrotto) {
      lasciati++;
      nota(s,rispostaOpzione?"rejected: "+motivo:"left after "+to_string(TENTATIVI)+" answers: "+motivo);
    }
  }
  if (cambiato) {
    // le impronte vere: solo adesso, perche' un contratto aggiunto a una funzione cambia quella di chi la chiama
    c=compila(righe);
    for (auto& [n,d]:c.domande) {
      if (d.scritta!=segnaposto) continue;
      size_t p=righe[n-1].find("#"+segnaposto);
      if (p!=string::npos) righe[n-1].replace(p+1,8,d.calcolata);
    }
    string nuovo=unisci(righe,aCapo);
    if (!originale.empty() && originale.back()!='\n') nuovo.resize(nuovo.size()-aCapo.size());
    if (provaOpzione) fputs(nuovo.c_str(),stdout);
    else {
      string adesso;
      if (!leggiFile(file,adesso) || adesso!=originale) {
        fprintf(stderr,"elaborate: %s has changed in the meantime: not written\n",mostrato.c_str());
        return 1;
      }
      fs::path tmp=file; tmp+=".elaborate";
      if (!scriviFile(tmp,nuovo)) { fprintf(stderr,"elaborate: cannot write %s\n",tmp.string().c_str()); fs::remove(tmp,ec); return 1; }
      fs::permissions(tmp,fs::status(file,ec).permissions(),ec);
      fs::rename(tmp,file,ec);
      if (ec) { fprintf(stderr,"elaborate: cannot write %s: %s\n",mostrato.c_str(),ec.message().c_str()); fs::remove(tmp,ec); return 1; }
    }
  } else if (provaOpzione) fputs(originale.c_str(),stdout);
  stampaNote();
  return lasciati>0 || interrotto?1:0;
}
