/* eslint-disable react-hooks/exhaustive-deps */
import { useEffect, useState } from 'react';
import { ChevronUp, ChevronDown } from 'lucide-react';

import Loading from '../components/loading';
import ErrorMessage from '../components/errorMessage';

import '../panels-styles/entityList.css';

export default function EntityPanel({
    title,
    sortOptions,
    getItems,
    renderItem,
    ViewPanel,
    EditPanel,
    customRender,
}) {
    const [items, setItems] = useState([]);
    const [like, setLike] = useState('');
    const [sortColumn, setSortColumn] = useState(sortOptions[0].value);
    const [sortOrder, setSortOrder] = useState('asc');
    const [loading, setLoading] = useState(false);
    const [selectedItem, setSelectedItem] = useState(null);
    const [showCreatePanel, setShowCreatePanel] = useState(false);

    const [pageError, setPageError] = useState(null);

    const loadItems = async (
        filter = like,
        column = sortColumn,
        order = sortOrder
    ) => {
        setLoading(true);
        try {
            const params = {};
            if (filter) params.like = filter;
            params.sort = column;
            params.sort_order = order;

            const data = await getItems(params);
            setItems(data);
            setPageError(null);
        } catch (err) {
            setPageError(err.message || 'Ошибка загрузки данных');
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        loadItems();
    }, [getItems]);

    const handleSearch = (e) => {
        const value = e.target.value;
        setLike(value);
        loadItems(value);
    };

    const toggleSortOrder = () => {
        const newOrder = sortOrder === 'asc' ? 'desc' : 'asc';
        setSortOrder(newOrder);
        loadItems(like, sortColumn, newOrder);
    };

    const handleColumnChange = (e) => {
        const column = e.target.value;
        setSortColumn(column);
        loadItems(like, column, sortOrder);
    };

    const handleClosePanel = () => setSelectedItem(null);

    return (
        <div className="entity-panel-page">

            <div className="home-container">
                <div className="entity-controls">

                    <button
                        className="entity-add"
                        onClick={() => setShowCreatePanel(true)}
                    >
                        + Добавить
                    </button>

                    <input
                        type="text"
                        placeholder="Поиск..."
                        value={like}
                        onChange={handleSearch}
                        className="entity-search"
                    />

                    <select
                        value={sortColumn}
                        onChange={handleColumnChange}
                        className="entity-select"
                    >
                        {sortOptions.map(opt => (
                            <option key={opt.value} value={opt.value}>
                                {opt.label}
                            </option>
                        ))}
                    </select>

                    <button
                        onClick={toggleSortOrder}
                        className="entity-sort-order"
                        title="Изменить порядок сортировки"
                    >
                        {sortOrder === 'asc'
                            ? <ChevronUp size={18} />
                            : <ChevronDown size={18} />}
                    </button>
                </div>

                {/* === список === */}
                {loading ? (
                    <Loading />
                ) : (
                    <div className="entity-list">
                        {customRender ? (
                            customRender(items, item => setSelectedItem(item))
                        ) : Array.isArray(items) && items.length ? (
                            items.map(item =>
                                renderItem(item, () => setSelectedItem(item))
                            )
                        ) : (
                            <div className="no-entities">Нет данных</div>
                        )}
                    </div>
                )}
            </div>

            {/* === панель просмотра === */}
            {selectedItem && (
                <ViewPanel
                    item={selectedItem}
                    onClose={handleClosePanel}
                    onUpdated={loadItems}
                />
            )}

            {/* === панель создания === */}
            {showCreatePanel && (
                <EditPanel
                    onClose={() => setShowCreatePanel(false)}
                    onSaved={() => {
                        loadItems();
                        setShowCreatePanel(false);
                    }}
                />
            )}

            {/* === ошибка === */}
            {pageError && (
                <ErrorMessage
                    message={pageError}
                    onClose={() => setPageError(null)}
                />
            )}
        </div>
    );
}
