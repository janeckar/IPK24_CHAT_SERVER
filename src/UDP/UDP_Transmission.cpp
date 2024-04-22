/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 12. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <netdb.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <unistd.h>
#include "../../include/UDP/UDP_Transmission.h"
#include "../../include/IO.h"

const string filename = "UDP_Transmission.cpp";

UDP_Transmission::UDP_Transmission(const Args & args, int sock_fd) : udpRetransmissions{args.udp_retransmissions} {
  this->sockfd = sock_fd;
  this->remoteHost = args.serverAddr;
  this->remoteHostOld = args.serverAddr;
  recvBuffer.reserve(MAX_PACKET_LENGHT);
}

UDP_Transmission::UDP_Transmission(struct sockaddr_in remote_host, uint16_t udp_retransmission, int sock_fd) :
        udpRetransmissions{udp_retransmission} {
  this->sockfd = sock_fd;
  this->remoteHost = remote_host;
  this->remoteHostOld = remote_host;
  recvBuffer.reserve(MAX_PACKET_LENGHT);
}

UDP_Transmission::~UDP_Transmission(){
  close(sockfd);
}

void UDP_Transmission::SetPacketToBeSend(unique_ptr<UDP_Packet> packet) {
  sentPacket = std::move(packet);
  tries = udpRetransmissions + 1;
  sending = true;
}

bool UDP_Transmission::AppendToQueueOrSendPacketWithTries(unique_ptr<UDP_Packet> packet) {
  if(IsWaitingAny()){
    return false;
  }
  if(!IsSending()) {
    SetPacketToBeSend(std::move(packet));
    SendPacketWithTries();
    return true;
  } else{
    packetsQueue.push(std::move(packet));
    return false;
  }
}

void UDP_Transmission::SendPacketFromQueueWithTries() {
  if(packetsQueue.empty()){
    return;
  }
  SetPacketToBeSend(std::move(packetsQueue.front()));
  packetsQueue.pop();
  SendPacketWithTries();
}

void UDP_Transmission::SetWaitingAny() {
  waitingAny = true;
  tries = udpRetransmissions + 1;
}

void UDP_Transmission::SendPacket(UDP_Packet* packet) {
  vector<unsigned char> buff = packet->GetBuffer();
  if (sendto(sockfd, buff.data(), buff.size(), 0, (struct sockaddr*) &remoteHost, sizeof(remoteHost)) == -1){
    close(sockfd);
    io::exitInternalError("Sendto failed.");
  }
  if(io::debug){
    io::printSentPrefix();
    packet->PrintPacket();
  }
}

void UDP_Transmission::SendPacketWithTries() {
  if(tries <= 0){
    throw std::logic_error("SendPacketWithTries has nothing to send or Tries were depleted.");
  }
  tries--;
  SendPacket(sentPacket.get());
}

bool UDP_Transmission::ReceivePacketCheckAddr(){
  if(!ReceivePacket()){
    return false;
  }
  if(remoteHost.sin_addr.s_addr != remoteHostOld.sin_addr.s_addr){
    io::printDbg("received packet with other host address than specified in " + filename);
    remoteHost = remoteHostOld;
    return false;
  }
  return true;
}

bool UDP_Transmission::ReceivePacket(){
  socklen_t length = sizeof(remoteHost);
  remoteHostOld = remoteHost; // saves state of server
  recvBuffer.clear();
  recvBuffer.resize(MAX_PACKET_LENGHT);
  ssize_t packet_length = recvfrom(sockfd, recvBuffer.data(), recvBuffer.size(), 0, (struct sockaddr*) &remoteHost, &length);
  if(packet_length == -1){
    io::printDbg("revcfrom failed in " + filename);
    return false;
  }
  recvBuffer.resize(packet_length);
  return true;
}

bool UDP_Transmission::CheckSrcPort() {
  if(remoteHostOld.sin_port != remoteHost.sin_port){
    remoteHost = remoteHostOld;
    return false;
  }
  return true;
}

bool UDP_Transmission::CheckDefaultServerSrcPort() {
  bool result = remoteHost.sin_port == htons(IPK24CHAT_SERVER_PORT);
  remoteHost = remoteHostOld;
  return result;
}

bool UDP_Transmission::ReceivePacketCheckSrcPort() {
  if(!ReceivePacketCheckAddr()){
    return false;
  }
  if(!CheckSrcPort()){
    return false;
  }
  return true;
}