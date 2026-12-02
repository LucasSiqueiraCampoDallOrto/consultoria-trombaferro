CXX = g++
CPPFLAGS = -Iinclude
CXXFLAGS = -std=c++11 -O2 -Wall -Wextra -pedantic -MMD -MP
LDFLAGS =
LDLIBS =

FONTES = $(wildcard src/*.cpp)
OBJETOS = $(patsubst src/%.cpp,obj/%.o,$(FONTES))
DEPENDENCIAS = $(OBJETOS:.o=.d)
EXECUTAVEL = bin/tp2.out

.PHONY: all clean

all: $(EXECUTAVEL)

$(EXECUTAVEL): $(OBJETOS) | bin
	$(CXX) $(LDFLAGS) $(OBJETOS) $(LDLIBS) -o $@

obj/%.o: src/%.cpp | obj
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

ifeq ($(OS),Windows_NT)
bin obj:
	if not exist $@ mkdir $@

clean:
	if exist obj\*.o del /Q obj\*.o
	if exist obj\*.d del /Q obj\*.d
	if exist bin\tp2.out del /Q bin\tp2.out
else
bin obj:
	mkdir -p $@

clean:
	rm -f obj/*.o obj/*.d bin/tp2.out
endif

-include $(DEPENDENCIAS)
