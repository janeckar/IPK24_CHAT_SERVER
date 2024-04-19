/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 28. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <sys/timerfd.h>
#include "../../include/UDP/UDP_Server_Session.h"
#include "../../include/IO.h"

// private

void UDP_Server_Session::PrintRemoteAddress() {
  sockaddr_in remoteAddr = udpTransmission.GetRemoteHostAddress();

}

// public

UDP_Server_Session::UDP_Server_Session(struct sockaddr_in remote_host, uint16_t udp_retransmission, int sock_fd)
        : udpTransmission(remote_host, udp_retransmission, sock_fd){
  timerfd = timerfd_create(CLOCK_MONOTONIC, 0); // TODO check if there cannot be any bug with not releasing the transmission sock
  if(timerfd == -1){
    io::exitInternalError("timer_create failed.");
  }
}

UDP_Server_Session::~UDP_Server_Session() {
  close(timerfd);
}

void UDP_Server_Session::HandleSessionStart(UDP_Transmission &transmission) {
  UDP_Session::HandleSessionStart(transmission);
}

void UDP_Server_Session::HandleSessionAuth(UDP_Transmission &transmission) {
  UDP_Session::HandleSessionAuth(transmission);
}

void UDP_Server_Session::HandleSessionAuthorized(UDP_Transmission &transmission) {
  UDP_Session::HandleSessionAuthorized(transmission);
}

void UDP_Server_Session::HandleSessionError(UDP_Transmission &transmission) {
  UDP_Session::HandleSessionError(transmission);
}

void UDP_Server_Session::HandleSessionBye(UDP_Transmission &transmission) {
  UDP_Session::HandleSessionBye(transmission);
}

void UDP_Server_Session::HandleSessionEnd(UDP_Transmission &transmission) {
  UDP_Session::HandleSessionEnd(transmission);
}

void UDP_Server_Session::HandleSessionTimeout(UDP_Transmission &transmission) {

}

void UDP_Server_Session::HandleSigint(UDP_Transmission &transmission) {
  UDP_Session::HandleSigint(transmission);
}

void UDP_Server_Session::PrintReceivedPacket(UDP_Packet *receivedPacket) {
  if(receivedPacket->GetPacketType() != Packet::UNKNOWN){
    // print message remoteClientAddress
    receivedPacket->PrintPacket();
  }
}
