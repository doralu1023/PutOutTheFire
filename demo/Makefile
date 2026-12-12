# 圖形介面版（raylib）。在專案根目錄執行：make -C demo，再執行 ./demo/ui_phone
# macOS：brew install raylib
# Windows：用 raylib 官方安裝包（w64devkit），把 RAYLIB 設成安裝路徑

CXX := g++
ifeq ($(OS),Windows_NT)
  RAYLIB ?= C:/raylib/raylib/src
  RL_FLAGS := -I$(RAYLIB) -L$(RAYLIB) -lraylib -lopengl32 -lgdi32 -lwinmm
else
  RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
  RL_FLAGS := -I$(RAYLIB)/include -L$(RAYLIB)/lib -lraylib
endif

CXXFLAGS := -std=c++11 -Wall -Wextra -I../include -I.
CORE := $(wildcard ../src/*.cpp) GuiGame.cpp UiCommon.cpp
HEADERS := $(wildcard ../include/*.h) $(wildcard *.h)

all: ui_phone

ui_%: %_main.cpp $(CORE) $(HEADERS)
	$(CXX) $(CXXFLAGS) $< $(CORE) $(RL_FLAGS) -o $@

clean:
	rm -f ui_phone

.PHONY: all clean
