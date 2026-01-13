CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread
TARGET = log_processor
SRC = src/main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe
