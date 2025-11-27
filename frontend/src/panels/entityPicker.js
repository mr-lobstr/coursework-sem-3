import { useState } from 'react';
import ErrorMessage from '../components/errorMessage';
import '../panels-styles/entityCommon.css';
import '../panels-styles/entityView.css';
import '../panels-styles/entityEdit.css';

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
            setResults(data || []);
            setError(null);
        } catch (err) {
            setError('Не удалось загрузить данные');
        } finally {
            setLoading(false);
        }
    };

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel" onClick={(e) => e.stopPropagation()}>

                    <div className="entity-header">
                        <h2 className="entity-title">
                            {title}
                        </h2>
                        <button
                            className="entity-close"
                            onClick={onClose}
                        >
                            ×
                        </button>
                    </div>

                    <input
                        type="text"
                        className="entity-search"
                        placeholder="Поиск..."
                        value={search}
                        onChange={handleSearch}
                        autoFocus
                    />

                    {loading && <div className="entity-description">Загрузка...</div>}

                    {!loading && error && (
                        <ErrorMessage
                            message={error}
                            onClose={() => setError(null)}
                        />
                    )}

                    {!loading && !error && results.length > 0 && (
                        <div className="entity-list">
                            {results.map((r) => (
                                <div
                                    key={r.id}
                                    className="entity-item"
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
                        <div className="no-entities">Ничего не найдено</div>
                    )}
                </div>
            </div>
        </>
    );
}
