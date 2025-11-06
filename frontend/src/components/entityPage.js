import { useEffect, useState } from 'react';
import Header from './header';
import { useLayout } from '../context/LayoutContext';
import '../pages-styles/home.css';

export default function EntityPage({
    title,
    sortOptions,
    getItems,
    renderItem,
    ViewPanel,
    EditPanel,
}) {
    const [items, setItems] = useState([]);
    const [like, setLike] = useState('');
    const [sortColumn, setSortColumn] = useState(sortOptions[0].value);
    const [sortOrder, setSortOrder] = useState('asc');
    const [loading, setLoading] = useState(false);
    const [selectedItem, setSelectedItem] = useState(null);
    const [showCreatePanel, setShowCreatePanel] = useState(false);

    const { collapsed } = useLayout();

    const loadItems = async (filter = like, column = sortColumn, order = sortOrder) => {
        setLoading(true);
        try {
            const params = {};
            if (filter) params.like = filter;
            params.sort = column;
            params.sort_order = order;
            const data = await getItems(params);
            setItems(data);
        } catch (e) {
            console.error(e.message);
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        loadItems();
        // eslint-disable-next-line react-hooks/exhaustive-deps
    }, []);

    const handleSearch = e => {
        const value = e.target.value;
        setLike(value);
        loadItems(value);
    };

    const toggleSortOrder = () => {
        const newOrder = sortOrder === 'asc' ? 'desc' : 'asc';
        setSortOrder(newOrder);
        loadItems(like, sortColumn, newOrder);
    };

    const handleColumnChange = e => {
        const column = e.target.value;
        setSortColumn(column);
        loadItems(like, column, sortOrder);
    };

    const handleClosePanel = () => setSelectedItem(null);

    return (
        <div
            className="main-content"
            style={{
                paddingTop: '60px',
                marginLeft: collapsed ? '60px' : '240px',
                transition: 'margin-left 0.25s ease',
            }}
        >
            <Header />
            <div className="home-container">
                <h2>{title}</h2>

                <div className="faculty-controls">
                    {/* Кнопка добавления */}
                    <button
                        className="faculty-add"
                        onClick={() => setShowCreatePanel(true)}
                    >
                        + Добавить
                    </button>

                    {/* Поле поиска */}
                    <input
                        type="text"
                        placeholder="Поиск по ..."
                        value={like}
                        onChange={handleSearch}
                        className="faculty-search"
                    />

                    {/* Выбор столбца сортировки */}
                    <select
                        value={sortColumn}
                        onChange={handleColumnChange}
                        className="faculty-select"
                    >
                        {sortOptions.map(opt => (
                            <option key={opt.value} value={opt.value}>
                                {opt.label}
                            </option>
                        ))}
                    </select>

                    {/* Кнопка смены порядка сортировки */}
                    <button onClick={toggleSortOrder} className="faculty-sort-order">
                        {sortOrder === 'asc' ? '▲' : '▼'}
                    </button>
                </div>

                {loading ? (
                    <div>Загрузка...</div>
                ) : (
                    <div className="faculty-list">
                        {items.length ? (
                            items.map(item =>
                                renderItem(item, () => setSelectedItem(item))
                            )
                        ) : (
                            <div className="no-faculties">Нет данных</div>
                        )}
                    </div>
                )}
            </div>

            {/* Панель просмотра */}
            {selectedItem && (
                <ViewPanel
                    faculty={selectedItem}
                    onClose={handleClosePanel}
                    onUpdated={loadItems}
                />
            )}

            {/* Панель добавления / редактирования */}
            {showCreatePanel && (
                <EditPanel
                    onClose={() => setShowCreatePanel(false)}
                    onSaved={() => {
                        loadItems();
                        setShowCreatePanel(false);
                    }}
                />
            )}
        </div>
    );
}
