CXX      = g++
CXXFLAGS = -std=c++11 -O2 -Wall -Wextra
LIBS     = -lglut -lGLU -lGL
TARGET   = highway_rush

all: $(TARGET)

$(TARGET): main.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LIBS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all run clean
