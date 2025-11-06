import { useEffect, useState } from 'react';
import Header from '../components/header';
import { getFaculties } from '../api/faculties';
import FacultyPanel from '../components/facultyPanel';
import FacultyEditPanel from '../components/facultyEditPanel'; // 👈 добавим импорт
import '../pages-styles/home.css';

export default function Home() {
    const [faculties, setFaculties] = useState([]);
    const [like, setLike] = useState('');
    const [sortColumn, setSortColumn] = useState('id');
    const [sortOrder, setSortOrder] = useState('asc');
    const [loading, setLoading] = useState(false);
    const [selectedFaculty, setSelectedFaculty] = useState(null);
    const [showCreatePanel, setShowCreatePanel] = useState(false); // 👈 новое состояние

    const loadFaculties = async (filter = like, column = sortColumn, order = sortOrder) => {
        setLoading(true);
        try {
            const params = {};
            if (filter) params.like = filter;
            params.sort = column;
            params.sort_order = order;
            const data = await getFaculties(params);
            setFaculties(data);
        } catch (e) {
            console.error(e.message);
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        loadFaculties();
    }, []);

    const handleSearch = e => {
        const value = e.target.value;
        setLike(value);
        loadFaculties(value);
    };

    const toggleSortOrder = () => {
        const newOrder = sortOrder === 'asc' ? 'desc' : 'asc';
        setSortOrder(newOrder);
        loadFaculties(like, sortColumn, newOrder);
    };

    const handleColumnChange = e => {
        const column = e.target.value;
        setSortColumn(column);
        loadFaculties(like, column, sortOrder);
    };

    const handleFacultyClick = faculty => setSelectedFaculty(faculty);
    const handleClosePanel = () => setSelectedFaculty(null);

    return (
        <div style={{ paddingTop: '60px' }}>
            <Header />
            <div className="home-container">
                <h2>Факультеты</h2>

                <div className="faculty-controls">
    {/* 🟢 Кнопка теперь первая */}
    <button
        className="faculty-add"
        onClick={() => setShowCreatePanel(true)}
    >
        + Добавить
    </button>

    <input
        type="text"
        placeholder="Поиск по ..."
        value={like}
        onChange={handleSearch}
        className="faculty-search"
    />

    <select
        value={sortColumn}
        onChange={handleColumnChange}
        className="faculty-select"
    >
        <option value="id">ID</option>
        <option value="name">Название</option>
    </select>

    <button onClick={toggleSortOrder} className="faculty-sort-order">
        {sortOrder === 'asc' ? '▲' : '▼'}
    </button>
</div>


                {loading ? (
                    <div>Загрузка...</div>
                ) : (
                    <div className="faculty-list">
                        {faculties.length ? (
                            faculties.map(f => (
                                <div
                                    key={f.id}
                                    className="faculty-item"
                                    onClick={() => handleFacultyClick(f)}
                                >
                                    {f.name}
                                </div>
                            ))
                        ) : (
                            <div className="no-faculties">Нет данных</div>
                        )}
                    </div>
                )}
            </div>

            {/* Панель просмотра */}
            {selectedFaculty && (
                <FacultyPanel
                    faculty={selectedFaculty}
                    onClose={handleClosePanel}
                    onUpdated={loadFaculties}
                />
            )}

            {/* 🆕 Панель добавления */}
            {showCreatePanel && (
                <FacultyEditPanel
                    onClose={() => setShowCreatePanel(false)}
                    onSaved={() => {
                        loadFaculties();
                        setShowCreatePanel(false);
                    }}
                />
            )}
        </div>
    );
}
