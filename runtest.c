// Runner dei test del progetto cpl2 (decisione D1 del design).
//
// Un test e' un file .cpl della directory dei test. Se ha accanto un .out con
// lo stesso nome di base e' un test completo (D1): il sorgente si compila con
// ./cpl2-comp, il p-code prodotto si esegue con ./cpl2 --typecheck (il
// check di tipo nelle assegnazioni sempre acceso) catturando il solo
// standard output, e quel contenuto si confronta byte per byte con il .out
// (D3). Se il .out manca, e' un test di sola compilazione: si compila con
// ./cpl2-comp e basta, mai eseguito, ma entra lo stesso nel rapporto. Un .out
// senza .cpl e' un'incoerenza nominata nel rapporto che conta come fallimento.
//
// Come parser.c e interpreter.cpp, anche qui la command line la legge la forma
// condivisa di cli.c con una tabella delle opzioni vuota (D8): l'unico
// argomento e' la directory dei test, con "test" come default.
//
// I .pcd e gli output catturati non finiscono mai nella directory dei test: il
// sorgente viene copiato in una directory temporanea (mkdtemp, schema in
// TMPDIR) che alla fine del giro viene rimossa con tutto il suo contenuto,
// anche in caso di fallimenti (D5). La directory dei test non viene toccata.
// Nell'appoggio si copiano solo i .cpl, mai i .pcd di test/: i moduli importati
// li compila --jit dell'interprete dal loro sorgente (change runtest-jit).
// I test completi girano con --check, quindi anche con --laws (change leggi-e-test): le istruzioni test di una
// fixture girano, e un test fallito fa uscire l'interprete con 1, quindi fallire la fixture.
//
// Il rapporto finisce interamente su stderr (D6), perche' il codice di uscita —
// 0 se e solo se nessun test e' fallito — deve restare leggibile da uno script
// anche con lo standard output rediretto su /dev/null.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#ifdef _WIN32
// Windows (MinGW-w64): niente sys/wait.h ne' mkdtemp, mkdir senza permessi, comandi per cmd.exe.
// Le differenze stanno tutte nelle funzioni di questa sezione e di "esecuzione dei processi"
#include <direct.h>
#include <process.h>
#include <time.h>
#define BIN_COMPILATORE "cpl2-comp.exe"
#define BIN_INTERPRETE "cpl2.exe"
#define BIN_INTERPRETE_QUI "cpl2.exe"
#define SEP "\\"
#else
#include <sys/wait.h>
#define BIN_COMPILATORE "./cpl2-comp"
#define BIN_INTERPRETE "cpl2"
#define BIN_INTERPRETE_QUI "./cpl2"
#define SEP "/"
#endif

#include "cli.c"

// dimensione unica dei percorsi costruiti: il nome di un test sta nel limite di
// NAME_MAX e la directory di appoggio e' un percorso breve dentro TMPDIR
#define PERCORSO 4096

// D6: tabella delle opzioni di runtest, vuota come quella di parser.c: oggi
// l'unico argomento e' la directory dei test. Il giorno in cui servira' un flag,
// la riga in tabella compare anche nell'uso senza scrivere due volte l'elenco.
static const cliOpzione tabOpzioni[1]={{NULL,0,NULL,NULL,CLI_OPZIONE,NULL}};

// diagnostica di una scansione fallita, come in parser.c: senza questa la
// tabella vuota renderebbe un'opzione sconosciuta irriconoscibile nel messaggio
static void diagOpzione(cliScansione* sc){
	char msg[600];
	cliMessaggioErrore(sc,msg,sizeof(msg));   // il testo e' in cli.c, uguale per tutti i programmi
	fprintf(stderr,"%s\n",msg);
}

// struttura del rapporto del giro: due contatori decidono il codice di uscita,
// e ogni test fallito viene nominato nel momento in cui fallisce (D6)
typedef struct {
	int superati;
	int falliti;
} rapporto;

// una riga del rapporto per un test fallito: il nome va su stderr insieme al
// motivo, e il conteggio sale qui, cosi' il codice di uscita segue da solo
static void fallito(rapporto* rap,const char* nome,const char* motivo){
	fprintf(stderr,"FAILED %s: %s\n",nome,motivo);
	rap->falliti++;
}

