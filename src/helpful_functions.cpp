/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 7. 3. 2024                 *
 * * * * * * * * * * * * * * * * * * * */

#include <iostream>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <unistd.h>
#include <getopt.h>
#include <sys/epoll.h>
#include "../include/helpful_functions.h"
#include "../include/Str.h"
#include "../include/IO.h"

using namespace std;

int connectClientSocket(Args & args){
  int sock;
  addrinfo* result, *result_ptr;
  addrinfo hints{.ai_family = AF_INET,
                 .ai_socktype = args.socketType};
  string str_server_port = to_string(ntohs(args.serverAddr.sin_port));
  int status = getaddrinfo(args.hostname_ipaddress.c_str(), str_server_port.c_str(), &hints, &result);
  if(status != 0){
    string err = "getaddrinfo: " + string(gai_strerror(status));
    io::exitInternalError(err);
  }

  for(result_ptr = result; result_ptr != nullptr; result_ptr = result_ptr->ai_next){
    sock = socket(result_ptr->ai_family, result_ptr->ai_socktype, result_ptr->ai_protocol);
    if(sock == -1) {
      continue;
    }

    if(connect(sock, result_ptr->ai_addr, result_ptr->ai_addrlen) != -1) {
      if(args.socketType == SOCK_DGRAM) { // bind UDP socket to local address and dynamic port
        close(sock);
        if((sock = socket(result_ptr->ai_family, result_ptr->ai_socktype, result_ptr->ai_protocol)) == -1){
          io::exitInternalError("socket failed.");
        }
        sockaddr_in client{.sin_port = ANY_PORT};
        client.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(sock, (struct sockaddr *) &client, sizeof(client)) == -1) {
          close(sock);
          io::exitInternalError("Bind failed.");
        }
      }
      auto sa_in = reinterpret_cast<const sockaddr_in*>(result_ptr->ai_addr);
      args.serverAddr.sin_addr = sa_in->sin_addr;
      break; // Success
    }
    close(sock);
  }

  freeaddrinfo(result);

  if(result_ptr == nullptr){
    io::exitInternalError("Could not connect.");
  }

  return sock;
}

int prepareWelcomeSocket(Args & args) {
  int welcome_sock = socket(AF_INET, args.socketType, 0);
  if(welcome_sock == -1){
    io::exitInternalError("socket function failed.");
  }

  if(args.socketType == SOCK_STREAM) {
    int enable = 1;
    if(setsockopt(welcome_sock, SOL_SOCKET, SO_REUSEADDR,&enable, sizeof(enable)) == -1){
      close(welcome_sock);
      io::exitInternalError("setsockopt failed.");
    }
  }

  if(bind(welcome_sock, (const sockaddr*) &args.serverAddr, sizeof(args.serverAddr)) < 0){
    close(welcome_sock);
    io::exitInternalError("bind failed.");
  }

  if(args.socketType == SOCK_STREAM) {
    int max_wait_connections = 1;
    if (listen(welcome_sock, max_wait_connections) < 0)
    {
      close(welcome_sock);
      io::exitInternalError("listen failed.");
    }
  }

  return welcome_sock;
}

int createUDPConnectionSocket(){
  sockaddr_in serverAddr = {.sin_family = AF_INET, .sin_port = ANY_PORT, .sin_addr = {.s_addr = INADDR_ANY}};
  int connection_sock = socket(AF_INET, SOCK_DGRAM, 0);
  if(connection_sock == -1){
    io::exitInternalError("socket function failed.");
  }

  if(bind(connection_sock, (const sockaddr*) &serverAddr, sizeof(serverAddr)) < 0){
    close(connection_sock);
    io::exitInternalError("bind failed.");
  }

  return connection_sock;
}

void setSocketTimeout(const Args & args, int sockfd){
  timeval timeout{.tv_sec = 0, .tv_usec = args.udp_timeout};
  if(setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1){
    io::exitInternalError("Timeout could not be set");
  }
}

void signalHandler(int signal){
  wasSigint = true;
}

