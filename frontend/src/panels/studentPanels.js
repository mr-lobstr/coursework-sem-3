import { useState, useEffect, useMemo } from 'react';
import { useNavigate, useParams } from 'react-router-dom';
import { Edit3, ChevronUp, ChevronDown } from 'lucide-react';

import { createStudent, updateStudent, deleteStudent, getStudentDataById } from '../api/students';
import { getGroups, getGroupById, getGroupStudents } from '../api/groups';
import { getAttempts } from "../api/attempts";
import { getStudentResults } from "../api/results";

import { EntityPickerPanel } from './entityPanels';
import { UserProfileEditPanel } from '../panels/userProfilePanels';
import { GroupViewPanel } from '../panels/groupPanels';

import Loading from '../components/loading';
import ErrorMessage from '../components/errorMessage';

import { useAccess } from '../context/access';
import { useAuth } from '../context/auth';

import '../panels-styles/entityCommon.css';
import '../panels-styles/entityEdit.css';
import "../panels-styles/studentsAttempts.css";
import '../panels-styles/entityList.css';
import '../panels-styles/entityView.css';
import "../panels-styles/studentTestStatus.css";

export function StudentEditPanel({ student, onClose, onSaved, defaultGroup }) {
    const isNew = !student;

    const [profile, setProfile] = useState(student || {});
    const [showProfilePanel, setShowProfilePanel] = useState(isNew);
    const [group, setGroup] = useState(student?.group || defaultGroup || null);
    const [enrollmentDate, setEnrollmentDate] = useState('');
    const [showGroupPicker, setShowGroupPicker] = useState(false);
    const [error, setError] = useState(null);

    const { roles } = useAccess();

    useEffect(() => {
        if (!isNew) {
            const userId = student?.user_id || profile?.id || student?.id;
            if (userId) {
                (async () => {
                    try {
                        const data = await getStudentDataById(userId);
                        setEnrollmentDate(data.enrollment_date || '');

                        if (data.group) setGroup(data.group);
                        else if (data.group_id) {
                            const g = await getGroupById(data.group_id);
                            setGroup(g);
                        }
                    } catch { }
                })();
            }
        } else if (defaultGroup) {
            setGroup(defaultGroup);
        }
    }, [student, isNew, defaultGroup, profile?.id]);

    const handleSave = async (e) => {
        e.preventDefault();
        setError(null);

        try {
            const payload = {
                ...profile,
                role_id: roles.student.id,
                group_id: group?.id,
                enrollment_date: enrollmentDate,
            };

            const userId = student?.user_id || profile?.id || student?.id;

            if (isNew) {
                await createStudent(payload);
            } else {
                await updateStudent(userId, payload);
            }

            onSaved && onSaved();
        } catch {
            setError('Не удалось сохранить данные студента');
        }
    };

    if (showProfilePanel) {
        return (
            <UserProfileEditPanel
                profile={profile}
                isNew={isNew}
                onClose={() => setShowProfilePanel(false)}
                onSave={(updatedProfile) => {
                    setProfile(updatedProfile);
                    setShowProfilePanel(false);
                }}
            />
        );
    }

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel" onClick={(e) => e.stopPropagation()}>
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {isNew
                                ? 'Добавление студента'
                                : `${profile.surname || student?.surname} ${profile.name || student?.name} ${profile.middle_name || student?.middle_name || ''}`}
                        </h2>
                        <button className="entity-close" onClick={onClose}>×</button>
                    </div>

                    <form onSubmit={handleSave} className="entity-form">
                        <label className="entity-label">Группа:</label>
                        <div className="input-with-button">
                            <input
                                type="text"
                                value={group?.name || 'Неназначена'}
                                readOnly
                            />
                            <button
                                type="button"
                                className="edit-small-btn"
                                onClick={() => setShowGroupPicker(true)}
                                title="Выбрать группу"
                            >
                                <Edit3 size={16} />
                            </button>
                        </div>

                        <label className="entity-label">Дата зачисления:</label>
                        <input
                            type="date"
                            value={enrollmentDate}
                            onChange={(e) => setEnrollmentDate(e.target.value)}
                            required
                        />

                        <div className="entity-actions">
                            <button type="submit" className="entity-save">Сохранить</button>

                            {!isNew && (
                                <button
                                    type="button"
                                    className="entity-edit"
                                    onClick={() => setShowProfilePanel(true)}
                                >
                                    Редактировать профиль
                                </button>
                            )}

                            <button type="button" className="entity-cancel" onClick={onClose}>
                                Отмена
                            </button>
                        </div>
                    </form>
                </div>
            </div>

            {showGroupPicker && (
                <EntityPickerPanel
                    title="Выберите группу"
                    fetchItems={getGroups}
                    student={(g) => g.name}
                    onSelect={(g) => setGroup(g)}
                    onClose={() => setShowGroupPicker(false)}
                />
            )}

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}
        </>
    );
}

