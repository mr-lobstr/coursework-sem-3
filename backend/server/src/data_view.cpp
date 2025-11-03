#include "../headers/data_view.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

bool DataView::isJson() const noexcept {
    return data_.index() == JSON;
}


bool DataView::isRow() const noexcept {
    return data_.index() == ROW;
}


json DataView::toJson() const {
    if (isJson()) {
        return me<DataAsJson>().impl();
    }
    return me<DataAsRow>().toJson();
}


void DataView::convertToJson() {
    if (not isJson()) {
        data_ = toJson();
    }
}


void DataView::del(string_view field) {
    convertToJson();
    me<DataAsJson>().impl().erase(field);
}


json const& DataView::jsonGet(string_view field) const {
    return me<DataAsJson>().rawGet(field);
}


row::reference DataView::rowGet(string_view field) const {
    return me<DataAsRow>().rawGet(field);
}


ColNamesAndParams DataView::toNamesParams() const {
    if (isJson()) {
        return me<DataAsJson>().toNamesParams();
    } else {
        return me<DataAsRow>().toNamesParams();
    }
}


params DataView::tryToParams(ColumnsNames const& names) const {
    if (isJson()) {
        return me<DataAsJson>().tryToParams(names);
    } else {
        return me<DataAsRow>().tryToParams(names);
    }
}


params DataView::toParams(ColumnsNames const& names) const {
    if (isJson()) {
        return me<DataAsJson>().toParams(names);
    } else {
        return me<DataAsRow>().toParams(names);
    }
}