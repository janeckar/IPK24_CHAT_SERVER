/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 12. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_UDP_TRANSMISSION_H
#define IPK24_CHAT_CLIENT_UDP_TRANSMISSION_H

#include <iostream>
#include <arpa/inet.h>
#include <sys/types.h>
#include <unistd.h>
#include <netdb.h>
#include <vector>
#include <memory>
#include <queue>
#include "../helpful_functions.h"
#include "UDP_Packet.h"

using namespace std;

class UDP_Transmission {
  private:
    const u_int16_t udpRetransmissions;
    vector<unsigned char> recvBuffer;
    unique_ptr<UDP_Packet> sentPacket = nullptr;
    queue<unique_ptr<UDP_Packet>> packetsQueue;
    bool sending = false;
    bool waitingReply = false;
    bool waitingAny = false;
    int tries = 0; // 0 ... all tries were used, N > 0 ... have N tries to send packet
    sockaddr_in remoteHostOld{};
    sockaddr_in remoteHost{};
    int sockfd;
  public:
    UDP_Transmission(const Args & args, int sock_fd);
    UDP_Transmission(sockaddr_in remote_host, uint16_t udp_retransmission, int sock_fd);
    ~UDP_Transmission();
    vector<unsigned char> GetReceivedBuffer() { return recvBuffer; };
    [[nodiscard]] u_int16_t GetUdpRetransmissions() const { return udpRetransmissions; };
    [[nodiscard]] bool IsSending() const { return sending; };
    [[nodiscard]] bool IsWaitingReply() const { return waitingReply; };
    [[nodiscard]] bool IsWaitingAny() const { return waitingAny; };
    [[nodiscard]] bool IsPacketQueueEmpty() const { return packetsQueue.empty(); };
    void DecreseTries() { tries--; };
    void SetWaitingForReply() { waitingReply = true; };
    void ClearWaitingForReply() { waitingReply = false; };
    [[nodiscard]] bool IsGood() const { return tries > 0; };
    void SetPacketToBeSend(unique_ptr<UDP_Packet> packet);
    void ClearPacketToBeSent() { sending = false; };
    /**
     * @brief send or appends packet to queue
     * @param packet to be send
     * @return true if the packet was sent
     */
    bool AppendToQueueOrSendPacketWithTries(unique_ptr<UDP_Packet> packet);
    void ClearPacketQueue() { packetsQueue = queue<unique_ptr<UDP_Packet>>(); };
    void SendPacketFromQueueWithTries();
    void SetWaitingAny();
    void ClearWaitingAny() { waitingAny = false; };
    uint16_t GetSentPacketMsgID() { return sentPacket->GetMsgId(); };
    sockaddr_in GetRemoteHostAddress() { return remoteHost; };
    int GetSocketFD() { return sockfd; };
    /**
     * Send packet just one time
     * @param packet packet to be sent
     */
    void SendPacket(UDP_Packet* packet);
    /**
     * First needs to be used method SetPacketToBeSend and than this method
     */
    void SendPacketWithTries();
    /**
     * Method which purpose is to receive packet from known address,
     * checks address but not the ports.
     * @return true if the packet was sent from right address and if it gets packet
     */
    bool ReceivePacketCheckAddr();
    /**
     * Method which purpose is to receive packet from any address.
     * @return true if it was successful and got packet
     */
    bool ReceivePacket();
    /**
     * If the packet come from different port it will return false and also
     * rewrite port number to the previous one.
     * @return true ... port stayed same
     *         false ... port from which the packet was sent is not same as the original port
     */
    bool CheckSrcPort();
    /**
     * If before we received Reply packet from dynamic packet it will
     * rewrite the port back to dynamic port so no errors can occur.
     * In case it transmission did not receive any packet before with
     * dynamic port it will not have any effect on internal state of UDP_Transmission.
     * @brief Checks if the src port is equal to default server port of ipk24-chat protocol
     * @return true whether the src port is default server port
     *         false whether the src port differ from default server port
     */
    bool CheckDefaultServerSrcPort();
    bool ReceivePacketCheckSrcPort();
};


#endif //IPK24_CHAT_CLIENT_UDP_TRANSMISSION_H
