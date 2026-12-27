// Verifica del modulo di gestione della command line (cli.c).
//
// File a se' stante con il proprio main(), come gc_test.cpp: non e' citato dal
// Makefile e si costruisce a mano. Serve a provare le tre forme delle opzioni
// (corta, lunga, con valore) e il terminatore "--", che nessuno dei due binari
// esercita ancora: il ciclo e' condiviso, ma l'interprete ha solo un flag e il
// compilatore non ne ha nessuno.
//
// Compilato come C prova che cli.c e' C puro, compilato come C++ prova il
// contrario: e' lo stesso file che finisce dentro parser.c e dentro
// interpreter.cpp.
//
//   cc  -g -O2 cli_test.c -o cli_test      && ./cli_test
//   c++ -g -O2 -x c++ cli_test.c -o cli_cpp && ./cli_cpp

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "cli.c"

// la tabella di prova: un flag con tre grafie e un'opzione con valore, cosi' da
// coprire tutte le forme che il modulo deve riconoscere
#define NOPZIONI_TEST 3

typedef struct {
	int bench;
	const char* out;
	const char* valori[9];
	cliLista path;
	cliOpzione tab[NOPZIONI_TEST];
} ambienteTest;

static ambienteTest a;
static cliScansione s;
static const char* pos[8];
static int nPos;   // numero di percorsi trovati dall'ultima scansione
static int errori=0;

static void ambienteInizia(void){
	a.bench=0;
	a.out=NULL;
	a.tab[0].lungo="bench";
	a.tab[0].corto='b';
	a.tab[0].alias="bench";   // la grafia con un solo trattino e una parola intera
	a.tab[0].descrizione="misura il file invece di eseguirlo una volta";
	a.tab[0].tipo=CLI_OPZIONE;
	a.tab[0].dest=&a.bench;
	a.tab[1].lungo="out";
	a.tab[1].corto='o';
	a.tab[1].alias=NULL;
	a.tab[1].descrizione="scrive il risultato su";
	a.tab[1].tipo=CLI_VALORE;
	a.tab[1].dest=&a.out;
	a.path.v=a.valori;
	a.path.n=0;
	a.tab[2].lungo="path";
	a.tab[2].corto='p';
	a.tab[2].alias=NULL;
	a.tab[2].descrizione="una cartella in piu', ripetibile";
	a.tab[2].tipo=CLI_LISTA;
	a.tab[2].dest=&a.path;
}

// scandisce argv[0]="prog" seguito dagli n argomenti dati, azzerando ogni volta
// lo stato delle opzioni cosi' una prova non lascia traccia sulla successiva
static void scansiona(int n, ...){
	char* argv[9];
	va_list ap;
	int k;
	argv[0]=(char*)"prog";
	va_start(ap,n);
	for (k=0;k<n;k++) argv[k+1]=va_arg(ap,char*);
	va_end(ap);
	ambienteInizia();
	cliInizia(&s,n+1,argv);
	nPos=cliScansiona(&s,a.tab,NOPZIONI_TEST,pos,8);
}

static void verifica(const char* nome,int cond){
	if (cond) printf("ok    %s\n",nome);
	else { printf("FALLITO %s\n",nome); errori++; }
}

static void provaFlag(const char* nome,const char* forma){
	char* argv[9];
	int argc;
	argv[0]=(char*)"prog"; argv[1]=(char*)forma;
	argc=2;
	ambienteInizia();
	cliInizia(&s,argc,argv);
	nPos=cliScansiona(&s,a.tab,NOPZIONI_TEST,pos,8);
	verifica(nome,s.errore==CLI_ERRORE_NESSUNO&&a.bench==1&&nPos==0);
}

static int contaRighe(FILE* f){
	int n=0,c;
	rewind(f);
	while ((c=fgetc(f))!=EOF) if (c=='\n') n++;
	return n;
}

