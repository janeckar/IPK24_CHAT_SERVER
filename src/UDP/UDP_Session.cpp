/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 8. 3. 2024                 *
 * * * * * * * * * * * * * * * * * * * */

#include <queue>
#include <poll.h>
#include <sstream>
#include "../../include/helpful_functions.h"
#include "../../include/Packet.h"
#include "../../include/UDP/UDP_Session.h"
#include "../../include/Command.h"
#include "../../include/IO.h"

using namespace std;

void UDP_Session::HandleCommand(Command & cmd, UDP_Transmission &transmission) {
  Command::Type cmdType = cmd.GetType();
  if (cmdType == Command::C_HELP) {
    cmd.PrintCommandHelp();
  } else if (cmdType == Command::C_UNKNOWN) {
    io::printInternalError("Type '/help' for supported Commands.");
  } else if (cmdType == Command::C_RENAME) { // Handle rename command
    auto renameArgs = cmd.GetRenameArgs();
    clientDisplayName = renameArgs.displayName;
  } else if (cmdType == Command::C_AUTH) {
    if (state != START && state != AUTH) {
      io::printInternalError("Already authorized try another command or message with use of /help.");
      return;
    }
    Command::AUTH authArgs = cmd.GetAuthArgs();
    unique_ptr<UDP_Packet> authPacket = CreateAuthPacket(authArgs.username, authArgs.displayName, authArgs.secret);
    transmission.SetPacketToBeSend(std::move(authPacket));
    transmission.SetWaitingForReply();
    transmission.SendPacketWithTries();
  } else if(cmdType == Command::C_JOIN){
    if (state != OPEN){
      io::printInternalError("You are not authorized for changing channels. Use command /help.");
      return;
    }
    Command::JOIN joinArgs = cmd.GetJoinArgs();
    unique_ptr<UDP_Packet> joinPacket = CreateJoinPacket(joinArgs.channelId);
    transmission.SetPacketToBeSend(std::move(joinPacket));
    transmission.SetWaitingForReply();
    transmission.SendPacketWithTries();
  }
  else if (cmdType == Command::C_MSG) {
    if (state != OPEN) {
      io::printInternalError("To be able to send messages first authorize with use of /AUTH, for more type /help");
      return;
    }
    Command::MSG msgArgs = cmd.GetMsgArgs();
    unique_ptr<UDP_Packet> msgPacket = CreateMsgPacket(msgArgs.msg);
    transmission.SetPacketToBeSend(std::move(msgPacket));
    transmission.SendPacketWithTries();
  }
  else if (cmdType == Command::C_BYE) {
    if(state == START){
      state = EXIT;
    } else if(state != BYE && state != ERROR){
      SendByePacket(transmission);
    }
  }
}

