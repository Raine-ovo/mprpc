#include "test.pb.h"
#include <iostream>
#include <string>
using namespace fixbug;

int main()
{
    // ? 对自定义数据类型操作
    // LoginResponse rsp;
    // ResultCode *rc = rsp.mutable_result();
    // rc->set_errcode(1);
    // rc->set_errmsg("登录处理失败了");
    // rsp.set_success(false);

    GetFriendListsResponse rsp;
    ResultCode *rc = rsp.mutable_result();
    rc->set_errcode(0);
    // ? 对列表操作
    User *user1 = rsp.add_friend_list();
    user1->set_age(20);
    user1->set_name("zhang san");
    user1->set_sex(User::MAN);
    User *user2 = rsp.add_friend_list();
    user2->set_age(20);
    user2->set_name("zhang san");
    user2->set_sex(User::MAN);

    std::cout << rsp.friend_list_size() << std::endl;

    return 0;
}

int main1 () 
{   
    // 封装了 login 请求对象数据
    LoginRequest req;
    req.set_name("zhang san");
    req.set_pwd("123456");

    // ? 对象数据序列化 => char*
    std::string send_str;
    if (req.SerializeToString(&send_str))
    {
        std::cout << send_str.c_str() << std::endl;
    }

    // ? 从 send_str 反序列化一个 login 请求对象
    LoginRequest reqB;
    if (reqB.ParseFromString(send_str))
    {
        std::cout << reqB.name() << std::endl;
        std::cout << reqB.pwd() << std::endl;
    }

    return 0;
}