#include "Chat.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace std;

Chat::Chat() {
    loadUsers();
    loadMessages();
}

Chat::~Chat() {
    saveUsers();
    saveMessages();
    network.stop();
}

shared_ptr<User> Chat::findUserByLogin(const string& login) {
    for (auto& user : users)
        if (user->getLogin() == login)
            return user;
    return nullptr;
}

void Chat::loadUsers() {
    ifstream fin("data/users.txt");
    if (!fin) return;

    string login, password, name;
    while (getline(fin, login) && getline(fin, password) && getline(fin, name)) {
        users.push_back(make_shared<User>(login, password, name));
    }
    fin.close();
}

void Chat::saveUsers() {
    ofstream fout("data/users.txt");
    for (auto& user : users) {
        fout << user->getLogin() << endl;
        fout << user->getPassword() << endl;
        fout << user->getName() << endl;
    }
    fout.close();
}

void Chat::loadMessages() {
    ifstream fin("data/messages.txt");
    if (!fin) return;

    string sender, recipient, isPrivateStr, text;
    while (getline(fin, sender) && getline(fin, recipient) &&
        getline(fin, isPrivateStr) && getline(fin, text)) {
        bool isPrivate = (isPrivateStr == "1");
        allMessages.emplace_back(sender, recipient, text, isPrivate);
    }
    fin.close();

    // распределяем сообщения пользователям
    for (auto& msg : allMessages) {
        if (msg.getRecipient() != "all") {
            auto user = findUserByLogin(msg.getRecipient());
            if (user) user->addMessage(msg);
        }
        else {
            for (auto& user : users)
                if (user->getLogin() != msg.getSender())
                    user->addMessage(msg);
        }
    }
}

void Chat::saveMessages() {
    ofstream fout("data/messages.txt");
    for (auto& msg : allMessages) {
        fout << msg.getSender() << endl;
        fout << msg.getRecipient() << endl;
        fout << (msg.getIsPrivate() ? "1" : "0") << endl;
        fout << msg.getText() << endl;
    }
    fout.close();
}

void Chat::registerUser() {
    cout << "Регистрация нового пользователя" << endl;
    string login, password, name;

    cout << "Введите логин: ";
    cin >> login;
    if (findUserByLogin(login)) {
        cout << "Такой логин уже существует" << endl;
        return;
    }

    cout << "Введите пароль: ";
    cin >> password;
    cout << "Введите имя: ";
    cin.ignore();
    getline(cin, name);

    users.push_back(make_shared<User>(login, password, name));
    cout << "Пользователь зарегистрирован" << endl;
}

void Chat::login() {
    cout << "Вход в систему" << endl;
    string login, password;
    cout << "Логин: ";
    cin >> login;
    cout << "Пароль: ";
    cin >> password;

    auto user = findUserByLogin(login);
    if (user && user->getPassword() == password) {
        loggedInUser = user;
        cout << "Добро пожаловать, " << user->getName() << "!" << endl;
    }
    else {
        cout << "Неверный логин или пароль" << endl;
    }
}

void Chat::logout() {
    if (loggedInUser) {
        cout << "Вы вышли из системы" << endl;
        loggedInUser.reset();
    }
    else {
        cout << "Вы не вошли в систему" << endl;
    }
}

void Chat::sendMessage() {
    if (!loggedInUser) {
        cout << "Сначала войдите в систему" << endl;
        return;
    }

    cout << "Введите логин получателя (или 'all' для общего чата): ";
    string to;
    cin >> to;

    cout << "Введите сообщение: ";
    cin.ignore();
    string text;
    getline(cin, text);

    if (to == "all") {
        for (auto& user : users) {
            if (user->getLogin() != loggedInUser->getLogin())
                user->addMessage(Message(loggedInUser->getName(), "all", text, false));
        }
        allMessages.emplace_back(loggedInUser->getName(), "all", text, false);
        network.sendMessageToPeers(loggedInUser->getName() + " (всем): " + text);
        cout << "Сообщение отправлено всем пользователям" << endl;
    }
    else {
        auto recipient = findUserByLogin(to);
        if (recipient) {
            Message msg(loggedInUser->getName(), to, text, true);
            recipient->addMessage(msg);
            allMessages.push_back(msg);
            network.sendMessageToPeers(loggedInUser->getName() + " -> " + to + ": " + text);
            cout << "Сообщение отправлено пользователю " << recipient->getName() << "." << endl;
        }
        else {
            cout << "Пользователь не найден" << endl;
        }
    }
}

void Chat::checkMessages() {
    if (!loggedInUser) {
        cout << "Сначала войдите в систему" << endl;
        return;
    }
    loggedInUser->showInbox();
}

void Chat::startNetworking() {
    unsigned short port;
    cout << "Введите порт для вашего сервера (например, 54000): ";
    cin >> port;

    network.startServer(port);

    string ip;
    cout << "Введите IP другого узла (или 0, если нет): ";
    cin >> ip;

    if (ip != "0") {
        unsigned short peerPort;
        cout << "Введите порт другого узла: ";
        cin >> peerPort;
        network.connectToPeer(ip, peerPort);
    }
}

void Chat::run() {
    startNetworking();

    while (true) {
        cout << "\n--- Меню ---\n";
        cout << "1. Регистрация\n";
        cout << "2. Вход\n";
        cout << "3. Отправить сообщение\n";
        cout << "4. Проверить сообщения\n";
        cout << "5. Выйти из аккаунта\n";
        cout << "6. Выход из программы\n";
        cout << "Выберите действие: ";

        string choice;
        cin >> choice;

        if (choice == "1") registerUser();
        else if (choice == "2") login();
        else if (choice == "3") sendMessage();
        else if (choice == "4") checkMessages();
        else if (choice == "5") logout();
        else if (choice == "6") {
            cout << "Сохранение данных и выход..." << endl;
            break;
        }
        else cout << "Неверный ввод" << endl;
    }
}
