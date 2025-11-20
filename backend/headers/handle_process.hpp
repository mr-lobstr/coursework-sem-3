#ifndef MY_HANDLE_PROCESS_HPP_GUARD
#define MY_HANDLE_PROCESS_HPP_GUARD

#include <map>
#include <string>
#include <string_view>
#include <functional>
#include "fwd_declare.hpp"
#include "roles.hpp"

class HandleProcess {
    using Authorize = std::function<void(Request&, Transaction&)>;
    using RightChecker = std::function<bool(Request&, Transaction&)>;
    using Rights = std::map<std::string, RightChecker>;
    using Logic = std::function<Response(Request&, Context&, Transaction&)>;
    using SqlErrorHandler = std::function<void(Request&, std::string_view)>;

public:
    HandleProcess() noexcept = default;

    HandleProcess& authorize(Authorize);
    HandleProcess& right(std::string_view, RightChecker);
    HandleProcess& roleRight(std::string_view);
    HandleProcess& roleRight(Role const&);
    HandleProcess& logic(Logic);
    HandleProcess& catchSqlErr(SqlErrorHandler);
    
    Response operator()(Request&, Transaction&) const;

private:
    void authorize(Request&, Transaction&) const;
    void checkRights(Request&, Transaction&) const;
    Response logic(Request&, Transaction&) const;

private:
    Authorize authorize_{};
    Rights rights_{};
    Logic logic_{};
    SqlErrorHandler catchSqlErr_{};
};

#endif