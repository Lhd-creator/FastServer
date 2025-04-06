#include "../httplib.hpp"

using namespace HttpLib;

#define WWWROOT "./wwwroot"

std::string RequestStr(const Request &req) {
    std::stringstream ss;
    ss << req._method << " " << req._url << " " << req._version << "\r\n";
    for (auto &it : req._headers) 
    {
        ss << it.first << ": " << it.second << "\r\n";
    }
    for (auto &it : req._headers) {
        ss << it.first << ": " << it.second << "\r\n";
    }
    ss << "\r\n";
    ss << req._body;
    return ss.str();
}
void Hello(const Request &req, Respence *rsp) 
{
    rsp->SetConntent(RequestStr(req), "text/plain");
}
void Login(const Request &req, Respence *rsp) 
{
    rsp->SetConntent(RequestStr(req), "text/plain");
}
void PutFile(const Request &req, Respence *rsp) 
{
    std::string pathname = WWWROOT + req._url;
    Util::WriteFile(pathname, req._body);
}
void DelFile(const Request &req, Respence *rsp) 
{
    rsp->SetConntent(RequestStr(req), "text/plain");
}
int main()
{
    HttpServer server(8888);
    server.SetThreadCount(10);
    server.SetBaseDir(WWWROOT);//设置静态资源根目录，告诉服务器有静态资源请求到来，需要到哪里去找资源文件
    server.Get("/hello", Hello);
    server.Post("/login", Login);
    server.Put("/1234.txt", PutFile);
    server.Delete("/1234.txt", DelFile);
    server.Listen();
    return 0;
}
