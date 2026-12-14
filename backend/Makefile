CC=gcc
FLAGS=

all: backend_gen

backend_gen: grammar.y lexer.l ../preprocessor/preprocessor.c backend_parser.c
	bison -d grammar.y --report=all
	flex lexer.l
	$(CC) $(FLAGS) lex.yy.c grammar.tab.c symbol_table.c ../preprocessor/preprocessor.c backend_parser.c -g -o backend_gen

clean:
	rm -f grammar.tab.c
	rm -f grammar.tab.h
	rm -f lex.yy.c
	rm -f grammar.output
	rm -f backend_gen
	#rm target.*

run:
	./backend_gen d32i.id

#Test the output files
test: target.h target.c
	gcc target.h -c
	gcc target.c -c
