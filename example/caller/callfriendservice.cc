#include <google/protobuf/service.h>
#include <iostream>

#include "friend.pb.h"
#include "mprpcapplication.h"

int main (int argc, char **argv)
{
    // 整个程序启动以后，想使用 mprpc 框架来享受 rpc 服务调用
    // 一定需要先调用框架的初始化函数（只初始化一次）
    MprpcApplication::init(argc, argv);

    // 演示调用远程发布的 rpc 方法 Login
    fixbug::FriendServiceRpc_Stub stub(new MprpcChannel());
    // rpc 方法的请求参数
    fixbug::GetFriendsListRequest request;
    request.set_userid(1000);
    // rpc 方法的响应
    fixbug::GetFriendsListResponse response;
    // 发起 rpc 方法的调用，同步的 rpc 调用过程 MprpcChannel::callMethod()
    MprpcController controller;
    stub.GetFriendsList(&controller, &request, &response, nullptr); // RpcChannel->RpcChannel::callMethod 集中来做所有 rpc 方法调用的参数序列化和网络发送

    // 一次 rpc 调用完成，读调用的结果
    if (controller.Failed())
    {
        std::cout << controller.ErrorText() << std::endl;
    }
    else
    {

    }

    if (0 == response.result().errcode())
    {
        std::cout << "rpc GetFriendsList response: " << std::endl;
        int friends_size = response.friends_size();
        for (int i = 0; i < friends_size; i ++ )
        {
            std::cout << "friend: " << response.friends(i) << std::endl;
        }
    }
    else
    {
        std::cout << "rpc GetFriendsList response error: " << response.result().errmsg() << std::endl;
    }

    return 0;
}