all: interpreter compiler asm runtest verify elaborate

interpreter: interpreter.cpp rete.cpp rete.h ipc.cpp pcodes.c pcodes.h cli.c jit.cpp libreria.cpp oggetti.cpp cpl2_native.h cpl2_testo.h cpl2_math.h gc.h gccommon.h basetypes.cpp recycler.h pcodeinterp.h cplobject.h basetypes.h
	c++ -g -O2 interpreter.cpp rete.cpp -o interpreter

compiler: parser.c domande.c traduci.c misto.c costruisci.c cpl2.c cpl2.h pcodes.h pcodes.c emit.c cli.c
	cc parser.c -o compiler
	
cpl2.c: cpl2.gram
	lemon cpl2.gram

asm: asm.c pcodes.h pcodes.c emit.c cli.c
	cc asm.c -o asm

runtest: runtest.c cli.c
	cc runtest.c -o runtest

verify: verify.cpp pcodes.h pcodes.c cli.c
	c++ -g -O2 verify.cpp -o verify

elaborate: elaborate.cpp jit.cpp cli.c pcodes.h
	c++ -std=c++17 -g -O2 elaborate.cpp -o elaborate
