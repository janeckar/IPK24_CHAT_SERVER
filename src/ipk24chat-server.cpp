/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 28. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <csignal>
#include "../include/helpful_functions.h"
#include "../include/logic_loop.h"
#include "../include/IO.h"


bool wasSigint = false;
bool io::debug = false;

int main(int argc, char* argv[]){
  // main body
  signal(SIGINT, signalHandler);

  Args args = parse_server_args(argc, argv);

  int sockfd;
//  int pid = fork();
//  if(pid == 0) { // new process
    args.socketType = SOCK_DGRAM;
    sockfd = prepareWelcomeSocket(args);
    UDP_Server_loop(args, sockfd);
//    close(sockfd);
//    exit(EXIT_SUCCESS);
//  } else if(pid > 0){
//    args.socketType = SOCK_STREAM;
//    sockfd = prepareWelcomeSocket(args);
//    TCP_Server_loop(sockfd);
//  } else{
//    io::exitInternalError("fork failed");
//  }

  return 0;
}