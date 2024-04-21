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
    string channel = "default";

    void SetTimer();
    void DisarmTimer();
    void SetChannel(const string & newChannel) { channel = newChannel; };
    string GetChannel() { return channel; };
    unique_ptr<UDP_REPLY_Packet> CreateReplyPacket(bool result, uint16_t refMsgId, const string &msg);
    void SendAndPrintByePacket();
    void SendErrorPacket(const string & errMsg);
    void PrintAndSendErrorPacket(const std::string & errMsg);
    void PrepareEnd();
    void PrepareExit(FDesc & filedesc);
    void RemoveFileDescriptors(FDesc & diledesc);
    void ProcessAnyPacketWithoutConfirm(UDP_Packet* recvPacket, UDP_Transmission* transmission = nullptr);

  public:
    UDP_Server_Session(struct sockaddr_in remote_host, uint16_t udp_retransmission, int sock_fd);
    virtual ~UDP_Server_Session();
    [[nodiscard]] int GetTimerfd() const { return timerFd; };

    [[nodiscard]] UDP_Transmission & GetTransmission() { return udpTransmission; };

    /**
     * Creates new connection and sends packet reply to the received message
     * @param welcome_transmission
     * @return whether it fails to receive packet it will return nullptr
     */
    static shared_ptr<UDP_Server_Session> HandleConnectionPacket(UDP_Transmission & welcome_transmission, FDesc & filedesc, ChannelManager & channelManager);
    /**
     *
     * @param transmission reference to a transmission class
     */
    void HandleSessionStart();
    void HandleSessionAuth();
    void HandleSessionAuthorized();
    void HandleSessionError();
    void HandleSessionBye();
    void HandleSessionEnd();
    /**
     * Handles session timeout
     * @param filedesc struct with all file descriptors
     * @param socket on which timeout occured
     */
    void HandleSessionTimeout(FDesc & filedesc);
    void HandleSigint();
    void PrintReceivedPacket(UDP_Packet* receivedPacket) override;
    virtual void PrintSentPacket(UDP_Packet* sentPacket);
};


#endif //IPK24_CHAT_CLIENT_UDP_DEMOSERVER_SESSION_H
