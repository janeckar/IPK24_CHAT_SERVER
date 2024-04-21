/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 27. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_UDP_REPLY_PACKET_H
#define IPK24_CHAT_CLIENT_UDP_REPLY_PACKET_H

#include "UDP_Packet.h"

class UDP_REPLY_Packet : public UDP_Packet {
  protected:
    bool result = true;
    uint16_t ref_msg_id = 0;
    string msg_contents;
  public:
    bool GetResult() { return result; };
    uint16_t GetRefMsgId() { return ref_msg_id; };
    const string & GetMsgContents() { return msg_contents; };

    UDP_REPLY_Packet(unsigned short msgId, bool result, unsigned short refMsgId, const string &msgContents);
    explicit UDP_REPLY_Packet(const vector<unsigned char> &new_buffer);
    ~UDP_REPLY_Packet() override = default;
    void WritePacketContent() override;
    void ReadPacketContent() override;
    [[nodiscard]] Type GetPacketType() const override;
    void PrintPacket() const override;
};

#endif //IPK24_CHAT_CLIENT_UDP_REPLY_PACKET_H
