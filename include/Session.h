/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 24. 3. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_SESSION_H
#define IPK24_CHAT_CLIENT_SESSION_H

#include <string>
#include "helpful_functions.h"

class Session {
  public:
    enum State{
        START = 0,
        AUTH  = 1,
        OPEN  = 2,
        ERROR = 3,
        BYE   = 4,
        END   = 5,
        EXIT  = 6
    };
  protected:
    std::string clientDisplayName;
    State state = START;
  public:
    [[nodiscard]] std::string GetDisplayName() const { return clientDisplayName; };
    void SetDisplayName(const std::string & display_name) { clientDisplayName = display_name; };
    [[nodiscard]] State GetState() const { return state; };
    void SetState(State nextState) { state = nextState; };
};


#endif //IPK24_CHAT_CLIENT_SESSION_H