void UDP_Session::HandleSessionStart(UDP_Transmission & transmission) {
  if(!transmission.ReceivePacketCheckAddr()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(transmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get(), transmission);
    }
    if(packet->AnyError()){
      io::printInternalError(packet->StrError());
      if(packetType != Packet::CONFIRM)
        SendErrorPacket(packet->StrError(), transmission);
      else
        state = EXIT;
    } else if (packetType == Packet::Type::CONFIRM){
      if(!transmission.CheckDefaultServerSrcPort()){
        io::printInternalError("Packet CONFIRM did not come from default server port.");
        state = EXIT;
      } else if (packet->GetMsgId() != transmission.GetSentPacketMsgID()) {
        io::printInternalError("Packet CONFIRM had different refMsgId.");
        state = EXIT;
      } else {
        transmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::REPLY) {
      auto replyPacket = dynamic_cast<UDP_REPLY_Packet *>(packet.get());
      if(replyPacket->GetRefMsgId() > transmission.GetSentPacketMsgID()){
        PrintAndSendErrorPacket("REPLY packet not referencing AUTH packet.", transmission);
      } else if(replyPacket->GetRefMsgId() == transmission.GetSentPacketMsgID()) {
        if (replyPacket->GetResult()) { // positive Reply
          state = OPEN;
        } else {
          state = AUTH;
        }
        transmission.ClearWaitingForReply();
        transmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::ERR) {
      SendByePacket(transmission);
    } else { // received unexpected packet
      PrintAndSendErrorPacket(
              "Got packet " + Packet::type_str.at(packetType) + ", expected REPLY, CONFIRM or ERR packet.",
              transmission);
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
    PrintAndSendErrorPacket("Unknown packet was received.", transmission);
  }
}

void UDP_Session::HandleSessionAuth(UDP_Transmission & transmission) {
  if(!transmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(transmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get(), transmission);
    }
    if(packet->AnyError()){
      PrintAndSendErrorPacket(packet->StrError(), transmission);
    } else if (packetType == Packet::Type::CONFIRM){
      if (packet->GetMsgId() > transmission.GetSentPacketMsgID()) {
        PrintAndSendErrorPacket("Packet CONFIRM had different refMsgId.", transmission);
      } else {
        transmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::REPLY) {
      auto replyPacket = dynamic_cast<UDP_REPLY_Packet *>(packet.get());
      if(replyPacket->GetRefMsgId() > transmission.GetSentPacketMsgID()){
        PrintAndSendErrorPacket("REPLY packet not referencing AUTH packet.", transmission);
      } else if(replyPacket->GetRefMsgId() == transmission.GetSentPacketMsgID()) {
        if (replyPacket->GetResult()) { // positive Reply
          state = OPEN;
        }
        transmission.ClearWaitingForReply();
        transmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::ERR) {
      SendByePacket(transmission);
    } else { // received unexpected packet
      PrintAndSendErrorPacket("Got packet " + Packet::type_str.at(packetType) + ", expected REPLY, CONFIRM or ERR packet.", transmission);
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
    PrintAndSendErrorPacket("Unknown packet was received.", transmission);
  }
}

void UDP_Session::HandleSessionAuthorized(UDP_Transmission & transmission) {
  if(!transmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(transmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get(), transmission);
    }
    if (packet->AnyError()) {
      PrintAndSendErrorPacket(packet->StrError(), transmission);
    } else if (packetType == Packet::Type::CONFIRM) { // CONFIRM packet received
      if (packet->GetMsgId() > msgId) { // refMsgId not corresponding to any sent packet
        PrintAndSendErrorPacket("Received CONFIRM packet not referencing any sent packet.", transmission);
      } else if (packet->GetMsgId() == transmission.GetSentPacketMsgID()) {
        transmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::REPLY) {
      auto replyPacket = dynamic_cast<UDP_REPLY_Packet *>(packet.get());
      if (replyPacket->GetRefMsgId() > transmission.GetSentPacketMsgID()) {
        PrintAndSendErrorPacket("REPLY packet not referencing JOIN packet.", transmission);
      } else if (replyPacket->GetRefMsgId() == transmission.GetSentPacketMsgID()) {
        transmission.ClearWaitingForReply();
        transmission.ClearPacketToBeSent();
      }
    } else if (packetType == Packet::Type::ERR) {
      SendByePacket(transmission);
    } else if(packetType == Packet::Type::BYE) {
      PrepareEnd(transmission);
    } else if (packetType != Packet::Type::MSG) { // received unexpected packet
      PrintAndSendErrorPacket("Got packet " + Packet::type_str.at(packetType) + ", expected MSG, REPLY, CONFIRM or ERR packet.", transmission);
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
    PrintAndSendErrorPacket("Unknown packet was received.", transmission);
  }
}

void UDP_Session::HandleSessionError(UDP_Transmission & transmission) {
  if(!transmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(transmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get(), transmission);
    } else if(!packet->AnyError()) { // CONFIRM packet received
      if (packet->GetMsgId() == transmission.GetSentPacketMsgID()) {
        SendByePacket(transmission);
      }
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
  }
}

void UDP_Session::HandleSessionBye(UDP_Transmission &transmission) {
  if(!transmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(transmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get(), transmission);
    } else if(!packet->AnyError()){ // CONFIRM packet received
      if (packet->GetMsgId() == transmission.GetSentPacketMsgID()) {
        transmission.ClearPacketToBeSent();
        PrepareEnd(transmission);
      }
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
  }
}

void UDP_Session::HandleSessionEnd(UDP_Transmission & transmission) {
  if(!transmission.ReceivePacketCheckSrcPort()) {
    return;
  }
  try { // checking received packets
    auto packet = ReadIncomingPacket(transmission.GetReceivedBuffer());
    Packet::Type packetType = packet->GetPacketType();
    if (!(UDP_Packet::Errors::E_MISSING_MSG_ID & packet->GetErrors()) && packetType != Packet::Type::CONFIRM) {
      ProcessAnyPacketWithoutConfirm(packet.get(), transmission);
    }
  } catch (const std::logic_error &e) { // UNKNOWN Packet
    io::printDbg(e.what());
  }
}

void UDP_Session::HandleSessionTimeout(Command & commands, UDP_Transmission &transmission) {
  if(transmission.IsSending()) {
    if(transmission.IsGood()){
      transmission.SendPacketWithTries();
    } else{
      io::printInternalError("Server is not responding.");
      transmission.ClearPacketToBeSent();
      state = EXIT;
    }
  } else if(transmission.IsWaitingReply()) {
    if (transmission.IsGood()) {
      transmission.DecreseTries();
    } else {
      transmission.ClearWaitingForReply();
      SendByePacket(transmission);
    }
  } else if(transmission.IsWaitingAny()){
    if(transmission.IsGood()) {
      transmission.DecreseTries();
    } else {
      transmission.ClearWaitingAny();
      state = EXIT;
    }
  } else if(commands.NextCommand()){
    HandleCommand(commands, transmission);
  }
}

void UDP_Session::HandleSigint(UDP_Transmission &transmission) {
  if (state == OPEN || state == AUTH) {
    SendByePacket(transmission);
  } else if(state == START) {
    SetState(EXIT);
  }
  wasSigint = false;
}

void UDP_Session::SendByePacket(UDP_Transmission &transmission) {
  state = BYE;
  auto byePacket = CreateByePacket();
  transmission.ClearWaitingForReply();
  transmission.SetPacketToBeSend(std::move(byePacket));
  transmission.SendPacketWithTries();
}

void UDP_Session::SendErrorPacket(const std::string &errMsg, UDP_Transmission &transmission) {
  state = ERROR;
  auto errorPacket = CreateErrPacket(errMsg);
  transmission.ClearWaitingForReply();
  transmission.SetPacketToBeSend(std::move(errorPacket));
  transmission.SendPacketWithTries();
}

void UDP_Session::PrintAndSendErrorPacket(const std::string & errMsg, UDP_Transmission & transmission) {
  io::printInternalError(errMsg);
  SendErrorPacket(errMsg, transmission);
}

void UDP_Session::ProcessAnyPacketWithoutConfirm(UDP_Packet* recvPacket, UDP_Transmission & transmission) {
  if(receivedMsgIDs.find(recvPacket->GetMsgId()) == receivedMsgIDs.end()){
    SetLastReceivedMsgID(recvPacket->GetMsgId());
    PrintReceivedPacket(recvPacket);
  }
  auto confPacket = CreateConfirmPacket(recvPacket->GetMsgId());
  transmission.SendPacket(confPacket.get());
}

void UDP_Session::PrepareEnd(UDP_Transmission & transmission) {
  state = END;
  transmission.SetWaitingAny();
}

// public

UDP_Session::UDP_Session()= default;

unique_ptr<UDP_AUTH_Packet> UDP_Session::CreateAuthPacket(const std::string &username, const string & display_name, const std::string &secret) {
  msgId++;
  auto auth_packet = make_unique<UDP_AUTH_Packet>(msgId, username, display_name, secret);
  auth_packet->WritePacketContent();
  clientDisplayName = display_name;
  return auth_packet;
}

unique_ptr<UDP_JOIN_Packet> UDP_Session::CreateJoinPacket(const std::string &channelID) {
  msgId++;
  auto join_packet = make_unique<UDP_JOIN_Packet>(msgId, channelID, clientDisplayName);
  join_packet->WritePacketContent();
  return join_packet;
}

unique_ptr<UDP_MSG_Packet> UDP_Session::CreateMsgPacket(const std::string &msg) {
  msgId++;
  auto msg_packet = make_unique<UDP_MSG_Packet>(msgId, clientDisplayName, msg);
  msg_packet->WritePacketContent();
  return msg_packet;
}

unique_ptr<UDP_MSG_Packet> UDP_Session::CreateMsgPacket(const std::string & displayName, const std::string &msg) {
  msgId++;
  auto msg_packet = make_unique<UDP_MSG_Packet>(msgId, displayName, msg);
  msg_packet->WritePacketContent();
  return msg_packet;
}

unique_ptr<UDP_ERR_Packet> UDP_Session::CreateErrPacket(const std::string &errmsg) {
  msgId++;
  auto err_packet = make_unique<UDP_ERR_Packet>(msgId, clientDisplayName, errmsg);
  err_packet->WritePacketContent();
  return err_packet;
}

unique_ptr<UDP_BYE_Packet> UDP_Session::CreateByePacket() {
  msgId++;
  auto bye_packet = make_unique<UDP_BYE_Packet>(msgId);
  bye_packet->WritePacketContent();
  return bye_packet;
}

unique_ptr<UDP_CONFIRM_Packet> UDP_Session::CreateConfirmPacket(uint16_t refMsgId) {
  auto confirmPacket = make_unique<UDP_CONFIRM_Packet>(refMsgId);
  confirmPacket->WritePacketContent();
  return confirmPacket;
}

unique_ptr<UDP_Packet> UDP_Session::ReadIncomingPacket(const vector<unsigned char> & buffer) {
  Packet::Type packet_type = UDP_Packet::GetPacketType(buffer);
  unique_ptr<UDP_Packet> any_packet;
  switch (packet_type){
    case Packet::Type::JOIN:
      any_packet = std::make_unique<UDP_JOIN_Packet>(buffer);
      break;
    case Packet::Type::AUTH:
      any_packet = std::make_unique<UDP_AUTH_Packet>(buffer);
      break;
    case Packet::Type::MSG:
      any_packet = std::make_unique<UDP_MSG_Packet>(buffer);
      break;
    case Packet::Type::REPLY:
      any_packet = std::make_unique<UDP_REPLY_Packet>(buffer);
      break;
    case Packet::Type::ERR:
      any_packet = std::make_unique<UDP_ERR_Packet>(buffer);
      break;
    case Packet::Type::CONFIRM:
      any_packet = std::make_unique<UDP_CONFIRM_Packet>(buffer);
      break;
    case Packet::Type::BYE:
      any_packet = std::make_unique<UDP_BYE_Packet>(buffer);
      break;
    default:
      throw std::logic_error("Unknown packet format or type.");
  }
  any_packet->ReadPacketContent();
  return any_packet;
}

void UDP_Session::PrintReceivedPacket(UDP_Packet* receivedPacket) {
  if(auto replyPacket = dynamic_cast<UDP_REPLY_Packet*>(receivedPacket)){
    replyPacket->PrintPacket();
  } else if(auto msgPacket = dynamic_cast<UDP_MSG_Packet*>(receivedPacket)){
    msgPacket->PrintPacket();
  } else if(auto errPacket = dynamic_cast<UDP_ERR_Packet*>(receivedPacket)){
    errPacket->PrintPacket();
  } else if(io::debug){
    receivedPacket->PrintPacket();
  }
}