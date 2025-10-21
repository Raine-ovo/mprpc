#include "mprpcapplication.h"
#include "mprpcconfig.h"
#include <cstdlib>
#include <iostream>
#include <unistd.h>

MprpcConfig MprpcApplication::m_config;

void ShowArgsHelp()
{
    std::cout << "format: command -i <configFile>" << std::endl;
}

void MprpcApplication::init(int argc, char **argv)
{
    if (argc < 2)
    {
        ShowArgsHelp();
        exit(EXIT_FAILURE);
    }

    int c = 0;
    std::string config_file;
    // 使用 getopt 来解析命令行参数，"i:" 表示 -i 是一个需要附加参数的选项
    while ((c = getopt(argc, argv, "i:")) != -1)
    {
        switch(c)
        {
        // i 表示获取了 -i 后的配置文件路径
        case 'i':
            config_file = optarg;
            break;
        // '?' 表示用户输入了未定义的选项 如 -x
        case '?':
            ShowArgsHelp();
            exit(EXIT_FAILURE);
        // : 表示 -i 后面没有加参数，如只输入了 -i
        case ':':
            ShowArgsHelp();
            exit(EXIT_FAILURE);
        default:
            break;
        }
    }

    // 开始加载配置文件  rpcserver_ip=  rpcserver_port=  zookeeper_ip=  zookeeper_port=
    m_config.LoadConfigFile(config_file.c_str());

    // std::cout << "rpcserver_ip: " << m_config.Load("rpcserver_ip") << std::endl;
    // std::cout << "rpcserver_port: " << m_config.Load("rpcserver_port") << std::endl;
    // std::cout << "zookeeper_ip: " << m_config.Load("zookeeper_ip") << std::endl;
    // std::cout << "zookeeper_port: " << m_config.Load("zookeeper_port") << std::endl;
}

MprpcApplication& MprpcApplication::getInstance()
{
    static MprpcApplication app;
    return app;
}

MprpcConfig& MprpcApplication::getConfig()
{
    return m_config;
}