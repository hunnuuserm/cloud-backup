all:Server

Server:Server.cc
	g++ -o $@ $^ -lstdc++fs -ljsoncpp -lpthread -L./lib -lbundle

.PHONY:clean
clean:
	rm -f Server
