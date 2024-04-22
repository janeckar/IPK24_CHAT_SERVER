/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 22. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include "../../include/TCP/TCP_Packet.h"
#include "../../include/Str.h"
#include "../../include/IO.h"

// private

void TCP_Packet::ReadType(int & index) {
  string strType = str::readWordOrCRLF(msg, index);
  strType = str::toUpper(strType);
  auto iterator = str_type.find(strType);
  if(iterator != str_type.end()){
    type = iterator->second;
  } else{
    type = UNKNOWN;
    errors |= E_TYPE;
  }
}

void TCP_Packet::ReadID(int & index) {
  string ID = str::readWordOrCRLF(msg, index);
  if(!str::isUsernameOrChannelId(ID)){
    errors |= E_ID;
  }
  contents.push_back(ID);
}

void TCP_Packet::ReadDName(int & index) {
  string displayName = str::readWordOrCRLF(msg, index);
  if(!str::isDisplayName(displayName)){
    errors |= E_DNAME;
  }
  contents.push_back(displayName);
}

void TCP_Packet::ReadSecret(int & index) {
  string secret = str::readWordOrCRLF(msg, index);
  if(!str::isSecret(secret)){
    errors |= E_SECRET;
  }
  contents.push_back(secret);
}

void TCP_Packet::ReadContent(int & index) {
  string content = str::readLineOrCRLF(msg, index);
  if(!str::isMsgContent(content)){
    errors |= E_CONTENT;
  }
  contents.push_back(content);
}

void TCP_Packet::ReadResult(int &index) {
  string strResult = str::readWordOrCRLF(msg, index);
  strResult = str::toUpper(strResult);
  if(strResult == OK){
    result = true;
  } else if(strResult == NOK){
    result = false;
  } else{
    errors |= E_RESULT;
  }
}

void TCP_Packet::MatchFormat(int &index, const string & match) {
  string format = str::readWordOrCRLF(msg, index);
  format = str::toUpper(format);
  if(format != match){
    errors |= E_FORMAT;
  }
}

void TCP_Packet::MatchAS(int &index) {
  MatchFormat(index, Packet::AS);
}

void TCP_Packet::MatchIs(int &index) {
  MatchFormat(index, Packet::IS);
}

void TCP_Packet::MatchFrom(int &index) {
  MatchFormat(index, Packet::FROM);
}

void TCP_Packet::MatchUsing(int &index) {
  MatchFormat(index, Packet::USING);
}

void TCP_Packet::MatchCRLF(int &index) {
  string crlf = str::readWordOrCRLF(msg, index);
  if(crlf != Packet::CRLF){
    errors |= E_CRLF;
  }
}

void TCP_Packet::ReadAuth(int & index) {
  ReadID(index);
  MatchAS(index);
  ReadDName(index);
  MatchUsing(index);
  ReadSecret(index);
  MatchCRLF(index);
}

void TCP_Packet::ReadJoin(int & index) {
  ReadID(index);
  MatchAS(index);
  ReadDName(index);
  MatchCRLF(index);
}

void TCP_Packet::ReadMsgOrErr(int & index) {
  MatchFrom(index);
  ReadDName(index);
  MatchIs(index);
  ReadContent(index);
  MatchCRLF(index);
}

void TCP_Packet::ReadReply(int & index) {
  ReadResult(index);
  MatchIs(index);
  ReadContent(index);
  MatchCRLF(index);
}

void TCP_Packet::AppendAuth() {
  if(contents.size() != 3){
    throw std::length_error("Packet is not of type AUTH.");
  }
  int index = 0;
  string id = contents.at(index);
  string displayName = contents.at(++index);
  string secret = contents.at(++index);
  msg.append(" " + id + " AS " + displayName + " USING " + secret + CRLF);
}

void TCP_Packet::AppendJoin() {
  if(contents.size() != 2){
    throw std::length_error("Packet is not of type AUTH.");
  }
  int index = 0;
  string id = contents.at(index);
  string displayName = contents.at(++index);
  msg.append(" " + id + " AS " + displayName + CRLF);
}

void TCP_Packet::AppendMgsOrErr() {
  if(contents.size() != 2){
    throw std::length_error("Packet is not of type AUTH.");
  }
  int index = 0;
  string displayName = contents.at(index);
  string msgContent = contents.at(++index);
  msg.append(" FROM " + displayName + " IS " + msgContent + CRLF);
}

