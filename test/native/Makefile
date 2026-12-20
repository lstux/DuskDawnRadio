# Tests sur PC du code indépendant du matériel : make -C test/native
CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O1 -g -I. -DPODCASTS_NO_NETWORK -fsanitize=address,undefined

test: test_rss
	./test_rss

test_rss: test_rss.cpp ../../src/podcasts.cpp ../../src/podcasts.h Arduino.h
	$(CXX) $(CXXFLAGS) -o $@ test_rss.cpp ../../src/podcasts.cpp

clean:
	rm -f test_rss

.PHONY: test clean
