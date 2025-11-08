import { useState, useEffect } from 'react';
import { useNavigate } from 'react-router-dom';
import { useAuth } from '../context/AuthContext';
import { deleteGroup } from '../api/groups';
import { getFacultyById } from '../api/faculties';
import { getSpecializationById } from '../api/specializations';
import GroupEditPanel from './groupEditPanel';
import FacultyPanel from './facultyPanel';
import SpecializationPanel from './specializationPanel';
import '../components-styles/facultyPanel.css';

export default function GroupPanel({ item, onClose, onUpdated, readOnly = false }) {
    const group = item;
    const { user } = useAuth();
    const navigate = useNavigate();

    const [faculty, setFaculty] = useState(null);
    const [showEdit, setShowEdit] = useState(false);
    const [specialization, setSpecialization] = useState(null);
    const [showFacultyPanel, setShowFacultyPanel] = useState(false);
    const [showSpecPanel, setShowSpecPanel] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [error, setError] = useState(null);

    // Загрузка факультета и направления
    useEffect(() => {
        const loadData = async () => {
            try {
                const f = await getFacultyById(group.faculty_id);
                setFaculty(f);
                const s = await getSpecializationById(group.specialization_id);
                setSpecialization(s);
            } catch (err) {
                console.error('Ошибка загрузки данных группы:', err.message);
            }
        };
        loadData();
    }, [group]);

    // Удаление группы
    const handleDelete = async (cascade = 'no') => {
        try {
            await deleteGroup(group.id, cascade);
            onUpdated && onUpdated();
            onClose();
        } catch (err) {
            setError(err.message);
            setConfirmDelete(true);
        }
    };

    if (!group) return null;

    return (
        <div className="faculty-overlay" onClick={onClose}>
            <div className="faculty-panel" onClick={(e) => e.stopPropagation()}>
                <button className="faculty-close" onClick={onClose}>×</button>

                <div className="faculty-title">{group.name}</div>

                <div className="faculty-description">
                    <strong>Факультет:</strong>{' '}
                    {faculty ? (
                        <span
                            className="link-like"
                            onClick={() => setShowFacultyPanel(true)}
                        >
                            {faculty.name}
                        </span>
                    ) : (
                        'Загрузка...'
                    )}
                </div>

                <div className="faculty-description">
                    <strong>Направление:</strong>{' '}
                    {specialization ? (
                        <span
                            className="link-like"
                            onClick={() => setShowSpecPanel(true)}
                        >
                            {specialization.name}
                        </span>
                    ) : (
                        'Загрузка...'
                    )}
                </div>

                <div className="faculty-description">
                    <strong>Уровень обучения:</strong> {group.education_level}
                </div>

                <div className="faculty-description">
                    <strong>Год начала:</strong> {group.start_year}
                </div>

                {/* ✅ Кнопка перехода на страницу со списком студентов */}
                <button
                    className="faculty-edit"
                    onClick={() => navigate(`/groups/${group.id}/students`, { state: { readOnly } })}
                    style={{ marginTop: '8px' }}
                >
                    Список студентов
                </button>

                {/* Кнопка удаления */}
                {!readOnly && user?.role_id && (
                    <div className="faculty-actions">
                        <button
                            className="faculty-edit"
                            onClick={() => setShowEdit(true)}
                        >
                            Редактировать
                        </button>
                        <button
                            className="faculty-delete"
                            onClick={() => handleDelete('no')}
                        >
                            Удалить
                        </button>
                    </div>
                )}

                {/* Подтверждение удаления */}
                {!readOnly && confirmDelete && (
                    <div className="faculty-confirm">
                        <p>Есть связанные записи. Всё равно удалить?</p>
                        <div className="faculty-confirm-buttons">
                            <button
                                onClick={() => handleDelete('yes')}
                                className="confirm-yes"
                            >
                                Да
                            </button>
                            <button
                                onClick={() => setConfirmDelete(false)}
                                className="confirm-no"
                            >
                                Нет
                            </button>
                        </div>
                    </div>
                )}

                {!readOnly && error && !confirmDelete && (
                    <div className="faculty-error">{error}</div>
                )}
            </div>

            {/* Вложенные панели */}
            {showFacultyPanel && (
                <FacultyPanel
                    item={faculty}
                    readOnly
                    onClose={() => setShowFacultyPanel(false)}
                />
            )}

            {showSpecPanel && (
                <SpecializationPanel
                    item={specialization}
                    readOnly
                    onClose={() => setShowSpecPanel(false)}
                />
            )}
            {showEdit && (
                <GroupEditPanel
                    item={group}
                    onClose={() => setShowEdit(false)}
                    onSaved={() => {
                        onUpdated && onUpdated();
                        setShowEdit(false);
                        onClose(); // закрываем обе панели
                    }}
                />
            )}
        </div>
    );
}
