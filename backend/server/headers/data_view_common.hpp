#ifndef DATA_VIEW_COMMON_HPP_GUARD
#define DATA_VIEW_COMMON_HPP_GUARD

#include <vector>
#include <string>
#include <pqxx/params>
#include "http_errors.hpp"

using ColumnsNames = std::vector<std::string>;
using ColNamesAndParams = std::pair<ColumnsNames, pqxx::params>;

struct UnknownField
    : public BadRequest
{
    explicit
    UnknownField(std::string_view sourceType, std::string_view fieldName)
        : BadRequest{
            "field '%s' not found, object type: %s"
            , fieldName
            , sourceType
        }
    {}
};

#endif