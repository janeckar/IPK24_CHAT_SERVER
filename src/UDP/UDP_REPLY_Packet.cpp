/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 27. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <iostream>
#include "../../include/UDP/UDP_REPLY_Packet.h"
#include "../../include/IO.h"

UDP_REPLY_Packet::UDP_REPLY_Packet(unsigned short msgId, bool result, unsigned short refMsgId,
                                   const std::string &msgContents) {
  msg_id = msgId;
  this->result = result;
  ref_msg_id = refMsgId;
  msg_contents = msgContents;
}

UDP_REPLY_Packet::UDP_REPLY_Packet(const vector<unsigned char> &new_buffer) {
  buffer = new_buffer;
}

void UDP_REPLY_Packet::WritePacketContent() {
  buffer.clear();
  AppendTypeToBuffer(Packet::Type::REPLY);
  AppendMsgIdToBuffer(msg_id);
  AppendBoolToBuffer(result);
  AppendMsgIdToBuffer(ref_msg_id);
  AppendStringToBuffer(msg_contents);

}

void UDP_REPLY_Packet::ReadPacketContent() {
  unsigned int cur_size = buffer.size();
  const unsigned char* data = buffer.data();
  ReadType(data, cur_size);
  msg_id = ReadMsgId(&data, cur_size);
  result = ReadBool(data, cur_size);
  ref_msg_id = ReadMsgId(&data, cur_size);
  msg_contents = ReadMsgContents(data, cur_size);
}

Packet::Type UDP_REPLY_Packet::GetPacketType() const {
  return Packet::Type::REPLY;
}

void UDP_REPLY_Packet::PrintPacket() const {
  io::printReply(result, msg_contents);
}