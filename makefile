
cacheSim: cacheSim.cpp memory.hpp
	g++ -std=c++11 -Wall -o cacheSim cacheSim.cpp

.PHONY: clean
clean:
	rm -f *.o
	rm -f cacheSim
