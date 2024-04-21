/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 28. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <set>
#include <poll.h>
#include <sys/epoll.h>
#include <unordered_map>
#include "../include/logic_loop.h"
#include "../include/UDP/UDP_Transmission.h"
#include "../include/UDP/UDP_Session.h"
#include "../include/UDP/UDP_Server_Session.h"
#include "../include/Command.h"
#include "../include/ChannelManager.h"
#include "../include/IO.h"
#include "../include/TCP/TCP_Packet.h"
#include "../include/TCP/TCP_Session.h"
#include "../include/helpful_functions.h"

using namespace std;

void UDP_Client_loop(Args args, int sockfd) {
  setSocketTimeout(args, sockfd);
  UDP_Transmission transmission(args, sockfd);
  UDP_Session session;
  Command cmds;
  int pollResult;
  int pollSize = NUM_OF_FILE_DESCRIPTORS;
  pollfd pollFds[NUM_OF_FILE_DESCRIPTORS] = {{.fd = STDIN_FILENO, .events = POLLIN},
                                             {.fd = sockfd, .events = POLLIN}};
  pollfd* pollFdPtr = pollFds;
  int timeout = args.udp_timeout;
  while(session.GetState() != Session::EXIT) {
    timeout = !transmission.IsSending() && !transmission.IsWaitingReply() && !transmission.IsWaitingAny() && cmds.Available() ? 0 : args.udp_timeout;
    pollResult = poll(pollFdPtr, pollSize, timeout);
    if(wasSigint) {
      session.HandleSigint(transmission);
    } else if(pollResult == -1){
      close(sockfd);
      io::exitInternalError("poll function failed.");
    } else if(pollResult == 0) { // timeout occurred
      session.HandleSessionTimeout(cmds, transmission);
    } else { // some of the file descriptors is ready to be read
      if (pollFds[0].revents & POLLIN) { // read commands
        if (pollFds[0].revents & POLLHUP) { // read all commands redirected from file to stdin
          io::readRedirectedFileToStdin(cmds);
          io::printDbg("Reads from file.");
          pollFds[0].revents = 0;
          ++pollFdPtr;
          --pollSize;
        } else { // commands from real user
          io::printDbg("Reads from user.");
          io::readLineFromStdin(cmds, pollFds[0].events);
        }
        // test if some packet is not already being sent
        if(!transmission.IsSending() && !transmission.IsWaitingReply()) {
          cmds.NextCommand();
          session.HandleCommand(cmds, transmission);
        }
      }
      if (pollFds[1].revents & POLLIN) { // receive packet
        auto sessionState = session.GetState();
        if(sessionState == Session::START){
          session.HandleSessionStart(transmission);
        } else if (sessionState == Session::AUTH){
          session.HandleSessionAuth(transmission);
        } else if(sessionState == Session::OPEN){
          session.HandleSessionAuthorized(transmission);
        } else if(sessionState == Session::ERROR){
          session.HandleSessionError(transmission);
        } else if(sessionState == Session::BYE){
          session.HandleSessionBye(transmission);
        } else if(sessionState == Session::END){
          session.HandleSessionEnd(transmission);
        }
      }
    }
  }
}

