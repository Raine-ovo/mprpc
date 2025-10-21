#include "rpcprovider.h"
#include "mprpcapplication.h"
#include "rpcheader.pb.h"
#include "user.pb.h"
#include "logger.h"
#include "zookeeperutil.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>
#include <google/protobuf/service.h>
#include <google/protobuf/stubs/callback.h>
#include <muduo/net/Callbacks.h>
#include <muduo/net/InetAddress.h>
#include <muduo/net/TcpServer.h>

#include <string>
#include <functional>
#include <zookeeper/zookeeper.h>

/*
service_name -> service 描述
                        => service* 记录服务对象
                        method_name => method 方法对象
*/

// 这里是框架提供给外部使用的，可以发布 rpc 方法的函数接口
void RpcProvider::NotifyService(::google::protobuf::Service *service)
{
    ServiceInfo service_info;

    // 获取服务对象的描述信息
    const google::protobuf::ServiceDescriptor *pserviceDesc = service->GetDescriptor();
    // 获取服务的名字
    const std::string service_name = pserviceDesc->name();
    // 获取服务对象 service 的方法数量
    int method_count = pserviceDesc->method_count();

    LOG_INFO("<NotifyService> service_name: %s", service_name.c_str());
    // std::cout << "service_name: " << service_name << std::endl;

    for (int i = 0; i < method_count; ++ i)
    {
        // 获取服务对象指定下标的服务方法的描述（抽象描述）
        const google::protobuf::MethodDescriptor* pmethodDesc = pserviceDesc->method(i);
        std::string method_name = pmethodDesc->name();
        service_info.m_methodMap.insert({method_name, pmethodDesc});

        // std::cout << "method_name: " << method_name << std::endl;
    }
    service_info.m_service = service;

    m_serviceMap.insert({service_name, service_info});
}

