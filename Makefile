CC = cc
CFLAGS = -Wall -Wextra -g -fsanitize=address,undefined

someshell: src/main.o src/tokenizer.o src/strbuf.o
	$(CC) $(CFLAGS) -o $@ $^

TEST_OBJS = tests/tests.o tests/test_strbuf.o tests/test_tokenizer.o

src/main.o src/tokenizer.o tests/test_tokenizer.o: src/tokenizer.h
src/strbuf.o tests/test_strbuf.o: src/strbuf.h
$(TEST_OBJS): tests/tests.h

test_all: $(TEST_OBJS) src/tokenizer.o src/strbuf.o
	$(CC) $(CFLAGS) -o $@ $^

test: test_all
	./test_all

test-debug: test_all
	SOMESHELL_DEBUG=1 ./test_all

clean:
	rm -f src/*.o tests/*.o someshell test_all

.PHONY: test test-debug clean
