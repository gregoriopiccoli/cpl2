// Gli archivi zip del modulo nativo zip (change modulo-zip): vedi archivio.h.
//
// Cercare un file fra centomila deve costare pochi millisecondi. minizip scorre l'indice (la directory centrale, in fondo
// all'archivio) leggendolo un byte alla volta; qui si legge tutto insieme, la prima volta che serve, e si costruisce una
// tabella da nome a posizione. Estrarre passa sempre da minizip (unzGoToFilePos64): zip64, decompressione e CRC sono suoi.
#ifndef _FILE_OFFSET_BITS
#define _FILE_OFFSET_BITS 64
#endif
#include "archivio.h"
#include "sistema.h"
#include "zlib/zlib.h"
#include "zlib/minizip/unzip.h"
#include "zlib/minizip/zip.h"
#include "ankler/unordered_dense.h"
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <string_view>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#include <process.h>
#include <sys/utime.h>
#else
#include <unistd.h>
#include <utime.h>
#endif

namespace archivi {
namespace fs=std::filesystem;
using std::string;
using std::vector;

// i nomi sono UTF-8 su ogni sistema
static fs::path percorsoDi(const string& n){
#ifdef _WIN32
  return fs::u8path(n);
#else
  return fs::path(n);
#endif
}
static string testoDi(const fs::path& p){
#ifdef _WIN32
  auto u=p.generic_u8string();                            // char8_t dal C++20
  return string(u.begin(),u.end());
#else
  return p.string();
#endif
}
static FILE* apriFile(const fs::path& p,const char* modo){return sistema::apri(testoDi(p),modo);}   // non passa ai programmi lanciati
static bool vaiA(FILE* f,uint64_t pos,int da){
#ifdef _WIN32
  return _fseeki64(f,(int64_t)pos,da)==0;
#else
  return fseeko(f,(off_t)pos,da)==0;
#endif
}
static int64_t dove(FILE* f){
#ifdef _WIN32
  return _ftelli64(f);
#else
  return (int64_t)ftello(f);
#endif
}

// --- le funzioni di lettura e scrittura date a minizip: posizioni a 64 bit e nomi UTF-8 anche su Windows
struct flussoFile {
  FILE* f;
  bool segna=false;                        // ricorda in segnata la prossima posizione assoluta
  uint64_t segnata=0;
};
static voidpf ioApri(voidpf opaco,const void* nome,int modo){
  const char* m=(modo&ZLIB_FILEFUNC_MODE_READWRITEFILTER)==ZLIB_FILEFUNC_MODE_READ?"rb":(modo&ZLIB_FILEFUNC_MODE_CREATE)?"w+b":"r+b";
  FILE* f=apriFile(percorsoDi((const char*)nome),m);
  if (f==nullptr) return nullptr;
  flussoFile* s=new flussoFile{f};
  *(void**)opaco=s;
  return s;
}
static uLong ioLeggi(voidpf,voidpf s,void* b,uLong n){return (uLong)fread(b,1,n,((flussoFile*)s)->f);}
static uLong ioScrivi(voidpf,voidpf s,const void* b,uLong n){return (uLong)fwrite(b,1,n,((flussoFile*)s)->f);}
static ZPOS64_T ioDove(voidpf,voidpf s){return (ZPOS64_T)dove(((flussoFile*)s)->f);}
static long ioVai(voidpf,voidpf s,ZPOS64_T pos,int origine){
  flussoFile* x=(flussoFile*)s;
  int da=origine==ZLIB_FILEFUNC_SEEK_CUR?SEEK_CUR:origine==ZLIB_FILEFUNC_SEEK_END?SEEK_END:SEEK_SET;
  if (da==SEEK_SET && x->segna) {x->segnata=pos;x->segna=false;}
  return vaiA(x->f,pos,da)?0:-1;
}
static int ioChiudi(voidpf opaco,voidpf s){
  flussoFile* x=(flussoFile*)s;
  int r=fclose(x->f);
  delete x;
  *(void**)opaco=nullptr;
  return r;
}
static int ioErrore(voidpf,voidpf s){return ferror(((flussoFile*)s)->f);}

// --- nomi

static string conBarre(string n){
  std::replace(n.begin(),n.end(),'\\','/');
  return n;
}
string ultimaParte(const string& nome){
  string n=conBarre(nome);
  while (!n.empty() && n.back()=='/') n.pop_back();
  size_t p=n.rfind('/');
  return p==string::npos?n:n.substr(p+1);
}
bool pericoloso(const string& nome){
  string n=conBarre(nome);
  if (!n.empty() && n[0]=='/') return true;
#ifdef _WIN32
  if (n.find(':')!=string::npos) return true;
#endif
  for (size_t da=0;da<=n.size();) {
	size_t a=n.find('/',da);
	if (a==string::npos) a=n.size();
	if (n.compare(da,a-da,"..")==0) return true;
	da=a+1;
  }
  return false;
}
static bool nomeDiFile(const string& n){return !n.empty() && n!="." && n!=".." && n.find('\0')==string::npos;}

// --- l'indice

struct voce {
  uint64_t posizione;                      // della voce nell'indice, per unzGoToFilePos64
  size_t da;                               // il nome: byte da..da+lungo di dati
  uint32_t lungo;
};
struct tabella {
  string dati;                             // l'indice com'e' nel file, o i soli nomi (indiceDaMinizip)
  vector<voce> voci;
  ankerl::unordered_dense::map<std::string_view,uint32_t> nomi;     // le chiavi puntano in dati
  bool buona=false;
  std::string_view nome(const voce& v) const {return std::string_view(dati.data()+v.da,v.lungo);}
  void cataloga(){
	nomi.clear();
	nomi.reserve(voci.size());
	for (size_t i=0;i<voci.size();i++) nomi[nome(voci[i])]=(uint32_t)i;      // l'ultima di due uguali
  }
};

archivio::archivio(){}
archivio::~archivio(){chiudi();}

bool archivio::apri(const string& file,char m){
  errore.clear();
  troppiAperti=false;
  if (file.empty() || file.find('\0')!=string::npos) return fallita("invalid file name");
  zlib_filefunc64_def io={ioApri,ioLeggi,ioScrivi,ioDove,ioVai,ioChiudi,ioErrore,&flusso};
  std::error_code ec;
  fs::path p=percorsoDi(file);
  if (m!='w') {
	// minizip dice solo se riesce: qui il motivo
	FILE* f=apriFile(p,m=='r'?"rb":"r+b");
	if (f==nullptr) {troppiAperti=errno==EMFILE || errno==ENFILE;return fallita("cannot open "+file+": "+strerror(errno));}
	fclose(f);
	if (!fs::is_regular_file(p,ec)) return fallita(file+": not a regular file");
  }
  errno=0;
  if (m=='r') unz=unzOpen2_64(file.c_str(),&io);
  else zip=zipOpen2_64(file.c_str(),m=='w'?APPEND_STATUS_CREATE:m=='a'?APPEND_STATUS_ADDINZIP:APPEND_STATUS_CREATEAFTER,nullptr,&io);
  if (unz==nullptr && zip==nullptr) {
	if (m=='w') {troppiAperti=errno==EMFILE || errno==ENFILE;return fallita("cannot open "+file+": "+strerror(errno));}
	return fallita(file+": not a zip archive");
  }
  nome=file;
  modo=m;
  rotto=false;
  percorso=testoDi(fs::absolute(p,ec));
  return true;
}

bool archivio::chiudi(){
  if (modo==0) return true;
  bool ok=true;
  if (unz!=nullptr) unzClose(unz);
  else ok=zipClose(zip,nullptr)==ZIP_OK && !rotto;
  unz=zip=nullptr;
  t.reset();
  modo=0;
  nome.clear();
  errore.clear();
  return ok || fallita("cannot write the archive");
}

static unsigned due(const char* p){return (unsigned char)p[0]|(unsigned)(unsigned char)p[1]<<8;}

bool archivio::indice(){
  if (t!=nullptr) return t->buona || fallita("the archive index is damaged");
  t.reset(new tabella());
  unz_global_info64 g;
  if (unzGetGlobalInfo64(unz,&g)!=UNZ_OK) return fallita("the archive index is damaged");
  if (g.number_entry==0) {t->buona=true;return true;}
  flussoFile* s=(flussoFile*)flusso;
  s->segna=true;
  if (unzGoToFirstFile(unz)!=UNZ_OK) return fallita("the archive index is damaged");
  const uint64_t base=unzGetOffset64(unz);
  // da qui in poi si legge direttamente: minizip si riposiziona da solo a ogni operazione. I byte che servono non si
  // sanno prima: si stimano dal numero di voci, e di solito basta una lettura
  string& d=t->dati;
  bool finito=false;
  auto servono=[&](size_t n){              // i primi n byte dell'indice sono in d?
	while (d.size()<n && !finito) {
	  size_t prima=d.size(),altri=std::max<size_t>(n-prima,prima==0?(size_t)std::min<uint64_t>(g.number_entry,1000000)*112+4096:prima);
	  altri=std::min<size_t>(altri,(size_t)64<<20);
	  altri=std::max<size_t>(altri,std::min<size_t>(n-prima,(size_t)64<<20));
	  d.resize(prima+altri);
	  size_t letti=fread(&d[prima],1,altri,s->f);
	  d.resize(prima+letti);
	  if (letti<altri) finito=true;
	}
	return d.size()>=n;
  };
  bool buono=!s->segna && vaiA(s->f,s->segnata,SEEK_SET);
  s->segna=false;
  size_t k=0;
  t->voci.reserve((size_t)std::min<uint64_t>(g.number_entry,1000000));
  for (uint64_t i=0;buono && i<g.number_entry;i++) {
	if (!servono(k+46) || memcmp(&d[k],"PK\1\2",4)!=0) {buono=false;break;}
	size_t ln=due(&d[k+28]),le=due(&d[k+30]),lc=due(&d[k+32]);
	if (!servono(k+46+ln+le+lc)) {buono=false;break;}
	t->voci.push_back({base+k,k+46,(uint32_t)ln});
	k+=46+ln+le+lc;
  }
  clearerr(s->f);
  if (!buono && !indiceDaMinizip()) return fallita("the archive index is damaged");
  t->cataloga();
  t->buona=true;
  return true;
}

// la via lenta, con le sole funzioni di minizip, se l'indice non e' come ci si aspetta
bool archivio::indiceDaMinizip(){
  t->dati.clear();
  t->voci.clear();
  vector<char> b(65536+1);
  int e=unzGoToFirstFile(unz);
  for (;e==UNZ_OK;e=unzGoToNextFile(unz)) {
	unz_file_info64 i;
	unz64_file_pos p;
	if (unzGetCurrentFileInfo64(unz,&i,b.data(),(uLong)b.size(),nullptr,0,nullptr,0)!=UNZ_OK || unzGetFilePos64(unz,&p)!=UNZ_OK) return false;
	size_t n=std::min<size_t>(i.size_filename,b.size()-1);
	t->voci.push_back({p.pos_in_zip_directory,t->dati.size(),(uint32_t)n});
	t->dati.append(b.data(),n);
  }
  return e==UNZ_END_OF_LIST_OF_FILE;
}

size_t archivio::voci(){return indice()?t->voci.size():0;}
string archivio::nomeVoce(size_t v){return string(t->nome(t->voci[v]));}
int64_t archivio::trova(const string& n){
  if (!indice()) return -1;
  auto i=t->nomi.find(std::string_view(n));
  if (i==t->nomi.end() && n.find('\\')!=string::npos) {
	string b=conBarre(n);
	i=t->nomi.find(std::string_view(b));
  }
  if (i==t->nomi.end()) {errore="file '"+n+"' not found";return -1;}
  return i->second;
}
bool archivio::vai(size_t v){
  unz64_file_pos p={t->voci[v].posizione,v};
  return unzGoToFilePos64(unz,&p)==UNZ_OK || fallita("'"+nomeVoce(v)+"': the archive index is damaged");
}
bool archivio::crc(size_t v,uint32_t& c){
  unz_file_info64 i;
  if (!vai(v) || unzGetCurrentFileInfo64(unz,&i,nullptr,0,nullptr,0,nullptr,0)!=UNZ_OK) return false;
  c=(uint32_t)i.crc;
  return true;
}

// il contenuto della voce a pezzi a scrivi(byte, quanti). minizip controlla il CRC alla chiusura, e solo se i byte sono
// arrivati tutti: quanti dovevano essere si controlla qui
template<class F> bool archivio::copia(size_t v,F scrivi){
  unz_file_info64 i;
  if (!vai(v)) return false;
  string chi="'"+nomeVoce(v)+"': ";
  if (unzGetCurrentFileInfo64(unz,&i,nullptr,0,nullptr,0,nullptr,0)!=UNZ_OK) return fallita(chi+"the archive index is damaged");
  if (i.flag&1) return fallita(chi+"the file is encrypted");
  if (i.compression_method!=0 && i.compression_method!=Z_DEFLATED)
	return fallita(chi+"unsupported compression method "+std::to_string(i.compression_method));
  if (unzOpenCurrentFile(unz)!=UNZ_OK) return fallita(chi+"the data are damaged");
  struct chiusura {unzFile u; ~chiusura(){if (u) unzCloseCurrentFile(u);}} c{unz};      // anche se scrivi lancia
  char b[65536];
  uint64_t tot=0;
  int r;
  bool ok=true;
  while (ok && (r=unzReadCurrentFile(unz,b,sizeof b))>0) {
	tot+=(unsigned)r;
	ok=scrivi(b,(size_t)r);
  }
  c.u=nullptr;
  int e=unzCloseCurrentFile(unz);
  if (!ok) return false;                   // l'errore l'ha dato scrivi
  if (r<0 || e!=UNZ_OK || tot!=i.uncompressed_size) return fallita(chi+"the data are damaged");
  return true;
}

bool archivio::leggi(size_t v,string& r){
  errore.clear();
  r.clear();
  return copia(v,[&](const char* b,size_t n){r.append(b,n);return true;});
}

static void mettiData(const fs::path& p,const unz_file_info64& i){
  if (i.dosDate==0) return;
  struct tm q;
  memset(&q,0,sizeof q);
  q.tm_year=i.tmu_date.tm_year-1900;
  q.tm_mon=i.tmu_date.tm_mon;
  q.tm_mday=i.tmu_date.tm_mday;
  q.tm_hour=i.tmu_date.tm_hour;
  q.tm_min=i.tmu_date.tm_min;
  q.tm_sec=i.tmu_date.tm_sec;
  q.tm_isdst=-1;
  time_t x=mktime(&q);
  if (x==(time_t)-1) return;
#ifdef _WIN32
  struct __utimbuf64 u={time(nullptr),x};
  _wutime64(p.c_str(),&u);
#else
  struct utimbuf u={time(nullptr),x};
  utime(p.c_str(),&u);
#endif
}

bool archivio::estrai(size_t v,const string& dest,bool touch){
  errore.clear();
  if (dest.empty() || dest.find('\0')!=string::npos) return fallita("invalid file name");
  fs::path p=percorsoDi(dest);
  std::error_code ec;
  if (cartella(nomeVoce(v))) {
	fs::create_directories(p,ec);
	return fs::is_directory(p,ec) || fallita("cannot create "+dest);
  }
  if (cartella(dest) || fs::is_directory(p,ec)) return fallita("cannot create "+dest+": it is a directory");
  if (p.has_parent_path()) {
	fs::create_directories(p.parent_path(),ec);
	if (!fs::is_directory(p.parent_path(),ec)) return fallita("cannot create "+testoDi(p.parent_path()));
  }
  // si scrive accanto, e il nome vero arriva solo dopo il controllo del CRC: un file che c'era non si perde mai
  static std::atomic<unsigned> contatore{0};
  fs::path q=p.parent_path()/percorsoDi(".cpl2zip-"+std::to_string((long)getpid())+"-"+std::to_string(contatore++));
  FILE* f=apriFile(q,"wb");
  if (f==nullptr) return fallita("cannot create "+dest+": "+strerror(errno));
  bool ok=copia(v,[&](const char* b,size_t n){return fwrite(b,1,n,f)==n || fallita("cannot write "+dest+": "+strerror(errno));});
  if (fclose(f)!=0 && ok) ok=fallita("cannot write "+dest+": "+strerror(errno));
  if (ok && !touch) {
	unz_file_info64 i;
	if (unzGetCurrentFileInfo64(unz,&i,nullptr,0,nullptr,0,nullptr,0)==UNZ_OK) mettiData(q,i);
  }
  if (ok) {
	fs::rename(q,p,ec);
	if (ec) ok=fallita("cannot create "+dest+": "+ec.message());
  }
  if (!ok) {std::error_code e2;fs::remove(q,e2);}
  return ok;
}

bool archivio::estraiTutto(const string& radice,const vector<string>* quali,bool percorsi,bool touch,bool pericolosi){
  errore.clear();
  errori=0;
  if (!indice()) {errori=1;return false;}
  string primo,base=radice.empty()?"./":conBarre(radice)+"/";
  auto esito=[&](bool ok){if (!ok) {errori++;if (primo.empty()) primo=errore;}};
  // la radice si crea sempre, anche se l'archivio e' vuoto
  std::error_code ec;
  fs::create_directories(percorsoDi(base),ec);
  if (!fs::is_directory(percorsoDi(base),ec)) {errori=1;return fallita("cannot create "+radice);}
  size_t n=quali!=nullptr?quali->size():t->voci.size();
  for (size_t i=0;i<n;i++) {
	int64_t v=quali!=nullptr?trova((*quali)[i]):(int64_t)i;
	if (v<0) {esito(false);continue;}
	string nv=nomeVoce((size_t)v),d=conBarre(nv);
	if (!percorsi) {
	  if (cartella(nv)) continue;          // tutto finisce in radice: le cartelle non servono
	  d=ultimaParte(nv);
	  if (!nomeDiFile(d)) {esito(fallita("invalid name: "+nv));continue;}
	} else if (!pericolosi && pericoloso(nv)) {esito(fallita("unsafe name: "+nv));continue;}
	esito(estrai((size_t)v,base+d,touch));
  }
  errore=primo;
  return errori==0;
}

// --- scrittura

static bool dataDi(const fs::path& p,tm_zip& z){
#ifdef _WIN32
  struct _stat64 s;
  if (_wstat64(p.c_str(),&s)!=0) return false;
#else
  struct stat s;
  if (stat(p.c_str(),&s)!=0) return false;
#endif
  time_t x=s.st_mtime;
  struct tm q;
#ifdef _WIN32
  if (localtime_s(&q,&x)!=0) return false;
#else
  if (localtime_r(&x,&q)==nullptr) return false;
#endif
  z.tm_sec=q.tm_sec;z.tm_min=q.tm_min;z.tm_hour=q.tm_hour;
  z.tm_mday=q.tm_mday;z.tm_mon=q.tm_mon;z.tm_year=q.tm_year+1900;
  if (z.tm_year<1980) {z.tm_sec=z.tm_min=z.tm_hour=z.tm_mon=0;z.tm_mday=1;z.tm_year=1980;}       // il formato comincia li'
  if (z.tm_year>2107) z.tm_year=2107;
  return true;
}

bool archivio::aggiungi(const string& file,const string& come,int livello){
  errore.clear();
  if (rotto) return fallita("cannot write the archive");
  string n=conBarre(come.empty()?ultimaParte(file):come);
  if (file.empty() || file.find('\0')!=string::npos) return fallita("invalid file name");
  if (n.empty() || n.find('\0')!=string::npos || n.size()>65534) return fallita("invalid name: "+n);
  fs::path p=percorsoDi(file);
  std::error_code ec;
  const bool dir=fs::is_directory(p,ec);
  FILE* f=nullptr;
  uint64_t lungo=0;
  if (!dir) {
	f=apriFile(p,"rb");
	if (f==nullptr) return fallita("cannot open "+file+": "+strerror(errno));
	lungo=fs::file_size(p,ec);
	if (ec) lungo=0;
	if (fs::equivalent(p,percorsoDi(percorso),ec)) {fclose(f);return fallita("cannot add the archive to itself");}
	while (!n.empty() && n.back()=='/') n.pop_back();
	if (n.empty()) {fclose(f);return fallita("invalid name: "+come);}
  } else if (n.back()!='/') n+='/';
  zip_fileinfo z;
  memset(&z,0,sizeof z);
  if (!dataDi(p,z.tmz_date)) {z.tmz_date.tm_mday=1;z.tmz_date.tm_year=1980;}
  if (dir) z.external_fa=0x10;             // l'attributo di cartella del formato
  bool ascii=std::all_of(n.begin(),n.end(),[](char c){return (unsigned char)c<128;});
  const int metodo=dir || livello==0?0:Z_DEFLATED;
  bool ok=zipOpenNewFileInZip4_64(zip,n.c_str(),&z,nullptr,0,nullptr,0,nullptr,metodo,livello,0,-MAX_WBITS,DEF_MEM_LEVEL,
                                  Z_DEFAULT_STRATEGY,nullptr,0,0,ascii?0:0x800,lungo>=0xf0000000u?1:0)==ZIP_OK;
  if (!ok) rotto=true;
  bool letto=true;
  if (ok && !dir) {
	char b[65536];
	size_t r;
	while (ok && (r=fread(b,1,sizeof b,f))>0) ok=zipWriteInFileInZip(zip,b,(unsigned)r)==ZIP_OK;
	letto=!ferror(f);
	if (!ok) rotto=true;
  }
  if (f!=nullptr) fclose(f);
  if (rotto) {zipCloseFileInZip(zip);return fallita("cannot write the archive");}
  if (zipCloseFileInZip(zip)!=ZIP_OK) {rotto=true;return fallita("cannot write the archive");}
  return letto || fallita("cannot read "+file);
}

static bool elenca(const string& base,const string& sotto,const string& filtro,bool ricorsivo,bool vuote,vector<string>& r){
  std::error_code ec;
  fs::directory_iterator i(percorsoDi(base+sotto),ec),fine;
  if (ec) return false;
  bool ok=true;
  for (;!ec && i!=fine;i.increment(ec)) {
	string n=testoDi(i->path().filename());
	std::error_code e2;
	if (i->is_directory(e2)) {
	  if (!ricorsivo || i->is_symlink(e2)) continue;                        // un collegamento potrebbe tornare indietro
	  size_t prima=r.size();
	  if (!elenca(base,sotto+n+"/",filtro,true,vuote,r)) ok=false;
	  if (vuote || r.size()>prima) r.push_back(sotto+n+"/");
	} else if (i->is_regular_file(e2) && sistema::somiglia(n.c_str(),filtro.c_str())) r.push_back(sotto+n);
  }
  return ok && !ec;
}

bool archivio::aggiungiTutto(const string* dir,const string& filtro,const vector<string>& altri,bool ricorsivo,bool vuote,
                             bool percorsi,const string& prefisso,int livello){
  errore.clear();
  errori=0;
  string primo,pre=conBarre(prefisso);
  if (!pre.empty() && pre.back()!='/') pre+='/';
  auto esito=[&](bool ok){if (!ok) {errori++;if (primo.empty()) primo=errore;}};
  auto metti=[&](const string& file,const string& n){
	if (!percorsi && cartella(n)) return;
	esito(aggiungi(file,percorsi?pre+n:ultimaParte(n),livello));
  };
  for (const string& f:altri) metti(f,f);
  if (dir!=nullptr) {
	string base=conBarre(*dir);
	if (base.empty()) base="./";
	else if (base.back()!='/') base+='/';
	vector<string> v;
	if (!elenca(base,"",filtro,ricorsivo,vuote,v)) esito(fallita("cannot read the directory "+*dir));
	std::sort(v.begin(),v.end());
	string mio=ultimaParte(percorso);
	for (const string& n:v) {
	  std::error_code ec;
	  if (ultimaParte(n)==mio && fs::equivalent(percorsoDi(base+n),percorsoDi(percorso),ec)) continue;       // l'archivio stesso
	  metti(base+n,n);
	}
  }
  errore=primo;
  return errori==0;
}

bool crcFile(const string& file,uint32_t& c){
  std::error_code ec;
  fs::path p=percorsoDi(file);
  if (file.find('\0')!=string::npos || !fs::is_regular_file(p,ec)) return false;
  FILE* f=apriFile(p,"rb");
  if (f==nullptr) return false;
  uLong r=crc32(0,nullptr,0);
  unsigned char b[65536];
  size_t n;
  while ((n=fread(b,1,sizeof b,f))>0) r=crc32(r,b,(uInt)n);
  bool ok=!ferror(f);
  fclose(f);
  c=(uint32_t)r;
  return ok;
}

}
