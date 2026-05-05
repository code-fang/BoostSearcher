all:parser server httpserver

parser:parser.cc
	g++ -o parser parser.cc -lboost_system -lboost_filesystem

server:server.cc
	g++ -o server server.cc -ljsoncpp

httpserver:http_server.cc
	g++ -o httpserver http_server.cc -ljsoncpp -lpthread

.PHONY:clean
clean:
	rm -f parser server httpserver