// costruisci.c: cpl2-comp --build crea la libreria nativa di un modulo (change native-build). Incluso da
// parser.c dopo traduci.c, di cui usa tf (stringhe nell'arena). Il comando e' quello della guida:
//   $CXX -std=c++17 -O2 -shared -fPIC -I <cpl2> [x.cpp] x_native.cpp $CPL2_CXXFLAGS [-l<native link>...] -o <temporaneo>
// e poi il temporaneo prende il posto di x.so (x.dll su Windows): un errore non tocca la libreria che c'e',
// e un programma che la sta usando non cade (riscriverla sul posto lo farebbe cadere).

#include <limits.h>
#ifdef _WIN32
#include <process.h>
#define LIB_EST "dll"
#define PATH_SEP ';'
#define CXX_PREDEFINITO "g++"
#define CXX_OPZIONI "-std=c++17 -O2 -shared -static"
#else
#include <sys/wait.h>
#include <unistd.h>
#define LIB_EST "so"
#define PATH_SEP ':'
#define CXX_PREDEFINITO "c++"
#ifdef __linux__
#define CXX_OPZIONI "-std=c++17 -O2 -shared -fPIC -Wl,-z,defs"      // z,defs: una func non scritta e' un errore qui, non al caricamento
#else
#define CXX_OPZIONI "-std=c++17 -O2 -shared -fPIC"
#endif
#endif

static const char* theProgramma=NULL;                 // argv[0]

// un percorso protetto per la shell di system(); uno che comincia con - non deve sembrare un'opzione
static const char* quotaPercorso(const char* s){
	const char* pre=s[0]=='-'?"./":"";
#ifdef _WIN32
	return tf("\"%s%s\"",pre,s);                       // un " non puo' stare in un nome di file Windows
#else
	testoC b={NULL,0,0};
	char c[2]={0,0};
	aggiungi(&b,"'");aggiungi(&b,pre);
	for(;*s;s++) {
		c[0]=*s;
		aggiungi(&b,*s=='\''?"'\\''":c);
	}
	aggiungi(&b,"'");
	return tieni(b.t);
#endif
}

static int esisteFile(const char* path){
	FILE* f=fopen(path,"r");
	if (f==NULL) return 0;
	fclose(f);
	return 1;
}

// la cartella di un percorso, "." se non ne ha
static const char* cartellaDi(const char* path){
	int n=-1;
	for(int i=0;path[i];i++) {
		if (path[i]=='/') n=i;
#ifdef _WIN32
		if (path[i]=='\\') n=i;
#endif
	}
	return n<0?".":n==0?"/":tf("%.*s",n,path);
}

// la cartella del programma, se contiene gli header; anche quando il programma e' un collegamento
static const char* conHeader(const char* programma){
	const char* d=cartellaDi(programma);
	if (esisteFile(tf("%s/cpl2_native.h",d))) return d;
#ifndef _WIN32
	char* vero=realpath(programma,NULL);
	if (vero!=NULL) {
		d=cartellaDi(tieni(vero));
		if (esisteFile(tf("%s/cpl2_native.h",d))) return d;
	}
#endif
	return NULL;
}

// gli header stanno accanto al compilatore: argv[0], o la cartella di PATH in cui la shell l'ha trovato
static const char* cartellaHeader(void){
	const char* p=theProgramma;
	if (p==NULL) return NULL;
	if (strchr(p,'/')!=NULL || strchr(p,'\\')!=NULL) return conHeader(p);
#ifdef _WIN32
	if (conHeader(p)!=NULL) return ".";                // cmd.exe cerca prima nella cartella corrente
#endif
	const char* path=getenv("PATH");
	while (path!=NULL && *path) {
		const char* fine=strchr(path,PATH_SEP);
		int n=fine!=NULL?(int)(fine-path):(int)strlen(path);
		const char* d=conHeader(n?tf("%.*s/%s",n,path,p):tf("./%s",p));
		if (d!=NULL) return d;
		path=fine!=NULL?fine+1:NULL;
	}
	return NULL;
}

// ritorna il numero di errori (0 o 1). Il raccordo e' gia' scritto accanto a pcd
static int costruisciLibreria(const char* pcd){
	const char* stem=tf("%.*s",(int)strlen(pcd)-4,pcd);
	const char* mano="";
	for(int i=0;i<nNative;i++) {
		if (theNative[i].automatica) continue;           // tutte native auto: un x.cpp accanto non c'entra
		const char* cpp=tf("%s.cpp",stem);
		if (!esisteFile(cpp)) {
			diag("cannot open %s: the C++ body of '%s' goes there\n",cpp,theNative[i].nome);
			return 1;
		}
		mano=tf(" %s",quotaPercorso(cpp));
		break;
	}
	const char* inc=cartellaHeader();
	if (inc==NULL) {diag("cpl2_native.h not found: --build needs the headers beside the compiler\n");return 1;}
	const char* cxx=getenv("CXX");
	if (cxx==NULL || cxx[strspn(cxx," \t")]=='\0') cxx=CXX_PREDEFINITO;
	const char* opz=getenv("CPL2_CXXFLAGS");
	if (opz==NULL) opz="";
	const char* librerie="";                           // native link: per ultime, le puo' usare anche una .a di CPL2_CXXFLAGS
	for(int i=0;i<nLibrerie;i++) librerie=tf("%s -l%s",librerie,theLibrerie[i]);
#ifdef _WIN32
	int pid=_getpid();
#else
	int pid=(int)getpid();
#endif
	const char* lib=tf("%s." LIB_EST,stem);
	const char* tmp=tf("%s.tmp%d." LIB_EST,stem,pid);
	const char* base=tf("%s " CXX_OPZIONI " -I %s%s %s%s%s%s -o ",cxx,quotaPercorso(inc),mano,quotaPercorso(tf("%s_native.cpp",stem)),*opz?" ":"",opz,librerie);
	const char* cmd=tf("%s%s",base,quotaPercorso(tmp));
#ifdef _WIN32
	cmd=tf("\"%s\"",cmd);                              // cmd.exe /c toglie la prima e l'ultima virgoletta della riga
#endif
	fflush(NULL);
	int r=system(cmd);
#ifndef _WIN32
	r=r!=-1 && WIFEXITED(r)?WEXITSTATUS(r):-1;
#endif
	if (r!=0) {
		remove(tmp);
		diag("C++ compilation failed: %s%s\n",base,quotaPercorso(lib));     // il comando da rilanciare: con il nome vero
		return 1;
	}
#ifdef _WIN32
	remove(lib);                                       // qui rename non sostituisce; una .dll in uso non si cancella
#endif
	if (rename(tmp,lib)!=0) {
		int e=errno;
		remove(tmp);
		diag("cannot write %s: %s\n",lib,strerror(e));
		return 1;
	}
	return 0;
}
