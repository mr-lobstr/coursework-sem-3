#include <fstream>
#include <iostream>
#include "headers/app.hpp"
using namespace std;

int main() {
    fstream configFile{"config.json"};

    App::app().config(configFile);
    configFile.close();

    App::app().run();
}