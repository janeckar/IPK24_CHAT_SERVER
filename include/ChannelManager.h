/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 29. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_COMMAND_TEST_H
#define IPK24_CHAT_CLIENT_COMMAND_TEST_H

#include "Command.h"

class Command_Test : public Command {
  public:
    struct REPLY{
        bool result;
        string displayName;
        string msgContent;
    };

    struct EXPECT_LOOSE_PACKET{
        Packet::Type type = Packet::UNKNOWN;
    };
  protected:
    std::variant<AUTH, JOIN, RENAME, MSG, REPLY, EXPECT_LOOSE_PACKET> cmdArgs;
    void ParseReplyArguments(const string & arguments);
    void ParseExpectLooseArguments(const string & arguments);
    void ParseErrorArguments(const string & arguments);
  public:
    void ReadCommand(const std::string & command) override;
    void PrintCommandHelp() override;
};


#endif //IPK24_CHAT_CLIENT_COMMAND_TEST_H
