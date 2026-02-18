gioco.out: clean controllo.o main.o player.o coccodrilli.o sprite.o suoni.o thread_abs.o
	gcc -g -Wall -O2 controllo.o main.o player.o coccodrilli.o sprite.o suoni.o thread_abs.o -l ncursesw -lSDL2 -lSDL2_mixer -o gioco.out

controllo.o: controllo.c controllo.h
	gcc -c controllo.c

main.o: main.c main.h
	gcc -c main.c

player.o: player.c player.h
	gcc -c player.c

coccodrilli.o: coccodrilli.c coccodrilli.h
	gcc -c coccodrilli.c

sprite.o: sprite.c sprite.h
	gcc -c sprite.c

suoni.o: suoni.c suoni.h
	gcc -c suoni.c

thread_abs.o: thread_abs.c thread_abs.h
	gcc -c thread_abs.c

clean:
	rm -f *.o