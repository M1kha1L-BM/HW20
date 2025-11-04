#include "Message.h"

Message::Message(const std::string& sender,
    const std::string& recipient,
    const std::string& text,
    bool isPrivate)
    : sender(sender), recipient(recipient), text(text), isPrivate(isPrivate) {
}

std::string Message::getSender() const { return sender; }
std::string Message::getRecipient() const { return recipient; }
std::string Message::getText() const { return text; }
bool Message::getIsPrivate() const { return isPrivate; }
