#include <exception>
#include "../headers/handler.hpp"
#include "../headers/transaction.hpp"
#include "../headers/transaction.hpp"
#include "../headers/app.hpp"
#include "../headers/format_literal.hpp"

using namespace std;

Handler::Handler(Endpoints const& endpoints)
    : resolver_{endpoints}
{}


Response Handler::handle(Request& req) const
try {
    App::log()("start handle request: %s"_fmt % req.target());

    req.createContext();
    auto& endpoint = req.resolve(resolver_);
    auto txn = App::app().newTransaction();

    return endpoint.handleProcess()(req, txn);
} catch (HttpError const& e) {
    App::log()("error: %s: %s"_fmt % e.strCode() % e.what());

    return Response{req, e};
} catch (exception const& e) {
    App::log()("error: %s"_fmt % e.what());

    return Response{req, Code::internal_server_error};
}