import { useEffect, useState } from 'react';
import { useParams } from 'react-router-dom';
import { getGroupById, getGroupStudents } from '../api/groups';
import GroupPanel from '../components/groupPanel';
import Loading from '../components/loading';
import Header from '../components/header';
import { useLayout } from '../context/LayoutContext';
import '../pages-styles/groupStudents.css';

export default function GroupStudentsPage({ readOnly = true }) {
    const { id } = useParams();
    const { collapsed } = useLayout();
    const [group, setGroup] = useState(null);
    const [students, setStudents] = useState([]);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);
    const [showGroupPanel, setShowGroupPanel] = useState(false);

    useEffect(() => {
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

                <div className="group-students-list">
                    {students.length ? (
                        students.map((s, i) => (
                            <div key={s.id} className="group-student-item">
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
        </div>
    );
}
