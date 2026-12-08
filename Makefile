.DEFAULT_GOAL := 01

ifeq ($(OS),Windows_NT)
EXE := .exe
PYTHON ?= $(if $(wildcard build/pi-venv/Scripts/python.exe),"./build/pi-venv/Scripts/python.exe",py -3.12)
CUDA_HOST_OPT := -Xcompiler=/Od
MAKE_BUILD_DIR = mkdir build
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

# Quoting the executable also lets cmd.exe accept the forward slashes.
01 02 03 04 05 06 07 09:
	"./$<"

ifeq ($(OS),Windows_NT)
PCDP_ROOT ?= D:/Env/PCDP
ORACLE_UDL_A ?= build/oracle-a.udl
ORACLE_UDL_B ?= build/oracle-b.udl
ORACLE_CLIENT ?= D:/Env/instantclient_11_2

.PHONY: 08-probe 08-run 08-deadlock
08: build/08_oracle.exe
08-deadlock: 08-run
08-probe 08-run: build/08_oracle.exe
	powershell.exe -NoProfile -File demos/08_oracle/run.ps1 -Mode $(@:08-%=%) -Client "$(ORACLE_CLIENT)" -UdlA "$(ORACLE_UDL_A)" -UdlB "$(ORACLE_UDL_B)"

build/08_oracle.exe: SHELL := cmd.exe
build/08_oracle.exe: .SHELLFLAGS := /d /c
build/08_oracle.exe: demos/08_oracle/track_material.cpp demos/08_oracle/oracle_demo.cpp demos/08_oracle/oracle_demo.h demos/08_oracle/build-msvc.cmd demos/08_oracle/AutoSQL.h demos/08_oracle/AutoSQL.lib Makefile | build
	demos\08_oracle\build-msvc.cmd "$(PCDP_ROOT)"
else
08:
	@echo Oracle C++ demo requires Windows MSVC x86. See README.md for the SQL scripts.
endif

10:
	$(PYTHON) demos/10_plot_pi.py --run "./$<" --tol 0.0001

$(CPP_BINS): build/%$(EXE): demos/%.cpp Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -O0 -Wall -Wextra -Wpedantic -pthread $< -o $@

build/09_cuda$(EXE): demos/09_cuda.cu demos/matrix.hpp Makefile | build
	$(NVCC) -std=c++20 $(NVCCFLAGS) $(CUDA_HOST_OPT) -G $< -o $@

build:
	$(MAKE_BUILD_DIR)
