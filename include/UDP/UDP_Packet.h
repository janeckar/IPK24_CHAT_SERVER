/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 22. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_UDP_PACKET_H
#define IPK24_CHAT_CLIENT_UDP_PACKET_H

#include <vector>
#include "../Packet.h"

using namespace std;

class UDP_Packet : public Packet {
  public:
    enum Errors : uint8_t {
        E_MISSING_MSG_ID       = 0b0000'0001,
        E_MISSING_MSG_CONTENT  = 0b0000'0010,
        E_MISSING_USERNAME     = 0b0000'0100,
        E_MISSING_DISPLAY_NAME = 0b0000'1000,
        E_MISSING_SECRET       = 0b0001'0000,
        E_MISSING_CHANNEL_ID   = 0b0010'0000,
        E_MISSING_RESULT       = 0b0100'0000,
        E_NONE                 = 0
    };
  private:
    static string ReadString(const unsigned char *&buff_ptr, unsigned int &remainder);
    static unsigned char ReadByte(const unsigned char *&buff_ptr, unsigned int &remainder);
  protected:
    uint8_t errors = E_NONE;
    vector<unsigned char> buffer;
    uint16_t msg_id;

    unsigned short ReadMsgId(const unsigned char **buff_ptr, unsigned int &remainder);
    static Packet::Type ReadType(const unsigned char *&buff_ptr, unsigned int &remainder);
    bool ReadBool(const unsigned char *&buff_ptr, unsigned int &remainder);
    string ReadDisplayName(const unsigned char *&buff_ptr, unsigned int &remainder);
    string ReadMsgContents(const unsigned char *&buff_ptr, unsigned int &remainder);
    string ReadUsername(const unsigned char *&buff_ptr, unsigned int &remainder);
    string ReadChannelId(const unsigned char *&buff_ptr, unsigned int &remainder);
    string ReadSecret(const unsigned char *&buff_ptr, unsigned int &remainder);
    void AppendMsgIdToBuffer(unsigned short msgId);
    void AppendTypeToBuffer(Packet::Type packet_type);
    void AppendBoolToBuffer(bool value);
    void AppendStringToBuffer(string str);
  public:
    virtual ~UDP_Packet() = default;
    [[nodiscard]] vector<unsigned char> GetBuffer() const { return buffer; };
    [[nodiscard]] uint16_t GetMsgId() const { return msg_id; };
    [[nodiscard]] uint8_t GetErrors() const { return errors; };
    [[nodiscard]] bool AnyError() const { return errors != E_NONE; };
    [[nodiscard]] string StrError() const;
    static Packet::Type GetPacketType(const vector<unsigned char> &buffer);
    [[nodiscard]] Packet::Type GetPacketType() const override;
};

#endif //IPK24_CHAT_CLIENT_UDP_PACKET_H
