.PHONY: clean

CXX = clang++

CXXFLAGS = -std=c++23 -Wall

INCLUDE_DIRS = -I/opt/homebrew/Cellar/libcoap/4.3.5b/include -I.

LDFLAGS = -L/opt/homebrew/Cellar/libcoap/4.3.5b/lib

LDLIBS = -lcoap-3-openssl

build/bin/client: build/obj/client.o
	$(CXX) $(LDFLAGS) build/obj/client.o -o build/bin/client $(LDLIBS)

build/obj/client.o: src/client.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE_DIRS) -c src/client.cpp -o build/obj/client.o

clean:
	rm build/obj/*.o build/bin/client
