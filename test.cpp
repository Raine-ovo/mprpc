#include <iostream>
#include <cstring>
using namespace std;

int main ()
{
    char buf[1024] = "hello\0world!";
    int len = 12;
    std::string sbuf(buf, 0, len);
    std::string sbuf2(buf, len);
    cout << sbuf << endl;
    cout << sbuf2 << endl;
    return 0;
}