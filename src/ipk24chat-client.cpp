/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 27. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#include <unistd.h>
#include <csignal>
#include "../include/helpful_functions.h"
#include "../include/logic_loop.h"
#include "../include/IO.h"

using namespace std;
bool wasSigint = false;
bool io::debug = false;

int main(int argc, char *argv[]) {
  // main body
  signal(SIGINT, signalHandler);

  Args args;
  args = parse_client_args(argc, argv);
  int sock = connectClientSocket(args);

  if(args.socketType == SOCK_DGRAM){ // UDP protocol
    UDP_Client_loop(args, sock);
  }
  else{ // TCP protocol
    TCP_Client_loop(sock);
  }

  return 0;
}
