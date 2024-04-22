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
  if(!activeTimer) {
    uint16_t milliSeconds = udpTimeout;
    itimerspec new_value{}, cur_value{};
    uint16_t seconds = milliSeconds / 1000;
    uint32_t nanoSeconds = (milliSeconds % 1000) * 1'000'000;
    new_value.it_value = {.tv_sec = seconds, .tv_nsec = nanoSeconds};
    new_value.it_interval = {.tv_sec = seconds, .tv_nsec = nanoSeconds};
    timerfd_settime(timerFd, TFD_TIMER_ABSTIME, &new_value, &cur_value);
    activeTimer = true;
  }
}

unique_ptr<UDP_REPLY_Packet> UDP_Server_Session::CreateReplyPacket(bool result, uint16_t refMsgId, const string &msg){
  msgId++;
  auto replyPacket = make_unique<UDP_REPLY_Packet>(msgId, result, refMsgId, msg);
  replyPacket->WritePacketContent();
  return replyPacket;
}

void UDP_Server_Session::SilenceTimer(){
  uint64_t junk;
  read(timerFd, &junk, sizeof(junk));
}

void UDP_Server_Session::DisarmTimer(){
  //if(activeTimer){} TODO there it maybe is happening
  //SilenceTimer();
  itimerspec new_value{}, cur_value{};
  timerfd_settime(timerFd, TFD_TIMER_ABSTIME, &new_value, &cur_value);
  activeTimer = false;
}

void UDP_Server_Session::SendAndPrintByePacket(ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session){
  state = BYE;
  auto byePacket = CreateByePacket();
  PrintSentPacket(byePacket.get());
  channelManager.Unsubscribe(channelID, session);
  udpTransmission.ClearPacketQueue();
  udpTransmission.SetPacketToBeSend(std::move(byePacket));
  udpTransmission.SendPacketWithTries();
  SetTimer();
}

void UDP_Server_Session::SendErrorPacket(const string & errMsg, ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session){
  state = ERROR;
  auto errorPacket = CreateErrPacket(errMsg);
  udpTransmission.ClearPacketQueue();
  channelManager.Unsubscribe(channelID, session);
  udpTransmission.SetPacketToBeSend(std::move(errorPacket));
  udpTransmission.SendPacketWithTries();
  SetTimer();
}

void UDP_Server_Session::SendAndPrintMsgPacket(const string & displayName, const string & Msg){
  auto msgPacket = CreateMsgPacket(displayName, Msg);
  if(udpTransmission.IsPacketQueueEmpty()){
    PrintSentPacket(msgPacket.get());
  }
  udpTransmission.AppendToQueueOrSendPacketWithTries(std::move(msgPacket));
  SetTimer();
}

void UDP_Server_Session::SendAndPrintReplyPacket(bool result, uint16_t refMsgID, const string &msg) {
  auto replyPacket = CreateReplyPacket(result, refMsgID, msg);
  if(udpTransmission.IsPacketQueueEmpty()){
    PrintSentPacket(replyPacket.get());
  }
  udpTransmission.AppendToQueueOrSendPacketWithTries(std::move(replyPacket));
  SetTimer();
}

void UDP_Server_Session::SendAndPrintErrorPacket(const std::string & errMsg, ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session){
  state = ERROR;
  auto errorPacket = CreateErrPacket(errMsg);
  PrintSentPacket(errorPacket.get());
  channelManager.Unsubscribe(channelID, session);
  udpTransmission.ClearPacketQueue();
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
  close(timerFd);
  epoll_rm(filedesc.epollfd, udpTransmission.GetSocketFD());
  close(udpTransmission.GetSocketFD());
  filedesc.udpSockets.erase(udpTransmission.GetSocketFD());
}

