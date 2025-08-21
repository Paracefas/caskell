run: main
	./main
main: main.cpp
	g++ -std=c++26 -fdiagnostics-color=always -fno-diagnostics-show-template-tree -fno-diagnostics-show-caret main.cpp -o main