export function StudentAttemptsPanel({
    courseId,
    testId,
    studentId,
    test
}) {
    const [attempts, setAttempts] = useState([]);
    const [result, setResult] = useState(null);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    const maxPoints = test?.max_points ?? 0;

    useEffect(() => {
        const load = async () => {
            try {
                const attemptsData = await getAttempts(courseId, testId, studentId);
                setAttempts(attemptsData);

                try {
                    const res = await getStudentResults(courseId, testId, studentId);
                    setResult(res);
                } catch {
                    setResult(null);
                }
            } catch {
                setError("Не удалось загрузить попытки");
            } finally {
                setLoading(false);
            }
        };

        load();
    }, [courseId, testId, studentId]);

    if (loading) {
        return <div className="sta-panel">Загрузка попыток...</div>;
    }

    if (error) {
        return <div className="sta-panel">{error}</div>;
    }

    if (!attempts.length) {
        return <div className="sta-panel sta-empty">Попыток нет</div>;
    }

    const resultingId = result?.attempt_id ?? null;

    return (
        <div className="sta-wrapper">
            {attempts.map((att, index) => {
                const pct = Math.round(att.percentage_result);
                const primary = Math.round((pct * maxPoints) / 100);

                const start = new Date(att.start).toLocaleString();
                const finish = att.finish
                    ? new Date(att.finish).toLocaleString()
                    : "(не завершена)";

                const isResult = att.id === resultingId;

                return (
                    <div
                        key={att.id}
                        className={"sta-card" + (isResult ? " sta-highlight" : "")}
                    >
                        <div className="sta-line-row">
                            <span>{index + 1}</span>
                            <span className="sta-dot">•</span>
                            <span>{primary}/{maxPoints}</span>
                            <span className="sta-dot">•</span>
                            <span>{pct}%</span>
                            <span className="sta-dot">•</span>
                            <span>{start} — {finish}</span>
                        </div>
                    </div>
                );
            })}
        </div>
    );
}

