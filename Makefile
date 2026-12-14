ARCH ?= moxie
CC ?= gcc
CFLAGS ?= -g

all: backend_gen generate_backend grammar internals helper_f arch compile_grammar lexer preprocessor libs obj_file main

backend_gen: backend/*
	@$(MAKE) -C backend/
	mkdir -p build/bin

generate_backend: backend_gen
	./backend/backend_gen arch/${ARCH}/$(ARCH).id -p build/

grammar: grammar.y libs/terminal_colors.h
	bison -y -d grammar.y

internals: internals.c internals.h internals_backend.c internals_backend.h 
	$(CC) $(CFLAGS) internals.c -c
	$(CC) $(CFLAGS) internals_backend.c -c

helper_f: helper_f.c
	$(CC) $(CFLAGS) helper_f.c -c

arch: build/target.c
	$(CC) $(CFLAGS) build/target.c -c

obj_file: obj_file.c obj_file.h
	$(CC) $(CFLAGS) obj_file.c -c

compile_grammar: grammar.y libs/terminal_colors.h
	$(CC) $(CFLAGS) y.tab.c -c

lexer: lexer.l
	flex lexer.l
	$(CC) $(CFLAGS) lex.yy.c -c

preprocessor: preprocessor/preprocessor.h preprocessor/preprocessor.c
	$(CC) $(CFLAGS) preprocessor/preprocessor.c -c

libs: libs/file_table.c libs/file_table.h libs/symbol_table.o libs/arg_table.c libs/arg_table.h libs/bin_buffer.c libs/bin_buffer.o
	$(CC) $(CFLAGS) libs/file_table.c -c
	$(CC) $(CFLAGS) libs/symbol_table.c -c
	$(CC) $(CFLAGS) libs/arg_table.c -c
	$(CC) $(CFLAGS) libs/bin_buffer.c -g -c


main: main.c libs/terminal_colors.h libs/file_table.o libs/file_table.c libs/symbol_table.o libs/symbol_table.c internals.o target.o preprocessor.o obj_file.o helper_f.o
	$(CC) $(CFLAGS) main.c lex.yy.o y.tab.o libs/file_table.o libs/symbol_table.o libs/bin_buffer.o internals.o internals_backend.o arg_table.o target.o preprocessor.o obj_file.o helper_f.o -g -o build/bin/dasm

clean:
	rm -f *.o
	rm -f *.tab.c
	rm -f *.tab.h
	rm -f *.yy.c
	rm -f *.gch
	rm -f libs/*.o
ifneq (,$(wildcard dasm))
	rm -f dasm
endif
ifneq (,$(wildcard build/))
	rm -f -r build
endif
	@$(MAKE) clean -C backend/
