// SQLite per cpl2. Le dichiarazioni sono scritte qui perche' basti la libreria, senza sqlite3.h: l'interfaccia C di SQLite 3 e' stabile
#include "sqlite_native.h"
#include <map>
#include <set>
extern "C" {
  struct sqlite3; struct sqlite3_stmt;
  int sqlite3_open(const char*, sqlite3**);
  int sqlite3_close_v2(sqlite3*);
  const char* sqlite3_errmsg(sqlite3*);
  int sqlite3_prepare_v2(sqlite3*, const char*, int, sqlite3_stmt**, const char**);
  sqlite3* sqlite3_db_handle(sqlite3_stmt*);
  int sqlite3_bind_int64(sqlite3_stmt*, int, long long);
  int sqlite3_bind_double(sqlite3_stmt*, int, double);
  int sqlite3_bind_text(sqlite3_stmt*, int, const char*, int, void (*)(void*));
  int sqlite3_bind_parameter_count(sqlite3_stmt*);
  int sqlite3_step(sqlite3_stmt*);
  int sqlite3_finalize(sqlite3_stmt*);
  int sqlite3_column_count(sqlite3_stmt*);
  const char* sqlite3_column_name(sqlite3_stmt*, int);
  int sqlite3_column_type(sqlite3_stmt*, int);
  long long sqlite3_column_int64(sqlite3_stmt*, int);
  double sqlite3_column_double(sqlite3_stmt*, int);
  const unsigned char* sqlite3_column_text(sqlite3_stmt*, int);
  int sqlite3_column_bytes(sqlite3_stmt*, int);
  int sqlite3_changes(sqlite3*);
  int sqlite3_set_authorizer(sqlite3*, int (*)(void*, int, const char*, const char*, const char*, const char*), void*);
}
// gli oggetti di SQLite restano qui: a cpl2 va un numero (docs/librerie native in cpl2.md, 7)
static std::map<int64_t, sqlite3*> aperti;
static std::map<int64_t, sqlite3_stmt*> frasi;
static int64_t ultimo = 0;
static sqlite3* db(int64_t h) {
  auto i = aperti.find(h);
  if (i == aperti.end()) throw cpl2::error("the database is closed");
  return i->second;
}
static sqlite3_stmt* frase(int64_t s) {
  auto i = frasi.find(s);
  if (i == frasi.end()) throw cpl2::error("the statement is closed");
  return i->second;
}
static void bene(sqlite3* d, int rc) { if (rc != 0) throw cpl2::error(std::string("sqlite: ") + sqlite3_errmsg(d)); }
static sqlite3_stmt* compila(sqlite3* d, const std::string& sql) {
  sqlite3_stmt* s = nullptr; const char* resto = nullptr;
  bene(d, sqlite3_prepare_v2(d, sql.c_str(), (int)sql.size() + 1, &s, &resto));
  if (s == nullptr) throw cpl2::error("sqlite: empty statement");
  while (resto && (*resto == ' ' || *resto == '\n' || *resto == ';')) resto++;
  if (resto && *resto) { sqlite3_finalize(s); throw cpl2::error("sqlite: only one statement at a time"); }
  return s;
}
int64_t sqlite::apri(const std::string& file) {
  sqlite3* d = nullptr;
  if (sqlite3_open(file.c_str(), &d) != 0) {
    std::string m = d ? sqlite3_errmsg(d) : "out of memory";
    sqlite3_close_v2(d);
    throw cpl2::error("cannot open " + file + ": " + m);
  }
  aperti[++ultimo] = d;
  return ultimo;
}
void sqlite::chiudi(int64_t h) { sqlite3_close_v2(db(h)); aperti.erase(h); }
int64_t sqlite::prepara(int64_t h, const std::string& sql) { frasi[ultimo + 1] = compila(db(h), sql); return ++ultimo; }
void sqlite::lega_int(int64_t s, int64_t i, int64_t v) { bene(sqlite3_db_handle(frase(s)), sqlite3_bind_int64(frase(s), (int)i, v)); }
void sqlite::lega_float(int64_t s, int64_t i, double v) { bene(sqlite3_db_handle(frase(s)), sqlite3_bind_double(frase(s), (int)i, v)); }
void sqlite::lega_testo(int64_t s, int64_t i, const std::string& v) {
  bene(sqlite3_db_handle(frase(s)), sqlite3_bind_text(frase(s), (int)i, v.data(), (int)v.size(), (void (*)(void*))-1));
}
int64_t sqlite::parametri(int64_t s) { return sqlite3_bind_parameter_count(frase(s)); }
bool sqlite::passo(int64_t s) {
  int rc = sqlite3_step(frase(s));
  if (rc == 100) return true;             // SQLITE_ROW
  if (rc == 101) return false;            // SQLITE_DONE
  throw cpl2::error(std::string("sqlite: ") + sqlite3_errmsg(sqlite3_db_handle(frase(s))));
}
int64_t sqlite::colonne(int64_t s) { return sqlite3_column_count(frase(s)); }
std::string sqlite::nome(int64_t s, int64_t i) { return sqlite3_column_name(frase(s), (int)i); }
int64_t sqlite::genere(int64_t s, int64_t i) { return sqlite3_column_type(frase(s), (int)i); }
int64_t sqlite::intero(int64_t s, int64_t i) { return sqlite3_column_int64(frase(s), (int)i); }
double sqlite::reale(int64_t s, int64_t i) { return sqlite3_column_double(frase(s), (int)i); }
std::string sqlite::testo(int64_t s, int64_t i) {
  const char* t = (const char*)sqlite3_column_text(frase(s), (int)i);
  return t ? std::string(t, sqlite3_column_bytes(frase(s), (int)i)) : std::string();
}
void sqlite::finisci(int64_t s) { sqlite3_finalize(frase(s)); frasi.erase(s); }
int64_t sqlite::modificate(int64_t h) { return sqlite3_changes(db(h)); }
// SQLite chiede il permesso per ogni cosa che una frase tocca, mentre la compila: basta prenderne nota
static int nota(void* p, int che, const char* a, const char* b, const char*, const char*) {
  auto& s = *static_cast<std::set<std::string>*>(p);
  std::string t = a ? a : "", c = b && *b ? "." + std::string(b) : "";
  if (t.compare(0, 7, "sqlite_") == 0) return 0;
  if (che == 9) s.insert("delete " + t);
  else if (che == 18) s.insert("insert " + t);
  else if (che == 20) s.insert("read " + t + c);
  else if (che == 23) s.insert("update " + t + c);
  return 0;
}
std::string sqlite::usi(int64_t h, const std::string& sql) {
  sqlite3* d = db(h);
  std::set<std::string> s;
  sqlite3_set_authorizer(d, nota, &s);
  try { sqlite3_finalize(compila(d, sql)); }
  catch (...) { sqlite3_set_authorizer(d, nullptr, nullptr); throw; }
  sqlite3_set_authorizer(d, nullptr, nullptr);
  std::string r;
  for (const std::string& x : s) r += x + ";";
  return r;
}
