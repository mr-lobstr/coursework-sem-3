#include <iostream>
#include <map>
#include <algorithm>
#include <string>
#include <functional>
#include <boost/beast/http.hpp>

using namespace std;
using namespace boost::beast;

struct PathNodeHash {
    std::size_t colonHash = hash<string>{}(":");

    std::size_t operator()(string pathNode) {
        return pathNode[0] == ':'
                ? colonHash
                : hash<string{}(pathNode);
    };
};

int main() {

}