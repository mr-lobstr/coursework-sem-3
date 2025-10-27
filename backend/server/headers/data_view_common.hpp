#ifndef DATA_VIEW_COMMON_HPP_GUARD
#define DATA_VIEW_COMMON_HPP_GUARD

#include <vector>
#include <string>
#include <pqxx/params>
#include "runtime_error.hpp"

using ColumnsNames = std::vector<std::string>;
using ColNamesAndParams = std::pair<ColumnsNames, pqxx::params>;

struct UnknownField
    : public Runtime
{
    explicit
    UnknownField(std::string_view sourceType, std::string_view fieldName)
        : Runtime{
            R"(unknown field in object data (%s): "%s")"
            , sourceType
            , fieldName
        }
    {}
};

#endif