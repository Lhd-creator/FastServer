.PHONY:ALL
ALL:client server
client:Client.cc
	g++ -o $@ $^ -std=c++14 -g
server:server.cc
	g++ -o $@ $^ -std=c++14 -lpthread -g
.PHONY:clean
clean:
	rm -f server client