CC = cc
CFLAGS = -Wall -Wextra -g -fsanitize=address,undefined

someshell: src/main.o src/tokenizer.o
	$(CC) $(CFLAGS) -o $@ $^

src/main.o src/tokenizer.o: src/tokenizer.h

test_tokenizer: tests/test_tokenizer.o src/tokenizer.o
	$(CC) $(CFLAGS) -o $@ $^

test: test_tokenizer
	./test_tokenizer

clean:
	rm -f src/*.o tests/*.o someshell test_tokenizer
