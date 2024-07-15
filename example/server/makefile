all:UnitTest

UnitTest:UnitTest.cc
	g++ -o $@ $^ -lstdc++fs -ljsoncpp -lpthread -L./lib -lbundle

.PHONY:clean
clean:
	rm -f UnitTest