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

  int sockfd = prepareWelcomeSocket(args);

  if(args.socketType == SOCK_DGRAM){
    UDP_DemoServer_loop(args, sockfd);
  } else {
    TCP_DemoServer_loop(sockfd);
  }

  close(sockfd);

  return 0;
}