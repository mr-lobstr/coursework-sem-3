#ifndef MY_ENTITY_HPP_GUARD
#define MY_ENTITY_HPP_GUARD

#include "data_view.hpp"
#include "utils.hpp"

using Id = unsigned;

class Entity: public DataView {
public:
    template <
        class... Ts,
        typename=utils::EnableIfConstruct<DataView, Ts...>
    >
    Entity(Ts&&... ts) 
        : DataView{std::forward<Ts>(ts)...}
    {} 

    Id id() const {
        return get<Id>("id");
    }

    void del(std::string_view field) {
        DataView::del(field);
    }

    virtual nlohmann::json toJson() const {
        return DataView::toJson();
    }
};

#endif