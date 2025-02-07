#include"../Server.hpp"


int main()
{
    Socket client;
    client.CreateClientConnect("127.0.0.1",8080);
    while(true)
    {
        std::string str ="你好啊!";
        client.Send(str.c_str(),str.size());
        char buf[1024] = {0};
        client.Recv(buf,sizeof(buf));
        LOG(DEBUG,"info = %s\n",buf);
        sleep(1);
    }
    return 0;
}