Args parse_client_args(int argc, char *argv[]){
  Args args;
  string protocol;
  const char* opts = "t:s:p:d:r:hg";
  int opt;
  while ((opt = getopt(argc, argv, opts)) != -1) {
    switch (opt) {
      case 't':
        protocol = str::toLower(optarg);
        if(protocol == "tcp"){
          args.socketType = SOCK_STREAM;
        }
        else if(protocol == "udp"){
          args.socketType = SOCK_DGRAM;
        }
        else{
          io::exitInternalError("Invalid transport protocol");
        }
        break;
      case 's':
        args.hostname_ipaddress = optarg;
        break;
      case 'p':
        args.serverAddr.sin_port = htons(stoi(optarg));
        break;
      case 'd':
        args.udp_timeout = stoi(optarg);
        break;
      case 'r':
        args.udp_retransmissions= stoi(optarg);
        break;
      case 'h':
        // Print help message
        std::cout << "Usage: " << argv[0] << " [options]" << std::endl;
        std::cout << "Options:" << std::endl;
        std::cout << "  -t <protocol>    Transport protocol used for connection (tcp or udp)" << std::endl;
        std::cout << "  -s <address>     Server IP or hostname" << std::endl;
        std::cout << "  -p <port>        Server port (default: 4567)" << std::endl;
        std::cout << "  -d <timeout>     UDP confirmation timeout (default: 250)" << std::endl;
        std::cout << "  -r <retries>     Maximum number of UDP retransmissions (default: 3)" << std::endl;
        std::cout << "  -h               Prints program help output and exits" << std::endl;
        std::cout << "  -g               Enables debug mode" << std::endl;
        exit(EXIT_SUCCESS);
      case 'g':
        io::debug = true;
        break;
      default:
        string err = "Usage: " + string(argv[0]) + " -t <protocol> -s <address> [-p <port>] [-d <timeout>] [-r <retries>] [-h]";
        io::exitInternalError(err);
    }
  }
  if(protocol.empty()){
    io::exitInternalError("No transport protocol was selected.");
  }
  if(args.hostname_ipaddress.empty()){
    io::exitInternalError("No hostname or ipaddress was given.");
  }
  return args;
}

Args parse_server_args(int argc, char *argv[]){
  Args args;
  args.serverAddr.sin_addr.s_addr = INADDR_ANY;
  const char* opts = "l:p:d:r:h";
  int opt;
  while ((opt = getopt(argc, argv, opts)) != -1) {
    switch (opt) {
      case 'l':
        args.hostname_ipaddress = optarg;
        inet_aton(optarg, &args.serverAddr.sin_addr);
        break;
      case 'p':
        args.serverAddr.sin_port = htons(stoi(optarg));
        break;
      case 'd':
        args.udp_timeout = stoi(optarg);
        break;
      case 'r':
        args.udp_retransmissions= stoi(optarg);
        break;
      case 'h':
        // Print help message
        std::cout << "Usage: " << argv[0] << " [options]" << std::endl;
        std::cout << "Options:" << std::endl;
        std::cout << "  -t <protocol>    Transport protocol used for connection (tcp or udp)" << std::endl;
        std::cout << "  -l <address>     Server listening IP address (default: 0.0.0.0)" << std::endl;
        std::cout << "  -p <port>        Server listening port (default: 4567)" << std::endl;
        std::cout << "  -d <timeout>     UDP confirmation timeout (default: 250)" << std::endl;
        std::cout << "  -r <retries>     Maximum number of UDP retransmissions (default: 3)" << std::endl;
        std::cout << "  -h               Prints program help output and exits" << std::endl;
        exit(EXIT_SUCCESS);
      default:
        string err = "Usage: " + string(argv[0]) + " [-l <listening_address>] [-p <port>] [-d <timeout>] [-r <retries>] [-h]";
        io::exitInternalError(err);
    }
  }
  return args;
}

int epoll_add(int epollfd, int fd, uint32_t events){
  epoll_event epollEvent = {.events = events, .data = {.fd = fd}};
  return epoll_ctl(epollfd, EPOLL_CTL_ADD, fd, &epollEvent);
}

int epoll_rm(int epollfd, int fd){
  epoll_event epollEvent = {.data = {.fd = fd}};
  return epoll_ctl(epollfd, EPOLL_CTL_DEL, fd, &epollEvent);
}

int epoll_mod(int epollfd, int fd, uint32_t events){
  epoll_event epollEvent = {.events = events, .data = {.fd = fd}};
  return epoll_ctl(epollfd, EPOLL_CTL_MOD, fd, &epollEvent);
}