#include <windows.h>
#include <iostream>
#include <string>
#include <vector>

// ================================================
// OOP CONCEPT 1: ENCAPSULATION - Message Class
// ================================================
class Message {
private:
    std::string role;
    std::string content;
public:
    Message(std::string r, std::string c) : role(r), content(c) {}
    std::string getRole()    { return role;    }
    std::string getContent() { return content; }
};

// ================================================
// OOP CONCEPT 2: ABSTRACTION - Abstract Bot Class
// ================================================
class Bot {
protected:
    std::string name;
    std::string model;
public:
    Bot(std::string n, std::string m) : name(n), model(m) {}
    virtual std::string chat(const std::string& input) = 0;
    virtual std::string getName() { return name; }
    virtual ~Bot() {}
};

// ================================================
// OOP CONCEPT 3: FILE HANDLING - ChatHistory Class
// ================================================
class ChatHistory {
private:
    std::vector<Message*> messages;

    // Escape special characters for JSON
    std::string escapeJSON(const std::string& s) {
        std::string out;
        for (char c : s) {
            if (c == '"')       out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else                out += c;
        }
        return out;
    }

public:
    void add(Message* m) { messages.push_back(m); }

    std::string toJSON() {
        std::string json = "[";
        for (int i = 0; i < (int)messages.size(); i++) {
            json += "{\"role\":\"" + messages[i]->getRole() + "\",";
            json += "\"content\":\"" + escapeJSON(messages[i]->getContent()) + "\"}";
            if (i < (int)messages.size() - 1) json += ",";
        }
        json += "]";
        return json;
    }

    void saveToFile() {
        FILE* f = fopen("chat_history.txt", "w");
        if (f) {
            fprintf(f, "===== COLLEGEBOT CHAT HISTORY =====\n");
            for (auto& m : messages)
                fprintf(f, "[%s]: %s\n", m->getRole().c_str(), m->getContent().c_str());
            fprintf(f, "===================================\n");
            fclose(f);
        }
    }

    void clear() {
        for (auto& m : messages) delete m;
        messages.clear();
    }

    ~ChatHistory() { clear(); }
};

// ================================================
// OOP CONCEPT 4: INHERITANCE - OllamaBot from Bot
// ================================================
class OllamaBot : public Bot {
private:
    ChatHistory history;

    std::string sendToOllama(const std::string& messagesJSON) {
        // Write request body to a temp file
        FILE* f = fopen("req.json", "w");
        if (!f) return "Error creating request file!";
        fprintf(f, "{\"model\":\"tinyllama:latest\",\"messages\":%s,\"stream\":false}",
                messagesJSON.c_str());
        fclose(f);

        // Use curl to call Ollama and save response
        system("curl -s -X POST http://localhost:11434/api/chat "
               "-H \"Content-Type: application/json\" "
               "-d @req.json -o res.json 2>nul");

        // Read response file
        FILE* r = fopen("res.json", "r");
        if (!r) return "Error reading response!";

        std::string response = "";
        char buf[256];
        while (fgets(buf, sizeof(buf), r) != NULL)
            response += buf;
        fclose(r);

        // Simple parse - find "content":"..." in response
        std::string key = "\"content\":\"";
        size_t start = response.find(key);
        if (start == std::string::npos) return "Could not parse response!";

        start += key.length();
        std::string result = "";
        for (size_t i = start; i < response.size(); i++) {
            if (response[i] == '"' && response[i-1] != '\\') break;
            if (response[i] == '\\' && i+1 < response.size()) {
                if (response[i+1] == 'n')      { result += '\n'; i++; }
                else if (response[i+1] == '"') { result += '"';  i++; }
                else                             result += response[i];
            } else {
                result += response[i];
            }
        }

        // Cleanup temp files
        remove("req.json");
        remove("res.json");

        return result.empty() ? "No response!" : result;
    }

public:
    OllamaBot() : Bot("CollegeBot", "tinyllama:latest") {
        history.add(new Message("system",
            "You are CollegeBot, a helpful college assistant. "
            "Help students with study tips, exam prep, attendance, "
            "timetable, CGPA and motivation. Keep answers short and friendly. "
            "You are talking to a 1st year BTech CSE AI student in India."
        ));
    }

    // OOP CONCEPT 5: POLYMORPHISM - overriding pure virtual
    std::string chat(const std::string& input) override {
        history.add(new Message("user", input));
        std::string response = sendToOllama(history.toJSON());
        history.add(new Message("assistant", response));
        return response;
    }

    void save() { history.saveToFile(); }
};

// ================================================
// CONSOLE UI
// ================================================
void setColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void printBanner() {
    setColor(11);
    std::cout << "\n";
    std::cout << "  +==========================================+\n";
    std::cout << "  |    COLLEGEBOT - AI COLLEGE ASSISTANT     |\n";
    std::cout << "  |     Powered by TinyLlama + C++ OOP       |\n";
    std::cout << "  +==========================================+\n";
    setColor(7);
    std::cout << "\n  Type your question and press Enter!\n";
    std::cout << "  Commands: 'save' = save chat | 'exit' = quit\n\n";
}

void printLoading() {
    setColor(13);
    std::cout << "\n  Thinking";
    for (int i = 0; i < 3; i++) {
        Sleep(400);
        std::cout << "." << std::flush;
    }
    setColor(7);
    std::cout << "\n";
}

// ================================================
// MAIN
// ================================================
int main() {
    SetConsoleTitleA("CollegeBot - C++ OOP Project");

    OllamaBot* bot = new OllamaBot();
    printBanner();

    setColor(10);
    std::cout << "  Bot: ";
    setColor(7);
    std::cout << "Hey! I am CollegeBot! Ask me about study tips, exams, attendance, CGPA or motivation!\n\n";

    std::string input;

    while (true) {
        setColor(14);
        std::cout << "  You: ";
        setColor(7);
        std::getline(std::cin, input);

        if (input.empty()) continue;

        if (input == "exit" || input == "quit" || input == "bye") {
            setColor(11);
            std::cout << "\n  Bot: Goodbye! Good luck with your studies!\n\n";
            setColor(7);
            break;
        }

        if (input == "save") {
            bot->save();
            setColor(11);
            std::cout << "\n  Chat saved to chat_history.txt!\n\n";
            setColor(7);
            continue;
        }

        printLoading();

        std::string response = bot->chat(input);

        setColor(10);
        std::cout << "\n  Bot: ";
        setColor(7);
        std::cout << response << "\n\n";
    }

    delete bot;
    return 0;
}