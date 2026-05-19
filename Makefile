all: my_mouse

my_mouse: my_mouse.o
	gcc -Wall -Wextra -Werror -o my_mouse my_mouse.o


my_mouse.o: my_mouse.c
	gcc -Wall -Wextra -Werror -c my_mouse.c

clean:
	rm -f *.o

fclean: clean
	rm -f my_mouse

re: fclean all