export function StudentsPanel() {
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
                    student={null}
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

export function StudentTestStatusPanel({
    test,
    attemptsInfo,
    result,
    onStart
}) {
    if (!test || !attemptsInfo) return null;

    const now = new Date();
    const availableFrom = new Date(test.available_from.replace(" ", "T"));
    const availableUntil = new Date(test.available_until.replace(" ", "T"));

    const attempts = attemptsInfo[0].attempts_cnt;
    const attemptsLimit = test.attempts_limit;
    const attemptsLeft = attemptsLimit - attempts;

    const timeIsOut = now > availableUntil;
    const availableNow = now >= availableFrom && now <= availableUntil;

    const testAvailable =
        availableNow &&
        attempts < attemptsLimit;

    const noAttemptsAndTimeOut =
        timeIsOut && attempts === 0;

    const showStartButton = testAvailable;

    return (
        <div className="sts-row">
            <div className="sts-panel sts-white">
                <div className="sts-title-main">Текущий результат</div>

                {attempts === 0 ? (
                    <div className="sts-result">
                        <div>Результата нет</div>
                    </div>
                ) : (
                    <div className="sts-result">
                        <div><b>Первичные баллы:</b> {result.points} / {result.max_points}</div>
                        <div><b>Процент:</b> {Math.round(result.percentage)}%</div>
                    </div>
                )}

                {noAttemptsAndTimeOut && (
                    <div className="sts-sub">Время теста истекло</div>
                )}
            </div>

            {showStartButton && (
                <div
                    className="sts-panel sts-green sts-button"
                    onClick={onStart}
                    style={{ cursor: "pointer" }}
                >
                    <div className="sts-title"><b>Приступить к выполнению</b></div>
                    {attemptsLimit > 0 && (
                        <div className="sts-sub">Осталось попыток: {attemptsLeft}</div>
                    )}
                </div>
            )}
        </div>
    );
}

export default function StudentViewPanel({ item, onClose, onUpdated, readOnly = false }) {
    const student = item;
    const { user } = useAuth();

    const [data, setData] = useState(null);
    const [group, setGroup] = useState(null);
    const [showEdit, setShowEdit] = useState(false);
    const [confirmDelete, setConfirmDelete] = useState(false);
    const [showGroup, setShowGroup] = useState(false);
    const [error, setError] = useState(null);

    useEffect(() => {
        const load = async () => {
            try {
                const d = await getStudentDataById(student.id);
                setData(d);

                const g = await getGroupById(d.group_id);
                setGroup(g);
            } catch { }
        };
        load();
    }, [student.id]);

    const handleDelete = async () => {
        try {
            await deleteStudent(student.id);
            onUpdated && onUpdated();
            onClose();
        } catch {
            setConfirmDelete(true);
            setError('Не удалось удалить студента');
        }
    };

    if (!student) return null;

    if (showEdit) {
        return (
            <StudentEditPanel
                student={student}
                studentData={data}
                defaultGroup={group}
                onClose={() => setShowEdit(false)}
                onSaved={() => {
                    onUpdated && onUpdated();
                    onClose();
                }}
            />
        );
    }

    return (
        <>
            <div className="entity-overlay" onClick={onClose}>
                <div className="entity-panel" onClick={(e) => e.stopPropagation()}>
                    <div className="entity-header">
                        <h2 className="entity-title">
                            {student.surname} {student.name} {student.middle_name}
                        </h2>
                        <button className="entity-close" onClick={onClose}>×</button>
                    </div>

                    <div className="entity-description">
                        <strong>Логин:</strong> {student.login}
                    </div>

                    {data && (
                        <>
                            <div className="entity-description">
                                <strong>Группа:</strong>{' '}
                                {group ? (
                                    <span
                                        className="entity-link"
                                        onClick={() => setShowGroup(true)}
                                    >
                                        {group.name}
                                    </span>
                                ) : (
                                    'Загрузка...'
                                )}
                            </div>

                            <div className="entity-description">
                                <strong>Дата поступления:</strong> {data.enrollment_date}
                            </div>
                        </>
                    )}

                    {!readOnly && user?.role_id && (
                        <div className="entity-actions">
                            <button className="entity-edit" onClick={() => setShowEdit(true)}>
                                Редактировать
                            </button>

                            <button className="entity-delete" onClick={handleDelete}>
                                Удалить
                            </button>
                        </div>
                    )}

                    {!readOnly && confirmDelete && (
                        <div className="qdel-overlay">
                            <div className="qdel-panel">
                                <h3 className="qdel-title">Удалить c зависимостями?</h3>
                                <p className="qdel-message">
                                    Есть связанные данные. Удалить принудительно?
                                </p>
                                <div className="qdel-actions">
                                    <button
                                        className="qdel-btn qdel-confirm"
                                        onClick={() => handleDelete('yes')}
                                    >
                                        Да
                                    </button>
                                    <button
                                        className="qdel-btn qdel-cancel"
                                        onClick={() => setConfirmDelete(false)}
                                    >
                                        Нет
                                    </button>
                                </div>
                            </div>
                        </div>
                    )}
                </div>
            </div>

            {showGroup && group && (
                <GroupViewPanel
                    item={group}
                    readOnly
                    onClose={() => setShowGroup(false)}
                />
            )}

            {error && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}
        </>
    );
}