void UDP_Server_Session::ProcessAnyPacketWithoutConfirm(UDP_Packet* recvPacket, UDP_Transmission* transmission) {
  if(transmission != nullptr)
    UDP_Session::ProcessAnyPacketWithoutConfirm(recvPacket, *transmission);
  else
    UDP_Session::ProcessAnyPacketWithoutConfirm(recvPacket, udpTransmission);
}

// public

UDP_Server_Session::UDP_Server_Session(struct sockaddr_in remote_host, uint16_t udp_retransmission, int udp_timeout, int sock_fd)
        : udpTransmission(remote_host, udp_retransmission, sock_fd), udpTimeout(udp_timeout) {
  timerFd = timerfd_create(CLOCK_MONOTONIC, 0); // TODO check if there cannot be any bug with not releasing the transmission sock
  if(timerFd == -1){
    io::exitInternalError("timer_create failed.");
  }
}

UDP_Server_Session::~UDP_Server_Session() {
  close(timerFd);
}

shared_ptr<UDP_Server_Session> UDP_Server_Session::HandleConnectionPacket(UDP_Transmission &welcome_transmission, int udp_timeout, FDesc & filedesc, ChannelManager & channelManager) {
  if(!welcome_transmission.ReceivePacket()){
    return nullptr;
  }
  shared_ptr<UDP_Server_Session> ptrsession;
  try{
    auto recvPacket =  UDP_Session::ReadIncomingPacket(welcome_transmission.GetReceivedBuffer());
    int newSock = createUDPConnectionSocket();
    ptrsession = make_shared<UDP_Server_Session>(welcome_transmission.GetRemoteHostAddress(),
                                                      welcome_transmission.GetUdpRetransmissions(), udp_timeout, newSock);
    filedesc.udpSockets[newSock] = ptrsession;
    epoll_add(filedesc.epollfd, newSock, EPOLLIN);
    int timerfd = ptrsession->GetTimerfd();
    filedesc.timers[timerfd] = ptrsession;
    epoll_add(filedesc.epollfd, timerfd, EPOLLIN);
    channelManager.Subscribe(ptrsession->GetChannelID(), ptrsession);

    auto packetType = recvPacket->GetPacketType();
    if(!(recvPacket->GetErrors() & UDP_Packet::Errors::E_MISSING_MSG_ID) && packetType != Packet::CONFIRM){
      ptrsession->ProcessAnyPacketWithoutConfirm(recvPacket.get(), &welcome_transmission);
    }
    if(recvPacket->AnyError()){ // send error
      io::printInternalError(recvPacket->StrError());
      if(packetType != Packet::CONFIRM)
        ptrsession->SendErrorPacket(recvPacket->StrError(), channelManager, ptrsession);
      else
        ptrsession->SetState(EXIT);
    }
    if(packetType == Packet::AUTH){
      auto authPacket = dynamic_cast<UDP_AUTH_Packet*>(recvPacket.get());
      ptrsession->SetDisplayName(authPacket->GetDisplayName());
      ptrsession->SetState(Session::State::OPEN);
      string msg = "Successfully authorized user: " + authPacket->GetUsername() + " with displayName: " + authPacket->GetDisplayName();
      ptrsession->SendAndPrintReplyPacket(true, authPacket->GetMsgId(), msg);
    } else {
      ptrsession->SendAndPrintErrorPacket("First message should be AUTH packet.", channelManager, ptrsession);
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

void UDP_Server_Session::HandleSessionAuthorized(ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session) {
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
      SendAndPrintErrorPacket(packet->StrError(), channelManager, session);
    } else if (packetType == Packet::Type::CONFIRM) { // CONFIRM packet received
      if (packet->GetMsgId() > msgId) { // refMsgId not corresponding to any sent packet
        SendAndPrintErrorPacket("Received CONFIRM packet not referencing any sent packet.", channelManager, session);
      } else if (packet->GetMsgId() == udpTransmission.GetSentPacketMsgID()) {
        udpTransmission.ClearPacketToBeSent();
        PrintReceivedPacket(packet.get());
        DisarmTimer();
        udpTransmission.SendPacketFromQueueWithTries();
      }
    } else if (packetType == Packet::Type::JOIN) {
      auto joinPacket = dynamic_cast<UDP_JOIN_Packet *>(packet.get());
      //TODO send left messages
      channelManager.Unsubscribe(channelID, session);
      auto udpSessions = channelManager.GetUDPSessionsInChannel(channelID);
      for (const auto &udpSession: udpSessions) {
        udpSession->SendAndPrintMsgPacket(serverDisplayName, clientDisplayName + " has left " + channelID + "."); // TODO create new method which will add packet to be send to a queue if some packet is already sending
      }
      //TODO same thing for TCP
      clientDisplayName = joinPacket->GetDisplayName();
      channelID = joinPacket->GetChannelId();
      udpSessions = channelManager.GetUDPSessionsInChannel(channelID);
      for (const auto &udpSession: udpSessions) {
        udpSession->SendAndPrintMsgPacket(serverDisplayName, clientDisplayName + " has joined " + channelID + "."); // TODO create new method which will add packet to be send to a queue if some packet is already sending
      }
      //TODO same thing for TCP
      channelManager.Subscribe(channelID, session);
      //TODO create and send reply packet in reply for the join packet
      SendAndPrintReplyPacket(true, joinPacket->GetMsgId(), "Joined channel " + channelID + ".");

    } else if(packetType == Packet::Type::MSG){
      auto msgPacket = dynamic_cast<UDP_MSG_Packet*>(packet.get());
      clientDisplayName = msgPacket->GetDislayName();
      auto udpSessions = channelManager.GetUDPSessionsInChannel(channelID);
      udpSessions.erase(session);
      for (const auto &udpSession: udpSessions) {
        udpSession->SendAndPrintMsgPacket(clientDisplayName, msgPacket->GetMsgContents());
      }
      //TODO repost messages for tcp protocol

    } else if(packetType == Packet::Type::ERR) {
      SendAndPrintByePacket(channelManager, session);
    } else if(packetType == Packet::Type::BYE) {
      PrepareEnd();
    } else { // received unexpected packet
      SendAndPrintErrorPacket(
              "Got packet " + Packet::type_str.at(packetType) + ", expected MSG, REPLY, CONFIRM or ERR packet.", channelManager, session);
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
    SendAndPrintErrorPacket("Unknown packet was received.", channelManager, session);
  }
}

void UDP_Server_Session::HandleSessionError() {
  if(!udpTransmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(udpTransmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get());
    } else if(!packet->AnyError()) { // CONFIRM packet received
      PrintReceivedPacket(packet.get());
      if (packet->GetMsgId() == udpTransmission.GetSentPacketMsgID()) {
        SendByePacket(udpTransmission);
      }
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
  }
}

void UDP_Server_Session::HandleSessionBye() {
  if(!udpTransmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(udpTransmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get());
    } else if(!packet->AnyError()){ // CONFIRM packet received
      PrintReceivedPacket(packet.get());
      if (packet->GetMsgId() == udpTransmission.GetSentPacketMsgID()) {
        udpTransmission.ClearPacketToBeSent();
        PrepareEnd();
      }
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
  }
}

void UDP_Server_Session::HandleSessionEnd() {
  UDP_Session::HandleSessionEnd(udpTransmission);
}

void UDP_Server_Session::HandleSessionTimeout(FDesc & filedesc) {
  SilenceTimer();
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
    DisarmTimer();
    io::printInternalError("Timed out with nothing to wait for."); //TODO somehow resolve
  }
}

void UDP_Server_Session::HandleSigint(ChannelManager & channelManager, FDesc & filedesc, const shared_ptr<UDP_Server_Session> & session) {
  if (state == OPEN || state == AUTH) {
    SendAndPrintByePacket(channelManager, session);
  } else if(state == START) {
    PrepareExit(filedesc); // maybe unnecessary
  }
  wasSigint = false;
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
