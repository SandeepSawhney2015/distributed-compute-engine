CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -pthread

TARGET = server
SRC = main.cpp
HEADERS = $(wildcard include/networking/*.hpp)

.PHONY: all clean run debug

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) -O2 $(SRC) -o $(TARGET)

debug:
	$(CXX) $(CXXFLAGS) -g -O0 $(SRC) -o server_debug

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) server_debug