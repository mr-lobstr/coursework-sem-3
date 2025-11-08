// src/pages/groupStudents.js
import { useEffect, useState } from 'react';
import { useParams } from 'react-router-dom';
import { getGroupById, getGroupStudents } from '../api/groups';
import GroupPanel from '../components/groupPanel';
import StudentPanel from '../components/studentPanel';
import StudentEditPanel from '../components/studentEditPanel';
import Loading from '../components/loading';
import Header from '../components/header';
import { useLayout } from '../context/LayoutContext';
import { useAuth } from '../context/AuthContext';
import '../pages-styles/groupStudents.css';

export default function GroupStudentsPage() {
    const { id } = useParams();
    const { collapsed } = useLayout();
    const { user } = useAuth();

    // 🧠 readOnly вычисляем по роли
    // (предполагаем, что администратор — role_id === 1, можно подстроить под свою БД)
    const readOnly = !(user && user.role_id === 1);

    const [group, setGroup] = useState(null);
    const [students, setStudents] = useState([]);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    const [showGroupPanel, setShowGroupPanel] = useState(false);
    const [selectedStudent, setSelectedStudent] = useState(null);
    const [showCreatePanel, setShowCreatePanel] = useState(false);

    const loadData = async () => {
        try {
            const groupData = await getGroupById(id);
            const studentList = await getGroupStudents(id);
            setGroup(groupData);
            setStudents(studentList);
        } catch (err) {
            console.error('Ошибка загрузки данных группы:', err.message);
            setError('Не удалось загрузить данные группы');
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        loadData();
    }, [id]);

    if (loading) return <Loading />;
    if (error) return <div className="group-students-error">{error}</div>;

    return (
        <div
            className="group-students-container"
            style={{
                paddingLeft: collapsed ? '60px' : '240px',
                transition: 'padding-left 0.25s ease',
            }}
        >
            <Header />
            <div className="group-students-content">
                <h2
                    className="group-students-title"
                    onClick={() => setShowGroupPanel(true)}
                    title="Открыть информацию о группе"
                >
                    {group?.name || 'Группа'}
                </h2>

                {!readOnly && (
                    <div className="group-students-controls">
                        <button
                            className="faculty-add"
                            onClick={() => setShowCreatePanel(true)}
                        >
                            + Добавить студента
                        </button>
                    </div>
                )}

                <div className="group-students-list">
                    {students.length ? (
                        students.map((s, i) => (
                            <div
                                key={s.id}
                                className="group-student-item"
                                onClick={() => setSelectedStudent(s)}
                                title="Открыть информацию о студенте"
                            >
                                <span className="student-index">{i + 1}.</span>{' '}
                                <span className="student-name">
                                    {s.surname} {s.name} {s.middle_name}
                                </span>
                            </div>
                        ))
                    ) : (
                        <div className="group-students-empty">
                            В этой группе пока нет студентов
                        </div>
                    )}
                </div>
            </div>

            {/* Панель группы */}
            {showGroupPanel && (
                <GroupPanel
                    item={group}
                    readOnly={readOnly}
                    onClose={() => setShowGroupPanel(false)}
                />
            )}

            {/* Панель просмотра студента */}
            {selectedStudent && (
                <StudentPanel
                    item={selectedStudent}
                    onClose={() => setSelectedStudent(null)}
                    onUpdated={loadData}
                    readOnly={readOnly}
                />
            )}

            {/* Панель добавления */}
            {showCreatePanel && (
                <StudentEditPanel
                    onClose={() => setShowCreatePanel(false)}
                    onSaved={() => {
                        loadData();
                        setShowCreatePanel(false);
                    }}
                    defaultGroup={group}
                />
            )}
        </div>
    );
}
