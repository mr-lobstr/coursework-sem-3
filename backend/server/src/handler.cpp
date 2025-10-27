#include <exception>
#include "../headers/handler.hpp"
#include "../headers/transaction.hpp"
#include "../headers/transaction.hpp"
#include "../headers/app.hpp"

using namespace std;

Handler::Handler(Endpoints const& endpoints)
    : resolver_{endpoints}
{}


Response Handler::handle(Request& req) const {
    try {
        auto& endpoint = req.resolve(resolver_);
        auto txn = Transaction{App::app().dbConnection()};
        return endpoint.handleProcess()(req, txn);
    } catch (HttpError const& e) {
        // cout << e.what() << endl;
        return Response{req, e};
    } catch (exception const& e) {
        return Response{req, Code::internal_server_error};
    }
}