// 启动 rpc 服务节点，开始提供 rpc 远程调用服务
void RpcProvider::Run()
{
    std::string ip = MprpcApplication::getInstance().getConfig().Load("rpcserver_ip");
    uint16_t port = stoi(MprpcApplication::getInstance().getConfig().Load("rpcserver_port"));
    muduo::net::InetAddress address(ip, port);

    // 创建 TcpServer 对象
    muduo::net::TcpServer tcp_server(&m_eventLoop, address, "RpcProvider");
    // 绑定连接回调和消息读写回调方法  分离了网络代码和业务代码
    tcp_server.setConnectionCallback(std::bind(&RpcProvider::onConnection, this, std::placeholders::_1));
    tcp_server.setMessageCallback(std::bind(&RpcProvider::onMessage, this, 
        std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    // 设置 muduo 的线程数量
    tcp_server.setThreadNum(4);

    // 把当前 rpc 节点上要发布的服务全都注册到 zk 上面，让 rpc client 可以从 zk 上发现服务
    // session timeout  默认 30s    zkclient 网络 I/O 线程 1/3 * timeout 时间发送心跳消息
    ZkClient zkCli;
    zkCli.Start();
    // service_name 为永久性节点   method_name 为临时性节点
    for (auto &sp : m_serviceMap)
    {
        // service_name  /UserServiceRpc
        std::string service_path = "/" + sp.first;
        zkCli.Create(service_path.c_str(), nullptr, 0);
        
        for (auto &mp : sp.second.m_methodMap)
        {
            // /service_name/method_name  /UserServiceRpc/Login 存储当前这个 rpc 服务节点主机的 ip 和 port
            std::string method_path = service_path + "/" + mp.first;
            char method_path_data[128] = {0};
            sprintf(method_path_data, "%s:%d", ip.c_str(), port);
            // ZOO_EPHEMERAL 表示 znode 是一个临时性节点
            zkCli.Create(method_path.c_str(), method_path_data, strlen(method_path_data), ZOO_EPHEMERAL);
        }
    }

    std::cout << "RpcProvider start service at ip: " << ip << " port: " << port << std::endl;

    // 启用网络服务
    tcp_server.start();
    m_eventLoop.loop();
}

// 新的 socket 连接回调
// 在 rpc 框架中我们使用短链接
void RpcProvider::onConnection(const muduo::net::TcpConnectionPtr& conn)
{
    if (!conn->connected())
    {
        // 和 pc client 的连接断开了
        conn->shutdown();
    }
}

/*
在框架内部 RpcProvider 和 RpcConsumer 要协商好之间通信的 protobuf 数据类型
service_name method_name args   定义 proto 的 message 类型，进行数据序列化和反序列化

为了防止 TCP 数据包的粘包问题，还需要给最后的 args 进行 args_size 封装

header_size(4B) + header_str + args_str
*/
// socket 读写回调，如果远程有一个 rpc 服务的调用请求，那么 onMessage 方法就会响应
void RpcProvider::onMessage(const muduo::net::TcpConnectionPtr& conn, 
                            muduo::net::Buffer* buffer, 
                            muduo::Timestamp time)
{
    // 网络上接收的远程 rpc 调用请求的字符流  Login args
    std::string recv_buf = buffer->retrieveAllAsString();
    
    // 从字符流中读取前四个字节的内容
    uint32_t header_size = 0;
    recv_buf.copy((char*)&header_size, 4, 0);

    // 根据 header_size 读取数据头的原始字节流, 反序列化数据，得到 rpc 请求的消息信息
    std::string rpc_header_str = recv_buf.substr(4, header_size);
    mprpc::RpcHeader rpcHeader;

    std::cout << "header_size: " << header_size << " header_str: " << rpc_header_str << std::endl;

    std::string service_name;
    std::string method_name;
    uint32_t args_size;
    if (rpcHeader.ParseFromString(rpc_header_str))
    {
        // 数据头反序列化成功
        service_name = rpcHeader.service_name();
        method_name = rpcHeader.method_name();
        args_size = rpcHeader.args_size();
    }
    else
    {
        // 数据头反序列化失败
        std::cout << "rpc_header_str: " << rpc_header_str << " parse error!" << std::endl;
        return ;
    }

    std::string args_str = recv_buf.substr(4 + header_size, args_size);

    // 打印调试信息
    std::cout << "==============================" << std::endl;
    std::cout << "header_size: " << header_size << std::endl;
    std::cout << "rpc_header_str: " << rpc_header_str << std::endl;
    std::cout << "service_name: " << service_name << std::endl;
    std::cout << "method_name: " << method_name << std::endl;
    std::cout << "args_str: " << args_str << std::endl;
    std::cout << "==============================" << std::endl;

    // 获取 service 对象 和 method 对象
    if (!m_serviceMap.contains(service_name))
    {
        std::cout << service_name << " is not exist!" << std::endl;
        return;
    }

    if (!m_serviceMap[service_name].m_methodMap.contains(method_name))
    {
        std::cout << service_name << ":" << method_name << " is not exist!" << std::endl;
        return;
    }
    
    // 获取 service 对象   new UserService
    google::protobuf::Service *service = m_serviceMap[service_name].m_service;
    // 获取 method 对象    Login
    const google::protobuf::MethodDescriptor *method = m_serviceMap[service_name].m_methodMap[method_name];

    // 生成 rpc 方法调用的请求 request 和 response 参数
    google::protobuf::Message *request = service->GetRequestPrototype(method).New();
    google::protobuf::Message *response = service->GetResponsePrototype(method).New();

    if (!request->ParseFromString(args_str))
    {
        std::cout << "request parse error, content: " << args_str << std::endl;
        return;
    }

    // 给下面的 method 方法的调用，绑定一个 Closure 的回调函数
    google::protobuf::Closure *done = 
        google::protobuf::NewCallback<RpcProvider, const muduo::net::TcpConnectionPtr&, google::protobuf::Message*>(this, &RpcProvider::SendRpcResponse, conn, response);

    // 在框架上根据远程 rpc 请求，调用当前 rpc 节点上相应方法
    // new UserService().Login(controller, request, response, done)
    service->CallMethod(method, nullptr, request, response, done);
}

// Closure 的回调操作，用于序列化 rpc 的响应和网络发送
void RpcProvider::SendRpcResponse(const muduo::net::TcpConnectionPtr& conn, google::protobuf::Message* response)
{
    std::string response_str;
    if (response->SerializeToString(&response_str))
    {
        // 序列化成功后，通过网络把 rpc 方法执行的结果发送回 rpc 调用方
        conn->send(response_str);
    }
    else
    {
        std::cout << "serialize response_str error!" << std::endl;
    }
    conn->shutdown();  // 模拟 http 的短链接服务，由 rpcprovider 主动断开连接
}