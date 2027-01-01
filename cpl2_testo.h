// cpl2_testo.h: le stringhe e la stampa dei valori semplici (change traduzione-cpp). Lo includono
// l'interprete (i built-in At, RAt, Asc, Chr e i metodi di str) e il C++ generato per le func "native
// auto": un solo codice, cosi' le due versioni non possono divergere. Niente dell'interprete qui: solo
// la libreria standard. Gli errori sono std::domain_error con il messaggio che vede l'utente.
#ifndef CPL2_TESTO_H
#define CPL2_TESTO_H
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <string>
namespace cpl2 { namespace testo {

// un float: la forma piu' corta che riletta da' lo stesso double; senza punto ne' esponente si
// aggiunge .0, cosi' non si confonde mai con un intero (2.0 e non 2)
inline std::string daFloat(double x){
  if (x!=x) return "nan";                                 // senza segno: quello di 0.0/0.0 dipende dal processore
  char buf[64];
  auto [fine,ec]=std::to_chars(buf,buf+sizeof(buf),x);
  std::string r(buf,fine);
  if (r.find_first_of(".eEinfa")==std::string::npos) r+=".0";
  return r;
}

// --- le stringhe come caratteri UTF-8: scritto a mano, senza locale ne' wchar_t, cosi' il
// risultato e' lo stesso su ogni piattaforma

// il carattere che inizia in s[i]: restituisce la sua lunghezza in byte e il code point in cp,
// 0 se da li' non parte un carattere UTF-8 valido (continuazione isolata, sequenza troncata o
// piu' lunga del necessario, surrogato, oltre U+10FFFF)
inline int utf8Carattere(const std::string& s,size_t i,char32_t& cp){
  unsigned char c=s[i];
  int n;
  if (c<0x80)               {cp=c;return 1;}
  else if ((c&0xE0)==0xC0)  {cp=c&0x1F;n=2;}
  else if ((c&0xF0)==0xE0)  {cp=c&0x0F;n=3;}
  else if ((c&0xF8)==0xF0)  {cp=c&0x07;n=4;}
  else return 0;
  if (i+n>s.size()) return 0;
  for (int k=1;k<n;k++) {
    unsigned char d=s[i+k];
    if ((d&0xC0)!=0x80) return 0;
    cp=(cp<<6)|(d&0x3F);
  }
  static const char32_t minimo[5]={0,0,0x80,0x800,0x10000};
  if (cp<minimo[n] || cp>0x10FFFF || (cp>=0xD800 && cp<=0xDFFF)) return 0;
  return n;
}

// la codifica UTF-8 di un code point gia' valido (0..0x10FFFF, niente surrogati): 1-4 byte
inline std::string utf8Codifica(char32_t cp){
  std::string r;
  if (cp<0x80) r+=(char)cp;
  else if (cp<0x800) {r+=(char)(0xC0|(cp>>6));r+=(char)(0x80|(cp&0x3F));}
  else if (cp<0x10000) {r+=(char)(0xE0|(cp>>12));r+=(char)(0x80|((cp>>6)&0x3F));r+=(char)(0x80|(cp&0x3F));}
  else {r+=(char)(0xF0|(cp>>18));r+=(char)(0x80|((cp>>12)&0x3F));r+=(char)(0x80|((cp>>6)&0x3F));r+=(char)(0x80|(cp&0x3F));}
  return r;
}

// 8 byte tutti ASCII a partire da p (il caso piu' comune: si saltano insieme)
inline bool ottoAscii(const std::string& s,size_t i){
  uint64_t w;
  if (s.size()-i<8) return false;
  std::memcpy(&w,s.data()+i,8);
  return (w&0x8080808080808080u)==0;
}
// il numero di caratteri di s; una stringa non valida fa fallire chi la usa
inline size_t utf8Conta(const std::string& s,const std::string& chi){
  size_t n=0;
  char32_t cp=0;
  for (size_t i=0;i<s.size();) {
    if (ottoAscii(s,i)) {i+=8;n+=8;continue;}
    int l=utf8Carattere(s,i,cp);
    if (l==0) throw std::domain_error(chi+": invalid UTF-8 string");
    i+=l;
    n++;
  }
  return n;
}

// l'offset in byte del carattere k (k = numero di caratteri: la fine della stringa); s e'
// gia' stata validata, quindi basta saltare i byte di continuazione
inline size_t utf8Offset(const std::string& s,size_t k){
  size_t i=0;
  for (;i<s.size();i++) {
    if (k>=8 && ottoAscii(s,i)) {k-=8;i+=7;continue;}
    if (((unsigned char)s[i]&0xC0)==0x80) continue;
    if (k==0) return i;
    k--;
  }
  return i;
}

// il numero di caratteri nei primi b byte di una stringa valida
inline size_t utf8Caratteri(const std::string& s,size_t b){
  size_t n=0;
  for (size_t i=0;i<b;i++) if (((unsigned char)s[i]&0xC0)!=0x80) n++;
  return n;
}

inline void utf8Accoda(std::string& r,char32_t cp){
  if (cp<0x80) r+=(char)cp;
  else if (cp<0x800) {r+=(char)(0xC0|(cp>>6));r+=(char)(0x80|(cp&0x3F));}
  else if (cp<0x10000) {r+=(char)(0xE0|(cp>>12));r+=(char)(0x80|((cp>>6)&0x3F));r+=(char)(0x80|(cp&0x3F));}
  else {r+=(char)(0xF0|(cp>>18));r+=(char)(0x80|((cp>>12)&0x3F));r+=(char)(0x80|((cp>>6)&0x3F));r+=(char)(0x80|(cp&0x3F));}
}

// maiuscole e minuscole: lettere ASCII e Latin-1 (U+00E0-U+00FE <-> U+00C0-U+00DE, tranne
// U+00F7 e U+00D7 che non sono lettere); ogni altro carattere resta, anche ß e ÿ, che non hanno
// il corrispondente nel Latin-1
inline char32_t latin1Maiuscola(char32_t c){
  if (c>='a' && c<='z') return c-32;
  if (c>=0xE0 && c<=0xFE && c!=0xF7) return c-32;
  return c;
}
inline char32_t latin1Minuscola(char32_t c){
  if (c>='A' && c<='Z') return c+32;
  if (c>=0xC0 && c<=0xDE && c!=0xD7) return c+32;
  return c;
}
inline std::string utf8Converti(const std::string& s,const std::string& chi,char32_t (*f)(char32_t)){
  utf8Conta(s,chi);
  std::string r;
  r.reserve(s.size());
  char32_t cp=0;
  for (size_t i=0;i<s.size();) {
    i+=utf8Carattere(s,i,cp);
    utf8Accoda(r,f(cp));
  }
  return r;
}

// l'indice 0-based, in caratteri, della occ-esima occorrenza di find in source, contando anche
// quelle sovrapposte; -1 se non c'e'. daFine sceglie la direzione della ricerca. Si cerca in
// byte e si converte: un find UTF-8 valido non combacia mai partendo da un byte di
// continuazione, quindi anche il passo di un byte per le sovrapposte resta corretto.
inline int cercaOccorrenza(const std::string& chi,const std::string& find,const std::string& source,
                           int64_t occ,bool daFine){
  // verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
  if (find.empty()) throw std::domain_error(chi+": find cannot be empty");
  if (occ<1)        throw std::domain_error(chi+": occurrence must be >= 1");
  utf8Conta(find,chi);
  utf8Conta(source,chi);
  size_t p = daFine ? source.rfind(find) : source.find(find);
  for (int64_t k=1; k<occ && p!=std::string::npos; ++k){
    if (daFine) p = (p==0 ? std::string::npos : source.rfind(find,p-1));
    else        p = source.find(find,p+1);                    // +1: conta le sovrapposte
  }
  return p==std::string::npos ? -1 : (int)utf8Caratteri(source,p);
}

// un argomento che conta caratteri non puo' essere negativo
inline void nonNegativo(const char* chi,const char* parametro,int64_t v){
  // verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
  if (v<0) throw std::domain_error(std::string(chi)+": "+parametro+" is negative");
}

inline int64_t At(const std::string& source,const std::string& find,int64_t occurrence){return cercaOccorrenza("At",find,source,occurrence,false);}
inline int64_t RAt(const std::string& source,const std::string& find,int64_t occurrence){return cercaOccorrenza("RAt",find,source,occurrence,true);}

inline int64_t Asc(const std::string& text){
  if (text.empty()) throw std::domain_error("Asc: empty string");
  char32_t cp=0;
  if (utf8Carattere(text,0,cp)==0) throw std::domain_error("Asc: invalid UTF-8 string");
  return (int64_t)cp;
}
inline std::string Chr(int64_t code){
  // verify ripete questa condizione: condizioniBI in verify.cpp (change domini-builtin-verify)
  if (code<0 || code>0x10FFFF || (code>=0xD800 && code<=0xDFFF))
    throw std::domain_error("Chr: invalid code: "+std::to_string(code));
  return utf8Codifica((char32_t)code);
}

inline std::string Left(const std::string& s,int64_t count){
  nonNegativo("Left","count",count);
  size_t n=utf8Conta(s,"Left");
  return s.substr(0,utf8Offset(s,std::min((size_t)count,n)));
}
inline std::string Right(const std::string& s,int64_t count){
  nonNegativo("Right","count",count);
  size_t n=utf8Conta(s,"Right");
  return s.substr(utf8Offset(s,n-std::min((size_t)count,n)));
}
// count assente: fino alla fine; start oltre la fine: stringa vuota
inline std::string Substr(const std::string& s,int64_t start,const std::optional<int64_t>& count){
  nonNegativo("Substr","start",start);
  if (count) nonNegativo("Substr","count",*count);
  size_t n=utf8Conta(s,"Substr");
  size_t da=std::min((size_t)start,n);
  size_t a=count?std::min(da+(size_t)*count,n):n;
  size_t b=utf8Offset(s,da);
  return s.substr(b,utf8Offset(s,a)-b);
}
inline int64_t Len(const std::string& s){return (int64_t)utf8Conta(s,"Len");}
inline std::string Upper(const std::string& s){return utf8Converti(s,"Upper",latin1Maiuscola);}
inline std::string Lower(const std::string& s){return utf8Converti(s,"Lower",latin1Minuscola);}
// solo spazi ASCII: si lavora sui byte
inline std::string Trim(const std::string& s){
  utf8Conta(s,"Trim");
  const char* spazi=" \t\r\n";
  size_t a=s.find_first_not_of(spazi);
  if (a==std::string::npos) return "";
  return s.substr(a,s.find_last_not_of(spazi)-a+1);
}

// --- dal testo al numero (change numeri-dal-testo): tutto il testo, salvo gli spazi intorno, deve essere il numero;
// il separatore e' il punto, qualunque sia la lingua del sistema. false se non lo e' o non e' rappresentabile

// [+-]cifre[.cifre][e[+-]cifre], con almeno una cifra prima dell'esponente; t = il testo senza spazi ne' + davanti
inline bool formaNumero(const std::string& s,std::string& t,bool& intero){
  const char* spazi=" \t\r\n";
  size_t a=s.find_first_not_of(spazi);
  if (a==std::string::npos) return false;
  size_t b=s.find_last_not_of(spazi)+1;
  if (s[a]=='+') {a++; if (a<b && s[a]=='-') return false;}
  t=s.substr(a,b-a);
  size_t k=0,n=t.size(),cifre=0;
  auto leggi=[&]{size_t q=0;while (k<n && t[k]>='0' && t[k]<='9') {k++;q++;} return q;};
  if (k<n && t[k]=='-') k++;
  cifre=leggi();
  intero=true;
  if (k<n && t[k]=='.') {intero=false;k++;cifre+=leggi();}
  if (cifre==0) return false;
  if (k<n && (t[k]=='e' || t[k]=='E')) {
    intero=false;k++;
    if (k<n && (t[k]=='+' || t[k]=='-')) k++;
    if (leggi()==0) return false;
  }
  return k==n;
}
inline bool aInt(const std::string& s,int64_t& v){
  std::string t;bool intero;
  if (!formaNumero(s,t,intero) || !intero) return false;
  auto r=std::from_chars(t.data(),t.data()+t.size(),v);
  return r.ec==std::errc();
}
inline bool aFloat(const std::string& s,double& v){
  std::string t;bool intero;
  if (!formaNumero(s,t,intero)) return false;
  auto r=std::from_chars(t.data(),t.data()+t.size(),v);
  if (r.ec==std::errc()) return true;
  v=std::strtod(t.c_str(),nullptr);                  // fuori intervallo: troppo grande no, troppo piccolo e' 0 (o quasi)
  return std::fabs(v)<1.0;
}
} }
#endif
