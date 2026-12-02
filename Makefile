CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic
CMAKE = cmake

# Paths from the working Qt/MinGW configuration used in Lab 1.
GUI_BUILD_DIR = build-mingw
QT6_DIR = C:/Qt/6.12.0/mingw_64/lib/cmake/Qt6
QT_CXX = C:/Qt/Tools/mingw1310_64/bin/g++.exe
NINJA = C:/mingw64/bin/ninja.exe

TESTS = tests.exe
CLI = lab2_cli.exe
HEADERS = $(wildcard *.hpp)

.PHONY: all test run gui gui-build cli clean

all: test gui-build

$(TESTS): tests.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -I. tests.cpp -o $(TESTS)

test: $(TESTS)
	./$(TESTS)

gui-build:
	$(CMAKE) -S . -B $(GUI_BUILD_DIR) -G Ninja -DCMAKE_CXX_COMPILER="$(QT_CXX)" -DCMAKE_MAKE_PROGRAM="$(NINJA)" -DQt6_DIR="$(QT6_DIR)" -DLAB2_BUILD_GUI=ON
	$(CMAKE) --build $(GUI_BUILD_DIR) --target lab2_gui

run: gui-build
	$(GUI_BUILD_DIR)/lab2_gui.exe


$(CLI): console_main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -I. console_main.cpp -o $(CLI)

cli: $(CLI)
	./$(CLI)

clean:
	$(CMAKE) -E rm -rf $(TESTS) $(CLI) build build-mingw
