/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 28. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <sys/timerfd.h>
#include <sys/epoll.h>
#include "../../include/UDP/UDP_Server_Session.h"
#include "../../include/IO.h"
#include "../../include/helpful_functions.h"

// protected

void UDP_Server_Session::SetTimer(){
  uint16_t milliSeconds = udpTransmission.GetUdpRetransmissions();
  itimerspec new_value{}, cur_value{};
  uint16_t seconds = milliSeconds / 1000;
  uint32_t nanoSeconds = (milliSeconds % 1000) * 1000;
  new_value.it_value = {.tv_sec = seconds, .tv_nsec = nanoSeconds};
  new_value.it_interval = {.tv_sec = seconds, .tv_nsec = nanoSeconds};
  timerfd_settime(timerFd, TFD_TIMER_ABSTIME, &new_value, &cur_value);
}

unique_ptr<UDP_REPLY_Packet> UDP_Server_Session::CreateReplyPacket(bool result, uint16_t refMsgId, const string &msg){
  msgId++;
  auto replyPacket = make_unique<UDP_REPLY_Packet>(msgId, result, refMsgId, msg);
  replyPacket->WritePacketContent();
  return replyPacket;
}

void UDP_Server_Session::DisarmTimer(){
  itimerspec new_value{}, cur_value{};
  timerfd_settime(timerFd, TFD_TIMER_ABSTIME, &new_value, &cur_value);
}

void UDP_Server_Session::SendAndPrintByePacket(){
  state = BYE;
  auto byePacket = CreateByePacket();
  PrintSentPacket(byePacket.get());
  udpTransmission.ClearWaitingForReply();
  udpTransmission.SetPacketToBeSend(std::move(byePacket));
  udpTransmission.SendPacketWithTries();
  SetTimer();
}

void UDP_Server_Session::SendErrorPacket(const string & errMsg){
  state = ERROR;
  auto errorPacket = CreateErrPacket(errMsg);
  udpTransmission.ClearWaitingForReply();
  udpTransmission.SetPacketToBeSend(std::move(errorPacket));
  udpTransmission.SendPacketWithTries();
  SetTimer();
}

void UDP_Server_Session::PrintAndSendErrorPacket(const std::string & errMsg){
  state = ERROR;
  auto errorPacket = CreateErrPacket(errMsg);
  PrintSentPacket(errorPacket.get());
  udpTransmission.ClearWaitingForReply();
  udpTransmission.SetPacketToBeSend(std::move(errorPacket));
  udpTransmission.SendPacketWithTries();
  SetTimer();
}

void UDP_Server_Session::PrepareEnd(){
  UDP_Session::PrepareEnd(udpTransmission);
  SetTimer();
}

void UDP_Server_Session::PrepareExit(FDesc & filedesc){
  state = EXIT;
  DisarmTimer();
  epoll_rm(filedesc.epollfd, timerFd);
  filedesc.timers.erase(timerFd);
  epoll_rm(filedesc.epollfd, udpTransmission.GetSocketFD());
  filedesc.udpSockets.erase(udpTransmission.GetSocketFD());
}

void UDP_Server_Session::ProcessAnyPacketWithoutConfirm(UDP_Packet* recvPacket, UDP_Transmission* transmission) { // TODO maybe reset timer in there
  if(transmission != nullptr)
    UDP_Session::ProcessAnyPacketWithoutConfirm(recvPacket, *transmission);
  else
    UDP_Session::ProcessAnyPacketWithoutConfirm(recvPacket, udpTransmission);
}

// public

UDP_Server_Session::UDP_Server_Session(struct sockaddr_in remote_host, uint16_t udp_retransmission, int sock_fd)
        : udpTransmission(remote_host, udp_retransmission, sock_fd){
  timerFd = timerfd_create(CLOCK_MONOTONIC, 0); // TODO check if there cannot be any bug with not releasing the transmission sock
  if(timerFd == -1){
    io::exitInternalError("timer_create failed.");
  }
}

UDP_Server_Session::~UDP_Server_Session() {
  close(timerFd);
}

