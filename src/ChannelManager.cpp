/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 29. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */
#include <sstream>
#include "../include/Str.h"
#include "../include/Command_Test.h"
#include "../include/IO.h"

// protected

void Command_Test::ParseReplyArguments(const string & arguments) {
  type = C_REPLY;
  stringstream arg_stream{arguments};
  REPLY reply;
  string strResult;
  arg_stream >> strResult;
  if(str::toUpper(strResult) == "OK"){
    reply.result = true;
  } else if(str::toUpper(strResult) == "NOK"){
    reply.result = false;
  } else {
    type = C_UNKNOWN;
    return;
  }
  arg_stream >> reply.displayName;
  reply.msgContent = arg_stream.str();
  cmdArgs = reply;

  if(!str::isMsgContent(reply.msgContent)
     || !str::isDisplayName(reply.displayName)){
    type = C_UNKNOWN;
  }
}

void Command_Test::ParseExpectLooseArguments(const string & arguments) {
  stringstream arg_stream{arguments};
  EXPECT_LOOSE_PACKET expectLoose;
  string strPacketType;
  arg_stream >> strPacketType;
  auto it_r = Packet::str_type.find(strPacketType);
  if(it_r != Packet::str_type.end()){
    expectLoose.type = it_r->second;
  } else {
    type = C_UNKNOWN;
  }
  cmdArgs = expectLoose;
}

void Command_Test::ParseErrorArguments(const string & arguments) {
  type = C_ERROR;
  MSG error;
  error.msg = arguments;
  cmdArgs = error;

  if(!str::isMsgContent(error.msg)){
    type = C_UNKNOWN;
  }
}

// public

void Command_Test::ReadCommand(const string &command) {
  stringstream cmd_stream(command);
  string cmd_word;
  string arguments;
  if(cmd_stream.good()){
    int c = cmd_stream.get();
    // command section
    if(c == '/'){
      cmd_stream >> cmd_word;
      cmd_word = str::toLower(cmd_word);
      getline(cmd_stream, arguments);
      if(cmd_word == "AUTH"){
        ParseAuthArguments(arguments);
      } else if (cmd_word == "join") {
        ParseJoinArguments(arguments);
      } else if (cmd_word == "rename") {
        ParseRenameArguments(arguments);
      } else if(cmd_word == "reply") {
        ParseReplyArguments(arguments);
      } else if(cmd_word == "expect"){
        type = C_EXPECT;
        ParseExpectLooseArguments(arguments);
      } else if(cmd_word == "loose"){
        type = C_LOOSE;
        ParseExpectLooseArguments(arguments);
      } else if(cmd_word == "error"){
        ParseErrorArguments(arguments);
      } else if (cmd_word == "help") {
        type = C_HELP;
      } else{
        type = C_UNKNOWN;
      }
    } else if(!command.empty()){ // message to be sent
      type = C_MSG;
      MSG msg{command};
      cmdArgs = msg;
    } else{
      type = C_UNKNOWN;
    }
  }
}

void Command_Test::PrintCommandHelp() {
  io::printCommandTestHelp();
}