// il percorso esiste ed e' un file regolare
static int eFileRegolare(const char* p){
	struct stat st;
	return stat(p,&st)==0&&S_ISREG(st.st_mode);
}

// la stringa finisce con il suffisso indicato
static int finisceCon(const char* nome,const char* suffisso){
	size_t n=strlen(nome),s=strlen(suffisso);
	return n>s&&strcmp(nome+n-s,suffisso)==0;
}

// ------------------------------------------------------------------
// raccolta dei test (requisito "Selezione dei test in una directory")
// ------------------------------------------------------------------

// elenco di stringhe che cresce a mano: la raccolta non sa quante coppie ci
// sono finche' non ha scansionato la directory. Si copia il testo, perche' i
// nomi degli elenchi vivono fino alla fine del giro
static int aggiungi(char*** elenco,int* n,const char* s){
	char* c=strdup(s);
	char** p;
	if (c==NULL) return -1;
	p=(char**)realloc(*elenco,(size_t)(*n+1)*sizeof(char*));
	if (p==NULL){free(c);return -1;}
	p[*n]=c;
	*elenco=p;
	(*n)++;
	return 0;
}

static void liberaElenco(char** e,int n){
	int k;
	for (k=0;k<n;k++) free(e[k]);
	free(e);
}

// l'ordine dei nomi e' quello dei byte: due giri consecutivi devono riportare
// lo stesso esito, e l'ordine di readdir non e' un contratto (5.3)
static int confrontaNomi(const void* a,const void* b){
	return strcmp(*(const char* const*)a,*(const char* const*)b);
}

typedef struct {
	char** test;    // nomi base dei .cpl che hanno il .out accanto, ordinati
	int nTest;
	char** orfani;  // nomi dei .out che non hanno il .cpl accanto, ordinati
	int nOrfani;
	char** soloCompilazione;  // nomi base dei .cpl senza .out accanto, ordinati
	int nSoloCompilazione;
} raccolta;

// raccoglie i file della directory indicata in tre elenchi: un .cpl con il .out
// accanto e' un test completo; un .cpl senza .out e' un test di sola
// compilazione, compilato ma mai eseguito e comunque contato; un .out senza .cpl
// e' un'incoerenza che conta come fallimento (requisito "Output atteso senza
// sorgente"). Si guarda solo dentro la directory: nessuna ricorsione nelle
// sottodirectory
static int raccogli(const char* dirTest,raccolta* rc){
	DIR* d=opendir(dirTest);
	struct dirent* e;
	rc->test=NULL;rc->nTest=0;rc->orfani=NULL;rc->nOrfani=0;
	rc->soloCompilazione=NULL;rc->nSoloCompilazione=0;
	if (d==NULL){
		fprintf(stderr,"runtest: cannot open directory %s: %s\n",dirTest,strerror(errno));
		return -1;
	}
	while ((e=readdir(d))!=NULL){
		char percorso[PERCORSO];
		struct stat st;
		if (strcmp(e->d_name,".")==0||strcmp(e->d_name,"..")==0) continue;
		snprintf(percorso,sizeof percorso,"%s/%s",dirTest,e->d_name);
		// non e' un file regolare (directory comprese): fuori dalla raccolta, e
		// nessuna sottodirectory viene guardata
		if (stat(percorso,&st)!=0||!S_ISREG(st.st_mode)) continue;
		if (finisceCon(e->d_name,".cpl")){
			// il .cpl con il .out accanto e' un test completo, altrimenti
			// e' un test di sola compilazione
			size_t baseLen=strlen(e->d_name)-4;
			char atteso[PERCORSO];
			snprintf(atteso,sizeof atteso,"%s/%.*s.out",dirTest,(int)baseLen,e->d_name);
			e->d_name[baseLen]='\0';
			if (eFileRegolare(atteso)){
				if (aggiungi(&rc->test,&rc->nTest,e->d_name)!=0) goto memoria;
			}else{
				if (aggiungi(&rc->soloCompilazione,&rc->nSoloCompilazione,e->d_name)!=0) goto memoria;
			}
		}else if (finisceCon(e->d_name,".out")){
			// il .out senza .cpl corrispondente e' un'incoerenza segnalata
			size_t baseLen=strlen(e->d_name)-4;
			char sorgente[PERCORSO];
			snprintf(sorgente,sizeof sorgente,"%s/%.*s.cpl",dirTest,(int)baseLen,e->d_name);
			if (!eFileRegolare(sorgente))
				if (aggiungi(&rc->orfani,&rc->nOrfani,e->d_name)!=0) goto memoria;
		}
	}
	closedir(d);
	if (rc->nTest>1) qsort(rc->test,(size_t)rc->nTest,sizeof(char*),confrontaNomi);
	if (rc->nOrfani>1) qsort(rc->orfani,(size_t)rc->nOrfani,sizeof(char*),confrontaNomi);
	if (rc->nSoloCompilazione>1) qsort(rc->soloCompilazione,(size_t)rc->nSoloCompilazione,sizeof(char*),confrontaNomi);
	return 0;

memoria:
	closedir(d);
	fprintf(stderr,"runtest: out of memory while collecting the tests\n");
	liberaElenco(rc->test,rc->nTest);
	liberaElenco(rc->orfani,rc->nOrfani);
	liberaElenco(rc->soloCompilazione,rc->nSoloCompilazione);
	rc->test=NULL;rc->nTest=0;rc->orfani=NULL;rc->nOrfani=0;
	rc->soloCompilazione=NULL;rc->nSoloCompilazione=0;
	return -1;
}

