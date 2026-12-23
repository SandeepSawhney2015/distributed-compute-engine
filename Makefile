CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -pthread

TARGET = server
SRC = main.cpp include/jobs/JobManager/JobManager.cpp include/networking/ClientManager/ClientManager.cpp include/networking/Socket/Socket.cpp include/networking/TcpServer/TcpServer.cpp include/networking/WorkerManager/WorkerManager.cpp include/protocol/MessageParser/MessageParser.cpp
HEADERS = $(wildcard include/*/*.hpp) $(wildcard include/*/*/*.hpp)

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