#include <iostream>
#include <fstream>
#include <string>
#include <array>
#include <memory>
#include "httplib.h"

using namespace std;

// Yeh function hamare terminal commands (Docker) ko run karega aur output capture karega
string executeCommand(const char* cmd) {
    array<char, 128> buffer;
    string result;
    // Windows par terminal command run karne ke liye _popen ka use hota hai
    unique_ptr<FILE, decltype(&_pclose)> pipe(_popen(cmd, "r"), _pclose);
    if (!pipe) return "Error running command";
    
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}

int main() {
    httplib::Server svr;

    // Jab website hamare server par code bhejegi...
    svr.Post("/run", [](const httplib::Request& req, httplib::Response& res) {
        // CORS headers taaki browser error na de
        res.set_header("Access-Control-Allow-Origin", "*");

        // 1. Website se aaye code ko ek temporary file mein save karo
        ofstream out("temp.cpp");
        out << req.body;
        out.close();

        // 2. Wahi Docker command run karo jo humne abhi test ki thi
        string cmd = "docker run --rm -v \"%cd%\":/usr/src/app cpp-compiler sh -c \"g++ temp.cpp -o app && ./app\" 2>&1";
        string output = executeCommand(cmd.c_str());

        // 3. Jo bhi output aaya, usko wapas website par bhej do
        res.set_content(output, "text/plain");
    });

    // Browser ke security checks (Preflight) handle karne ke liye
    svr.Options("/run", [](const httplib::Request&, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "POST");
        res.set_header("Access-Control-Allow-Headers", "*");
    });

    cout << "Bridge Server is running on http://localhost:8080" << endl;
    cout << "Waiting for C++ code from your website..." << endl;
    
    svr.listen("localhost", 8080);
    return 0;
}