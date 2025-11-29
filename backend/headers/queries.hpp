#ifndef MY_QUERIES_HPP_GUARD
#define MY_QUERIES_HPP_GUARD

#include "query_base.hpp"

#define IS_QBASE(T) std::is_same_v<std::decay_t<T>, QueryBase>
#define IS_INVOKE(m, Ts) std::is_invocable_v<decltype(QueryBase::m), Ts...>

#define BASE_CONSTRUCTOR(C)                         \
    template <class T, class=std::enable_if_t<IS_QBASE(T)>>         \
    explicit                                                        \
    C(T&& t)                                                        \
        : QueryBase(std::forward<T>(t))                             \
    {}                                                              

struct Insert: public QueryBase {
    BASE_CONSTRUCTOR(Insert)

    using QueryBase::values;
};

struct Update: public QueryBase {
    BASE_CONSTRUCTOR(Update)

    using QueryBase::set;
};

struct Set: public QueryBase {
    BASE_CONSTRUCTOR(Set)

    using QueryBase::where;
};

struct Delete: public QueryBase {
    BASE_CONSTRUCTOR(Delete)

    using QueryBase::where;
};

struct Select: public QueryBase {
    Select() {
        to<Select>().select();
    }

    explicit
    Select(std::initializer_list<std::string> colNames) {
        to<Select>().select(colNames);
    }

    BASE_CONSTRUCTOR(Select)
    
    using QueryBase::from;
    using QueryBase::fromFunc;
};

struct From: public QueryBase {
    BASE_CONSTRUCTOR(From)

    using QueryBase::where;
    using QueryBase::order;
};

struct Where: public QueryBase {
    BASE_CONSTRUCTOR(Where)

    using QueryBase::order;
};

struct Order: public QueryBase {
    BASE_CONSTRUCTOR(Order)
};

struct Values: public QueryBase {
    BASE_CONSTRUCTOR(Values)

    using QueryBase::returning;
};

struct Returning: public QueryBase {
    BASE_CONSTRUCTOR(Returning)
};


struct Func: public QueryBase {
    BASE_CONSTRUCTOR(Func)
};

struct Query: QueryBase {
    explicit
    Query(pqxx::work* work = nullptr)
        : QueryBase{work}
    {}

    explicit
    Query(pqxx::work& work)
        : QueryBase{&work}
    {}

    Query(QueryBase& base)
        : QueryBase{base}
    {}

    Query(QueryBase&& base)
        : QueryBase{std::move(base)}
    {}

    Query&& add();

    using QueryBase::select;
    using QueryBase::insert;
    using QueryBase::update;
    using QueryBase::delete_;
    using QueryBase::from;
    using QueryBase::where;
    using QueryBase::order;
    using QueryBase::set;
    using QueryBase::values;
    using QueryBase::returning;
    using QueryBase::func;
    using QueryBase::fromFunc;
};

#undef BASE_CONSTRUCTOR
#undef IS_INVOKE
#undef IS_QBASE

#endif