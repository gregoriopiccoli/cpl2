#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

int emit_asm=0;

// destinazione di tutte le funzioni di emissione: stdout in modalita' stdin, il file .pcd
// aperto in modalita' command line. Non puo' essere inizializzato qui con stdout: in C non
// e' un'espressione costante e l'inizializzatore a scope di file non compilerebbe. Ogni
// main() che include emit.c lo assegna per primo (vedi D1 in openspec).
FILE* emit_out;

// il p-code non va subito su emit_out ma si accumula in questo buffer, scritto da emit_flush()
// alla fine di parse(): cosi' un blocco gia' emesso si puo' spostare (emit_rotate), come serve
// alle comprehension, dove l'espressione arriva prima della collezione ma va eseguita nel ciclo.
static char* emit_buf=NULL;
static int emit_len=0,emit_cap=0;

static void emit_printf(const char* fmt, ...){
	va_list ap;
	int n;
	va_start(ap,fmt);
	n=vsnprintf(NULL,0,fmt,ap);
	va_end(ap);
	if (emit_len+n+1>emit_cap){
	  emit_cap=(emit_len+n+1)*2;
	  emit_buf=(char*)realloc(emit_buf,emit_cap);
	}
	va_start(ap,fmt);
	vsnprintf(emit_buf+emit_len,n+1,fmt,ap);
	va_end(ap);
	emit_len+=n;
}

// posizione del prossimo p-code nel buffer
int emit_pos(void){
	return emit_len;
}

// porta il blocco [from,mid) in fondo al buffer, dopo [mid,fine); la lunghezza non cambia,
// quindi le posizioni prese fuori da [from,fine) restano valide
void emit_rotate(int from, int mid){
	int n=mid-from;
	char* tmp;
	if (n<=0 || mid>=emit_len) return;
	tmp=(char*)malloc(n);
	memcpy(tmp,emit_buf+from,n);
	memmove(emit_buf+from,emit_buf+mid,emit_len-mid);
	memcpy(emit_buf+emit_len-n,tmp,n);
	free(tmp);
}

// tronca il buffer a pos (una posizione presa con emit_pos): toglie il p-code emesso dopo
void emit_tronca(int pos){
	if (pos>=0 && pos<=emit_len) emit_len=pos;
}

// scrive su emit_out quanto accumulato e svuota il buffer
void emit_flush(void){
	if (emit_len>0) fwrite(emit_buf,1,emit_len,emit_out);
	emit_len=0;
}

void emit(int pcode){
	if (emit_asm)
	  emit_printf("%s\n",pcodetxt[pcode]);
	else
	  emit_printf("%c\n",(char)(pcode+31));
}

void emit_i(int pcode, int v){
	if (emit_asm)
	  emit_printf("%s %d\n",pcodetxt[pcode],v);
	else
	  emit_printf("%c%d\n",(char)(pcode+31),v);
}

void emit_s(int pcode, const char* v){
	if (emit_asm)
	  emit_printf("%s %s\n",pcodetxt[pcode],v);
	else
	  emit_printf("%c%s\n",(char)(pcode+31),v);
}

int emit_ultimaLinea=-1;    // posizione nel buffer dell'ultima LINE emessa

void emit_line(int v, const char* line){
	emit_ultimaLinea=emit_pos();
	if (emit_asm)
	  emit_printf("%s %d --- %s",pcodetxt[P_LINE],v,line);
	else
	  emit_printf("%c%d\n",(char)(P_LINE+31),v);
}

// inserisce "pcode operando" alla posizione pos (presa con emit_pos), spostando avanti il resto
// (change const-in-coda: i CONST di un var ... const vanno dopo ogni VAR_STORE). Le posizioni
// registrate dopo pos vanno aggiornate da chi chiama, salvo emit_ultimaLinea; restituisce la
// lunghezza della riga inserita
int emit_inserisci(int pos, int pcode, const char* v){
	int inizio=emit_pos();
	emit_s(pcode,v);
	int n=emit_pos()-inizio;
	if (pos<inizio) {
		emit_rotate(pos,inizio);
		if (emit_ultimaLinea>=pos && emit_ultimaLinea<inizio) emit_ultimaLinea+=n;
	}
	return n;
}

// sostituisce sul posto il pcode della riga che comincia a pos: solo nel formato binario, dove il
// pcode e' un carattere e la lunghezza della riga non cambia (STORE -> STORE_INIT)
void emit_cambiaPcode(int pos, int pcode){
	assert(!emit_asm && pos>=0 && pos<emit_len);
	emit_buf[pos]=(char)(pcode+31);
}

// --- corpi separati (change corpi-separati): un pezzo di p-code lascia il buffer e ci torna ---

// toglie dal buffer tutto quello che sta da pos in poi e lo ritorna (da liberare)
char* emit_stacca(int pos, int* len){
	*len=emit_len-pos;
	char* t=(char*)malloc(*len+1);
	memcpy(t,emit_buf+pos,*len);
	t[*len]='\0';
	emit_len=pos;
	if (emit_ultimaLinea>=pos) {               // l'ultima LINE rimasta, se c'e'
		int i=pos;
		emit_ultimaLinea=-1;
		while (i>0 && emit_ultimaLinea<0) {
			int ini=i-1;                       // il '\n' della riga precedente
			while (ini>0 && emit_buf[ini-1]!='\n') ini--;
			if (emit_buf[ini]==(char)(P_LINE+31)) emit_ultimaLinea=ini;
			i=ini;
		}
	}
	return t;
}

// legge la riga di p-code che comincia a pos (senza spostare niente): il pcode, l'operando in out (al
// piu' n-1 caratteri) e la posizione della riga dopo; -1 alla fine del buffer. Solo formato binario
int emit_leggi(int pos, int* pcode, char* out, int n){
	if (pos<0 || pos>=emit_len) return -1;
	int i=pos+1,k=0;
	*pcode=(unsigned char)emit_buf[pos]-31;
	while (i<emit_len && emit_buf[i]!='\n') {
		if (k<n-1) out[k++]=emit_buf[i];
		i++;
	}
	out[k]='\0';
	return i+1;
}

// l'inizio della riga di p-code che precede quella che comincia a pos, -1 se non c'e'
int emit_precedente(int pos){
	if (pos<=0) return -1;
	int i=pos-1;
	while (i>0 && emit_buf[i-1]!='\n') i--;
	return i;
}

// inserisce un pezzo staccato alla posizione pos (emit_pos() per rimetterlo in fondo); come
// emit_inserisci, le altre posizioni registrate dopo pos le aggiorna chi chiama
void emit_inserisciTesto(int pos, const char* t, int len){
	int inizio=emit_pos();
	if (len<=0) return;
	if (emit_len+len+1>emit_cap){
	  emit_cap=(emit_len+len+1)*2;
	  emit_buf=(char*)realloc(emit_buf,emit_cap);
	}
	memcpy(emit_buf+emit_len,t,len);
	emit_len+=len;
	if (pos<inizio) {
		emit_rotate(pos,inizio);
		if (emit_ultimaLinea>=pos && emit_ultimaLinea<inizio) emit_ultimaLinea+=len;
	}
}

void emit_ver(const char* v) {
	if (emit_asm)
	  emit_printf("CPL2 PCODE VER:%s\n",v);
	else
	  emit_printf("#cpl2%s\n",v);
}
