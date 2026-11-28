CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic
SRC      := $(wildcard *.cpp)
OBJ      := $(SRC:.cpp=.o)
HDR      := $(wildcard *.h)

bravo.out: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

%.o: %.cpp $(HDR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) bravo

.PHONY: clean