void TCP_Client_loop(int sockfd){
  TCP_Session session;
  TCP_Packet sentPacket;
  TCP_Transmission transmission(sockfd);
  Command cmds;
  int pollResult;
  int pollSize = NUM_OF_FILE_DESCRIPTORS;
  pollfd pollFDs[NUM_OF_FILE_DESCRIPTORS] = {{.fd = STDIN_FILENO, .events = POLLIN},
                                             {.fd = sockfd, .events = POLLIN | POLLRDHUP}};
  pollfd* pollFdPtr = pollFDs;
  int timeout;
  while((session.GetState()) != Session::EXIT){
    timeout = !transmission.IsWaitingReply() && cmds.Available() ? 0 : -1;
    pollResult = poll(pollFDs, pollSize, timeout);
    if(wasSigint){
      session.HandleSigint(sentPacket, transmission);
    } else if(pollResult == -1){
      close(sockfd);
      io::exitInternalError("poll failed.");
    } else if(pollResult == 0){
      cmds.NextCommand();
      session.HandleCommand(cmds, sentPacket, transmission);
    } else {
      if(pollFDs[0].revents & POLLIN){
        if(pollFDs[0].revents & POLLHUP){ // read input from file (pipe)
          io::readRedirectedFileToStdin(cmds);
          io::printDbg("Reads from file.");
          pollFDs[0].revents = 0;
          --pollSize;
          ++pollFdPtr;
        } else { // read input from user
          io::printDbg("Reads from user.");
          io::readLineFromStdin(cmds, pollFDs[0].events);
        }
        if(!transmission.IsWaitingReply()){
          cmds.NextCommand();
          session.HandleCommand(cmds, sentPacket, transmission);
        }
      }
      if(pollFDs[1].revents & POLLIN){ // received bytes from server
        transmission.ReceivePacket(); // receive bytes from server
        if(session.GetState() == Session::START || session.GetState() == Session::AUTH){
          session.HandleStartOrAuth(sentPacket, transmission);
        }
        if(session.GetState() == Session::OPEN) {
          session.HandleAuthorized(sentPacket, transmission);
        }
      }
      if(pollFDs[1].revents & POLLRDHUP){
        io::printDbg("Server closed connection.");
        shutdown(transmission.GetSockFd(), SHUT_RDWR);
        session.SetState(Session::EXIT);
      }
    }
  }
}

void UDP_Server_loop(Args args, int welcome_sock) {
  setSocketTimeout(args, welcome_sock);
  UDP_Transmission w_transmission(args, welcome_sock);
  epoll_event events[MAX_NUM_EVENTS];
  FDesc filedesc;
  ChannelManager channelManager;

  int epollfd = epoll_create1(0);
  filedesc.epollfd = epollfd;
  if (epollfd == -1) {
    // TODO close all file descriptors and dealocate or use shared poiters to the sessions
    io::exitInternalError("epoll_create1 failed");
  }

  if (epoll_add(epollfd, welcome_sock, EPOLLIN) == -1) {
    // TODO close all file descriptors and dealocate or use shared poiters to the sessions
    io::exitInternalError("epoll_ctl failed");
  }

  int epollResult;
  while (true) { // until sigint was not received and handled
    epollResult = epoll_wait(epollfd, events, MAX_NUM_EVENTS, -1);
    if (wasSigint) {
      // todo in all sessions which are opened send bye packet
//      session.HandleSigint(transmission);
    } else if (epollResult == -1) {
      close(welcome_sock); // todo close all other descriptors
      io::exitInternalError("poll function failed.");
    }
    // some of the file descriptors is ready to be read
    for (unsigned int i = 0; i < epollResult; i++) {
      if (!(events[i].events & EPOLLIN)) {
        io::exitInternalError("events returned not EPOLLIN");
      }
      if (events[i].data.fd == welcome_sock) { // receive new connection packet
        UDP_Server_Session::HandleConnectionPacket(w_transmission, filedesc);
      } else if (filedesc.udpSockets.find(events[i].data.fd) != filedesc.udpSockets.end()) { // handle received packet
        auto session = filedesc.udpSockets.at(events[i].data.fd);
        auto sessionState = session->GetState();
//        if (sessionState == Session::START || sessionState == Session::AUTH) {
//          session.HandleSessionStart(transmission); }
        if (sessionState == Session::OPEN) {
          session->HandleSessionAuthorized();
        } else if (sessionState == Session::ERROR) {
          session->HandleSessionError();
        } else if (sessionState == Session::BYE) {
          session->HandleSessionBye();
        } else if (sessionState == Session::END){
          session->HandleSessionEnd();
        }
      } else if (filedesc.timers.find(events[i].data.fd) != filedesc.timers.end()){ // handle timeout
        auto session = filedesc.timers.at(events[i].data.fd);
        session->HandleSessionTimeout(filedesc);
      }
    }
  }
}


void TCP_Server_loop(int sockfd) {
  while(true);
}