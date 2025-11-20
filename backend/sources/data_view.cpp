#include <pqxx/result>
#include "../headers/data_view.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;
    

vector<DataView> DataView::toArray(result const& result) {
    vector<DataView> res{};
    res.reserve(result.size());

    for (auto row : result) {
        res.emplace_back(row);
    }
    return res;
}


vector<DataView> DataView::toArray(nlohmann::json const& j) {
    if (not j.is_array()) {
        throw Runtime{"json must contain an array"};
    }

    vector<DataView> res{};
    res.reserve(j.size());

    for (auto const& je : j) {
        res.emplace_back(je);
    }
    return res;
}