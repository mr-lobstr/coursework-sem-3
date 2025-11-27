#ifndef MY_ENTITY_TABLE_HPP_GUARD
#define MY_ENTITY_TABLE_HPP_GUARD

#include <string>
#include <string_view>
#include <pqxx/pqxx>
#include <boost/format.hpp>
#include "entity.hpp"
#include "queries.hpp"
#include "transaction.hpp"


class EntityTable {
public:
    struct Metadata {
        std::string entityName{};
        std::string tableName{};
        std::string cascadeDelProc{};

        ColumnsNames allColumns{};
        ColumnsNames insertedColumns{};
        ColumnsNames updatedColumns{};
    };

public:
    EntityTable(Metadata const&, pqxx::work* = nullptr);

    Metadata const& metadata() const noexcept;

    ColumnsNames const& insertedColumns() const noexcept;
    ColumnsNames const& updatedColumns() const noexcept;

    bool canInsert() const noexcept;
    bool canUpdate() const noexcept;
    bool canDeleteCascade() const noexcept;

    void prepareCRUD(pqxx::connection&) const;

    From get() const;
    pqxx::row getById(Id) const;
    pqxx::result getAll() const;
    pqxx::result getWhere(boost::format const&) const;

    template <class...Ts>
    pqxx::result getWhere(boost::format fmt, Ts&&...ts) const {
        return getWhere((fmt % ... % ts));
    }

    template <class...Ts>
    pqxx::result getWhere(std::string_view fmt, Ts&&...ts) const {
        return getWhere(
            boost::format{std::string{fmt}}
            , std::forward<Ts>(ts)...
        );
    }

    Id post(Entity const&);

    void update(Id, Entity const&);
    void update(Entity const&);

    void patch(Id, ColumnsNames const&, Entity const&);
    void patch(ColumnsNames const&, Entity const&);
    void patch(Id, Entity const&);
    void patch(Entity const&);

    void delete_(Id);
    void deleteCascade(Id);

public:
    From select(ColumnsNames const& = {});
    Id insert(Entity const&);
    Id insert(ColumnsNames const&, Entity const&);
    Returning insert(ColumnsNames const&);
    Where updateWhere(boost::format const&);

    template <class...Ts>
    Where updateWhere(boost::format fmt, Ts&&...ts) {
        return updateWhere((fmt % ... % ts));
    }

    template <class...Ts>
    Where updateWhere(std::string_view fmt, Ts&&...ts) {
        return updateWhere(
            boost::format{std::string{fmt}}
            , std::forward<Ts>(ts)...
        );
    }

    Set patch(ColumnsNames const&);
    Delete delete_();

protected:
    std::string prepareQName(std::string_view) const;
    Query query() const;
    pqxx::work& work() const;

private:
    EntityTable& nonConst() const noexcept;
    std::string queryDeleteCascade(std::string_view) const;
    std::string queryDeleteCascade() const;

    void prepareGedById(pqxx::connection&) const;
    void prepareGetAll(pqxx::connection&) const;
    void preparePost(pqxx::connection&) const;
    void prepareUpdate(pqxx::connection&) const;
    void prepareDelete(pqxx::connection&) const;
    void prepareDelCascade(pqxx::connection&) const;

private:
    Metadata const& meta;
    mutable pqxx::work* pWork = nullptr;
};


template <class E>
class Table
    : public EntityTable
{
    using Results = std::vector<E>;
    static Metadata metadata_;

public:
    Table(pqxx::work* work = nullptr)
        : EntityTable(metadata_, work)
    {}

    Table(Transaction& txn)
        : Table(&txn.work())
    {}

    E getById(int id) const {
        return {EntityTable::getById(id)};
    }

    Results getAll() const {
        return toEntities(EntityTable::getAll());
    }

    template <class...Ts>
    Results getWhere(Ts&&...ts) const {
        return toEntities(
            EntityTable::getWhere(std::forward<Ts>(ts)...)
        );
    }

public:
    static
    Results toEntities(pqxx::result const& result) {
        Results res{};

        for (auto row : result) {
            res.emplace_back(row);
        }
        return res;
    }

    static
    Results toEntities(nlohmann::json const& j) {
        Results res{};

        for (auto row : j) {
            res.emplace_back(row);
        }
        return res;
    }
};


#endif