/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 28. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_UDP_DEMOSERVER_SESSION_H
#define IPK24_CHAT_CLIENT_UDP_DEMOSERVER_SESSION_H

#include "UDP_Session.h"
#include "UDP_Transmission.h"

class UDP_Server_Session : public UDP_Session {
  protected:
    UDP_Transmission udpTransmission;
    int timerfd;
  private:
    void PrintRemoteAddress();
  public:
    UDP_Server_Session(struct sockaddr_in remote_host, uint16_t udp_retransmission, int sock_fd);
    virtual ~UDP_Server_Session();
    [[nodiscard]] int GetTimerfd() const { return timerfd; };

    [[nodiscard]] UDP_Transmission & GetTransmission() { return udpTransmission; };
    /**
     * If the command which enters user is about sending packet
     * it will sent this packet once and sets this packet to transmission class,
     * so it is possible to retransmit this packet if no packet is received
     * @param transmission reference to a transmission class
     */
    void HandleSessionStart(UDP_Transmission & transmission);
    void HandleSessionAuth(UDP_Transmission & transmission);
    void HandleSessionAuthorized(UDP_Transmission & transmission);
    void HandleSessionError(UDP_Transmission & transmission);
    void HandleSessionBye(UDP_Transmission & transmission);
    void HandleSessionEnd(UDP_Transmission & transmission);
    void HandleSessionTimeout(UDP_Transmission & transmission);
    void HandleSigint(UDP_Transmission & transmission);
    void PrintReceivedPacket(UDP_Packet* receivedPacket) override;
};


#endif //IPK24_CHAT_CLIENT_UDP_DEMOSERVER_SESSION_H
