.PHONY:ALL
ALL:server client

server:server.cc
	g++ -o $@ $^ -std=c++14 -g -lpthread 
client:client.cc
	g++ -o $@ $^ -std=c++14	-lpthread 
.PHONY:clean
clean:
	rm -f server client