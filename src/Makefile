twitter: main.o Twitter.o
	g++ -O2 -Wall -std=c++11 main.o Twitter.o -o twitter

main.o: main.cpp Twitter.h
	g++ -O2 -Wall -std=c++11 -c main.cpp

Twitter.o: Twitter.cpp Twitter.h
	g++ -O2 -Wall -std=c++11 -c Twitter.cpp

clean:
	rm -f *.o twitter
