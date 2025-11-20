#ifndef MY_AUTHORIZATION_METHODS_HPP_GUARD
#define MY_AUTHORIZATION_METHODS_HPP_GUARD

#include "request.hpp"
#include "transaction.hpp"

void plainLoginPass(Request&, Transaction&);
void checkAccessToken(Request&, Transaction&);
void checkRefreshToken(Request&, Transaction&);

#endif