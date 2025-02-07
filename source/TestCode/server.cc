#include"../Server.hpp"
#include <cstring>
#include<functional>
void ReadHandler(Channel* channel);
void WriteHandler(Channel* channel);
void ExceptHandler(Channel* channel);
void CloseHandler(Channel* channel);
void EventHandler(Channel* channel);
void acceptor(Channel* listener);
void ReadHandler(Channel* channel)
{
    int fd = channel->SockFd();
    char buffer[1024] ={0};
    int ret = ::recv(fd,buffer,sizeof(buffer),0);
    if(ret <= 0)
    {
        return CloseHandler(channel);
    }
    std::cout<<"info = "<<buffer<<std::endl;
    channel->EnableWriteEventMonitoring();
}
void WriteHandler(Channel* channel)
{
    std::cout << "WriteHandler" << channel->SockFd() << std::endl;

    int fd = channel->SockFd();
    const char* send_info = "下午好!";
    ssize_t n = ::send(fd,send_info,strlen(send_info),0);
    if(n <= 0) return CloseHandler(channel);
    channel->DisableWriteEventMonitoring();
}
void ExceptHandler(Channel* channel)
{
    std::cout << "ExceptHandler" << std::endl;
    return CloseHandler(channel);
}
void CloseHandler(Channel* channel)
{
    std::cout << "CloseHandler" << std::endl;
    std::cout<<"close and delete channel!,fd = "<<channel->SockFd()<<std::endl;
    channel->Remove();
    delete channel;
}

void EventHandler(Channel* channel)
{
    std::cout<<"有事件就绪! fd = "<< channel->SockFd()<< std::endl;
}
void Acceptor(EventLoop* loop,Channel* listener)
{
    int fd = listener->SockFd();
    int newfd = ::accept(fd,nullptr,nullptr);
    if(newfd < 0) return;
    Channel* channel = new Channel(loop,newfd);
    channel->SetReadEventHandleCallBack(std::bind(ReadHandler,channel));
    channel->SetWriteEventHandleCallBack(std::bind(WriteHandler,channel));
    channel->SetCloseHandleCallBack(std::bind(CloseHandler,channel));
    channel->SetExceptEventHandleCallBack(std::bind(ExceptHandler,channel));
    channel->SetEventHandleCallBack(std::bind(EventHandler,channel));
    channel->EnableReadEventMonitoring();
}
int main()
{
    Socket sock;
    EventLoop loop;
    sock.CreateServerConnect(8080);
    Channel channel(&loop,sock.Fd());
    channel.SetReadEventHandleCallBack(std::bind(Acceptor,&loop,&channel));
    channel.EnableReadEventMonitoring();
    while(true)
    {
        loop.Start(); 
        sleep(1);
    }
    sock.Close();
    return 0;
}