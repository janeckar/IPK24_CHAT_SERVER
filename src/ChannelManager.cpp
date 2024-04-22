/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 21. 4. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include "../include/ChannelManager.h"

// public

using namespace std;

void ChannelManager::Subscribe(const string &channel, const std::shared_ptr<UDP_Server_Session> & session) {
  udpChannels[channel].insert(session);
}

void ChannelManager::Unsubscribe(const string &channel, const std::shared_ptr<UDP_Server_Session> & session) {
  auto iterator = udpChannels.find(channel);
  if(iterator != udpChannels.end()){
    iterator->second.erase(session);
    if(iterator->second.empty()){
      udpChannels.erase(channel);
    }
  }
}

void ChannelManager::Subscribe(const string &channel, const std::shared_ptr<TCP_Server_Session> & session) {
  tcpChannels[channel].insert(session);
}

void ChannelManager::Unsubscribe(const string &channel, const std::shared_ptr<TCP_Server_Session> & session) {
  auto iterator = tcpChannels.find(channel);
  if(iterator != tcpChannels.end()){
    iterator->second.erase(session);
    if(iterator->second.empty()){
      tcpChannels.erase(channel);
    }
  }
}

std::unordered_set<std::shared_ptr<UDP_Server_Session>> ChannelManager::GetUDPSessionsInChannel(
        const std::string &channel) {
  if(udpChannels.find(channel) != udpChannels.end()){
    return udpChannels.at(channel);
  } else {
    std::unordered_set<std::shared_ptr<UDP_Server_Session>> empty;
    return empty;
  }
}

std::unordered_set<std::shared_ptr<TCP_Server_Session>> ChannelManager::GetTCPSessionsInChannel(const string &channel) {
  if(tcpChannels.find(channel) != tcpChannels.end()){
    return tcpChannels.at(channel);
  } else {
    std::unordered_set<std::shared_ptr<TCP_Server_Session>> empty;
    return empty;
  }
}
