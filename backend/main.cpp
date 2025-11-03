#include <fstream>
#include <iostream>
#include "server/headers/app.hpp"
using namespace std;

int main() {
    fstream dbConfig{"db_config.json"};
    fstream config{"config.json"};

    App::app().dbConfig(dbConfig);
    App::app().config(config);

    dbConfig.close();
    config.close();

    App::app().run();
}