// ------------------------------------------------------------------
// directory di appoggio (D5)
// ------------------------------------------------------------------

// la directory di appoggio del giro: schema "runtest-XXXXXX" in TMPDIR (o in
// /tmp se TMPDIR non e' valorizzato), creata prima di eseguire e rimossa alla
// fine con tutto il suo contenuto, anche quando ci sono stati fallimenti
// una directory nuova (solo per l'utente dove i permessi esistono)
static int creaDirectory(const char* p){
#ifdef _WIN32
	return _mkdir(p);
#else
	return mkdir(p,0700);
#endif
}

static int creaAppoggio(char* buf,size_t dim){
#ifdef _WIN32
	// niente mkdtemp: un nome a caso in TEMP (o TMP), ritentato finche' la directory non esiste gia'
	const char* tmp=getenv("TEMP");
	if (tmp==NULL||tmp[0]=='\0') tmp=getenv("TMP");
	if (tmp==NULL||tmp[0]=='\0') tmp=".";
	unsigned seme=(unsigned)time(NULL)^((unsigned)_getpid()<<16);
	for (int i=0;i<100;i++){
		seme=seme*1103515245u+12345u;
		snprintf(buf,dim,"%s\\runtest-%06x",tmp,(seme>>8)&0xffffff);
		if (_mkdir(buf)==0) return 0;
		if (errno!=EEXIST) break;
	}
	fprintf(stderr,"runtest: cannot create the scratch directory %s: %s\n",buf,strerror(errno));
	return -1;
#else
	const char* tmp=getenv("TMPDIR");
	if (tmp==NULL||tmp[0]=='\0') tmp="/tmp";
	snprintf(buf,dim,"%s/runtest-XXXXXX",tmp);
	if (mkdtemp(buf)==NULL){
		fprintf(stderr,"runtest: cannot create the scratch directory %s: %s\n",buf,strerror(errno));
		return -1;
	}
	return 0;
#endif
}

// rimozione della directory di appoggio: il runner ci mette file e la sottodirectory
// pcd_vecchi (che si svuota allo stesso modo), poi si toglie la directory. Un processo interrotto prima di qui
// lascia una directory orfana in TMPDIR, mai un file nella directory dei test
static void rimuoviAppoggio(const char* dir){
	DIR* d=opendir(dir);
	struct dirent* e;
	if (d==NULL) return;
	while ((e=readdir(d))!=NULL){
		char percorso[PERCORSO];
		if (strcmp(e->d_name,".")==0||strcmp(e->d_name,"..")==0) continue;
		snprintf(percorso,sizeof percorso,"%s/%s",dir,e->d_name);
		if (unlink(percorso)!=0) rimuoviAppoggio(percorso);   // una directory (pcd_vecchi)
	}
	closedir(d);
	if (rmdir(dir)!=0)
		fprintf(stderr,"runtest: warning: cannot remove %s: %s\n",dir,strerror(errno));
}

