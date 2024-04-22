/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 27. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include "../../include/UDP/UDP_ERR_Packet.h"
#include "../../include/IO.h"

UDP_ERR_Packet::UDP_ERR_Packet(unsigned short msgId, const string &displayName, const string &msgContents) {
  msg_id = msgId;
  display_name = displayName;
  msg_contents = msgContents;
}

UDP_ERR_Packet::UDP_ERR_Packet(const vector<unsigned char> &new_buffer) {
  buffer = new_buffer;
}

void UDP_ERR_Packet::WritePacketContent() {
  buffer.clear();
  AppendTypeToBuffer(Packet::Type::ERR);
  AppendMsgIdToBuffer(msg_id);
  AppendStringToBuffer(display_name);
  AppendStringToBuffer(msg_contents);
}

void UDP_ERR_Packet::ReadPacketContent() {
  unsigned int cur_size = buffer.size();
  const unsigned char* data = buffer.data();
  ReadType(data, cur_size);
  msg_id = ReadMsgId(&data, cur_size);
  display_name = ReadDisplayName(data, cur_size);
  msg_contents = ReadMsgContents(data, cur_size);
}

Packet::Type UDP_ERR_Packet::GetPacketType() const {
  return Packet::Type::ERR;
}

void UDP_ERR_Packet::PrintPacket() const {
  io::printErrorMsg(display_name, msg_contents);
}