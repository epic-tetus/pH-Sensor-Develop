# 호스트(맥/리눅스) 단위 테스트. 보드 펌웨어 빌드는 platformio.ini 참고.
CC ?= cc
CFLAGS = -std=c99 -Wall -Wextra -Werror -Wno-unused-parameter -O1 -g -Icore/include -Idrivers -Itest
SRC = $(wildcard core/src/*.c) $(wildcard drivers/*.c) test/mock_hal.c test/test_drivers.c test/test_main.c

.PHONY: test clean
test: build/test_host
	./build/test_host

build/test_host: $(SRC) $(wildcard core/include/*.h) $(wildcard drivers/*.h) $(wildcard test/*.h)
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -lm -o $@

clean:
	rm -rf build
