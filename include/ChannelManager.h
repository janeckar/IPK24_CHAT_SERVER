/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 21. 4. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_CHANNELMANAGER_H
#define IPK24_CHAT_CLIENT_CHANNELMANAGER_H

#include <unordered_map>
#include <unordered_set>
#include <memory>
#include "UDP/UDP_Server_Session.h"
#include "TCP/TCP_Server_Session.h"

class ChannelManager {
  private:
    std::unordered_map<std::string, std::unordered_set<std::shared_ptr<UDP_Server_Session>>> udpChannels;
    std::unordered_map<std::string, std::unordered_set<std::shared_ptr<TCP_Server_Session>>> tcpChannels;
  public:
    ChannelManager() = default;
    void Subscribe(const std::string & channel, const std::shared_ptr<UDP_Server_Session> & session);
    void Unsubscribe(const std::string & channel, const std::shared_ptr<UDP_Server_Session> & session);
    void Subscribe(const std::string & channel, const std::shared_ptr<TCP_Server_Session> & session);
    void Unsubscribe(const std::string & channel, const std::shared_ptr<TCP_Server_Session> & session);
    std::unordered_set<std::shared_ptr<UDP_Server_Session>> GetUDPSessionsInChannel(const std::string & channel);
    std::unordered_set<std::shared_ptr<TCP_Server_Session>> GetTCPSessionsInChannel(const std::string & channel);
};


#endif //IPK24_CHAT_CLIENT_CHANNELMANAGER_H