// copia il sorgente nella directory di appoggio: e' la copia a tenere intatta la
// directory dei test, perche' il compilatore scrivera' il .pcd accanto al file
// che gli diamo, e quello non deve essere un file dell'utente (D5)
static int copiaFile(const char* src,const char* dst){
	FILE* in=fopen(src,"rb");
	FILE* out;
	char buf[8192];
	size_t n;
	int ok=1;
	if (in==NULL) return -1;
	out=fopen(dst,"wb");
	if (out==NULL){fclose(in);return -1;}
	while ((n=fread(buf,1,sizeof buf,in))>0){
		if (fwrite(buf,1,n,out)!=n){ok=0;break;}
	}
	if (ferror(in)) ok=0;
	fclose(in);
	if (fclose(out)!=0) ok=0;
	return ok?0:-1;
}

// ------------------------------------------------------------------
// esecuzione dei processi (D2, D4)
// ------------------------------------------------------------------

// esegue un comando e ne restituisce il codice di uscita, o -1 se il processo
// non e' terminato normalmente (segnale, comando non partito)
static int esegui(const char* comando){
#ifdef _WIN32
	// cmd.exe /c toglie la prima e l'ultima virgoletta quando la riga ne ha piu' di due: tutto il
	// comando va racchiuso in una coppia in piu' (come in jit.cpp); system da' il codice di uscita
	char cmd[PERCORSO*3];
	snprintf(cmd,sizeof cmd,"\"%s\"",comando);
	fflush(NULL);
	return system(cmd);
#else
	int stato=system(comando);
	if (stato==-1||!WIFEXITED(stato)) return -1;
	return WEXITSTATUS(stato);
#endif
}

// un percorso fra virgolette per la shell: '...' per sh, "..." con le barre rovesciate per cmd.exe
// (nessun percorso del progetto contiene apici o virgolette)
static void virgolette(char* buf,size_t dim,const char* p){
#ifdef _WIN32
	size_t j=0;
	if (dim<3) return;
	buf[j++]='"';
	for (;*p && j+2<dim;p++) buf[j++]=*p=='/'?'\\':*p;
	buf[j++]='"';
	buf[j]='\0';
#else
	snprintf(buf,dim,"'%s'",p);
#endif
}

// compila un sorgente con il compilatore della directory corrente
static int compila(const char* sorgente){
	char q[PERCORSO+8],cmd[2*PERCORSO];
	virgolette(q,sizeof q,sorgente);
	snprintf(cmd,sizeof cmd,"%s %s",BIN_COMPILATORE,q);
	return esegui(cmd);
}

// esegue l'interprete di radice nella directory dir con le opzioni e il file indicati, catturando il
// solo standard output su un file (D4): stderr non viene toccato, quindi le diagnostiche escono come
// da una normale esecuzione a mano. L'output catturato non viene mostrato nel rapporto quando il test
// supera: si mostra solo la differenza, se fallisce (D3)
static int eseguiInterprete(const char* dir,const char* radice,const char* opzioni,const char* file,const char* outPath){
	char qd[PERCORSO+8],qi[2*PERCORSO],qf[PERCORSO+8],qo[PERCORSO+8],bin[2*PERCORSO],cmd[6*PERCORSO];
	snprintf(bin,sizeof bin,"%s" SEP "%s",radice,BIN_INTERPRETE);
	virgolette(qd,sizeof qd,dir);
	virgolette(qi,sizeof qi,bin);
	virgolette(qf,sizeof qf,file);
	virgolette(qo,sizeof qo,outPath);
#ifdef _WIN32
	// la directory di appoggio e' assoluta, quindi la ridirezione dopo cd /d resta giusta
	snprintf(cmd,sizeof cmd,"cd /d %s && %s %s %s > %s",qd,qi,opzioni,qf,qo);
#else
	snprintf(cmd,sizeof cmd,"(cd %s && %s %s %s) > %s",qd,qi,opzioni,qf,qo);
#endif
	return esegui(cmd);
}

// il binario c'e' (ed e' eseguibile, dove il permesso esiste)
static int eseguibile(const char* p){
#ifdef _WIN32
	return access(p,F_OK);
#else
	return access(p,X_OK);
#endif
}

// ------------------------------------------------------------------
// confronto ed esito (D3)
// ------------------------------------------------------------------

