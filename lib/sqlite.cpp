// Il C++ di lib/sqlite.cpl (change libreria-sqlite). Gli oggetti di SQLite restano qui: a cpl2 va un numero, cercato ogni
// volta in una tabella (docs/librerie native in cpl2.md, 7)
#include "sqlite_native.h"
#include <sqlite3.h>
#include <set>
#include <unordered_map>

struct frase_t { sqlite3_stmt* s; int64_t h; };
static std::unordered_map<int64_t, sqlite3*> aperti;
static std::unordered_map<int64_t, frase_t> frasi;
static int64_t ultimo = 0;

static sqlite3* db(int64_t h) {
  auto i = aperti.find(h);
  if (i == aperti.end()) throw cpl2::error("the connection is closed");
  return i->second;
}
// una frase che non c'e' piu' l'ha chiusa la connessione: un ResultSet finito non chiama
static sqlite3_stmt* frase(int64_t s) {
  auto i = frasi.find(s);
  if (i == frasi.end()) throw cpl2::error("the connection is closed");
  return i->second.s;
}
[[noreturn]] static void errore(sqlite3* d) { throw cpl2::error(std::string("sqlite: ") + sqlite3_errmsg(d)); }
static void lega(int64_t s, int rc) { if (rc != SQLITE_OK) errore(sqlite3_db_handle(frase(s))); }

static sqlite3_stmt* compila(sqlite3* d, const std::string& sql) {
  sqlite3_stmt* s = nullptr; const char* resto = nullptr;
  if (sqlite3_prepare_v2(d, sql.c_str(), (int)sql.size() + 1, &s, &resto) != SQLITE_OK) errore(d);
  if (s == nullptr) throw cpl2::error("sqlite: empty statement");
  // dopo la prima frase solo spazi, ; e commenti: SQLite li compila in niente
  while (resto && *resto) {
    sqlite3_stmt* altra = nullptr; const char* dopo = nullptr;
    int rc = sqlite3_prepare_v2(d, resto, -1, &altra, &dopo);
    if (rc != SQLITE_OK || altra) {
      sqlite3_finalize(altra); sqlite3_finalize(s);
      throw cpl2::error("sqlite: only one statement at a time");
    }
    if (dopo == resto) break;
    resto = dopo;
  }
  return s;
}

int64_t sqlite::apri(const std::string& file, bool sola_lettura, int64_t attesa, bool chiavi) {
  sqlite3* d = nullptr;
  int rc = sqlite3_open_v2(file.c_str(), &d, sola_lettura ? SQLITE_OPEN_READONLY : SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
  if (rc != SQLITE_OK) {
    std::string m = d ? sqlite3_errmsg(d) : "out of memory";
    sqlite3_close_v2(d);
    throw cpl2::error("cannot open " + file + ": " + m);
  }
  sqlite3_busy_timeout(d, attesa > 2147483647 ? 2147483647 : (int)attesa);
  sqlite3_db_config(d, SQLITE_DBCONFIG_ENABLE_FKEY, chiavi ? 1 : 0, nullptr);
  aperti[++ultimo] = d;
  return ultimo;
}
void sqlite::chiudi(int64_t h) {
  sqlite3* d = db(h);
  for (auto i = frasi.begin(); i != frasi.end();)
    if (i->second.h == h) { sqlite3_finalize(i->second.s); i = frasi.erase(i); } else ++i;
  sqlite3_close_v2(d);
  aperti.erase(h);
}
int64_t sqlite::prepara(int64_t h, const std::string& sql) {
  sqlite3_stmt* s = compila(db(h), sql);
  frasi[++ultimo] = {s, h};
  return ultimo;
}
void sqlite::lega_int(int64_t s, int64_t i, int64_t v) { lega(s, sqlite3_bind_int64(frase(s), (int)i, v)); }
void sqlite::lega_float(int64_t s, int64_t i, double v) { lega(s, sqlite3_bind_double(frase(s), (int)i, v)); }
void sqlite::lega_testo(int64_t s, int64_t i, const std::string& v) {
  lega(s, sqlite3_bind_text(frase(s), (int)i, v.data(), (int)v.size(), SQLITE_TRANSIENT));
}
int64_t sqlite::parametri(int64_t s) { return sqlite3_bind_parameter_count(frase(s)); }
bool sqlite::passo(int64_t s) {
  switch (sqlite3_step(frase(s))) {
    case SQLITE_ROW: return true;
    case SQLITE_DONE: return false;
    default: errore(sqlite3_db_handle(frase(s)));
  }
}
int64_t sqlite::colonne(int64_t s) { return sqlite3_column_count(frase(s)); }
std::string sqlite::nome(int64_t s, int64_t i) { const char* n = sqlite3_column_name(frase(s), (int)i); return n ? n : ""; }
int64_t sqlite::genere(int64_t s, int64_t i) { return sqlite3_column_type(frase(s), (int)i); }
int64_t sqlite::intero(int64_t s, int64_t i) { return sqlite3_column_int64(frase(s), (int)i); }
double sqlite::reale(int64_t s, int64_t i) { return sqlite3_column_double(frase(s), (int)i); }
std::string sqlite::testo(int64_t s, int64_t i) {
  const char* t = (const char*)sqlite3_column_text(frase(s), (int)i);
  return t ? std::string(t, sqlite3_column_bytes(frase(s), (int)i)) : std::string();
}
// anche due volte, o dopo la chiusura della connessione
void sqlite::finisci(int64_t s) {
  auto i = frasi.find(s);
  if (i == frasi.end()) return;
  sqlite3_finalize(i->second.s);
  frasi.erase(i);
}
int64_t sqlite::modificate(int64_t h) { return sqlite3_changes64(db(h)); }
int64_t sqlite::totale(int64_t h) { return sqlite3_total_changes64(db(h)); }

// SQLite chiede il permesso per ogni cosa che una frase tocca, mentre la compila: basta prenderne nota
static int nota(void* p, int che, const char* a, const char* b, const char*, const char*) {
  auto& s = *static_cast<std::set<std::string>*>(p);
  std::string t = a ? a : "", c = b && *b ? "." + std::string(b) : "";
  if (t.compare(0, 7, "sqlite_") == 0) return SQLITE_OK;
  if (che == SQLITE_DELETE) s.insert("delete " + t);
  else if (che == SQLITE_INSERT) s.insert("insert " + t);
  else if (che == SQLITE_READ) s.insert("read " + t + c);
  else if (che == SQLITE_UPDATE) s.insert("update " + t + c);
  return SQLITE_OK;
}
std::string sqlite::usi(int64_t h, const std::string& sql) {
  sqlite3* d = db(h);
  std::set<std::string> s;
  sqlite3_set_authorizer(d, nota, &s);
  try { sqlite3_finalize(compila(d, sql)); }
  catch (...) { sqlite3_set_authorizer(d, nullptr, nullptr); throw; }
  sqlite3_set_authorizer(d, nullptr, nullptr);
  std::string r;
  for (const std::string& x : s) r += x + "\n";
  return r;
}
