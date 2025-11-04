#pragma once
#include <string>

class Message {
private:
    std::string sender;
    std::string recipient;
    std::string text;
    bool isPrivate;

public:
    Message(const std::string& sender,
        const std::string& recipient,
        const std::string& text,
        bool isPrivate = false);

    std::string getSender() const;
    std::string getRecipient() const;
    std::string getText() const;
    bool getIsPrivate() const;
};;

