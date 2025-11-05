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


namespace {

void addCORS(Response& resp) {
    using namespace boost::beast::http;

    resp.set(
        field::access_control_allow_origin,
        "http://localhost:3000"
    );
    resp.set(
        field::access_control_allow_methods,
        "GET, "
        "POST, "
        "PUT, "
        "PATCH, "
        "DELETE, "
        "OPTIONS"
    );
    resp.set(
        field::access_control_allow_headers,
        "Content-Type, "
        "X-User-Login, "
        "X-User-Password, "
        "withcredentials"
    );
    resp.set(
        field::access_control_allow_credentials,
        "true"
    );
}

}


Response Handler::handle(Request& req) const {
    log(
        "request handle: %s %s"
      , to_string(req.method())
      , req.target()
    );

    auto resp = [&] -> Response {
        try {
            if (req.method() == Method::options) {
                return {200};
            }
    
            req.createContext();
            auto& endpoint = req.resolve(resolver_);
            auto txn = App::app().newTransaction();
    
            return endpoint.handleProcess()(req, txn);
        } catch (HttpError const& e) {
            log("%s: %s", e.strCode(), e.what());
            return {req, e};
        } catch (exception const& e) {
            log("internal error: %s", e.what());
            return {req, Code::internal_server_error};
        }
    }();

    addCORS(resp);
    log(
        "request processed: result code: %s, payload size: %s"
        , resp.result()
        , *resp.payload_size()
    );
    return resp;
}