// lettura intera di un file in memoria: il confronto e' un confronto di due
// contenuti, e lo stesso contenuto alimenta la differenza mostrata in caso di
// fallimento. NULL se il file non si puo' leggere
static char* leggiFile(const char* p,size_t* dim){
	FILE* f=fopen(p,"rb");
	char* buf;
	long n;
	if (f==NULL) return NULL;
	if (fseek(f,0,SEEK_END)!=0){fclose(f);return NULL;}
	n=ftell(f);
	if (n<0){fclose(f);return NULL;}
	rewind(f);
	buf=(char*)malloc((size_t)n+1);
	if (buf==NULL){fclose(f);return NULL;}
	if (fread(buf,1,(size_t)n,f)!=(size_t)n){free(buf);fclose(f);return NULL;}
	fclose(f);
	buf[n]='\0';
	*dim=(size_t)n;
	return buf;
}

#ifdef _WIN32
// su Windows lo standard output e' in modo testo: ogni \n scritto dal programma arriva nel file come \r\n. Qui si
// torna a quello che ha scritto, togliendo un solo \r davanti a ogni \n: un \r\n stampato dal programma resta tale
static void annullaModoTesto(char* b,size_t* dim){
	size_t i,n=0;
	for (i=0;i<*dim;i++)
		if (!(b[i]=='\r'&&i+1<*dim&&b[i+1]=='\n')) b[n++]=b[i];
	b[n]='\0';
	*dim=n;
}
#endif

// prossima riga del buffer: *da e' l'inizio della riga, la lunghezza restituita
// esclude il ritorno a capo e *da avanza oltre di esso; 0 con *da>=dim significa
// fine file
static size_t prossimaRiga(const char* b,size_t dim,size_t* da){
	size_t i=*da,inizio;
	if (i>=dim) return 0;
	inizio=i;
	while (i<dim&&b[i]!='\n') i++;
	*da=i<dim?i+1:dim;
	return i-inizio;
}

// la differenza fra il .out atteso e l'output ottenuto, mostrata riga per riga:
// "-" e' il file .out, "+" e' cio' che l'esecuzione ha prodotto. Non e' un diff
// minimal: e' la prima cosa che rende utile un fallimento (D3)
static void mostraDifferenza(const char* atteso,size_t na,const char* ottenuto,size_t nb){
	size_t ia=0,ib=0;
	int mostrate=0;
	fprintf(stderr,"  differences between the expected .out and the actual output:\n");
	while (ia<na||ib<nb){
		size_t sa=ia,sb=ib;
		size_t la=prossimaRiga(atteso,na,&ia);
		size_t lb=prossimaRiga(ottenuto,nb,&ib);
		// le righe che combaciano non interessano; quando un file e' finito la
		// sua riga "mancante" va comunque mostrata dall'altro lato
		if (sa<na&&sb<nb&&la==lb&&memcmp(atteso+sa,ottenuto+sb,la)==0) continue;
		if (sa<na) fprintf(stderr,"  - expected: %.*s\n",(int)la,atteso+sa);
		if (sb<nb) fprintf(stderr,"  + actual  : %.*s\n",(int)lb,ottenuto+sb);
		mostrate++;
		if (mostrate>=10){fprintf(stderr,"  ... more differences\n");break;}
	}
	// righe identiche ma byte diversi (per esempio il ritorno a capo finale):
	// la differenza va detta lo stesso, altrimenti il fallimento resta senza
	// nessuna spiegazione visibile
	if (mostrate==0)
		fprintf(stderr,"  same lines but different bytes: expected %ld, actual %ld\n",(long)na,(long)nb);
}

// ------------------------------------------------------------------
// un singolo test (D2, D5, D6)
// ------------------------------------------------------------------

// esegue un test e aggiorna il rapporto: copia il .cpl nell'appoggio, compila
// con ./cpl2-comp, e per un test completo esegue con ./cpl2 catturando il
// solo stdout e confronta con il .out originale. Con soloCompilazione la fase
// di esecuzione salta: il test e' superato appena la compilazione ha esito 0
// (requisito "Test di sola compilazione"). Un qualsiasi passaggio che non riesce
// rende il test fallito e il giro continua con gli altri (requisito "Isolamento
// ed esito di ogni test")
static void confrontaUscita(rapporto* rap,const char* nome,const char* atteso,const char* catturato);
#ifdef _WIN32
static int soloUnix(const char* src);
#endif

