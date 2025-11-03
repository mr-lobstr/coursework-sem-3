#include "../headers/entity_table.hpp"
#include "../headers/http_errors.hpp"
#include "../headers/app.hpp"
#include "../headers/format_literal.hpp"

using namespace std;
using namespace pqxx;


EntityTable::EntityTable(Metadata const& metadata, pqxx::work* work)
    : meta{metadata}
    , pWork{work}
{}


EntityTable::Metadata const& EntityTable::metadata() const noexcept {
    return meta;
}


ColumnsNames const& EntityTable::insertedColumns() const noexcept {
    return meta.insertedColumns.empty()
        ? meta.allColumns
        : meta.insertedColumns;
}


ColumnsNames const& EntityTable::updatedColumns() const noexcept{
    return meta.updatedColumns.empty()
        ? meta.allColumns
        : meta.updatedColumns;
}


bool EntityTable::canInsert() const noexcept {
    return not insertedColumns().empty();
}


bool EntityTable::canUpdate() const noexcept {
    return not updatedColumns().empty();
}


bool EntityTable::canDeleteCascade() const noexcept {
    return not meta.cascadeDelProc.empty();
}


void EntityTable::prepareCRUD(connection& conn) const {
    App::log()("queries for %s prepare"_fmt % meta.entityName);

    prepareGedById(conn);
    prepareGetAll(conn);
    prepareDelete(conn);
   
    if (canInsert()) {
        preparePost(conn);
    }
    if (canUpdate()) {
        prepareUpdate(conn);
    } 
    if (canDeleteCascade()) {
        prepareDelCascade(conn);
    }
}


From EntityTable::get() const {
    return nonConst().select();
}


row EntityTable::getById(Id id) const 
try {
    App::log()(
        "execute prepare %s with id=%s"_fmt
        % prepareQName("get_by_id")
        % id
    );

    return work().exec_prepared1(
        prepareQName("get_by_id"),
        id
    );
} catch (unexpected_rows const& e) {
    throw NotFound("%s with id=%s", meta.entityName, id);
}


result EntityTable::getAll() const {
    App::log()(
        "execute prepare %s"_fmt
        % prepareQName("get_all")
    );

    return work().exec_prepared(
        prepareQName("get_all")
    );
}


result EntityTable::getWhere(boost::format const& where) const {
    return nonConst().select().where(where)();
}


Id EntityTable::post(Entity const& e) {
    App::log()(
        "execute prepare %s"_fmt
        % prepareQName("insert")
    );

    auto row = work().exec_prepared1(
        prepareQName("insert"),
        e.tryToParams(insertedColumns())
    );
    return row.front().template as<Id>();
}


void EntityTable::update(Id id, Entity const& e) {
    auto params = e.tryToParams(updatedColumns());
    params.append(id);

    App::log()(
        "execute prepare %s with id=%s"_fmt
        % prepareQName("update")
        % id
    );

    work().exec_prepared(
        prepareQName("update"),
        params
    );
}


void EntityTable::update(Entity const& e) {
    update(e.id(), e);
}


void EntityTable::patch(Id id, ColumnsNames const& colNames, Entity const& e) {
    patch(colNames).where("id = %s"_fmt % id)(
        e.tryToParams(colNames)
    );
}


void EntityTable::patch(ColumnsNames const& colNames, Entity const& e) {
    patch(e.id(), colNames, e);
}


void EntityTable::patch(Id id, Entity const& e) {
    auto [colNames, params] = e.toNamesParams();

    patch(colNames).where("id = %s"_fmt % id)(
        params
    );
}


void EntityTable::patch(Entity const& e) {
    patch(e.id(), e);
}


void EntityTable::delete_(Id id) {
    work().exec_prepared(
        prepareQName("delete"),
        id
    );
}


void EntityTable::deleteCascade(Id id) {
    work().exec_prepared(
        prepareQName("delete_cascade"),
        id
    );
}


From EntityTable::select(ColumnsNames const& colNames) {
    return query().select(colNames).from(meta.tableName);
}


Id EntityTable::insert(Entity const& e) {
    auto [colNames, params] = e.toNamesParams();
    return insert(colNames)
        .exec1(params)
        .front()
        .as<Id>();
}


Id EntityTable::insert(ColumnsNames const& colNames, Entity const& e) {
    return insert(colNames)
        .exec1(e.tryToParams(colNames))
        .front()
        .as<Id>();
}


Returning EntityTable::insert(ColumnsNames const& colNames) {
    return query()
        .insert(meta.tableName)
        .values(colNames)
        .returning("id");
}


Where EntityTable::updateWhere(boost::format const& where) {
    return patch(updatedColumns()).where(where);
}


Set EntityTable::patch(ColumnsNames const& colNames) {
    return query()
        .update(meta.tableName)
        .set(colNames);
}


Delete EntityTable::delete_() {
    return query().delete_(meta.tableName);
}


string EntityTable::prepareQName(string_view qName) const {
    return (
        "%s_%s"_fmt
        % meta.entityName
        % qName
    ).str();
}


Query EntityTable::query() const {
    return Query{pWork};
}


work& EntityTable::work() const {
    if (pWork) {
        return *pWork;
    }
    Runtime(
        "for EntityTable '%s', transaction object is not specified"
        , meta.tableName
    );
}


EntityTable& EntityTable::nonConst() const noexcept {
    return const_cast<EntityTable&>(*this);
}


string EntityTable::queryDeleteCascade(string_view where) const {
    return (
        "DO $$ "
        "   DECLARE r RECORD; "
        "BEGIN "
        "   FOR r IN %s LOOP "
        "       CALL %s(r.id);"
        "   END LOOP;"
        "END "
        "$$"_fmt
        % nonConst()
            .select({"id"})
            .where(where)
            .popSemicolon()
        % prepareQName(meta.cascadeDelProc)
    ).str();
}


string EntityTable::queryDeleteCascade() const {
    return queryDeleteCascade("1=1");
}


void EntityTable::prepareGedById(connection& conn) const {
    conn.prepare(
        prepareQName("get_by_id")
        , nonConst()
            .select()
            .where("id=$1")
            .popSemicolon()
    );
    App::log()("query '%s' prepared"_fmt % prepareQName("get_by_id"));
}


void EntityTable::prepareGetAll(connection& conn) const {
    conn.prepare(
        prepareQName("get_all")
      , nonConst()
        .select()
        .popSemicolon()
    );
    App::log()("query '%s' prepared"_fmt % prepareQName("get_all"));
}


void EntityTable::preparePost(connection& conn) const {
    conn.prepare(
        prepareQName("insert")
        , nonConst()
            .insert(insertedColumns())
            .popSemicolon()
    );
    App::log()("query '%s' prepared"_fmt % prepareQName("insert"));
}


void EntityTable::prepareUpdate(connection& conn) const {
    auto pos = updatedColumns().size() + 1;
    conn.prepare(
        prepareQName("update")
        , nonConst()
            .updateWhere("id = $%s", pos)
            .popSemicolon()
    );
    App::log()("query '%s' prepared"_fmt % prepareQName("update"));
}


void EntityTable::prepareDelete(connection& conn) const {
    conn.prepare(
        prepareQName("delete")
        , nonConst()
            .delete_()
            .where("id=$1")
            .popSemicolon()
    );
    App::log()("query '%s' prepared"_fmt % prepareQName("delete"));
}


void EntityTable::prepareDelCascade(connection& conn) const {
    conn.prepare(
        prepareQName("delete_cascade"),
        queryDeleteCascade("id=$1")
    );
    App::log()("query '%s' prepared"_fmt % prepareQName("delete_cascade"));
}