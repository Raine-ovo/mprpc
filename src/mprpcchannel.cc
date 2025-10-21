#include "mprpcchannel.h"
#include "zookeeperutil.h"
#include "rpcheader.pb.h"
#include "user.pb.h"

#include <cstdint>
#include <cstdlib>
#include <google/protobuf/descriptor.h>
#include <string>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <errno.h>

/*
header_size + service_name method_name args_size + args
*/
// 所有通过 Stub 代理对象调用的 rpc 方法，都走到这里了，统一做 rpc 方法调用的数据序列化和网络发送 
void MprpcChannel::CallMethod(const google::protobuf::MethodDescriptor* method,
    google::protobuf::RpcController* controller, const google::protobuf::Message* request,
    google::protobuf::Message* response, google::protobuf::Closure* done)
{
    const google::protobuf::ServiceDescriptor *sd = method->service();
    std::string service_name = sd->name();
    std::string method_name = method->name();

    // 获取参数的序列化字符串长度 args_size
    uint32_t args_size = 0;
    std::string args_str;
    if (request->SerializeToString(&args_str))
    {
        // 序列化成功
        args_size = args_str.size();
    }
    else
    {
        controller->SetFailed("serialize request error!");
        return;
    }

    // rpc 的请求 header
    mprpc::RpcHeader rpcHeader;
    rpcHeader.set_service_name(service_name);
    rpcHeader.set_method_name(method_name);
    rpcHeader.set_args_size(args_size);

    uint32_t header_size = 0;
    std::string rpc_header_str;
    if (rpcHeader.SerializePartialToString(&rpc_header_str))
    {
        header_size = rpc_header_str.size();
    }
    else
    {
        controller->SetFailed("Serialize rpc header error!");
        return;
    }

    // 组织待发送的 rpc 请求的字符串
    std::string send_rpc_str;
    send_rpc_str.insert(0, std::string((char*)&header_size, 4)); // header_size
    send_rpc_str += rpc_header_str;
    send_rpc_str += args_str;

    // 打印调试信息
    std::cout << "==============================" << std::endl;
    std::cout << "header_size: " << header_size << std::endl;
    std::cout << "rpc_header_str: " << rpc_header_str << std::endl;
    std::cout << "service_name: " << service_name << std::endl;
    std::cout << "method_name: " << method_name << std::endl;
    std::cout << "args_str: " << args_str << std::endl;
    std::cout << "==============================" << std::endl;

    // 使用 tcp 编程，完成 rpc 方法的远程调用
    int clientfd = socket(AF_INET, SOCK_STREAM, 0);
    if (-1 == clientfd)
    {
        controller->SetFailed("create socket error! errno: " + std::to_string(errno));
        exit(EXIT_FAILURE);
    }

    // std::string ip = MprpcApplication::getInstance().getConfig().Load("rpcserver_ip");
    // uint16_t port = stoi(MprpcApplication::getInstance().getConfig().Load("rpcserver_port"));

    ZkClient zkCli;
    zkCli.Start();
    // UserServiceRpc/Login
    std::string method_path = '/' + service_name + '/' + method_name;
    // 127.0.0.1:8000
    std::string host_data = zkCli.GetData(method_path.c_str());

    if (host_data == "")
    {
        controller->SetFailed(method_path + " is not exist!");
        return ;
    }
    int idx = host_data.find(":");
    if (idx == -1)
    {
        controller->SetFailed(method_path + " address is invalid!");
        return ;
    }
    std::string ip = host_data.substr(0, idx);
    uint16_t port = stoi(host_data.substr(idx + 1));

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(ip.c_str());

    // 连接 rpc 服务器节点
    if (-1 == connect(clientfd, (struct sockaddr*)&server_addr, sizeof(server_addr)))
    {
        controller->SetFailed("connect error! errno: " + std::to_string(errno));
        close(clientfd);
        exit(EXIT_FAILURE);
    }

    // 发送 rpc 请求
    if (-1 == send(clientfd, send_rpc_str.c_str(), send_rpc_str.size(), 0))
    {
        controller->SetFailed("send error! errno: " + std::to_string(errno));
        return ;
    }

    // 接收 rpc 请求的响应值
    char recv_buf[1024];
    int recv_size = 0;
    if (-1 == (recv_size=recv(clientfd, recv_buf, sizeof(recv_buf), 0)))
    {
        controller->SetFailed("recv error! errno: " + std::to_string(errno));
        close(clientfd);
        return ;
    }
 
    // 对 response 进行反序列化
    // std::string response_str(recv_buf, 0, recv_size); // bug出现问题，recv_buf遇到\0导致后面数据存不下来
    std::string response_str(recv_buf, recv_size);
    if (!response->ParseFromString(response_str))
    {
        controller->SetFailed("parse errno! response_str:" + std::to_string(errno));
        close(clientfd);
        return ;
    }

    close(clientfd);
}