static void eseguiTest(const char* dirTest,const char* appoggio,const char* nome,int soloCompilazione,rapporto* rap){
	char src[PERCORSO],dst[PERCORSO],catturato[PERCORSO],atteso[PERCORSO];
	char motivo[PERCORSO+128];
	int rc;

	// copia del sorgente nella directory di appoggio (D5)
	snprintf(src,sizeof src,"%s/%s.cpl",dirTest,nome);
	snprintf(dst,sizeof dst,"%s/%s.cpl",appoggio,nome);
	if (copiaFile(src,dst)!=0){
		snprintf(motivo,sizeof motivo,"cannot copy the source: %s",strerror(errno));
		fallito(rap,nome,motivo);
		return;
	}

	// compilazione con il binario, come farebbe l'utente dalla command line
	// (D2): se il binario non si puo' eseguire, il motivo finisce nel rapporto
	if (eseguibile(BIN_COMPILATORE)!=0){
		snprintf(motivo,sizeof motivo,"%s binary not executable: %s",BIN_COMPILATORE,strerror(errno));
		fallito(rap,nome,motivo);
		return;
	}
	rc=compila(dst);
	if (rc!=0){
		if (rc<0) snprintf(motivo,sizeof motivo,"compilation terminated abnormally");
		else snprintf(motivo,sizeof motivo,"compilation failed (code %d)",rc);
		fallito(rap,nome,motivo);
		return;
	}

	// test di sola compilazione: la riuscita della compilazione e' l'esito, e
	// ./cpl2 non viene mai toccato (requisito "Test di sola
	// compilazione")
	if (soloCompilazione){
		rap->superati++;
		fprintf(stderr,"PASSED %s\n",nome);
		return;
	}

#ifdef _WIN32
	if (soloUnix(src)){
		rap->superati++;
		fprintf(stderr,"PASSED %s (compiled only: it needs Unix)\n",nome);
		return;
	}
#endif

	// esecuzione con ./cpl2 in modalita' normale e senza nessuna opzione
	// di misura (D4): la tabella di nanobench non entra mai nel confronto. Il
	// controllo invece e' sempre completo (--check: tipi, contratti, test): e' l'unica opzione
	// passata, cosi' i test girano nella modalita' piu' rigorosa e un'assegnazione
	// rifiutata fa fallire il test con il codice di uscita dell'interprete
	if (eseguibile(BIN_INTERPRETE_QUI)!=0){
		snprintf(motivo,sizeof motivo,"%s binary not executable: %s",BIN_INTERPRETE_QUI,strerror(errno));
		fallito(rap,nome,motivo);
		return;
	}
	snprintf(catturato,sizeof catturato,"%s/%s.stdout",appoggio,nome);
	// il .pcd glielo si da senza estensione: e' l'interprete ad aggiungere
	// ".pcd", sempre sul file appena prodotto dal compilatore (D2, 3.2).
	// --jit: un modulo importato senza .pcd (o con il .cpl piu' recente) si
	// compila dal suo sorgente con ./cpl2-comp, qualunque sia il nome o il tipo del
	// suo test; il programma principale e' gia' aggiornato e non si ricompila
	// l'interprete gira con la directory di appoggio come directory corrente (change
	// modulo-file): i file che il programma scrive con un percorso relativo finiscono li' e
	// vengono rimossi con essa. Il percorso dell'interprete e' assoluto, cosi' --jit trova il
	// compilatore accanto; la ridirezione e' fuori dalla subshell, relativa alla directory di
	// runtest come il resto
	char radice[PERCORSO];
	if (getcwd(radice,sizeof radice)==NULL){
		snprintf(motivo,sizeof motivo,"cannot read the current directory: %s",strerror(errno));
		fallito(rap,nome,motivo);
		return;
	}
	rc=eseguiInterprete(appoggio,radice,"--check --jit",nome,catturato);
	if (rc!=0){
		if (rc<0) snprintf(motivo,sizeof motivo,"run terminated abnormally");
		else snprintf(motivo,sizeof motivo,"run failed (code %d)",rc);
		fallito(rap,nome,motivo);
		return;
	}

	// confronto byte per byte con il .out originale, nella directory dei test
	// (D3): nessuna normalizzazione, nessuna tolleranza sugli spazi
	snprintf(atteso,sizeof atteso,"%s/%s.out",dirTest,nome);
	confrontaUscita(rap,nome,atteso,catturato);
}

