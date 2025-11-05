CXX = g++
CXXFLAGS = -Wall -Werror -std=c++17 -O -g -I./mcpp/include
LDFLAGS = -L./mcpp/lib -lmcpp
SRC = main.cpp taskb.cpp
OUT = gen-village

all: $(OUT)

$(OUT): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(OUT) $(SRC) $(LDFLAGS)

clean:
	rm -f $(OUT) *.o
