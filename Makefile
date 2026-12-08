.DEFAULT_GOAL := 01

ifeq ($(OS),Windows_NT)
EXE := .exe
PYTHON ?= $(or $(wildcard build/pi-venv/Scripts/python.exe),py -3.12)
CUDA_HOST_OPT := -Xcompiler=/Od
MAKE_BUILD_DIR = cmd.exe /c if not exist build mkdir build
else
PYTHON ?= $(or $(wildcard build/pi-venv/bin/python),python3)
CUDA_HOST_OPT := -O0
NVCCFLAGS ?= -Xcompiler=-pthread
MAKE_BUILD_DIR = mkdir -p build
endif

NVCC ?= nvcc
CPP_DEMOS := 01_threads 02_speedup 03_overhead 04_data_race 05_mutex 06_abba 07_big_lock 10_pi
CPP_BINS := $(addprefix build/,$(addsuffix $(EXE),$(CPP_DEMOS)))

.PHONY: 01 02 03 04 05 06 07 08 09 10
01: build/01_threads$(EXE)
02: build/02_speedup$(EXE)
03: build/03_overhead$(EXE)
04: build/04_data_race$(EXE)
05: build/05_mutex$(EXE)
06: build/06_abba$(EXE)
07: build/07_big_lock$(EXE)
09: build/09_cuda$(EXE)
10: build/10_pi$(EXE)

01 02 03 04 05 06 07 09:
	./$<

# 双会话操作需要在测试库中交替执行 SQL。
08:
	@echo Open two Oracle sessions and follow README.md.

10:
	$(PYTHON) demos/10_plot_pi.py --run ./$<

$(CPP_BINS): build/%$(EXE): demos/%.cpp Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -O0 -Wall -Wextra -Wpedantic -pthread $< -o $@

build/09_cuda$(EXE): demos/09_cuda.cu demos/matrix.hpp Makefile | build
	$(NVCC) -std=c++20 $(NVCCFLAGS) $(CUDA_HOST_OPT) -G $< -o $@

build:
	$(MAKE_BUILD_DIR)
