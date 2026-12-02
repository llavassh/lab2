CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic

APP = lab2.exe
TESTS = tests.exe
HEADERS = $(wildcard *.hpp)

.PHONY: all run test clean

all: $(APP) $(TESTS)

$(APP): main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) main.cpp -o $(APP)

$(TESTS): tests.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) tests.cpp -o $(TESTS)

run: $(APP)
	./$(APP)

test: $(TESTS)
	./$(TESTS)

clean:
	rm -f $(APP) $(TESTS)