#ifdef _WIN32
// un test che usa comandi, segnali o messaggi di Unix lo dice nella prima riga del sorgente: su Windows si compila
// soltanto
static int soloUnix(const char* src){
	static const char segno[]="-- runtest: unix";
	char b[sizeof segno];
	size_t n=0;
	FILE* f=fopen(src,"rb");
	if (f!=NULL) {n=fread(b,1,sizeof segno-1,f);fclose(f);}
	return n==sizeof segno-1&&memcmp(b,segno,n)==0;
}
#endif

// il risultato catturato confrontato byte per byte con il .out atteso
static void confrontaUscita(rapporto* rap,const char* nome,const char* atteso,const char* catturato){
	{
		size_t na=0,nb=0;
		char* a=leggiFile(atteso,&na);
		char* b=leggiFile(catturato,&nb);
#ifdef _WIN32
		if (b!=NULL) annullaModoTesto(b,&nb);
#endif
		if (a==NULL||b==NULL){
			fallito(rap,nome,"cannot read the .out or the captured output");
		}else if (na==nb&&memcmp(a,b,na)==0){
			rap->superati++;
			fprintf(stderr,"PASSED %s\n",nome);
		}else{
			fallito(rap,nome,"output differs from the .out");
			mostraDifferenza(a,na,b,nb);
		}
		free(a);
		free(b);
	}
}

// ------------------------------------------------------------------
// p-code delle versioni precedenti (change parametri-valore)
// ------------------------------------------------------------------

// <dir>/pcd_vecchi/<x>.pcd + <x>.out: un .pcd scritto da un compilatore di prima, conservato com'e'
// (AGENTS.md: l'interprete esegue il p-code di ogni versione precedente). Si copia (byte per byte)
// in <appoggio>/pcd_vecchi, si esegue senza ricompilarlo e senza --jit, con --typecheck come i
// test completi, e l'uscita si confronta con il .out. Il .cpl accanto, se c'e', e' solo
// documentazione: non si compila mai. Un .pcd senza .out e' un fallimento.
static void eseguiPcdVecchi(const char* dirTest,const char* appoggio,rapporto* rap){
	char dir[PERCORSO],dst[PERCORSO],radice[PERCORSO];
	char** nomi=NULL;
	int n=0,k;
	snprintf(dir,sizeof dir,"%s/pcd_vecchi",dirTest);
	DIR* d=opendir(dir);
	if (d==NULL) return;                    // nessun p-code conservato
	struct dirent* e;
	while ((e=readdir(d))!=NULL){
		if (!finisceCon(e->d_name,".pcd")) continue;
		e->d_name[strlen(e->d_name)-4]='\0';
		if (aggiungi(&nomi,&n,e->d_name)!=0) break;
	}
	closedir(d);
	if (n>1) qsort(nomi,(size_t)n,sizeof(char*),confrontaNomi);
	snprintf(dst,sizeof dst,"%s/pcd_vecchi",appoggio);
	if (creaDirectory(dst)!=0 || getcwd(radice,sizeof radice)==NULL){
		for (k=0;k<n;k++) fallito(rap,nomi[k],"cannot prepare the directory of the kept p-code");
		liberaElenco(nomi,n);
		return;
	}
	for (k=0;k<n;k++){
		char nome[PERCORSO],src[PERCORSO],copia[PERCORSO],atteso[PERCORSO],catturato[PERCORSO];
		snprintf(nome,sizeof nome,"pcd_vecchi/%s",nomi[k]);
		snprintf(src,sizeof src,"%s/%s.pcd",dir,nomi[k]);
		snprintf(copia,sizeof copia,"%s/%s.pcd",dst,nomi[k]);
		snprintf(atteso,sizeof atteso,"%s/%s.out",dir,nomi[k]);
		snprintf(catturato,sizeof catturato,"%s/%s.stdout",dst,nomi[k]);
		if (!eFileRegolare(atteso)){fallito(rap,nome,"kept p-code without a matching .out");continue;}
		if (copiaFile(src,copia)!=0){fallito(rap,nome,"cannot copy the kept p-code");continue;}
		char file[PERCORSO+8];
		snprintf(file,sizeof file,"%s.pcd",nomi[k]);
		int rc=eseguiInterprete(dst,radice,"--typecheck",file,catturato);
		if (rc!=0){
			char motivo[64];
			if (rc<0) snprintf(motivo,sizeof motivo,"run terminated abnormally");
			else snprintf(motivo,sizeof motivo,"run failed (code %d)",rc);
			fallito(rap,nome,motivo);
			continue;
		}
		confrontaUscita(rap,nome,atteso,catturato);
	}
	liberaElenco(nomi,n);
}

