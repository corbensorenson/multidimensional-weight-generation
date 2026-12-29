# Compilation only. Use a clean copy for each build.
override CXX := clang++
override FLAGS := -std=c++17 -O3 -fno-fast-math -ffp-contract=off -Wall -Wextra
HEADERS := io.hpp loss.hpp state.hpp learn.hpp rotary.hpp
.NOTPARALLEL:
.PHONY: all
all: build/check build/train build/score build/reduce build/audit

build:
	mkdir build

build/check build/train build/audit: build/%: %.cpp $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) $< -o $@

build/score: score.cpp $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) -DACCELERATE_NEW_LAPACK $< -framework Accelerate -o $@

build/reduce: reduce.cpp Makefile | build
	$(CXX) $(FLAGS) $< -o $@
