/* * * * * * * * * * * * * * * * * * * *
 * author: Radek Janečka               *
 * email: xjanec34@stud.fit.vutbr.cz   *
 * created: 23. 2. 2024                *
 * * * * * * * * * * * * * * * * * * * */

#ifndef IPK24_CHAT_CLIENT_STR_H
#define IPK24_CHAT_CLIENT_STR_H

#include <string>
#include <functional>

namespace str {
    const int SECRET_MAXLENGTH = 128;
    const int USERNAME_DISPLAYNAME_CHANNELID_MAXLENGTH = 20;
    const int MESSAGE_CONTENT_MAXLENGTH = 1400;
    const uint32_t  PRINT_LENGHT_OF_MSG_CONTENT = 10;

    /**
     * @brief Converts string to upper case
     * @param input string to be converted
     * @return string in upper case
     */
    std::string toUpper(const std::string &input);

    /**
     * @brief Converts string to lower case
     * @param input string to be converted
     * @return string in lower case
     */
    std::string toLower(const std::string &input);

    /**
     * if in the input string there is tcp message it extracts it
     * the remaining content is left
     * @param input TCP buffer with potential messages
     * @return on Success TCP message
     *         on Fail empty string
     */
    std::string getTCPMessage(std::string & input);

    std::string getShorterString(const std::string &input, uint32_t newLength);

    /**
     * Reads word from index inside of a input string
     * after it reaches Space or CRLF sequence it will
     * return word.
     * @param input string from which it reads
     * @param index inside of the string
     * @return word or CRLF
     */
    std::string readWordOrCRLF(const std::string & input, int & index);

    /**
     * Reads line from index inside of a input string
     * after it reaches CRLF sequence it will return line
     * @param input string from which it reads
     * @param index inside of the string
     * @return line or CRLF
     */
    std::string readLineOrCRLF(const std::string & input, int & index);

    /**
     * Replaces special chars for slash and char shortcut
     * @param input string which can contain special chars
     * @return string with only printable characters
     */
    std::string replaceSChar(const std::string & input);

    /**
     * @brief Tells if the string characters correspond to the predicate
     * @param text string text whose characters are tested
     * @param predicate tells if the character is of some type
     * @return true whether the string characters corresponds to the predicate
     */
    bool consistsOf(const std::string &text, const std::function<bool(unsigned char)> &predicate);

    /**
     * @brief Tells if the char is Alpha, Number or Hyphen
     * @param c char to be tested
     * @return true if the char is Alpha, Number or Hyphen
     */
    bool isAlphaNumHyphen(const char &c);

    /**
     * @brief Tells if the char is Visible (Printable) character
     * @param c char to be tested
     * @return true if the char is Visible character
     */
    bool isVisibleChar(const char &c);

    /**
     * @brief Tells if the char is Visible (Printable) character or Space
     * @param c char to be tested
     * @return true if the char is Visible character or Space
     */
    bool isVisibleCharSpace(const char &c);

    /**
     * @brief Tells if the string text is in Username or ChannelID format
     * @param text string to be tested
     * @return true if the text is in Username or ChannelID format
     */
    bool isUsernameOrChannelId(const std::string &text);

    /**
     * @brief Tells if the string text is valid Secret
     * @param text string to be tested
     * @return true if the text is valid Secret
     */
    bool isSecret(const std::string &text);

    /**
     * @brief Tells if the string text is valid DisplayName
     * @param text string to be tested
     * @return true if the text is valid DisplayName
     */
    bool isDisplayName(const std::string &text);

    /**
     * @brief Tells if the string text is valid Message Content
     * @param text string to be tested
     * @return true if the text is valid Message Content
     */
    bool isMsgContent(const std::string &text);
}

#endif //IPK24_CHAT_CLIENT_STR_H
