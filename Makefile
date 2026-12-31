# le librerie scritte in cpl2 (change libreria-tui): i loro .pcd non vanno in git
LIB=$(patsubst %.cpl,%.pcd,$(wildcard lib/*.cpl))

all: cpl2 cpl2-comp cpl2-asm runtest cpl2-verify cpl2-elaborate $(LIB) lib/sqlite.so

lib/%.pcd: lib/%.cpl cpl2-comp
	./cpl2-comp $<

# il C++ di lib/sqlite (change libreria-sqlite): serve il pacchetto di sviluppo di SQLite. Senza, il resto di cpl2 va lo stesso
lib/sqlite.so: lib/sqlite.pcd lib/sqlite.cpp cpl2_native.h
	@if echo '#include <sqlite3.h>' | $${CXX:-c++} -fsyntax-only -x c++ - 2>/dev/null; then \
	  echo ./cpl2-comp --build lib/sqlite.cpl; ./cpl2-comp --build lib/sqlite.cpl; \
	else echo "note: lib/sqlite is not built: the SQLite development package (libsqlite3-dev) is missing"; fi

cpl2: interpreter.cpp turni.cpp attesa.h predefiniti.h timer.h tempo.cpp rete.cpp rete.h archivio.cpp archivio.h sistema.cpp sistema.h terminale.cpp terminale.h zlib/libzcpl2.a ipc.cpp pcodes.c pcodes.h cli.c ricerca.cpp jit.cpp libreria.cpp oggetti.cpp cpl2_native.h cpl2_testo.h cpl2_math.h gc.h gccommon.h basetypes.cpp recycler.h pcodeinterp.h cplobject.h basetypes.h
	c++ -g -O2 -pthread -Izlib interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib/libzcpl2.a -o cpl2

# zlib e minizip per il modulo zip (change modulo-zip): i sorgenti di zlib/, senza modifiche. NOCRYPT: niente password
ZLIB=adler32 compress crc32 deflate inffast inflate inftrees trees uncompr zutil
MINIZIP=ioapi unzip zip
zlib/libzcpl2.a: $(ZLIB:%=zlib/%.o) $(MINIZIP:%=zlib/minizip/%.o)
	rm -f $@
	ar rcs $@ $^

zlib/%.o: zlib/%.c $(wildcard zlib/*.h) $(wildcard zlib/minizip/*.h)
	cc -O2 -D_FILE_OFFSET_BITS=64 -DHAVE_UNISTD_H -DNOCRYPT -DNOUNCRYPT -Izlib -c $< -o $@

# i nomi predefiniti scritti in cpl2 (change sort-e-compare): il p-code come array di byte, committato come cpl2.c
predefiniti.h: predefiniti.cpl cpl2-comp
	./cpl2-comp < predefiniti.cpl > predefiniti.tmp
	(echo "// generato da make: il p-code di predefiniti.cpl"; echo "static const unsigned char thePredefiniti[]={"; od -An -v -tu1 predefiniti.tmp | sed 's/  */ /g;s/^ //;s/ *$$//;s/ /,/g;s/$$/,/'; echo "0};") > $@
	rm -f predefiniti.tmp

# la classe time.Timer (change modulo-time), allo stesso modo
timer.h: timer.cpl cpl2-comp
	./cpl2-comp < timer.cpl > timer.tmp
	(echo "// generato da make: il p-code di timer.cpl"; echo "static const unsigned char thePcodeTimer[]={"; od -An -v -tu1 timer.tmp | sed 's/  */ /g;s/^ //;s/ *$$//;s/ /,/g;s/$$/,/'; echo "0};") > $@
	rm -f timer.tmp

cpl2-comp: parser.c domande.c traduci.c misto.c costruisci.c cpl2.c cpl2.h pcodes.h pcodes.c emit.c cli.c
	cc parser.c -o cpl2-comp
	
cpl2.c: cpl2.gram
	lemon cpl2.gram

cpl2-asm: asm.c pcodes.h pcodes.c emit.c cli.c
	cc asm.c -o cpl2-asm

runtest: runtest.c cli.c
	cc runtest.c -o runtest

cpl2-verify: verify.cpp timer.h pcodes.h pcodes.c cli.c ricerca.cpp
	c++ -g -O2 verify.cpp -o cpl2-verify

cpl2-elaborate: elaborate.cpp ricerca.cpp jit.cpp cli.c pcodes.h
	c++ -std=c++17 -g -O2 elaborate.cpp -o cpl2-elaborate
