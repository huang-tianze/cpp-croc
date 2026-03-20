cxxcroc
    cli
    client
        comm
        tcp
        compress
        crypt
        utils/
            hash

croc-server
    cli
    server
        comm
        tcp
        crypt

全局定义:
struct CommInfo {
    bool isCompress;
    enum class HOST_TYPE { SENDER, RECEIVER, SERVER } hostType;
    
    std::string roomName;
    std::string filePath;
};

这是一个C1-S-C2的架构

Client可能会发送会有
server_ip
server_port
comm_info
const unsigned char*
const std::size_t byte_len

C1先指定server_ip和server_port, 发送仅初始化了hostType, filePath和isCompress的comm_info
S接受请求, 发送新的用于后续通信的port_1, 并初始化comm_info的roomName, 返回comm_info, 同时S记录roomName与发送者ip:port的映射
C1结束对port的链接, 使用port_1重建链接

当C2向服务器ip:port发送仅初始化了hostType, roomName的comm_info
S向C2发送新的port_2用于后续传输
C2通过port_2重建链接
S等待C2新链接建立完成
服务器找到roomName对用的发送者, 通过port_1向发送者请求文件具体的内容, 得到byte流

服务器对byte流完整的做传输
传输结束后向双方发送DONE, 删除roomName和ip:port的映射
释放port_1和port_2

compress不需要处理

将通信集成到到class Comm中
client和server内部实例化Comm或Comm[]来通信