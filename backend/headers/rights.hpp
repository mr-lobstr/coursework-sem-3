#ifndef MY_RIGHTS_HPP_GUARD
#define MY_RIGHTS_HPP_GUARD

#include "request.hpp"
#include "transaction.hpp"

bool IMySelf(Request&, Transaction&);
bool courseAuthor(Request& , Transaction&);
bool courseTeacher(Request&, Transaction&);


#endif