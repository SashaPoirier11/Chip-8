CFLAGS = -std=c99 -g -Wall -Wconversion -Wextra

.PHONY : clean debug

./chip8 : ./bin/chip8.o ./bin/platform.o ./bin/main.o
	gcc -o ./chip8 ./bin/chip8.o ./bin/platform.o ./bin/main.o $(CFLAGS) $(shell pkg-config --libs sdl2)

./bin/chip8.o : ./src/chip8.c ./src/chip8.h
	gcc $(CFLAGS) -I ./src/ -c ./src/chip8.c -o ./bin/chip8.o

./bin/platform.o : ./src/platform.c ./src/platform.h
	gcc $(CFLAGS) $(shell pkg-config --cflags sdl2) -I ./src/ -c ./src/platform.c -o ./bin/platform.o

./bin/main.o : ./src/main.c ./src/chip8.h ./src/platform.h
	gcc $(CFLAGS) $(shell pkg-config --cflags sdl2) -I ./src/ -c ./src/main.c -o ./bin/main.o

debug :
	gcc $(CFLAGS) -DDEBUG=1 -fsanitize=address,undefined ./src/main.c ./src/chip8.c ./src/platform.c -o ./chip8_debug -I ./src/ $(shell pkg-config --cflags --libs sdl2)



clean :
	-rm ./bin/*.o
	-rm ./chip8
	-rm ./chip8_debug
	
