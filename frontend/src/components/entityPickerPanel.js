import { useState } from 'react';
import '../components-styles/facultyPanel.css'; // используем те же базовые стили

export default function EntityPickerPanel({ title, fetchItems, item, onSelect, onClose }) {
    const [search, setSearch] = useState('');
    const [results, setResults] = useState([]);
    const [loading, setLoading] = useState(false);
    const [error, setError] = useState(null);

    const handleSearch = async (e) => {
        const value = e.target.value;
        setSearch(value);
        if (!value.trim()) {
            setResults([]);
            return;
        }

        setLoading(true);
        try {
            const data = await fetchItems({ like: value });
            setResults(data);
            setError(null);
        } catch (err) {
            console.error('Ошибка при поиске:', err.message);
            setError('Ошибка при загрузке данных');
        } finally {
            setLoading(false);
        }
    };

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>
                <h3>{title}</h3>

                <input
                    type="text"
                    className="faculty-search"
                    placeholder="Поиск..."
                    value={search}
                    onChange={handleSearch}
                    autoFocus
                />

                {loading && <p>Загрузка...</p>}
                {error && <div className="faculty-error">{error}</div>}

                {!loading && !error && results.length > 0 && (
                    <div className="faculty-list">
                        {results.map((r) => (
                            <div
                                key={r.id}
                                className="faculty-item"
                                onClick={() => {
                                    onSelect(r);
                                    onClose();
                                }}
                            >
                                {item(r)}
                            </div>
                        ))}
                    </div>
                )}

                {!loading && !error && results.length === 0 && search && (
                    <div className="faculty-empty">Ничего не найдено</div>
                )}
            </div>
        </div>
    );
}
