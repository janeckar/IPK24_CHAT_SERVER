/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 27. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_IO_H
#define IPK24_CHAT_CLIENT_IO_H

#include <queue>
#include <string>
#include "Command.h"

namespace io {
    extern bool debug;
    // output
    void printIncomingError(const std::string & displayName, const std::string & messageContent);
    void printInternalError(const std::string & errorMsg);
    void printMessage(const std::string & displayName, const std::string & messageContent);
    void printReply(bool result, const std::string & reason);
    void printConfirm(uint16_t refMsgID);
    void printAuth(uint16_t msgID, const std::string & username, const std::string & secret, const std::string & displayName);
    void printAuth(const std::string & username, const std::string & secret, const std::string & displayName);
    void printJoin(uint16_t msgID, const std::string & channelID, const std::string & displayName);
    void printJoin(const std::string & channelID, const std::string & displayName);
    void printBye(uint16_t msgID);
    void printBye();
    void printSentPrefix();
    void printRecvPrefix();
    void printAddress(sockaddr_in address);
    void printCommandHelp();
    void printCommandTestHelp();
    void printDbg(const std::string & error);
    void exitInternalError(const std::string & error);


    // input
    void readRedirectedFileToStdin(Command & commands);
    void readLineFromStdin(Command & commands, short & pollEvents);
}


#endif //IPK24_CHAT_CLIENT_IO_H
