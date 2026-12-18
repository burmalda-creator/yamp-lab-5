all: app

app: main.o editorial.o
	gcc -o app main.o editorial.o

main.o: main.c editorial.h
	gcc -c main.c

editorial.o: editorial.c editorial.h
	gcc -c editorial.c

run: app
	./app

clean:
	rm -f main.o editorial.o app
