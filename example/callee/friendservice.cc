#include <cstdint>
#include <iostream>
#include <vector>
#include "rpcprovider.h"
#include "friend.pb.h"
#include "mprpcapplication.h"
#include "logger.h"

class FriendService : public fixbug::FriendServiceRpc
{
public:
    std::vector<std::string> GetFriendsList(uint32_t userid)
    {
        std::cout << "do GetFriendsList service!" << " userid: " << userid << std::endl;
        std::vector<std::string> vec;
        vec.push_back("gao yang");
        vec.push_back("liu hong");
        vec.push_back("wang shuo");
        return vec;
    }

    void GetFriendsList(::google::protobuf::RpcController* controller,
        const ::fixbug::GetFriendsListRequest* request,
        ::fixbug::GetFriendsListResponse* response,
        ::google::protobuf::Closure* done)
    {
        uint32_t userid = request->userid();

        std::vector<std::string> vec = GetFriendsList(userid);

        response->mutable_result()->set_errcode(0);
        response->mutable_result()->set_errmsg("");
        for (std::string &name : vec)
        {
            std::string *fri = response->add_friends();
            *fri = name;
        }

        done->Run();
    }

private:

};

// 这个是一个微服务
int main (int argc, char **argv)
{
    LOG_INFO("first log message!");
    LOG_ERROR("%s:%s:%d", __FILE__, __FUNCTION__, __LINE__);

    // 调用框架的初始化操作  provider -i config.conf
    // 服务器启动传入参数
    MprpcApplication::init(argc, argv);

    // provider 是一个 rpc 网络服务对象，把 UserService 对象发布到 rpc 节点上
    RpcProvider provider;
    provider.NotifyService(new FriendService);

    // 启动一个 rpc 服务发布节点  Run 以后，进程进入阻塞状态，等待远程 rpc 调用请求
    provider.Run();

    return 0;
}