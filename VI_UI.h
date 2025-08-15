#ifndef VI_UI_H
#define VI_UI_H

#include <string>

using namespace std;

class VI_UI {
public:
    void speak(const string& text);
    void prompt(const string& text);
    string listen();
};

#endif