int main(void){
	// --- le tre grafie dello stesso flag
	provaFlag("flag corto -b","-b");
	provaFlag("flag lungo --bench","--bench");
	provaFlag("flag alias -bench","-bench");

	// --- le opzioni si riconoscono in qualunque posizione (D3)
	scansiona(2,"fib.pcd","-b");
	verifica("opzione dopo il percorso",a.bench==1&&nPos==1&&strcmp(pos[0],"fib.pcd")==0);
	scansiona(3,"-b","fib.pcd","primo.pcd");
	verifica("opzione prima di piu' percorsi",a.bench==1&&nPos==2);

	// --- soloPrimo (change modulo-param): dopo il primo percorso non si guarda piu' niente
	{
		char* argv[6]={(char*)"prog",(char*)"-b",(char*)"p.pcd",(char*)"-z",(char*)"--",(char*)"x"};
		ambienteInizia();
		cliInizia(&s,6,argv);
		s.soloPrimo=1;
		nPos=cliScansiona(&s,a.tab,NOPZIONI_TEST,pos,8);
		verifica("soloPrimo: il resto non si guarda",s.errore==CLI_ERRORE_NESSUNO&&a.bench==1&&nPos==1&&s.indice==3);
		argv[1]=(char*)"--"; argv[2]=(char*)"-b";
		ambienteInizia();
		cliInizia(&s,6,argv);
		s.soloPrimo=1;
		nPos=cliScansiona(&s,a.tab,NOPZIONI_TEST,pos,8);
		verifica("soloPrimo dopo --",s.errore==CLI_ERRORE_NESSUNO&&a.bench==0&&nPos==1&&strcmp(pos[0],"-b")==0&&s.indice==3);
	}

	// --- separazione fra opzioni e percorsi
	scansiona(0);
	verifica("nessun argomento",s.errore==CLI_ERRORE_NESSUNO&&nPos==0&&a.bench==0);
	scansiona(1,"fib.pcd");
	verifica("un percorso",s.errore==CLI_ERRORE_NESSUNO&&nPos==1);
	scansiona(3,"a.cpl","b.cpl","c.cpl");
	verifica("tre percorsi",s.errore==CLI_ERRORE_NESSUNO&&nPos==3);

	// troppi percorsi: il numero restituito conta tutti, anche piu' di quanti
	// ne sono stati salvati nel vettore
	{
		const char* pochi[1];
		char* argv[9];
		int ritornati;
		argv[0]=(char*)"prog"; argv[1]=(char*)"a.cpl";
		argv[2]=(char*)"b.cpl"; argv[3]=(char*)"c.cpl";
		ambienteInizia();
		cliInizia(&s,4,argv);
		ritornati=cliScansiona(&s,a.tab,NOPZIONI_TEST,pochi,1);
		verifica("troppi percorsi contati oltre il vettore",ritornati==3&&pochi[0]!=NULL);
	}

	// --- il trattino da solo non e' un'opzione (D3)
	scansiona(1,"-");
	verifica("il solo - resta un percorso",s.errore==CLI_ERRORE_NESSUNO&&nPos==1&&strcmp(pos[0],"-")==0);
	scansiona(2,"-","-b");
	verifica("il solo - non ruba il nome dell'opzione successiva",s.errore!=CLI_ERRORE_NESSUNO||a.bench==1);

	// --- terminatore "--": dopo, tutto e' percorso (D3)
	scansiona(3,"--","-b","fib.pcd");
	verifica("dopo -- tutto percorso",a.bench==0&&nPos==2&&strcmp(pos[0],"-b")==0);
	scansiona(3,"-b","--","fib.pcd");
	verifica("opzione prima di --",a.bench==1&&nPos==1);
	scansiona(2,"--","--");
	verifica("-- come percorso dopo --",a.bench==0&&nPos==1);

	// --- opzioni con valore: dopo '=' e come argomento successivo (D3, D9)
	scansiona(1,"--out=x");
	verifica("valore dopo l'equale",s.errore==CLI_ERRORE_NESSUNO&&a.out!=NULL&&strcmp(a.out,"x")==0);
	scansiona(2,"-o","x");
	verifica("valore come argomento successivo",s.errore==CLI_ERRORE_NESSUNO&&a.out!=NULL&&strcmp(a.out,"x")==0);
	scansiona(3,"-b","--out=x","fib.pcd");
	verifica("flag e valore insieme",a.bench==1&&a.out!=NULL&&strcmp(a.out,"x")==0&&nPos==1);
	scansiona(1,"--out=");
	verifica("valore vuoto accettato",s.errore==CLI_ERRORE_NESSUNO&&a.out!=NULL&&a.out[0]=='\0');
	scansiona(2,"-o","fib.cpl");
	verifica("il valore puo' sembrare un percorso",s.errore==CLI_ERRORE_NESSUNO&&nPos==0&&a.out!=NULL);

	// --- valore mancante (D4)
	scansiona(1,"--out");
	verifica("valore mancante",s.errore==CLI_ERRORE_VALORE&&s.erroreNome!=NULL);

	// --- valore su un flag che non ne vuole
	scansiona(2,"-b=on","fib.pcd");
	verifica("valore su un flag",s.errore==CLI_ERRORE_NONVALORE&&s.erroreValore!=NULL&&strcmp(s.erroreValore,"on")==0);
	scansiona(1,"--bench=on");
	verifica("valore su un flag lungo",s.errore==CLI_ERRORE_NONVALORE);

	// --- i testi dei tre errori, in inglese e uguali per tutti i programmi (D8)
	{
		char msg[200];
		scansiona(1,"-z");
		cliMessaggioErrore(&s,msg,sizeof(msg));
		verifica("testo opzione sconosciuta",strcmp(msg,"unknown option: -z")==0);
		scansiona(1,"--out");
		cliMessaggioErrore(&s,msg,sizeof(msg));
		verifica("testo valore mancante",strcmp(msg,"option --out requires a value")==0);
		scansiona(2,"-b=on","fib.pcd");
		cliMessaggioErrore(&s,msg,sizeof(msg));
		verifica("testo valore non accettato",strcmp(msg,"option -b does not take a value: on")==0);
	}

	// --- opzioni sconosciute
	scansiona(1,"-z");
	verifica("opzione sconosciuta corta",s.errore==CLI_ERRORE_SCONOSCIUTA&&strcmp(s.erroreNome,"-z")==0);
	scansiona(1,"--verbose");
	verifica("opzione sconosciuta lunga",s.errore==CLI_ERRORE_SCONOSCIUTA&&strcmp(s.erroreNome,"--verbose")==0);
	scansiona(1,"-h");
	verifica("-h non e' un flag",s.errore==CLI_ERRORE_SCONOSCIUTA);
	scansiona(1,"--");
	verifica("-- da solo non e' un errore",s.errore==CLI_ERRORE_NESSUNO);
	scansiona(1,"-bxyz");
	verifica("il nome corto non e' un prefisso",s.errore==CLI_ERRORE_SCONOSCIUTA&&a.bench==0);

	// --- un errore ferma la scansione: i percorsi che seguono non vengono
	// raccolti, cosi' nessuno strumento li traduce per meta'
	scansiona(2,"-z","fib.pcd");
	verifica("l'errore ferma la scansione",s.errore==CLI_ERRORE_SCONOSCIUTA&&nPos==0);

	// --- un'opzione ripetibile (change cartella-lib): i valori nell'ordine
	scansiona(6,"--path","x","-p","y","--path=z","fib.pcd");
	verifica("opzione ripetuta",s.errore==CLI_ERRORE_NESSUNO&&a.path.n==3&&strcmp(a.valori[0],"x")==0&&strcmp(a.valori[1],"y")==0&&strcmp(a.valori[2],"z")==0&&nPos==1);
	scansiona(1,"-p");
	verifica("opzione ripetibile senza valore",s.errore==CLI_ERRORE_VALORE&&a.path.n==0);

	// --- le istruzioni d'uso nascono dalla tabella (D8)
	{
		FILE* f=tmpfile();
		int righe;
		ambienteInizia();
		if (f==NULL) { printf("FALLITO tmpfile\n"); errori++; }
		else {
			cliOpzioni(a.tab,NOPZIONI_TEST,f);
			righe=contaRighe(f);
			verifica("una riga di uso per ogni riga di tabella",righe==NOPZIONI_TEST);
			rewind(f);
			{
				char riga[512];
				int primo=1;
				while (fgets(riga,sizeof(riga),f)!=NULL){
					if (primo){
						// tutte e tre le grafie, con il trattino davanti
						// all'alias: la stringa cercata non puo' essere prodotta da
						// "--bench" ne' da "-b", quindi la verifica e' reale
						verifica("l'uso elenca tutte le grafie dell'alias",
							strstr(riga,"--bench, -b, -bench")!=NULL);
						primo=0;
					}
				}
			}
			fclose(f);
		}
	}

	printf("%s: %d verifiche fallite\n",errori==0?"tutto ok":"problemi",errori);
	return errori==0?0:1;
}