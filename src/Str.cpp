/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 23. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <algorithm>
#include <sstream>
#include "../include/Str.h"

std::string str::toUpper(const std::string & input) {
  std::string output = input;
  std::transform(input.begin(), input.end(), output.begin(), ::toupper);
  return output;
}

std::string str::toLower(const std::string &input) {
  std::string output = input;
  std::transform(input.begin(), input.end(), output.begin(), ::tolower);
  return output;
}

std::string str::getTCPMessage(std::string & input) {
  std::string message;
  auto it_char = input.begin();
  input.begin();
  for(; it_char < input.end(); it_char++){
    message.push_back(*it_char);
    if(*it_char == '\n'){
      std::copy(++it_char, input.end(), input.begin());
      input.resize(input.end() - it_char);
      return message;
    }
  }
  return "";
}

std::string str::getShorterString(const std::string &input, uint32_t newLength){
  std::string msgShort = input;
  if(msgShort.length() > newLength)
    msgShort.resize(newLength);
  return msgShort;
}

std::string str::readWordOrCRLF(const std::string & input, int &index) {
  std::string word;
  int start_index = index;
  for(; index < input.length(); index++){
    const char letter = input.at(index);
    if(input.length() - start_index <= 2){ // end sequence
      word.push_back(letter);
    } else if(letter == '\r' || letter == '\n') {
      break;
    } else if(letter != ' '){
      word.push_back(letter);
    } else {
        index++;
        break;
    }
  }
  return word;
}

std::string str::readLineOrCRLF(const std::string & input, int & index){
  std::string line;
  int start_index = index;
  for(; index < input.length(); index++){
    const char letter = input.at(index);
    if(input.length() - start_index <= 2){ // end sequence
      line.push_back(letter);
    } else if(letter == '\r' || letter == '\n') {
      break;
    } else {
      line.push_back(letter);
    }
  }
  return line;
}

std::string str::replaceSChar(const std::string &input) {
  std::string output;
  for(const char c: input){
    switch (c){
      case '\r':
        output.append("\\r");
        break;
      case '\n':
        output.append("\\n");
        break;
      default:
        output.push_back(c);
    }
  }
  return output;
}

bool str::consistsOf(const std::string &text,const std::function<bool(unsigned char)> &predicate) {
  for(unsigned char c: text){
    if(!predicate(c))
      return false;
  }
  return true;
}

bool str::isAlphaNumHyphen(const char &c) {
  return (('A' <= c && c <= 'Z') || ('a' <= c && c <= 'z') || ('0' <= c && c <= '9') || (c == '-'));
}

bool str::isVisibleChar(const char &c) {
  return ('!' <= c && c <= '~');
}

bool str::isVisibleCharSpace(const char &c) {
  return (' ' <= c && c <= '~');
}

bool str::isUsernameOrChannelId(const std::string &text) {
  return !text.empty() && text.size() <= USERNAME_DISPLAYNAME_CHANNELID_MAXLENGTH && consistsOf(text, isAlphaNumHyphen);
}

bool str::isSecret(const std::string &text) {
  return !text.empty() && text.size() <= SECRET_MAXLENGTH && consistsOf(text, isAlphaNumHyphen) && !text.empty();
}

bool str::isDisplayName(const std::string &text) {
  return !text.empty() && text.size() <= USERNAME_DISPLAYNAME_CHANNELID_MAXLENGTH && consistsOf(text, isVisibleChar);
}

bool str::isMsgContent(const std::string &text) {
  return !text.empty() && text.size() <= MESSAGE_CONTENT_MAXLENGTH && consistsOf(text, isVisibleCharSpace);
}


