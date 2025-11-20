#ifndef MY_QUERIES_HPP_GUARD
#define MY_QUERIES_HPP_GUARD

#include "query_base.hpp"

#define IS_QBASE(T) std::is_same_v<std::decay_t<T>, QueryBase>
#define IS_INVOKE(m, Ts) std::is_invocable_v<&QueryBase::m, Ts...>

#define TEMPLATE_AND_BASE_CONSTRUCTOR(C, m)                         \
    template <class T, class=std::enable_if_t<IS_QBASE(T)>>         \
    explicit                                                        \
    C(T&& t)                                                        \
        : QueryBase(std::forward<T>(t))                             \  
    {}                                                              \
                                                                    \
    template <class... Ts, class=std::enable_if_t<IS_INVOKE(m, Ts)>>\
    explicit                                                        \
    C(Ts&&... ts) {                                                 \
        to<C>().m(std::forward<Ts>(ts)...);                         \
    }

struct Insert: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Insert, insert)

    using QueryBase::values;
};

struct Update: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Update, update)

    using QueryBase::set;
};

struct Set: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Set, set)

    using QueryBase::where;
};

struct Delete: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Delete, delete_)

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

    TEMPLATE_AND_BASE_CONSTRUCTOR(Select, select)
    
    using QueryBase::from;
    using QueryBase::fromFunc;
};

struct From: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(From, from)

    using QueryBase::where;
    using QueryBase::order;
};

struct Where: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Where, where)

    using QueryBase::order;
};

struct Order: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Order, order)
};

struct Values: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Values, values)

    using QueryBase::returning;
};

struct Returning: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Returning, returning)
};


struct Func: public QueryBase {
    TEMPLATE_AND_BASE_CONSTRUCTOR(Func, func)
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

#undef TEMPLATE_AND_BASE_CONSTRUCTOR
#undef IS_INVOKE
#undef IS_QBASE

#endif