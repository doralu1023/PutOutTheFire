CXX      := g++
CXXFLAGS := -std=c++11 -Wall -Wextra -Iinclude -MMD -MP

SRC    := main.cpp $(wildcard src/*.cpp)
OBJ    := $(SRC:%.cpp=build/%.o)
TARGET := putoutthefire

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

build/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build $(TARGET) $(TARGET).exe

.PHONY: all run clean

# 自動追蹤 header：改了 .h，有 include 它的 .cpp 都會重編
-include $(OBJ:.o=.d)
