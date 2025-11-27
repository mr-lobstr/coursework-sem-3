import { useEffect, useMemo, useState } from 'react';
import { useNavigate, useParams } from 'react-router-dom';
import { ChevronUp, ChevronDown } from 'lucide-react';

import { getGroupById, getGroupStudents, getGroups } from '../api/groups';
import { createStudent, updateStudent, deleteStudent, getStudentDataById } from '../api/students';

import Loading from '../components/loading';
import ErrorMessage from '../components/errorMessage';

import StudentViewPanel from '../panels/studentView';
import StudentEditPanel from '../panels/studentEdit';
import EntityPickerPanel from '../panels/entityPicker';

import '../panels-styles/entityList.css';
import '../panels-styles/entityCommon.css';

export default function StudentsPanel() {
    const { groupId } = useParams();
    const navigate = useNavigate();

    const [group, setGroup] = useState(null);
    const [students, setStudents] = useState([]);
    const [search, setSearch] = useState('');
    const [sortOrder, setSortOrder] = useState('asc');
    const [selectedStudent, setSelectedStudent] = useState(null);
    const [showCreatePanel, setShowCreatePanel] = useState(false);
    const [showGroupPicker, setShowGroupPicker] = useState(false);
    const [loading, setLoading] = useState(false);
    const [pageError, setPageError] = useState(null);

    useEffect(() => {
        const init = async () => {
            if (groupId) {
                localStorage.setItem('students_last_group_id', groupId);
                await loadGroupAndStudents(groupId);
            } else {
                const saved = localStorage.getItem('students_last_group_id');
                if (saved) {
                    navigate(`/admin-page/students/${saved}`, { replace: true });
                } else {
                    setGroup(null);
                    setStudents([]);
                }
            }
        };
        init();
    }, [groupId]);

    const loadGroupAndStudents = async (id) => {
        setLoading(true);
        try {
            const g = await getGroupById(id);
            const list = await getGroupStudents(id);
            setGroup(g);
            setStudents(list || []);
            setPageError(null);
        } catch (e) {
            setPageError(e.message || 'Не удалось загрузить список студентов');
            setGroup(null);
            setStudents([]);
        } finally {
            setLoading(false);
        }
    };

    const handleSortToggle = () => {
        setSortOrder(prev => (prev === 'asc' ? 'desc' : 'asc'));
    };

    const handleGroupSelect = (g) => {
        if (!g) return;
        navigate(`/admin-page/students/${g.id}`);
        setShowGroupPicker(false);
    };

    const handleStudentDeleted = async () => {
        if (groupId) {
            await loadGroupAndStudents(groupId);
        } else if (group) {
            await loadGroupAndStudents(group.id);
        }
    };

    const handleStudentSaved = async () => {
        if (groupId) {
            await loadGroupAndStudents(groupId);
        } else if (group) {
            await loadGroupAndStudents(group.id);
        }
    };

    const filteredStudents = useMemo(() => {
        let list = students || [];
        const query = search.trim().toLowerCase();

        if (query) {
            list = list.filter(s => {
                const fio = `${s.surname || ''} ${s.name || ''} ${s.middle_name || ''}`.toLowerCase();
                return fio.includes(query);
            });
        }

        list = [...list].sort((a, b) => {
            const by = (field) => (a[field] || '').localeCompare(b[field] || '', 'ru', { sensitivity: 'base' });

            const s1 = by('surname');
            if (s1 !== 0) return sortOrder === 'asc' ? s1 : -s1;

            const s2 = by('name');
            if (s2 !== 0) return sortOrder === 'asc' ? s2 : -s2;

            const s3 = by('middle_name');
            if (s3 !== 0) return sortOrder === 'asc' ? s3 : -s3;

            const idDiff = (a.id || 0) - (b.id || 0);
            return sortOrder === 'asc' ? idDiff : -idDiff;
        });

        return list;
    }, [students, search, sortOrder]);

    const renderEmptyMessage = () => {
        if (!group) return 'Группа не выбрана';
        if (!students.length) return 'В этой группе пока нет студентов';
        if (students.length && !filteredStudents.length) return 'По запросу ничего не найдено';
        return 'Нет данных';
    };

    return (
        <div className="entity-panel-page">
            <div className="home-container">

                <div className="students-group-row">
                    <div className="students-group-info">
                        <span className="students-group-label">Группа:</span>
                        <span className={`students-group-name${group ? '' : ' students-group-empty'}`}>
                            {group ? group.name : 'Не выбрана'}
                        </span>

                        <button
                            type="button"
                            className="students-group-change"
                            onClick={() => setShowGroupPicker(true)}
                        >
                            Выбрать группу
                        </button>
                    </div>
                </div>

                <div className="entity-controls">
                    <button
                        className="entity-add"
                        onClick={() => setShowCreatePanel(true)}
                        disabled={!group}
                        title={group ? 'Добавить студента' : 'Сначала выберите группу'}
                    >
                        + Добавить
                    </button>

                    <input
                        type="text"
                        placeholder="Поиск по ФИО..."
                        value={search}
                        onChange={(e) => setSearch(e.target.value)}
                        className="entity-search"
                        disabled={!group}
                    />

                    <button
                        onClick={handleSortToggle}
                        className="entity-sort-order"
                        title={sortOrder === 'asc' ? 'По возрастанию' : 'По убыванию'}
                    >
                        {sortOrder === 'asc' ? <ChevronUp size={18} /> : <ChevronDown size={18} />}
                    </button>
                </div>

                {loading ? (
                    <Loading />
                ) : (
                    <div className="entity-list">
                        {group && filteredStudents.length > 0 ? (
                            filteredStudents.map((s, index) => {
                                const total = filteredStudents.length;
                                const number = sortOrder === 'asc'
                                    ? index + 1
                                    : total - index;

                                return (
                                    <div
                                        key={s.id}
                                        className="entity-item students-item"
                                        onClick={() => setSelectedStudent(s)}
                                    >
                                        <span className="students-item-index">{number}.</span>
                                        <span className="students-item-body">
                                            {s.surname} {s.name} {s.middle_name || ''} —{' '}
                                            <span style={{ color: '#6b7280' }}>{s.login}</span>
                                        </span>
                                    </div>
                                );
                            })
                        ) : (
                            <div className="no-entities">
                                {renderEmptyMessage()}
                            </div>
                        )}
                    </div>
                )}
            </div>

            {selectedStudent && (
                <StudentViewPanel
                    item={selectedStudent}
                    onClose={() => setSelectedStudent(null)}
                    onUpdated={handleStudentSaved}
                    onDeleted={handleStudentDeleted}
                />
            )}

            {showCreatePanel && group && (
                <StudentEditPanel
                    item={null}
                    onClose={() => setShowCreatePanel(false)}
                    onSaved={() => {
                        handleStudentSaved();
                        setShowCreatePanel(false);
                    }}
                    defaultGroup={group}
                />
            )}

            {showGroupPicker && (
                <EntityPickerPanel
                    title="Выберите группу"
                    fetchItems={getGroups}
                    item={(g) => g.name}
                    onSelect={handleGroupSelect}
                    onClose={() => setShowGroupPicker(false)}
                />
            )}

            {pageError && (
                <ErrorMessage
                    message={pageError}
                    onClose={() => setPageError(null)}
                />
            )}
        </div>
    );
}