shared_ptr<UDP_Server_Session> UDP_Server_Session::HandleConnectionPacket(UDP_Transmission &welcome_transmission, FDesc & filedesc, ChannelManager & channelManager) {
  if(!welcome_transmission.ReceivePacket()){
    return nullptr;
  }
  shared_ptr<UDP_Server_Session> ptrsession;
  try{
    auto recvPacket =  UDP_Session::ReadIncomingPacket(welcome_transmission.GetReceivedBuffer());
    int newSock = createUDPConnectionSocket();
    ptrsession = make_shared<UDP_Server_Session>(welcome_transmission.GetRemoteHostAddress(),
                                                      welcome_transmission.GetUdpRetransmissions(), newSock);
    filedesc.udpSockets[newSock] = ptrsession;
    epoll_add(filedesc.epollfd, newSock, EPOLLIN);
    int timerfd = ptrsession->GetTimerfd();
    filedesc.timers[timerfd] = ptrsession;
    epoll_add(filedesc.epollfd, timerfd, EPOLLIN);
    channelManager.Subscribe(ptrsession->GetChannel(), ptrsession);

    auto packetType = recvPacket->GetPacketType();
    if(!(recvPacket->GetErrors() & UDP_Packet::Errors::E_MISSING_MSG_ID) && packetType != Packet::CONFIRM){
      ptrsession->ProcessAnyPacketWithoutConfirm(recvPacket.get(), &welcome_transmission);
    }
    if(recvPacket->AnyError()){ // send error
      io::printInternalError(recvPacket->StrError());
      if(packetType != Packet::CONFIRM)
        ptrsession->SendErrorPacket(recvPacket->StrError());
      else
        ptrsession->SetState(EXIT);
    }
    if(packetType == Packet::AUTH){
      auto authPacket = dynamic_cast<UDP_AUTH_Packet*>(recvPacket.get());
      ptrsession->SetDisplayName(authPacket->GetDisplayName());
      ptrsession->SetState(Session::State::OPEN);
      string msg = "Successfully authorized user: " + authPacket->GetUsername() + "with displayName: " + authPacket->GetDisplayName();
      auto replyPacket = ptrsession->CreateReplyPacket(true, authPacket->GetMsgId(), msg);
      ptrsession->PrintSentPacket(replyPacket.get());
      ptrsession->GetTransmission().SetPacketToBeSend(std::move(replyPacket));
      ptrsession->GetTransmission().SendPacketWithTries();
      ptrsession->SetTimer();
    } else {
      ptrsession->PrintAndSendErrorPacket("First message should be AUTH packet.");
    }
  } catch(const std::logic_error & e){  // handle error not known packet
    io::printInternalError(e.what());
    return nullptr;
  }

  return ptrsession;
}

void UDP_Server_Session::HandleSessionStart() {
  UDP_Session::HandleSessionStart(udpTransmission);
}

void UDP_Server_Session::HandleSessionAuth() {
  UDP_Session::HandleSessionAuth(udpTransmission);
}

void UDP_Server_Session::HandleSessionAuthorized() {
  if(!udpTransmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(udpTransmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get());
    }
    if (packet->AnyError()) {
      PrintAndSendErrorPacket(packet->StrError());
    } else if (packetType == Packet::Type::CONFIRM) { // CONFIRM packet received
      if (packet->GetMsgId() > msgId) { // refMsgId not corresponding to any sent packet
        PrintAndSendErrorPacket("Received CONFIRM packet not referencing any sent packet.");
      } else if (packet->GetMsgId() == udpTransmission.GetSentPacketMsgID()) {
        udpTransmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::JOIN) {
      auto joinPacket = dynamic_cast<UDP_JOIN_Packet *>(packet.get());
      if (replyPacket->GetRefMsgId() > udpTransmission.GetSentPacketMsgID()) {
        PrintAndSendErrorPacket("REPLY packet not referencing JOIN packet.");
      } else if (replyPacket->GetRefMsgId() == udpTransmission.GetSentPacketMsgID()) {
        udpTransmission.ClearWaitingForReply();
        udpTransmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::ERR) {
      SendByePacket(udpTransmission);
    } else if(packetType == Packet::Type::BYE) {
      PrepareEnd();
    } else if (packetType != Packet::Type::MSG) { // received unexpected packet
      PrintAndSendErrorPacket("Got packet " + Packet::type_str.at(packetType) + ", expected MSG, REPLY, CONFIRM or ERR packet.");
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
    PrintAndSendErrorPacket("Unknown packet was received.");
  }
}

void UDP_Server_Session::HandleSessionError() {
  UDP_Session::HandleSessionError(udpTransmission);
}

void UDP_Server_Session::HandleSessionBye() {
  UDP_Session::HandleSessionBye(udpTransmission);
}

void UDP_Server_Session::HandleSessionEnd() {
  UDP_Session::HandleSessionEnd(udpTransmission);
}

void UDP_Server_Session::HandleSessionTimeout(FDesc & filedesc) {
  if(udpTransmission.IsSending()) {
    if(udpTransmission.IsGood()){
      udpTransmission.SendPacketWithTries();
    } else{
      io::printInternalError("Client is not responding.");
      udpTransmission.ClearPacketToBeSent();
      PrepareExit(filedesc);
    }
  } else if(udpTransmission.IsWaitingAny()){
    if(udpTransmission.IsGood()) {
      udpTransmission.DecreseTries();
    } else {
      udpTransmission.ClearWaitingAny();
      PrepareExit(filedesc);
    }
  } else {
    throw std::logic_error("Timed out with nothing to wait for.");
  }
}

void UDP_Server_Session::HandleSigint() {
  UDP_Session::HandleSigint(udpTransmission);
}

void UDP_Server_Session::PrintReceivedPacket(UDP_Packet *receivedPacket) {
  if(receivedPacket->GetPacketType() != Packet::UNKNOWN){
    io::printRecvPrefix();
    io::printAddress(udpTransmission.GetRemoteHostAddress());
    receivedPacket->PrintPacket();
  }
}

void UDP_Server_Session::PrintSentPacket(UDP_Packet *sentPacket) {
  if(sentPacket->GetPacketType() != Packet::UNKNOWN){
    io::printSentPrefix();
    io::printAddress(udpTransmission.GetRemoteHostAddress());
    sentPacket->PrintPacket();
  }
}
