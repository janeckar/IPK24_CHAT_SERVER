/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 28. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_UDP_DEMOSERVER_SESSION_H
#define IPK24_CHAT_CLIENT_UDP_DEMOSERVER_SESSION_H

#include "UDP_Session.h"
#include "UDP_Transmission.h"
#include "../ChannelManager.h"

class UDP_Server_Session : public UDP_Session {
  protected:
    UDP_Transmission udpTransmission;
    int timerFd;
    const int udpTimeout;
    bool activeTimer = false;
    const string serverDisplayName = "Server";
    string channelID = "default";

    void SetTimer();
    void SilenceTimer();
    void DisarmTimer();
    void SetChannelID(const string & newChannel) { channelID = newChannel; };
    string GetChannelID() { return channelID; };
    unique_ptr<UDP_REPLY_Packet> CreateReplyPacket(bool result, uint16_t refMsgId, const string &msg);
    void SendAndPrintByePacket(ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session);
    void SendErrorPacket(const string & errMsg, ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session);
    void SendAndPrintMsgPacket(const string & displayName, const string & Msg);
    void SendAndPrintReplyPacket(bool result, uint16_t refMsgID, const string & msg);
    void SendAndPrintErrorPacket(const std::string & errMsg, ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session);
    void PrepareEnd();
    void PrepareExit(FDesc & filedesc);
    void ProcessAnyPacketWithoutConfirm(UDP_Packet* recvPacket, UDP_Transmission* transmission = nullptr);

  public:
    UDP_Server_Session(struct sockaddr_in remote_host, uint16_t udp_retransmission, int udp_timeout, int sock_fd);
    virtual ~UDP_Server_Session();
    [[nodiscard]] int GetTimerfd() const { return timerFd; };

    [[nodiscard]] UDP_Transmission & GetTransmission() { return udpTransmission; };

    /**
     * Creates new connection and sends packet reply to the received message
     * @param welcome_transmission
     * @param udp_timeout
     * @param filedesc
     * @param channelManager
     * @return whether it fails to receive packet it will return nullptr
     */
    static shared_ptr<UDP_Server_Session> HandleConnectionPacket(UDP_Transmission & welcome_transmission, int udp_timeout, FDesc & filedesc, ChannelManager & channelManager);
    /**
     *
     * @param transmission reference to a transmission class
     */
    void HandleSessionStart();
    void HandleSessionAuth();
    void HandleSessionAuthorized(ChannelManager & channelManager, const shared_ptr<UDP_Server_Session> & session);
    void HandleSessionError();
    void HandleSessionBye();
    void HandleSessionEnd();
    /**
     * Handles session timeout
     * @param filedesc struct with all file descriptors
     * @param socket on which timeout occured
     */
    void HandleSessionTimeout(FDesc & filedesc);
    void HandleSigint(ChannelManager & channelManager, FDesc & filedesc, const shared_ptr<UDP_Server_Session> & session);
    void PrintReceivedPacket(UDP_Packet* receivedPacket) override;
    void PrintSentPacket(UDP_Packet* sentPacket);
};


#endif //IPK24_CHAT_CLIENT_UDP_DEMOSERVER_SESSION_H
