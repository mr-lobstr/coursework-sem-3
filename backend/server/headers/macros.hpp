#ifndef MY_MACROS_HPP_GUARD
#define MY_MACROS_HPP_GUARD

#include "app.hpp"
#include "endpoint.hpp"

#define JOIN(a, b) a##b
#define JOIN2(a, b) JOIN(a, b)
#define TMP_VAR(var) JOIN2(var, __LINE__)

#define ROUTE(m, p)\
    auto& TMP_VAR(route) = App::router().route(m, p).handleProcess()\

#define PREPARE(f)\
    namespace {\
    auto& TMP_VAR(prepare) = App::app().prepare(f);\
    }

#define METADATA(E)\
    template<> EntityTable::Metadata E::metadata_


#define POST Method::post
#define PUT Method::put
#define GET Method::get
#define PATCH Method::patch
#define DELETE Method::delete_
#define OPTIONS Method::options

#endif