void TCP_Packet::AppendReply() {
  if(contents.size() != 1){
    throw std::length_error("Packet is not of type AUTH.");
  }
  int index = 0;
  string msgContent = contents.at(index);
  string strResult = result ? OK : NOK;
  msg.append(" " + strResult + " IS " + msgContent + CRLF);
}

// public

TCP_Packet::TCP_Packet(const std::string &msg) {
  this->msg = msg;
}

void TCP_Packet::SetResult(bool Result) {
  result = Result;
}

void TCP_Packet::SetAuthPacket(const string &ID, const string &DName, const string &Secret) {
  contents.clear();
  type = AUTH;
  contents.push_back(ID);
  contents.push_back(DName);
  contents.push_back(Secret);
}

void TCP_Packet::SetJoinPacket(const string &ID, const string &DName) {
  contents.clear();
  type = JOIN;
  contents.push_back(ID);
  contents.push_back(DName);
}

void TCP_Packet::SetMsgPacket(const std::string &DName, const std::string &Msg) {
  contents.clear();
  type = MSG;
  contents.push_back(DName);
  contents.push_back(Msg);
}

void TCP_Packet::SetErrPacket(const std::string &DName, const std::string &ErrMsg) {
  contents.clear();
  type = ERR;
  contents.push_back(DName);
  contents.push_back(ErrMsg);
}

void TCP_Packet::SetReplyPacket(bool Result, const string &Content) {
  contents.clear();
  type = REPLY;
  result = Result;
  contents.push_back(Content);
}

void TCP_Packet::SetByePacket() {
  contents.clear();
  type = BYE;
}

string TCP_Packet::StrError() const {
  Packet::Type packetType = GetPacketType();
  string strError = "Packet " + Packet::type_str.at(packetType) + " has incorrect or missing";
  uint16_t remaining_errors = errors;
  bool second = false;
  while(remaining_errors != E_NONE){
    if(second){
      strError += ",";
    }
    if(remaining_errors & E_ID) {
      remaining_errors ^= E_ID;
      strError += " ID";
    } else if(remaining_errors & E_DNAME){
      remaining_errors ^= E_DNAME;
      strError += " DNAME";
    } else if(remaining_errors & E_SECRET){
      remaining_errors ^= E_SECRET;
      strError += " SECRET";
    } else if(remaining_errors & E_RESULT){
      remaining_errors ^= E_RESULT;
      strError += " RESULT";
    } else if(remaining_errors & E_CONTENT){
      remaining_errors ^= E_CONTENT;
      strError += " CONTENT";
    } else if(remaining_errors & E_FORMAT){
      remaining_errors ^= E_FORMAT;
      strError += " format";
    } else if(remaining_errors & E_CRLF){
      remaining_errors ^= E_CRLF;
      strError += " messageContent";
    }
    second = true;
  }
  return strError;
}

void TCP_Packet::WritePacketContent() {
  msg.clear();
  msg.append(type_str.at(type));
  switch (type) {
    case AUTH:
      AppendAuth();
      break;
    case JOIN:
      AppendJoin();
      break;
    case MSG:
    case ERR:
      AppendMgsOrErr();
      break;
    case REPLY:
      AppendReply();
      break;
    case BYE:
      msg.append(CRLF);
      break;
    default:
      throw std::logic_error("Writing unknown message.");
  }
}

void TCP_Packet::ReadPacketContent() {
  int index = 0;
  ReadType(index);
  switch (type){
    case AUTH:
      ReadAuth(index);
      break;
    case JOIN:
      ReadJoin(index);
      break;
    case MSG:
    case ERR:
      ReadMsgOrErr(index);
      break;
    case REPLY:
      ReadReply(index);
      break;
    case BYE:
      break;
    default:
      throw std::logic_error("Unknown message.");
  }
}

void TCP_Packet::PrintPacket() const {
  switch (type){
    case Packet::ERR:
      io::printErrorMsg(contents.at(0), contents.at(1));
      break;
    case Packet::REPLY:
      io::printReply(result, contents.at(0));
      break;
    case Packet::MSG:
      io::printMessage(contents.at(0), contents.at(1));
  }
  if(io::debug) {
    switch (type) {
      case AUTH:
        io::printAuth(contents.at(0), contents.at(1), contents.at(2));
        break;
      case Packet::JOIN:
        io::printJoin(contents.at(0), contents.at(1));
        break;
      case Packet::BYE:
        io::printBye();
        break;
    }
  }
}