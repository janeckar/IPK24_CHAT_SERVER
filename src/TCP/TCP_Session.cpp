/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 8. 3. 2024                 *
 * * * * * * * * * * * * * * * * * * * */

#include <poll.h>
#include "../../include/TCP/TCP_Session.h"
#include "../../include/TCP/TCP_Packet.h"
#include "../../include/TCP/TCP_Transmission.h"
#include "../../include/Command.h"
#include "../../include/IO.h"

// private

void TCP_Session::ProcessErr( TCP_Packet &sentPacket, TCP_Transmission &transmission, const string & errMsg) {
  SendErrPacket(sentPacket, transmission, errMsg);
  SendByePacket(sentPacket, transmission);
  state = END;
  shutdown(transmission.GetSockFd(), SHUT_RDWR);
}

void TCP_Session::ProcessBye(TCP_Packet & sentPacket, TCP_Transmission & transmission) {
  SendByePacket(sentPacket, transmission);
  state = END;
  shutdown(transmission.GetSockFd(), SHUT_RDWR);
}

void TCP_Session::SendByePacket(TCP_Packet &sentPacket, TCP_Transmission &transmission) {
  sentPacket.SetByePacket();
  sentPacket.WritePacketContent();
  transmission.SendPacket(sentPacket);
}

void TCP_Session::SendErrPacket(TCP_Packet &sentPacket, TCP_Transmission &transmission, const string & errMsg){
  sentPacket.SetErrPacket(clientDisplayName, errMsg);
  sentPacket.WritePacketContent();
  transmission.SendPacket(sentPacket);
}

// public

void TCP_Session::HandleCommand(Command & cmd, TCP_Packet & sentPacket, TCP_Transmission &transmission) {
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
    sentPacket.SetAuthPacket(authArgs.username, authArgs.displayName, authArgs.secret);
    sentPacket.WritePacketContent();
    clientDisplayName = authArgs.displayName;
    transmission.SendPacket(sentPacket);
    transmission.SetWaitingForReply();
  } else if(cmdType == Command::C_JOIN){
    if (state != OPEN){
      io::printInternalError("You are not authorized for changing channels. Use command /help.");
      return;
    }
    Command::JOIN joinArgs = cmd.GetJoinArgs();
    sentPacket.SetJoinPacket(joinArgs.channelId, clientDisplayName);
    sentPacket.WritePacketContent();
    transmission.SendPacket(sentPacket);
    transmission.SetWaitingForReply();
  }
  else if (cmdType == Command::C_MSG) {
    if (state != OPEN) {
      io::printInternalError("To be able to send messages first authorize with use of /AUTH, for more type /help");
      return;
    }
    Command::MSG msgArgs = cmd.GetMsgArgs();
    sentPacket.SetMsgPacket(clientDisplayName, msgArgs.msg);
    sentPacket.WritePacketContent();
    transmission.SendPacket(sentPacket);
  }
  else if (cmdType == Command::C_BYE) {
    if(state == START) {
      state = EXIT;
      shutdown(transmission.GetSockFd(), SHUT_RDWR);
    } else if(state != ERROR && state != BYE) {
      ProcessBye(sentPacket, transmission);
    }
  }
}

void TCP_Session::HandleStartOrAuth(TCP_Packet &sentPacket, TCP_Transmission & transmission) {
  TCP_Packet recvPacket;
  try {
    while (transmission.IsPendingMessage() && state == START) {
      string pendingMsg = transmission.GetPendingMessage();
      recvPacket.SetMsg(pendingMsg);
      recvPacket.ReadPacketContent();
      Packet::Type packetType = recvPacket.GetPacketType();
      if(recvPacket.AnyError()){
        io::printInternalError(recvPacket.StrError());
        ProcessErr(sentPacket, transmission, recvPacket.StrError());
        break;
      }
      recvPacket.PrintPacket();
      if(packetType == Packet::REPLY){
        transmission.ClearWaitingForReply();
        if(recvPacket.GetResult()){
          state = OPEN;
        } else {
          state = AUTH;
        }
      } else if(packetType == Packet::ERR){
        ProcessBye(sentPacket, transmission);
      } else{
        string errMsg = "Unexpected message received.";
        io::printInternalError(errMsg);
        ProcessErr(sentPacket, transmission, errMsg);
      }
    }
  } catch (const std::logic_error & e){
    io::printInternalError(e.what());
    ProcessErr(sentPacket, transmission, e.what());
  }
}

void TCP_Session::HandleAuthorized(TCP_Packet & sentPacket, TCP_Transmission &transmission) {
  TCP_Packet recvPacket;
  try {
    while (transmission.IsPendingMessage() && state == OPEN) {
      string pendingMsg = transmission.GetPendingMessage();
      recvPacket.SetMsg(pendingMsg);
      recvPacket.ReadPacketContent();
      Packet::Type packetType = recvPacket.GetPacketType();
      if(recvPacket.AnyError()){
        io::printInternalError(recvPacket.StrError());
        ProcessErr(sentPacket, transmission, recvPacket.StrError());
        break;
      }
      recvPacket.PrintPacket();
      if(packetType == Packet::REPLY) {
        transmission.ClearWaitingForReply();
      } else if(packetType == Packet::ERR){
        ProcessBye(sentPacket, transmission);
      } else if(packetType == Packet::BYE) {
        state = EXIT;
        shutdown(transmission.GetSockFd(), SHUT_RDWR);
      } else if(packetType != Packet::MSG){
        string errMsg = "Got packet " + Packet::type_str.at(packetType) + "but expected MSG, REPLY, CONFIRM or ERR packet.";
        io::printInternalError(errMsg);
        ProcessErr(sentPacket, transmission, errMsg);
      }
    }
  } catch (const std::logic_error & e){
    io::printInternalError(e.what());
    ProcessErr(sentPacket, transmission, e.what());
  }
}

void TCP_Session::HandleSigint(TCP_Packet & sentPacket, TCP_Transmission &transmission) {
  if (state == OPEN || state == AUTH) {
    ProcessBye(sentPacket, transmission);
  } else if(state == START) {
    SetState(EXIT);
  }
  wasSigint = false;
}