int main(int argc,char** argv){
	// la directory dei test e' l'unico posizionale, "test" come default, cosi'
	// l'uso tipico resta il semplice "./runtest" (D8)
	const char* dirTest="test";
	const char* pos[1];
	cliScansione sc;
	int nPos;
	rapporto rap={0,0};
	raccolta rc;
	char appoggio[PERCORSO];
	static char cartellaIpc[PERCORSO+8];
	int k;

	cliInizia(&sc,argc,argv);
	nPos=cliScansiona(&sc,tabOpzioni,1,pos,1);
	if (sc.errore!=CLI_ERRORE_NESSUNO){
		diagOpzione(&sc);
		return 1;
	}
	if (nPos>1){
		fprintf(stderr,"runtest takes at most one directory\n");
		return 1;
	}
	if (nPos==1) dirTest=pos[0];

	if (raccogli(dirTest,&rc)!=0) return 1;

	// un .out senza .cpl e' un incoerenza nominata che conta come fallimento:
	// e' un output atteso che nessuno verifica piu' (requisito "Output atteso
	// senza sorgente")
	for (k=0;k<rc.nOrfani;k++)
		fallito(&rap,rc.orfani[k],"expected output without a matching .cpl");

	// la directory di appoggio del giro: creata prima di eseguire, rimossa alla
	// fine con tutto il suo contenuto, anche in presenza di fallimenti (D5)
	if (creaAppoggio(appoggio,sizeof appoggio)!=0){
		liberaElenco(rc.test,rc.nTest);
		liberaElenco(rc.orfani,rc.nOrfani);
		liberaElenco(rc.soloCompilazione,rc.nSoloCompilazione);
		return 1;
	}
	// change modulo-ipc: i test hanno un elenco dei server tutto loro
	snprintf(cartellaIpc,sizeof cartellaIpc,"%s/ipc",appoggio);
#ifdef _WIN32
	_putenv_s("CPL2_IPC_DIR",cartellaIpc);
#else
	setenv("CPL2_IPC_DIR",cartellaIpc,1);
#endif
	// solo i sorgenti, cosi' ogni import li trova accanto a se': un .pcd lasciato in
	// test/ da una compilazione vecchia non entra mai nel giro, e copiato avrebbe una
	// data nuova che lo farebbe sembrare aggiornato a --jit
	{
		DIR* d2=opendir(dirTest);
		if (d2!=NULL){
			struct dirent* e;
			while((e=readdir(d2))!=NULL){
				if (strcmp(e->d_name,".")==0||strcmp(e->d_name,"..")==0) continue;
				if (finisceCon(e->d_name,".cpl")){
					char s[1024],t[1024];
					snprintf(s,sizeof s,"%s/%s",dirTest,e->d_name);
					snprintf(t,sizeof t,"%s/%s",appoggio,e->d_name);
					copiaFile(s,t);
				}
			}
			closedir(d2);
		}
	}
	// prima i test completi, poi i test di sola compilazione (D5): entrambi gli
	// elenchi sono gia' ordinati per nome, quindi il giro resta deterministico
	for (k=0;k<rc.nTest;k++)
		eseguiTest(dirTest,appoggio,rc.test[k],0,&rap);
	eseguiPcdVecchi(dirTest,appoggio,&rap);  // i p-code conservati delle versioni precedenti
	for (k=0;k<rc.nSoloCompilazione;k++)
		eseguiTest(dirTest,appoggio,rc.soloCompilazione[k],1,&rap);
	rimuoviAppoggio(appoggio);

	liberaElenco(rc.test,rc.nTest);
	liberaElenco(rc.orfani,rc.nOrfani);
	liberaElenco(rc.soloCompilazione,rc.nSoloCompilazione);

	fprintf(stderr,"runtest: %d passed, %d failed\n",rap.superati,rap.falliti);
	return rap.falliti?1:0;
}
